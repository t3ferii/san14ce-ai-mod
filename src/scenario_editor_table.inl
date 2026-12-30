// 집중 편집 (user 2026-12-19 baseid-72 「무장은 대규모 편집이 용이해야되서 상성별 정렬 이름별정렬 능력치별 정렬 뭐 세력별 정렬」, baseid-79 「지도랑 상관없이
// 무장의 능력치 개성 전법 뭐 이런거 편집하는거」): a wide table of officers beside the panel, over the map. Included by scenario_editor_screen.inl.
//  - one rule: what is changed in a cell or in the panel changes every chosen officer (one = him, several = all of them), one 되돌리기 each.
//  - a press on a number types there (Enter = the next row, Tab = the next column, +5 / -5 = add / take); on a name of a trait, tactic, post = a list.
//  - the rows keep their places while values change; only a head press sorts again, and the last order stays inside equal values.
// Each band (tool bar, heads, rows, foot) has a key and is drawn again only when its key changes: the whole table costs tens of milliseconds.
enum Cell:unsigned {CeCheck=0,CeName,CeForce,CeBase,CeStatus,CeSum=9,CeField=10};   // CeField + person field
enum PickWhat:unsigned {PkNone=0,PkBase=200,PkTraitIn=300,PkTraitOut,PkTacticIn,PkTacticOut,PkFilterTrait,PkFrom};   // below 200: the person field
constexpr unsigned TableNum=0xEFF,TableAll=100;
constexpr double TableTop=186,TableW=1396,TableRow=32,TableTool=86,TableKinds=40,TableHead=30,TableFoot=42;
struct TableCol {unsigned code;std::wstring name;double w,x;};
static std::vector<unsigned> table_order,table_rows;static uint64_t table_rows_key;static unsigned table_serial=1,table_visible=1;
static std::vector<uint8_t> table_before;static int table_last=-1;
static bool table_on(unsigned n) {return n<m.t_on.size() && m.t_on[n];}
static void table_mark(unsigned n,bool on) {
    if(m.t_on.size()<=sedit::MaxPersonNumber)m.t_on.assign(sedit::MaxPersonNumber+1,static_cast<uint8_t>(0));
    if(n>sedit::MaxPersonNumber || (m.t_on[n]!=0)==on)return;
    m.t_on[n]=on;if(on)++m.t_count;else --m.t_count;
}
static void table_clear() {m.t_on.clear();m.t_count=0;close_person();}
static std::vector<unsigned> table_chosen() {std::vector<unsigned> v;for(unsigned n=1;n<m.t_on.size();++n)if(m.t_on[n])v.push_back(n);return v;}
static bool places_on();static void places_settle();
static void table_settle() {   // one chosen officer = the panel shows him
    if(places_on()) {places_settle();return;}
    if(m.t_count==1) {const int n=static_cast<int>(table_chosen()[0]);if(m.person!=n) {close_person();m.person=n;m.page=CardMain;}}
    else close_person();
}
// baseid-85 「집중편집에서 개성, 명품도 할 수 있었으면 좋겠어」, map1225-4 「집중편집에 명품, 명승지, 전법, 탐색도 있어야하고」: t_kind. All but the officers list the things
// themselves; a press opens one in the panel. What a 탐색 finds: 명승지, 전법서 and the treasures with 「숨은 보물만」.
enum TableKind:unsigned {TkOfficers=0,TkTraits,TkItems,TkTactics,TkScenic,TkBooks,TkPlaces,TkCount};   // TkPlaces: scenario_editor_places_table.inl
static const wchar_t *const table_kind_names[TkCount]={L"무장",L"개성",L"명품",L"전법",L"명승지",L"전법서",L"성·관문·항구"};
struct TableCol;static std::vector<TableCol> place_cols();static bool place_here(const sedit::World &w,unsigned a);static std::wstring place_table_word(const sedit::World &w,unsigned a,unsigned code);static bool place_table_number(unsigned code);
static void places_edited(const sedit::World &w,std::vector<uint8_t> &out);static bool place_passes(const sedit::World &w,unsigned a);static void places_first_order(const sedit::World &w,std::vector<unsigned> &v);static void places_follow(const sedit::World &w);
static void place_row(const sedit::World &w,const std::vector<TableCol> &cols,unsigned a,double y,bool odd);static void places_toolbar(const sedit::World &w);static void places_foot(double y);static void body_places(const sedit::World &w);
static void place_cell_press(unsigned arg,bool shift);static void place_cell_typed(unsigned cell,const std::wstring &t);static void places_move(int dx,int dy);static bool places_press(const Event &e);static bool places_escape();
enum ThingCol:unsigned {ThPic=1,ThName,ThKind,ThAbility,ThValue,ThEffect,ThWorth,ThTrait,ThWhere,ThWords,ThHeld,ThNumber,ThEdited,ThLand,ThStart,ThLook,ThPicture,ThPlace,ThPlaceLast=ThPlace+4};
static unsigned cut_shown(unsigned id);static AboutKind text_about_kind(unsigned kind);   // scenario_editor_people_pages.inl
static std::wstring book_label(const sedit::World &w,unsigned k);static bool search_reach(const sedit::World &w,unsigned a);static unsigned item_area(const sedit::World &w,unsigned id);static void body_found(const sedit::World &w,unsigned kind);static bool land_escape();static void scenic_start(const sedit::World &w,unsigned id,bool found);   // scenario_editor_scenery.inl
static std::wstring place_word(const sedit::World &w,unsigned a) {return !a?std::wstring(L"—"):search_reach(w,a)?area_label(w,a):std::wstring(L"찾을 수 없음");}
static std::vector<TableCol> thing_cols() {
    if(m.t_kind==TkPlaces)return place_cols();
    std::vector<TableCol> c;
    if(m.t_kind==TkItems)c={{ThPic,L"",44,0},{ThName,L"이름",180,0},{ThKind,L"종류",140,0},{ThAbility,L"능력",96,0},{ThValue,L"능력값",90,0},{ThEffect,L"효과",150,0},{ThWorth,L"가치",90,0},
        {ThTrait,L"개성",170,0},{ThWhere,L"주인·있는 곳",320,0},{ThEdited,L"고침",88,0}};
    else if(m.t_kind==TkTactics)c={{ThNumber,L"번호",76,0},{ThPic,L"",44,0},{ThName,L"이름",170,0},{ThWords,L"효과",856,0},{ThHeld,L"배운 무장",134,0},{ThEdited,L"고침",88,0}};
    else if(m.t_kind==TkScenic)c={{ThNumber,L"번호",76,0},{ThName,L"이름",220,0},{ThWhere,L"있는 땅",280,0},{ThLand,L"지형",150,0},{ThStart,L"게임을 시작할 때",190,0},{ThLook,L"지도의 모습",182,0},{ThPicture,L"설명 그림",182,0},{ThEdited,L"고침",88,0}};
    else if(m.t_kind==TkBooks) {c={{ThNumber,L"번호",76,0},{ThName,L"이름",204,0}};static const wchar_t *const at[5]={L"숨긴 땅 1",L"숨긴 땅 2",L"숨긴 땅 3",L"숨긴 땅 4",L"숨긴 땅 5"};for(unsigned i=0;i<5;++i)c.push_back({ThPlace+i,at[i],200,0});c.push_back({ThEdited,L"고침",88,0});}
    else c={{ThNumber,L"번호",76,0},{ThName,L"이름",170,0},{ThWords,L"효과",900,0},{ThHeld,L"가진 무장",134,0},{ThEdited,L"고침",88,0}};
    double x=6;for(TableCol &k:c) {k.x=x;x+=k.w;}
    return c;
}
static std::vector<uint32_t> trait_held;static std::vector<uint8_t> thing_edited;static uint64_t thing_counts_key;   // counted again after an edit
static void thing_counts(const sedit::World &w) {
    const uint64_t key=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(m.t_kind)).add(u64(reinterpret_cast<uintptr_t>(w.root))).h;
    if(key==thing_counts_key)return;
    thing_counts_key=key;if(m.t_kind==TkPlaces) {places_edited(w,thing_edited);return;}
    trait_held.assign(sedit::LastTrait+1,0);thing_edited.assign(std::max({sedit::LastTrait,sedit::MaxTreasure,sedit::LastTactic,sedit::MaxScenic,sedit::MaxHiddenBook})+1,static_cast<uint8_t>(0));
    if(m.t_kind==TkTactics) {trait_held.assign(sedit::LastTactic+1,0);sedit::each_person(w,[&](unsigned,uint8_t *p) {for(unsigned k=0;k<sedit::TacticSlots;++k)if(const sedit::PersonField *f=sedit::person_field(sedit::FieldTactic+k)) {const unsigned v=sedit::read_person_field(p,*f);if(v && v<=sedit::LastTactic)++trait_held[v];}});}
    if(m.t_kind==1)sedit::each_person(w,[&](unsigned,uint8_t *p) {for(unsigned k=0;k<sedit::TraitSlots;++k)if(const sedit::PersonField *f=sedit::person_field(sedit::FieldTrait+k)) {const unsigned v=sedit::read_person_field(p,*f);if(v && v<=sedit::LastTrait)++trait_held[v];}});
    for(const sedit::Op &o:edit::current.ops) {
        const bool here=m.t_kind==TkTraits?o.kind==sedit::OpKind::TraitDef || o.kind==sedit::OpKind::TraitName || (o.kind==sedit::OpKind::Text && o.b==sedit::TextTraitDesc):
            m.t_kind==TkTactics?o.kind==sedit::OpKind::TacticDef || (o.kind==sedit::OpKind::Text && text_about_kind(o.b)==AbTactic):
            m.t_kind==TkScenic?o.kind==sedit::OpKind::ScenicSet || o.kind==sedit::OpKind::ScenicFound || (o.kind==sedit::OpKind::Text && o.b==sedit::TextScenicName):
            m.t_kind==TkBooks?o.kind==sedit::OpKind::BookPlace:
            o.kind==sedit::OpKind::TreasureSet || o.kind==sedit::OpKind::TreasureName || o.kind==sedit::OpKind::TreasureOwner || o.kind==sedit::OpKind::TreasureTrait;
        if(here && o.a<thing_edited.size())thing_edited[o.a]=1;
    }
}
static std::wstring trait_words(const sedit::World &w,unsigned id);static std::wstring tactic_words(const sedit::World &w,unsigned id);
static std::wstring thing_word(const sedit::World &w,unsigned id,unsigned code) {
    if(m.t_kind==TkPlaces)return place_table_word(w,id,code);
    if(code==ThEdited)return id<thing_edited.size() && thing_edited[id]?L"고침":L"";
    if(code==ThNumber)return std::to_wstring(id);
    if(m.t_kind==TkScenic) {
        uint8_t *s=sedit::scenic_at(w,id);if(!s)return L"";const unsigned a=sedit::scenic_area(w,id);
        switch(code) {
        case ThName:return sedit::scenic_name(w,id);
        case ThWhere:return a?area_label(w,a):std::wstring(L"찾을 수 없음");
        case ThLand: {uint8_t *h=a?sedit::hex_at(w,sedit::scenic_cell(w,id)):nullptr;return h?std::wstring(sedit::terrain_info(sedit::field<uint8_t>(h,sedit::off::HexTerrain)).name):std::wstring(L"—");}
        case ThStart:return !a?L"—":sedit::scenic_found(w,id)?L"이미 발견됨":L"숨어 있음";
        case ThLook:return sedit::scenic_look_name(sedit::read_scenic(s,sedit::ScenicFieldLook));
        case ThPicture:return sedit::scenic_picture_name(sedit::read_scenic(s,sedit::ScenicFieldPicture));
        default:return L"";
        }
    }
    if(m.t_kind==TkBooks)return code==ThName?book_label(w,id):code>=ThPlace && code<=ThPlaceLast?place_word(w,sedit::book_area(w,id,code-ThPlace)):std::wstring();
    if(m.t_kind==TkTactics) {
        if(code==ThName)return sedit::tactic_name(w,id);
        if(code==ThHeld)return id<trait_held.size()?std::to_wstring(trait_held[id])+L"명":std::wstring();
        std::wstring s=tactic_words(w,id);for(wchar_t &c:s)if(c==L'\n')c=L' ';
        return s;
    }
    if(m.t_kind==TkTraits) {
        if(code==ThName)return sedit::trait_name(w,id);
        if(code==ThHeld)return id<trait_held.size()?std::to_wstring(trait_held[id])+L"명":std::wstring();
        std::wstring s=trait_words(w,id);for(wchar_t &c:s)if(c==L'\n')c=L' ';
        return s;
    }
    uint8_t *t=sedit::treasure_at(w,id);if(!t)return L"";
    switch(code) {
    case ThName:return treasure_label(w,id);
    case ThKind:return treasure_kind_name(sedit::treasure_kind(t));
    case ThAbility: {const unsigned v=sedit::read_treasure_field(t,1);const wchar_t *n=sedit::names::ability(v);return !v?L"—":n?std::wstring(n):std::to_wstring(v);}
    case ThValue: {const unsigned v=sedit::read_treasure_field(t,2);return v?L"+"+std::to_wstring(v):std::wstring(L"—");}
    case ThEffect: {const unsigned v=sedit::read_treasure_field(t,3);const wchar_t *n=sedit::names::treasure_effect(v);return !v?L"—":n?std::wstring(n):std::to_wstring(v);}
    case ThWorth:return std::to_wstring(sedit::read_treasure_field(t,4));
    case ThTrait: {const unsigned v=posts::read_item(id);return v?slot_name(w,sedit::FieldTrait,v):std::wstring(L"—");}
    case ThWhere:return treasure_where(w,t);
    default:return L"";
    }
}
static bool thing_number(unsigned code) {return m.t_kind==TkPlaces?place_table_number(code) || code==5:code==ThValue || code==ThWorth || code==ThHeld || code==ThNumber;}   // 5: what is left of the walls
static bool thing_here(const sedit::World &w,unsigned id) {
    if(m.t_kind==TkPlaces)return place_here(w,id);
    if(m.t_kind==TkTraits)return sedit::trait_at(w,id) && !sedit::trait_name(w,id).empty();
    if(m.t_kind==TkTactics)return sedit::tactic_at(w,id) && !sedit::tactic_name(w,id).empty();
    if(m.t_kind==TkScenic)return sedit::scenic_at(w,id)!=nullptr;
    if(m.t_kind==TkBooks)return sedit::book_at(w,id)!=nullptr;
    uint8_t *t=sedit::treasure_at(w,id);return t && sedit::treasure_kind(t);
}
static unsigned &thing_chosen() {return m.t_kind==TkTraits?m.trait:m.t_kind==TkTactics?m.tactic:m.t_kind==TkScenic?m.scenic:m.t_kind==TkBooks?m.sbook:m.t_kind==TkPlaces?m.t_anchor:m.treasure;}
static unsigned thing_max() {return m.t_kind==TkTraits?sedit::last_trait():m.t_kind==TkTactics?sedit::last_tactic():m.t_kind==TkScenic?sedit::MaxScenic:m.t_kind==TkBooks?sedit::MaxHiddenBook:m.t_kind==TkPlaces?sedit::MaxArea:sedit::MaxTreasure;}
static void draw_item_now(uint8_t *t,double x,double y,double size) {draw_item(t,x,y,size,tone::Gold);}
static std::vector<TableCol> table_cols() {
    if(m.t_kind)return thing_cols();
    std::vector<TableCol> c{{CeCheck,L"",32,0},{CeName,L"이름",152,0},{CeForce,L"세력",112,0}};
    const auto add=[&](unsigned f,double wide,const wchar_t *name=nullptr) {const sedit::PersonField *p=sedit::person_field(f);if(p)c.push_back({CeField+f,name?std::wstring(name):std::wstring(p->label),wide,0});};
    switch(m.t_view) {
    case 1:for(unsigned k=0;k<sedit::TraitSlots;++k)add(sedit::FieldTrait+k,119);break;
    case 2:for(unsigned k=0;k<sedit::TacticSlots;++k)add(sedit::FieldTactic+k,107);break;
    case 3:add(sedit::FieldPrinciple,96);add(sedit::FieldPolicy,150);add(sedit::FieldPolicyLevel,64,L"Lv");for(unsigned k=0;k<sedit::InnerFields;++k)add(sedit::FieldInner+k,63);break;
    default:
        c.push_back({CeBase,L"있는 곳",104,0});c.push_back({CeStatus,L"신분",80,0});
        for(unsigned k=0;k<5;++k)add(sedit::FieldStat+k,62);
        c.push_back({CeSum,L"합계",62,0});add(sedit::FieldLoyalty,62);add(sedit::FieldAffinity,62);
        for(unsigned k=0;k<3;++k)add(sedit::FieldYear+k,76);
        add(sedit::FieldPost,148,L"관직");
    }
    double x=6;for(TableCol &k:c) {k.x=x;x+=k.w;}
    return c;
}
static bool table_number(unsigned code) {   // a value that is typed
    if(code<CeField)return false;
    const unsigned f=code-CeField;
    return f<=sedit::FieldAffinity || (f>=sedit::FieldYear && f<sedit::FieldYear+3) || f==sedit::FieldPolicyLevel || (f>=sedit::FieldInner && f<sedit::FieldInner+sedit::InnerFields);
}
static int table_value(uint8_t *p,unsigned f) {const sedit::PersonField *k=sedit::person_field(f);return k?static_cast<int>(sedit::read_person_field(p,*k))-static_cast<int>(sedit::person_field_bias(*k)):0;}
static unsigned stat_sum(uint8_t *p) {unsigned s=0;for(unsigned k=0;k<5;++k)s+=p[0xEC+k];return s;}
static unsigned place_of(const sedit::World &w,uint8_t *p) {const unsigned b=sedit::field<uint16_t>(p,sedit::off::PersonLocation);return b && b<=sedit::LastCity && sedit::base_at(w,b)?b:0u;}
static std::wstring table_word(const sedit::World &w,unsigned n,uint8_t *p,unsigned code) {
    switch(code) {
    case CeName:return person_name_of(p);
    case CeForce: {const unsigned f=shown_force(w,p);return f?force_name(w,f):std::wstring(L"—");}
    case CeBase: {const unsigned b=place_of(w,p);return b?base_name(w,b):std::wstring(L"—");}
    case CeStatus:return status_word(sedit::field<uint8_t>(p,sedit::off::PersonStatus));
    case CeSum:return std::to_wstring(stat_sum(p));
    default:break;
    }
    if(code<CeField)return L"";
    const unsigned f=code-CeField;const int v=table_value(p,f);
    if(f>=sedit::FieldTrait && f<sedit::FieldTactic+sedit::TacticSlots)return v?slot_name(w,f,static_cast<unsigned>(v)):std::wstring(L"—");
    if(!sedit::person_field_allowed(w,n,f))return L"";
    if(f==sedit::FieldPost) {const std::wstring t=table_name(w,sedit::PostTable,static_cast<unsigned>(v),sedit::MaxPost);return t.empty()?std::wstring(L"—"):t;}
    if(f==sedit::FieldPrinciple) {const wchar_t *t=sedit::names::principle(static_cast<unsigned>(v));return t?std::wstring(t):std::to_wstring(v);}
    if(f==sedit::FieldPolicy)return v?sedit::names::policy_name(w,static_cast<unsigned>(v)):std::wstring(L"—");
    return std::to_wstring(v);
}
// ---- rows
static void table_sort(unsigned code) {
    const sedit::World w=game_world();
    if(m.t_kind) {   // 개성 / 명품: numbers as numbers, the rest as words; nothing there = last
        if(m.t_sort==code)m.t_desc=!m.t_desc;else {m.t_sort=code;m.t_desc=m.t_kind==TkPlaces?place_table_number(code):code==ThValue || code==ThWorth || code==ThHeld || code==ThEdited;}
        thing_counts(w);struct Thing {unsigned n;long long v;bool none;std::wstring t;};std::vector<Thing> all;
        const bool number=thing_number(code);
        for(unsigned id:table_order) {
            Thing i{id,0,false,thing_word(w,id,code)};i.none=i.t==L"—" || i.t.empty();
            if(number)for(wchar_t c:i.t)if(c>=L'0' && c<=L'9')i.v=i.v*10+(c-L'0');
            all.push_back(std::move(i));
        }
        const bool desc=m.t_desc;
        std::stable_sort(all.begin(),all.end(),[desc,number](const Thing &a,const Thing &b) {
            if(a.none!=b.none)return b.none;
            if(number)return desc?a.v>b.v:a.v<b.v;
            const int c=a.t.compare(b.t);return desc?c>0:c<0;
        });
        table_order.clear();for(const Thing &i:all)table_order.push_back(i.n);
        ++table_serial;scroll[LTable]=0;return;
    }
    if(m.t_sort==code)m.t_desc=!m.t_desc;
    else {m.t_sort=code;m.t_desc=code==CeSum || (code>=CeField && code<CeField+sedit::FieldAffinity);}   // abilities start with the highest
    struct Item {unsigned n;long long v;bool none;std::wstring t;};
    std::vector<Item> all;all.reserve(table_order.size());
    const bool words=code==CeName || (code>=CeField+sedit::FieldTrait && code<CeField+sedit::FieldTactic+sedit::TacticSlots) || code==CeField+sedit::FieldPolicy;
    for(unsigned n:table_order) {
        uint8_t *p=sedit::person_num(w,n);if(!p)continue;
        Item i{n,0,false,L""};
        if(words) {i.t=table_word(w,n,p,code);i.none=i.t==L"—" || i.t.empty();}
        else if(code==CeForce) {i.v=shown_force(w,p);i.none=!i.v;}
        else if(code==CeBase) {i.v=place_of(w,p);i.none=!i.v;}
        else if(code==CeStatus) {i.v=sedit::field<uint8_t>(p,sedit::off::PersonStatus);i.none=!i.v;}
        else if(code==CeSum)i.v=stat_sum(p);
        else if(code==CeField+sedit::FieldPost) {const int v=table_value(p,sedit::FieldPost);uint8_t *e=v>0?sedit::entry(w,sedit::PostTable,static_cast<unsigned>(v)):nullptr;i.none=!e || !sedit::person_field_allowed(w,n,sedit::FieldPost);i.v=e?sedit::field<uint8_t>(e,sedit::PostRankReq)*1000+v:0;}
        else if(code>=CeField) {i.none=!sedit::person_field_allowed(w,n,code-CeField);i.v=table_value(p,code-CeField);}
        all.push_back(std::move(i));
    }
    const bool desc=m.t_desc;
    std::stable_sort(all.begin(),all.end(),[desc,words](const Item &a,const Item &b) {   // nothing there = last in both directions
        if(a.none!=b.none)return b.none;
        if(words) {const int c=a.t.compare(b.t);return desc?c>0:c<0;}
        return desc?a.v>b.v:a.v<b.v;
    });
    table_order.clear();for(const Item &i:all)table_order.push_back(i.n);
    ++table_serial;scroll[LTable]=0;
}
static void table_build(const sedit::World &w) {   // the filters run again only when one of them changes: an edited row does not slip away
    static uintptr_t world;static unsigned epoch=~0u,kind=0;static uint64_t things;
    if(m.t_kind) {
        thing_counts(w);const unsigned max=thing_max();Hasher ids;for(unsigned id=1;id<=max;++id)if(thing_here(w,id))ids.add(u64(id));const uint64_t now=ids.h;   // which ones, not how many: another scenario can have as many others
        if(kind!=m.t_kind || now!=things || table_order.empty()) {kind=m.t_kind;things=now;table_order.clear();for(unsigned id=1;id<=max;++id)if(thing_here(w,id))table_order.push_back(id);if(m.t_kind==TkPlaces)places_first_order(w,table_order);m.t_sort=~0u;++table_serial;}
        if(m.t_kind==TkPlaces)places_follow(w);
        const std::wstring query=query_of(LTable);const uint64_t key=Hasher().add(u64(table_serial)).add(u64(m.t_kind)).add(u64(m.t_only)).add(u64(m.t_hidden?m.t_kind==TkPlaces?m.t_sel_serial+1ull:edit::dirty+1ull:0ull)).add(query).h;
        if(key==table_rows_key)return;
        table_rows_key=key;table_rows.clear();const ksearch::Query q=ksearch::prepare(query);
        for(unsigned id:table_order) {
            if(m.t_only && !thing_edited[id])continue;
            if(m.t_kind==TkTactics && !tactic_passes(id))continue;
            if(m.t_kind==TkPlaces && !place_passes(w,id))continue;
            if(m.t_kind==TkItems && m.t_hidden && !item_area(w,id))continue;
            if(!q.empty) {std::wstring all;for(const TableCol &c:thing_cols())if(m.t_kind==TkPlaces?c.code>=2 && c.code<=4:c.code!=ThPic && c.code!=ThEdited && c.code!=ThNumber)all+=(all.empty()?L"":L" ")+thing_word(w,id,c.code);if(ksearch::score(q,all,id)<0)continue;}
            table_rows.push_back(id);
        }
        return;
    }
    if(kind) {kind=0;table_order.clear();}
    if(world!=reinterpret_cast<uintptr_t>(w.root) || epoch!=people_epoch || table_order.empty()) {
        world=reinterpret_cast<uintptr_t>(w.root);epoch=people_epoch;table_order.clear();sedit::each_person(w,[&](unsigned n,uint8_t *) {table_order.push_back(n);});
        std::sort(table_order.begin(),table_order.end());++table_serial;m.t_sort=~0u;
    }
    const std::wstring query=query_of(LTable);
    Hasher k;k.add(u64(table_serial)).add(u64(m.pfilter)).add(u64(static_cast<uint32_t>(m.pforce))).add(u64(m.t_trait)).add(u64(m.t_base)).add(u64(m.t_only)).add(query).add(u64(m.filter_or)).add(u64(static_cast<uint32_t>(m.compat_base))).add(u64(static_cast<uint32_t>(m.compat_range)));
    for(unsigned i=0;i<5;++i)k.add(u64(m.stat_on[i])).add(u64(static_cast<uint32_t>(m.stat_lo[i]))).add(u64(static_cast<uint32_t>(m.stat_hi[i])));
    if(k.h==table_rows_key)return;
    table_rows_key=k.h;table_rows.clear();
    std::vector<uint8_t> holder;if(m.t_trait) {holder.assign(sedit::MaxPersonNumber+1,static_cast<uint8_t>(0));for(unsigned n:sedit::trait_holders(w,m.t_trait))holder[n]=1;}
    const ksearch::Query q=ksearch::prepare(query);
    for(unsigned n:table_order) {
        uint8_t *p=sedit::person_num(w,n);if(!p)continue;
        if(m.t_only) {if(table_on(n))table_rows.push_back(n);continue;}
        if(!status_pass(sedit::field<uint8_t>(p,sedit::off::PersonStatus),m.pfilter))continue;
        if(m.pforce>=0 && (m.pfilter==3?shown_force(w,p):sedit::person_force_of(w,p))!=static_cast<unsigned>(m.pforce))continue;   // 포로: by the force they were taken from
        if(m.t_base && place_of(w,p)!=m.t_base)continue;
        if((!holder.empty() && !holder[n]) || !filter_pass(p))continue;
        if(!q.empty && ksearch::score(q,person_name_of(p),n)<0)continue;
        table_rows.push_back(n);
    }
}
static int table_row_of(unsigned n) {for(size_t i=0;i<table_rows.size();++i)if(table_rows[i]==n)return static_cast<int>(i);return -1;}
// ---- drawing
static void fit_text(double x,double y,double w,double h,std::wstring t,unsigned face,uint32_t c,UINT align) {   // steps down a face, then cuts: a table cell never grows
    using namespace gfx;
    const int room=X(w)-2;
    while(text_width(t,face)>room && smaller[face]<FaceCount && face!=FTiny)face=smaller[face];
    if(text_width(t,face)>room) {while(t.size()>1 && text_width(t+L"…",face)>room)t.pop_back();t+=L"…";}
    text(x,y,w,h,t,face,c,align);
}
static void table_row(const sedit::World &w,const std::vector<TableCol> &cols,unsigned n,double y,bool odd) {
    using namespace gfx;
    uint8_t *p=sedit::person_num(w,n);const bool on=table_on(n);
    fill(2,y,TableW-18,TableRow,on?tone::RowSel:odd?tone::Field:tone::Paper);
    if(!p)return;
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);const bool dim=!st || st>=sedit::StCaptive;
    for(const TableCol &c:cols) {
        const unsigned arg=(n<<8)|c.code;const bool number=table_number(c.code),editing=m.t_cell==arg+1 && m.text_field==TfNum;
        const bool hv=hovering(number?HNumCell:HCell,arg);
        if(c.code==CeCheck) {
            frame(c.x+8,y+8,16,16,hv?tone::Gold:tone::GoldDim);if(on)fill(c.x+11,y+11,10,10,tone::AccentHi);
            hot(c.x,y,c.w,TableRow,HCell,arg);continue;
        }
        if(c.code==CeName) {
            draw_face(p,c.x+2,y+1,TableRow-2,tone::GoldDim);
            fit_text(c.x+38,y,c.w-42,TableRow,person_name_of(p),FBody,on?tone::AccentHi:hv?tone::Title:dim?tone::Muted:tone::Text,DT_LEFT);
            hot(c.x,y,c.w,TableRow,HCell,arg);continue;
        }
        const std::wstring t=table_word(w,n,p,c.code);const bool live=c.code!=CeSum && (c.code<CeField || sedit::person_field_allowed(w,n,c.code-CeField));
        if(editing) {
            fill(c.x,y+1,c.w,TableRow-2,tone::Field);frame(c.x,y+1,c.w,TableRow-2,tone::AccentHi,2);
            fit_text(c.x+4,y,c.w-8,TableRow,(m.text.empty()?t:m.text)+L"|",FNum,m.text.empty()?tone::Off:tone::Text,DT_CENTER);
            continue;
        }
        if(hv && live)frame(c.x+1,y+2,c.w-2,TableRow-4,tone::Gold);
        uint32_t ink=t==L"—"?tone::Off:dim?tone::Muted:tone::Text;
        if(c.code>=CeField && c.code<CeField+5 && !dim)ink=stat_tone(p[0xEC+c.code-CeField]);
        fit_text(c.x+4,y,c.w-8,TableRow,t,number || c.code==CeSum?FBody:FSmall,ink,number || c.code==CeSum?DT_CENTER:DT_LEFT);
        if(live)hot(c.x,y,c.w,TableRow,number?HNumCell:HCell,arg);
    }
    fill(2,y+TableRow-1,TableW-18,1,tone::Row);
}
static void thing_row(const sedit::World &w,const std::vector<TableCol> &cols,unsigned id,double y,bool odd) {
    using namespace gfx;
    const bool on=thing_chosen()==id;fill(2,y,TableW-18,TableRow,on?tone::RowSel:odd?tone::Field:tone::Paper);
    for(const TableCol &c:cols) {
        const unsigned arg=(id<<8)|c.code;const bool hv=hovering(HCell,arg);
        if(c.code==ThPic) {if(m.t_kind==TkTactics) {if(const unsigned cut=cut_shown(id))draw_picture(cut,L"",c.x+6,y+1,TableRow-2,tone::GoldDim);}else if(uint8_t *t=sedit::treasure_at(w,id))draw_item(t,c.x+6,y+1,TableRow-2,tone::GoldDim);hot(c.x,y,c.w,TableRow,HCell,arg);continue;}
        const std::wstring word=thing_word(w,id,c.code);const bool middle=c.code==ThValue || c.code==ThWorth || c.code==ThHeld || c.code==ThNumber;
        if(hv)frame(c.x+1,y+2,c.w-2,TableRow-4,tone::Gold);
        fit_text(c.x+4,y,c.w-8,TableRow,word,c.code==ThName?FBody:FSmall,c.code==ThName?(on?tone::AccentHi:hv?tone::Title:tone::Text):c.code==ThEdited?tone::AccentHi:word==L"—"?tone::Off:tone::Text,middle?DT_CENTER:DT_LEFT);
        hot(c.x,y,c.w,TableRow,HCell,arg);
    }
    fill(2,y+TableRow-1,TableW-18,1,tone::Row);
}
static void table_toolbar(const sedit::World &w) {
    using namespace gfx;
    fill(0,0,TableW,TableTool,tone::Paper);
    static const unsigned order[TkCount]={TkOfficers,TkPlaces,TkTraits,TkTactics,TkItems,TkScenic,TkBooks};
    static const wchar_t *const says[TkCount]={L"무장을 고르고 칸을 누르면 바로 고칩니다. 여러 명을 고르면 모두 함께 바뀝니다.",L"개성 하나를 고치면 그 개성을 가진 무장 모두가 바뀝니다.",L"명품을 누르면 옆 패널에서 고칩니다. 주인을 누르면 줄 무장이나 숨길 땅을 고릅니다.",
        L"전법 하나를 고치면 그 전법을 배운 무장 모두가 바뀝니다. 그림을 누르면 컷인을 바꿉니다.",L"탐색으로 찾는 명승지입니다. 있는 땅을 누르면 옮기고, 시작할 때를 누르면 바뀝니다.",L"탐색으로 찾는 전법서입니다. 숨긴 땅을 누르면 다른 땅을 고릅니다.",L"이름과 숫자를 누르면 그 자리에서 고칩니다. 여러 줄을 고르면 모두 함께 바뀝니다."};
    for(unsigned k=0;k<TkCount;++k)button(10+k*102.0,8,98,32,table_kind_names[order[k]],HAct,ActKindOfficers+order[k],true,m.t_kind==order[k],SPlain,FSmall);
    text(734,8,646,32,says[m.t_kind],FSmall,tone::Muted);
    fill(8,TableKinds+3,TableW-16,1,tone::GoldDim);oy=TableKinds;
    if(m.t_kind==TkPlaces) {places_toolbar(w);oy=0;return;}
    if(m.t_kind) {
        search_box(LTable,10,9,346);
        button(364,8,150,32,L"고친 것만 보기",HAct,ActTableOnly,true,m.t_only,SPlain,FSmall);
        {const Why why(L"빈 자리가 없습니다.");
         if(m.t_kind==TkTraits)button(522,8,150,32,L"새 개성",HAct,ActNewTrait,free_trait_id(w)!=0,false,SPlain,FSmall);
         else if(m.t_kind==TkTactics) {   // traits1227-9: tactic_filter in one line
             button(522,8,150,32,L"새 전법",HAct,ActNewTactic,sedit::free_tactic(w)!=0,false,SPlain,FSmall);static const wchar_t *const words[3]={L"모든 전법",L"원작 전법",L"만든 전법"};
             for(unsigned k=0;k<3;++k)button(680+k*112.0,8,104,32,words[k],HAct,ActTacticsAll+k,true,m.tactic_kind==k,SPlain,FSmall);
             text(1024,8,360,32,L"새 전법 자리 "+std::to_wstring(sedit::tactic_places_left(w))+L"곳 남음",FSmall,tone::Muted);
         }
         else if(m.t_kind==TkItems) {button(522,8,150,32,L"새 명품",HAct,ActTreasureNew,sedit::free_treasure_slot(w)!=0,false,SPlain,FSmall);button(680,8,216,32,L"탐색으로 찾는 것만 보기",HAct,ActTableHidden,true,m.t_hidden,SPlain,FSmall);}}
        oy=0;return;
    }
    static const wchar_t *const views[4]={L"능력·신분",L"개성",L"전법",L"성향"};
    for(unsigned k=0;k<4;++k)button(10+k*88.0,8,84,32,views[k],HTView,k,true,m.t_view==k,SPlain,FSmall);
    search_box(LTable,366,9,244);
    for(unsigned k=0;k<6;++k)button(618+k*62.0,8,58,32,filter_names[k],HStatus,k,true,m.pfilter==k && !m.t_only,SPlain,FSmall);
    button(994,8,28,32,L"◀",HForceStep,0);fill(1024,8,150,32,tone::Field);fit_text(1028,8,142,32,force_filter_name(w,m.pforce),FSmall,m.pforce>=0?tone::AccentHi:tone::Text,DT_CENTER);button(1176,8,28,32,L"▶",HForceStep,1);
    {const Why why(L"먼저 표에서 무장을 고르세요.");button(1212,8,174,32,L"고른 무장만 보기",HAct,ActTableOnly,m.t_count || m.t_only,m.t_only,SPlain,FSmall);}
    oy=0;
}
static void table_heads(const std::vector<TableCol> &cols) {
    using namespace gfx;
    fill(2,TableTool,TableW-4,TableHead,tone::Row);fill(2,TableTool+TableHead-1,TableW-4,1,tone::GoldDim);
    bool all=!table_rows.empty();for(unsigned n:table_rows)if(!table_on(n)) {all=false;break;}
    for(const TableCol &c:cols) {
        if((!m.t_kind || m.t_kind==TkPlaces) && c.code==CeCheck) {
            frame(c.x+8,TableTool+7,16,16,hovering(HAct,ActTableAll)?tone::Gold:tone::GoldDim);if(all)fill(c.x+11,TableTool+10,10,10,tone::AccentHi);
            hot(c.x,TableTool,c.w,TableHead,HAct,ActTableAll);continue;
        }
        const bool on=m.t_sort==c.code,hv=hovering(HTSort,c.code);
        if(hv)fill(c.x,TableTool+1,c.w,TableHead-3,tone::RowSel);
        fill(c.x,TableTool+6,1,TableHead-12,tone::GoldDim);
        fit_text(c.x+4,TableTool,c.w-8,TableHead,c.name+(on?m.t_desc?L" ▼":L" ▲":L""),FSmall,on?tone::AccentHi:hv?tone::Title:tone::Muted,(m.t_kind?thing_number(c.code):table_number(c.code) || c.code==CeSum)?DT_CENTER:DT_LEFT);
        hot(c.x,TableTool,c.w,TableHead,HTSort,c.code);
    }
}
static void table_foot(double y) {
    using namespace gfx;
    fill(0,y,TableW,TableFoot,tone::Paper);fill(8,y,TableW-16,1,tone::GoldDim);
    if(m.t_kind==TkPlaces) {places_foot(y);return;}
    if(m.t_kind) {text(14,y+4,600,34,table_kind_names[m.t_kind]+(L" "+std::to_wstring(table_rows.size())+L"개"),FBody,tone::Text);text(600,y+4,782,34,L"제목 = 정렬  ·  누르면 옆 패널에서 고치기  ·  ↑ ↓ = 다음 것",FSmall,tone::Muted,DT_RIGHT);return;}
    text(14,y+4,330,34,L"무장 "+std::to_wstring(table_rows.size())+L"명  ·  고른 무장 "+std::to_wstring(m.t_count)+L"명",FBody,m.t_count?tone::AccentHi:tone::Text);
    {const Why why(L"보이는 무장이 없습니다.");button(350,y+6,126,30,L"보이는 무장 모두",HAct,ActTableAll,!table_rows.empty(),false,SPlain,FSmall);}
    {const Why why(L"고른 무장이 없습니다.");button(484,y+6,104,30,L"고르기 풀기",HAct,ActTableNone,m.t_count!=0,false,SPlain,FSmall);}
    text(600,y+4,782,34,L"제목 = 정렬  ·  이름을 끌기 = 여러 명  ·  Shift = 여기까지  ·  Ctrl = 하나씩 더  ·  +5 / −5 = 더하기 / 빼기  ·  Enter = 아래 칸",FSmall,tone::Muted,DT_RIGHT);
}
static void table_surface(const sedit::World &w,int bw,int bh,const std::wstring &comp) {
    static Canvas canvas;static std::vector<uint64_t> keys;static std::vector<std::vector<HotRect>> spots;static double drawn_s;static int drawn_h;
    if(ui_mode()!=ModeTable || session::blocked) {hide_surface(SurfTable);keys.clear();bars[LTable].on=false;return;}
    using namespace gfx;
    table_build(w);
    const double high=static_cast<double>(bh)/s-TableTop-126;const unsigned rows=static_cast<unsigned>(std::max(1.0,(high-TableTool-TableHead-TableFoot-4)/TableRow));const double foot=TableTool+TableHead+rows*TableRow+2,all=foot+TableFoot;
    const int x=panel_right?X(16):bw-X(16+TableW),y=X(TableTop),count=static_cast<int>(table_rows.size());
    table_visible=rows;int &top=scroll[LTable];
    if(reveal[LTable]!=NoReveal) {const int i=table_row_of(static_cast<unsigned>(reveal[LTable]));if(i>=0) {if(i<top)top=i;else if(i>=top+static_cast<int>(rows))top=i-static_cast<int>(rows)+1;}reveal[LTable]=NoReveal;}
    top=std::max(0,std::min(top,count-static_cast<int>(rows)));
    const uint64_t hover=hover_on(static_cast<LONG>(SurfTable));const unsigned hid=static_cast<unsigned>(hover>>32),harg=static_cast<unsigned>(hover);
    const std::vector<TableCol> cols=table_cols();
    const bool naming=editing_field(TfSearch,LTable);const std::wstring comp_was=comp_now;
    const uint64_t common=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(m.t_view)).add(u64(people_epoch)).add(u64(m.t_kind)).h;
    std::vector<uint64_t> want;
    {Hasher k;k.add(u64(m.t_kind)).add(u64(m.t_hidden)).add(u64(m.t_show)).add(u64(m.t_kind==TkPlaces?(m.t_count>1?1ull+edit::dirty+m.t_sel_serial*65536ull:0ull)^(table_rows_key<<1):0ull)).add(u64(m.t_view)).add(u64(m.pfilter)).add(u64(static_cast<uint32_t>(m.pforce))).add(u64(m.t_only)).add(u64(m.t_count!=0)).add(search[LTable]).add(u64(naming)).add(u64(edit::undo.size())).add(u64(m.t_kind?edit::dirty:0)).add(u64(m.tactic_kind));   // traits1227-9: which tactics are shown, how many places are left
     if(naming)k.add(m.text).add(u64(m.caret)).add(comp);
     k.add(hid==HTView || hid==HStatus || hid==HForceStep || hid==HName || hid==HClear || (hid==HAct && (harg==ActTableOnly || (harg>=ActKindOfficers && harg<=ActKindPlaces) || harg==ActPlacesFull || harg==ActPlacesCaps || harg==ActNewTrait || harg==ActNewTactic || (harg>=ActTacticsAll && harg<=ActTacticsMade) || harg==ActTableHidden || harg==ActTreasureNew))?hover:0);want.push_back(k.h);}
    want.push_back(Hasher().add(u64(m.t_kind)).add(u64(m.t_view)).add(u64(m.t_sort)).add(u64(m.t_desc)).add(u64(m.t_count)).add(table_rows_key).add(u64(m.t_sel_serial)).add(hid==HTSort || (hid==HAct && harg==ActTableAll)?hover:0).h);
    want.push_back(Hasher().add(u64(m.t_kind)).add(u64(m.t_count)).add(u64(table_rows.size())).add(hid==HAct?hover:0).h);
    want.push_back(Hasher().add(u64(static_cast<uint32_t>(top))).add(u64(table_rows.size())).add(u64(rows)).h);
    for(unsigned i=0;i<rows;++i) {
        const size_t at=static_cast<size_t>(top)+i;const unsigned n=at<table_rows.size()?table_rows[at]:0u;
        Hasher k;k.add(common).add(u64(n)).add(u64(at&1u)).add(u64(m.t_kind && m.t_kind!=TkPlaces?thing_chosen()==n:table_on(n)));
        if(n && m.t_kind==TkPlaces) {
            if((hid==HCell || hid==HNumCell) && harg>>8==n)k.add(hover);
            if(m.t_cell && (m.t_cell-1)>>8==n && m.text_field==TfNum)k.add(u64(m.t_cell)).add(m.text);
            if(m.text_field==TfPlace && m.text_about==about_of(AbArea,n))k.add(m.text).add(u64(m.caret)).add(comp).add(hid==HName?hover:0);
        } else if(n && m.t_kind) {
            uint8_t *t=m.t_kind==TkItems?sedit::treasure_at(w,n):nullptr;if(t)k.add(u64(faces_read::get(item_face(t))!=nullptr));
            if(m.t_kind==TkTactics)if(const unsigned cut=cut_shown(n))k.add(u64(cut)).add(u64(faces_read::get(cut)!=nullptr));
            if(hid==HCell && harg>>8==n)k.add(hover);
        } else if(n) {
            uint8_t *p=sedit::person_num(w,n);if(p)k.add(u64(faces_read::get(face_of(p))!=nullptr));
            if((hid==HCell || hid==HNumCell) && harg>>8==n)k.add(hover);
            if(m.t_cell && (m.t_cell-1)>>8==n && m.text_field==TfNum)k.add(u64(m.t_cell)).add(m.text);
        }
        want.push_back(k.h);
    }
    const bool fresh_all=keys.size()!=want.size() || drawn_s!=s || drawn_h!=bh || !surfaces[SurfTable].rev;
    if(fresh_all) {keys.assign(want.size(),0);spots.assign(want.size(),{});for(uint64_t &k:keys)k=~want[static_cast<size_t>(&k-keys.data())];drawn_s=s;drawn_h=bh;}
    bars[LTable]=Bar{0,0,0,count,static_cast<int>(rows),count>static_cast<int>(rows)};
    const double bar_y=TableTool+TableHead+4,bar_h=rows*TableRow-6,thumb=std::max(28.0,bar_h*rows/std::max(1,count));
    bars[LTable].ty=bar_y;bars[LTable].th=bar_h;bars[LTable].thumb=thumb;
    if(keys==want && surfaces[SurfTable].x==x)return;
    on_canvas(canvas,TableW,all,hover,[&] {
        comp_now=comp;
        static int drawn_top;const int by=top-drawn_top;drawn_top=top;const double step=by*TableRow*s;const int px=static_cast<int>(std::lround(step));
        if(!fresh_all && by && std::abs(by)<static_cast<int>(rows) && std::fabs(step-px)<0.01) {   // scrolled: the rows that stay are moved, only the new ones are drawn
            const int y0=Y(TableTool+TableHead),y1=Y(TableTool+TableHead+rows*TableRow),high_px=y1-y0-std::abs(px),n=static_cast<int>(rows)-std::abs(by);
            GdiFlush();memmove(bits+static_cast<size_t>(width)*static_cast<size_t>(px>0?y0:y0-px),bits+static_cast<size_t>(width)*static_cast<size_t>(px>0?y0+px:y0),static_cast<size_t>(width)*static_cast<size_t>(high_px)*4);
            std::vector<uint64_t> k(rows,0);std::vector<std::vector<HotRect>> h(rows);
            for(int i=0;i<n;++i) {const size_t to=static_cast<size_t>(by>0?i:i-by),from=static_cast<size_t>(by>0?i+by:i);k[to]=keys[4+from];h[to].swap(spots[4+from]);for(HotRect &r:h[to]) {r.y0-=px;r.y1-=px;}}
            for(unsigned i=0;i<rows;++i) {keys[4+i]=k[i]?k[i]:~want[4+i];spots[4+i].swap(h[i]);}
        }
        const auto band=[&](size_t i,const auto &draw) {if(keys[i]==want[i])return;fresh.clear();draw();spots[i].swap(fresh);keys[i]=want[i];};
        for(unsigned i=0;i<rows;++i)band(4+i,[&] {
            const size_t at=static_cast<size_t>(top)+i;const double ry=TableTool+TableHead+i*TableRow;
            if(at<table_rows.size() && m.t_kind==TkPlaces)place_row(w,cols,table_rows[at],ry,(at&1u)!=0);
            else if(at<table_rows.size() && m.t_kind)thing_row(w,cols,table_rows[at],ry,(at&1u)!=0);
            else if(at<table_rows.size())table_row(w,cols,table_rows[at],ry,(at&1u)!=0);else {
                fill(2,ry,TableW-18,TableRow,tone::Paper);
                if(!i)text(20,ry,900,TableRow,m.t_kind?L"맞는 것이 없습니다. 찾기 칸을 비우거나 위쪽 단추로 거른 것을 푸세요.":m.t_only?L"고른 무장이 없습니다.":L"맞는 무장이 없습니다. 위쪽 거르기를 바꾸거나 「전체」를 누르세요.",FBody,tone::Muted);
            }
        });
        band(0,[&] {table_toolbar(w);});
        band(1,[&] {table_heads(cols);});
        band(2,[&] {table_foot(foot);});
        band(3,[&] {
            const double bx=TableW-13;fill(bx-3,bar_y-4,14,bar_h+6,tone::Paper);
            if(count<=static_cast<int>(rows))return;
            fill(bx,bar_y,7,bar_h,tone::Strip);fill(bx,bar_y+(bar_h-thumb)*top/std::max(1,count-static_cast<int>(rows)),7,thumb,tone::Gold);hot(bx-6,bar_y,18,bar_h,HBar,LTable);
        });
        frame(0,0,TableW,all,tone::Gold,2);
        fresh.clear();hot(0,TableTool,TableW-18,foot-TableTool,HList,LTable);
        for(const auto &v:spots)fresh.insert(fresh.end(),v.begin(),v.end());
    },[&](const uint32_t *px,int wide,int high_px) {
        AcquireSRWLockExclusive(&lock);
        Surface &f=surfaces[SurfTable];const size_t n=static_cast<size_t>(wide)*static_cast<size_t>(high_px);f.px.resize(n);for(size_t i=0;i<n;++i)f.px[i]=px[i]|(255u<<24);
        f.x=x;f.y=y;f.w=wide;f.h=high_px;f.hots.swap(fresh);f.rev=++surface_serial;if(!f.rev)f.rev=++surface_serial;
        ReleaseSRWLockExclusive(&lock);
    },fresh_all);
    comp_now=comp_was;
}
// ---- changes (all chosen officers)
static void table_say(const std::wstring &what,unsigned done,unsigned chosen) {
    if(!done)session::say(chosen>1?L"바뀐 무장이 없습니다. 이미 같은 값이거나 바꿀 수 없는 신분입니다.":L"바뀐 것이 없습니다. 이미 같은 값이거나 바꿀 수 없는 신분입니다.");
    else session::say(what+(chosen>1?L" 무장 "+std::to_wstring(done)+L"명이 바뀌었습니다.":L" 바꿨습니다."));
}
template<class F> static unsigned table_change(F value_of) {   // value_of(person, record, out ops)
    const sedit::World w=game_world();std::vector<sedit::Op> ops;
    for(unsigned n:table_chosen())if(uint8_t *p=sedit::person_num(w,n))value_of(n,p,ops);
    const unsigned done=live_people_fields(ops);
    editor_log("scenario_editor_people_many",m.t_count|(done<<16),ops.empty()?0u:ops[0].b|(ops[0].c<<8));
    return done;
}
static uint32_t table_raw(const sedit::PersonField &f,long long seen) {   // within the field's own range
    const long long v=seen+sedit::person_field_bias(f);
    return static_cast<uint32_t>(std::max<long long>(f.min,std::min<long long>(sedit::person_field_max(f),v)));
}
static void table_numbers(unsigned field,int how,long long v) {   // how 0 = to v, 1 = + v, -1 = - v; field TableAll = the five abilities
    std::wstring name=field==TableAll?std::wstring(L"다섯 능력"):std::wstring(sedit::person_field(field)->label);
    const unsigned done=table_change([&](unsigned n,uint8_t *p,std::vector<sedit::Op> &ops) {
        for(unsigned f=field==TableAll?0u:field;f<=(field==TableAll?4u:field);++f) {
            const sedit::PersonField *k=sedit::person_field(f);
            ops.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,n,f,table_raw(*k,how?table_value(p,f)+how*v:v)});
        }
    });
    table_say(how?L"「"+name+L"」 "+(how>0?L"+":L"−")+std::to_wstring(v)+L":":L"「"+name+L"」 "+std::to_wstring(v)+L":",done,m.t_count);
    if(!how && (field==TableAll || field<sedit::FieldLoyalty))stat_cap_said(v);
}
static void table_slot(const sedit::World &w,unsigned field,unsigned value) {   // the same slot of every chosen officer
    const bool trait=field>=sedit::FieldTrait && field<sedit::FieldTrait+sedit::TraitSlots,tactic=field>=sedit::FieldTactic && field<sedit::FieldTactic+sedit::TacticSlots;
    const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots;unsigned had=0;
    const unsigned done=table_change([&](unsigned n,uint8_t *p,std::vector<sedit::Op> &ops) {
        if(value && (trait || tactic))for(unsigned k=0;k<slots;++k)if(static_cast<unsigned>(table_value(p,first+k))==value) {++had;return;}   // never twice (226DB0)
        ops.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,n,field,value});
    });
    std::wstring t=field==sedit::FieldPost?table_name(w,sedit::PostTable,value,sedit::MaxPost):field==sedit::FieldPrinciple?std::wstring(sedit::names::principle(value)?sedit::names::principle(value):L""):field==sedit::FieldPolicy?(value?sedit::names::policy_name(w,value):std::wstring()):slot_name(w,field,value);
    table_say(L"「"+std::wstring(sedit::person_field(field)->label)+L"」 "+(t.empty()?std::wstring(L"없음"):t)+L":",done,m.t_count);
    if(had)session::say(session::message+L" 이미 가진 무장 "+std::to_wstring(had)+L"명은 그대로입니다.");
}
static void table_give(const sedit::World &w,bool tactic,bool take,unsigned value) {   // 넣기 = the first empty slot (who has it is passed over), 빼기 = every slot with it
    const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots;unsigned full=0;
    const unsigned done=table_change([&](unsigned n,uint8_t *p,std::vector<sedit::Op> &ops) {
        unsigned empty=~0u;bool has=false;
        for(unsigned k=0;k<slots;++k) {
            const unsigned v=static_cast<unsigned>(table_value(p,first+k));has=has || v==value;if(!v && empty==~0u)empty=first+k;
            if(take && v==value)ops.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,n,first+k,0});
        }
        if(take || has)return;
        if(empty==~0u)++full;else ops.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,n,empty,value});
    });
    table_say(L"「"+slot_name(w,first,value)+(take?L"」 빼기:":L"」 넣기:"),done,m.t_count);
    if(full)session::say(session::message+L" 빈 칸이 없는 무장 "+std::to_wstring(full)+L"명은 그대로입니다.");
}
static void table_empty(bool tactic) {
    const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots;
    const unsigned done=table_change([&](unsigned n,uint8_t *,std::vector<sedit::Op> &ops) {for(unsigned k=0;k<slots;++k)ops.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,n,first+k,0});});
    table_say(tactic?L"전법 모두 비우기:":L"개성 모두 비우기:",done,m.t_count);
}
static void table_status(bool kill) {
    const sedit::World w=game_world();std::vector<sedit::Op> ops;
    for(unsigned n:table_chosen())if(sedit::person_movable(w,n)) {
        if(!kill && sedit::field<uint8_t>(sedit::person_num(w,n),sedit::off::PersonStatus)==sedit::StFree)continue;
        ops.push_back(sedit::Op{kill?sedit::OpKind::PersonKill:sedit::OpKind::PersonFree,n,0,0});
    }
    unsigned done=0;
    if(!ops.empty()) {if(live_structure_ops(ops))done=static_cast<unsigned>(ops.size());else for(const sedit::Op &o:ops)done+=live_structure(o);}
    table_say(kill?L"사망 처리:":L"재야로:",done,m.t_count);
}
static void table_capture(unsigned from) {   // baseid-91: each where he is
    const sedit::World w=game_world();std::vector<sedit::Op> ops;
    for(unsigned n:table_chosen())if(sedit::person_movable(w,n)) {const unsigned at=held_base(w,sedit::person_num(w,n)),by=at?sedit::base_force(w,at):0u;if(by && by!=from)ops.push_back(sedit::Op{sedit::OpKind::PersonCapture,n,from,at});}
    unsigned done=0;
    if(!ops.empty()) {if(live_structure_ops(ops))done=static_cast<unsigned>(ops.size());else for(const sedit::Op &o:ops)done+=live_structure(o);}
    table_say((L"「"+force_name(w,from)+L"」의 포로로:").c_str(),done,m.t_count);
}
// ---- cells
static void table_pick(unsigned what) {m.t_field=m.t_field==what?0u:what;m.t_filters=what==PkFilterTrait;scroll[LCellPick]=0;search[LCellPick].clear();}
static void table_select(int row,bool shift,bool ctrl,bool check) {
    if(row<0 || row>=static_cast<int>(table_rows.size()))return;
    const unsigned n=table_rows[static_cast<size_t>(row)];
    if(shift) {
        const int a=m.t_anchor?table_row_of(m.t_anchor):row,from=a<0?row:a;
        for(int i=std::min(from,row);i<=std::max(from,row);++i)table_mark(table_rows[static_cast<size_t>(i)],true);
    } else if(ctrl || check) {table_mark(n,!table_on(n));m.t_anchor=n;}
    else {table_clear();table_mark(n,true);m.t_anchor=n;}
    ++m.t_sel_serial;table_settle();
}
static bool table_edit(unsigned n,unsigned code) {   // typing starts in the cell
    const sedit::World w=game_world();uint8_t *p=sedit::person_num(w,n);
    if(!p || !table_number(code) || !sedit::person_field_allowed(w,n,code-CeField))return false;
    const sedit::PersonField *f=sedit::person_field(code-CeField);const long long bias=sedit::person_field_bias(*f);
    m.num_arg=TableNum;m.num_about=about_of(AbPerson,n);num_meta[num_key(m.num_about,TableNum)]=NumMeta{table_value(p,code-CeField),static_cast<long long>(f->min)-bias,static_cast<long long>(sedit::person_field_max(*f))-bias};
    start_text(TfNum,0,m.num_about);if(m.text_field!=TfNum)return false;
    m.t_cell=((n<<8)|code)+1;reveal[LTable]=static_cast<int>(n);return true;
}
static void table_typed(unsigned cell,const std::wstring &t) {   // what was typed in the cell, for every chosen officer
    if(places_on()) {place_cell_typed(cell,t);return;}
    const unsigned f=((cell-1)&255u)-CeField;std::wstring digits;bool plus=false,minus=false;
    for(wchar_t c:t) {if(c>=L'0' && c<=L'9')digits+=c;else if(digits.empty() && c==L'+')plus=true;else if(digits.empty() && c==L'-')minus=true;}
    if(digits.empty() || digits.size()>6)return;
    const long long v=std::stoll(digits);const bool below=f>=sedit::FieldInner && f<sedit::FieldInner+sedit::InnerFields;   // −5 is a value there
    if(plus)table_numbers(f,1,v);else if(minus && !below)table_numbers(f,-1,v);else table_numbers(f,0,minus?-v:v);
}
static void thing_step(int by);
static void table_move(int dx,int dy) {   // Enter, Tab, up, down: what was typed goes in and typing goes on in the next cell
    if(places_on()) {places_move(dx,dy);return;}
    if(ui_mode()==ModeForm) {if(dy && !m.text_field)form_step(dy);return;}   // edui1228
    if(m.t_kind && ui_mode()==ModeTable) {if(dy) {if(m.text_field)end_text(true);drop_focus();thing_step(dy);}return;}
    const unsigned cell=m.t_cell;if(!cell)return;
    end_text(true);
    const unsigned n=(cell-1)>>8,code=(cell-1)&255u;int row=table_row_of(n);
    const std::vector<TableCol> cols=table_cols();size_t c=0;while(c<cols.size() && cols[c].code!=code)++c;
    bool on=false;
    if(row>=0 && c<cols.size() && m.t_count==1)for(unsigned tries=0;tries<64 && !on;++tries) {
        if(dx) {do {c=dx>0?(c+1)%cols.size():(c+cols.size()-1)%cols.size();if((dx>0 && !c) || (dx<0 && c+1==cols.size()))row+=dx;}while(!table_number(cols[c].code));}
        else row+=dy;
        if(row<0 || row>=static_cast<int>(table_rows.size()))break;
        const unsigned to=table_rows[static_cast<size_t>(row)];
        if(to!=n)table_select(row,false,false,false);
        on=table_edit(to,cols[c].code);
    }
    if(on)InterlockedExchange(&text_focus,1);else drop_focus();
}
static void thing_choose(unsigned id) {
    m.copy_pick=0;m.give=m.give_full=0;m.trait_pick_field=m.tactic_pick_field=-1;m.look_pick=false;m.look_part=0;m.treasure_give=m.treasure_trait=false;m.land=m.put_here=0;
    if(m.t_kind==TkScenic || m.t_kind==TkBooks) {m.search=m.t_kind==TkScenic?SkScenic:SkBook;m.hide_all=false;m.sbook_at=0;}
    thing_chosen()=id;++m.t_sel_serial;
}
static void thing_press(unsigned arg,bool shift) {
    if(m.t_kind==TkPlaces) {place_cell_press(arg,shift);return;}
    const unsigned id=arg>>8,code=arg&255u;const sedit::World w=game_world();if(m.text_field)end_text(true);
    drop_focus();thing_choose(id);
    if(m.t_kind==TkTactics) {if(code==ThPic && sedit::tactic_at(w,id)) {m.look_pick=true;m.look_part=0;}return;}
    if(m.t_kind==TkScenic) {if(code==ThWhere)m.land=SkScenic+1;else if(code==ThStart && sedit::scenic_area(w,id))scenic_start(w,id,!sedit::scenic_found(w,id));return;}
    if(m.t_kind==TkBooks) {if(code>=ThPlace && code<=ThPlaceLast) {m.land=SkBook+1;m.land_at=code-ThPlace;}return;}
    if(m.t_kind!=TkItems)return;
    uint8_t *t=sedit::treasure_at(w,id);const bool fixed=sedit::treasure_fixed(t);
    if(code==ThTrait) {m.treasure_trait=true;reveal[LTreasureTraitPick]=static_cast<int>(posts::read_item(id));}
    else if(code==ThWhere && sedit::treasure_movable(w,id)) {m.treasure_give=true;scroll[LTreasureOwner]=0;}
    else if((code==ThValue || code==ThWorth) && !fixed) {   // typed in the panel's number box
        const unsigned f=code==ThValue?2u:4u;m.num_arg=0x500+f;m.num_about=about_of(AbTreasure,id);num_meta[num_key(m.num_about,m.num_arg)]=NumMeta{static_cast<long long>(sedit::read_treasure_field(t,f)),0,static_cast<long long>(sedit::treasure_field_max(f))};
        start_text(TfNum,0,m.num_about);if(m.text_field==TfNum)InterlockedExchange(&text_focus,1);
    }
}
static void thing_step(int by) {   // the arrow keys
    const int row=table_row_of(thing_chosen());if(table_rows.empty())return;
    const int to=std::max(0,std::min(static_cast<int>(table_rows.size())-1,row<0?0:row+by));thing_choose(table_rows[static_cast<size_t>(to)]);reveal[LTable]=static_cast<int>(thing_chosen());
}
static void table_kind(unsigned kind) {
    if(m.text_field)end_text(true);
    if(kind!=m.t_kind && (kind==TkPlaces || m.t_kind==TkPlaces)) {m.t_on.clear();m.t_count=m.t_anchor=0;m.pforce=-1;m.t_show=0;m.base_detail=m.place_sel=m.owner_target=m.base_tactic=0;m.people_all=m.put_pick=false;m.base_mode=1;close_person();}   // the rows are other things
    drop_focus();m.t_kind=kind;m.t_field=0;m.t_only=m.t_filters=false;m.t_sort=~0u;scroll[LTable]=0;search[LTable].clear();table_rows_key=0;++table_serial;++m.t_sel_serial;
    m.copy_pick=0;m.give=m.give_full=0;m.trait_pick_field=m.tactic_pick_field=-1;m.look_pick=false;m.treasure_give=m.treasure_trait=m.t_hidden=false;m.land=m.put_here=0;m.item_pick=0;if(kind) {thing_chosen()=0;if(kind==TkScenic || kind==TkBooks) {m.search=kind==TkScenic?SkScenic:SkBook;m.hide_all=false;}}
}
static void cell_press(unsigned arg,bool shift) {
    if(m.t_kind) {thing_press(arg,shift);return;}
    const unsigned n=arg>>8,code=arg&255u;const bool ctrl=key_down(VK_CONTROL);
    if(m.text_field)end_text(true);
    const int row=table_row_of(n);if(row<0) {drop_focus();return;}
    if(code<=CeName || shift || ctrl) {
        drop_focus();table_before=m.t_on;if(!ctrl && !shift && code==CeName)table_before.clear();
        table_select(row,shift,ctrl,code==CeCheck);m.t_drag=row+1;table_last=row;m.t_drag_off=!table_on(n);m.t_field=0;return;
    }
    if(!table_on(n))table_select(row,false,false,false);
    m.t_filters=false;
    if(table_number(code)) {m.t_field=0;if(!table_edit(n,code))drop_focus();return;}
    drop_focus();
    if(code==CeForce || code==CeBase)table_pick(PkBase);
    else if(code==CeStatus) {m.t_field=0;session::say(L"패널의 「재야로」·「포로로」·「거점으로 보내기」·「사망 처리」로 신분을 바꿉니다. 한 명이면 「신분·공로」에 있습니다.");}
    else if(code>=CeField)table_pick(code-CeField);
}
static void table_dragging() {   // the mouse went down on a name or a box and moves over other rows
    if(!m.t_drag || ui_mode()!=ModeTable || (m.t_kind && m.t_kind!=TkPlaces))return;
    const uint64_t hover=hover_on(static_cast<LONG>(SurfTable));const unsigned id=static_cast<unsigned>(hover>>32);
    if(id!=HCell && id!=HNumCell)return;
    const int from=static_cast<int>(m.t_drag)-1,row=table_row_of(static_cast<unsigned>(hover)>>8);if(row<0 || row==table_last)return;
    table_last=row;
    std::vector<uint8_t> was=table_before;m.t_on.clear();m.t_count=0;
    for(unsigned n=1;n<was.size();++n)if(was[n])table_mark(n,true);
    for(int i=std::min(from,row);i<=std::max(from,row) && i<static_cast<int>(table_rows.size());++i)table_mark(table_rows[static_cast<size_t>(i)],!m.t_drag_off);
    ++m.t_sel_serial;++rev;table_settle();
}
static void enter_table() {
    const sedit::World w=game_world();
    if(m.tab!=TabBase || m.base_mode==2) {m.tab=m.prev_tab=TabBase;m.base_mode=1;}
    session::message.clear();m.table=true;m.more_on=m.issues_on=false;m.tool=ToolNone;m.owner_target=0;m.put_pick=false;close_person();m.t_field=0;m.t_filters=m.t_only=false;
    if(m.t_kind==TkPlaces) {table_clear();m.t_anchor=0;++m.t_sel_serial;}   // review1228: the chosen rows are areas there, their numbers would choose officers
    m.t_view=m.t_view%4;m.t_kind=0;m.t_show=0;m.t_hidden=false;m.land=0;table_order.clear();++table_serial;(void)w;table_settle();++map_rev;
}
// ---- the panel beside the table
static std::wstring trait_words(const sedit::World &w,unsigned id) {
    uint8_t *t=id?sedit::trait_at(w,id):nullptr;if(!t)return {};
    const sedit::names::TraitView v=sedit::names::trait_view(t,id);const std::wstring bad=sedit::names::trait_problems(v);
    return sedit::names::trait_sentence(v)+(bad.empty()?L"":L"\n"+bad);
}
static std::wstring tactic_words(const sedit::World &w,unsigned id) {
    uint8_t *t=id?sedit::tactic_at(w,id):nullptr;std::wstring s;if(!t)return s;
    for(unsigned col=0;col<2;++col) {
        const unsigned kind=sedit::read_tactic_field(t,col);if(!kind)continue;
        const wchar_t *kn=sedit::names::tactic_kind(kind);
        s+=(s.empty()?L"":L"  /  ")+(kn?std::wstring(kn):L"종류 "+std::to_wstring(kind))+L", "+sedit::names::tactic_range_text(kind,sedit::read_tactic_field(t,2+col))+L", "+sedit::names::tactic_power_text(kind,1,sedit::read_tactic_field(t,sedit::tactic_power_field(1,col)));
    }
    return s;
}
static void words_box(double y,double h,const std::wstring &head,const std::wstring &body) {
    using namespace gfx;
    fill(24,y,432,h,tone::Field);frame(24,y,432,h,tone::GoldDim);
    text(34,y+3,412,24,head,FSmall,tone::Title);
    para(34,y+28,412,h-32,body,para_height(412,body,FSmall)<=h-32?FSmall:FTiny,tone::Text);
}
static void table_picker(const sedit::World &w) {
    using namespace gfx;
    const unsigned k=m.t_field;const bool out=k==PkTraitOut || k==PkTacticOut,tactic=k==PkTacticIn || k==PkTacticOut || (k>=sedit::FieldTactic && k<sedit::FieldTactic+sedit::TacticSlots),
        trait=k==PkTraitIn || k==PkTraitOut || k==PkFilterTrait || (k>=sedit::FieldTrait && k<sedit::FieldTrait+sedit::TraitSlots);
    const sedit::PersonField *f=k<PkBase?sedit::person_field(k):nullptr;
    const std::vector<unsigned> chosen=table_chosen();
    const std::wstring who=chosen.size()==1?L"「"+person_name(w,chosen[0])+L"」":std::to_wstring(chosen.size())+L"명";
    const std::wstring title=k==PkBase?who+L" 보낼 거점":k==PkFrom?who+L" 포로의 원소속 세력":k==PkTraitIn?who+L" 개성 넣기":k==PkTraitOut?who+L" 개성 빼기":k==PkTacticIn?who+L" 전법 넣기":k==PkTacticOut?who+L" 전법 빼기":k==PkFilterTrait?std::wstring(L"이 개성을 가진 무장만"):who+L" "+(f?f->label:L"");
    fit_text(24,108,340,30,title,FHead,tone::Title,DT_LEFT);
    button(376,108,80,30,L"닫기",HAct,ActPickBack,true,false,SPlain,FSmall);
    std::vector<Row> rows;int now=-1;
    if(f && chosen.size()==1)if(uint8_t *p=sedit::person_num(w,chosen[0]))now=static_cast<int>(sedit::read_person_field(p,*f));
    const auto add=[&](unsigned v,const std::wstring &t,const std::wstring &right=L"") {Row r;r.text=t;r.number=v;r.value=static_cast<int>(v);r.order=v;r.right=right;r.selected=static_cast<int>(v)==now;rows.push_back(r);};
    if(k==PkBase) {for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b)) {   // baseid-126: what he becomes there stands in the row
        const unsigned by=sedit::base_force(w,b),jail=m.put_as==1?jail_of(w,b):0u,holder=jail?sedit::base_force(w,jail):0u;
        add(b,base_name(w,b),m.put_as==1?holder?(jail!=b?L"「"+base_name(w,jail)+L"」에서 ":std::wstring())+force_name(w,holder)+L"의 포로":std::wstring(L"주인 없음"):
            (by?force_name(w,by):std::wstring(L"주인 없음"))+(m.put_as==2?L" 땅의 재야":by?L"":L" (재야)"));
        bool can=false;for(unsigned n:chosen)if(uint8_t *p=sedit::person_num(w,n))can=can || !send_refused(w,p,b,m.put_as);
        rows.back().dim=!can;
    }}
    else if(trait || tactic) {
        const unsigned max=tactic?sedit::last_tactic():sedit::last_trait(),first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots;
        std::vector<unsigned> held(max+1,0);
        const auto count=[&](uint8_t *p) {for(unsigned i=0;i<slots;++i) {const unsigned v=static_cast<unsigned>(table_value(p,first+i));if(v && v<=max)++held[v];}};
        if(out)for(unsigned n:chosen) {if(uint8_t *p=sedit::person_num(w,n))count(p);}else sedit::each_person(w,[&](unsigned,uint8_t *p) {count(p);});
        if(f)add(0,L"비우기");
        for(unsigned v=1;v<=max;++v) {
            if((out && !held[v]) || (tactic && !out && !tactic_passes(v)))continue;
            const std::wstring t=table_name(w,tactic?sedit::off::TacticTable:sedit::off::TraitTable,v,max);if(t.empty())continue;
            add(v,t,std::to_wstring(held[v])+L"명");rows.back().dim=!held[v] && k==PkFilterTrait;
        }
    } else if(k==sedit::FieldPost) {
        std::vector<uint8_t> ok(sedit::MaxPost+1,static_cast<uint8_t>(0));std::vector<uint8_t> forces(sedit::MaxForce+1,static_cast<uint8_t>(0));
        for(unsigned n:chosen)if(uint8_t *p=sedit::person_num(w,n)) {const unsigned g=sedit::person_force_of(w,p);if(g<=sedit::MaxForce)forces[g]=1;}
        for(unsigned g=1;g<=sedit::MaxForce;++g)if(forces[g])for(unsigned v=1;v<=sedit::MaxPost;++v)if(sedit::post_offered(w,g,v))ok[v]=1;
        for(unsigned v=1;v<=sedit::MaxPost;++v)if(ok[v]) {const std::wstring t=table_name(w,sedit::PostTable,v,sedit::MaxPost);uint8_t *e=sedit::entry(w,sedit::PostTable,v);if(!t.empty())add(v,t,e?rank_title(w,sedit::field<uint8_t>(e,sedit::PostRankReq))+L" 이상":L"");}
    } else if(k==sedit::FieldPrinciple) {for(unsigned v=0;v<7;++v)if(const wchar_t *t=sedit::names::principle(v))add(v,t);}
    else if(k==sedit::FieldPolicy) {add(0,L"없음");for(unsigned v=1;v<=sedit::MaxPolicy;++v)if(policy_named(w,v))add(v,sedit::names::policy_name(w,v));}
    const bool words=trait || tactic;const double gone=k==PkBase?put_as_height():k==PkFrom?64:0;if(k==PkBase)put_as_row(146);
    if(k==PkFrom)para(24,144,432,62,L"고른 무장은 지금 있는 성의 포로가 됩니다. 재야 무장도 됩니다. 원소속과 성 주인이 같은 무장, 군주, 도독은 빠집니다.",FSmall,tone::Muted);
    if(k==PkFrom)rows=from_rows(w,0,0);
    double top=146+gone;if((trait || tactic) && !out && k!=PkFilterTrait){top=make_rows(w,tactic,now>0?static_cast<unsigned>(now):0u,146);if(tactic)top=tactic_filter(top);}   // map1225-4
    search_box(LCellPick,24,top,432);filter_rows(LCellPick,rows);
    list_box(LCellPick,24,top+36,432,(words?794:926)-(top+36),rows,out?L"고른 무장에게 뺄 것이 없습니다.":L"맞는 항목이 없습니다.");
    if(!words)return;
    unsigned show=now>0?static_cast<unsigned>(now):0u;
    if(static_cast<unsigned>(hover_now>>32)==HRow && (static_cast<unsigned>(hover_now)>>16)==LCellPick) {const size_t i=static_cast<unsigned>(hover_now)&65535u;if(i<row_values[LCellPick].size())show=static_cast<unsigned>(row_values[LCellPick][i]);}
    const std::wstring head=show?slot_name(w,tactic?sedit::FieldTactic:sedit::FieldTrait,show):std::wstring(L"설명"),body=show?tactic?tactic_words(w,show):trait_words(w,show):std::wstring(L"목록에 마우스를 올리면 무슨 효과인지 보입니다.");
    words_box(804,122,head,body.empty()?std::wstring(L"효과가 없습니다."):body);
}
static void cell_picked(unsigned v) {   // a row of the picker
    const sedit::World w=game_world();const unsigned k=m.t_field;
    if(k==PkFilterTrait) {m.t_trait=v;m.t_field=0;m.t_filters=true;scroll[LTable]=0;return;}
    if(k==PkTraitIn || k==PkTraitOut)table_give(w,false,k==PkTraitOut,v);
    else if(k==PkTacticIn || k==PkTacticOut)table_give(w,true,k==PkTacticOut,v);
    else if(k==PkFrom) {table_capture(v);m.t_field=0;}
    else if(k==PkBase) {m.put_sel=table_chosen();put_chosen_officers(w,v,put_as_now());m.put_sel.clear();m.put_pick=false;}
    else if(k<PkBase) {table_slot(w,k,v);m.t_field=0;}   // one slot = one choice; 넣기·빼기 and 보내기 stay open for the next one
}
static void table_filters(const sedit::World &w) {
    using namespace gfx;
    if(!m.t_count)para(24,108,432,96,L"표에서 무장을 고르세요. 한 명을 고르면 그 무장을, 여러 명을 고르면 모두를 한 번에 고칩니다. 표의 숫자를 누르면 바로 쓸 수 있고, 개성·전법·관직을 누르면 여기에 목록이 나옵니다.",FSmall,tone::Muted);
    else para(24,108,432,96,L"조건을 바꿔도 고른 무장은 그대로 남습니다. 조건을 바꿔 가며 더 고른 뒤 「고치기」를 누르세요.",FSmall,tone::Muted);
    label(24,212,432,L"개성으로 찾기");
    button(24,238,m.t_trait?394.0:432.0,34,m.t_trait?L"「"+slot_name(w,sedit::FieldTrait,m.t_trait)+L"」을 가진 무장":std::wstring(L"개성 고르기"),HAct,ActTableTraitFilter,true,m.t_trait!=0,SPlain,FSmall);
    if(m.t_trait)button(424,238,32,34,L"×",HAct,ActTableTraitOff);
    if(m.t_base) {button(24,280,394,34,L"「"+base_name(w,m.t_base)+L"」에 있는 무장",HAct,ActTableBaseOff,true,true,SPlain,FSmall);button(424,280,32,34,L"×",HAct,ActTableBaseOff);}
    oy=330-864;people_filters();oy=0;
    button(24,520,432,36,L"거르기 모두 풀기",HAct,ActTableAllFilters);
}
static void table_bulk(const sedit::World &w) {
    using namespace gfx;
    const std::vector<unsigned> chosen=table_chosen();
    text(24,104,432,34,L"고른 무장 "+std::to_wstring(chosen.size())+L"명",FTitle,tone::Title);
    for(size_t i=0;i<chosen.size() && i<9;++i)if(uint8_t *p=sedit::person_num(w,chosen[i]))draw_face(p,24+static_cast<double>(i)*48.0,142,44,tone::GoldDim);
    label(24,196,432,L"숫자: 무엇을");
    static const unsigned items[12]={0,1,2,3,4,TableAll,sedit::FieldLoyalty,sedit::FieldAffinity,sedit::FieldYear,sedit::FieldYear+1,sedit::FieldYear+2,sedit::FieldPolicyLevel};
    for(unsigned k=0;k<12;++k)button(24+(k%4)*109.0,220+(k/4)*36.0,105,32,items[k]==TableAll?std::wstring(L"다섯 능력"):std::wstring(sedit::person_field(items[k])->label),HTItem,items[k],true,m.t_item==items[k],SPlain,FSmall);
    num_stepper(24,336,L"숫자",m.t_amount,0,999,0xE00,true,52);
    text(244,336,212,28,L"숫자를 누르면 직접 씁니다",FTiny,tone::Muted,DT_RIGHT);
    button(grid_x(3,0),372,grid_w(3),36,L"이 값으로",HAct,ActBulkSet);button(grid_x(3,1),372,grid_w(3),36,L"더하기",HAct,ActBulkAdd);button(grid_x(3,2),372,grid_w(3),36,L"빼기",HAct,ActBulkSub);
    label(24,424,432,L"개성");
    grid_button(4,0,448,L"넣기",ActBulkTraitIn,true,m.t_field==PkTraitIn,SPlain,HAct,36);grid_button(4,1,448,L"빼기",ActBulkTraitOut,true,false,SPlain,HAct,36);
    grid_button(4,2,448,L"색 순서로",ActBulkTraitsOrder,true,false,SPlain,HAct,36);grid_button(4,3,448,L"모두 비우기",ActBulkTraitsClear,true,false,SDanger,HAct,36);
    label(24,500,432,L"전법");
    grid_button(4,0,524,L"넣기",ActBulkTacticIn,true,false,SPlain,HAct,36);grid_button(4,1,524,L"빼기",ActBulkTacticOut,true,false,SPlain,HAct,36);grid_button(4,3,524,L"모두 비우기",ActBulkTacticsClear,true,false,SDanger,HAct,36);
    label(24,576,432,L"소속과 신분");
    button(24,600,212,36,L"거점으로 보내기",HAct,ActBulkBase);button(244,600,212,36,L"관직 주기",HAct,ActBulkPost);
    button(24,642,138,36,L"재야로",HAct,ActBulkFree);button(171,642,138,36,L"포로로",HAct,ActBulkCapture,true,m.t_field==PkFrom);button(318,642,138,36,compose_now<m.kill_armed && m.kill_for==m.t_sel_serial?L"정말 사망 처리":L"사망 처리",HAct,ActBulkKill,true,false,SDanger);
    label(24,694,432,L"성향");
    button(24,718,212,36,L"주의 정하기",HAct,ActBulkPrinciple);button(244,718,212,36,L"정책 정하기",HAct,ActBulkPolicy);
    para(24,770,432,120,L"표에서 고른 줄의 칸 하나를 고쳐도 고른 무장이 모두 바뀝니다. 한 번 누른 일은 「되돌리기」 한 번(Ctrl+Z)으로 모두 돌아갑니다. 바꿀 수 없는 무장(군주의 관직, 포로 이동 등)은 건너뜁니다.",FSmall,tone::Muted);
}
static void body_table(const sedit::World &w) {
    using namespace gfx;
    if(m.t_kind==TkPlaces) {body_places(w);return;}
    if(m.t_kind) {oy=-126;bottom=BodyBottom+BodyShift;if(m.t_kind==TkTraits)body_traits(w);else if(m.t_kind==TkTactics)body_tactics(w);else if(m.t_kind==TkItems)body_treasure(w);else body_found(w,m.t_kind==TkScenic?SkScenic:SkBook);return;}
    const bool edits=!m.t_filters && m.t_count!=0;
    back_button_new(w,grid_x(4,0),64,grid_w(4));
    {const Why why(L"표에서 무장을 먼저 고르세요.");grid_button(4,1,64,L"고치기",ActTableEdit,m.t_count!=0,edits);}grid_button(4,2,64,L"거르기",ActTableFilters,true,!edits);
    {const Why why(L"게임의 무장 함수에 연결하지 못했거나 빈자리가 없어 새 무장을 만들 수 없습니다.");grid_button(4,3,64,L"+ 새 무장",ActNewPerson,people::officers_on && sedit::free_new_person(w)!=0);}
    if(m.copy_pick==CopyNewPerson) {make_page(w);return;}   // te1223, edui1227
    if(m.t_field) {table_picker(w);return;}
    if(!edits) {table_filters(w);return;}
    if(m.t_count>1) {table_bulk(w);return;}
    uint8_t *p=m.person>=0?sedit::person_num(w,static_cast<unsigned>(m.person)):nullptr;if(!p) {table_filters(w);return;}
    person_card(w);
}
static bool table_press(const Event &e,ULONGLONG now) {   // true = done here
    if(ui_mode()!=ModeTable)return false;
    switch(e.id) {
    case HCell:case HNumCell:cell_press(e.arg,e.shift);return true;
    case HTSort:table_sort(e.arg);return true;
    default:break;
    }
    if(m.t_kind==TkPlaces && places_press(e))return true;
    if(m.t_kind && e.id!=HAct)return false;   // the pages of 개성 and 명품 are the ones of 자료
    switch(e.id) {
    case HTView:m.t_view=e.arg%4;m.t_field=0;return true;
    case HTItem:m.t_item=e.arg;return true;
    case HStatus:m.pfilter=e.arg%6;m.t_only=false;scroll[LTable]=0;return true;
    case HForceStep:m.pforce=step_force_filter(game_world(),m.pforce,e.arg?1:-1);m.t_only=false;scroll[LTable]=0;return true;

    case HRow:
        if((e.arg>>16)==LCellPick) {const size_t i=e.arg&65535u;if(i<row_values[LCellPick].size())cell_picked(static_cast<unsigned>(row_values[LCellPick][i]));return true;}
        return false;
    case HAct:break;
    default:return false;
    }
    switch(e.arg) {
    case ActKindOfficers:case ActKindTraits:case ActKindItems:case ActKindTactics:case ActKindScenic:case ActKindBooks:case ActKindPlaces:table_kind(e.arg-ActKindOfficers);return true;
    case ActTableHidden:m.t_hidden=!m.t_hidden;++table_serial;scroll[LTable]=0;return true;
    case ActTableAll: {bool all=!table_rows.empty();for(unsigned n:table_rows)all=all && table_on(n);for(unsigned n:table_rows)table_mark(n,!all);++m.t_sel_serial;table_settle();return true;}
    case ActTableNone:table_clear();m.t_only=false;m.t_field=0;++m.t_sel_serial;return true;
    case ActTableOnly:m.t_only=!m.t_only;++table_serial;scroll[LTable]=0;return true;
    case ActTableEdit:m.t_filters=false;m.t_field=0;return true;
    case ActTableFilters:m.t_filters=true;m.t_field=0;return true;
    case ActPickBack:m.t_field=0;return true;
    case ActBulkSet:table_numbers(m.t_item,0,m.t_amount);return true;
    case ActBulkAdd:table_numbers(m.t_item,1,m.t_amount);return true;
    case ActBulkSub:table_numbers(m.t_item,-1,m.t_amount);return true;
    case ActBulkTraitIn:table_pick(PkTraitIn);return true;
    case ActBulkTraitOut:table_pick(PkTraitOut);return true;
    case ActBulkTacticIn:table_pick(PkTacticIn);return true;
    case ActBulkTacticOut:table_pick(PkTacticOut);return true;
    case ActBulkTraitsClear:table_empty(false);return true;
    case ActBulkTraitsOrder:{const unsigned done=order_traits(table_chosen());session::say(done?L"무장 "+std::to_wstring(done)+L"명의 개성을 황금, 청, 적 순서로 놓았습니다.":std::wstring(L"고른 무장의 개성은 이미 황금, 청, 적 순서입니다."));return true;}
    case ActBulkTacticsClear:table_empty(true);return true;
    case ActBulkBase:table_pick(PkBase);return true;
    case ActBulkPost:table_pick(sedit::FieldPost);return true;
    case ActBulkPrinciple:table_pick(sedit::FieldPrinciple);return true;
    case ActBulkPolicy:table_pick(sedit::FieldPolicy);return true;
    case ActBulkFree:table_status(false);return true;
    case ActBulkCapture:table_pick(PkFrom);return true;
    case ActBulkKill:if(now<m.kill_armed && m.kill_for==m.t_sel_serial) {m.kill_armed=0;table_status(true);}else {m.kill_armed=now+4000;m.kill_for=m.t_sel_serial;session::say(L"고른 무장 "+std::to_wstring(m.t_count)+L"명을 사망 처리하려면 한 번 더 누르세요.");}return true;
    case ActTableTraitFilter:table_pick(PkFilterTrait);return true;
    case ActTableTraitOff:m.t_trait=0;scroll[LTable]=0;return true;
    case ActTableBaseOff:m.t_base=0;scroll[LTable]=0;return true;
    case ActTableAllFilters:m.t_trait=m.t_base=0;m.pfilter=0;m.pforce=-1;m.t_only=false;search[LTable].clear();for(bool &b:m.stat_on)b=false;m.compat_base=-1;scroll[LTable]=0;return true;
    case ActTableMap: {const sedit::World w=game_world();uint8_t *p=m.person>=0?sedit::person_num(w,static_cast<unsigned>(m.person)):nullptr;const unsigned b=p?place_of(w,p):0u;if(b) {set_tab(TabBase);choose_base(b);look_at(area_centre(w,base_area_of(w,b)));}return true;}
    default:return false;
    }
}
static bool table_escape() {
    if(m.t_kind==TkPlaces)return places_escape();
    if(m.t_kind) {
        if(land_escape())return true;
        if(m.t_kind==TkTactics) {if(m.tactic_pick_field>=0) {m.tactic_pick_field=-1;return true;}if(m.tactic) {m.tactic=0;++m.t_sel_serial;return true;}}
        else if(m.t_kind==TkScenic || m.t_kind==TkBooks) {if(thing_chosen()) {thing_chosen()=0;++m.t_sel_serial;return true;}}
        else if(m.t_kind==TkTraits) {if(m.trait_pick_field>=0) {m.trait_pick_field=-1;return true;}if(m.trait) {m.trait=0;++m.t_sel_serial;return true;}}
        else {if(m.treasure_give || m.treasure_trait) {m.treasure_give=m.treasure_trait=false;return true;}if(m.treasure) {m.treasure=0;++m.t_sel_serial;return true;}}
        set_tab(TabBase);return true;
    }
    if(m.t_field) {m.t_field=0;return true;}
    if(m.picker || m.rel_slot>=0 || m.dest || m.revive || m.home_pick || m.hold || m.policy_pick || m.post_pick)return false;   // the list of the card first
    if(m.person>=0 && m.page!=CardMain) {m.page=CardMain;return true;}
    if(m.t_filters && m.t_count) {m.t_filters=false;return true;}
    if(m.t_count) {table_clear();++m.t_sel_serial;m.t_only=false;return true;}
    set_tab(TabBase);return true;
}
