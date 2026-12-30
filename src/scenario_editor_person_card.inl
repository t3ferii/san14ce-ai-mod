// One officer on one card (edui1227-1, DESIGN 3, 4, 7): the face, the name to write in, 세력 · 성 · 신분, and six rows of which one is open. 무장 and 집중 편집 show the same
// card. The old panel keeps body_person_detail; the lists that choose (개성, 관계, 거점, 관직, 정책, 명품) are the ones it draws, moved to where the open row begins.
// Included by scenario_editor_screen.inl after the cards of the places.

constexpr double PersonHead=104,PersonRows=204,PersonRow=32;
enum CardPick:unsigned {PickNone=0,PickForce,PickMakeForce,PickMakeCity,PickView,PickConditions};
static void go_home();
// ---- smooth shapes on the canvas, in the design's units
template<class Inside> static void smooth(double x0,double y0,double x1,double y1,uint32_t c,unsigned most,Inside inside) {   // 4 x 4 samples a pixel
    const int px0=std::max(0,gfx::XP(x0)-1),py0=std::max(0,gfx::Y(y0)-1),px1=std::min(gfx::width,gfx::XP(x1)+2),py1=std::min(gfx::height,gfx::Y(y1)+2);const double s=gfx::s;if(s<=0)return;
    for(int py=py0;py<py1;++py)for(int px=px0;px<px1;++px) {
        unsigned in=0;for(int j=0;j<4;++j)for(int i=0;i<4;++i)in+=inside((px+(i+0.5)/4)/s-gfx::ox,(py+(j+0.5)/4)/s-gfx::oy)?1u:0u;
        if(!in)continue;uint32_t &p=gfx::bits[static_cast<size_t>(py)*static_cast<size_t>(gfx::width)+static_cast<size_t>(px)];p=gfx::mix(p&0xFFFFFFu,c,most*in/16);
    }
}
struct ShapePoint {double x,y;};
static void poly(const std::vector<ShapePoint> &v,uint32_t c,unsigned most=255) {
    double x0=1e9,y0=1e9,x1=-1e9,y1=-1e9;for(const ShapePoint &p:v) {x0=std::min(x0,p.x);y0=std::min(y0,p.y);x1=std::max(x1,p.x);y1=std::max(y1,p.y);}
    smooth(x0,y0,x1,y1,c,most,[&](double x,double y) {bool in=false;for(size_t i=0,j=v.size()-1;i<v.size();j=i++)if((v[i].y>y)!=(v[j].y>y) && x<(v[j].x-v[i].x)*(y-v[i].y)/(v[j].y-v[i].y)+v[i].x)in=!in;return in;});
}
static void stroke(ShapePoint a,ShapePoint b,double w,uint32_t c,unsigned most=255) {
    const double dx=b.x-a.x,dy=b.y-a.y,l=dx*dx+dy*dy,r=w/2;
    smooth(std::min(a.x,b.x)-r,std::min(a.y,b.y)-r,std::max(a.x,b.x)+r,std::max(a.y,b.y)+r,c,most,[&](double x,double y) {const double t=l>0?std::max(0.0,std::min(1.0,((x-a.x)*dx+(y-a.y)*dy)/l)):0;return std::hypot(x-a.x-t*dx,y-a.y-t*dy)<=r;});
}
static void eye_mark(double x,double y,double size,uint32_t c,bool open) {   // edui1227 8-4: 출진 화면에 보임 (bright), 안 보임 (dim, a line across)
    const double cx=x+size/2,cy=y+size/2,r=size*.62,off=size*.40;const unsigned most=open?255u:96u;
    smooth(x,y,x+size,y+size,c,most,[&](double u,double v) {
        const bool lid=std::hypot(u-cx,v-(cy+off))<=r && std::hypot(u-cx,v-(cy-off))<=r;const double d=std::hypot(u-cx,v-cy),in=size*.085;
        const bool inner=std::hypot(u-cx,v-(cy+off))<=r-in && std::hypot(u-cx,v-(cy-off))<=r-in;return (lid && !inner) || d<=size*.15;
    });
    if(!open)smooth(x,y,x+size,y+size,c,170,[&](double u,double v) {return std::fabs((u-cx)+(v-cy))<=size*.075 && std::fabs((u-cx)-(v-cy))<=size*.78;});
}
static void disc(ShapePoint a,double r,uint32_t c) {smooth(a.x-r,a.y-r,a.x+r,a.y+r,c,255,[&](double x,double y) {return std::hypot(x-a.x,y-a.y)<=r;});}
// ---- the two pictures that are dragged: 능력 다섯 as a pentagon, 생년 · 등장 · 졸년 on a line
static struct {double cx=0,cy=0,r=1,scale=sedit::StatCapWide;unsigned who=0,k=0,value=0,most=100;bool over=false;} penta;   // edui1227-33: the edge is always 200
static struct {double x=0,w=1;int lo=0,hi=1;unsigned who=0,field=0;int value=0;} years;
static ShapePoint penta_at(unsigned k,double part) {const double a=-1.5707963267948966+k*1.2566370614359172;return {penta.cx+penta.r*part*std::cos(a),penta.cy+penta.r*part*std::sin(a)};}
static void penta_follow(double cx,double cy) {
    const double a=-1.5707963267948966+penta.k*1.2566370614359172,f=((cx-penta.cx)*std::cos(a)+(cy-penta.cy)*std::sin(a))/penta.r;
    penta.over=f*penta.scale>penta.most+4;const unsigned v=static_cast<unsigned>(std::max(1.0,std::min(static_cast<double>(penta.most),std::round(f*penta.scale))));if(v!=penta.value) {penta.value=v;++rev;}
}
static void years_follow(double cx) {const int v=years.lo+static_cast<int>(std::lround(std::max(0.0,std::min(1.0,(cx-years.x)/years.w))*(years.hi-years.lo)));if(v!=years.value) {years.value=v;++rev;}}
static void card_let_go(unsigned slide) {
    const unsigned n=slide==SlidePenta?penta.who:years.who,f=slide==SlidePenta?sedit::FieldStat+penta.k:years.field,v=slide==SlidePenta?penta.value:static_cast<unsigned>(years.value);
    if(slide==SlidePenta && penta.over)stat_cap_said(sedit::StatCapWide);
    uint8_t *p=sedit::person_num(game_world(),n);const sedit::PersonField *k=sedit::person_field(f);if(!p || !k || sedit::read_person_field(p,*k)==v)return;
    if(!live_person_field(n,f,v))session::say(L"이 값은 바꿀 수 없습니다.");
}
static bool card_slide(const Event &e) {   // the press that begins it
    const unsigned n=target(e.about,AbPerson);uint8_t *p=n?sedit::person_num(game_world(),n):nullptr;const sedit::PersonField *f=p?sedit::person_field(e.id==HPenta?sedit::FieldStat+e.arg:e.arg):nullptr;if(!f)return true;
    if(m.text_field)end_text(true);
    if(e.id==HPenta) {penta.who=n;penta.k=e.arg;penta.value=sedit::read_person_field(p,*f);penta.most=sedit::person_field_max(*f);penta.over=false;m.slide=SlidePenta;}
    else {years.who=n;years.field=e.arg;years.value=static_cast<int>(sedit::read_person_field(p,*f));m.slide=SlideYears;}
    ++rev;return true;
}
static void draw_penta(uint8_t *p,double cx,double cy,double r) {
    using namespace gfx;const unsigned n=static_cast<unsigned>(m.person);static const wchar_t *const names[5]={L"통",L"무",L"지",L"정",L"매"};
    penta.cx=cx;penta.cy=cy;penta.r=r;const bool held=m.slide==SlidePenta && penta.who==n;
    std::vector<ShapePoint> edge,mid,now;std::array<unsigned,5> v{};
    for(unsigned k=0;k<5;++k) {const sedit::PersonField *f=sedit::person_field(sedit::FieldStat+k);v[k]=held && penta.k==k?penta.value:f?sedit::read_person_field(p,*f):0;edge.push_back(penta_at(k,1));mid.push_back(penta_at(k,100/penta.scale));now.push_back(penta_at(k,std::max(0.04,std::min(1.0,v[k]/penta.scale))));}
    poly(edge,tone::Field);for(unsigned k=0;k<5;++k) {stroke({cx,cy},edge[k],1,tone::GoldDim);stroke(edge[k],edge[(k+1)%5],1.4,tone::GoldDim);stroke(mid[k],mid[(k+1)%5],1,tone::Muted,120);}
    poly(now,tone::Accent,120);for(unsigned k=0;k<5;++k)stroke(now[k],now[(k+1)%5],2.4,tone::Accent);
    for(const double at:{100.0,200.0}) {const double a=-2.199114857512855,off=r*0.8090169943749475*at/penta.scale+9;text(cx+off*std::cos(a)-18,cy+off*std::sin(a)-9,36,18,std::to_wstring(static_cast<int>(at)),FTiny,tone::Muted,DT_CENTER);}   // what the two lines mean
    for(unsigned k=0;k<5;++k) {
        const ShapePoint l=penta_at(k,1+15/r);text(l.x-14,l.y-12,28,24,names[k],FSmall,held && penta.k==k?tone::AccentHi:tone::Muted,DT_CENTER);
        const bool lit=(held && penta.k==k) || hovering(HPenta,k);disc(now[k],lit?8:6,lit?tone::White:tone::Plate);if(lit)disc(now[k],5,tone::On);
        hot(now[k].x-13,now[k].y-13,26,26,HPenta,k);
    }
    if(held)text(cx-24,cy-14,48,28,std::to_wstring(penta.value),FNum,tone::White,DT_CENTER);
}
static void draw_years(const sedit::World &w,uint8_t *p,double y) {   // 생년 · 등장 · 졸년 and the year the scenario begins
    using namespace gfx;(void)w;const unsigned n=static_cast<unsigned>(m.person);const int begin=static_cast<int>(session::year?session::year:start_year),add=static_cast<int>(sedit::shown_add_now());
    static const struct {unsigned field;const wchar_t *name;uint32_t c;} dots[3]={{sedit::FieldYear+1,L"생년",tone::KindCity},{sedit::FieldYear,L"등장",tone::KindLand},{sedit::FieldYear+2,L"졸년",tone::Danger}};
    const bool held=m.slide==SlideYears && years.who==n;int v[3];
    for(unsigned k=0;k<3;++k) {const sedit::PersonField *f=sedit::person_field(dots[k].field);v[k]=f?static_cast<int>(sedit::read_person_field(p,*f)):0;}
    if(!held) {
        int lo=begin?begin:v[1],hi=lo;for(int x:v)if(x) {lo=std::min(lo,x);hi=std::max(hi,x);}
        years.lo=std::max(1,lo-10);years.hi=hi+15;
    }
    years.x=40;years.w=400;const auto at=[&](int year) {return years.x+years.w*std::max(0.0,std::min(1.0,static_cast<double>(year-years.lo)/std::max(1,years.hi-years.lo)));};
    fill(24,y,432,92,tone::Field);fill(years.x,y+44,years.w,4,tone::RowSel);
    if(v[0] && v[2]>=v[1])fill(at(v[1]),y+44,std::max(1.0,at(v[2])-at(v[1])),4,tone::Accent);
    if(begin) {const double x=at(begin);fill(x-1,y+22,3,46,tone::On);text(std::max(24.0,std::min(356.0,x-50)),y+66,100,22,L"시작 "+std::to_wstring(begin+add)+L"년",FTiny,tone::Danger,DT_CENTER);}
    double last=-99;
    for(unsigned k=0;k<3;++k) {
        const bool moves=held && years.field==dots[k].field,lit=moves || hovering(HYear,dots[k].field);const int now=moves?years.value:v[k];if(!now && !moves)continue;
        const double x=at(now);disc({x,y+46},lit?10:8,lit?tone::White:tone::Plate);disc({x,y+46},lit?6:5,dots[k].c);hot(x-14,y+32,28,28,HYear,dots[k].field);
        const double tx=std::max(last+76,std::max(24.0,std::min(380.0,x-38)));last=tx;text(tx,y+4,76,24,std::wstring(dots[k].name)+L" "+std::to_wstring(now+add),FTiny,lit?tone::White:dots[k].c,DT_CENTER);
    }
}
// ---- what each closed row says
static std::wstring row_words(const sedit::World &w,uint8_t *p,unsigned page) {
    const auto value=[&](unsigned f) {const sedit::PersonField *k=sedit::person_field(f);return k?sedit::read_person_field(p,*k):0u;};const int add=static_cast<int>(sedit::shown_add_now());
    switch(page) {
    case 1: {std::wstring s;for(unsigned k=0;k<5;++k)s+=(k?L" ":L"")+std::to_wstring(value(sedit::FieldStat+k));return s;}
    case 0:return std::to_wstring(static_cast<int>(value(sedit::FieldYear+1))+add)+L"~"+std::to_wstring(static_cast<int>(value(sedit::FieldYear+2))+add)+L"년 · 충성 "+(sedit::person_field_allowed(w,static_cast<unsigned>(m.person),sedit::FieldLoyalty)?std::to_wstring(value(sedit::FieldLoyalty)):std::wstring(L"없음"));
    case 2: {
        unsigned n[4]={};for(unsigned k=0;k<sedit::RelSlots;++k)if(sedit::field<uint16_t>(p,sedit::relation_offset(k)))++n[k<8?0:k<16?1:k==sedit::RelSworn?2:3];
        std::wstring s;static const wchar_t *const t[4]={L"친애 ",L"혐오 ",L"의형제 ",L"가족 "};for(const unsigned k:{2u,3u,0u,1u})if(n[k])s+=(s.empty()?L"":L" · ")+(k==2?std::wstring(L"의형제"):t[k]+std::to_wstring(n[k]));return s.empty()?std::wstring(L"없음"):s;
    }
    case 3: {const unsigned post=sedit::field<uint8_t>(p,sedit::off::PersonPost);const std::wstring name=post && post<=sedit::MaxPost?table_name(w,sedit::PostTable,post,sedit::MaxPost):std::wstring();return std::wstring(status_word(sedit::field<uint8_t>(p,sedit::off::PersonStatus)))+L" · "+(name.empty()?std::wstring(L"관직 없음"):name);}
    case 4: {const uint32_t mask=value(sedit::FieldFormation);unsigned n=0;for(unsigned k=1;k<=sedit::FormationLearnMax;++k)n+=sedit::formation_officer(k) && ((mask>>k)&1u);const wchar_t *pr=sedit::names::principle(value(sedit::FieldPrinciple));return (pr?std::wstring(pr):std::to_wstring(value(sedit::FieldPrinciple)))+L" · 진형 "+std::to_wstring(n)+L"개";}
    default:return std::wstring(value(sedit::FieldGender)?L"여성":L"남성")+L" · 얼굴 #"+std::to_wstring(face_of(p));
    }
}
// ---- the open row, from y down to `low`
static double thing_row(const sedit::World &w,uint8_t *p,double y,unsigned first,unsigned slots,const std::wstring &what,bool allowed) {   // only what he has, and one 「+ 넣기」
    unsigned n=0,empty=0;std::vector<unsigned> has;for(unsigned k=0;k<slots;++k)if(const sedit::PersonField *f=sedit::person_field(first+k)) {if(sedit::read_person_field(p,*f)) {has.push_back(first+k);++n;}else if(!empty)empty=first+k;}
    const bool mixed=first==sedit::FieldTrait && allowed && !sedit::traits_in_order(w,p);   // edui1227-32
    card_head(y,(what+L" "+std::to_wstring(n)+L"/"+std::to_wstring(slots)).c_str(),mixed?grid_w(2):GridW);if(mixed) {grid_button(2,1,y,L"황금·청·적 순서로 놓기",ActTraitsOrder,true,false,SPlain,HAct,28);y+=4;}y+=28;unsigned i=0;
    for(const unsigned id:has) {slot(grid_x(3,i%3),y+(i/3)*34.0,grid_w(3),id,w,p,allowed);++i;}
    if(empty) {const Why why(L"아직 나오지 않은 무장이거나 사망한 무장입니다. 먼저 「성」을 눌러 되살리세요.");button(grid_x(3,i%3),y+(i/3)*34.0,grid_w(3),30,L"+ "+what+L" 넣기",HSlot,empty,allowed,m.picker==empty,SPlain,gfx::FSmall);++i;}
    return y+((i+2)/3)*34.0+4;
}
static void card_main(const sedit::World &w,uint8_t *p,double y,double low) {
    using namespace gfx;const unsigned id=static_cast<unsigned>(m.person);const bool fields=sedit::person_field_allowed(w,id,sedit::FieldTrait);
    for(unsigned k=0;k<5;++k)stepper(sedit::FieldStat+k,24,y+4+k*31.0,w,p,false);
    draw_penta(p,350,y+86,64);y+=164;
    y=thing_row(w,p,y,sedit::FieldTrait,sedit::TraitSlots,L"개성",fields);y=thing_row(w,p,y,sedit::FieldTactic,sedit::TacticSlots,L"전법",fields);
    unsigned show=0;const unsigned hid=static_cast<unsigned>(hover_now>>32),arg=static_cast<unsigned>(hover_now);
    if(hid==HSlot && arg>=sedit::FieldTrait && arg<sedit::FieldTactic+sedit::TacticSlots)if(const sedit::PersonField *f=sedit::person_field(arg))show=sedit::read_person_field(p,*f);
    if(show && low-y>=92)words_box(y,std::min(140.0,low-y),slot_name(w,arg,show),arg>=sedit::FieldTactic?tactic_words(w,show):trait_words(w,show)+(sortie::shown(w,show)?L" 출진 화면에 이름이 나옵니다.":L" 출진 화면에는 이름이 나오지 않습니다."));
    else if(low-y>=122)person_items(w,p,y);
    else if(low-y>=30) {unsigned items=0;for(unsigned i=1;i<=sedit::MaxTreasure;++i)items+=item_owner(w,i)==id;const Why why(L"사망한 무장은 명품을 가질 수 없습니다. 먼저 「성」을 눌러 되살리세요.");grid_button(1,0,y,L"명품 "+std::to_wstring(items)+L"점 · 명품 주기 ▶",ActGiveItem,sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StDead,false,SPlain,HAct,30);}
}
static void card_years(const sedit::World &w,uint8_t *p,double y,double low) {
    using namespace gfx;const auto value=[&](unsigned f) {const sedit::PersonField *k=sedit::person_field(f);return k?sedit::read_person_field(p,*k):0u;};
    draw_years(w,p,y+2);y+=102;
    static const unsigned six[6]={sedit::FieldYear+1,sedit::FieldYear,sedit::FieldYear+2,sedit::FieldJoined,sedit::FieldLoyalty,sedit::FieldAffinity};
    for(unsigned k=0;k<6;++k)stepper(six[k],grid_x(2,k%2),y+(k/2)*34.0,w,p,false);
    y+=110;card_head(y,L"졸년이 되면");y+=28;const unsigned death=value(sedit::FieldCause);
    grid_button(2,0,y,L"그 무렵 세상을 떠남",ActDeath0,true,death==0);grid_button(2,1,y,L"10년 더 삶",ActDeath1,true,death==1);
    y+=42;card_head(y,L"능력 상한 (이 무장이 자랄 수 있는 끝)");y+=28;static const wchar_t *const stats[5]={L"통솔",L"무력",L"지력",L"정치",L"매력"};
    for(unsigned k=0;k<5;++k)if(const sedit::PersonField *f=sedit::person_field(sedit::FieldCap+k))grid_number(k%2,y+(k/2)*34.0,stats[k],value(sedit::FieldCap+k),f->min,sedit::person_field_max(*f),sedit::FieldCap+k);
    y+=108;if(low-y>=40)para(24,y,432,std::min(64.0,low-y),L"점을 끌거나 숫자를 눌러 고칩니다. 등장이 시나리오 시작보다 늦으면 그해에 나옵니다. 휠은 1씩, Shift를 누르면 10씩 바뀝니다.",FTiny,tone::Muted);
}
static void card_relations(const sedit::World &w,uint8_t *p,double y,double low) {
    using namespace gfx;
    const auto boxes=[&](unsigned from,unsigned to) {for(unsigned k=from;k<to;++k)rel_box(grid_x(2,(k-from)%2),y+((k-from)/2)*33.0,grid_w(2),k,w,p);y+=((to-from+1)/2)*33.0+4;};
    card_head(y,L"가족과 의형제");y+=28;boxes(sedit::RelFather,sedit::RelSlots);
    card_head(y,L"친애 (아끼는 무장)",grid_w(2));grid_button(2,1,y,m.mutual?L"상대에게도 쓰기: 켬":L"상대에게도 쓰기: 끔",ActMutual,true,m.mutual,SPlain,HAct,28);y+=32;boxes(0,8);
    card_head(y,L"혐오 (싫어하는 무장)");y+=28;boxes(8,16);
    if(low-y>=32) {grid_button(1,0,y,L"이어진 무장 모두 보기 ▶",ActBonds,true,false,SPlain,HAct,30);y+=36;}
    if(low-y>=24)fit_text(24,y,432,22,L"칸을 누르거나 얼굴을 끌어 놓으세요. 배우자는 늘 서로에게 씁니다.",FTiny,tone::Muted,DT_LEFT);
}
static void card_status(const sedit::World &w,uint8_t *p,double y,double low) {
    using namespace gfx;const unsigned id=static_cast<unsigned>(m.person),st=sedit::field<uint8_t>(p,sedit::off::PersonStatus),loc=sedit::field<uint16_t>(p,sedit::off::PersonLocation);
    const bool independent=sedit::new_force_allowed(w,id,loc),dead=sedit::revivable(p),home=sedit::home_editable(p),editable=sedit::person_movable(w,id);const unsigned jail=editable?held_base(w,p):0u,holder=jail?sedit::base_force(w,jail):0u;
    card_head(y,L"어디에 있나");y+=28;
    {const Why why(L"군주·도독과 미등장·사망 무장은 옮길 수 없습니다.");grid_button(3,0,y,L"세력의 거점으로",ActMove,editable,m.dest);}
    {const Why why(L"재야이거나 미등장·사망인 무장만 됩니다.");grid_button(3,1,y,dead?L"되살리기":L"재야 거점 옮기기",ActRevive,dead || st==sedit::StFree,m.revive);}
    {const Why why(L"미등장·등장 대기·재야 무장만 등장 도시를 바꿀 수 있습니다.");grid_button(3,2,y,L"등장 도시",ActHome,home,m.home_pick);}
    y+=38;
    {const Why why(L"이미 재야이거나, 재야로 돌릴 수 없는 무장입니다 (군주·도독·미등장·사망).");grid_button(4,0,y,L"재야로",ActFree,editable && st!=sedit::StFree);}
    {const Why why(L"주인이 있는 성에 있는 무장만 포로로 만들 수 있습니다 (군주·도독·미등장·사망 무장은 안 됩니다).");grid_button(4,1,y,L"포로로",ActCapture,holder!=0,m.hold);}
    {const Why why(L"빈 성에 있는 재야이거나, 군주가 없는 거점에 있고 그 세력에 다른 거점이 남는 무장만 됩니다.");grid_button(4,2,y,L"세력 세우기",ActNewForce,independent);}
    {const Why why(L"군주·도독과 미등장·사망 무장은 사망 처리할 수 없습니다.");grid_button(4,3,y,L"사망 처리",ActKill,editable,false,SDanger);}
    y+=44;
    const unsigned post=sedit::field<uint8_t>(p,sedit::off::PersonPost),home_base=sedit::field<uint16_t>(p,sedit::off::PersonHome);const bool serving=sedit::person_field_allowed(w,id,sedit::FieldPost);
    const sedit::PersonField *gf=sedit::person_field(sedit::FieldGovernorFirst);const bool first=gf && serving && sedit::read_person_field(p,*gf);
    card_head(y,L"관직과 태수");y+=28;
    {const Why why(L"관직은 세력을 섬기는 무장만 가집니다 (군주·재야·포로 등은 없음).");grid_button(3,0,y,serving?(post?table_name(w,sedit::PostTable,post,sedit::MaxPost):std::wstring(L"관직 없음"))+L" ▼":std::wstring(L"관직 없음"),ActPostPick,serving);}
    {const Why why(L"세력을 섬기는 무장만 정할 수 있습니다 (군주·재야·포로 등은 없음).");grid_button(3,1,y,first?L"태수 우선: 켬":L"태수 우선: 끔",ActGovFirst,serving,first);}
    {const Why why(L"사는 거점의 세력을 섬기는 무장만 됩니다. 군주·군단장이 사는 거점에는 태수를 둘 수 없습니다.");grid_button(3,2,y,L"이 거점 태수로",ActGovernor,sedit::governor_set_check(w,home_base,id));}
    y+=44;
    const bool merit_ok=sedit::person_field_allowed(w,id,sedit::FieldMerit);const auto value=[&](unsigned f) {const sedit::PersonField *k=sedit::person_field(f);return k?sedit::read_person_field(p,*k):0u;};
    const int merit=static_cast<int>(value(sedit::FieldMerit))-static_cast<int>(sedit::MeritBias);const unsigned rank=value(sedit::FieldMeritRank),troops=value(sedit::FieldMeritTroops),area=value(sedit::FieldMeritArea);
    const Why why(L"군주와 아직 나오지 않은 무장은 공로가 없습니다.");card_head(y,L"공로");y+=28;
    num_stepper(grid_x(2,0),y,L"시작 공로",merit,-1000,12000,sedit::FieldMerit,merit_ok,78,merit_ok?std::to_wstring(merit):std::wstring(L"없음"),merit_ok);text(grid_x(2,1),y,grid_w(2),28,L"보통 100, Shift 1000씩",FTiny,tone::Muted,DT_RIGHT);y+=34;
    const auto choice=[&](const wchar_t *name,unsigned n,unsigned hot_id,unsigned now,const auto &word) {text(24,y,78,28,name,FSmall,merit_ok?tone::Muted:tone::Off);const double room=GridW-82,bw=(room-(n-1)*4)/n;for(unsigned k=0;k<n;++k)button(106+k*(bw+4),y,bw,28,word(k),hot_id,k,merit_ok,merit_ok && now==k,SPlain,n>5?FTiny:FSmall);y+=33;};
    choice(L"공로 랭크",7,HMeritRank,rank,[](unsigned k) {return k?std::wstring(sedit::names::merit_rank(k)):std::wstring(L"없음");});
    const auto pick=[](unsigned k) {return k?L"선택 "+std::to_wstring(k):std::wstring(L"없음");};choice(L"지휘 병사",4,HMeritTroops,troops,pick);choice(L"담당 지역",4,HMeritArea,area,pick);
    std::wstring hint=home?L"등장 도시는 「"+base_name(w,home_base)+L"」입니다. ":std::wstring();
    if(st==sedit::StCaptive)hint+=(shown_force(w,p)?L"「"+force_name(w,shown_force(w,p))+L"」에서 잡혀 온 포로입니다. ":std::wstring(L"원소속 세력이 없는 포로입니다. "))+L"「포로로」를 다시 누르면 원소속을 바꿉니다. ";
    hint+=!editable && !dead?L"군주와 도독은 여기서 옮기거나 신분을 바꿀 수 없습니다.":dead?L"되살리면 고른 거점에 재야로 나옵니다. 졸년과 등장이 맞지 않으면 함께 고칩니다.":independent?L"「세력 세우기」는 지금 거점을 들고 독립합니다. 이때 되돌리기 기록이 지워집니다.":L"태수 우선을 켜면 게임이 태수를 다시 고를 때 먼저 태수가 됩니다.";
    if(low-y>=22)para(24,y+2,432,low-y-2,hint,FTiny,tone::Muted);
}
static void card_mind(const sedit::World &w,uint8_t *p,double y,double low) {
    using namespace gfx;const auto value=[&](unsigned f) {const sedit::PersonField *k=sedit::person_field(f);return k?sedit::read_person_field(p,*k):0u;};
    const unsigned pr=value(sedit::FieldPrinciple),pol=value(sedit::FieldPolicy);const uint32_t mask=value(sedit::FieldFormation);
    text(24,y,78,28,L"주의",FSmall,tone::Muted);{const double bw=(GridW-82-6*4)/7;for(unsigned k=0;k<7;++k) {const wchar_t *n=sedit::names::principle(k);button(106+k*(bw+4),y,bw,28,n?std::wstring(n):std::to_wstring(k),HPrinciple,k,true,pr==k,SPlain,FTiny);}}
    y+=34;text(24,y,78,28,L"정책",FSmall,tone::Muted);button(106,y,130,28,(pol?sedit::names::policy_name(w,pol):std::wstring(L"없음"))+L" ▼",HAct,ActPolicyPick,true,false,SPlain,FSmall);stepper(sedit::FieldPolicyLevel,244,y,w,p,false);
    y+=36;card_head(y,L"쓸 수 있는 진형");y+=28;
    {unsigned i=0;for(unsigned k=1;k<=sedit::FormationLearnMax;++k)if(sedit::formation_officer(k)) {button(grid_x(4,i%4),y+(i/4)*32.0,grid_w(4),28,formation_label(k),HFormBit,k,true,((mask>>k)&1u)!=0,SPlain,FSmall);++i;}y+=((i+3)/4)*32.0+4;}
    card_head(y,L"내면 (−20~20, 괄호는 원작 1~5단계)");y+=28;
    for(unsigned k=0;k<sedit::InnerFields;++k)stepper(sedit::FieldInner+k,grid_x(2,k%2),y+(k/2)*31.0,w,p,false);
    y+=(sedit::InnerFields/2)*31.0+4;
    if(low-y>=40 && !inner_words(p,y,std::min(92.0,low-y)))para(24,y,432,low-y,L"내면에 마우스를 올리면 무엇에 쓰이는지 보입니다. 땅 진형은 5개까지 켤 수 있습니다. 숫자는 10씩, Shift를 누르면 1씩 바뀝니다.",FTiny,tone::Muted);
}
static void card_face(const sedit::World &w,uint8_t *p,double y,double low) {
    using namespace gfx;const unsigned id=static_cast<unsigned>(m.person);const auto value=[&](unsigned f) {const sedit::PersonField *k=sedit::person_field(f);return k?sedit::read_person_field(p,*k):0u;};
    const unsigned face=face_of(p),who=face<=sedit::FaceMax?users(w).face[face]:0u;const bool added=faces_read::own_face(face);
    draw_face(p,24,y+2,106,tone::Gold);hot(24,y+2,106,106,HAct,ActCardFace);
    button(138,y+2,155,32,L"얼굴 고르기 ▶",HAct,ActFaceGrid,true,false,SPlain,FSmall);
    {std::wstring word;const bool can=added && photo::can_again(face,word);if(!added)word=L"게임에 처음부터 있는 얼굴은 자리가 정해져 있습니다. 「얼굴 고르기」에서 내 그림을 넣으면 맞출 수 있습니다.";const Why why(word.c_str());button(301,y+2,155,32,L"얼굴 맞추기 ▶",HAct,ActPicAgain0,can,false,SPlain,FSmall);}
    fit_text(138,y+38,318,24,L"얼굴 #"+std::to_wstring(face)+(who && who!=id?L" · "+person_name(w,who)+L"의 얼굴":added?std::wstring(share::made_face(face)?L" · 만든 얼굴":share::shown(face)?L" · 시나리오에 든 그림":L" · 신무장 그림"):std::wstring()),FTiny,tone::Muted,DT_LEFT);
    const unsigned sex=value(sedit::FieldGender);button(138,y+74,155,32,L"남성",HAct,ActMale,true,sex==0,SPlain,FSmall);button(301,y+74,155,32,L"여성",HAct,ActFemale,true,sex==1,SPlain,FSmall);
    y+=118;const unsigned voice=value(sedit::FieldVoice),own=value(sedit::FieldOwnVoice);const Users &u=users(w);
    const auto like=[&](const std::vector<uint16_t> &v,unsigned n) {const unsigned other=n<v.size()?v[n]:0u;return other && other!=id?L"#"+std::to_wstring(n)+L" · "+person_name(w,other):L"#"+std::to_wstring(n);};
    text(24,y,78,30,L"목소리",FSmall,tone::Muted);button(106,y,252,30,like(u.voice,voice)+L" ▼",HAct,ActVoiceList,true,false,SPlain,FSmall);button(366,y,90,30,L"듣기",HAct,ActHear,true,false,SPlain,FSmall);y+=35;
    const bool has=own>=sedit::OwnVoiceMin;text(24,y,78,30,L"전용 대사",FSmall,tone::Muted);button(106,y,252,30,(has?like(u.own,own):std::wstring(L"없음"))+L" ▼",HAct,ActOwnList,true,false,SPlain,FSmall);{const Why why(L"전용 목소리를 먼저 고르세요.");button(366,y,90,30,L"듣기",HAct,ActHearOwn,has,false,SPlain,FSmall);}
    y+=38;const unsigned clan=value(sedit::FieldClan);uint8_t *head=sedit::person_num(w,clan);
    grid_number(0,y,L"집안",clan,0,sedit::MaxPersonNumber,sedit::FieldClan);fit_text(grid_x(2,1),y,grid_w(2),28,clan==id?std::wstring(L"자기 집안"):head?person_name_of(head)+L"의 집안":clan?L"집안 #"+std::to_wstring(clan):std::wstring(L"없음"),FSmall,tone::Text,DT_LEFT);
    y+=38;const bool made=sedit::new_person_number(id);const double end=low-(made?40:0);
    text_head(y,written_by_hand(sedit::TextBio,id)?L"열전 (직접 쓴 글)":L"열전 (눌러서 고치기)",sedit::TextBio,id,L"원래 글로");y+=28;
    {const Why why(L"게임의 열전 함수에 연결하지 못해 고칠 수 없습니다.");if(people::texts_on)long_box(y,end-y,sedit::TextBio,shown_text(sedit::TextBio,id),L"열전을 쓰려면 누르세요 (300자).");else button(24,y,432,34,L"열전은 지금 고칠 수 없습니다",HAct,ActTextOff,false);}
    if(made)button(24,low-34,432,32,compose_now<m.drop_armed && m.drop_for==about_now?L"정말 이 무장 지우기":L"이 무장 지우기",HAct,ActDropThing,true,false,SDanger,FSmall);
}
// ---- 세력 고르기: the officer joins it (his city when it is theirs, else where the ruler lives), or leaves for 재야
static unsigned force_seat(const sedit::World &w,unsigned f) {
    uint8_t *p=f?sedit::force_ruler(w,f):nullptr;const unsigned at=p?sedit::field<uint16_t>(p,sedit::off::PersonLocation):0u;if(at && sedit::base_at(w,at) && sedit::base_force(w,at)==f)return at;
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b) && sedit::city_number(b) && sedit::base_force(w,b)==f)return b;
    return 0;
}
static void force_choice(const sedit::World &w,double y,double low,unsigned now,const std::wstring &head,unsigned close) {
    using namespace gfx;text(24,y,324,32,head,FHead,tone::Title);button(grid_x(4,3),y,grid_w(4),32,L"닫기",HAct,close,true,false,SPlain,FSmall);
    std::vector<Row> rows;{Row r;r.text=L"재야 (섬기는 세력 없음)";r.value=0;r.order=0;r.head=true;r.selected=!now;rows.push_back(r);}
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f) && force_seat(w,f)) {
        unsigned cities=0;for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))cities+=sedit::base_at(w,b) && sedit::city_number(b) && sedit::base_force(w,b)==f;
        Row r;r.text=force_name(w,f);r.value=static_cast<int>(f);r.order=f;r.number=f;r.right=L"성 "+std::to_wstring(cities)+L"곳";r.selected=f==now;rows.push_back(r);
    }
    search_box(LCardForce,24,y+40,432);filter_rows(LCardForce,rows);list_box(LCardForce,24,y+76,432,low-y-76,rows,L"맞는 세력이 없습니다.");
}
static void join_force(const sedit::World &w,unsigned n,unsigned f) {
    uint8_t *p=sedit::person_num(w,n);if(!p)return;const std::wstring name=person_name_of(p);const unsigned loc=sedit::field<uint16_t>(p,sedit::off::PersonLocation),st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
    if(!f) {
        if(st==sedit::StFree) {session::say(L"이미 재야입니다.");return;}
        if(live_structure(sedit::Op{sedit::OpKind::PersonFree,n,0,0}))session::say(L"「"+name+L"」을 재야로 돌렸습니다.");else session::say(L"군주·도독과 미등장·사망 무장은 재야로 돌릴 수 없습니다.");
        return;
    }
    if(st!=sedit::StCaptive && sedit::person_force_of(w,p)==f) {session::say(L"이미 「"+force_name(w,f)+L"」의 무장입니다.");return;}
    const unsigned b=loc && sedit::base_at(w,loc) && sedit::base_force(w,loc)==f?loc:force_seat(w,f);std::vector<sedit::Op> ops;bool dead=false;
    if(!b || !put_ops(w,n,b,ops,dead,0) || !live_structure_ops(ops)) {session::say(L"「"+name+L"」은 다른 세력에 넣을 수 없습니다 (군주·도독은 그대로).");return;}
    session::say(L"「"+name+L"」을 「"+force_name(w,f)+L"」에 넣었습니다. 지금 「"+base_name(w,b)+L"」에 있습니다."+(dead?L" 되살려서 넣었습니다.":L""));
}
// ---- the card
static bool card_picks() {return m.dest || m.revive || m.home_pick || m.hold;}
static void person_card(const sedit::World &w) {
    using namespace gfx;const unsigned id=static_cast<unsigned>(m.person);const About about(AbPerson,id);uint8_t *p=sedit::person_num(w,id);if(!p)return;const double low=screen_height()-16;
    if(m.face_pick || m.voice_pick) {   // the whole height for the pictures and the voices
        const double was=bottom;oy=-90;bottom=BodyBottom+BodyShift;const bool there=body_face_grid(w,p) || body_voice_list(w,p);oy=0;bottom=was;if(there)return;
    }
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus),f=shown_force(w,p),b=place_of(w,p);
    // who: the face, three boxes, 세력 · 성 · 신분
    draw_face(p,24,PersonHead,92,hovering(HAct,ActCardFace)?tone::White:tone::Gold);hot(24,PersonHead,92,92,HAct,ActCardFace);
    static const wchar_t *const hints[3]={L"성",L"이름",L"자"};constexpr double ChipW3=(332-16)/3.0;
    for(unsigned k=0;k<3;++k)text_box(124+k*(ChipW3+8),PersonHead,ChipW3,32,TfText,sedit::TextSurname+k,sedit::person_text(p,sedit::TextSurname+k),hints[k]);
    {const Why why(L"군주와 도독은 세력을 바꿀 수 없습니다. 「세력」 화면에서 군주를 먼저 바꾸세요.");button(124,PersonHead+38,ChipW3,30,(f?(st==sedit::StCaptive?L"포로 ":L"")+force_name(w,f):std::wstring(st==sedit::StFree?L"재야":L"세력 없음"))+L" ▼",HAct,ActCardForce,!put_refused(p),m.card_pick==PickForce,SPlain,FSmall);}
    {const Why why(L"군주와 도독은 옮길 수 없습니다.");button(124+ChipW3+8,PersonHead+38,ChipW3,30,(b?base_name(w,b):std::wstring(L"거점 없음"))+L" ▼",HAct,ui_mode()==ModeTable?ActBulkBase:ActCardBase,!put_refused(p),m.dest || m.revive,SPlain,FSmall);}
    button(124+2*(ChipW3+8),PersonHead+38,ChipW3,30,std::wstring(status_word(st))+L" ▼",HPage,3,true,m.page==3,SPlain,FSmall);
    {const sedit::PersonField *fy=sedit::person_field(sedit::FieldYear+1);const int born=fy?static_cast<int>(sedit::read_person_field(p,*fy)):0,begin=static_cast<int>(session::year?session::year:start_year);
     fit_text(124,PersonHead+71,2*ChipW3+8,22,L"무장 #"+std::to_wstring(id)+(born && begin>=born?L" · 시작할 때 "+std::to_wstring(begin-born+1)+L"세":std::wstring())+(b && governor_of(w,b)==id?L" · 「"+base_name(w,b)+L"」 "+status_word(st):std::wstring()),FTiny,tone::Muted,DT_LEFT);}
    {const Why why(L"지도에 없는 무장입니다 (미등장·사망).");button(124+2*(ChipW3+8),PersonHead+72,ChipW3,20,L"지도에서 보기",HAct,ActTableMap,b!=0,false,SPlain,FTiny);}   // edui1227-26: the press comparison found it gone
    double y=PersonRows;
    if(m.made==id) {   // just made: what it became, and the next steps
        fill(24,y,432,64,tone::Made);frame(24,y,432,64,tone::MadeEdge);fit_text(34,y+4,412,24,L"새 무장 「"+person_name_of(p)+L"」을 만들었습니다. 지금 「"+(b?base_name(w,b):std::wstring(L"?"))+L"」의 "+(f?force_name(w,f)+L" 무장":std::wstring(L"재야"))+L"입니다.",FSmall,tone::MadeInk,DT_LEFT);
        const double bw=(412-24)/4.0;const auto next=[&](unsigned i,const wchar_t *t,unsigned act) {button(34+i*(bw+8),y+31,bw,28,t,HAct,act,true,false,SPlain,FSmall);};
        next(0,L"얼굴 넣기",ActCardFace);next(1,f?L"세력 바꾸기":L"세력에 넣기",ActCardForce);next(2,L"하나 더",ActNewPerson);next(3,L"닫기",ActMadeClose);y+=70;
    }
    if(m.card_pick==PickForce) {force_choice(w,y,low,st==sedit::StCaptive?0u:f,L"어느 세력에 넣을까요",ActCardPickClose);return;}
    const auto lists=[&](double from,double at,auto draw) {   // the lists of the old page, from the row down
        const double was=bottom;oy=at-from;bottom=low+8-oy;draw();oy=0;bottom=was;
    };
    if(card_picks()) {lists(372,y,[&]{list_low=low-oy;detail_status(w,p,st,sedit::field<uint16_t>(p,sedit::off::PersonLocation));list_low=0;});return;}
    // the rows
    static const struct {unsigned page;const wchar_t *name;uint32_t c;} rows[6]={{1,L"능력 · 개성 · 전법",tone::Accent},{0,L"연도 · 충성 · 상성",tone::Danger},{2,L"관계",tone::KindForce},{3,L"신분 · 관직 · 공로",tone::Muted},{4,L"성향",tone::KindLand},{5,L"얼굴 · 목소리 · 집안",tone::KindPerson}};
    unsigned open=0;while(open<6 && rows[open].page!=m.page)++open;if(open>5) {open=0;m.page=CardMain;}
    const double inside=low-y-6*PersonRow;
    for(unsigned i=0;i<6;++i) {
        const bool on=i==open,hv=hovering(HPage,rows[i].page);
        if(on)plate(24,y,432,PersonRow-3,tone::On,tone::On2,tone::OnEdge);else {fill(24,y,432,PersonRow-3,hv?tone::RowSel:tone::Row);if(hv)frame(24,y,432,PersonRow-3,tone::White,2);}
        fill(24,y,5,PersonRow-3,rows[i].c);text(38,y,190,PersonRow-3,rows[i].name,FSmall,on?tone::OnInk:tone::Title);
        fit_text(196,y,252,PersonRow-3,on?std::wstring(L"▼"):row_words(w,p,rows[i].page)+L" ▶",FTiny,on?tone::OnInk:tone::Text,DT_RIGHT);
        hot(24,y,432,PersonRow-3,HPage,rows[i].page);y+=PersonRow;
        if(!on)continue;
        const double from=y+4,to=y+inside-4;y+=inside;
        if(m.page==1 && (m.picker || m.item_pick))lists(284,from,[&]{bottom=to-oy;list_low=to-oy;detail_slots(w,p);list_low=0;});
        else if(m.page==2 && m.rel_slot>=0)lists(284,from,[&]{list_low=to-oy;detail_relations(w,p);list_low=0;});
        else if(m.page==3 && m.post_pick && sedit::person_field_allowed(w,id,sedit::FieldPost))lists(372,from,[&]{list_low=to-oy;detail_status(w,p,st,sedit::field<uint16_t>(p,sedit::off::PersonLocation));list_low=0;});
        else if(m.page==4 && m.policy_pick)lists(284,from,[&]{list_low=to-oy;detail_policy(w,p);list_low=0;});
        else if(m.page==1)card_main(w,p,from,to);else if(m.page==0)card_years(w,p,from,to);else if(m.page==2)card_relations(w,p,from,to);else if(m.page==3)card_status(w,p,from,to);else if(m.page==4)card_mind(w,p,from,to);else card_face(w,p,from,to);
    }
}
static std::vector<unsigned> made_now;   // made in this sitting
// ---- 새 무장 (DESIGN 3): whom to take after, the name, 세력, 성 - and only 「이 무장 만들기」 makes him
static unsigned make_city(const sedit::World &w) {return sedit::city_number(m.mk_city) && sedit::base_at(w,m.mk_city)?m.mk_city:sedit::city_number(m.base_detail) && sedit::base_at(w,m.base_detail)?m.base_detail:1u;}
static std::wstring next_new_name(const sedit::World &w) {   // 신 무장1, 신 무장2 …: several without a name stay apart
    unsigned most=0;sedit::each_person(w,[&](unsigned,uint8_t *p) {const std::wstring s=sedit::person_text(p,sedit::TextSurname),g=sedit::person_text(p,sedit::TextGiven);if(s==L"신" && g.size()>2 && g.compare(0,2,L"무장")==0) {unsigned v=0;for(size_t i=2;i<g.size() && g[i]>=L'0' && g[i]<=L'9';++i)v=v*10+(g[i]-L'0');most=std::max(most,v);}});
    return L"무장"+std::to_wstring(most+1);
}
static void make_open(const sedit::World &w) {
    copy_open(CopyNewPerson);m.mk_chosen=false;m.mk_from=0;m.mk_force=0;m.mk_city=0;for(std::wstring &s:m.mk_name)s.clear();m.card_pick=PickNone;
    if(sedit::city_number(m.base_detail) && !m.people_all)m.mk_city=m.base_detail;
    else if(m.person>0)if(uint8_t *p=sedit::person_num(w,static_cast<unsigned>(m.person)))if(const unsigned b=place_of(w,p))if(sedit::city_number(b))m.mk_city=b;
    if(!m.mk_city)m.mk_city=make_city(w);
}
static void city_choice(const sedit::World &w,double y,double low) {   // the list of cities for one who is being made, and for those who come from another scenario
    using namespace gfx;text(24,y,324,32,L"어느 성에 둘까요",FHead,tone::Title);button(grid_x(4,3),y,grid_w(4),32,L"닫기",HAct,ActCardPickClose,true,false,SPlain,FSmall);std::vector<Row> rows;
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b) && sedit::city_number(b)) {Row r;r.text=base_name(w,b);r.right=sedit::base_force(w,b)?force_name(w,sedit::base_force(w,b)):std::wstring(L"빈 성");r.number=b;r.order=b;r.value=static_cast<int>(b);r.selected=b==make_city(w);rows.push_back(r);}
    search_box(LCardCity,24,y+40,432);filter_rows(LCardCity,rows);list_box(LCardCity,24,y+76,432,low-y-76,rows,L"맞는 성이 없습니다.");
}
static void make_page(const sedit::World &w) {
    using namespace gfx;const double low=screen_height()-16,under=low-258;const About about(AbPerson,0);
    text(24,104,grid_w(2),32,L"새 무장 만들기",FHead,tone::Title);button(grid_x(4,2),104,grid_w(4),32,L"데려오기",HAct,ActGuests,people::officers_on,false,SPlain,FSmall);button(grid_x(4,3),104,grid_w(4),32,L"그만두기",HAct,ActCopyClose,true,false,SPlain,FSmall);
    if(m.card_pick==PickMakeForce)force_choice(w,144,under-8,m.mk_force,L"어느 세력에 넣을까요",ActCardPickClose);
    else if(m.card_pick==PickMakeCity)city_choice(w,144,under-8);
    else {
        fit_text(24,140,432,24,L"1. 본뜰 무장을 고르세요. 능력·개성·전법·얼굴을 가져옵니다.",FSmall,tone::Text,DT_LEFT);
        std::vector<Row> rows;{Row r;r.text=L"빈 칸에서 시작";r.value=0;r.order=0;r.head=true;r.selected=m.mk_chosen && !m.mk_from;rows.push_back(r);}
        sedit::each_person(w,[&](unsigned n,uint8_t *p) {Row r=officer_row(p,n);r.order=1+n;r.selected=m.mk_chosen && m.mk_from==n;rows.push_back(r);});
        search_box(LCopyPick,24,168,432);filter_rows(LCopyPick,rows);list_box(LCopyPick,24,204,432,under-8-204,rows,L"맞는 무장이 없습니다.");
    }
    double y=under;card_line(y);y+=6;fit_text(24,y,432,24,L"2. 이름과 자리를 정하세요. 나중에 언제든 다시 고칩니다.",FSmall,tone::Text,DT_LEFT);y+=30;
    uint8_t *o=m.mk_from?sedit::person_num(w,m.mk_from):nullptr;if(o)draw_face(o,24,y,84,tone::Gold);else {fill(24,y,84,84,tone::Field);frame(24,y,84,84,tone::GoldDim);text(24,y,84,84,m.mk_chosen?L"빈 얼굴":L"?",FSmall,tone::Muted,DT_CENTER);}
    const std::wstring named=next_new_name(w);const wchar_t *const hints[3]={L"성",L"이름",L"자"};constexpr double NameW=(340-16)/3.0;
    for(unsigned k=0;k<3;++k)text_box(116+k*(NameW+8),y,NameW,34,TfDraft,k,m.mk_name[k],k==0?L"신":k==1?named:std::wstring(hints[k]));
    const unsigned city=make_city(w);button(116,y+46,166,34,(m.mk_force?force_name(w,m.mk_force):std::wstring(L"재야"))+L" ▼",HAct,ActMakeForce,true,m.card_pick==PickMakeForce,SPlain,FSmall);button(290,y+46,166,34,base_name(w,city)+L" ▼",HAct,ActMakeCity,true,m.card_pick==PickMakeCity,SPlain,FSmall);
    y+=94;fit_text(24,y,432,24,!m.mk_chosen?std::wstring(L"아직 만들어지지 않았습니다. 본뜰 무장을 먼저 고르세요."):L"아직 만들어지지 않았습니다. 아래를 누르면 「"+base_name(w,city)+L"」에 "+(m.mk_force?force_name(w,m.mk_force)+L" 무장으로":std::wstring(L"재야로"))+L" 생깁니다.",FSmall,tone::AccentHi,DT_LEFT);
    fit_text(24,y+24,432,22,L"성은 지도에서 눌러도 됩니다.",FTiny,tone::Muted,DT_LEFT);
    {const Why why(L"본뜰 무장이나 「빈 칸에서 시작」을 먼저 고르세요.");button(24,low-42,432,40,L"이 무장 만들기",HAct,ActMakePerson,m.mk_chosen,false,SPrimary);}
}
static void make_force(const sedit::World &w,unsigned f) {m.mk_force=f;if(f && sedit::base_force(w,make_city(w))!=f)if(const unsigned b=force_seat(w,f))m.mk_city=b;m.card_pick=PickNone;}
static bool make_place(const sedit::World &w,unsigned b) {   // from the list or from the map
    if(!sedit::city_number(b) || !sedit::base_at(w,b)) {session::say(L"새 무장은 성에서 시작합니다. 성을 누르세요.");return false;}
    const bool left=m.mk_force && sedit::base_force(w,b)!=m.mk_force;m.mk_city=b;m.card_pick=PickNone;
    session::say(L"새 무장을 「"+base_name(w,b)+L"」에 둡니다."+(left?L" 「"+force_name(w,m.mk_force)+L"」의 성이 아니라서 재야로 바꿨습니다.":L""));if(left)m.mk_force=0;return true;
}
static void make_now(const sedit::World &w) {
    if(!m.mk_chosen) {session::say(L"본뜰 무장을 먼저 고르세요.");return;}
    if(m.text_field)end_text(true);
    std::wstring name[3]={m.mk_name[0],m.mk_name[1],m.mk_name[2]};if(name[0].empty() && name[1].empty()) {name[0]=L"신";name[1]=next_new_name(w);} else if(name[0].empty())name[0].swap(name[1]);   // the game shows no name without the first box
    if(const unsigned id=person_from(m.mk_from,make_city(w),m.mk_force,name)) {m.copy_pick=CopyNone;m.card_pick=PickNone;m.made=id;m.page=CardMain;made_now.push_back(id);}
}
// ---- 모든 무장 (edui1227-1, 29): 찾기 on top looks through everybody; 「보기」 and 「조건」 narrow the list only while nothing is written there
enum PeopleGroup:unsigned {PgMade=0,PgHere,PgUnborn,PgDead};
static unsigned people_group(uint8_t *p,unsigned n) {
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);return sedit::new_person_number(n)?PgMade:st==sedit::StDead?PgDead:st==0 || st==sedit::StHidden || st==sedit::StUnfound?PgUnborn:PgHere;
}
static unsigned people_conditions() {unsigned n=(m.compat_base>=0?1u:0u)+(m.plist_mode==1 && m.trait_find?1u:0u);for(const bool on:m.stat_on)n+=on;return n;}
static void view_choice(const sedit::World &w,double y,double low) {   // 「보기」: who is listed
    using namespace gfx;text(24,y,324,32,L"누구를 볼까요",FHead,tone::Title);button(grid_x(4,3),y,grid_w(4),32,L"닫기",HAct,ActCardPickClose,true,false,SPlain,FSmall);
    static const wchar_t *const views[7]={L"모두",L"현역 (세력에 있는 무장)",L"재야",L"포로",L"아직 나오지 않은 무장",L"사망한 무장",L"새로 만든 무장"};unsigned count[7]={};
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);++count[0];for(unsigned k=1;k<6;++k)count[k]+=status_pass(st,k);count[6]+=sedit::new_person_number(n);});
    std::vector<Row> rows;for(unsigned k=0;k<7;++k) {Row r;r.text=views[k];r.right=std::to_wstring(count[k])+L"명";r.value=static_cast<int>(k);r.order=k;r.selected=m.see_force<0 && m.see==k;rows.push_back(r);}
    {Row r;r.text=L"무소속";r.value=100;r.order=7;r.selected=m.see_force==0;rows.push_back(r);}
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f)) {Row r;r.text=force_name(w,f);r.key=r.text+L" 세력";r.right=L"세력";r.value=static_cast<int>(100+f);r.order=100+f;r.selected=m.see_force==static_cast<int>(f);rows.push_back(r);}
    search_box(LCardForce,24,y+40,432);filter_rows(LCardForce,rows);list_box(LCardForce,24,y+76,432,low-y-76,rows,L"맞는 것이 없습니다.");
}
static void people_card(const sedit::World &w) {
    using namespace gfx;const double low=screen_height()-16;const bool finds=!query_of(LPeople).empty();
    {const Why why(L"게임의 무장 함수에 연결하지 못했거나 빈자리가 없어 새 무장을 만들 수 없습니다.");button(grid_x(3,0),104,grid_w(3),36,L"+ 새 무장 만들기",HAct,ActNewPerson,people::officers_on && sedit::free_new_person(w)!=0,false,SPrimary);grid_button(3,1,104,L"무장 데려오기",ActGuests,people::officers_on && sedit::free_new_person(w)!=0,false,SPlain,HAct,36);}
    grid_button(3,2,104,m.put_mode?L"여러 명 옮기기: 켬":L"여러 명 옮기기",ActPutMode,true,m.put_mode,SPlain,HAct,36);
    if(m.card_pick==PickView) {view_choice(w,148,low);return;}
    if(m.plist_mode==1 && !m.trait_find) {   // the trait to look for
        std::vector<unsigned> held(sedit::LastTrait+1,0);std::vector<Row> rows;
        sedit::each_person(w,[&](unsigned,uint8_t *p) {for(const uint32_t t:sedit::trait_row(p))if(t && t<=sedit::LastTrait)++held[t];});
        for(unsigned t=1;t<=sedit::last_trait();++t) {const std::wstring n=table_name(w,sedit::off::TraitTable,t,sedit::last_trait());if(n.empty())continue;Row r;r.text=n;r.number=t;r.value=static_cast<int>(t);r.order=t;r.right=std::to_wstring(held[t])+L"명";r.dim=!held[t];rows.push_back(r);}
        text(24,148,324,32,L"찾을 개성을 고르세요",FHead,tone::Title);button(grid_x(4,3),148,grid_w(4),32,L"닫기",HMode,10,true,false,SPlain,FSmall);
        search_box(LTraitPick,24,188,432);filter_rows(LTraitPick,rows);list_box(LTraitPick,24,224,432,low-224,rows,L"맞는 개성이 없습니다.");return;
    }
    if(m.plist_mode==2 && m.bond_of) {   // everyone linked to one officer
        std::vector<Row> rows;for(const sedit::BondRow &b:sedit::bonds_of(w,m.bond_of))if(uint8_t *p=sedit::person_num(w,b.number)) {Row r=officer_row(p,b.number);r.right=sedit::bond_word(b.kind);r.key=r.text+r.right;r.order=b.kind;r.stats=false;rows.push_back(r);}
        fit_text(24,148,grid_x(4,2)-32,32,L"「"+person_name(w,m.bond_of)+L"」의 인연 "+std::to_wstring(rows.size())+L"명",FBody,tone::Title,DT_LEFT);
        button(grid_x(4,2),148,grid_w(4),32,L"다른 무장",HAct,ActBondsOther,true,false,SPlain,FSmall);button(grid_x(4,3),148,grid_w(4),32,L"닫기",HMode,10,true,false,SPlain,FSmall);
        search_box(LPeople,24,188,432);sort_or_filter(LPeople,rows);list_box(LPeople,24,224,432,low-224,rows,L"이어진 무장이 없습니다.");return;
    }
    search_box(LPeople,24,148,432);const unsigned conditions=people_conditions();const bool open=m.card_pick==PickConditions;
    static const wchar_t *const views[7]={L"모두",L"현역",L"재야",L"포로",L"미등장",L"사망",L"새로 만든 무장"};
    grid_button(2,0,184,L"보기: "+(m.see_force>=0?force_filter_name(w,m.see_force):std::wstring(views[m.see<7?m.see:0]))+L" ▼",ActListView,true,m.see_force>=0 || m.see!=0);
    grid_button(2,1,184,conditions?L"조건 "+std::to_wstring(conditions)+L"개 "+(open?L"▲":L"▼"):std::wstring(L"조건 더하기 ")+(open?L"▲":L"▼"),ActListConditions,true,open || conditions!=0);
    // about 1,850 officers: the rows are built again only when what they show can change (local406)
    static std::vector<Row> cached;static std::wstring cached_key;std::vector<Row> rows;
    std::wstring key=std::to_wstring(reinterpret_cast<uintptr_t>(w.root))+L"|"+std::to_wstring(m.see)+L"|"+std::to_wstring(m.see_force)+L"|"+std::to_wstring(m.plist_mode)+L"|"+std::to_wstring(m.trait_find)+L"|"+std::to_wstring(edit::dirty)
        +L"|"+std::to_wstring(edit::undo.size())+L"|"+std::to_wstring(edit::current.ops.size())+L"|"+std::to_wstring(people_epoch)+L"|"+query_of(LPeople)+L"|"+std::to_wstring(made_now.size())+L"|";
    for(unsigned k=0;k<5;++k)key+=std::to_wstring(m.stat_on[k])+std::to_wstring(m.stat_lo[k])+L"-"+std::to_wstring(m.stat_hi[k])+L",";
    key+=(m.filter_or?L"or":L"and")+std::to_wstring(m.psort)+(m.pdesc?L"d":L"a")+std::to_wstring(m.compat_base)+L"~"+std::to_wstring(m.compat_range)+L"|";for(const unsigned n:m.drag_sel)key+=std::to_wstring(n)+L",";
    if(key==cached_key)rows=cached;
    else {
        std::vector<uint8_t> holder;if(m.plist_mode==1) {holder.assign(sedit::MaxPersonNumber+1,static_cast<uint8_t>(0));for(const unsigned n:sedit::trait_holders(w,m.trait_find))holder[n]=1;}
        sedit::each_person(w,[&](unsigned n,uint8_t *p) {
            if(!finds) {
                if(m.see==6?!sedit::new_person_number(n):!status_pass(sedit::field<uint8_t>(p,sedit::off::PersonStatus),m.see))return;
                if(m.see_force>=0 && sedit::person_force_of(w,p)!=static_cast<unsigned>(m.see_force))return;
                if((m.plist_mode==1 && !holder[n]) || !filter_pass(p))return;
            }
            Row r=officer_row(p,n);r.cycle=cycle_allowed(p);r.selected=std::find(m.drag_sel.begin(),m.drag_sel.end(),n)!=m.drag_sel.end();
            r.dim=r.dim || sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StDead;if(sedit::new_person_number(n)) {r.mark=L"새";r.tint=tone::Made;r.fresh=std::find(made_now.begin(),made_now.end(),n)!=made_now.end();}
            rows.push_back(std::move(r));
        });
        if(!filter_rows(LPeople,rows)) {
            sort_people(rows);
            if(!m.psort)std::stable_sort(rows.begin(),rows.end(),[&](const Row &a,const Row &b) {return people_group(sedit::person_num(w,a.number),a.number)<people_group(sedit::person_num(w,b.number),b.number);});   // new, here, not yet here, dead
        }
        cached=rows;cached_key=key;
    }
    double end=low;
    if(open) {   // 능력 · 상성, and the two that have a list of their own
        end=low-226;text(24,end+8,grid_w(3),30,L"찾을 조건",FBody,tone::Title);button(grid_x(3,1),end+8,grid_w(3),30,m.trait_find && m.plist_mode==1?L"개성: "+slot_name(w,sedit::FieldTrait,m.trait_find)+L" ×":std::wstring(L"개성으로 ▶"),HMode,m.plist_mode==1 && m.trait_find?10:11,true,m.plist_mode==1,SPlain,FSmall);
        button(grid_x(3,2),end+8,grid_w(3),30,m.plist_mode==2?L"인연으로 ×":L"인연으로 ▶",HMode,m.plist_mode==2?10:12,true,m.plist_mode==2,SPlain,FSmall);
        oy=end+44-864;people_filters();oy=0;
    }
    const std::wstring head=(finds?L"찾음 ":L"")+std::to_wstring(rows.size())+L"명"+(!m.drag_sel.empty()?L" · 고름 "+std::to_wstring(m.drag_sel.size())+L"명":std::wstring());
    people_heads(220,rows.size(),end-272-30,head);const double foot=30;
    list_box(LPeople,24,244,432,end-244-foot,rows,finds?L"맞는 무장이 없습니다. 이름의 앞 글자나 번호로도 찾습니다.":L"조건에 맞는 무장이 없습니다. 위의 「보기」와 「조건」을 바꿔 보세요.");
    fit_text(24,end-foot+4,432,24,m.plist_mode==2?std::wstring(L"인연을 볼 무장을 누르세요."):m.put_mode?std::wstring(L"옮길 무장을 모두 누른 뒤, 하나를 지도의 성이나 관문으로 끌어 놓으세요."):finds?std::wstring(L"찾을 때는 「보기」와 「조건」에 상관없이 모두에서 찾습니다."):
        std::wstring(L"누르면 카드가 열립니다. 지도로 끌면 그 성에 들어갑니다."),FTiny,tone::Muted,DT_LEFT);
}
// ---- 돌아가기 (edui1227-1 「재수정」): where the player was, kept by itself
struct TrailSpot {int mode=0,tab=0;bool all=false;unsigned base=0,place=0,area=0;int person=-1;unsigned thing=0,page=CardMain;int rows=0;};
static std::vector<TrailSpot> trail;static TrailSpot trail_last;static bool trail_on;
static unsigned spot_thing() {return m.tab==TabTrait?m.trait:m.tab==TabTactic?m.tactic:m.tab==TabTreasure?m.treasure:m.tab==TabForce && m.force_open && m.force_a>0?static_cast<unsigned>(m.force_a):0u;}
static TrailSpot spot_now() {
    TrailSpot s;s.mode=ui_mode();if(s.mode==ModeForm) {s.tab=m.tab;s.thing=m.formation;return s;}if(s.mode==ModeData) {s.tab=m.tab;s.thing=spot_thing();return s;}
    if(s.mode==ModeArea) {s.area=m.area;return s;}if(s.mode==ModeGround)return s;
    if(s.mode==ModeTable) {if(m.t_kind==TkOfficers)s.person=m.person;s.thing=m.t_kind;if(m.t_kind==TkPlaces) {s.base=m.base_detail;s.place=m.place_sel;}s.page=m.page;return s;}
    s.all=m.people_all;s.base=m.people_all?0u:m.base_detail;s.place=m.people_all?0u:m.place_sel;s.person=m.person;s.page=m.page;s.rows=scroll[LPeople];return s;
}
static bool same_spot(const TrailSpot &a,const TrailSpot &b) {if(a.mode==b.mode && (a.mode==ModeTable || a.mode==ModeForm))return true;return a.mode==b.mode && a.tab==b.tab && a.all==b.all && a.base==b.base && a.place==b.place && a.area==b.area && a.person==b.person && a.thing==b.thing;}
static bool spot_empty(const TrailSpot &s) {return s.mode==ModeOfficers && !s.all && !s.base && !s.place && s.person<0;}
static bool spot_stands(const sedit::World &w,const TrailSpot &s) {return (s.person<0 || sedit::person_num(w,static_cast<unsigned>(s.person))) && (!s.base || sedit::base_at(w,s.base)) && (!s.place || sedit::area_at(w,s.place)) && (!s.area || sedit::area_at(w,s.area));}
static void trail_follow() {   // once a picture of the panel
    if(m.make.kind || (new_ui && making()))return;const TrailSpot now=spot_now();
    if(!trail_on) {trail_on=true;trail_last=now;return;}
    if(same_spot(now,trail_last)) {trail_last=now;return;}
    if(!trail.empty() && same_spot(trail.back(),now))trail.pop_back();
    else if(!spot_empty(trail_last)) {trail.push_back(trail_last);if(trail.size()>40)trail.erase(trail.begin());}
    if(spot_empty(now))trail.clear();
    trail_last=now;
}
static const TrailSpot *trail_top(const sedit::World &w) {while(!trail.empty() && (!spot_stands(w,trail.back()) || same_spot(trail.back(),spot_now())))trail.pop_back();return trail.empty()?nullptr:&trail.back();}
static std::wstring spot_word(const sedit::World &w,const TrailSpot &s) {
    if(s.person>=0 && s.mode!=ModeTable)return person_name(w,static_cast<unsigned>(s.person));
    if(s.mode==ModeTable)return L"집중 편집";if(s.mode==ModeForm)return L"진형";if(s.mode==ModeArea)return s.area?area_label(w,s.area)+L" 영역":std::wstring(L"영역");if(s.mode==ModeGround)return L"지형";
    if(s.mode==ModeData) {if(s.tab==TabForce)return s.thing?force_name(w,s.thing):std::wstring(L"세력");for(const DataPage &p:data_pages)if(p.tab==s.tab)return p.name;return L"자료";}
    return s.all?std::wstring(L"모든 무장"):s.base?base_name(w,s.base):s.place?area_label(w,s.place):std::wstring(L"처음 화면");
}
static void spot_go(const sedit::World &w,const TrailSpot &s) {
    if(s.mode==ModeTable) {enter_table();if(s.thing)table_kind(s.thing);if(s.thing==TkPlaces) {if(s.place)choose_town(s.place);else choose_base(s.base);}else if(s.person>=0) {table_mark(static_cast<unsigned>(s.person),true);++m.t_sel_serial;table_settle();reveal[LTable]=s.person;}}
    else if(s.mode==ModeArea) {set_tab(TabArea);choose_area(s.area);}
    else if(s.mode==ModeGround)set_tab(TabTerrain);
    else if(s.mode==ModeForm) {set_tab(TabFormation);if(form_here(w,s.thing))m.formation=s.thing;}
    else if(s.mode==ModeData) {
        set_tab(s.tab);if(s.tab==TabBase)m.base_mode=2;
        if(s.tab==TabTrait)m.trait=s.thing;else if(s.tab==TabTactic)m.tactic=s.thing;else if(s.tab==TabTreasure)m.treasure=s.thing;else if(s.tab==TabForce && s.thing) {m.force_a=static_cast<int>(s.thing);m.force_open=true;}
    } else {set_tab(TabBase);if(s.place)choose_town(s.place);else choose_base(s.base);m.people_all=s.all;scroll[LPeople]=s.rows;if(s.person>=0)open_person(static_cast<unsigned>(s.person));}
    m.page=s.person>=0?s.page:m.page;(void)w;
}
static void go_back() {
    const sedit::World w=game_world();const TrailSpot *top=trail_top(w);if(!top) {go_home();return;}
    const TrailSpot s=*top;trail.pop_back();spot_go(w,s);trail_last=spot_now();++map_rev;
}
static void home_open();   // scenario_editor_recent.inl
static void go_home() {set_tab(TabBase);choose_base(0);trail.clear();trail_on=false;session::message.clear();++map_rev;home_open();}
static void back_button_new(const sedit::World &w,double x,double y,double wide) {   // 「◀ 낙양」, or 「처음 화면」
    const TrailSpot *top=trail_top(w);std::wstring words=top?L"◀ "+spot_word(w,*top):spot_empty(spot_now())?std::wstring(L"◀ 뒤로"):std::wstring(L"◀ 처음 화면");const Why why(L"돌아갈 곳이 아직 없습니다.");
    if(gfx::text_width(words,gfx::FSmall)+gfx::X(16)>gfx::X(wide)) {while(words.size()>4 && gfx::text_width(words+L"…",gfx::FSmall)+gfx::X(16)>gfx::X(wide))words.pop_back();words+=L"…";}   // edui1227-35: a long name of the player's
    button(x,y,wide,32,words,HAct,ActGoBack,top || !spot_empty(spot_now()),false,SPlain,gfx::FSmall);
}
// ---- presses
static bool person_card_act(const sedit::World &w,unsigned code,unsigned about) {
    const auto lists=[&](unsigned pick) {m.card_pick=m.card_pick==pick?static_cast<unsigned>(PickNone):pick;m.dest=m.revive=m.home_pick=m.hold=false;m.tool=ToolNone;for(const unsigned l:{static_cast<unsigned>(LCardForce),static_cast<unsigned>(LCardCity)}) {scroll[l]=0;search[l].clear();}};
    switch(code) {
    case ActGoBack:go_back();return true;
    case ActGuests:case ActGuestFrom:case ActGuestAll:case ActGuestNone:case ActGuestGo:case ActGuestView0:case ActGuestView0+1:case ActGuestView0+2:return guest_act(code);   // edui1227-34
    case ActCardFace:if(target(about,AbPerson)) {m.card_pick=PickNone;m.page=5;people_act(ActFaceGrid,now_ms(),about);}return true;
    case ActCardForce:if(target(about,AbPerson))lists(PickForce);return true;
    case ActTableMap:if(const unsigned n=target(about,AbPerson))if(uint8_t *p=sedit::person_num(w,n))if(const unsigned b=place_of(w,p))look_at(area_centre(w,base_area_of(w,b)));return true;   // the card stays open
    case ActCardBase:if(const unsigned n=target(about,AbPerson))if(uint8_t *p=sedit::person_num(w,n)) {const bool out=sedit::revivable(p) || sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StFree;m.card_pick=PickNone;act(out?ActRevive:ActMove,now_ms(),about);search[LDest].clear();}return true;
    case ActListView:lists(PickView);return true;
    case ActListConditions:m.card_pick=m.card_pick==PickConditions?static_cast<unsigned>(PickNone):static_cast<unsigned>(PickConditions);return true;
    case ActMakeForce:lists(PickMakeForce);return true;
    case ActMakeCity:lists(PickMakeCity);return true;
    case ActMakePerson:make_now(w);return true;
    case ActCardPickClose:m.card_pick=PickNone;return true;
    case ActMadeClose:m.made=0;return true;
    default:return false;
    }
}
static bool person_card_row(const sedit::World &w,unsigned lid,int value,unsigned about) {
    const unsigned v=static_cast<unsigned>(value);
    if(lid==LCopyPick && new_ui && m.copy_pick==CopyNewPerson) {m.mk_chosen=true;m.mk_from=v;return true;}
    if(lid==LGuestFrom)return guest_row(value);   // edui1227-34
    if(lid==LCardCity) {make_place(w,v);return true;}
    if(lid!=LCardForce)return false;
    if(m.card_pick==PickMakeForce)make_force(w,v);
    else if(m.card_pick==PickView) {if(v<7) {m.see=v;m.see_force=-1;}else {m.see=0;m.see_force=static_cast<int>(v)-100;}scroll[LPeople]=0;m.card_pick=PickNone;}
    else if(const unsigned n=target(about,AbPerson)) {join_force(w,n,v);m.card_pick=PickNone;}
    return true;
}
