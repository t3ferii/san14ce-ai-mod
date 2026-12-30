// Scenario editor, map1224-85: 탐색 (user 2026-12-24 「보물이 탐색되는 지형이나멍승지같은거도 빼먹으면 안돼」, 「시나리오 에디터에서 편집가능하게 기능 만들어야지」, 「명승지 보물 전법서 세개야」,
// 「언제나 인터페이스는 초보도 쉽게 접근하게」). Included by scenario_editor_screen.inl before the numbers beside the names.
//  - three buttons: 명승지, 숨은 보물, 전법서. Each has its list, its names on the map and the same step: choose one, press the land where it shall be.
//  - 명승지: a cell (ScenicSet, common data), 처음부터 발견됨 (ScenicFound), the name (Text), the model and the picture. The 3D model follows (scenery_follow).
//  - 숨은 보물: the area of a treasure nobody holds (TreasureOwner = hidden + area, the 명품 page's own edit). 전법서: five areas a book (BookPlace).
//  - what no officer can find (land that was taken off the map) is counted on the first page and moved with one button (scenic_rescue, hidden_rescue).
//  - map1225-6 (user 2026-12-25 「명품이나 명승지는 목록보고 하는게 아니라 지도에서 interactive하게 할 수 있으면」): 「모두」 shows the three kinds at once, a mark on the
//    map has a line with a picture for each thing, a line (or a row of a list) is dragged onto the land, a treasure let go on a castle asks which officer takes it.
static const wchar_t *const search_names[SearchKinds]={L"명승지",L"보물",L"전법서"};
struct Found {unsigned kind=SkScenic,id=0,at=0;};   // one line of a mark. SkHeld: id = the base, at = how many its officers have; SkMore: id = the area, at = how many more
constexpr unsigned AreaSpot=1000,SpotRows=5;constexpr double SpotW=136,SpotH=27;
struct Spot {unsigned id=0,cell=0;std::vector<Found> rows;bool chosen=false;};   // id = the 명승지, or AreaSpot + the area
static int found_value(const Found &f) {return static_cast<int>(f.kind<<20|f.at<<14|f.id);}   // a row of LFound
static Found found_of(int v) {const unsigned u=static_cast<unsigned>(v);return {u>>20,u&0x3FFFu,(u>>14)&63u};}
static uint64_t search_key(const sedit::World &w) {return Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(reinterpret_cast<uintptr_t>(w.root))).h;}
static const std::vector<uint8_t> &search_land(const sedit::World &w) {   // by area: has it a cell
    static std::vector<uint8_t> on;static uint64_t key;const uint64_t now=search_key(w);
    if(on.empty() || key!=now) {key=now;on=sedit::areas_with_land(w);}
    return on;
}
static bool search_on() {return ui_mode()==ModeData && m.tab==TabSearch && !session::blocked;}
static bool search_reach(const sedit::World &w,unsigned a) {const std::vector<uint8_t> &on=search_land(w);return a && a<on.size() && on[a];}
static std::wstring scenic_land(const sedit::World &w,unsigned cell) {
    const unsigned a=sedit::cell_area(w,cell);return a?area_label(w,a):std::wstring(L"찾을 수 없는 땅");
}
static std::wstring book_label(const sedit::World &w,unsigned k) {const std::wstring n=book_name(w,k);return n.empty()?L"전법서 "+std::to_wstring(k):n;}
static unsigned item_area(const sedit::World &w,unsigned id) {   // where a hidden treasure lies, 0 = it is not hidden
    uint8_t *t=sedit::treasure_at(w,id);return t && sedit::treasure_kind(t) && sedit::field<uint8_t>(t,sedit::off::TreasureState)==2?sedit::field<uint16_t>(t,sedit::off::TreasureLocation):0u;
}
static std::vector<unsigned> found_in(const sedit::World &w,unsigned kind,unsigned a) {   // what an officer can find in the area
    std::vector<unsigned> out;if(!a)return out;
    if(kind==SkScenic) {for(unsigned k=1;k<=sedit::MaxScenic;++k)if(sedit::scenic_area(w,k)==a)out.push_back(k);}
    else if(kind==SkItem) {for(unsigned k=1;k<=sedit::MaxTreasure;++k)if(item_area(w,k)==a)out.push_back(k);}
    else for(unsigned k=1;k<=sedit::MaxHiddenBook;++k)for(unsigned i=0;i<sedit::BookPlaces;++i)if(sedit::book_area(w,k,i)==a) {out.push_back(k);break;}
    return out;
}
static std::wstring search_name(const sedit::World &w,unsigned kind,unsigned id) {return kind==SkScenic?sedit::scenic_name(w,id):kind==SkItem?treasure_label(w,id):book_label(w,id);}
static std::wstring found_words(const sedit::World &w,unsigned a) {   // 「명승지 A · 보물 B, C」
    static const wchar_t *const heads[SearchKinds]={L"명승지 ",L"보물 ",L"전법서 "};std::wstring s;
    for(unsigned kind=0;kind<SearchKinds;++kind) {
        const std::vector<unsigned> all=found_in(w,kind,a);if(all.empty())continue;
        s+=(s.empty()?L"":L" · ")+std::wstring(heads[kind]);
        for(size_t i=0;i<all.size() && i<3;++i)s+=(i?L", ":L"")+search_name(w,kind,all[i]);
        if(all.size()>3)s+=L" 외 "+std::to_wstring(all.size()-3);
    }
    return s;
}
static std::wstring found_short(const sedit::World &w,unsigned a) {   // one line of a cell: the first of the open kind, numbers of the others
    static const wchar_t *const heads[SearchKinds]={L"명승지 ",L"보물 ",L"전법서 "};std::wstring s;
    for(unsigned i=0;i<SearchKinds;++i) {
        const unsigned kind=(m.search+i)%SearchKinds;const std::vector<unsigned> all=found_in(w,kind,a);if(all.empty())continue;
        s+=(s.empty()?L"":L" · ")+std::wstring(heads[kind])+(i?std::to_wstring(all.size()):search_name(w,kind,all[0])+(all.size()>1?L" 외 "+std::to_wstring(all.size()-1):std::wstring()));
    }
    return s;
}
static std::vector<unsigned> people_at(const sedit::World &w,unsigned b) {   // who is there and can hold something
    std::vector<unsigned> out;if(!b)return out;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st>=sedit::StRuler && st<=sedit::StCaptive && sedit::field<uint16_t>(p,sedit::off::PersonLocation)==b)out.push_back(n);});
    return out;
}
static unsigned item_owner(const sedit::World &w,unsigned id) {
    uint8_t *t=sedit::treasure_at(w,id);return t && sedit::treasure_kind(t) && sedit::field<uint8_t>(t,sedit::off::TreasureState)==1?sedit::field<uint16_t>(t,sedit::off::TreasureOwner):0u;
}
static const std::map<unsigned,std::vector<unsigned>> &held_items(const sedit::World &w) {   // by base: what its officers have
    static std::map<unsigned,std::vector<unsigned>> kept;static uint64_t key;const uint64_t now=search_key(w);
    if(key!=now) {
        key=now;kept.clear();
        for(unsigned id=1;id<=sedit::MaxTreasure;++id)if(const unsigned n=item_owner(w,id))if(uint8_t *p=sedit::person_num(w,n)) {
            const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus),b=sedit::field<uint16_t>(p,sedit::off::PersonLocation);
            if(st>=sedit::StRuler && st<=sedit::StCaptive && b && b<=sedit::LastCity && sedit::base_at(w,b))kept[b].push_back(id);
        }
    }
    return kept;
}
static unsigned give_base(const sedit::World &w,unsigned hex) {const unsigned b=hex<sedit::HexCount?own_base_cell(hex):0u;return b && !people_at(w,b).empty()?b:0u;}   // a castle or a gate with officers
static unsigned book_room(const sedit::World &w,unsigned id) {unsigned i=0;while(i<sedit::BookPlaces && sedit::book_area(w,id,i))++i;return i;}   // its first empty place
static bool spot_open(const Found &f) {return f.kind==SkHeld?m.held_at==f.id:f.kind==SkMore?m.found_area==f.id:!m.hide_all && m.search==f.kind && (f.kind==SkScenic?m.scenic:f.kind==SkItem?m.hide:m.sbook)==f.id;}
static std::wstring spot_word(const sedit::World &w,const Found &f) {return f.kind==SkHeld?L"가진 명품 "+std::to_wstring(f.at):f.kind==SkMore?L"외 "+std::to_wstring(f.at)+L"개 더 보기":search_name(w,f.kind,f.id);}
static unsigned search_open() {return m.search==SkScenic?m.scenic:m.search==SkItem?m.hide:m.sbook;}
static void open_found(unsigned kind,unsigned id) {
    if(m.text_field)end_text(true);
    m.search=kind;m.hide_all=false;m.hide_to=m.held_at=m.land=0;m.tool=ToolNone;m.sbook_at=0;
    (kind==SkScenic?m.scenic:kind==SkItem?m.hide:m.sbook)=id;
}
static unsigned found_cell(const sedit::World &w,unsigned kind,unsigned id,unsigned at=0) {
    if(kind==SkScenic)return sedit::scenic_cell(w,id);
    const unsigned a=kind==SkItem?item_area(w,id):sedit::book_area(w,id,at);return search_reach(w,a)?area_centre(w,a):static_cast<unsigned>(sedit::HexCount);
}
static void go_search(unsigned kind,unsigned id) {
    const sedit::World w=game_world();set_tab(TabSearch);open_found(kind,id);
    const unsigned c=found_cell(w,kind,id);if(c && c<sedit::HexCount)look_at(c);
}
// ---- what cannot be found
static std::vector<sedit::Op> search_rescue(const sedit::World &w,unsigned kind) {
    static std::vector<sedit::Op> kept[SearchKinds];static uint64_t keys[SearchKinds];const uint64_t now=search_key(w);
    if(keys[kind]!=now) {keys[kind]=now;kept[kind]=kind==SkScenic?sedit::scenic_rescue(w):sedit::hidden_rescue(w,kind==SkBook);}
    return kept[kind];
}
// ---- the page
static void item_tiles(const sedit::World &w,unsigned lid,double y,double high,std::vector<Row> &rows,const wchar_t *empty) {   // treasures by their pictures; r.number = the treasure
    using namespace gfx;
    std::vector<int> &values=row_values[lid];values.clear();for(const Row &r:rows)values.push_back(r.value);
    const int down=std::max(1,static_cast<int>(high/138));const double box=(high-8)/down-46;
    tile_box(lid,y,high,4,down,rows.size(),[&](size_t at,double x,double ty,double wide,bool hv) {
        const Row &r=rows[at];uint8_t *t=sedit::treasure_at(w,r.number);if(!t)return;
        const double side=std::min(wide,box);draw_item_now(t,x+(wide-side)/2,ty,side);if(hv || r.selected)frame(x+(wide-side)/2,ty,side,side,r.selected?tone::Accent:tone::AccentHi,2);
        fit_text(x,ty+side,wide,21,r.text,FTiny,hv?tone::AccentHi:tone::Text,DT_CENTER);fit_text(x,ty+side+20,wide,19,r.right,FTiny,tone::Muted,DT_CENTER);
    });
    if(rows.empty())para(38,y+14,404,60,empty,FSmall,tone::Muted);
}
static Row item_row(const sedit::World &w,unsigned id) {
    Row r;r.text=treasure_label(w,id);r.number=id;r.value=static_cast<int>(id);r.order=id;r.right=treasure_where(w,sedit::treasure_at(w,id));r.key=r.text+L" "+r.right+L" "+treasure_kind_name(sedit::treasure_kind(sedit::treasure_at(w,id)));return r;
}
static std::vector<Row> found_rows(const sedit::World &w,unsigned kind,bool mixed) {   // mixed: the list of all three, its rows say what they are
    std::vector<Row> rows;
    const auto add=[&](unsigned id,unsigned at,const std::wstring &where,bool dim) {
        Row r;r.text=search_name(w,kind,id);r.number=id;r.value=mixed?found_value({kind,id,at}):static_cast<int>(id);r.order=id;r.right=mixed?std::wstring(search_names[kind])+L" · "+where:where;r.key=r.text+L" "+search_names[kind]+L" "+where;r.dim=dim;rows.push_back(r);
    };
    if(kind==SkScenic) {for(unsigned k=1;k<=sedit::MaxScenic;++k)if(sedit::scenic_at(w,k)) {const unsigned a=sedit::scenic_area(w,k);add(k,0,a?area_label(w,a)+(sedit::scenic_found(w,k)?L" (발견됨)":L""):std::wstring(L"찾을 수 없음"),!a);}}
    else if(kind==SkItem) {for(unsigned k=1;k<=sedit::MaxTreasure;++k)if(const unsigned a=item_area(w,k)) {const bool on=search_reach(w,a);add(k,0,on?area_label(w,a):std::wstring(L"찾을 수 없음"),!on);}}
    else for(unsigned k=1;k<=sedit::MaxHiddenBook;++k)if(sedit::book_at(w,k)) {
        std::wstring where;unsigned n=0;for(unsigned i=0;i<sedit::BookPlaces;++i)if(const unsigned a=sedit::book_area(w,k,i)) {if(n++<2)where+=(n>1?L", ":L"")+(search_reach(w,a)?area_label(w,a):std::wstring(L"찾을 수 없음"));}
        if(n>2)where+=L" 외 "+std::to_wstring(n-2);
        add(k,book_room(w,k),n?where:std::wstring(L"숨긴 곳 없음"),!n);
    }
    return rows;
}
static std::vector<Found> area_found(const sedit::World &w,unsigned a) {   // everything of an area: what its officers have, what is hidden
    std::vector<Found> out;
    for(const auto &h:held_items(w))if(base_area_of(w,h.first)==a)out.push_back({SkHeld,h.first,static_cast<unsigned>(std::min<size_t>(63,h.second.size()))});
    for(unsigned kind=0;kind<SearchKinds;++kind)for(const unsigned id:found_in(w,kind,a)) {unsigned at=0;if(kind==SkBook)while(at<sedit::BookPlaces && sedit::book_area(w,id,at)!=a)++at;out.push_back({kind,id,at});}
    return out;
}
static void search_top(const sedit::World &w) {
    using namespace gfx;
    para(24,190,432,44,L"무장이 「탐색」을 하면 그 땅에 숨은 것을 찾아냅니다. 지도의 이름표를 끌어서 원하는 땅에 놓으세요.",FSmall,tone::Text);
    unsigned n[SearchKinds]={};
    for(unsigned k=1;k<=sedit::MaxScenic;++k)n[SkScenic]+=sedit::scenic_area(w,k)!=0;
    for(unsigned k=1;k<=sedit::MaxTreasure;++k)n[SkItem]+=item_area(w,k)!=0;
    for(unsigned k=1;k<=sedit::MaxHiddenBook;++k)n[SkBook]+=book_room(w,k)!=0;
    button(24,238,84,34,L"모두",HAct,ActSearchAll,true,m.search_all,SPlain,FSmall);
    for(unsigned k=0;k<SearchKinds;++k)button(116+k*116.0,238,108,34,search_names[k]+(L" "+std::to_wstring(n[k])),HAct,ActSearch0+k,true,!m.search_all && m.search==k,SPlain,FSmall);
}
static void add_here(double y) {   // three buttons for the chosen land
    using namespace gfx;
    button(grid_x(3,0),y,grid_w(3),36,L"+ 보물 숨기기",HAct,ActMenuHide,true,false,SPlain,FSmall);button(grid_x(3,1),y,grid_w(3),36,L"+ 명승지 놓기",HAct,ActMenuScenic,true,false,SPlain,FSmall);button(grid_x(3,2),y,grid_w(3),36,L"+ 전법서 숨기기",HAct,ActMenuBook,true,false,SPlain,FSmall);
}
static void area_list(const sedit::World &w) {   // the pressed land
    using namespace gfx;
    const unsigned a=m.found_area;button(24,194,72,34,L"목록",HAct,ActSearchBack);text(108,194,348,34,L"「"+area_label(w,a)+L"」 땅",FHead,tone::Title);
    para(24,236,432,44,L"이 땅에 있는 것입니다. 누르면 고치고, 지도의 다른 땅으로 끌면 옮깁니다.",FSmall,tone::Text);
    std::vector<Row> rows;unsigned order=0;
    for(const Found &f:area_found(w,a)) {
        Row r;r.text=f.kind==SkHeld?L"「"+base_name(w,f.id)+L"」 무장이 가진 명품":search_name(w,f.kind,f.id);r.value=found_value(f);r.order=order++;r.right=f.kind==SkHeld?std::to_wstring(held_items(w).at(f.id).size())+L"점 ▶":search_names[f.kind];rows.push_back(r);
    }
    list_box(LFound,24,286,432,518,rows,L"아직 아무것도 없습니다. 아래 단추로 넣으세요.");add_here(814);
}
static void held_page(const sedit::World &w) {   // what the officers of a base have
    using namespace gfx;
    const unsigned b=m.held_at;button(24,194,72,34,L"목록",HAct,ActSearchBack);text(108,194,348,34,L"「"+base_name(w,b)+L"」 무장이 가진 명품",FHead,tone::Title);
    para(24,236,432,44,L"다른 성에 끌어 놓으면 그 성의 무장에게 줍니다. 빈 땅에 놓으면 그 땅에 숨깁니다.",FSmall,tone::Text);
    std::vector<Row> rows;const auto at=held_items(w).find(b);if(at!=held_items(w).end())for(const unsigned id:at->second)rows.push_back(item_row(w,id));
    item_tiles(w,LHeldItem,286,566,rows,L"이 성의 무장은 명품을 가지고 있지 않습니다.");
}
static void give_treasure_page(const sedit::World &w) {   // let go on a castle: who takes it
    using namespace gfx;
    const unsigned b=m.hide_to,id=m.hide;uint8_t *t=sedit::treasure_at(w,id);if(!t) {m.hide_to=0;return;}
    const About about(AbTreasure,id);
    draw_item_now(t,24,194,72);text(108,194,348,34,L"「"+treasure_label(w,id)+L"」",FHead,tone::Title);text(108,230,348,30,L"「"+base_name(w,b)+L"」의 누구에게 줄까요?",FBody,tone::Text);
    std::vector<Row> rows;for(const unsigned n:people_at(w,b)) {uint8_t *p=sedit::person_num(w,n);Row r=officer_row(p,n);r.number=n;r.value=static_cast<int>(id<<16|n);rows.push_back(r);}
    search_box(LItemTo,24,276,432);sort_or_filter(LItemTo,rows);
    std::vector<int> &values=row_values[LItemTo];values.clear();for(const Row &r:rows)values.push_back(r.value);
    const unsigned owner=item_owner(w,id);
    tile_box(LItemTo,312,492,4,4,rows.size(),[&](size_t at,double x,double y,double wide,bool hv) {
        const unsigned n=rows[at].number;uint8_t *p=sedit::person_num(w,n);if(!p)return;const double side=std::min(wide,92.0);
        draw_face(p,x+(wide-side)/2,y,side,n==owner?tone::Accent:hv?tone::AccentHi:tone::GoldDim);if(hv)frame(x+(wide-side)/2,y,side,side,tone::AccentHi,2);
        fit_text(x,y+side,wide,24,person_name(w,n),FTiny,n==owner || hv?tone::AccentHi:tone::Text,DT_CENTER);
    });
    if(rows.empty())para(38,326,404,40,L"맞는 무장이 없습니다.",FSmall,tone::Muted);
    button(24,814,280,36,L"주지 않고 이 땅에 숨기기",HAct,ActHideHere,true,false,SPlain,FSmall);button(312,814,144,36,L"그만두기",HAct,ActPutHereStop,true,false,SPlain,FSmall);
}
static void put_here_page(const sedit::World &w) {   // the land is chosen first (right button, the list of an area): what goes there
    using namespace gfx;
    const unsigned a=sedit::cell_area(w,m.put_here-1);static const wchar_t *const heads[SearchKinds]={L"여기에 놓을 명승지",L"여기에 숨길 보물",L"여기에 숨길 전법서"};
    text(24,194,340,30,heads[m.search],FHead,tone::Title);button(366,194,90,30,L"그만두기",HAct,ActPutHereStop,true,false,SPlain,FSmall);
    para(24,230,432,26,L"「"+area_label(w,a)+L"」 땅입니다. 고르면 바로 들어갑니다.",FSmall,tone::Text);
    if(m.search==SkItem) {
        std::vector<Row> rows;for(unsigned id=1;id<=sedit::MaxTreasure;++id)if(uint8_t *t=sedit::treasure_at(w,id))if(sedit::treasure_kind(t) && sedit::treasure_movable(w,id) && item_area(w,id)!=a)rows.push_back(item_row(w,id));
        search_box(LHideAll,24,262,432);sort_or_filter(LHideAll,rows);item_tiles(w,LHideAll,298,554,rows,L"맞는 보물이 없습니다.");return;
    }
    const unsigned lid=m.search==SkScenic?LScenic:LHiddenBook;std::vector<Row> rows=found_rows(w,m.search,false);
    search_box(lid,24,262,432);sort_or_filter(lid,rows);list_box(lid,24,298,432,554,rows,L"맞는 것이 없습니다.");
}
static void search_list(const sedit::World &w) {
    using namespace gfx;
    search_top(w);double y=280;
    if(m.hide_all) {
        text(24,y,340,30,L"숨길 보물을 고르세요",FHead,tone::Title);button(376,y,80,30,L"뒤로",HAct,ActHideAll);y+=38;
        std::vector<Row> rows;for(unsigned id=1;id<=sedit::MaxTreasure;++id)if(uint8_t *t=sedit::treasure_at(w,id))if(sedit::treasure_kind(t) && !item_area(w,id) && sedit::treasure_movable(w,id))rows.push_back(item_row(w,id));
        search_box(LHideAll,24,y,432);sort_or_filter(LHideAll,rows);item_tiles(w,LHideAll,y+36,852-y-36,rows,L"맞는 명품이 없습니다.");return;
    }
    static const wchar_t *const says[SearchKinds+1]={L"처음 찾아낸 세력이 상을 받습니다. 이름을 누르면 모습과 그림도 고칠 수 있습니다.",L"아직 주인이 없는 명품입니다. 성에 끌어 놓으면 그 성의 무장에게 줍니다.",
        L"전법서 한 권을 다섯 지역까지 숨길 수 있습니다. 누르면 숨긴 곳을 바꿀 수 있습니다.",L"보물을 성에 놓으면 그 성의 무장에게 줍니다. 땅을 누르면 그 땅에 있는 것이 보입니다."};
    para(24,y,432,44,says[m.search_all?static_cast<unsigned>(SearchKinds):m.search],FSmall,tone::Muted);y+=50;
    size_t lost=0;for(unsigned k=0;k<SearchKinds;++k)if(m.search_all || m.search==k)lost+=search_rescue(w,k).size();
    if(lost) {button(24,y,432,34,L"찾을 수 없는 "+std::to_wstring(lost)+L"곳을 가까운 땅으로 옮기기",HAct,ActSearchRescue,true,false,SPrimary);y+=42;}
    if(m.search_all || m.search==SkItem) {button(24,y,432,34,L"+ 무장이 가진 명품·쓰지 않는 명품 숨기기",HAct,ActHideAll,true,false,SPlain,FSmall);y+=42;}
    const unsigned lid=m.search_all?LFound:m.search==SkScenic?LScenic:m.search==SkItem?LHidden:LHiddenBook;std::vector<Row> rows;
    if(m.search_all) {unsigned order=0;for(unsigned k=0;k<SearchKinds;++k)for(Row &r:found_rows(w,k,true)) {r.order=order++;rows.push_back(r);}}else rows=found_rows(w,m.search,false);
    search_box(lid,24,y,432);sort_or_filter(lid,rows);list_box(lid,24,y+34,432,852-y-34,rows,L"맞는 것이 없습니다.");
}
static const wchar_t *put_word() {return m.tool==ToolSearchPut?L"지도를 누르세요":L"지도에서 고르기";}
static bool land_page(const sedit::World &w,AboutKind kind,unsigned id) {   // the land by its name (집중 편집 has no map)
    using namespace gfx;
    if(!m.land)return false;
    const unsigned what=m.land-1;if(!id || kind!=(what==SkScenic?AbScenic:what==SkItem?AbTreasure:AbBook)) {m.land=0;return false;}
    const About about(kind,id);const unsigned now=what==SkScenic?sedit::scenic_area(w,id):what==SkItem?item_area(w,id):sedit::book_area(w,id,m.land_at);
    fit_text(24,194,340,30,L"「"+search_name(w,what,id)+(what==SkScenic?L"」을 놓을 땅":L"」을 숨길 땅"),FHead,tone::Title,DT_LEFT);button(376,194,80,30,L"닫기",HAct,ActLandStop);
    std::vector<Row> rows;for(unsigned a=1;a<=sedit::MaxArea;++a)if(search_reach(w,a) && sedit::area_at(w,a)) {
        Row r;r.text=area_label(w,a);r.number=a;r.value=static_cast<int>(a);r.order=a;const unsigned home=area_home_base(w,a);r.right=home?base_name(w,home):std::wstring();r.key=r.text+L" "+r.right;r.selected=a==now;rows.push_back(r);
    }
    search_box(LLandPick,24,232,432);sort_or_filter(LLandPick,rows);list_box(LLandPick,24,266,432,586,rows,L"맞는 땅이 없습니다.");return true;
}
static void land_open(unsigned what,unsigned at) {if(m.text_field)end_text(true);m.land=what+1;m.land_at=at;m.tool=ToolNone;scroll[LLandPick]=0;search[LLandPick].clear();}
static bool land_escape() {if(!m.land)return false;m.land=0;return true;}
static void body_scenic(const sedit::World &w) {
    using namespace gfx;
    const unsigned id=m.scenic;uint8_t *o=sedit::scenic_at(w,id);if(!o) {m.scenic=0;return;}
    const About about(AbScenic,id);const unsigned cell=sedit::scenic_cell(w,id),a=sedit::scenic_area(w,id);
    button(24,194,72,34,L"목록",HAct,ActSearchBack);
    text_box(104,194,270,34,TfText,sedit::TextScenicName,sedit::scenic_name(w,id),L"이름 (6자)");text(382,194,74,34,L"#"+std::to_wstring(id),FSmall,tone::Muted,DT_RIGHT);
    if(a) {uint8_t *h=sedit::hex_at(w,cell);text(24,234,432,26,L"자리: 「"+area_label(w,a)+L"」 · "+sedit::terrain_info(h?sedit::field<uint8_t>(h,sedit::off::HexTerrain):0u).name,FBody,tone::Text);}
    else text(24,234,432,26,L"지금은 아무도 찾을 수 없습니다. 자리를 골라 주세요.",FSmall,tone::Danger);
    button(grid_x(3,0),266,grid_w(3),36,put_word(),HAct,ActFoundPut,true,m.tool==ToolSearchPut,a?SPlain:SPrimary,FSmall);button(grid_x(3,1),266,grid_w(3),36,L"땅 이름으로 고르기",HAct,ActLandPick,true,false,SPlain,FTiny);
    {const Why why(L"먼저 자리를 고르세요.");button(grid_x(3,2),266,grid_w(3),36,L"이곳 보기",HAct,ActFoundSee,a!=0,false,SPlain,FSmall);}
    label(24,310,432,L"게임을 시작할 때");const bool found=sedit::scenic_found(w,id);
    button(24,334,212,34,L"숨어 있음",HAct,ActScenicHidden,true,!found,SPlain,FSmall);button(244,334,212,34,L"이미 발견됨",HAct,ActScenicFound,true,found,SPlain,FSmall);
    label(24,376,432,L"지도에 서는 모습 (발견된 뒤에 보입니다)");const uint32_t look=sedit::read_scenic(o,sedit::ScenicFieldLook),picture=sedit::read_scenic(o,sedit::ScenicFieldPicture);
    for(unsigned k=0;k<sedit::ScenicLooks;++k)button(24+(k%4)*109.0,400+(k/4)*36.0,105,32,sedit::scenic_look_name(k+1),HAct,ActScenicLook0+k,true,look==k+1,SPlain,FSmall);
    label(24,478,432,L"설명 창에 나오는 그림");
    for(unsigned k=0;k<sedit::ScenicPictures;++k)button(24+(k%4)*109.0,502+(k/4)*36.0,105,32,sedit::scenic_picture_name(k+1),HAct,ActScenicPicture0+k,true,picture==k+1,SPlain,FSmall);
    button(24,694,212,34,L"원래대로",HAct,ActFoundReset,true,false,SPlain,FSmall);
    {const Why why(L"이미 게임에서 뺀 명승지입니다.");button(244,694,212,34,L"이 시나리오에서 빼기",HAct,ActScenicOut,a!=0,false,SDanger,FSmall);}
    para(24,740,432,66,L"이름·자리·모습·그림은 이 시나리오와 그 세이브에서만 바뀝니다. 잘못 옮겼으면 「되돌리기」를 누르세요.",FTiny,tone::Muted);
}
static void body_hidden(const sedit::World &w) {
    using namespace gfx;
    const unsigned id=m.hide;uint8_t *t=sedit::treasure_at(w,id);if(!t) {m.hide=0;return;}
    const About about(AbTreasure,id);const unsigned a=item_area(w,id);const bool on=search_reach(w,a);
    button(24,194,72,34,L"목록",HAct,ActSearchBack);text(108,194,270,34,treasure_label(w,id),FHead,tone::Title);text(382,194,74,34,L"#"+std::to_wstring(id),FSmall,tone::Muted,DT_RIGHT);
    draw_item_now(t,24,240,104);text(140,240,316,26,treasure_kind_name(sedit::treasure_kind(t)),FSmall,tone::Muted);
    para(140,268,316,48,a && !on?std::wstring(L"지금은 아무도 찾을 수 없습니다. 숨길 곳을 골라 주세요."):on?L"「"+area_label(w,a)+L"」에 숨어 있습니다.":L"지금: "+treasure_where(w,t),FBody,a && !on?tone::Danger:tone::Text);
    const bool movable=sedit::treasure_movable(w,id);
    {const Why why(L"옥새·동작, 나오지 않는 원작 명품, 아직 짓지 않은 시문은 숨길 수 없습니다.");button(grid_x(3,0),356,grid_w(3),36,put_word(),HAct,ActFoundPut,movable,m.tool==ToolSearchPut,on?SPlain:SPrimary,FSmall);button(grid_x(3,1),356,grid_w(3),36,L"땅 이름으로 고르기",HAct,ActLandPick,movable,false,SPlain,FTiny);}
    {const Why why(L"먼저 숨길 곳을 고르세요.");button(grid_x(3,2),356,grid_w(3),36,L"이곳 보기",HAct,ActFoundSee,on,false,SPlain,FSmall);}
    button(24,400,212,36,L"무장에게 주기",HAct,ActHideGive,movable,false,SPlain,FSmall);button(244,400,212,36,L"이름·능력 고치기",HAct,ActHideEdit,true,false,SPlain,FSmall);
    para(24,452,432,66,L"숨긴 지역에서 무장이 탐색하면 나옵니다. 무장에게 주면 게임을 시작할 때부터 그 무장이 가집니다.",FTiny,tone::Muted);
}
static void body_hidden_book(const sedit::World &w) {
    using namespace gfx;
    const unsigned id=m.sbook;if(!sedit::book_at(w,id)) {m.sbook=0;return;}
    const About about(AbBook,id);
    button(24,194,72,34,L"목록",HAct,ActSearchBack);text(108,194,270,34,L"전법서 「"+book_label(w,id)+L"」",FHead,tone::Title);text(382,194,74,34,L"#"+std::to_wstring(id),FSmall,tone::Muted,DT_RIGHT);
    para(24,236,432,44,L"다섯 지역까지 숨길 수 있습니다. 찾아낸 세력은 이 전법서로 무장에게 전법을 가르칩니다.",FSmall,tone::Muted);
    if(m.put_here)para(24,264,432,24,L"다섯 자리가 모두 찼습니다. 「"+area_label(w,sedit::cell_area(w,m.put_here-1))+L"」으로 옮길 자리를 고르세요.",FSmall,tone::AccentHi);
    for(unsigned i=0;i<sedit::BookPlaces;++i) {
        const double y=290+i*78.0;const unsigned a=sedit::book_area(w,id,i);const bool on=search_reach(w,a),picking=m.tool==ToolSearchPut && m.sbook_at==i;
        text(24,y,432,26,std::to_wstring(i+1)+L". "+(!a?std::wstring(L"비어 있음"):on?L"「"+area_label(w,a)+L"」":std::wstring(L"찾을 수 없는 땅")),FBody,!a?tone::Muted:on?tone::Text:tone::Danger);
        if(m.put_here)button(24,y+28,212,34,L"이 자리를 그 땅으로",HAct,ActBookPut0+i,true,false,SPrimary,FSmall);
        else {button(24,y+28,102,34,picking?L"고르는 중":L"지도에서",HAct,ActBookPut0+i,true,picking,SPlain,FSmall);button(134,y+28,102,34,L"이름으로",HAct,ActBookLand0+i,true,false,SPlain,FSmall);}
        {const Why why(L"먼저 자리를 고르세요.");button(244,y+28,102,34,L"보기",HAct,ActBookSee0+i,on,false,SPlain,FSmall);button(354,y+28,102,34,L"비우기",HAct,ActBookClear0+i,a!=0,false,SPlain,FSmall);}
    }
    button(24,694,212,34,L"원래대로",HAct,ActFoundReset,true,false,SPlain,FSmall);
}
static void body_found(const sedit::World &w,unsigned kind) {   // 집중 편집: the page of the chosen row
    using namespace gfx;
    m.search=kind;const unsigned id=search_open();if(land_page(w,kind==SkScenic?AbScenic:AbBook,id))return;
    if(id) {if(kind==SkScenic)body_scenic(w);else body_hidden_book(w);return;}
    para(24,194,432,120,kind==SkScenic?L"표에서 명승지를 고르세요. 이름, 있는 땅, 시작할 때 발견되어 있는지, 지도의 모습과 설명 그림을 여기서 고칩니다.":L"표에서 전법서를 고르세요. 한 권을 다섯 땅까지 숨길 수 있습니다. 표의 숨긴 땅을 누르면 바로 고릅니다.",FSmall,tone::Text);
    size_t lost=search_rescue(w,kind).size();if(lost)button(24,330,432,34,L"찾을 수 없는 "+std::to_wstring(lost)+L"곳을 가까운 땅으로 옮기기",HAct,ActSearchRescue,true,false,SPrimary);
}
static void body_search(const sedit::World &w) {
    if(m.search>=SearchKinds)m.search=SkScenic;
    if(land_page(w,m.search==SkScenic?AbScenic:m.search==SkItem?AbTreasure:AbBook,search_open()))return;
    if(m.hide_to)give_treasure_page(w);else if(m.held_at)held_page(w);else if(m.put_here && !search_open())put_here_page(w);else if(!search_open() && m.found_area)area_list(w);
    else if(!search_open())search_list(w);else if(m.search==SkScenic)body_scenic(w);else if(m.search==SkItem)body_hidden(w);else body_hidden_book(w);
}
// ---- edits
static bool set_scenic(const sedit::World &w,unsigned id,unsigned f,uint32_t v) {
    uint8_t *s=sedit::scenic_at(w,id);return s && live_keyed({sedit::Op{sedit::OpKind::ScenicSet,id,f,v}},{Piece{s+sedit::ScenicCell,sedit::ScenicEnd-sedit::ScenicCell}});
}
static bool set_book(const sedit::World &w,unsigned id,unsigned at,unsigned area) {
    uint8_t *b=sedit::book_at(w,id);return b && live_keyed({sedit::Op{sedit::OpKind::BookPlace,id,at,area}},{Piece{b+sedit::BookArea,sedit::BookThere+sedit::BookPlaces-sedit::BookArea}});
}
static std::wstring put_refusal(const sedit::World &w,unsigned hex,unsigned kind,unsigned id,unsigned at) {   // why nothing goes there, empty = it does
    uint8_t *h=sedit::hex_at(w,hex);if(!h)return L"지도 밖입니다.";
    const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain),a=sedit::field<uint16_t>(h,sedit::off::HexArea);
    if(sedit::impassable_terrain(t))return L"「"+std::wstring(sedit::terrain_info(t).name)+L"」은 부대도 무장도 갈 수 없는 땅입니다. 다른 곳을 고르세요.";
    if(!a)return L"어느 지역에도 들지 않는 칸입니다. 탐색해도 나오지 않으니 다른 곳을 고르세요.";
    if(kind==SkScenic) {
        if(t>=sedit::TerrainTown && t<=sedit::TerrainPort)return L"「"+std::wstring(sedit::terrain_info(t).name)+L"」이 선 칸에는 놓을 수 없습니다. 바로 옆 땅을 고르세요.";
        if(const unsigned k=sedit::scenic_on(w,hex,id))return L"이 칸에는 이미 「"+sedit::scenic_name(w,k)+L"」이 있습니다. 옆 칸을 고르세요.";
    }
    if(kind==SkItem && id && !sedit::treasure_movable(w,id))return L"옥새·동작과 아직 짓지 않은 시문은 옮길 수 없습니다.";
    if(kind==SkBook && id)for(unsigned i=0;i<sedit::BookPlaces;++i)if(i!=at && sedit::book_area(w,id,i)==a)return L"이 전법서는 「"+area_label(w,a)+L"」에 이미 숨어 있습니다. 다른 지역을 고르세요.";
    return {};
}
static bool put_found(const sedit::World &w,unsigned kind,unsigned id,unsigned at,unsigned hex) {   // the one way a thing gets to its land
    const std::wstring no=put_refusal(w,hex,kind,id,at);if(!no.empty()) {session::say(no);return false;}
    const unsigned a=sedit::cell_area(w,hex);const std::wstring n=search_name(w,kind,id),where=area_label(w,a);bool ok;
    if(kind==SkScenic)ok=sedit::scenic_cell(w,id)==hex || set_scenic(w,id,sedit::ScenicFieldCell,hex);
    else if(kind==SkItem)ok=item_area(w,id)==a || live_tail(sedit::treasure_hide_op(id,a));
    else ok=at<sedit::BookPlaces && (sedit::book_area(w,id,at)==a || set_book(w,id,at,a));
    if(!ok) {session::say(L"「"+n+L"」을 여기에 둘 수 없습니다.");return false;}
    session::say(kind==SkScenic?L"「"+n+L"」을 「"+where+L"」 땅에 놓았습니다.":L"「"+n+L"」을 「"+where+L"」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다.");return true;
}
static void search_put(const sedit::World &w,unsigned hex) {   // the pressed land takes what is open
    const unsigned id=search_open();if(!id) {m.tool=ToolNone;return;}
    if(put_found(w,m.search,id,m.sbook_at,hex)) {m.tool=ToolNone;m.found_area=0;}
}
static unsigned scenic_near(const sedit::World &w,unsigned hex) {   // a cell of the same area a 명승지 can stand on, HexCount = none
    const unsigned a=sedit::cell_area(w,hex);
    for(unsigned r=0;r<=8;++r)for(const unsigned h:sedit::hex_disc(hex,r))if(sedit::cell_area(w,h)==a && put_refusal(w,h,SkScenic,0,0).empty())return h;
    return sedit::HexCount;
}
static void put_here(const sedit::World &w,unsigned kind,unsigned hex) {   // the land first, the thing after it
    unsigned to=hex;if(kind==SkScenic) {to=scenic_near(w,hex);if(to>=sedit::HexCount) {session::say(L"이 땅에는 명승지를 놓을 자리가 없습니다.");return;}}
    else if(const std::wstring no=put_refusal(w,hex,kind,0,0);!no.empty()) {session::say(no);return;}
    const unsigned area=m.found_area;if(!search_on())set_tab(TabSearch);
    open_found(kind,0);m.found_area=area;m.put_here=to+1;scroll[kind==SkScenic?LScenic:kind==SkItem?LHideAll:LHiddenBook]=0;
}
static void put_chosen_here(const sedit::World &w,unsigned kind,unsigned id) {
    const unsigned hex=m.put_here-1,at=kind==SkBook?book_room(w,id):0u;
    if(kind==SkBook && at>=sedit::BookPlaces) {   // full: which of the five
        for(unsigned i=0;i<sedit::BookPlaces;++i)if(sedit::book_area(w,id,i)==sedit::cell_area(w,hex)) {session::say(put_refusal(w,hex,kind,id,sedit::BookPlaces));return;}
        open_found(kind,id);return;
    }
    if(put_found(w,kind,id,at,hex)) {m.put_here=0;open_found(kind,id);m.sbook_at=at;}
}
static void search_reset(const sedit::World &w,unsigned id) {   // all of it as the scenario had it
    std::vector<sedit::Op> ops;
    if(m.search==SkScenic) {
        uint8_t *was=origin::part(origin::scenic,id);if(!was)return;
        for(unsigned f=0;f<sedit::ScenicFields;++f)if(sedit::read_scenic(was,f)!=sedit::read_scenic(sedit::scenic_at(w,id),f))ops.push_back(sedit::Op{sedit::OpKind::ScenicSet,id,f,sedit::read_scenic(was,f)});
        const unsigned found=sedit::field<uint8_t>(was,sedit::ScenicState)&1u;if(found!=(sedit::scenic_found(w,id)?1u:0u))ops.push_back(sedit::Op{sedit::OpKind::ScenicFound,id,0,found});
        if(written_by_hand(sedit::TextScenicName,id))ops.push_back(sedit::Op{sedit::OpKind::Text,id,sedit::TextScenicName,sedit::intern_text({})});
    } else if(uint8_t *was=origin::part(origin::books,id))for(unsigned i=0;i<sedit::BookPlaces;++i) {
        const unsigned a=sedit::field<uint16_t>(was,sedit::BookArea+i*2);if(a!=sedit::book_area(w,id,i))ops.push_back(sedit::Op{sedit::OpKind::BookPlace,id,i,a});
    }
    unsigned refused=0;if(ops.empty()) {session::say(L"이미 원래대로입니다.");return;}
    session::say(live_bundle(ops,refused)?L"「"+search_name(w,m.search,id)+L"」을 원래대로 돌렸습니다.":std::wstring(L"원래대로 돌릴 수 없습니다."));
}
static void scenic_start(const sedit::World &w,unsigned id,bool on) {   // known from the first day, or not
    uint8_t *s=sedit::scenic_at(w,id);if(!s || sedit::scenic_found(w,id)==on)return;
    if(live_keyed({sedit::Op{sedit::OpKind::ScenicFound,id,0,on?1u:0u}},{Piece{s+sedit::ScenicCell,sedit::ScenicEnd-sedit::ScenicCell}}))
        session::say(on?L"게임을 시작할 때 이미 발견되어 지도에 보입니다. 찾은 상은 아무도 받지 않습니다.":L"게임을 시작할 때 숨어 있습니다. 탐색으로 찾습니다.");
}
static void land_row(int value,unsigned about) {
    const sedit::World w=game_world();if(!m.land)return;
    const unsigned what=m.land-1,at=m.land_at,id=target(about,what==SkScenic?AbScenic:what==SkItem?AbTreasure:AbBook),centre=area_centre(w,static_cast<unsigned>(value));if(!id)return;
    const unsigned hex=what==SkScenic?scenic_near(w,centre):centre;if(hex>=sedit::HexCount) {session::say(L"이 땅에는 명승지를 놓을 자리가 없습니다.");return;}
    if(what==SkScenic && sedit::scenic_area(w,id)==static_cast<unsigned>(value)) {m.land=0;return;}
    if(put_found(w,what,id,at,hex)) {m.land=0;m.treasure_give=false;if(search_on())look_at(hex);}
}
static bool search_act(unsigned code,unsigned about) {
    const sedit::World w=game_world();
    if(ui_mode()==ModeTable && (code==ActFoundPut || code==ActFoundSee || (code>=ActBookPut0 && code<=ActBookPutLast) || (code>=ActBookSee0 && code<=ActBookSeeLast)))   // the map is needed for these
        if(const unsigned id=target(about,m.search==SkScenic?AbScenic:AbBook))go_search(m.search,id);
    if(code>=ActBookLand0 && code<=ActBookLandLast) {if(target(about,AbBook))land_open(SkBook,code-ActBookLand0);return true;}
    if(code>=ActSearch0 && code<=ActSearchLast) {open_found(code-ActSearch0,0);m.search_all=false;m.found_area=m.put_here=0;return true;}
    const auto scenic=[&]{return target(about,AbScenic);};const auto book=[&]{return target(about,AbBook);};
    const auto thing=[&]()->unsigned {return m.search==SkScenic?scenic():m.search==SkItem?target(about,AbTreasure):book();};
    if(code>=ActScenicLook0 && code<=ActScenicLookLast) {if(const unsigned id=scenic())if(set_scenic(w,id,sedit::ScenicFieldLook,code-ActScenicLook0+1))session::say(L"모습을 「"+std::wstring(sedit::scenic_look_name(code-ActScenicLook0+1))+L"」(으)로 바꿨습니다.");return true;}
    if(code>=ActScenicPicture0 && code<=ActScenicPictureLast) {if(const unsigned id=scenic())if(set_scenic(w,id,sedit::ScenicFieldPicture,code-ActScenicPicture0+1))session::say(L"설명 창 그림을 「"+std::wstring(sedit::scenic_picture_name(code-ActScenicPicture0+1))+L"」(으)로 바꿨습니다.");return true;}
    if(code>=ActBookPut0 && code<=ActBookPutLast) {if(const unsigned id=book()) {const unsigned i=code-ActBookPut0;if(m.put_here) {if(put_found(w,SkBook,id,i,m.put_here-1)) {m.put_here=0;m.sbook_at=i;}return true;}const bool off=m.tool==ToolSearchPut && m.sbook_at==i;m.sbook_at=i;m.tool=off?ToolNone:ToolSearchPut;}return true;}
    if(code>=ActBookSee0 && code<=ActBookSeeLast) {if(const unsigned id=book()) {const unsigned c=found_cell(w,SkBook,id,code-ActBookSee0);if(c<sedit::HexCount)look_at(c);}return true;}
    if(code>=ActBookClear0 && code<=ActBookClearLast) {if(const unsigned id=book())if(set_book(w,id,code-ActBookClear0,0))session::say(L"「"+book_label(w,id)+L"」의 "+std::to_wstring(code-ActBookClear0+1)+L"번 자리를 비웠습니다.");m.tool=ToolNone;return true;}
    switch(code) {
    case ActSearchAll:open_found(m.search,0);m.search_all=true;m.found_area=m.put_here=0;return true;
    case ActSearchBack:if(!search_open() && !m.held_at)m.found_area=0;m.put_here=0;open_found(m.search,0);return true;
    case ActMenuHide:case ActMenuScenic:case ActMenuBook:m.menu_on=false;put_here(w,code==ActMenuHide?SkItem:code==ActMenuScenic?SkScenic:SkBook,m.menu_hex);return true;
    case ActMenuFound:m.menu_page=3;return true;
    case ActPutHereStop:m.hide_to=m.put_here=0;return true;
    case ActHideHere:if(const unsigned id=target(about,AbTreasure)) {const unsigned hex=area_centre(w,base_area_of(w,m.hide_to));if(put_found(w,SkItem,id,0,hex))open_found(SkItem,id);}return true;
    case ActTreasureMap:if(const unsigned id=target(about,AbTreasure))go_search(SkItem,id);return true;
    case ActGiveItem:if(const unsigned n=target(about,AbPerson)) {m.item_pick=n;scroll[LPersonItem]=0;}return true;
    case ActGiveItemClose:m.item_pick=0;return true;
    case ActSearchRescue: {
        std::vector<sedit::Op> ops;for(unsigned k=0;k<SearchKinds;++k)if(m.search_all || m.search==k) {const std::vector<sedit::Op> more=search_rescue(w,k);ops.insert(ops.end(),more.begin(),more.end());}
        unsigned refused=0;const unsigned done=live_bundle(ops,refused);
        session::say(done?std::to_wstring(done)+L"곳을 가까운 땅으로 옮겼습니다. 「되돌리기」 한 번으로 취소합니다.":std::wstring(L"옮길 수 있는 땅이 없습니다."));return true;
    }
    case ActFoundPut:if(thing())m.tool=m.tool==ToolSearchPut?ToolNone:ToolSearchPut;return true;
    case ActFoundSee:if(const unsigned id=thing()) {const unsigned c=found_cell(w,m.search,id);if(c && c<sedit::HexCount)look_at(c);}return true;
    case ActFoundReset:if(const unsigned id=thing())search_reset(w,id);return true;
    case ActScenicHidden:case ActScenicFound:if(const unsigned id=scenic())scenic_start(w,id,code==ActScenicFound);return true;
    case ActLandPick:if(thing())land_open(m.search,0);return true;
    case ActLandStop:m.land=0;return true;
    case ActItemLand:if(target(about,AbTreasure))land_open(SkItem,0);return true;
    case ActScenicOut:if(const unsigned id=scenic()) {
        const unsigned c=sedit::scenic_nowhere(w);if(c && set_scenic(w,id,sedit::ScenicFieldCell,c))session::say(L"「"+sedit::scenic_name(w,id)+L"」을 이 시나리오에서 뺐습니다. 다시 넣으려면 자리를 고르세요.");
        else session::say(L"뺄 수 없습니다.");
    }return true;
    case ActHideAll:m.hide_all=!m.hide_all;if(m.hide_all) {m.search=SkItem;m.hide=0;}scroll[LHideAll]=0;return true;
    case ActHideGive:case ActHideEdit:if(const unsigned id=target(about,AbTreasure)) {set_tab(TabTreasure);m.treasure=id;m.treasure_trait=false;m.treasure_give=code==ActHideGive;scroll[LTreasureOwner]=0;}return true;
    default:return false;
    }
}
static bool search_row(unsigned lid,int value) {   // a row pressed in one of the lists: its page, and the map goes there
    const unsigned id=static_cast<unsigned>(value);const sedit::World w=game_world();
    if(lid==LItemTo) {m.hide_to=m.put_here=0;give_treasure(w,id>>16,id&0xFFFFu);open_found(SkItem,id>>16);return true;}
    if(lid==LHeldItem) {if(!search_on()) {go_search(SkItem,id);return true;}open_found(SkItem,id);return true;}
    if(lid==LFound) {
        const Found f=found_of(value);if(f.kind==SkHeld) {open_found(SkItem,0);m.held_at=f.id;scroll[LHeldItem]=0;return true;}
        open_found(f.kind,f.id);const unsigned c=found_cell(w,f.kind,f.id);if(c && c<sedit::HexCount && sedit::cell_area(w,c))look_at(c);
        return true;
    }
    if(m.put_here && (lid==LHideAll || lid==LScenic || lid==LHiddenBook)) {put_chosen_here(w,lid==LHideAll?SkItem:lid==LScenic?SkScenic:SkBook,id);return true;}
    if(lid==LHideAll) {open_found(SkItem,id);m.tool=ToolSearchPut;session::say(L"「"+treasure_label(w,id)+L"」을 숨길 땅을 지도에서 누르세요.");return true;}
    if(lid!=LScenic && lid!=LHidden && lid!=LHiddenBook)return false;
    const unsigned kind=lid==LScenic?SkScenic:lid==LHidden?SkItem:SkBook;open_found(kind,id);
    const unsigned c=found_cell(w,kind,id);if(c && c<sedit::HexCount && sedit::cell_area(w,c))look_at(c);
    return true;
}
static bool search_escape() {
    if(m.tool==ToolSearchPut) {m.tool=ToolNone;return true;}
    if(land_escape())return true;
    if(m.hide_to || m.put_here) {m.hide_to=m.put_here=0;return true;}
    if(m.held_at) {m.held_at=0;return true;}
    if(m.hide_all) {m.hide_all=false;return true;}
    if(search_open()) {open_found(m.search,0);return true;}
    if(m.found_area) {m.found_area=0;return true;}
    return false;
}
// ---- the officer's own page: what he has, and the button that gives him one
static void person_items(const sedit::World &w,uint8_t *p,double y) {
    using namespace gfx;
    const unsigned n=static_cast<unsigned>(m.person);std::vector<unsigned> has;for(unsigned id=1;id<=sedit::MaxTreasure;++id)if(item_owner(w,id)==n)has.push_back(id);
    label(24,y,120,L"명품");const bool can=sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StDead;
    {const Why why(L"사망한 무장은 명품을 가질 수 없습니다. 「신분」에서 먼저 되살리세요.");button(grid_x(3,2),y,grid_w(3),30,L"+ 명품 주기",HAct,ActGiveItem,can,false,SPlain,FSmall);}
    std::vector<int> &values=row_values[LHeldItem];values.clear();
    for(size_t i=0;i<has.size() && i<6;++i) {
        uint8_t *t=sedit::treasure_at(w,has[i]);const double x=24+static_cast<double>(i)*73;const unsigned arg=(LHeldItem<<16)|static_cast<unsigned>(i);values.push_back(static_cast<int>(has[i]));
        draw_item_now(t,x,y+34,66);if(hovering(HRow,arg))frame(x,y+34,66,66,tone::AccentHi,2);fit_text(x-3,y+100,72,20,treasure_label(w,has[i]),FTiny,tone::Text,DT_CENTER);hot(x,y+34,66,86,HRow,arg);
    }
    if(has.empty())text(24,y+34,432,28,L"가진 명품이 없습니다.",FSmall,tone::Muted);else if(has.size()>6)text(84,y,220,30,L"모두 "+std::to_wstring(has.size())+L"점",FSmall,tone::Muted);
}
static bool item_pick_page(const sedit::World &w,uint8_t *p) {
    using namespace gfx;
    if(!m.item_pick)return false;
    if(m.item_pick!=static_cast<unsigned>(m.person)) {m.item_pick=0;return false;}
    text(24,284,340,30,L"「"+person_name_of(p)+L"」에게 줄 명품",FHead,tone::Title);button(376,284,80,30,L"닫기",HAct,ActGiveItemClose);
    std::vector<Row> rows;for(unsigned id=1;id<=sedit::MaxTreasure;++id)if(uint8_t *t=sedit::treasure_at(w,id))if(sedit::treasure_kind(t) && sedit::treasure_movable(w,id)) {   // edui1227: his own stand first, as in the table before; a press on one takes it away
        const bool his=item_owner(w,id)==m.item_pick;if(his && !new_ui)continue;rows.push_back(item_row(w,id));if(his) {rows.back().right=L"지금 가짐";rows.back().selected=true;}rows.back().order=id+(his?0u:1000u);
    }
    search_box(LPersonItem,24,322,432);if(!filter_rows(LPersonItem,rows))std::stable_sort(rows.begin(),rows.end(),[](const Row &a,const Row &b) {return a.order<b.order;});const double foot=list_low>0?list_low-26:814;item_tiles(w,LPersonItem,358,foot-4-358,rows,L"맞는 명품이 없습니다.");
    unsigned show=0;{const unsigned hid=static_cast<unsigned>(hover_now>>32),arg=static_cast<unsigned>(hover_now);if(hid==HRow && arg>>16==LPersonItem && (arg&0xFFFFu)<rows.size())show=rows[arg&0xFFFFu].number;}
    if(uint8_t *t=show?sedit::treasure_at(w,show):nullptr) {   // what it gives
        const unsigned a=sedit::read_treasure_field(t,1),v=sedit::read_treasure_field(t,2),trait_id=posts::read_item(show);const wchar_t *an=sedit::names::ability(a);
        fit_text(24,foot,432,24,treasure_label(w,show)+L" · "+treasure_kind_name(sedit::treasure_kind(t))+(a && an?L" · "+std::wstring(an)+L" +"+std::to_wstring(v):std::wstring())+L" · 가치 "+std::to_wstring(sedit::read_treasure_field(t,4))+(trait_id?L" · 개성 "+slot_name(w,sedit::FieldTrait,trait_id):std::wstring()),FTiny,tone::Text,DT_LEFT);
    } else fit_text(24,foot,432,24,new_ui?L"주인이 있는 명품은 그 무장에게서 옮겨 옵니다. 가진 명품을 누르면 빼앗아 숨깁니다.":L"주인이 있는 명품을 고르면 그 무장에게서 옮겨 옵니다.",FTiny,tone::Muted,DT_LEFT);
    return true;
}
static bool person_item_row(int value,unsigned about) {if(const unsigned n=target(about,AbPerson)) {const sedit::World w=game_world();const unsigned v=static_cast<unsigned>(value);if(item_owner(w,v)==n)take_treasure(w,v);else give_treasure(w,v,n);m.item_pick=0;}return true;}
// ---- the map
static unsigned search_press(const sedit::World &w,unsigned hex) {   // land pressed with nothing in the hand: what is there; of one kind the next one with every press
    const unsigned a=sedit::cell_area(w,hex);if(!a)return 3;
    if(m.hide_to || m.put_here) {session::say(L"왼쪽에서 먼저 고르거나 「그만두기」를 누르세요.");return 4;}
    m.menu_hex=hex;
    if(m.search_all) {
        if(const unsigned k=sedit::scenic_on(w,hex)) {open_found(SkScenic,k);m.found_area=0;}else {open_found(m.search,0);m.found_area=a;scroll[LFound]=0;}
        const std::wstring words=found_words(w,a);session::say(words.empty()?L"「"+area_label(w,a)+L"」에는 숨은 것이 없습니다. 왼쪽 단추로 넣을 수 있습니다.":L"「"+area_label(w,a)+L"」 — "+words);return 4;
    }
    const std::vector<unsigned> all=found_in(w,m.search,a);const std::wstring words=found_words(w,a);
    if(!all.empty()) {
        unsigned next=all[0];const auto it=std::find(all.begin(),all.end(),search_open());if(it!=all.end() && it+1!=all.end())next=*(it+1);
        if(m.search==SkScenic)if(const unsigned k=sedit::scenic_on(w,hex))next=k;
        open_found(m.search,next);
    }
    session::say(words.empty()?L"「"+area_label(w,a)+L"」에는 숨은 것이 없습니다.":L"「"+area_label(w,a)+L"」 — "+words);return 4;
}
static std::wstring search_guide(const sedit::World &w) {
    const unsigned id=search_open();
    if(m.carry.on && m.carry.kind<SearchKinds)return m.carry.kind==SkItem?L"옮길 땅에 놓으세요. 성이나 관문에 놓으면 그곳의 무장에게 줄 수 있습니다.":L"옮길 땅에 놓으세요. 빨간 칸에는 놓을 수 없습니다.";
    if(m.hide_to)return L"왼쪽에서 이 명품을 받을 무장을 누르세요.";
    if(m.put_here)return L"왼쪽에서 이 땅에 넣을 것을 고르세요.";
    if(m.tool==ToolSearchPut && id)return L"「"+search_name(w,m.search,id)+(m.search==SkScenic?L"」을 놓을 땅을 누르세요. 빨간 칸에는 놓을 수 없습니다.":L"」을 숨길 땅을 누르세요. 그 지역 전체에서 찾을 수 있습니다.");
    return L"이름표를 끌어서 다른 땅으로 옮기세요. 땅을 누르면 그 땅에 있는 것이 보이고, 오른쪽 단추로 누르면 새로 넣을 수 있습니다.";
}
static void search_marks(const sedit::World &w,map_draw::Scene &s,map_draw::Heights &heights) {   // the cell of every 명승지, the open one brighter
    if(m.search!=SkScenic && !m.search_all)return;
    const unsigned open=m.search==SkScenic?m.scenic:0u;
    for(unsigned k=1;k<=sedit::MaxScenic;++k)if(sedit::scenic_area(w,k))map_draw::fill(s,heights,static_cast<int>(sedit::scenic_cell(w,k)),k==open?rgb24(0xFF,0x8C,0x1E):rgb24(0xF2,0xC9,0x4C),k==open?0.9f:0.6f);
}
static std::vector<Spot> search_spots(const sedit::World &w) {
    std::vector<Spot> out;
    if(m.search_all || m.search==SkScenic)for(unsigned k=1;k<=sedit::MaxScenic;++k)if(sedit::scenic_area(w,k)) {const Found f{SkScenic,k,0};out.push_back({k,sedit::scenic_cell(w,k),{f},spot_open(f)});}
    if(!m.search_all && m.search==SkScenic)return out;
    std::map<unsigned,std::vector<Found>> by;
    if(m.search_all || m.search==SkItem) {
        for(const auto &h:held_items(w))if(const unsigned a=base_area_of(w,h.first))by[a].push_back({SkHeld,h.first,static_cast<unsigned>(std::min<size_t>(63,h.second.size()))});
        for(unsigned k=1;k<=sedit::MaxTreasure;++k)if(const unsigned a=item_area(w,k))by[a].push_back({SkItem,k,0});
    }
    if(m.search_all || m.search==SkBook)for(unsigned k=1;k<=sedit::MaxHiddenBook;++k)for(unsigned i=0;i<sedit::BookPlaces;++i)if(const unsigned a=sedit::book_area(w,k,i)) {
        std::vector<Found> &v=by[a];if(v.empty() || v.back().kind!=SkBook || v.back().id!=k)v.push_back({SkBook,k,i});
    }
    for(auto &p:by)if(search_reach(w,p.first)) {
        std::vector<Found> &v=p.second;Spot s{AreaSpot+p.first,area_centre(w,p.first),{},m.found_area==p.first};
        const auto open=std::find_if(v.begin(),v.end(),spot_open);if(open!=v.end()) {s.chosen=true;std::rotate(v.begin(),open,open+1);}   // the open one is always on the mark
        const size_t room=v.size()>SpotRows?SpotRows-1:v.size();s.rows.assign(v.begin(),v.begin()+static_cast<std::ptrdiff_t>(room));
        if(room<v.size())s.rows.push_back({SkMore,p.first,static_cast<unsigned>(std::min<size_t>(63,v.size()-room))});
        out.push_back(s);
    }
    return out;
}
static bool spot_picture(const sedit::World &w,const Found &f) {uint8_t *t=f.kind==SkItem?sedit::treasure_at(w,f.id):nullptr;return t && faces_read::get(item_face(t));}
static void draw_spot_row(const sedit::World &w,const Found &f,double y,bool under) {
    using namespace gfx;static const uint32_t tint[SkMore+1]={rgb24(0x4F,0x9A,0x6B),rgb24(0xC9,0x9A,0x3A),rgb24(0x4C,0x78,0xA8),rgb24(0x8A,0x5A,0xA8),tone::GoldDim};
    const bool open=spot_open(f);fill(0,y,SpotW,SpotH,under?tone::RowSel:tone::Paper);fill(0,y,4,SpotH,tint[f.kind]);if(y>0)fill(4,y,SpotW-4,1,tone::Strip);
    if(f.kind==SkItem && spot_picture(w,f))draw_item_now(sedit::treasure_at(w,f.id),7,y+2,23);
    else if(f.kind!=SkMore)draw_icon(f.kind==SkScenic?editor_icons::Pavilion:f.kind==SkBook?editor_icons::BookIcon:editor_icons::Gem,7,y+3,21,open?tone::AccentHi:tint[f.kind]);
    fit_text(f.kind==SkMore?12:33,y+1,SpotW-(f.kind==SkMore?16:36),SpotH-2,spot_word(w,f),FSmall,open?tone::AccentHi:f.kind==SkMore?tone::Muted:tone::Text,DT_LEFT);
}
static bool spot_line(const sedit::World &w,unsigned arg,Spot &spot,Found &line) {   // what a mark of the map stands for
    for(Spot &s:search_spots(w))if(s.id==arg>>8 && (arg&255u)<s.rows.size()) {line=s.rows[arg&255u];spot=std::move(s);return true;}
    return false;
}
static void open_line(const sedit::World &w,const Found &f) {
    m.put_here=0;
    if(f.kind==SkHeld) {open_found(SkItem,0);m.held_at=f.id;m.found_area=0;scroll[LHeldItem]=0;return;}
    if(f.kind==SkMore) {open_found(m.search,0);m.search_all=true;m.found_area=f.id;m.menu_hex=area_centre(w,f.id);scroll[LFound]=0;return;}
    open_found(f.kind,f.id);m.found_area=0;if(f.kind==SkBook)m.sbook_at=f.at;
    const unsigned a=f.kind==SkScenic?sedit::scenic_area(w,f.id):f.kind==SkItem?item_area(w,f.id):sedit::book_area(w,f.id,f.at);if(a)session::say(L"「"+area_label(w,a)+L"」 — "+found_words(w,a));
}
// ---- dragging: a line of a mark or a row of a list. Let go where it was pressed (or over the panel) = open, over land = there, over a castle with officers = which of them.
static void spot_press(const sedit::World &w,unsigned arg) {
    Spot s;Found f;if(!spot_line(w,arg,s,f))return;
    if(f.kind>=SearchKinds) {open_line(w,f);return;}
    m.carry=Model::Carry{};m.carry.on=true;m.carry.kind=f.kind;m.carry.id=f.id;m.carry.at=f.at;m.carry.hot=HLabel;m.carry.arg=arg;m.tool=ToolNone;
}
static bool search_carry(unsigned arg) {   // a row pressed: true = it can be dragged, letting go decides
    const unsigned lid=arg>>16,i=arg&65535u;if(!search_on() || m.put_here || lid>=ListCount || i>=row_values[lid].size())return false;
    const int v=row_values[lid][i];const sedit::World w=game_world();Found f;
    if(lid==LFound)f=found_of(v);else if(lid==LScenic || lid==LHidden || lid==LHideAll || lid==LHeldItem || lid==LHiddenBook)f={lid==LScenic?SkScenic:lid==LHiddenBook?SkBook:SkItem,static_cast<unsigned>(v),0};else return false;
    if(f.kind>=SearchKinds)return false;
    if(f.kind==SkBook && (lid!=LFound || !m.found_area))f.at=book_room(w,f.id);
    m.carry=Model::Carry{};m.carry.on=true;m.carry.kind=f.kind;m.carry.id=f.id;m.carry.at=f.at;m.carry.hot=HRow;m.carry.arg=arg;m.carry.value=v;return true;
}
static unsigned carry_land(const sedit::World &w,unsigned kind,uint64_t under) {   // the land under the cursor; over another mark: the land that mark stands for
    Spot s;Found f;if(kind!=SkScenic && static_cast<unsigned>(under>>32)==HLabel && spot_line(w,static_cast<unsigned>(under),s,f))return s.cell;
    return hovered_hex();
}
static std::wstring carry_words(const sedit::World &w) {   // beside the cursor: what letting go does here
    const unsigned kind=m.carry.kind,id=m.carry.id,hex=carry_land(w,kind,hover_on(OverChip));if(kind>=SearchKinds)return {};
    const std::wstring n=L"「"+search_name(w,kind,id)+L"」";const uint64_t under=hover_on(OverChip);
    if(m.carry.hot==HLabel && under==((static_cast<uint64_t>(HLabel)<<32)|m.carry.arg))return n;
    if(kind==SkItem)if(const unsigned b=give_base(w,hex))return n+L" → 「"+base_name(w,b)+L"」의 무장에게 주기";
    if(kind==SkBook && m.carry.at>=sedit::BookPlaces)return n+L" → 바꿀 자리 고르기";
    return n+(put_refusal(w,hex,kind,id,m.carry.at).empty()?L" → 「"+area_label(w,sedit::cell_area(w,hex))+(kind==SkScenic?L"」에 놓기":L"」에 숨기기"):std::wstring(L" · 여기에는 둘 수 없음"));
}
static void carry_release(unsigned id,unsigned arg,bool over) {
    const Model::Carry c=m.carry;m.carry=Model::Carry{};if(!c.on || c.kind>=SearchKinds || !search_on())return;
    const sedit::World w=game_world();
    if(over || (id==c.hot && arg==c.arg)) {if(c.hot==HRow)search_row(c.arg>>16,c.value);else open_line(w,{c.kind,c.id,c.at});return;}
    const unsigned hex=carry_land(w,c.kind,(static_cast<uint64_t>(id)<<32)|arg);
    if(hex>=sedit::HexCount)return;
    if(c.kind==SkItem)if(const unsigned b=give_base(w,hex)) {
        if(!sedit::treasure_movable(w,c.id)) {session::say(put_refusal(w,hex,SkItem,c.id,0));return;}
        open_found(SkItem,c.id);m.found_area=0;m.hide_to=b;scroll[LItemTo]=0;search[LItemTo].clear();return;
    }
    if(c.kind==SkBook && c.at>=sedit::BookPlaces) {   // a book with all five places taken: which of them moves
        const std::wstring no=put_refusal(w,hex,SkBook,c.id,sedit::BookPlaces);if(!no.empty()) {session::say(no);return;}
        open_found(SkBook,c.id);m.put_here=hex+1;return;
    }
    if(put_found(w,c.kind,c.id,c.at,hex)) {open_found(c.kind,c.id);m.found_area=0;m.sbook_at=c.at;}
}
// ---- the game's own things follow an edit: the mark in the cell (243370 writes it once, at the start) and the model of a 명승지 that is found (225950 makes it anew
// and takes the old one away). One that is hidden again keeps its model until the map is opened the next time.
namespace scenery {
struct Was {unsigned cell,look;bool live,found;};
static Was was[sedit::MaxScenic+1];static bool known;static std::set<unsigned> waiting;static unsigned marks_written;
static void forget() {known=false;waiting.clear();}
static void follow(const sedit::World &w) {
    static uint64_t key;const uint64_t now=Hasher().add(search_key(w)).add(u64(map_rev)).h;
    if(!known || key!=now) {
        key=now;bool moved=false;
        for(unsigned k=1;k<=sedit::MaxScenic;++k) {
            uint8_t *s=sedit::scenic_at(w,k);if(!s)continue;
            const Was n{sedit::scenic_cell(w,k),sedit::read_scenic(s,sedit::ScenicFieldLook),sedit::scenic_area(w,k)!=0,sedit::scenic_found(w,k)};
            bool changed=known && (n.cell!=was[k].cell || n.look!=was[k].look || n.live!=was[k].live || n.found!=was[k].found);
            if(!known)for(const sedit::Op &o:edit::current.ops)if(o.a==k && (o.kind==sedit::OpKind::ScenicSet || o.kind==sedit::OpKind::ScenicFound)) {changed=true;break;}
            was[k]=n;if(!changed)continue;
            moved=true;if(n.live && n.found)waiting.insert(k);
        }
        known=true;if(moved)marks_written+=sedit::scenic_marks(w);
    }
#ifndef SEDIT_HARNESS
    if(!waiting.empty() && models::ready() && GA(GA_225950)) {
        for(const unsigned k:waiting)if(uint8_t *s=sedit::scenic_at(w,k))if(sedit::scenic_area(w,k) && sedit::scenic_found(w,k))fn<void(__fastcall *)(uint8_t *)>(GA_225950)(s);
        editor_log("scenario_editor_scenic_models",static_cast<unsigned>(waiting.size()),marks_written);waiting.clear();
    }
#endif
}
}
