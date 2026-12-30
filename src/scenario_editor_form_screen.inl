// edui1228: 「진형」, one screen for everything about formations (development/proposals/editor_ux_1227/FORMATION.md). Included by scenario_editor_screen.inl inside namespace panel.
// edui1228-6: the picture of any formation: of the original (read out of the game's files by the worker), of one of our ships, of a troop shape, of the player's. Without one a short word in its place.
static void draw_white(const uint8_t *alpha,int side,double x,double y,double size,uint32_t ink=rgb24(255,255,255)) {
    const int x0=gfx::XP(x),y0=gfx::Y(y),n=gfx::X(size);if(n<=0)return;
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        const int tx=x0+i,ty=y0+j;if(tx<0 || ty<0 || tx>=gfx::width || ty>=gfx::height)continue;
        const int u0=i*side/n,v0=j*side/n,u1=std::max(u0+1,(i+1)*side/n),v1=std::max(v0+1,(j+1)*side/n);unsigned sum=0,k=0;
        for(int v=v0;v<v1 && v<side;++v)for(int u=u0;u<u1 && u<side;++u) {sum+=alpha[v*side+u];++k;}
        if(k && sum) {uint32_t &to=gfx::bits[static_cast<size_t>(ty)*static_cast<size_t>(gfx::width)+static_cast<size_t>(tx)];to=gfx::mix(to&0xFFFFFFu,ink,sum/k);}
    }
}
static const form_art::Cover *mark_cover(unsigned mark) {   // of a troop shape or a picture of the player's, kept by what is on it; nullptr = there is none
    static std::map<uint64_t,std::unique_ptr<form_art::Cover>> kept;const uint64_t key=ships::form_key(mark);if(!key)return nullptr;
    const auto was=kept.find(key);if(was!=kept.end())return was->second.get();
    if(kept.size()>400)kept.clear();
    auto o=std::make_unique<form_art::Cover>();if(!ships::form_cover(mark,*o))o.reset();
    return (kept[key]=std::move(o)).get();
}
static bool draw_form_mark(const sedit::World &w,unsigned mark,double x,double y,double size) {   // mark as sedit::form_mark says it; false = a word stands there
    if(sedit::new_ship(mark)) {draw_mark(mark,x,y,size);return true;}
    if(mark>sedit::MarkOfShape) {if(const form_art::Cover *c=mark_cover(mark)) {draw_white(c->big,form_art::Big,x,y,size);return true;}}
    else if(mark && mark<sedit::FormPlaces) {
        faces_read::begin();
        if(InterlockedCompareExchange(&faces_read::form_icons,0,0)==1)if(const art::Image &i=faces_read::form_icon[mark];i.w) {const double k=size/std::max(i.w,i.h);blit(i.px.data(),static_cast<int>(i.w),static_cast<int>(i.h),x+(size-i.w*k)/2,y+(size-i.h*k)/2,i.w*k,i.h*k);return true;}
    }
    std::wstring s=mark && mark<sedit::FormPlaces?ship_words(w,mark,sedit::TextShipShort):std::wstring();if(s.empty())s=mark>=sedit::PictureFirst?L"없음":L"?";
    gfx::text(x,y,size,size,s,size<34?gfx::FTiny:gfx::FSmall,tone::Muted,true);return false;
}
static unsigned mark_now(unsigned n) {return sedit::form_mark(sedit::form_rules(),n);}
static void troop_picture(double x,double y,double size,uint32_t ink) {if(const form_art::Cover *c=mark_cover(sedit::MarkOfShape+1))draw_white(c->big,form_art::Big,x,y,size,ink);}   // of the button 「진형」 at the top
// ---- the screen: the list in the panel, the card, who uses it with the 상성 beside it, and what opens over them
constexpr double FormCardW=752,FormSideW=632,FormAllW=1396,FormFaceX=400,FormFaceY=320,FormFaceW=336,FormFaceH=440;
static void form_leave() {if(m.form_over==OvFiles || m.form_over==OvMark)photo::close();m.form_over=0;m.form_big=false;m.form_give=0;}
static void form_open(unsigned what) {if(m.form_over!=what && (m.form_over==OvFiles || m.form_over==OvMark))photo::close();m.form_over=what;m.form_of=m.formation;m.form_big=false;}
static bool first_name(const sedit::World &w,const sedit::Op &o,std::wstring &was);static void pad_surface(int x,int y);   // scenario_editor_presets.inl, scenario_editor_plates.inl
static std::wstring form_first(const sedit::World &w,unsigned n) {   // its name before every edit; of one of the player's what it has
    std::wstring s;return !sedit::own_form(n) && first_name(w,sedit::Op{sedit::OpKind::Text,n,sedit::TextShipName,0},s) && !s.empty()?s:ship_name(w,n);
}
struct FormUse {bool trait;unsigned who,place,form;};   // place 0: every place on the water (the ship of a trait)
static std::vector<FormUse> form_uses_all() {   // whatever stands in a place that is not the original's own
    std::vector<FormUse> v;const sedit::FormRules &r=sedit::form_rules();
    for(unsigned t=1;t<=sedit::LastTrait;++t) {
        for(unsigned i=0;i<sedit::LandPlaces;++i)if(const unsigned p=sedit::land_at(i),n=r.trait_land[t][p];n)v.push_back({true,t,p,n});
        if(r.trait[t])v.push_back({true,t,0,r.trait[t]});
    }
    for(unsigned f=1;f<=sedit::MaxForce;++f) {
        for(unsigned i=0;i<sedit::LandPlaces;++i)if(const unsigned p=sedit::land_at(i),n=r.land[f][p];n)v.push_back({false,f,p,n});
        for(unsigned s=0;s<sedit::ShipStages;++s)if(const unsigned n=r.stage[f][s];n)v.push_back({false,f,sedit::ShipFirst+s,n});
    }
    return v;
}
static bool form_stands_for(const FormUse &u,unsigned place) {return u.place==place || (!u.place && sedit::water_place(place));}
static std::wstring use_who(const sedit::World &w,const FormUse &u) {
    const std::wstring s=u.trait?sedit::trait_name(w,u.who):force_name(w,u.who);return !s.empty()?s:(u.trait?L"개성 #":L"세력 #")+std::to_wstring(u.who);
}
static std::wstring seat_name(const sedit::World &w,unsigned place) {return place?ship_name(w,place):std::wstring(L"모든 배");}
static std::vector<unsigned> form_order(const sedit::World &w,bool ships) {   // the player's own first, 육지, 배
    std::vector<unsigned> v;for(unsigned n=sedit::FirstOwnForm;n<=sedit::LastForm;++n)if(form_here(w,n))v.push_back(n);
    for(unsigned i=0;i<sedit::LandPlaces;++i)if(form_here(w,sedit::land_at(i)))v.push_back(sedit::land_at(i));
    if(ships)for(unsigned i=0;i<sedit::ShipKinds;++i)if(form_here(w,sedit::ship_at(i)))v.push_back(sedit::ship_at(i));
    return v;
}
static bool form_named(const sedit::World &w,unsigned n) {return ship_name(w,n)!=(L"새 "+ship_name(w,sedit::form_rules().defs[n].base)).substr(0,sedit::ShipNameChars);}
static bool form_valued(const sedit::World &w,unsigned n) {
    for(unsigned k=0;k<sedit::FormationFields;++k)if(ship_value(w,n,k)!=first_value(w,n,k))return true;
    return ship_def(w,n,sedit::ShipFieldReach)!=fixdefs::ship_first(w,n,sedit::ShipFieldReach);
}
// ---- small pictures: an arrow, a formation in a box, 「old ➜ new」
static void form_arrow(double x,double y,double w,double h,uint32_t c) {   // to the right, in the middle of the box
    using namespace gfx;const int x0=XP(x),x1=XP(x+w),mid=Y(y+h/2),half=X(std::min(h,w)*0.30),thick=std::max(1,X(1.5));const int head=x1-half-1;
    fill_dev(x0,mid-thick,head+1,mid+thick,c);for(int d=-half;d<=half;++d)fill_dev(head,mid+d,head+(half-std::abs(d))+1,mid+d+1,c);
}
static void struck_text(double x,double y,double w,double h,const std::wstring &t,unsigned face,uint32_t c) {   // what is replaced: with a line through it
    using namespace gfx;fit_text(x,y,w,h,t,face,c,DT_LEFT);const int wide=std::min(text_width(josa(t),face),X(w)),mid=Y(y+h/2)+X(1);fill_dev(XP(x),mid,XP(x)+wide,mid+std::max(1,line()),tone::On);
}
static void form_pill(const sedit::World &w,unsigned n,double x,double y,double wide,double h,bool old) {
    using namespace gfx;fill(x,y,wide,h,old?tone::PaperLow:tone::RowSel);frame(x,y,wide,h,old?tone::GoldDim:tone::Gold);double at=x+8;
    if(n) {const double side=std::min(28.0,h-4);draw_form_mark(w,mark_now(n),x+5,y+(h-side)/2,side);at=x+side+10;}
    if(old)struck_text(at,y,x+wide-6-at,h,seat_name(w,n),FSmall,tone::Muted);else fit_text(at,y,x+wide-6-at,h,ship_name(w,n),FSmall,tone::Title,DT_LEFT);
}
static void form_swap(const sedit::World &w,unsigned place,unsigned n,double x,double y,double wide,double h) {
    const double box=(wide-34)/2;form_pill(w,place,x,y,box,h,true);form_arrow(x+box+6,y,22,h,tone::Accent);form_pill(w,n,x+box+34,y,box,h,false);
}
// ---- pictures side by side in a box, with heads between them; the wheel moves a line
struct GridLine {std::wstring head;std::vector<unsigned> cells;};
static void grid_cells(std::vector<GridLine> &out,const std::vector<unsigned> &all,size_t across) {for(size_t i=0;i<all.size();i+=across)out.push_back({L"",std::vector<unsigned>(all.begin()+static_cast<long long>(i),all.begin()+static_cast<long long>(std::min(all.size(),i+across)))});}
template<class Draw> static void form_grid(unsigned lid,double x,double y,double w,double h,size_t across,double tall,const std::vector<GridLine> &lines,Draw &&draw) {
    using namespace gfx;constexpr double HeadH=28,Gap=6;fill(x,y,w,h,tone::Field);frame(x,y,w,h,tone::GoldDim);hot(x,y,w,h,HList,lid);
    const int count=static_cast<int>(lines.size());const auto high=[&](int i) {return lines[static_cast<size_t>(i)].cells.empty()?HeadH:tall+Gap;};
    int last=count;double room=h-8;while(last>0 && room-high(last-1)>=-0.01)room-=high(--last);   // the first line of the lowest view
    int &top=scroll[lid];
    if(reveal[lid]!=NoReveal) {for(int i=0;i<count;++i)for(const unsigned c:lines[static_cast<size_t>(i)].cells)if(static_cast<int>(c)==reveal[lid])top=i?i-1:0;reveal[lid]=NoReveal;}
    top=std::max(0,std::min(top,last));const double cell=(w-24-(static_cast<double>(across)-1)*Gap)/static_cast<double>(across);double at=y+4;
    for(int i=top;i<count && at+high(i)<=y+h-3;at+=high(i),++i) {
        const GridLine &l=lines[static_cast<size_t>(i)];if(l.cells.empty()) {text(x+8,at,w-30,HeadH,l.head,FSmall,tone::Gold);continue;}
        for(size_t k=0;k<l.cells.size();++k)draw(l.cells[k],x+6+static_cast<double>(k)*(cell+Gap),at+1,cell,tall);
    }
    if(last>0)scroll_bar(lid,x+w-11,y+4,h-8,top,count,count-last);
}
static void form_cell_box(double x,double y,double wide,double h,bool here,bool hv) {using namespace gfx;fill(x,y,wide,h,here?tone::RowSel:hv?tone::Strip:tone::Row);frame(x,y,wide,h,here?tone::Accent:hv?tone::White:tone::GoldDim,here || hv?2:1);}
// ---- the panel: new, 땅 / 배, the list, what holds for all
struct FormItem {std::wstring head;unsigned n;};
static std::vector<FormItem> form_items;   // as the list shows them: the arrow keys go through these
static std::wstring form_note(const sedit::World &w,unsigned n,const std::vector<FormUse> &all,bool &waits) {   // the line under a name
    std::wstring s;waits=false;
    if(sedit::own_form(n)) {
        for(unsigned i=0;i<sedit::LandPlaces;++i) {std::wstring who;for(const FormUse &u:all)if(u.form==n && u.place==sedit::land_at(i))who+=(who.empty()?L"":L", ")+use_who(w,u);if(!who.empty())s+=(s.empty()?L"":L" · ")+ship_name(w,sedit::land_at(i))+L" 대신 "+who;}
        waits=s.empty();return waits?std::wstring(L"아직 쓰는 곳 없음"):s;
    }
    const std::wstring first=form_first(w,n);s=first!=ship_name(w,n)?L"원래 "+first:sedit::ship_number(n)?std::wstring(sedit::new_ship(n)?L"새 배":L"원작 배"):std::wstring(L"원작 진형");
    std::vector<unsigned> by;for(const FormUse &u:all)if(form_stands_for(u,n) && std::find(by.begin(),by.end(),u.form)==by.end())by.push_back(u.form);
    for(size_t i=0;i<by.size();++i)s+=(i?L", ":L" · 바꿈: ")+ship_name(w,by[i]);
    return s;
}
static void form_panel(const sedit::World &w) {
    using namespace gfx;if(!form_here(w,m.formation))m.formation=1;
    const bool sea=sedit::ship_number(m.formation);const unsigned room=free_form();const double floor=screen_height()-20;
    {const Why why(L"새 진형 100개를 모두 썼습니다. 안 쓰는 새 진형을 지우면 다시 만들 수 있습니다.");button(24,68,432,36,L"+ 새 진형 만들기",HAct,ActFormStart,room!=0,false,SPrimary);if(m.form_over==OvStart)chosen_spot(HAct,ActFormStart);}
    button(grid_x(2,0),112,grid_w(2),32,L"땅에서 쓰는 진형",HAct,ActFormLand,true,!sea);button(grid_x(2,1),112,grid_w(2),32,L"배",HAct,ActFormSea,true,sea);
    search_box(LFormList,24,152,432);
    std::vector<FormItem> list;const auto add=[&](const wchar_t *head,const std::vector<unsigned> &v) {
        std::vector<Row> rows;for(const unsigned n:v) {Row r;r.text=ship_name(w,n);r.key=r.text+L" "+form_first(w,n);r.value=static_cast<int>(n);r.order=n;rows.push_back(r);}
        filter_rows(LFormList,rows);if(rows.empty())return;
        list.push_back({head+(L" "+std::to_wstring(rows.size()))+L"개",0});for(const Row &r:rows)list.push_back({L"",static_cast<unsigned>(r.value)});
    };
    std::vector<unsigned> own,land,ships;for(const unsigned n:form_order(w,true))(sedit::own_form(n)?own:sedit::ship_number(n)?ships:land).push_back(n);
    if(sea)add(L"배",ships);else {add(L"내가 만든 진형",own);add(L"원작 진형",land);}
    const std::vector<FormUse> uses=form_uses_all();
    const double Top=190,Low=floor-118,Tall=sea?66:46;   // a ship has its values under its name, as the page before had them side by side
    const int visible=static_cast<int>((Low-Top-4)/Tall),count=static_cast<int>(list.size());int &top=scroll[LFormList];
    if(reveal[LFormList]!=NoReveal) {for(int i=0;i<count;++i)if(static_cast<int>(list[static_cast<size_t>(i)].n)==reveal[LFormList]) {if(i<top)top=std::max(0,i-1);else if(i>=top+visible)top=i-visible+1;}reveal[LFormList]=NoReveal;}
    top=std::max(0,std::min(top,count-visible));fill(24,Top,432,Low-Top,tone::Field);frame(24,Top,432,Low-Top,tone::GoldDim);hot(24,Top,432,Low-Top,HList,LFormList);
    for(int i=0;i<visible && top+i<count;++i) {
        const FormItem &it=list[static_cast<size_t>(top+i)];const double y=Top+2+i*Tall;
        if(!it.n) {fill(26,y+Tall-2,428,1,tone::GoldDim);text(36,y+12,400,30,it.head,FSmall,tone::Gold);continue;}
        const bool here=it.n==m.formation,hv=hovering(HForm,it.n);const double wide=count>visible?410:424;bool waits=false;const std::wstring note=form_note(w,it.n,uses,waits);
        if(here)plate(28,y+1,wide,Tall-2,tone::On,tone::On2,tone::OnEdge);else fill(28,y+1,wide,Tall-2,hv?tone::RowSel:tone::Row);
        draw_form_mark(w,mark_now(it.n),34,y+5,36);const unsigned shape=form_shape_now(it.n);const double right=shape?28+wide-74:28+wide-8;if(shape)draw_shape(shape,right,y+4,68,38.25);
        fit_text(80,y+2,right-84,24,ship_name(w,it.n),FBody,here?tone::OnInk:tone::Text,DT_LEFT);fit_text(80,y+24,right-84,20,note,FTiny,here?tone::OnInk:waits?tone::Accent:tone::Muted,DT_LEFT);
        if(sea) {   // all of them beside each other
            static const wchar_t *const heads[sedit::FormationFields]={L"기동",L"공군",L"공성",L"파성",L"방어"};
            for(unsigned k=0;k<sedit::FormationFields;++k) {const unsigned v=ship_value(w,it.n,k);text(80+k*50.0,y+44,50,20,heads[k]+(L" "+std::to_wstring(v)),FTiny,here?tone::OnInk:v!=first_value(w,it.n,k)?tone::Gold:tone::Text,DT_LEFT);}
            text(332,y+44,44,20,reach_words(ship_def(w,it.n,sedit::ShipFieldReach)),FTiny,here?tone::OnInk:tone::Text,DT_LEFT);if(ship_def(w,it.n,sedit::ShipFieldRapid))text(378,y+44,56,20,L"격류",FTiny,here?tone::OnInk:tone::Text,DT_LEFT);
        }
        hot(28,y+1,wide,Tall-2,HForm,it.n);if(here)chosen_spot(HForm,it.n);
    }
    if(count>visible)scroll_bar(LFormList,446,Top+4,Low-Top-8,top,count,visible);
    if(list.empty())para(36,Top+12,408,48,L"맞는 진형이 없습니다. 위의 찾기 칸을 비우세요.",FSmall,tone::Muted);
    form_items.swap(list);
    unsigned turned=0;for(const unsigned n:form_order(w,true))turned+=!face_plain(n).empty();
    const double y=Low+8;text(24,y,432,24,L"방향이 있는 진형 "+std::to_wstring(turned)+L"개",FBody,tone::Title);
    {const Why why(L"값을 정하지 않은 진형이 없습니다.");button(grid_x(2,0),y+28,grid_w(2),30,L"모두 추천값",HAct,ActFaceTableAll,!face_untold().empty(),false,SPlain,FSmall);}
    {const Why why(L"모든 진형이 이미 원작과 같습니다.");button(grid_x(2,1),y+28,grid_w(2),30,L"모두 원작과 같게",HAct,ActFacePlainAll,face_told(),false,SPlain,FSmall);}
    std::wstring trouble;if(!facing::works())trouble=L"다른 모드가 전투 자리를 쓰고 있어 방향이 지금은 게임에 듣지 않습니다. 고친 값은 시나리오에 남습니다.";
    else if(!ships::matchup_works())trouble=L"다른 모드가 피해 계산 자리를 쓰고 있어 상성이 지금은 게임에 듣지 않습니다. 고친 값은 시나리오에 남습니다.";
    para(24,y+64,432,46,trouble.empty()?std::wstring(L"진형은 이 시나리오와 그 세이브에만 저장됩니다. 방향은 처음에 모두 원작과 같습니다."):trouble,FTiny,trouble.empty()?tone::Muted:tone::Gold);
}
static void form_step(int d) {   // the arrow keys
    int at=-1;const int count=static_cast<int>(form_items.size());for(int i=0;i<count;++i)if(form_items[static_cast<size_t>(i)].n==m.formation)at=i;
    for(int i=at+d;i>=0 && i<count;i+=d)if(const unsigned n=form_items[static_cast<size_t>(i)].n) {m.formation=n;reveal[LFormList]=static_cast<int>(n);return;}
}
// ---- the card
static void form_steps(const sedit::World &w,unsigned n,bool used) {   // the five things to do, a tick on what is done. A press goes there
    using namespace gfx;struct Step {const wchar_t *word;bool done;unsigned id,arg;bool open;};
    const Step steps[5]={{L"이름",form_named(w,n),HName,(static_cast<unsigned>(TfText)<<8)|sedit::TextShipName,false},{L"그림",sedit::form_rules().defs[n].mark!=0,HAct,ActFormMark,m.form_over==OvMark},{L"부대 모양",form_shape_now(n)!=0,HAct,ActFormShape,m.form_over==OvShape},
        {L"능력",form_valued(w,n),HName,(static_cast<unsigned>(TfNum)<<24)|0x600u,false},{L"누가 쓰나",used,HAct,ActFormGiveTrait,false}};
    const double wide=(720-4*8)/5.0;
    for(unsigned k=0;k<5;++k) {
        const Step &one=steps[k];const double x=16+k*(wide+8);const bool hv=hovering(one.id,one.arg);
        if(one.done)plate(x,12,wide,32,tone::Made,tone::Made,hv?tone::White:tone::MadeEdge,hv?2:1);else {fill(x,12,wide,32,hv?tone::RowSel:tone::Paper);frame(x,12,wide,32,hv?tone::White:tone::Gold,hv?2:1);}
        if(one.open) {frame(x-2,10,wide+4,36,tone::Accent,2);chosen_spot(one.id,one.arg);}
        text(x+4,12,wide-8,32,(one.done?L"✓ ":L"")+std::wstring(one.word),FSmall,one.done?tone::MadeInk:tone::Accent,DT_CENTER);hot(x,12,wide,32,one.id,one.arg);
    }
}
static void form_seat(const sedit::World &w,unsigned n,const std::vector<FormUse> &uses) {   // whose place it takes: old ➜ new, and who
    using namespace gfx;constexpr double Y0=112,H=56;const bool own=sedit::own_form(n);fill(16,Y0,720,H,tone::PaperLow);
    std::vector<std::pair<unsigned,unsigned>> seats;for(const FormUse &u:uses)if(own?u.form==n:form_stands_for(u,n) || u.form==n) {const std::pair<unsigned,unsigned> p{u.place,u.form};if(std::find(seats.begin(),seats.end(),p)==seats.end())seats.push_back(p);}
    if(seats.empty()) {
        frame(16,Y0,720,H,own?tone::Accent:tone::GoldDim);
        if(!own) {para(28,Y0+8,696,H-10,sedit::ship_number(n)?L"배는 세력의 수군육성 단계나 개성에 정합니다. 이 배의 자리에 다른 배를 쓰는 곳은 아직 없습니다.":L"이 진형을 배운 무장이 씁니다. 이 자리에 다른 진형을 쓰는 곳은 아직 없습니다.",FSmall,tone::Muted);return;}
        frame(28,Y0+13,136,30,tone::Gold);text(30,Y0+13,132,30,L"어느 원작 진형?",FSmall,tone::Accent,DT_CENTER);form_arrow(170,Y0+13,22,30,tone::Accent);form_pill(w,n,198,Y0+13,136,30,false);
        para(344,Y0+6,250,H-8,L"새 진형은 원작 진형 하나의 자리에 들어갑니다. 자리를 정하면 게임에 나옵니다.",FTiny,tone::Text);
        button(606,Y0+11,120,34,L"자리 정하기",HAct,ActFormGiveTrait,true,false,SPrimary);return;
    }
    frame(16,Y0,720,H,tone::Gold);const size_t fit_in=std::min<size_t>(seats.size(),2);const double wide=fit_in==1?300:250,cell=fit_in==1?708:354;
    for(size_t i=0;i<fit_in;++i) {
        std::wstring who;for(const FormUse &u:uses)if(u.place==seats[i].first && u.form==seats[i].second)who+=(who.empty()?L"":L", ")+use_who(w,u)+(u.trait?L" 개성":L" 세력");
        const double x=24+static_cast<double>(i)*cell;form_swap(w,seats[i].first,seats[i].second,x,Y0+(fit_in==1?13:4),wide,30);
        if(fit_in==1)fit_text(x+wide+14,Y0+4,cell-wide-26,48,who,FSmall,tone::Text,DT_LEFT);else fit_text(x,Y0+34,cell-12,20,who+(i+1==fit_in && seats.size()>fit_in?L" · 그 밖에 "+std::to_wstring(seats.size()-fit_in)+L"곳":L""),FTiny,tone::Muted,DT_LEFT);
    }
}
static void form_slots(const sedit::World &w,unsigned n) {   // its picture and the model on the map
    using namespace gfx;constexpr double Y0=228,H=84;const bool own=sedit::own_form(n),ship=sedit::ship_number(n);const unsigned shape=form_shape_now(n);
    for(unsigned k=0;k<2;++k) {
        const double x=16+k*364.0;const unsigned act_=k?ActFormShape:ActFormMark;const bool hv=own && hovering(HAct,act_);
        fill(x,Y0,356,H,hv?tone::RowSel:own?tone::Row:tone::PaperLow);frame(x,Y0,356,H,hv?tone::White:own?tone::Gold:tone::GoldDim,hv?2:1);
        if(!k) {fill(x+8,Y0+8,68,68,tone::Field);draw_form_mark(w,mark_now(n),x+11,Y0+11,62);}
        else if(shape)draw_shape(shape,x+6,Y0+5,132,74.25);else {fill(x+8,Y0+8,120,68,tone::Field);text(x+8,Y0+8,120,68,ship?L"배":L"원작 병사",FSmall,tone::Muted,DT_CENTER);}
        const double tx=x+(k?146:88),tw=x+350-tx;text(tx,Y0+6,tw,26,k?L"부대 모양":L"그림",FBody,tone::Text);
        text(tx,Y0+30,tw,22,k?ship?L"이 배의 모형":L"지도에서 보이는 모형":L"출진 창, 목록, 깃발",FTiny,tone::Muted);
        fit_text(tx,Y0+52,tw,24,!own?std::wstring(k?ship?L"정해져 있습니다":L"원작 병사":ship?L"정해진 그림":L"원작 그림"):k?shape_name(shape)+L"   바꾸기 ▶":mark_words(w,sedit::form_rules().defs[n].mark)+L"   바꾸기 ▶",FSmall,own?tone::Accent:tone::Muted,DT_LEFT);
        if(own)hot(x,Y0,356,H,HAct,act_);
    }
}
static void form_card(const sedit::World &w) {
    using namespace gfx;const unsigned n=m.formation;const About about(AbFormation,n);const bool own=sedit::own_form(n),ship=sedit::ship_number(n);const std::vector<FormUse> uses=form_uses_all();
    bool used=false;for(const FormUse &u:uses)used=used || u.form==n;
    if(own)form_steps(w,n,used);
    else {
        para(16,8,ship?720:510,40,ship?L"배입니다. 이름, 설명, 능력, 방향, 상성을 바로 고칠 수 있습니다. 그림과 모형은 정해져 있습니다.":L"원작 진형입니다. 이름, 설명, 능력, 방향, 상성을 바로 고칠 수 있습니다. 그림과 모형도 바꾸려면 베껴서 새 진형을 만드세요.",FTiny,tone::Muted);
        if(!ship) {const Why why(L"새 진형 100개를 모두 썼습니다. 안 쓰는 새 진형을 지우세요.");button(536,12,200,32,L"베껴서 새 진형 만들기",HName,(static_cast<unsigned>(TfFormFrom)<<8)|n,free_form()!=0,false,SPlain,FSmall);}
    }
    const std::wstring first=own?std::wstring():form_first(w,n);const bool renamed=!own && (written_by_hand(sedit::TextShipName,n) || written_by_hand(sedit::TextShipShort,n));
    text(16,48,250,20,!own && first!=ship_name(w,n)?L"이름 (6자까지) · 원래 "+first:std::wstring(L"이름 (6자까지)"),FTiny,tone::Muted);text(274,48,90,20,L"짧은 이름 (2자)",FTiny,tone::Muted);
    text_box(16,68,250,36,TfText,sedit::TextShipName,ship_words(w,n,sedit::TextShipName),L"이름을 쓰세요");text_box(274,68,80,36,TfText,sedit::TextShipShort,ship_words(w,n,sedit::TextShipShort),L"2자");
    if(own) {const Why why(L"새 진형 100개를 모두 썼습니다. 안 쓰는 새 진형을 지우세요.");button(362,68,119,36,L"베껴서 새로",HName,(static_cast<unsigned>(TfFormFrom)<<8)|n,free_form()!=0,false,SPlain,FSmall);}
    else {const Why why(L"이미 원래 이름입니다.");button(362,68,119,36,L"원래 이름으로",HAct,ActFormNameBack,renamed,false,SPlain,FSmall);}
    {const Why why(L"이미 처음 값입니다.");button(489,68,119,36,L"처음대로",HAct,ActFormationReset,ship_changed(w,n),false,SPlain,FSmall);}
    if(own)button(616,68,120,36,L"지우기",HAct,ActFormDrop,true,false,SDanger,FSmall);
    form_seat(w,n,uses);
    long_box(176,44,sedit::TextShipDesc,ship_words(w,n,sedit::TextShipDesc),L"설명을 쓰려면 누르세요 (40자). 진형 위에 마우스를 올리면 나옵니다.",16,720);
    form_slots(w,n);
    text(16,320,60,28,L"능력",FHead,tone::Title);text(84,322,300,26,L"노란 줄 = "+(own?ship_name(w,sedit::form_rules().defs[n].base)+L"의 값":std::wstring(L"원래 값")),FTiny,tone::Muted);
    for(unsigned k=0;k<sedit::FormationFields;++k) {
        const double y=352+k*33.0;const unsigned v=ship_value(w,n,k),o=first_value(w,n,k),most=std::max(1u,caps::limit(k));
        num_stepper(16,y,sedit::formation_field(k).label,v,1,caps::limit(k),0x600+k,true,52);
        fill(212,y+8,88,12,tone::Field);fill(212,y+8,88.0*std::min(v,most)/most,12,tone::KindCity);fill(212+86.0*std::min(o,most)/most,y+4,2,20,tone::Accent);
        text(306,y,46,28,L"처음 "+std::to_wstring(o),FTiny,v!=o?tone::Gold:tone::Muted);text(350,y,46,28,L"최대 "+std::to_wstring(caps::limit(k)),FTiny,tone::Muted,DT_RIGHT);
    }
    double y=520;text(16,y,52,30,L"사거리",FSmall,tone::Muted);
    if(own || ship) {const unsigned reach=ship_def(w,n,sedit::ShipFieldReach);for(unsigned i=0;i<=sedit::ShipReachMost;++i)button(72+i*68.0,y,60,30,reach_words(i),HAct,ActFormReachTo0+i,true,reach==i,SPlain,FSmall);}
    else text(72,y,324,30,reach_words(ship_def(w,n,sedit::ShipFieldReach))+L"  (새 진형으로 베끼면 바꿀 수 있습니다)",FTiny,tone::Muted);
    y+=36;
    if(ship) {const bool rapid=ship_def(w,n,sedit::ShipFieldRapid)!=0;text(16,y,52,30,L"격류",FSmall,tone::Muted);button(72,y,196,30,rapid?L"지나갑니다":L"지나가지 못합니다",HAct,ActFormRapid,true,rapid,SPlain,FSmall);y+=36;}
    std::vector<std::pair<std::wstring,bool>> notes;   // what is wrong now first
    if((own || ship) && ship_def(w,n,sedit::ShipFieldReach)==sedit::ShipReachMost)if(const wchar_t *why=reach_trouble())notes.push_back({why,true});
    if(own)if(const wchar_t *why=shape_trouble(form_shape_now(n)))notes.push_back({why,true});
    if(!caps::raised())notes.push_back({L"상한을 올리는 연결이 막혀 원작 상한까지만 쓸 수 있습니다.",true});
    facing::Own o;const facing::Rule *r=face_rule(n,o);
    if(r)notes.push_back({o.plain?L"방향은 원작과 같습니다. 둘레의 적을 모두 공격하고, 지도에 색 표시도 나오지 않습니다.":L"방향은 부대끼리의 보통 공격에만 듣습니다. 지도에서 부대에 마우스를 올리면 색이 보입니다.",false});
    notes.push_back({own?L"전법, 지형 보너스, 시정 효과는 대신하는 원작 진형을 따릅니다.":ship?L"전법은 그 단계의 원작 배를 따릅니다. 수송 부대는 언제나 원작의 배를 탑니다.":L"고친 값은 이 시나리오에서 이 진형을 쓰는 모든 부대에 듣습니다.",false});
    notes.push_back({L"숫자를 누르면 직접 씁니다. Shift를 누른 채 − +를 누르면 10씩 바뀝니다.",false});
    for(const auto &t:notes) {const double high=para_height(376,josa(t.first),FTiny)+2;if(y+high>758)break;para(16,y,376,high,t.first,FTiny,t.second?tone::Gold:tone::Muted);y+=high+5;}
}
static void form_front() {   // 앞·옆·뒤: its own picture, so that the cursor over the cells draws nothing else anew
    using namespace gfx;const unsigned n=m.formation;const About about(AbFormation,n);facing::Own o;const facing::Rule *r=face_rule(n,o);
    text(0,0,52,30,L"방향",FHead,tone::Title);if(!r) {para(0,40,FormFaceW,60,L"이 진형에는 앞·옆·뒤가 없습니다.",FSmall,tone::Muted);return;}
    static const wchar_t *const tools[4]={L"공격",L"앞",L"옆",L"뒤"};static constexpr double wide[4]={54,38,38,38};double x=54;
    for(unsigned k=0;k<4;++k) {button(x,0,wide[k],30,tools[k],HAct,ActFaceTool0+k,true,m.face_tool==k,SPlain,FSmall);x+=wide[k]+4;}
    button(x+4,0,FormFaceW-x-4,30,L"좌우 함께",HAct,ActFaceMirror,true,m.face_mirror,SPlain,FSmall);
    text(0,32,FormFaceW,20,L"위가 앞입니다. 밝은 칸의 적만 공격합니다.",FTiny,tone::Muted,DT_CENTER);
    static constexpr uint32_t on[3]={rgb24(0x5F,0xC0,0x72),rgb24(0xF0,0xB4,0x3C),rgb24(0xE8,0x6A,0x58)},off[3]={rgb24(0x25,0x40,0x2C),rgb24(0x48,0x3A,0x1E),rgb24(0x48,0x27,0x25)};static const wchar_t *const names[3]={L"앞",L"옆",L"뒤"};
    constexpr double R=23.5,High=R*1.7320508,Cx=FormFaceW/2,Cy=198;static constexpr int dq[6]={0,1,1,0,-1,-1},dr[6]={-1,0,1,1,0,-1};
    hexagon(Cx,Cy,R-1.5,tone::Gold);text(Cx-R,Cy-16,R*2,32,L"▲",FBody,tone::GoInk,DT_CENTER);
    for(int ring=1;ring<=facing::Rings;++ring) {
        int q=0,row=-ring;
        for(int i=0;i<6*ring;++i) {
            const int cell=facing::slot(ring,i);const double cx=Cx+q*1.5*R,cy=Cy+(row-q*0.5)*High;const unsigned z=r->zone[cell]=='s'?1u:r->zone[cell]=='r'?2u:0u;const bool hit=r->attack[cell]=='1',hv=hovering(HAct,ActFaceCell0+static_cast<unsigned>(cell));
            if(hv || hit)hexagon(cx,cy,R-0.5,hv?tone::White:tone::Title);
            hexagon(cx,cy,R-(hv || hit?3.0:1.5),hit?on[z]:off[z]);text(cx-R*0.7,cy-14,R*1.4,28,names[z],FSmall,hit?tone::GoInk:tone::Muted,DT_CENTER);
            hot(cx-R*0.72,cy-High*0.48,R*1.44,High*0.96,HAct,ActFaceCell0+static_cast<unsigned>(cell));
            const int side=(i/ring+2)%6;q+=dq[side];row+=dr[side];
        }
    }
    static const wchar_t *const heads[2]={L"옆에서 맞으면",L"뒤에서 맞으면"};
    for(unsigned k=0;k<2;++k) {
        const unsigned v=k?r->rear:r->side;const double y=346+k*31.0;num_stepper(0,y,heads[k],v,1,facing::ShareMost,FaceArg+k,true,92);
        text(232,y,FormFaceW-232,28,L"%  300 → "+std::to_wstring(facing::hurt(300,static_cast<int>(v),0))+L"명",FTiny,v!=100?tone::Gold:tone::Muted);
    }
    {const Why why(L"이미 원작과 같습니다.");button(0,410,164,30,L"원작과 같게",HAct,ActFacePlain,!face_plain(n).empty(),false,SPlain,FSmall);}
    {const Why why(L"이미 추천값입니다.");button(172,410,164,30,L"추천값 넣기",HAct,ActFaceTable,!face_table(n).empty(),false,SPlain,FSmall);}
}
// ---- the right side: who uses it
enum UseAct:unsigned {UsePlace=0,UseWho,UseAll,UseOut,UseOpen};
static unsigned use_arg(const FormUse &u,unsigned what) {return what|(u.place<<3)|(u.trait?1u<<8:0u)|(u.who<<9);}
static FormUse use_of(unsigned arg) {FormUse u{(arg>>8&1u)!=0,arg>>9,arg>>3&31u,0};const sedit::FormRules &r=sedit::form_rules();
    if(u.trait) {if(u.who && u.who<=sedit::LastTrait && u.place<sedit::FormPlaces)u.form=u.place?r.trait_land[u.who][u.place]:r.trait[u.who];}
    else if(u.who && u.who<=sedit::MaxForce && u.place<sedit::FormPlaces)u.form=sedit::water_place(u.place)?r.stage[u.who][u.place-sedit::ShipFirst]:r.land[u.who][u.place];
    return u;}
static std::vector<uint8_t *> form_knowers(const sedit::World &w,const FormUse &u) {   // the officers who bring it to the field: the holders of the trait, or those of the force who have learned the place
    std::vector<uint8_t *> v;
    sedit::each_person(w,[&](unsigned,uint8_t *p) {
        if(u.trait) {if(officer_has(p,u.who))v.push_back(p);return;}
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st<sedit::StRuler || st>sedit::StPlain || sedit::person_force_of(w,p)!=u.who)return;
        if(!sedit::land_place(u.place) || (sedit::field<uint32_t>(p,0x12C)>>u.place&1u))v.push_back(p);
    });
    return v;
}
static std::wstring some_names(const std::vector<uint8_t *> &v,size_t most) {
    std::wstring s;for(size_t i=0;i<v.size() && i<most;++i)s+=(i?L", ":L"")+person_name_of(v[i]);return v.size()>most?s+L" 외 "+std::to_wstring(v.size()-most)+L"명":s;
}
static std::wstring use_line(const sedit::World &w,const FormUse &u) {
    const std::vector<uint8_t *> v=form_knowers(w,u);
    if(u.trait) {
        if(v.empty())return L"이 개성을 가진 무장이 없습니다. 「무장 정하기」를 누르세요.";
        const size_t not_yet=sedit::land_place(u.place)?static_cast<size_t>(std::count_if(v.begin(),v.end(),[&](uint8_t *p) {return !(sedit::field<uint32_t>(p,0x12C)>>u.place&1u);})):0u;
        return L"무장: "+some_names(v,not_yet?1:3)+(not_yet?L" ("+std::to_wstring(not_yet)+L"명은 「"+ship_name(w,u.place)+L"」을(를) 모름)":std::wstring());
    }
    if(sedit::water_place(u.place))return std::wstring(L"수군육성 ")+stage_level(u.place-sedit::ShipFirst)+L"부터";
    return L"「"+ship_name(w,u.place)+L"」을(를) 배운 무장 "+(v.empty()?std::wstring(L"0명"):std::to_wstring(v.size())+L"명: "+some_names(v,2));
}
static void form_users(const sedit::World &w,double top,double high) {
    using namespace gfx;const unsigned n=m.formation;const bool own=sedit::own_form(n),ship=sedit::ship_number(n);const About about(AbFormation,n);
    text(16,top,180,34,L"누가 쓰나",FHead,tone::Title);
    button(352,top,128,34,L"+ 개성에 주기",HAct,ActFormGiveTrait,true,false,SAdd,FSmall);button(488,top,128,34,L"+ 세력에 주기",HAct,ActFormGiveForce,true,false,SAdd,FSmall);
    std::vector<FormUse> list;const std::vector<FormUse> all=form_uses_all();for(const FormUse &u:all)if(u.form==n)list.push_back(u);const size_t mine=list.size();
    if(!own)for(const FormUse &u:all)if(u.form!=n && form_stands_for(u,n))list.push_back(u);
    const double Y0=top+42,H=high-42;constexpr double Tall=68;const int visible=static_cast<int>(H/Tall),count=static_cast<int>(list.size());int &at=scroll[LFormUses];at=std::max(0,std::min(at,count-visible));
    hot(16,Y0,600,H,HList,LFormUses);
    if(list.empty()) {
        fill(16,Y0,600,64,tone::PaperLow);frame(16,Y0,600,64,own?tone::Accent:tone::GoldDim);
        para(28,Y0+8,576,50,own?L"아직 게임에 나오지 않습니다. 개성이나 세력에 주면 그 부대가 원작 진형 대신 이 진형을 씁니다.":ship?L"이 배는 원작대로 수군육성 단계에 따라 나옵니다. 세력이나 개성에 주면 다른 단계에서도 탑니다.":L"이 진형을 배운 무장이 원작대로 씁니다. 다른 원작 진형의 자리에 이 진형을 줄 수도 있습니다.",FSmall,own?tone::Text:tone::Muted);
        return;
    }
    const double wide=count>visible?582:600;
    for(int i=0;i<visible && at+i<count;++i) {
        const FormUse &u=list[static_cast<size_t>(at+i)];const double y=Y0+i*Tall;const bool other=static_cast<size_t>(at+i)>=mine;
        fill(16,y,wide,Tall-6,tone::Row);fill(16,y,4,Tall-6,u.trait?tone::TraitEdge:tone::KindForce);text(26,y+3,36,28,u.trait?L"개성":L"세력",FTiny,u.trait?tone::KindTrait:tone::KindForce);
        fit_text(64,y+3,138,28,use_who(w,u),FBody,tone::Text,DT_LEFT);form_swap(w,u.place,u.form,206,y+3,wide-198,27);
        const double bx=16+wide-6;double x=bx-48;button(x,y+33,48,26,L"빼기",HFormUse,use_arg(u,UseOut),true,false,SPlain,FTiny);
        x-=108;button(x,y+33,104,26,L"진형 모두 보기",HFormUse,use_arg(u,UseAll),true,false,SPlain,FTiny);
        if(other) {x-=88;button(x,y+33,84,26,L"진형 열기",HFormUse,use_arg(u,UseOpen),true,false,SPlain,FTiny);}
        else {if(u.trait) {x-=88;button(x,y+33,84,26,L"무장 정하기",HFormUse,use_arg(u,UseWho),true,false,SPlain,FTiny);}if(u.place) {x-=88;button(x,y+33,84,26,L"자리 바꾸기",HFormUse,use_arg(u,UsePlace),true,false,SPlain,FTiny);}}
        fit_text(26,y+33,x-32,26,use_line(w,u),FTiny,tone::Muted,DT_LEFT);
    }
    if(count>visible)scroll_bar(LFormUses,606,Y0,visible*Tall-6,at,count,visible);
}
// ---- 상성: beside it both ways round, and the whole table
static int match_side(unsigned a,unsigned d) {   // 1 = more is lost than in the original, -1 = less
    const sedit::FormRules &r=sedit::form_rules();const double v=300.0*sedit::match_value(r,a,d,sedit::MatchShare)/100+sedit::match_value(r,a,d,sedit::MatchMore)-static_cast<double>(sedit::match_value(r,a,d,sedit::MatchLess));return v>300?1:v<300?-1:0;
}
static void match_cell(unsigned a,unsigned d,double x,double y,double wide,double h,bool here,bool dot) {
    using namespace gfx;const unsigned arg=(a<<8)|d;const std::wstring said=match_line(a,d);const int side=match_side(a,d);const bool hv=hovering(HFormPair,arg);
    fill(x,y,wide,h,side>0?rgb24(0x1D,0x4B,0x31):side<0?rgb24(0x58,0x27,0x24):tone::Row);frame(x,y,wide,h,here?tone::Accent:hv?tone::White:tone::GoldDim,here || hv?2:1);
    fit_text(x+3,y,wide-6,h,said.empty()?std::wstring(dot?L"·":L"원작대로"):said,said.empty() && !dot?FTiny:FSmall,said.empty()?tone::Muted:tone::Text,DT_CENTER);hot(x,y,wide,h,HFormPair,arg);if(here)chosen_spot(HFormPair,arg);
}
static void match_edit(const sedit::World &w,unsigned a,unsigned d,double x,double y,double wide,unsigned about_id,unsigned arg,unsigned plain) {   // the three numbers of one pair, attacker a
    using namespace gfx;const sedit::FormRules &r=sedit::form_rules();fill(x,y,wide,104,tone::PaperLow);frame(x,y,wide,104,tone::Accent);const About about(AbFormation,about_id);
    const std::wstring line=L"「"+ship_name(w,a)+L"」이(가) 「"+ship_name(w,d)+L"」을(를) 칠 때";
    fit_text(x+10,y+4,wide-20,28,line,FBody,tone::Accent,DT_LEFT);static const wchar_t *const heads[sedit::MatchKinds]={L"비율 %",L"더하기",L"빼기"};static constexpr double lw[3]={50,46,32};double at=x+10;
    for(uint32_t k=0;k<sedit::MatchKinds;++k) {num_stepper(at,y+34,heads[k],sedit::match_value(r,a,d,k),0,sedit::match_most(k),arg+k,true,lw[k]);at+=lw[k]+148;}
    text(x+10,y+70,wide-260,26,L"300명이 줄던 것이 이제 "+std::to_wstring(sedit::matched(r,a,d,300,0))+L"명이 줍니다.",FSmall,tone::Text);
    const Why why(L"이미 원작대로입니다.");button(x+wide-134,y+68,124,28,L"이 칸 원작대로",HAct,plain,!match_plain(a,d).empty(),false,SPlain,FTiny);
}
static void form_matches(const sedit::World &w,double top,double high) {
    using namespace gfx;const unsigned n=m.formation;const About about(AbFormation,n);
    text(16,top,60,32,L"상성",FHead,tone::Title);text(78,top,250,32,L"초록 = 피해가 늘어남, 빨강 = 줄어듦",FTiny,tone::Muted);
    {const Why why(L"이 진형에 정한 상성이 없습니다.");button(334,top,150,32,L"상성 모두 지우기",HAct,ActMatchPlainAll,!match_plain_all(n).empty(),false,SPlain,FSmall);}button(492,top,124,32,L"표 크게 보기",HAct,ActFormBig,true,false,SPlain,FSmall);
    text(26,top+34,180,22,L"상대 진형",FTiny,tone::Muted);text(208,top+34,192,22,L"이 진형이 칠 때",FTiny,tone::Muted,DT_CENTER);text(404,top+34,192,22,L"이 진형이 맞을 때",FTiny,tone::Muted,DT_CENTER);
    const std::vector<unsigned> all=form_order(w,true);if(m.match_with && std::find(all.begin(),all.end(),m.match_with)==all.end())m.match_with=0;
    const double Y0=top+58,H=high-58-112;constexpr double Tall=32;const int visible=static_cast<int>(H/Tall),count=static_cast<int>(all.size());int &at=scroll[LFormMatch];
    if(reveal[LFormMatch]!=NoReveal) {for(int i=0;i<count;++i)if(static_cast<int>(all[static_cast<size_t>(i)])==reveal[LFormMatch])at=i-1;reveal[LFormMatch]=NoReveal;}
    at=std::max(0,std::min(at,count-visible));fill(16,Y0,600,visible*Tall+4,tone::Field);hot(16,Y0,600,visible*Tall+4,HList,LFormMatch);
    for(int i=0;i<visible && at+i<count;++i) {
        const unsigned k=all[static_cast<size_t>(at+i)];const double y=Y0+2+i*Tall;draw_form_mark(w,mark_now(k),22,y+2,26);fit_text(56,y,148,Tall-2,ship_name(w,k),FSmall,k==n?tone::Accent:tone::Text,DT_LEFT);
        match_cell(n,k,208,y+1,192,Tall-3,k==m.match_with && !m.match_takes,false);match_cell(k,n,404,y+1,192,Tall-3,k==m.match_with && m.match_takes,false);
    }
    if(count>visible)scroll_bar(LFormMatch,606,Y0+2,visible*Tall,at,count,visible);
    const double E=top+high-104;
    if(m.match_with) {const MatchPair p=match_pair(n,m.match_with,m.match_takes);match_edit(w,p.a,p.d,16,E,600,n,MatchArg+(m.match_with<<3)+(m.match_takes?4u:0u),ActMatchPlain);}
    else {fill(16,E,600,104,tone::PaperLow);frame(16,E,600,104,tone::GoldDim);para(28,E+10,576,84,L"고칠 칸을 누르세요. 비율은 원작 피해의 몇 %인지, 더하기와 빼기는 병사 몇 명인지입니다. 맞은 부대는 적어도 1명을 잃습니다. 부대끼리의 보통 공격에만 듣고 전법에는 듣지 않습니다.",FSmall,tone::Muted);}
}
static void form_side(const sedit::World &w,double high) {const double part=std::max(290.0,(high-768)*0.4+290);form_users(w,12,part);gfx::fill(16,part+18,600,1,tone::GoldDim);form_matches(w,part+28,high-part-40);}
static void form_table(const sedit::World &w,double high) {   // every pair: the row strikes, the column is struck
    using namespace gfx;const About about(AbFormation,m.formation);
    text(20,10,120,38,L"상성표",FTitle,tone::Title);text(150,12,560,36,L"왼쪽 진형이 위쪽 진형을 칠 때입니다. 점은 원작 그대로입니다. 칸을 누르면 고칩니다.",FSmall,tone::Muted);
    button(772,12,140,34,L"고친 것만",HAct,ActFormBigTold,true,m.form_told,SPlain,FSmall);button(920,12,120,34,L"배도 보기",HAct,ActFormBigShips,true,m.form_sea,SPlain,FSmall);button(1256,12,120,34,L"닫기",HAct,ActFormBig,true,false,SPlain,FSmall);
    std::vector<unsigned> rows=form_order(w,m.form_sea),cols=rows;const sedit::FormRules &r=sedit::form_rules();
    if(m.form_told) {
        const auto told=[&](unsigned a,unsigned d) {for(uint32_t k=0;k<sedit::MatchKinds;++k)if(sedit::match_value(r,a,d,k)!=sedit::match_first(k))return true;return false;};const std::vector<unsigned> all=rows;
        rows.erase(std::remove_if(rows.begin(),rows.end(),[&](unsigned a) {return std::none_of(all.begin(),all.end(),[&](unsigned d) {return told(a,d);});}),rows.end());
        cols.erase(std::remove_if(cols.begin(),cols.end(),[&](unsigned d) {return std::none_of(all.begin(),all.end(),[&](unsigned a) {return told(a,d);});}),cols.end());
    }
    const bool chosen=m.pair_a && form_here(w,m.pair_a) && form_here(w,m.pair_d);
    if(chosen) {
        match_edit(w,m.pair_a,m.pair_d,20,54,640,m.pair_a,MatchArg+(m.pair_d<<3),ActFormPairPlain);button(676,54,200,30,L"반대로 칠 때 보기",HAct,ActFormBigTurn,true,false,SPlain,FSmall);
        {const About other(AbFormation,m.pair_a);const Why why(L"이 진형에 정한 상성이 없습니다.");button(676,88,200,28,L"",HAct,ActMatchPlainAll,!match_plain_all(m.pair_a).empty(),false,SPlain,FSmall);fit_text(680,88,192,28,L"「"+ship_name(w,m.pair_a)+L"」 모두 지우기",FTiny,match_plain_all(m.pair_a).empty()?tone::Off:tone::Ink,DT_CENTER);}
        para(892,56,484,100,L"비율은 원작 피해의 몇 %인지, 더하기와 빼기는 병사 몇 명인지입니다. 초록은 피해가 늘어난 칸, 빨강은 줄어든 칸입니다. 맞은 부대는 적어도 1명을 잃습니다.",FTiny,tone::Muted);
    } else {fill(20,54,1356,104,tone::PaperLow);frame(20,54,1356,104,tone::GoldDim);para(36,66,1320,80,L"고칠 칸을 누르세요. 그러면 여기서 비율, 더하기, 빼기를 고칩니다. 초록은 피해가 늘어난 칸, 빨강은 줄어든 칸입니다.",FBody,tone::Muted);}
    constexpr double Head=164,Cell=98,Tall=32,X0=20,Y0=170;const int wide=static_cast<int>((1356-Head-16)/Cell),down=static_cast<int>((high-Y0-Tall-44)/Tall);const int nc=static_cast<int>(cols.size()),nr=static_cast<int>(rows.size());
    int &top=scroll[LFormBig];if(reveal[LFormBig]!=NoReveal) {for(int i=0;i<nr;++i)if(static_cast<int>(rows[static_cast<size_t>(i)])==reveal[LFormBig])top=i-1;reveal[LFormBig]=NoReveal;}
    top=std::max(0,std::min(top,nr-down));m.form_col=std::max(0,std::min(m.form_col,nc-wide));
    fill(X0,Y0,1356,Tall*(down+1)+4,tone::Field);hot(X0,Y0,1356,Tall*(down+1)+4,HList,LFormBig);text(X0+8,Y0,Head-12,Tall,L"칠 때 ＼ 맞을 때",FTiny,tone::Muted);
    if(rows.empty())para(X0+20,Y0+Tall+16,1200,60,L"아직 고친 상성이 없습니다. 「고친 것만」을 끄면 모든 칸이 보입니다.",FBody,tone::Muted);
    for(int c=0;c<wide && m.form_col+c<nc;++c) {const unsigned d=cols[static_cast<size_t>(m.form_col+c)];fit_text(X0+Head+c*Cell+2,Y0,Cell-4,Tall,ship_name(w,d),FSmall,d==m.formation?tone::Accent:tone::Text,DT_CENTER);}
    for(int i=0;i<down && top+i<nr;++i) {
        const unsigned a=rows[static_cast<size_t>(top+i)];const double y=Y0+Tall*(i+1);draw_form_mark(w,mark_now(a),X0+6,y+3,26);fit_text(X0+38,y,Head-42,Tall,ship_name(w,a),FSmall,a==m.formation?tone::Accent:tone::Text,DT_LEFT);
        for(int c=0;c<wide && m.form_col+c<nc;++c) {const unsigned d=cols[static_cast<size_t>(m.form_col+c)];match_cell(a,d,X0+Head+c*Cell+1,y+1,Cell-3,Tall-3,chosen && a==m.pair_a && d==m.pair_d,true);}
    }
    if(nr>down)scroll_bar(LFormBig,1364,Y0+Tall,Tall*down,top,nr,down);
    const double F=high-36;
    if(nc>wide) {const Why why(L"이쪽에는 더 볼 진형이 없습니다.");button(X0+Head,F,150,28,L"◀ 앞 진형",HAct,ActFormBigLeft,m.form_col>0,false,SPlain,FSmall);button(X0+Head+158,F,150,28,L"다음 진형 ▶",HAct,ActFormBigRight,m.form_col+wide<nc,false,SPlain,FSmall);}
    text(X0+Head+(nc>wide?330:0),F,700,28,L"맞는 진형 "+std::to_wstring(nc)+L"개 가운데 "+std::to_wstring(nc?m.form_col+1:0)+L"~"+std::to_wstring(std::min(nc,m.form_col+wide))+L"번째 · 휠로 위아래를 봅니다.",FTiny,tone::Muted);
}
// ---- what opens over the right side
static void over_head(const std::wstring &t,const std::wstring &note,const wchar_t *close,unsigned code) {
    using namespace gfx;fit_text(20,12,480,34,t,FHead,tone::Title,DT_LEFT);button(512,12,104,34,close,HAct,code,true,false,SPlain,FSmall);
    if(!note.empty())para(20,49,596,42,note,FSmall,tone::Muted);
}
static void over_start(const sedit::World &w,double high) {   // a new one: a copy of what is pressed
    using namespace gfx;over_head(L"새 진형: 무엇에서 시작할까요?",L"고른 진형의 능력, 방향, 상성을 베낍니다. 누르면 새 진형이 생기고 이름을 바로 쓸 수 있습니다.",L"그만두기",ActFormOverClose);
    std::vector<unsigned> own,land;for(const unsigned n:form_order(w,false))(sedit::own_form(n)?own:land).push_back(n);
    std::vector<GridLine> lines;lines.push_back({L"원작 진형",{}});grid_cells(lines,land,4);if(!own.empty()) {lines.push_back({L"내가 만든 진형",{}});grid_cells(lines,own,4);}
    form_grid(LFormStart,16,96,600,high-112,4,92,lines,[&](unsigned n,double x,double y,double wide,double h) {
        const unsigned arg=(static_cast<unsigned>(TfFormFrom)<<8)|n;const bool hv=hovering(HName,arg);form_cell_box(x,y,wide,h,false,hv);draw_form_mark(w,mark_now(n),x+8,y+8,42);
        fit_text(x+56,y+14,wide-62,30,ship_name(w,n),FBody,tone::Text,DT_LEFT);
        fit_text(x+6,y+60,wide-12,24,L"공군 "+std::to_wstring(ship_value(w,n,1))+L" · 방어 "+std::to_wstring(ship_value(w,n,4))+L" · 기동 "+std::to_wstring(ship_value(w,n,0)),FTiny,tone::Muted,DT_CENTER);hot(x,y,wide,h,HName,arg);
    });
}
constexpr unsigned MarkShelf=1u<<20;   // + a place of the board (share::board_place): a picture out of the .s14art of a scenario
static const form_art::Cover *shelf_cover(uint32_t tag) {
    static std::map<uint32_t,std::unique_ptr<form_art::Cover>> kept;const auto was=kept.find(tag);if(was!=kept.end())return was->second.get();
    if(kept.size()>400)kept.clear();
    std::string z;if(!share::art_bytes(tag,0,z))return nullptr;   // not read this time: asked again
    auto o=std::make_unique<form_art::Cover>();if(!form_art::page_cover(z,*o))o.reset();
    return (kept[tag]=std::move(o)).get();
}
static void over_marks(const sedit::World &w,double high) {
    using namespace gfx;const unsigned n=m.formation,now=mark_now(n);const About about(AbFormation,n);
    over_head(L"그림 고르기",L"누르면 바로 바뀝니다. 고른 그림은 게임의 흰 진형 그림처럼 저절로 다듬어집니다.",L"닫기",ActFormOverClose);
    button(16,84,240,36,L"내 그림 파일 넣기",HAct,ActFormFiles,true,false,SPrimary);button(264,84,180,36,L"붙여넣기 (Ctrl+V)",HAct,ActPicPaste,true,false,SPlain,FSmall);text(454,84,162,36,L"PNG, JPG를 쓸 수 있습니다.",FTiny,tone::Muted);
    if(!shelf::looked)shelf::look();
    std::vector<unsigned> mine,shapes,land,ships;std::set<uint32_t> seen;std::map<unsigned,std::wstring> names;
    for(unsigned k=sedit::FirstOwnForm;k<=sedit::LastForm;++k)if(const unsigned v=form_here(w,k)?sedit::form_rules().defs[k].mark:0u;v>=sedit::PictureFirst && std::find(mine.begin(),mine.end(),v)==mine.end()) {mine.push_back(v);names[v]=ship_name(w,k);if(const uint32_t tag=share::tag_of(v))seen.insert(tag);}
    for(const shelf::Picture *p:shelf::list(shelf::Mark))if(seen.insert(p->tag).second) {const unsigned v=MarkShelf|static_cast<unsigned>(share::board_place(p->tag));mine.push_back(v);names[v]=p->name;}
    for(unsigned k=1;k<=sedit::TroopShapes;++k)shapes.push_back(sedit::MarkOfShape+k);
    for(unsigned i=0;i<sedit::LandPlaces;++i)land.push_back(sedit::land_at(i));for(unsigned i=0;i<sedit::ShipKinds;++i)ships.push_back(sedit::ship_at(i));
    std::vector<GridLine> lines;const auto add=[&](const wchar_t *head,const std::vector<unsigned> &v) {if(v.empty())return;lines.push_back({head,{}});grid_cells(lines,v,6);};
    add(L"내가 넣은 그림",mine);add(L"부대 모양에서 만든 그림",shapes);add(L"원작 진형 그림",land);add(L"배 그림",ships);
    form_grid(LFormMarks,16,130,600,high-146,6,84,lines,[&](unsigned v,double x,double y,double wide,double h) {
        const bool here=v==now,hv=hovering(HFormMark,v);form_cell_box(x,y,wide,h,here,hv);
        if(v&MarkShelf) {if(const form_art::Cover *c=shelf_cover(share::board_tag(v&~MarkShelf)))draw_white(c->big,form_art::Big,x+(wide-52)/2,y+4,52);}else draw_form_mark(w,v,x+(wide-52)/2,y+4,52);
        const std::wstring t=names.count(v)?names[v]:v>sedit::MarkOfShape?std::wstring(sedit::troop_row(v-sedit::MarkOfShape).name):ship_name(w,v);fit_text(x+3,y+58,wide-6,22,t,FTiny,here?tone::AccentHi:tone::Text,DT_CENTER);
        hot(x,y,wide,h,HFormMark,v);if(here)chosen_spot(HFormMark,v);
    });
}
static void over_files(const sedit::World &w) {   // the board of files, or one look at what will be seen (scenario_editor_picture_page.inl)
    using namespace gfx;const unsigned n=m.formation;const About about(AbFormation,n);const double x=ox,y=oy;
    if(m.pic) {ox=x+76;oy=y-150;photo::page(L"「"+ship_name(w,n)+L"」");ox=x;oy=y;return;}
    over_head(L"「"+ship_name(w,n)+L"」의 그림 파일",L"",L"뒤로",ActFormMark);ox=x+76;oy=y-88;photo::source_box(photo::ForForm,152);ox=x;oy=y;
}
static void over_shapes(double high) {
    using namespace gfx;const unsigned n=m.formation,now=form_shape_now(n);const About about(AbFormation,n);
    over_head(L"부대 모양 고르기",L"누르면 바로 바뀝니다. 능력은 그대로입니다. 물 위에서는 배로, 전상돌격을 쓰는 동안과 수송 부대는 원작 모습으로 보입니다.",L"닫기",ActFormOverClose);
    std::vector<unsigned> all;for(unsigned k=0;k<=sedit::TroopShapes;++k)all.push_back(k);std::vector<GridLine> lines;grid_cells(lines,all,4);
    const std::wstring line=now?std::wstring(sedit::troop_row(now).name)+L": "+sedit::troop_row(now).brief+(sedit::troop_row(now).shoots?L". 스스로 쏘므로 원작의 화살은 나오지 않습니다.":L"."):std::wstring(L"지금은 원작 병사로 보입니다. 모양을 고르면 그림도 함께 바뀝니다.");
    form_grid(LShapeGrid,16,96,600,high-160,4,112,lines,[&](unsigned shape,double x,double y,double wide,double h) {
        const unsigned code=ActShape0+shape;const bool here=shape==now;form_cell_box(x,y,wide,h,here,hovering(HAct,code));
        if(shape)draw_shape(shape,x+(wide-136)/2,y+4,136,76.5);else text(x+4,y+4,wide-8,76,L"원작 병사",FBody,tone::Muted,DT_CENTER);
        fit_text(x+3,y+82,wide-6,26,shape_name(shape),FSmall,here?tone::AccentHi:tone::Text,DT_CENTER);hot(x,y,wide,h,HAct,code);if(here)chosen_spot(HAct,code);
    });
    para(16,high-58,600,50,line,FSmall,tone::Muted);
}
static void over_all(const sedit::World &w,double high) {   // every place of one trait or one force
    using namespace gfx;const FormUse of=use_of(m.form_give);const std::wstring who=use_who(w,of);
    over_head(L"「"+who+L"」 "+(of.trait?L"개성":L"세력")+L"의 진형",L"왼쪽 원작 진형의 자리에 쓰는 진형입니다. 오른쪽 이름을 누르면 그 진형을 엽니다.",L"닫기",ActFormOverClose);
    const sedit::FormRules &r=sedit::form_rules();std::vector<unsigned> places;for(unsigned i=0;i<sedit::LandPlaces;++i)places.push_back(sedit::land_at(i));
    if(of.trait)places.push_back(0);else for(unsigned k=0;k<sedit::ShipStages;++k)places.push_back(sedit::ShipFirst+k);
    double y=98;
    for(const unsigned p:places) {
        const unsigned n=of.trait?p?r.trait_land[of.who][p]:r.trait[of.who]:sedit::water_place(p)?r.stage[of.who][p-sedit::ShipFirst]:r.land[of.who][p];
        fill(16,y,600,38,tone::Row);if(p)draw_form_mark(w,mark_now(p),22,y+3,32);fit_text(62,y,150,38,p?ship_name(w,p):std::wstring(L"모든 배"),FBody,n?tone::Muted:tone::Text,DT_LEFT);
        if(n) {form_arrow(220,y,26,38,tone::Accent);const bool hv=hovering(HForm,n);form_pill(w,n,256,y+3,220,32,false);if(hv)frame(256,y+3,220,32,tone::White,2);hot(256,y+3,220,32,HForm,n);button(484,y+3,126,32,L"빼기",HFormUse,use_arg({of.trait,of.who,p,n},UseOut),true,false,SPlain,FSmall);}
        else text(256,y,340,38,of.trait?L"정하지 않음 (세력의 진형)":L"원작대로",FSmall,tone::Muted);
        y+=42;
    }
    button(16,y+8,296,34,of.trait?L"개성 쪽에서 고치기 →":L"세력 쪽에서 고치기 →",HFormUse,use_arg({of.trait,of.who,0,0},UseOpen),true,false,SPlain,FSmall);
    if(y+48<high-60)para(16,y+50,600,48,L"개성과 세력이 겹치면 개성이 먼저입니다. 대장의 개성만 봅니다. 고칠 곳에서 위의 「뒤로」를 누르면 이 화면으로 돌아옵니다.",FTiny,tone::Muted);
}
#include "scenario_editor_form_give.inl"
// ---- once a frame
struct FormPad {int surf=-1;double x=0,y=0,w=0;};
static FormPad form_pad;   // the number box being written in: the pad stands beside it
template<class Draw> static void form_surface(unsigned id,double dw,double dh,int x,int y,Hasher key,const std::wstring &comp,uint32_t edge,Draw &&draw) {
    put_surface(id,dw,dh,x,y,key,[&] {
        const std::wstring was=comp_now;comp_now=comp;if(form_pad.surf==static_cast<int>(id))form_pad.surf=-1;pad_at.on=false;draw();
        if(pad_at.on)form_pad={static_cast<int>(id),pad_at.x+pad_at.ox,pad_at.y+pad_at.oy,pad_at.w};
        comp_now=was;
    },edge);
}
static void form_surfaces(const sedit::World &w,int bw,int bh,const std::wstring &comp) {
    using namespace gfx;
    if(ui_mode()!=ModeForm || session::blocked) {for(unsigned i=SurfForm;i<=SurfFormBig;++i)hide_surface(i);form_pad.surf=-1;return;}
    if(!form_here(w,m.formation))m.formation=1;
    if(m.form_over && m.form_over!=OvStart && m.form_of!=m.formation)form_leave();
    if((m.form_over==OvMark || m.form_over==OvFiles || m.form_over==OvShape) && !sedit::own_form(m.formation))form_leave();
    if((m.form_over==OvWho && !m.give) || (m.form_over==OvStart && !free_form()))m.form_over=OvNone;
    const double high=std::max(768.0,static_cast<double>(bh)/s-TableTop-126);const int y=X(TableTop),x=panel_right?X(16):bw-X(16+FormAllW),side=x+X(FormCardW+12);
    const unsigned field=m.text_field,num=field==TfNum?m.num_arg:0u;const bool chip=m.chip_edit!=0;
    const auto key=[&](bool types) {
        Hasher k;k.add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(people_epoch)).add(u64(m.formation)).add(u64(faces_read::arrived)).add(u64(static_cast<unsigned>(InterlockedCompareExchange(&faces_read::form_icons,0,0)))).add(u64(m.num_open)).add(u64(m.num_open_about));
        if(types)k.add(u64(field)).add(u64(m.text_list)).add(u64(m.text_about)).add(u64(num)).add(u64(m.num_about)).add(m.text).add(u64(m.caret)).add(comp);
        return k;
    };
    const bool numbers=field==TfNum && !chip,on_front=numbers && num>=FaceArg && num<FaceArg+2,on_match=numbers && num>=MatchArg && num<FaceArg,on_card=(field==TfText && sedit::ship_text(m.text_list)) || (numbers && !on_front && !on_match);
    if(m.form_big) {
        for(const unsigned i:{SurfForm,SurfFormFace,SurfFormSide,SurfFormOver})hide_surface(i);
        form_surface(SurfFormBig,FormAllW,high,x,y,key(on_match).add(u64(static_cast<uint32_t>(scroll[LFormBig]))).add(u64(static_cast<uint32_t>(m.form_col))).add(u64((m.form_told?1u:0u)|(m.form_sea?2u:0u)|(reveal[LFormBig]!=NoReveal?4u:0u))).add(u64(m.pair_a|(m.pair_d<<8))),comp,tone::Gold,[&] {form_table(w,high);});
    } else {
        hide_surface(SurfFormBig);
        form_surface(SurfForm,FormCardW,high,x,y,key(on_card).add(u64(free_form())),comp,tone::Gold,[&] {form_card(w);});
        form_surface(SurfFormFace,FormFaceW,FormFaceH,x+X(FormFaceX),y+X(FormFaceY),key(on_front).add(u64(m.face_tool)).add(u64(m.face_mirror)),comp,0,[&] {form_front();});
        if(m.form_over) {
            hide_surface(SurfFormSide);Hasher k=key(field==TfSearch).add(u64(m.form_over)).add(u64(m.give)).add(u64(m.give_full)).add(u64(m.give_held)).add(u64(m.form_give)).add(u64(m.form_place)).add(u64(m.form_to)).add(u64(m.pic)).add(u64(rev));
            for(const unsigned lid:{static_cast<unsigned>(LFormStart),static_cast<unsigned>(LFormMarks),static_cast<unsigned>(LShapeGrid),static_cast<unsigned>(LFormTo),static_cast<unsigned>(LGivePick),static_cast<unsigned>(LPicFiles)})k.add(u64(static_cast<uint32_t>(scroll[lid]))).add(search[lid]);
            form_surface(SurfFormOver,FormSideW,high,side,y,k,comp,tone::Gold,[&] {
                switch(m.form_over) {
                case OvStart:over_start(w,high);break;
                case OvMark:over_marks(w,high);break;
                case OvFiles:over_files(w);break;
                case OvShape:over_shapes(high);break;
                case OvGive:over_give(w,high);break;
                case OvWho:over_who(w);break;
                default:over_all(w,high);break;
                }
            });
        } else {
            hide_surface(SurfFormOver);
            form_surface(SurfFormSide,FormSideW,high,side,y,key(on_match).add(u64(static_cast<uint32_t>(scroll[LFormUses]))).add(u64(static_cast<uint32_t>(scroll[LFormMatch]))).add(u64(m.match_with)).add(u64(m.match_takes)).add(u64(reveal[LFormMatch]!=NoReveal)),comp,tone::Gold,[&] {form_side(w,high);});
        }
    }
    if(numbers && form_pad.surf>=0 && surfaces[form_pad.surf].rev) {   // under the box, or above it where there is no room; never outside the picture it belongs to
        const Surface &f=surfaces[form_pad.surf];const int pw=X(172),ph=X(210);int px=f.x+X(form_pad.x+form_pad.w/2)-pw/2,py=f.y+X(form_pad.y+32);
        if(py+ph>bh-X(110))py=f.y+X(form_pad.y-4)-ph;
        pad_surface(std::max(X(8),std::min(bw-pw-X(8),px)),std::max(X(8),py));
    } else hide_surface(SurfPad);
}
static std::wstring form_guide(const sedit::World &w) {
    if(m.form_big)return L"고칠 칸을 누르고 위에서 숫자를 고치세요. Esc를 누르면 표를 닫습니다.";
    switch(m.form_over) {
    case OvStart:return L"베낄 진형을 누르세요. 새 진형이 생기고 이름을 바로 쓸 수 있습니다.";
    case OvMark:return L"그림을 누르면 바로 바뀝니다. 복사한 그림은 Ctrl+V로 넣습니다.";
    case OvFiles:return L"그림 파일을 누르거나 Ctrl+V로 붙여 넣으세요.";
    case OvShape:return L"모양을 누르면 바로 바뀝니다. 지도의 부대가 그 모습으로 보입니다.";
    case OvGive:return L"대신할 원작 진형과 받을 "+std::wstring(use_of(m.form_give).trait?L"개성":L"세력")+L"을 고르고 「주기」를 누르세요.";
    case OvWho:return L"무장을 누르면 개성을 주고, 가진 무장을 누르면 거둡니다.";
    case OvAll:return L"바뀐 진형의 이름을 누르면 그 진형을 엽니다.";
    default:break;
    }
    if(sedit::own_form(m.formation)) {
        bool used=false;for(const FormUse &u:form_uses_all())used=used || u.form==m.formation;
        if(!used)return L"「"+ship_name(w,m.formation)+L"」을(를) 개성이나 세력에 주면 게임에 나옵니다. 「누가 쓰나」를 누르세요.";
    }
    return L"왼쪽에서 진형을 고르고 가운데에서 고치세요. 바꾼 것은 바로 들어갑니다.";
}
static bool form_escape() {
    if(m.form_big) {m.form_big=false;return true;}
    if(m.form_over==OvFiles) {form_open(OvMark);return true;}
    if(m.form_over) {form_leave();return true;}
    m.base_mode=1;set_tab(m.back_tab);return true;
}
static bool form_wheel(const Event &e) {   // the lists and the boards of pictures here; false = not one of them
    if(ui_mode()!=ModeForm)return false;
    const int lines=e.value/40,step_=e.value/120;unsigned lid=e.id==HList || e.id==HBar?e.arg:static_cast<unsigned>(ListCount);
    if(e.id==HForm)lid=LFormList;else if(e.id==HFormPair)lid=m.form_big?LFormBig:LFormMatch;else if(e.id==HFormMark)lid=LFormMarks;else if(e.id==HFormUse)lid=LFormUses;else if(e.id==HFormWho)lid=LFormTo;
    else if(e.id==HName && (e.arg>>8)==TfFormFrom)lid=LFormStart;
    if(lid==LFormBig && e.shift) {m.form_col-=step_;return true;}
    if(lid==LFormList || lid==LFormMatch || lid==LFormBig || lid==LFormTo) {scroll[lid]-=lines;return true;}
    if(lid==LFormMarks || lid==LFormUses || lid==LFormStart) {scroll[lid]-=step_;return true;}
    return false;
}
// ---- presses
static void form_mark_to(unsigned n,unsigned mark) {
    const sedit::World w=game_world();if(!sedit::own_form(n) || !form_here(w,n))return;
    const sedit::FormDef &d=sedit::form_rules().defs[n];if(mark==d.base)mark=0;if(mark==d.mark) {session::say(L"이미 이 그림입니다.");return;}
    ship_op_done({sedit::Op{sedit::OpKind::FormBase,n,sedit::FormBaseMark,mark}},{},L"「"+ship_name(w,n)+L"」의 그림을 바꿨습니다.");
}
static bool form_press(const Event &e) {
    if(ui_mode()!=ModeForm)return false;
    const sedit::World w=game_world();
    if(e.id==HName && (e.arg>>8)==TfFormFrom && (e.arg>>24)==0) {   // a name box to the window, so that the new name can be written at once
        const unsigned from=e.arg&255u;if(m.text_field)end_text(true);
        if(form_here(w,from) && !sedit::ship_number(from)) {
            const unsigned was=m.formation;m.formation=from;form_leave();new_form();
            if(m.formation!=from && sedit::own_form(m.formation)) {reveal[LFormList]=static_cast<int>(m.formation);search[LFormList].clear();start_text(TfText,sedit::TextShipName,about_of(AbFormation,m.formation));return true;}
            m.formation=was;
        }
        drop_focus();return true;
    }
    if(e.id==HForm) {if(m.form_over==OvAll || m.form_over==OvStart)form_leave();return false;}   // the shared case takes the number
    if(e.id==HFormMark) {
        const unsigned n=target(e.about,AbFormation);if(!sedit::own_form(n))return true;
        if(!(e.arg&MarkShelf)) {if(sedit::ship_number(e.arg) || sedit::land_place(e.arg) || sedit::troop_shape(e.arg-sedit::MarkOfShape) || e.arg>=sedit::PictureFirst)form_mark_to(n,e.arg);return true;}
        const uint32_t tag=share::board_tag(e.arg&~MarkShelf);const shelf::Picture *p=shelf::find(tag);std::wstring why;if(!tag || !p)return true;
        const uint32_t number=share::take(tag,p->number,why);if(!number) {session::say(why);return true;}
        form_mark_to(n,number);return true;
    }
    if(e.id==HFormPair) {
        const unsigned a=e.arg>>8,d=e.arg&255u;if(!form_here(w,a) || !form_here(w,d))return true;
        m.pair_a=a;m.pair_d=d;if(!m.form_big) {m.match_takes=a!=m.formation;m.match_with=m.match_takes?a:d;}
        else if(a==m.formation) {m.match_with=d;m.match_takes=false;}else if(d==m.formation) {m.match_with=a;m.match_takes=true;}
        return true;
    }
    if(e.id==HFormUse) {
        const unsigned what=e.arg&7u;const FormUse u=use_of(e.arg);
        if(what==UseOut)form_take_out(u);
        else if(what==UseAll) {m.form_give=e.arg;form_open(OvAll);}
        else if(what==UseWho) {if(u.trait)form_who_open(u.who);}
        else if(what==UsePlace)form_give_open(u.trait,&u);
        else if(what==UseOpen) {
            if(u.form && m.form_over!=OvAll) {m.formation=u.form;reveal[LFormList]=static_cast<int>(u.form);return true;}
            if(u.trait) {set_tab(TabTrait);m.full_page=false;m.trait=u.who;m.trait_pick_field=TraitFormPick;scroll[LShipPick]=0;}else {set_tab(TabForce);m.force_a=static_cast<int>(u.who);m.force_open=true;force_to(FmForms);}
        }
        return true;
    }
    return form_give_press(e);
}
static bool form_act(unsigned code,unsigned about) {   // before the acts of the old pages
    if(m.tab!=TabFormation || m.table)return false;
    const sedit::World w=game_world();const bool alone=code==ActFormStart || code==ActFormOverClose || (code>=ActFormBig && code<=ActFormBigTurn) || code==ActFormPairPlain || code==ActFormGiveNew || code==ActFormGiveDo;   // these speak of no formation
    const unsigned n=about>>24==AbFormation?about&0xFFFFFFu:!alone && ((code>=ActFormStart && code<=ActFormGiveDo) || code==ActFormShape)?target(about,AbFormation):0u;
    if(code==ActFormShape) {if(sedit::own_form(n)) {m.formation=n;form_open(OvShape);reveal[LShapeGrid]=static_cast<int>(form_shape_now(n));}return true;}
    if(code>=ActShape0 && code<=ActShapeLast) {   // with it the picture, as long as nobody chose another
        const unsigned shape=code-ActShape0,was=form_shape_now(n);if(!sedit::own_form(n) || !form_here(w,n) || was==shape)return true;
        std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::FormBase,n,sedit::FormBaseShape,shape}};const unsigned mark=sedit::form_rules().defs[n].mark;
        const bool along=(!mark || (was && mark==sedit::MarkOfShape+was)) && mark!=(shape?sedit::MarkOfShape+shape:0u);if(along)ops.push_back(sedit::Op{sedit::OpKind::FormBase,n,sedit::FormBaseMark,shape?sedit::MarkOfShape+shape:0u});
        ship_op_done(ops,{},(shape?L"「"+ship_name(w,n)+L"」 부대가 「"+shape_name(shape)+L"」 모습으로 보입니다.":L"「"+ship_name(w,n)+L"」 부대가 원작 병사로 보입니다.")+(along?L" 그림도 함께 바꿨습니다.":L""));return true;
    }
    if(code>=ActFormReachTo0 && code<=ActFormReachToLast) {
        const unsigned to=code-ActFormReachTo0;if((!sedit::own_form(n) && !sedit::ship_number(n)) || !form_here(w,n) || ship_def(w,n,sedit::ShipFieldReach)==to)return true;
        ship_op_done({sedit::Op{sedit::OpKind::ShipDef,n,sedit::ShipFieldReach,to}},form_pieces(w,n),L"「"+ship_name(w,n)+L"」의 사거리를 "+reach_words(to)+L"으로 정했습니다.");return true;
    }
    switch(code) {
    case ActFormStart:form_open(OvStart);scroll[LFormStart]=0;return true;
    case ActFormOverClose:form_leave();return true;
    case ActFormMark:if(sedit::own_form(n)) {m.formation=n;if(m.pic)photo::close();form_open(OvMark);shelf::look();reveal[LFormMarks]=static_cast<int>(mark_now(n));}return true;
    case ActFormFiles:if(sedit::own_form(n)) {form_open(OvFiles);scroll[LPicFiles]=0;search[LPicFiles].clear();paste::look_again();}return true;
    case ActFormNameBack: {
        std::vector<sedit::Op> ops;for(const unsigned t:{sedit::TextShipName,sedit::TextShipShort})if(n && !sedit::own_form(n) && written_by_hand(t,n))ops.push_back(sedit::Op{sedit::OpKind::Text,n,t,sedit::intern_text(L"")});
        if(ops.empty())return true;
        std::vector<Piece> pieces=form_pieces(w,n);for(unsigned id=256;id<=sedit::LastTrait;++id)if(sedit::trait_names_form(id,n))if(uint8_t *row=sedit::trait_at(w,id))pieces.push_back(Piece{row+sedit::off::TraitName,0xB0});
        ship_op_done(ops,pieces,L"원래 이름으로 돌렸습니다.");for(unsigned id=256;id<=sedit::LastTrait;++id)if(sedit::trait_names_form(id,n))plain_desc(w,id);
    }return true;
    case ActFormRapid:if(sedit::ship_number(n)){const unsigned to=ship_def(w,n,sedit::ShipFieldRapid)?0u:1u;ship_op_done({sedit::Op{sedit::OpKind::ShipDef,n,sedit::ShipFieldRapid,to}},form_pieces(w,n),L"「"+ship_name(w,n)+(to?L"」이(가) 격류를 지나갑니다.":L"」이(가) 격류를 지나가지 못합니다."));}return true;
    case ActFormBig:m.form_big=!m.form_big;if(m.form_big) {if(m.form_over)form_leave();m.form_big=true;reveal[LFormBig]=static_cast<int>(m.formation);if(m.match_with) {const MatchPair p=match_pair(m.formation,m.match_with,m.match_takes);m.pair_a=p.a;m.pair_d=p.d;}}return true;
    case ActFormBigTold:m.form_told=!m.form_told;scroll[LFormBig]=m.form_col=0;return true;
    case ActFormBigShips:m.form_sea=!m.form_sea;return true;
    case ActFormBigLeft:m.form_col-=8;return true;
    case ActFormBigRight:m.form_col+=8;return true;
    case ActFormBigTurn:std::swap(m.pair_a,m.pair_d);return true;
    case ActFormPairPlain:if(m.pair_a && m.pair_d) {const std::vector<sedit::Op> ops=match_plain(m.pair_a,m.pair_d);if(!ops.empty())ship_op_done(ops,{},L"「"+ship_name(w,m.pair_a)+L"」이(가) 「"+ship_name(w,m.pair_d)+L"」을(를) 칠 때의 피해를 원작대로 돌렸습니다.");}return true;
    case ActFormGiveTrait:case ActFormGiveForce:if(n) {m.formation=n;form_give_open(code==ActFormGiveTrait,nullptr);}return true;
    default:return form_give_act(code,about);
    }
}
