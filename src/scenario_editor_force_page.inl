// 세력 화면 (map1224-20..23, user 2026-12-24 「세력이 뭔가 사용자한테 비직관적이야 … 초보자도 이해하기 쉽게」, 「기능이 빠지면 안되고 오히려 우리가 편집할 수 있는
// 기능들은 더 들어가야해」). Included by scenario_editor_ui.inl behind the older pages of a force (군단, 색·외교, 이민족, 새 세력), which stay as they were.
//   list → one force (its name and flag, 「무엇을 할까요?」, 세력 없애기) → one page for one thing. 「뒤로」 and Esc go one step up (force_close).
//   everything written here goes through live_tail / live_keyed / live_bundle / live_structure, so 되돌리기 and the saved list work as elsewhere.
constexpr unsigned ForceArg=0x1000;   // numbers: + FaDoctrine .., + FaLevel + level
enum ForceNumber:unsigned {FaDoctrine=0,FaCost,FaTraitLevel,FaBook,FaLevel=0x10,FaWay=0x20,FaOpened=0x30,FaMost=0x38,FaEnd=0x40};
static const wchar_t *const council_names[sedit::CouncilRowCount]={L"전투",L"지원",L"모략",L"내정",L"인사"};
static void text_head(double y,const std::wstring &t,unsigned kind,unsigned a,const wchar_t *undo_word);
static void pick_box(double x,double y,double w,const std::wstring &t,unsigned id,unsigned arg,bool wrong=false);
static void set_tab(int tab);
static void go_base(const sedit::World &w,unsigned b);   // scenario_editor_presets.inl
enum ForceMode:int {FmList=0,FmJoin,FmCorps,FmNew,FmColor,FmTribe,FmLeaders,FmKingdom,FmKingdoms,FmSupply,FmCouncil,FmStudy,FmSeat,FmShips,FmForms};
static void seat_page(const sedit::World &w);static bool seat_close();static bool seat_pressed(unsigned lid,int value);static void seat_open();static void seat_go();   // scenario_editor_seat_page.inl
static unsigned ruler_of(const sedit::World &w,unsigned f) {return sedit::person_number(sedit::force_ruler(w,f));}
// ---- what a force has
struct ForceSum {unsigned bases=0,people=0;unsigned long long troops=0,gold=0,food=0;};
static std::vector<ForceSum> force_sums(const sedit::World &w) {
    std::vector<ForceSum> sums(sedit::MaxForce+1);
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b)) {
        const unsigned f=sedit::base_force(w,b);if(!f || f>sedit::MaxForce)continue;
        ++sums[f].bases;sums[f].troops+=sedit::read_base_field(w,b,sedit::BaseFieldTroops);sums[f].gold+=sedit::read_base_field(w,b,sedit::BaseFieldGold);sums[f].food+=sedit::read_base_field(w,b,sedit::BaseFieldFood);
    }
    sedit::each_person(w,[&](unsigned,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st>=sedit::StRuler && st<=sedit::StPlain) {const unsigned f=sedit::person_force_of(w,p);if(f && f<=sedit::MaxForce)++sums[f].people;}});
    return sums;
}
static std::wstring short_number(unsigned long long v) {
    if(v<10000)return std::to_wstring(v);
    const unsigned long long man=v/10000,rest=v%10000/1000;return std::to_wstring(man)+(man<10 && rest?L"."+std::to_wstring(rest):std::wstring())+L"만";
}
static bool kingdom_named(const sedit::World &w,unsigned k) {   // the empty places are all called 「국호」
    const std::wstring n=sedit::kingdom_name(w,k);if(n.empty())return false;
    return n!=L"국호" || edit::current.find_keyed(sedit::OpKind::Text,k,sedit::TextKingdomName);
}
static std::wstring kingdom_word(const sedit::World &w,unsigned k) {return k?kingdom_named(w,k)?sedit::kingdom_name(w,k):L"국호 #"+std::to_wstring(k):std::wstring(L"없음");}
static const wchar_t *kingdom_note(unsigned k) {return k==sedit::KingdomTurban?L"황건 전용 관직":k==sedit::KingdomEmpire?L"제국 전용 관직":k==sedit::KingdomAlliance?L"동맹 전용 관직":nullptr;}
static wchar_t own_letter(const sedit::World &w,unsigned f) {return sedit::flag_letter_of(flags::read(f),sedit::read_force_field(w,f,sedit::ForceFieldKingdom),ruler_of(w,f));}
static std::wstring flag_text(const sedit::World &w,unsigned f) {   // as 2AF080
    if(const wchar_t c=own_letter(w,f))return std::wstring(1,c);
    const unsigned k=sedit::read_force_field(w,f,sedit::ForceFieldKingdom);const std::wstring n=k?sedit::kingdom_name(w,k):person_name_of(sedit::force_ruler(w,f));
    return n.empty()?std::wstring(L"?"):n.substr(0,1);
}
static uint32_t flag_color(const sedit::World &w,unsigned f) {const unsigned s=sedit::read_force_field(w,f,sedit::ForceFieldColor);return palette::available() && s<sedit::ColorSlots?palette::read(s):tone::Strip;}
static uint32_t flag_ink(uint32_t c) {return ((c>>16&255u)*3+(c>>8&255u)*6+(c&255u))/10>150?rgb24(0x20,0x18,0x10):rgb24(0xFF,0xFF,0xFF);}
static void flag_box(const sedit::World &w,double x,double y,double size,unsigned f) {
    const uint32_t c=flag_color(w,f);gfx::fill(x,y,size,size,c);gfx::frame(x,y,size,size,tone::Gold);gfx::text(x,y,size,size,flag_text(w,f),size>=34?gfx::FHead:gfx::FSmall,flag_ink(c),DT_CENTER);
}
// ---- the places of the 정책 table that hold one (an empty place counts from the first edit of ours on)
static bool policy_there(const sedit::World &w,unsigned id) {
    if(!sedit::policy_at(w,id) || sedit::policy_title(w,id).empty())return false;
    if(!sedit::spare_policy(w,id))return true;
    static std::vector<uint8_t> own;static size_t had=~size_t(0);static unsigned serial=~0u;
    if(had!=edit::current.ops.size() || serial!=edit::change_serial+edit::dirty) {
        had=edit::current.ops.size();serial=edit::change_serial+edit::dirty;own.assign(sedit::MaxPolicy+1,0);
        for(const sedit::Op &o:edit::current.ops)if(o.a<=sedit::MaxPolicy && (o.kind==sedit::OpKind::PolicyDef || o.kind==sedit::OpKind::PolicyTrait || (o.kind==sedit::OpKind::Text && (o.b==sedit::TextPolicyName || o.b==sedit::TextPolicyDesc))))own[o.a]=1;
    }
    return own[id]!=0;
}
static unsigned policy_holders(const sedit::World &w,unsigned id) {unsigned n=0;sedit::each_person(w,[&](unsigned,uint8_t *p) {if(sedit::field<uint8_t>(p,0x14D)==id)++n;});return n;}
static std::wstring officer_policy(const sedit::World &w,uint8_t *p) {
    const unsigned id=sedit::field<uint8_t>(p,0x14D);return id?sedit::names::policy_name(w,id)+L" Lv"+std::to_wstring(std::max<unsigned>(1u,sedit::field<uint16_t>(p,0x182))):std::wstring(L"정책 없음");
}
// ---- pages
static void back_head(const std::wstring &t,const wchar_t *word=L"뒤로") {gfx::text(24,194,340,30,t,gfx::FHead,tone::Title);button(376,194,80,30,word,HAct,ActModeCancel);}
static void section(double y,const wchar_t *t) {gfx::fill(24,y,432,1,tone::GoldDim);gfx::text(24,y+6,432,24,t,gfx::FSmall,tone::Gold);}
static void task(double x,double y,const wchar_t *t,const std::wstring &about,unsigned code,bool on=true) {   // a button with one line on what it is for
    using namespace gfx;const bool hv=on && hovering(HAct,code);
    fill(x,y,212,52,hv?tone::RowSel:tone::Row);frame(x,y,212,52,hv?tone::Gold:tone::GoldDim);
    text(x+12,y+3,188,26,t,FBody,on?tone::AccentHi:tone::Off);text(x+12,y+28,188,20,about,FTiny,on?tone::Muted:tone::Off);
    if(on)hot(x,y,212,52,HAct,code);else locked(x,y,212,52);
}
static void page_forces(const sedit::World &w) {
    using namespace gfx;
    text(24,194,268,30,L"누르면 고치고, 성에 끌면 주인이 됩니다.",FSmall,tone::Muted);
    button(300,194,156,30,L"+ 세력 만들기",HAct,ActCreate,true,false,SPrimary);
    static const wchar_t *const kinds[3]={L"모두",L"일반 세력",L"이민족"};
    for(unsigned k=0;k<3;++k)button(24+k*92.0,232,88,30,kinds[k],HAct,ActForceAll+k,true,m.force_kind==k,SPlain,FSmall);
    button(300,232,156,30,L"이민족 세우기·규칙",HAct,ActTribePage,true,false,SPlain,FSmall);
    const std::vector<ForceSum> sums=force_sums(w);std::vector<Row> rows;
    for(unsigned f=1;f<=sedit::MaxForce;++f) {
        const bool tribe=tribe_force(static_cast<int>(f));if(!sedit::force_alive(w,f) || (m.force_kind==1 && tribe) || (m.force_kind==2 && !tribe))continue;
        Row r;r.text=force_name(w,f);r.number=f;r.value=static_cast<int>(f);r.order=f;r.selected=m.force_a==static_cast<int>(f);r.mark=flag_text(w,f);r.tint=flag_color(w,f);
        r.right=L"성 "+std::to_wstring(sums[f].bases)+L" · 무장 "+std::to_wstring(sums[f].people)+L" · 병력 "+short_number(sums[f].troops);
        rows.push_back(r);
    }
    search_box(LForce2,24,270,432);filter_rows(LForce2,rows);
    list_box(LForce2,24,306,432,360,rows,L"맞는 세력이 없습니다.");
    button(24,674,432,36,L"다른 시나리오의 세력 데려오기",HAct,ActSeat,true,false,SPlain,FSmall);   // map1224-39
    section(722,L"전체에 쓰는 것");
    button(24,754,212,36,L"국호 만들기",HAct,ActKingdoms,true,false,SPlain,FSmall);
    button(244,754,212,36,compose_now<m.tribes_armed?L"정말 모두 지우기":L"이민족 성 모두 지우기",HAct,ActTribesVoid,true,false,SDanger,FSmall);   // baseid-46
    para(24,800,432,52,L"국호는 모든 세력이 함께 씁니다. 이민족 성 모두 지우기는 성을 없애고 이민족 무장을 모두 사망 처리합니다.",FTiny,tone::Muted);
}
static void page_force_home(const sedit::World &w,unsigned f) {
    using namespace gfx;
    const std::vector<ForceSum> sums=force_sums(w);const ForceSum &own=sums[f];const bool tribe=tribe_force(static_cast<int>(f));
    button(24,194,72,40,L"목록",HAct,ActModeCancel);flag_box(w,104,194,40,f);if(hovering(HFlag,f))frame(104,194,40,40,tone::White,2);hot(104,194,40,40,HFlag,f);
    text(156,192,300,24,force_name(w,f),FHead,tone::Title);
    text(156,216,300,20,L"성 "+std::to_wstring(own.bases)+L" · 무장 "+std::to_wstring(own.people)+L" · 병력 "+short_number(own.troops)+L" · 금 "+short_number(own.gold)+L" · 군량 "+short_number(own.food),FTiny,tone::Muted);
    section(244,L"이름과 깃발");
    text(24,274,72,30,L"군주 이름",FSmall,tone::Muted);
    const unsigned ruler=ruler_of(w,f);
    if(uint8_t *p=ruler?sedit::person_num(w,ruler):nullptr) {
        const About about(AbPerson,ruler);
        text_box(100,274,108,30,TfText,sedit::TextSurname,sedit::person_text(p,sedit::TextSurname),L"성");text_box(216,274,108,30,TfText,sedit::TextGiven,sedit::person_text(p,sedit::TextGiven),L"이름");
    }
    text(332,274,124,30,L"세력 이름이 됩니다",FTiny,tone::Muted);
    const unsigned k=sedit::read_force_field(w,f,sedit::ForceFieldKingdom);
    text(24,308,72,30,L"국호",FSmall,tone::Muted);pick_box(100,308,224,k?kingdom_word(w,k):std::wstring(L"없음 (군주 이름을 씀)"),HAct,ActKingdomPick);
    button(332,308,124,30,L"국호 만들기",HAct,ActKingdoms,true,false,SPlain,FSmall);
    text(24,342,72,30,L"깃발 글자",FSmall,tone::Muted);
    text_box(100,342,64,30,TfFlag,0,flag_text(w,f),L"1자");
    text(172,342,154,30,own_letter(w,f)?L"직접 정한 글자":k?L"국호의 첫 글자":L"군주 이름의 첫 글자",FTiny,tone::Muted);
    {const Why why(L"이미 군주 이름의 첫 글자를 씁니다.");button(332,342,124,30,L"군주 이름으로",HAct,ActFlagRuler,k || own_letter(w,f),false,SPlain,FSmall);}
    text(24,376,72,30,L"깃발 색",FSmall,tone::Muted);fill(100,376,64,30,flag_color(w,f));frame(100,376,64,30,tone::GoldDim);
    button(172,376,154,30,L"색 바꾸기",HAct,ActForceColor,true,false,SPlain,FSmall);
    section(410,L"무엇을 할까요?");
    const unsigned adviser=sedit::read_force_field(w,f,sedit::ForceFieldAdvisor);
    task(24,440,L"군주·군사·작위",L"군사 "+(adviser?person_name(w,adviser):std::wstring(L"없음"))+L" · "+rank_name(w,f),ActForceLeaders);
    task(244,440,L"무장",L"소속 무장 "+std::to_wstring(own.people)+L"명을 표로 고치기",ActTableForce,new_ui);
    task(24,495,L"성과 물자",L"성 목록, 금·군량·병력 한꺼번에",ActForceSupply);
    task(244,495,L"외교·색",L"우호도와 동맹, 깃발 색",ActForceDiplo);
    task(24,550,L"시정",L"분야마다 맡을 무장 앉히기",ActForceCouncil);
    task(244,550,L"군단",L"군단 만들기, 군단장, 거점 나누기",ActCorps);
    task(24,605,L"연구·전법서",L"방책 획득, 전법서 수",ActForceStudy);
    task(244,605,L"배와 수군",L"물에서 탈 배, 수군육성 설명",ActForceShips);   // ships1226
    {const Why why(L"이민족 세력만 됩니다.");task(24,660,L"이민족 규칙",L"성 옮기기, 병력 상한·회복·출진",ActTribePage,tribe);}
    task(244,660,L"육지 진형",L"진형을 다른 진형으로 바꾸기",ActForceForms);   // ships1226
    section(716,L"세력 없애기");
    button(grid_x(3,0),746,grid_w(3),34,L"다른 세력에 합치기",HAct,ActAbsorb,true,false,SPlain,FSmall);button(grid_x(3,1),746,grid_w(3),34,L"멸망",HAct,ActDisband,true,false,SDanger);
    {const Why why(L"이민족 세력만 됩니다.");button(grid_x(3,2),746,grid_w(3),34,compose_now<m.extinct_armed && m.extinct_for==f?L"정말 없애기":L"이민족 없애기",HAct,ActExtinct,tribe,false,SDanger,FSmall);}
    para(24,784,432,74,L"합치기: 이 세력의 성과 무장이 고른 세력으로 갑니다. 멸망: 무장은 재야, 성은 공백이 됩니다. 이민족 없애기: 무장은 사망하고 도시는 빈 성이 됩니다. 잘못 누르면 「되돌리기」로 돌아옵니다.",FTiny,tone::Muted);
}
static void page_leaders(const sedit::World &w,unsigned f) {
    using namespace gfx;
    if(m.force_pick) {
        back_head(m.force_pick==1?L"군사 고르기":L"새 군주 고르기");const bool ruler=m.force_pick==2;const unsigned now=sedit::read_force_field(w,f,sedit::ForceFieldAdvisor);
        std::vector<Row> rows;if(!ruler) {Row r;r.text=L"없음 (군사를 두지 않음)";r.value=0;r.selected=!now;rows.push_back(r);}
        sedit::each_person(w,[&](unsigned n,uint8_t *p) {
            const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st<sedit::StViceroy || st>sedit::StPlain || sedit::person_force_of(w,p)!=f || (ruler && !sedit::ruler_set_check(w,f,n)))return;
            Row r=officer_row(p,n);r.order=1000u-p[0xEE];r.selected=!ruler && n==now;rows.push_back(r);
        });
        label(24,230,432,ruler?L"누르면 바로 군주가 됩니다. 옛 군주는 그 아래에서 일합니다.":L"누르면 바로 정해집니다. 지력이 높은 무장부터 보입니다.");
        search_box(LForcePick,24,256,432);sort_or_filter(LForcePick,rows);list_box(LForcePick,24,292,432,560,rows,L"고를 수 있는 무장이 없습니다.");return;
    }
    back_head(L"「"+force_name(w,f)+L"」 군주·군사·작위");
    const unsigned ruler=ruler_of(w,f),adviser=sedit::read_force_field(w,f,sedit::ForceFieldAdvisor);
    text(24,240,64,34,L"군주",FSmall,tone::Muted);fill(92,240,214,34,tone::Row);text(102,240,196,34,person_name(w,ruler),FBody,tone::AccentHi);
    {const Why why(L"이민족의 군주는 원작이 정한 무장입니다. 이름은 앞 화면에서 바꾸세요.");button(grid_x(3,2),240,grid_w(3),34,L"군주 바꾸기",HAct,ActRulerPick,!tribe_force(static_cast<int>(f)));}
    para(24,280,432,58,L"세력 안의 태수나 일반 무장이 새 군주가 됩니다. 새 군주는 옛 군주의 성에 살고 제1군단을 맡습니다. 군단장(도독)은 먼저 군단장을 바꾸세요.",FTiny,tone::Muted);
    text(24,344,64,34,L"군사",FSmall,tone::Muted);fill(92,344,214,34,tone::Row);text(102,344,196,34,adviser?person_name(w,adviser):std::wstring(L"없음"),FBody,adviser?tone::AccentHi:tone::Muted);
    button(grid_x(3,2),344,grid_w(3),34,L"군사 고르기",HAct,ActAdvisorPick);
    para(24,384,432,40,L"군사도 자기 정책을 세력에 씁니다. 시정을 맡은 무장을 군사로 고르면 시정 자리는 비웁니다.",FTiny,tone::Muted);
    const unsigned fr=sedit::read_force_field(w,f,sedit::ForceFieldRank);num_stepper(24,432,L"작위",fr,1,sedit::RankMax,0xB20,true,64,rank_title(w,fr));
    para(24,470,432,40,L"작위가 높으면 줄 수 있는 관직과 쓸 수 있는 방책이 늘어납니다.",FTiny,tone::Muted);
    const bool fortune=sedit::read_force_field(w,f,sedit::ForceFieldFortune)!=0;   // map1224-86
    text(24,520,64,34,L"천시",FSmall,tone::Muted);button(92,520,178,34,L"없음",HAct,ActFortuneOff,true,!fortune,SPlain,FSmall);button(278,520,178,34,L"받음",HAct,ActFortuneOn,true,fortune,SPlain,FSmall);
    para(24,560,432,58,L"천시를 받은 세력은 탐색을 더 잘하고, 때때로 의용병·금·군량을 얻습니다. 첫해에만 쓰이고 다음 해부터는 게임이 해마다 다시 정합니다.",FTiny,tone::Muted);
}
static void page_kingdom_pick(const sedit::World &w,unsigned f) {
    using namespace gfx;
    back_head(L"「"+force_name(w,f)+L"」의 국호");const unsigned now=sedit::read_force_field(w,f,sedit::ForceFieldKingdom);
    std::vector<Row> rows;{Row r;r.text=L"없음 (군주 이름을 씀)";r.selected=!now;rows.push_back(r);}
    for(unsigned k=1;k<=sedit::MaxKingdom;++k)if(kingdom_named(w,k)) {
        Row r;r.text=sedit::kingdom_name(w,k);r.number=k;r.value=static_cast<int>(k);r.order=k<sedit::FirstOwnKingdom?1000+k:k;r.selected=k==now;
        if(const wchar_t *n=kingdom_note(k))r.right=n;
        for(unsigned x=1;x<=sedit::MaxForce;++x)if(x!=f && sedit::force_alive(w,x) && sedit::read_force_field(w,x,sedit::ForceFieldKingdom)==k) {r.right=force_name(w,x)+L"이 씀";break;}
        rows.push_back(r);
    }
    label(24,230,300,L"누르면 바로 바뀝니다. 만든 국호가 위에 있습니다.");button(332,228,124,26,L"국호 만들기",HAct,ActKingdoms,true,false,SPlain,FTiny);
    search_box(LForcePick,24,258,432);sort_or_filter(LForcePick,rows);list_box(LForcePick,24,294,432,470,rows);
    para(24,774,432,78,L"국호가 있으면 깃발에 국호의 첫 글자가 나옵니다. 황건·제국·동맹 국호를 고르면 관직이 그 국호의 전용 관직으로 바뀝니다. 작은 세력이라면 다른 국호를 쓰세요.",FTiny,tone::Muted);
}
static unsigned free_kingdom(const sedit::World &w) {for(unsigned k=sedit::FirstOwnKingdom;k<=sedit::MaxKingdom;++k)if(sedit::kingdom_at(w,k) && !kingdom_named(w,k))return k;return 0;}
static void page_kingdoms(const sedit::World &w) {
    using namespace gfx;
    back_head(L"국호 만들기");
    {const Why why(L"국호 자리 52칸을 모두 썼습니다.");button(24,236,212,34,L"+ 새 국호",HAct,ActKingdomNew,free_kingdom(w)!=0,false,SPrimary);}
    std::vector<Row> rows;
    for(unsigned k=sedit::FirstOwnKingdom;k<=sedit::MaxKingdom;++k)if(kingdom_named(w,k)) {
        Row r;r.text=sedit::kingdom_name(w,k);r.number=k;r.value=static_cast<int>(k);r.selected=k==m.kingdom;std::wstring who;
        for(unsigned x=1;x<=sedit::MaxForce;++x)if(sedit::force_alive(w,x) && sedit::read_force_field(w,x,sedit::ForceFieldKingdom)==k)who+=(who.empty()?L"":L", ")+force_name(w,x);
        r.right=who.empty()?std::wstring(L"쓰는 세력 없음"):who;rows.push_back(r);
    }
    list_box(LKingdoms,24,280,432,340,rows,L"아직 만든 국호가 없습니다. 「새 국호」를 누르고 이름을 쓰세요. 3자까지 됩니다.");
    if(m.kingdom && kingdom_named(w,m.kingdom)) {const About about(AbKingdom,m.kingdom);text(24,630,72,32,L"이름",FSmall,tone::Muted);text_box(100,630,136,32,TfText,sedit::TextKingdomName,sedit::kingdom_name(w,m.kingdom),L"3자까지");
        text_head(670,L"설명",sedit::TextKingdomDesc,m.kingdom,L"지우기");long_box(696,64,sedit::TextKingdomDesc,sedit::kingdom_desc(w,m.kingdom),L"국호 설명을 쓰려면 누르세요 (50자).");}
    para(24,770,432,82,L"만든 국호는 세력 화면의 「국호」에서 고릅니다. 원작이 비워 둔 자리를 쓰므로 원작 국호는 그대로 남습니다. 이 시나리오와 그 세이브에만 나옵니다.",FSmall,tone::Muted);
}
static const unsigned supply_fields[3]={sedit::BaseFieldGold,sedit::BaseFieldFood,sedit::BaseFieldTroops};
static void page_supply(const sedit::World &w,unsigned f) {
    using namespace gfx;
    back_head(L"「"+force_name(w,f)+L"」 성과 물자");const std::vector<ForceSum> sums=force_sums(w);const ForceSum &own=sums[f];
    label(24,230,432,L"세력의 모든 성을 한꺼번에 바꿉니다. 관문에는 금과 군량이 없습니다.");
    static const wchar_t *const names[3]={L"금",L"군량",L"병력"};static const wchar_t *const how[5]={L"절반",L"−10%",L"+10%",L"2배",L"가득"};const unsigned long long all[3]={own.gold,own.food,own.troops};
    for(unsigned k=0;k<3;++k) {
        const double y=258+k*40.0;text(24,y,44,32,names[k],FSmall,tone::Muted);text(68,y,92,32,grouped(static_cast<uint32_t>(std::min<unsigned long long>(all[k],4000000000ull))),FSmall,tone::AccentHi,DT_RIGHT);
        for(unsigned i=0;i<5;++i)button(170+i*58.0,y,54,32,how[i],HAct,ActSupply0+k*5+i,own.bases!=0,false,SPlain,FTiny);
    }
    std::vector<Row> rows;
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b) && sedit::base_force(w,b)==f) {
        Row r;r.text=base_name(w,b);r.number=b;r.value=static_cast<int>(b);r.order=b;
        r.right=(sedit::city_number(b)?L"금 "+short_number(sedit::read_base_field(w,b,sedit::BaseFieldGold))+L" · 군량 "+short_number(sedit::read_base_field(w,b,sedit::BaseFieldFood))+L" · ":std::wstring())+L"병 "+short_number(sedit::read_base_field(w,b,sedit::BaseFieldTroops));
        rows.push_back(r);
    }
    label(24,384,432,L"성을 누르면 그 성의 화면으로 갑니다.");
    search_box(LForceBases,24,410,432);filter_rows(LForceBases,rows);list_box(LForceBases,24,446,432,406,rows,L"성이 없습니다.");
}
static bool council_own(unsigned f);   // further down
static void page_force_ships(const sedit::World &w,unsigned f);static void page_force_forms(const sedit::World &w,unsigned f);   // scenario_editor_ship_page.inl
static void page_council(const sedit::World &w,unsigned f) {
    using namespace gfx;
    if(m.force_pick) {
        const unsigned at=m.force_pick-sedit::ForceFieldSeat,row=at/sedit::CouncilSeatCount;if(row>=sedit::CouncilRowCount) {m.force_pick=0;return;}
        back_head(std::wstring(council_names[row])+L" 담당 고르기");const unsigned now=sedit::read_force_field(w,f,m.force_pick);
        std::vector<Row> rows;{Row r;r.text=L"비우기";r.selected=!now;rows.push_back(r);}
        sedit::each_person(w,[&](unsigned n,uint8_t *p) {
            const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st<sedit::StViceroy || st>sedit::StPlain || sedit::person_force_of(w,p)!=f || sedit::policy_row_of(w,n)!=row)return;
            Row r;r.text=person_name_of(p);r.number=n;r.value=static_cast<int>(n);r.order=100u-std::min<unsigned>(99u,sedit::field<uint16_t>(p,0x182));r.right=officer_policy(w,p);r.selected=n==now;rows.push_back(r);
        });
        label(24,230,432,L"「"+std::wstring(council_names[row])+L"」 분야의 정책을 가진 무장만 앉을 수 있습니다.");
        search_box(LForcePick,24,256,432);sort_or_filter(LForcePick,rows);list_box(LForcePick,24,292,432,500,rows);
        para(24,802,432,50,L"다른 자리에 있던 무장을 고르면 이쪽으로 옮깁니다. 무장의 정책은 무장 화면의 「진형·정책」에서 바꿉니다.",FTiny,tone::Muted);return;
    }
    const unsigned way=sedit::force_principle(w,f);back_head(L"「"+force_name(w,f)+L"」 시정");
    label(24,230,432,L"군주의 주의 「"+std::wstring(sedit::names::principle(way))+L"」 · 자리를 누르면 맡을 무장을 고릅니다.");
    std::vector<Row> rows;
    const auto fixed=[&](const wchar_t *t,unsigned n) {Row r;r.text=std::wstring(t)+L"  "+(n?person_name(w,n):std::wstring(L"없음"));r.value=-1;r.dim=!n;if(uint8_t *p=n?sedit::person_num(w,n):nullptr)r.right=officer_policy(w,p);rows.push_back(r);};
    fixed(L"군주",ruler_of(w,f));fixed(L"군사",sedit::read_force_field(w,f,sedit::ForceFieldAdvisor));
    for(unsigned r=0;r<sedit::CouncilRowCount;++r) {
        const unsigned room=sedit::council_room(w,f,r);{Row h;h.text=council_names[r];h.right=std::to_wstring(room)+L"자리";h.value=-1;h.head=true;rows.push_back(h);}
        unsigned used=0;while(used<sedit::CouncilSeatCount && sedit::read_force_field(w,f,sedit::ForceFieldSeat+r*sedit::CouncilSeatCount+used))++used;
        for(unsigned k=0;k<std::max(used,std::min(room,used+1));++k) {   // a row fills from the front: one empty seat is enough to press
            const unsigned id=sedit::ForceFieldSeat+r*sedit::CouncilSeatCount+k,n=sedit::read_force_field(w,f,id);uint8_t *p=n?sedit::person_num(w,n):nullptr;Row seat;seat.value=static_cast<int>(id);
            if(p) {seat.text=L"   "+person_name_of(p);seat.right=officer_policy(w,p);if(k>=room || sedit::policy_row_of(w,n)!=r) {seat.right=k>=room?L"자리 모자람":L"분야 다름";seat.dim=true;}}
            else seat.text=L"   + 빈 자리 "+std::to_wstring(room-used);
            rows.push_back(seat);
        }
        if(const unsigned most=sedit::council_limit(w,f,r);most>room) {Row shut;shut.text=L"   잠긴 칸 "+std::to_wstring(most-room);shut.right=L"게임에서 엽니다";shut.value=-1;shut.dim=true;rows.push_back(shut);}
    }
    list_box(LCouncil,24,258,432,330,rows);
    section(596,L"이 세력의 시정 칸");{const Why why(L"이미 주의대로입니다. 이 세력만 따로 바꾼 시정 칸이 없습니다.");button(302,596,154,28,L"주의대로",HAct,ActCouncilPlain,council_own(f),false,SPlain,FSmall);}
    const Why none(L"군주의 주의가 없어서 시정 칸을 바꿀 수 없습니다.");
    for(unsigned r=0;r<sedit::CouncilRowCount;++r) {
        const unsigned open=sedit::council_room(w,f,r),most=sedit::council_limit(w,f,r);const double y=630+r*32.0;
        num_stepper(24,y,std::wstring(council_names[r])+L" 열림",open,0,sedit::CouncilSeatCount,ForceArg+FaOpened+r,way!=0,76);
        num_stepper(262,y,L"최대",most,open,sedit::CouncilSeatCount,ForceArg+FaMost+r,way!=0,60);
    }
    para(24,794,264,60,L"이 세력만 바뀝니다. 최대에서 열림을 뺀 만큼 게임 화면에 자물쇠로 나오고, 진행 중에 엽니다.",FTiny,tone::Muted);
    button(302,800,154,30,L"주의별 칸 고치기",HAct,ActWays,true,false,SPlain,FSmall);
}
static std::wstring book_name(const sedit::World &w,unsigned k) {
    uint8_t *o=sedit::entry(w,sedit::BookTable,k);const unsigned t=o?o[0x52]:0u;const std::wstring n=table_name(w,sedit::BookTable,k,sedit::ForceBookFields-1);
    return !n.empty()?n:t?slot_name(w,sedit::FieldTactic,t):std::wstring();
}
static std::wstring plan_name(const sedit::World &w,unsigned k) {return table_name(w,sedit::PlanTable,k,sedit::ForcePlanFields-1);}
static void page_study(const sedit::World &w,unsigned f) {
    using namespace gfx;
    back_head(L"「"+force_name(w,f)+L"」 연구·전법서");
    button(24,234,212,32,L"방책",HAct,ActStudyPlans,true,!m.study_books);button(244,234,212,32,L"전법서",HAct,ActStudyBooks,true,m.study_books);
    std::vector<Row> rows;
    if(m.study_books) {
        if(m.book>=sedit::ForceBookFields || book_name(w,m.book).empty())m.book=0;
        for(unsigned k=1;k<sedit::ForceBookFields;++k) {const std::wstring n=book_name(w,k);if(n.empty())continue;Row r;r.text=n;r.number=k;r.value=static_cast<int>(k);r.order=k;r.right=std::to_wstring(sedit::read_force_field(w,f,sedit::ForceFieldBook+k))+L"권";r.selected=k==m.book;rows.push_back(r);}
        const Why why(L"먼저 아래 목록에서 전법서를 고르세요.");
        num_stepper(24,276,m.book?book_name(w,m.book):std::wstring(L"전법서를 고르세요"),m.book?sedit::read_force_field(w,f,sedit::ForceFieldBook+m.book):0,0,sedit::BookCountMax,ForceArg+FaBook,m.book!=0,210);
        search_box(LStudy,24,314,432);filter_rows(LStudy,rows);list_box(LStudy,24,350,432,440,rows,L"전법서가 없습니다.");
        para(24,800,432,52,L"이 세력이 가진 전법서의 수입니다. 전법서로 무장에게 새 전법을 가르칩니다.",FTiny,tone::Muted);return;
    }
    unsigned have=0;
    for(unsigned k=1;k<sedit::ForcePlanFields;++k) {const std::wstring n=plan_name(w,k);if(n.empty())continue;const bool on=sedit::read_force_field(w,f,sedit::ForceFieldPlan+k)!=0;have+=on;Row r;r.text=n;r.number=k;r.value=static_cast<int>(k);r.order=k;r.right=on?L"획득":L"—";r.selected=on;rows.push_back(r);}
    value_stepper(24,276,82,120,L"방책 경험",grouped(sedit::read_force_field(w,f,sedit::ForceFieldDoctrine)),ForceArg+FaDoctrine,sedit::read_force_field(w,f,sedit::ForceFieldDoctrine),0,sedit::DoctrineMax);
    text(306,276,150,28,L"획득 "+std::to_wstring(have)+L"개",FSmall,tone::Muted,DT_RIGHT);
    search_box(LStudy,24,314,432);filter_rows(LStudy,rows);list_box(LStudy,24,350,432,440,rows,L"방책이 없습니다.");
    para(24,800,432,52,L"누르면 획득과 취소가 바뀝니다. 작위가 정한 수보다 많이 주어도 효과는 모두 쓰입니다. 컴퓨터 세력은 게임 중에 작위가 정한 수만큼 방책을 스스로 다시 고릅니다.",FTiny,tone::Muted);
}
// ---- 정책
static std::wstring effect_range(const sedit::World &w,unsigned e) {
    uint8_t *o=sedit::policy_effect_at(w,e);if(sedit::policy_effect_by_level(e))return L"레벨로 열림";
    return std::to_wstring(policydefs::read(o,0))+L" ~ "+std::to_wstring(policydefs::read(o,sedit::PolicyLevels-1));
}
static std::wstring effect_word(const sedit::World &w,unsigned e) {const std::wstring n=sedit::policy_effect_name(w,e);return n.empty()?L"효과 "+std::to_wstring(e):n;}
constexpr unsigned PickTrait=9,PickGive=10;   // force_pick on the policy page: 1..8 an effect slot
static void page_policy_effect(const sedit::World &w) {
    using namespace gfx;const About about(AbEffect,m.policy_fx);uint8_t *o=sedit::policy_effect_at(w,m.policy_fx);if(!o) {m.policy_fx=0;return;}
    back_head(L"「"+effect_word(w,m.policy_fx)+L"」 레벨별 값");
    label(24,234,432,L"시정에 앉은 무장의 정책 레벨을 더한 값(10까지)으로 이 표를 읽습니다.");
    for(unsigned k=0;k<sedit::PolicyLevels;++k)num_stepper(k%2?244:24,268+k/2*38.0,L"Lv"+std::to_wstring(k+1),policydefs::read(o,k),0,sedit::PolicyLevelMax,ForceArg+FaLevel+k,true,44);
    std::wstring who;for(unsigned id=1;id<=sedit::MaxPolicy;++id)if(policy_there(w,id))for(unsigned k=0;k<sedit::PolicyEffects;++k)if(sedit::read_policy(w,id,k)==m.policy_fx) {who+=(who.empty()?L"":L", ")+sedit::policy_title(w,id);break;}
    label(24,470,432,L"이 효과를 쓰는 정책 (함께 바뀝니다)");para(24,496,432,200,who.empty()?std::wstring(L"없음"):who,FSmall,tone::Text);
    para(24,706,432,120,L"값의 단위는 효과마다 다릅니다. 원작 값을 보고 비슷한 크기로 바꾸세요.",FSmall,tone::Muted);
}
static void page_policy(const sedit::World &w) {
    using namespace gfx;const unsigned id=m.policy;const About about(AbPolicy,id);
    if(!policy_there(w,id)) {m.policy=0;return;}
    const uint32_t word=policies::read(id);const unsigned trait=sedit::policy_trait_number(word);const std::wstring title=sedit::policy_title(w,id);
    if(m.force_pick) {
        std::vector<Row> rows;const unsigned pick=m.force_pick;
        if(pick<=sedit::PolicyEffects) {
            back_head(L"효과 "+std::to_wstring(pick)+L" 고르기");const unsigned now=sedit::read_policy(w,id,pick-1);{Row r;r.text=L"없음 (이 칸을 비움)";r.selected=!now;rows.push_back(r);}
            for(unsigned e=1;e<=sedit::MaxPolicyEffect;++e)if(sedit::policy_effect_works(e) && sedit::policy_effect_at(w,e)) {Row r;r.text=effect_word(w,e);r.number=e;r.value=static_cast<int>(e);r.order=e;r.right=effect_range(w,e);r.selected=e==now;rows.push_back(r);}
            label(24,230,432,L"오른쪽 수는 Lv1과 Lv10의 값입니다. 게임이 쓰는 효과만 보입니다.");
        } else if(pick==PickTrait) {
            back_head(L"「"+title+L"」이 줄 개성");{Row r;r.text=L"없음 (개성을 주지 않음)";r.selected=!trait;rows.push_back(r);}
            for(unsigned t=1;t<=sedit::MaxTrait;++t) {const std::wstring n=table_name(w,sedit::off::TraitTable,t,sedit::MaxTrait);if(n.empty())continue;Row r;r.text=n;r.number=t;r.value=static_cast<int>(t);r.order=t;r.right=L"#"+std::to_wstring(t);r.selected=t==trait;rows.push_back(r);}
            label(24,230,432,L"정해진 레벨부터 세력의 모든 무장이 이 개성을 가집니다.");
        } else {
            back_head(L"「"+title+L"」을 무장에게 주기",L"끝내기");
            sedit::each_person(w,[&](unsigned n,uint8_t *p) {Row r;r.text=person_name_of(p);r.number=n;r.value=static_cast<int>(n);const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);r.selected=sedit::field<uint8_t>(p,0x14D)==id;
                r.order=(r.selected?0u:st>=sedit::StRuler && st<=sedit::StPlain?10000u:20000u)+n;r.dim=st==sedit::StDead;r.right=officer_policy(w,p);rows.push_back(r);});
            label(24,230,432,L"누르면 이 정책을 주고, 다시 누르면 뺍니다. 정책은 무장마다 하나입니다.");
        }
        search_box(LForcePick,24,256,432);sort_or_filter(LForcePick,rows);list_box(LForcePick,24,292,432,560,rows,L"맞는 것이 없습니다.");return;
    }
    button(24,194,72,34,L"목록",HAct,ActModeCancel);text_box(104,194,150,34,TfText,sedit::TextPolicyName,title,L"이름 (5자)");
    text(258,194,56,34,L"#"+std::to_wstring(id),FTiny,tone::Muted,DT_CENTER);button(grid_x(3,2),194,grid_w(3),34,L"무장에게 주기 ("+std::to_wstring(policy_holders(w,id))+L")",HAct,ActPolicyGive,true,false,SPlain,FSmall);
    const unsigned row=sedit::read_policy(w,id,sedit::PolicyFieldRow);
    text(24,238,40,30,L"분야",FSmall,tone::Muted);for(unsigned k=0;k<sedit::CouncilRowCount;++k)button(68+k*78.4,238,74.4,30,council_names[k],HAct,ActPolicyRow0+k,true,row==k,SPlain,FSmall);
    num_stepper(24,276,L"비용",sedit::read_policy(w,id,sedit::PolicyFieldCost),0,sedit::PolicyCostMax,ForceArg+FaCost,true,40);text(206,276,250,28,L"시정에 앉힐 때 드는 비용입니다.",FTiny,tone::Muted);
    section(312,L"효과 (8개까지)");
    for(unsigned k=0;k<sedit::PolicyEffects;++k) {
        const double y=342+k*34.0;const unsigned e=sedit::read_policy(w,id,k);pick_box(24,y,260,e?effect_word(w,e)+(sedit::policy_effect_works(e)?L"":L" (작동 안 함)"):std::wstring(L"없음"),HAct,ActPolicyFx0+k);
        const Why why(e?L"이 효과는 수가 아니라 레벨로 열립니다.":L"먼저 효과를 고르세요.");button(292,y,164,30,e?L"값 "+effect_range(w,e):std::wstring(L"값"),HAct,ActPolicyLevels0+k,e && !sedit::policy_effect_by_level(e),false,SPlain,FTiny);
    }
    section(618,L"세력의 모든 무장에게 주는 개성");
    pick_box(24,648,210,trait?slot_name(w,sedit::FieldTrait,trait):std::wstring(L"없음"),HAct,ActPolicyTrait);
    {const Why why(L"먼저 개성을 고르세요.");num_stepper(244,649,L"시작 Lv",trait?sedit::policy_trait_level(word):1,1,sedit::PolicyLevels,ForceArg+FaTraitLevel,trait!=0,60);}
    text_head(690,L"설명",sedit::TextPolicyDesc,id,L"저절로 쓰기");long_box(716,58,sedit::TextPolicyDesc,sedit::policy_desc(w,id),L"비우면 효과를 보고 저절로 씁니다.");
    para(24,782,432,70,L"고친 정책은 이 정책을 가진 모든 무장에게 바로 쓰입니다. 이 시나리오와 그 세이브에만 적용됩니다.",FTiny,tone::Muted);
}
static void page_policies(const sedit::World &w) {
    using namespace gfx;
    {const Why why(L"빈 정책 칸이 없습니다.");button(24,234,212,34,L"+ 새 정책",HAct,ActPolicyNew,sedit::free_policy(w,edit::current.ops)!=0,false,SPrimary);}
    std::vector<unsigned> have(sedit::MaxPolicy+1,0);sedit::each_person(w,[&](unsigned,uint8_t *p) {const unsigned k=sedit::field<uint8_t>(p,0x14D);if(k<=sedit::MaxPolicy)++have[k];});
    std::vector<Row> rows;
    for(unsigned id=1;id<=sedit::MaxPolicy;++id)if(policy_there(w,id)) {const unsigned row=sedit::read_policy(w,id,sedit::PolicyFieldRow);Row r;r.text=sedit::policy_title(w,id);r.number=id;r.value=static_cast<int>(id);r.order=id;
        r.right=(row<sedit::CouncilRowCount?std::wstring(council_names[row]):std::wstring(L"?"))+L" · 비용 "+std::to_wstring(sedit::read_policy(w,id,sedit::PolicyFieldCost))+L" · "+std::to_wstring(have[id])+L"명";rows.push_back(r);}
    search_box(LPolicies,24,278,432);sort_or_filter(LPolicies,rows);list_box(LPolicies,24,314,432,476,rows,L"맞는 정책이 없습니다.");
    para(24,800,432,52,L"정책을 누르면 이름·효과·비용을 고칩니다. 새 정책은 원작이 비워 둔 칸에 만듭니다.",FTiny,tone::Muted);
}
// 주의 (user 2026-12-24 「세력군주마다 시정칸이 다르고 그런데」): the seats a ruler's 주의 gives each row, for every force that follows it.
static void page_ways(const sedit::World &w) {
    using namespace gfx;const unsigned way=m.way && m.way<=sedit::MaxPrinciple?m.way:1u;const About about(AbWay,way);
    for(unsigned p=1;p<=sedit::MaxPrinciple;++p) {
        std::wstring n;for(unsigned r=0;r<sedit::CouncilRowCount;++r)n+=(r?L"·":L"")+std::to_wstring(sedit::read_principle(w,p,r));
        button((p-1)%2?244:24,238+(p-1)/2*38.0,212,34,std::wstring(sedit::names::principle(p))+L"   "+n,HAct,ActWay0+p-1,true,p==way);
    }
    label(24,354,432,L"수는 전투·지원·모략·내정·인사의 처음 칸입니다.");
    section(384,L"");text(24,390,212,24,L"「"+std::wstring(sedit::names::principle(way))+L"」 처음 칸",FSmall,tone::Gold);text(244,390,212,24,L"넓힐 수 있는 한도",FSmall,tone::Gold);
    for(unsigned r=0;r<sedit::CouncilRowCount;++r) {
        const unsigned v=sedit::read_principle(w,way,r),top=sedit::read_principle(w,way,sedit::CouncilRowCount+r);
        num_stepper(24,420+r*38.0,council_names[r],v,0,sedit::CouncilSeatCount,ForceArg+FaWay+r,true,44);
        num_stepper(244,420+r*38.0,council_names[r],top,std::min(v,top),sedit::CouncilSeatCount,ForceArg+FaWay+sedit::CouncilRowCount+r,true,44);
    }
    std::wstring who;for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f) && !tribe_force(static_cast<int>(f)) && sedit::force_principle(w,f)==way)who+=(who.empty()?L"":L", ")+force_name(w,f);
    section(618,L"군주가 이 주의인 세력 (함께 바뀝니다)");para(24,650,432,96,who.empty()?std::wstring(L"없음"):who,FSmall,tone::Text);
    para(24,754,432,98,L"세력은 처음 칸으로 시작하고, 방책 경험이 오르면 한도까지 칸을 넓힙니다. 한 세력만 바꾸려면 「세력」의 「시정」에서 넓힌 칸을 고치세요. 무장의 주의는 무장 화면에서 바꿉니다.",FTiny,tone::Muted);
}
static void body_policy(const sedit::World &w) {   // 자료 → 주의·정책 (map1224-24): what every force shares, so not a page of one force
    if(m.policy_fx) {page_policy_effect(w);if(m.policy_fx)return;}
    if(m.policy) {page_policy(w);if(m.policy)return;}
    button(24,194,212,34,L"주의 (시정 칸 수)",HAct,ActWays,true,!m.policy_list);button(244,194,212,34,L"정책",HAct,ActPolicies,true,m.policy_list);
    if(m.policy_list)page_policies(w);else page_ways(w);
}
static bool force_mode_common(int mode) {return mode==FmNew || mode==FmTribe || mode==FmKingdoms || mode==FmSeat;}   // does not need a chosen force
static void page_join(const sedit::World &w) {
    back_head(L"「"+force_name(w,static_cast<unsigned>(m.force_a))+L"」을 흡수할 세력",L"취소");std::vector<Row> rows;
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f) && static_cast<int>(f)!=m.force_a) {Row r=force_row(w,f);r.order=f;r.mark=flag_text(w,f);r.tint=flag_color(w,f);rows.push_back(r);}
    search_box(LForce2,24,230,432);filter_rows(LForce2,rows);list_box(LForce2,24,264,432,588,rows);
}
static void body_force(const sedit::World &w) {
    const unsigned f=static_cast<unsigned>(std::max(0,m.force_a));const About about(AbForce,f);
    if((m.force_open || m.force_mode) && !force_mode_common(m.force_mode) && !sedit::force_alive(w,f)) {m.force_open=false;m.force_mode=FmList;m.force_pick=0;}
    switch(m.force_mode) {
    case FmJoin:page_join(w);return;case FmCorps:body_corps(w);return;case FmNew:body_create(w);return;case FmColor:body_color(w);return;case FmTribe:body_tribe(w);return;
    case FmLeaders:page_leaders(w,f);return;case FmKingdom:page_kingdom_pick(w,f);return;case FmKingdoms:page_kingdoms(w);return;case FmSupply:page_supply(w,f);return;
    case FmSeat:seat_page(w);return;
    case FmCouncil:page_council(w,f);return;case FmStudy:page_study(w,f);return;case FmShips:page_force_ships(w,f);return;case FmForms:page_force_forms(w,f);return;   // ships1226
    default:if(m.force_open)page_force_home(w,f);else page_forces(w);return;
    }
}
// ---- presses
static void force_to(int mode) {m.force_mode=mode;m.force_pick=0;m.tool=ToolNone;}
static bool force_close() {   // one step up; false = the list is what stands there
    if(m.force_pick) {m.force_pick=0;return true;}
    if(m.tab==TabPolicy) {if(!m.policy && !m.policy_fx)return false;if(m.policy_fx)m.policy_fx=0;else m.policy=0;return true;}
    if(m.force_mode==FmCorps && m.corps_pick) {m.corps_pick=0;return true;}
    if(m.force_mode==FmKingdoms && m.force_back) {force_to(m.force_back);m.force_back=0;return true;}
    if(m.force_mode==FmSeat && seat_close())return true;
    if(m.force_mode) {force_to(FmList);return true;}
    if(m.force_open) {m.force_open=false;return true;}
    return false;
}
static void join_last() {if(!edit::undo.empty()) {edit::undo.back().joined=true;if(edit::dirty)--edit::dirty;}}
static bool put_letter(const sedit::World &w,unsigned f,wchar_t c) {
    if(!live_keyed({sedit::Op{sedit::OpKind::FlagLetter,f,0,c?sedit::flag_word(c,sedit::read_force_field(w,f,sedit::ForceFieldKingdom),ruler_of(w,f)):0u}},{}))return false;
    refresh_colors();return true;
}
static void keep_letter(unsigned f,wchar_t was) {   // the letter is written for a 국호 or a ruler: after either changed it is written again, in the same 되돌리기
    if(was && !own_letter(game_world(),f) && put_letter(game_world(),f,was))join_last();
}
static void set_flag_text(unsigned f,const std::wstring &t) {
    const sedit::World w=game_world();if(!f || !sedit::force_alive(w,f) || t.empty())return;
    if(t.substr(0,1)==flag_text(w,f))return;
    if(!sedit::flag_letter_ok(t[0]) || !put_letter(w,f,t[0]))session::say(L"이 글자는 깃발에 쓸 수 없습니다.");else session::say(L"깃발 글자를 「"+t.substr(0,1)+L"」로 바꿨습니다.");
}
static void set_kingdom(unsigned f,unsigned k) {
    const sedit::World w=game_world();if(!f || sedit::read_force_field(w,f,sedit::ForceFieldKingdom)==k)return;
    const wchar_t was=own_letter(w,f);
    if(!live_tail(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldKingdom,k})) {session::say(L"국호를 바꿀 수 없습니다.");return;}
    keep_letter(f,was);
    session::say(k?L"「"+force_name(w,f)+L"」의 국호를 「"+kingdom_word(w,k)+L"」로 정했습니다."+(kingdom_note(k)?L" 관직이 "+std::wstring(kingdom_note(k))+L"으로 바뀝니다.":std::wstring()):std::wstring(L"국호를 없앴습니다. 깃발에 군주 이름의 글자가 나옵니다."));
}
static void set_ruler(unsigned f,unsigned n) {
    const sedit::World w=game_world();const wchar_t was=own_letter(w,f);
    if(!live_structure(sedit::Op{sedit::OpKind::RulerSet,f,n,0})) {session::say(L"이 무장은 군주가 될 수 없습니다.");return;}
    keep_letter(f,was);refresh_colors();session::say(L"「"+person_name(w,n)+L"」이 새 군주가 되었습니다.");
}
static void change_supply(unsigned f,unsigned k,unsigned how) {
    const sedit::World w=game_world();const unsigned field=supply_fields[k];std::vector<sedit::Op> ops;
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b) && sedit::base_force(w,b)==f && sedit::base_field_on(b,field)) {
        const unsigned long long now=sedit::read_base_field(w,b,field),top=sedit::base_field_limit(w,b,field);
        const unsigned long long v=std::min(std::max(top,how<2?now:0ull),how==0?now/2:how==1?now-now/10:how==2?now+std::max(1ull,now/10):how==3?now*2:top);
        if(v!=now)ops.push_back(sedit::Op{sedit::OpKind::BaseFieldSet,b,field,static_cast<uint32_t>(v)});
    }
    unsigned refused=0;const unsigned done=ops.empty()?0u:live_bundle(ops,refused);
    session::say(done?L"성 "+std::to_wstring(done)+L"곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다.":std::wstring(L"더 바꿀 성이 없습니다."));
}
static bool put_policy(const std::vector<sedit::Op> &ops) {
    unsigned refused=0;if(ops.empty() || live_bundle(ops,refused)) {if(!refused)return true;}
    session::say(L"이 정책은 이렇게 바꿀 수 없습니다.");return false;
}
static bool council_own(unsigned f) {   // edits of ours stand on the seats of this force
    for(const sedit::Op &o:edit::current.ops)if(o.a==f && (o.kind==sedit::OpKind::CouncilRule || (o.kind==sedit::OpKind::ForceSet && sedit::force_opened_field(o.b))))return true;
    return false;
}
// 「주의대로」 (map1224-33): the rule and the widened seats of the edits go, what the scenario had comes back. One 되돌리기.
static bool live_council_reset(unsigned f) {
    const sedit::World w=game_world();uint8_t *o=sedit::force_at(w,f);if(!o || !council_own(f))return false;
    end_stroke();edit::Undo u;u.raw.reset(new snap::Shot);u.bundle=true;u.all_ops=edit::current.ops;
    for(unsigned k=1;k<=sedit::MaxForce;++k)snap::add(*u.raw,sedit::force_at(w,k),sedit::CouncilAt,sedit::CouncilRows*sedit::CouncilStep);
    for(const sedit::Op &e:u.all_ops)if(e.kind==sedit::OpKind::CouncilRule && e.a==f) {u.keyed.push_back({e.kind,e.a,e.b,true,e});edit::current.remove_keyed(e.kind,e.a,e.b);councils::clear(e.a,e.b);}
    std::vector<sedit::Op> &ops=edit::current.ops;
    ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const sedit::Op &e){return e.kind==sedit::OpKind::ForceSet && e.a==f && sedit::force_opened_field(e.b);}),ops.end());
    for(unsigned r=0;r<sedit::CouncilRows;++r) {
        const size_t at=sedit::CouncilExtraAt+r*sedit::CouncilStep;o[at]=origin::ready && f<origin::force.size() && at<origin::force[f].size()?origin::force[f][at]:uint8_t(0);
    }
    sedit::settle_council(w);
    edit::undo.push_back(std::move(u));++edit::dirty;if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    return true;
}
static void put_council(const std::vector<sedit::Op> &ops) {unsigned refused=0;if(!live_bundle(ops,refused) || refused)session::say(L"시정 칸을 바꿀 수 없습니다.");}
static void new_policy() {
    const sedit::World w=game_world();const unsigned id=sedit::free_policy(w,edit::current.ops);if(!id) {session::say(L"빈 정책 칸이 없습니다.");return;}
    using K=sedit::OpKind;
    if(!put_policy({sedit::Op{K::Text,id,sedit::TextPolicyName,sedit::intern_text(L"새 정책")},sedit::Op{K::PolicyDef,id,sedit::PolicyFieldRow,0},sedit::Op{K::PolicyDef,id,sedit::PolicyFieldCost,3},sedit::Op{K::PolicyDef,id,0,1}}))return;
    m.policy=id;m.policy_fx=0;m.force_pick=0;session::say(L"새 정책을 만들었습니다. 이름과 효과를 정한 뒤 「무장에게 주기」를 누르세요.");
}
static void new_kingdom() {
    const sedit::World w=game_world();const unsigned k=free_kingdom(w);if(!k) {session::say(L"국호 자리를 모두 썼습니다.");return;}
    uint8_t *o=sedit::kingdom_at(w,k);
    if(!live_keyed({sedit::Op{sedit::OpKind::Text,k,sedit::TextKingdomName,sedit::intern_text(L"새")}},{Piece{o+sedit::KingdomName,sedit::KingdomNameBytes},Piece{fixdefs::kingdom_ours[k],sedit::KingdomNameBytes}})) {session::say(L"국호를 만들 수 없습니다.");return;}
    m.kingdom=k;session::say(L"새 국호를 만들었습니다. 아래 「이름」을 눌러 3자까지 쓰세요.");
}
static bool force_list_pressed(unsigned lid,int value,unsigned about) {
    const sedit::World w=game_world();const unsigned v=static_cast<unsigned>(value);
    if(lid==LForce2 && m.force_mode==FmList) {m.force_a=value;m.force_open=true;m.force_pick=0;return true;}
    if(m.force_mode==FmSeat && seat_pressed(lid,value))return true;
    if(lid==LKingdoms) {m.kingdom=v;return true;}
    if(lid==LPolicies) {m.policy=v;m.policy_fx=m.force_pick=0;return true;}
    if(lid==LCouncil) {if(value>0) {m.force_pick=v;scroll[LForcePick]=0;search[LForcePick].clear();}else session::say(L"군주와 군사는 「군주·군사·작위」에서 바꿉니다. 시정은 자리를 누르세요.");return true;}
    if(lid==LForceBases) {go_base(w,v);return true;}
    if(lid==LStudy) {
        const unsigned f=target(about,AbForce);if(!f)return true;
        if(m.study_books) {m.book=v;return true;}
        const unsigned id=sedit::ForceFieldPlan+v;if(!live_tail(sedit::Op{sedit::OpKind::ForceSet,f,id,sedit::read_force_field(w,f,id)?0u:1u}))session::say(L"이 방책은 바꿀 수 없습니다.");
        return true;
    }
    if(lid!=LForcePick)return false;
    if(m.force_mode==FmKingdom) {if(const unsigned f=target(about,AbForce))set_kingdom(f,v);return true;}
    if(m.force_mode==FmLeaders) {
        const unsigned f=target(about,AbForce),pick=m.force_pick;m.force_pick=0;if(!f)return true;
        if(pick==2)set_ruler(f,v);else if(!live_tail(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldAdvisor,v}))session::say(L"이 무장은 군사가 될 수 없습니다.");
        return true;
    }
    if(m.force_mode==FmCouncil) {
        const unsigned f=target(about,AbForce),seat=m.force_pick;m.force_pick=0;
        if(f && !live_tail(sedit::Op{sedit::OpKind::ForceSet,f,seat,v}))session::say(L"이 자리에 앉힐 수 없습니다.");
        return true;
    }
    if(m.tab==TabPolicy) {
        const unsigned id=target(about,AbPolicy),pick=m.force_pick;if(!id)return true;
        if(pick==PickGive) {
            uint8_t *p=sedit::person_num(w,v);if(!p)return true;const bool has=sedit::field<uint8_t>(p,0x14D)==id;
            std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::PersonFieldSet,v,sedit::FieldPolicy,has?0u:id}};if(!has && !sedit::field<uint16_t>(p,0x182))ops.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,v,sedit::FieldPolicyLevel,1});
            session::say(!live_people_fields(ops)?L"이 무장의 정책은 바꿀 수 없습니다.":has?L"「"+person_name_of(p)+L"」의 정책을 뺐습니다.":L"「"+person_name_of(p)+L"」에게 정책을 주었습니다.");return true;
        }
        m.force_pick=0;const uint32_t word=policies::read(id);
        if(pick==PickTrait)put_policy({sedit::Op{sedit::OpKind::PolicyTrait,id,0,v?sedit::policy_trait_word(v,std::max(1u,sedit::policy_trait_level(word))):0u}});
        else if(pick && pick<=sedit::PolicyEffects && sedit::read_policy(w,id,pick-1)!=v)put_policy({sedit::Op{sedit::OpKind::PolicyDef,id,pick-1,v}});
        return true;
    }
    return true;
}
static void open_pick(unsigned what,int at=NoReveal) {m.force_pick=what;scroll[LForcePick]=0;search[LForcePick].clear();reveal[LForcePick]=at;}
static bool force_act(unsigned code,unsigned about) {
    const sedit::World w=game_world();
    if(code>=ActForceAll && code<ActForceAll+3) {m.force_kind=code-ActForceAll;scroll[LForce2]=0;return true;}
    if(code>=ActSupply0 && code<=ActSupplyLast) {if(const unsigned f=target(about,AbForce))change_supply(f,(code-ActSupply0)/5,(code-ActSupply0)%5);return true;}
    if(code>=ActPolicyRow0 && code<ActPolicyRow0+sedit::CouncilRowCount) {
        const unsigned id=target(about,AbPolicy),v=code-ActPolicyRow0;if(id && sedit::read_policy(w,id,sedit::PolicyFieldRow)!=v)if(put_policy({sedit::Op{sedit::OpKind::PolicyDef,id,sedit::PolicyFieldRow,v}}))session::say(L"분야를 바꿨습니다. 이 정책으로 시정에 있던 무장은 자리에서 빠집니다.");
        return true;
    }
    if(code>=ActPolicyFx0 && code<ActPolicyFx0+sedit::PolicyEffects) {if(const unsigned id=target(about,AbPolicy))open_pick(code-ActPolicyFx0+1,static_cast<int>(sedit::read_policy(w,id,code-ActPolicyFx0)));return true;}
    if(code>=ActPolicyLevels0 && code<ActPolicyLevels0+sedit::PolicyEffects) {if(const unsigned id=target(about,AbPolicy))m.policy_fx=sedit::read_policy(w,id,code-ActPolicyLevels0);return true;}
    if(code>=ActWay0 && code<=ActWayLast) {m.way=code-ActWay0+1;return true;}
    switch(code) {
    case ActModeCancel:force_close();m.tool=ToolNone;return true;
    case ActFortuneOff:case ActFortuneOn:if(const unsigned f=target(about,AbForce)) {
        const uint32_t on=code==ActFortuneOn?1u:0u;if(sedit::read_force_field(w,f,sedit::ForceFieldFortune)==on)return true;
        session::say(!live_tail(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldFortune,on})?std::wstring(L"천시를 바꿀 수 없습니다."):on?L"「"+force_name(w,f)+L"」은(는) 천시를 받고 시작합니다.":L"「"+force_name(w,f)+L"」의 천시를 지웠습니다.");
    }return true;
    case ActForceLeaders:if(target(about,AbForce))force_to(FmLeaders);return true;
    case ActForceSupply:if(target(about,AbForce)) {force_to(FmSupply);scroll[LForceBases]=0;}return true;
    case ActForceCouncil:if(target(about,AbForce)) {force_to(FmCouncil);scroll[LCouncil]=0;}return true;
    case ActForceStudy:if(target(about,AbForce)) {force_to(FmStudy);scroll[LStudy]=0;}return true;
    case ActForceDiplo:if(target(about,AbForce)) {force_to(FmColor);m.diplo_other=0;scroll[LDiplo]=0;}return true;
    case ActKingdomPick:if(const unsigned f=target(about,AbForce)) {force_to(FmKingdom);search[LForcePick].clear();scroll[LForcePick]=0;reveal[LForcePick]=static_cast<int>(sedit::read_force_field(w,f,sedit::ForceFieldKingdom));}return true;
    case ActKingdoms:m.force_back=m.force_mode;force_to(FmKingdoms);return true;
    case ActPolicies:if(m.tab!=TabPolicy)set_tab(TabPolicy);m.policy_list=true;m.policy=m.policy_fx=m.force_pick=0;scroll[LPolicies]=0;return true;
    case ActCouncilPlain:if(const unsigned f=target(about,AbForce))if(live_council_reset(f))session::say(L"「"+force_name(w,f)+L"」의 시정 칸을 주의대로 되돌렸습니다.");return true;
    case ActWays: {   // from 시정 of a force: its ruler's 주의
        const unsigned f=m.tab==TabForce?target(about,AbForce):0u,p=f?sedit::force_principle(w,f):0u;
        if(m.tab!=TabPolicy)set_tab(TabPolicy);
        m.policy_list=false;m.policy=m.policy_fx=m.force_pick=0;if(p)m.way=p;return true;
    }
    case ActKingdomNew:new_kingdom();return true;
    case ActPolicyNew:new_policy();return true;
    case ActPolicyGive:if(target(about,AbPolicy))open_pick(PickGive);return true;
    case ActPolicyTrait:if(const unsigned id=target(about,AbPolicy))open_pick(PickTrait,static_cast<int>(sedit::policy_trait_number(policies::read(id))));return true;
    case ActRulerPick:if(target(about,AbForce))open_pick(2);return true;
    case ActAdvisorPick:if(target(about,AbForce))open_pick(1);return true;
    case ActStudyPlans:case ActStudyBooks:m.study_books=code==ActStudyBooks;scroll[LStudy]=0;search[LStudy].clear();return true;
    case ActFlagRuler:
        if(const unsigned f=target(about,AbForce)) {
            const bool k=sedit::read_force_field(w,f,sedit::ForceFieldKingdom)!=0,letter=own_letter(w,f)!=0;
            if(k && !live_tail(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldKingdom,0})) {session::say(L"국호를 바꿀 수 없습니다.");return true;}
            if(letter && put_letter(w,f,0) && k)join_last();
            session::say(L"국호와 정한 글자를 없앴습니다. 깃발에 군주 이름의 글자가 나옵니다.");
        }
        return true;
    default:return false;
    }
}
static bool force_step(unsigned arg,int dir,bool shift,unsigned about) {
    if(arg<ForceArg || arg>=ForceArg+FaEnd)return false;
    const sedit::World w=game_world();const unsigned what=arg-ForceArg;
    const auto next=[&](long long now,long long unit,long long lo,long long hi) {return static_cast<uint32_t>(std::max(lo,std::min(hi,static_cast<long long>(pick(now+dir*unit*(shift?10:1))))));};
    if(what==FaDoctrine || what==FaBook) {
        const unsigned f=target(about,AbForce),id=what==FaBook?sedit::ForceFieldBook+m.book:sedit::ForceFieldDoctrine;if(!f || (what==FaBook && !m.book))return true;
        const uint32_t now=sedit::read_force_field(w,f,id),v=next(now,what==FaBook?1:100,0,what==FaBook?sedit::BookCountMax:sedit::DoctrineMax);
        if(v!=now && !live_tail(sedit::Op{sedit::OpKind::ForceSet,f,id,v}))session::say(L"이 값은 바꿀 수 없습니다.");
        return true;
    }
    if(what>=FaOpened) {   // map1224-33: the seats of this force alone, open and locked
        const bool top=what>=FaMost;const unsigned f=target(about,AbForce),r=what-(top?FaMost:FaOpened);if(!f || r>=sedit::CouncilRowCount || !sedit::force_principle(w,f))return true;
        const unsigned open=sedit::council_room(w,f,r),most=sedit::council_limit(w,f,r);const uint32_t now=top?most:open,v=next(now,1,top?open:0u,sedit::CouncilSeatCount);if(v==now)return true;
        std::vector<sedit::Op> ops;if(sedit::read_force_field(w,f,sedit::ForceFieldOpened+r))ops.push_back(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldOpened+r,0});   // the number on the screen is all of them now
        ops.push_back(sedit::Op{sedit::OpKind::CouncilRule,f,r,sedit::council_word(top?open:v,top?v:std::max(most,static_cast<unsigned>(v)))});put_council(ops);
        return true;
    }
    if(what>=FaWay) {   // a 주의: its seats, and the limit goes up with them
        const unsigned p=target(about,AbWay),k=what-FaWay;if(!p || k>=sedit::PrincipleFields)return true;
        const bool first=k<sedit::CouncilRowCount;const unsigned top_at=first?k+sedit::CouncilRowCount:k;
        const uint32_t now=sedit::read_principle(w,p,k),v=next(now,1,first?0u:std::min(now,sedit::read_principle(w,p,k-sedit::CouncilRowCount)),sedit::CouncilSeatCount);if(v==now)return true;
        std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::PrincipleDef,p,k,v}};if(first && sedit::read_principle(w,p,top_at)<v)ops.push_back(sedit::Op{sedit::OpKind::PrincipleDef,p,top_at,v});
        put_council(ops);return true;
    }
    if(what>=FaLevel+sedit::PolicyLevels)return true;
    if(what>=FaLevel) {
        const unsigned e=target(about,AbEffect),k=what-FaLevel;uint8_t *o=sedit::policy_effect_at(w,e);if(!o)return true;
        const uint32_t now=policydefs::read(o,k),v=next(now,1,0,sedit::PolicyLevelMax);if(v==now)return true;
        std::vector<Piece> pieces{Piece{o+sedit::PolicyEffectLevels,sedit::PolicyLevels*2}};if(uint8_t *c=policydefs::codes(o))pieces.push_back(Piece{c,0x28});
        if(!live_keyed({sedit::Op{sedit::OpKind::PolicyLevel,e,k,v}},pieces))session::say(L"이 값은 원작 정책 표가 되읽지 못해 쓸 수 없습니다.");
        return true;
    }
    const unsigned id=target(about,AbPolicy);if(!id)return true;
    if(what==FaCost) {const uint32_t now=sedit::read_policy(w,id,sedit::PolicyFieldCost),v=next(now,1,0,sedit::PolicyCostMax);if(v!=now)put_policy({sedit::Op{sedit::OpKind::PolicyDef,id,sedit::PolicyFieldCost,v}});return true;}
    const uint32_t word=policies::read(id);if(!sedit::policy_trait_number(word))return true;
    const uint32_t v=next(sedit::policy_trait_level(word),1,1,sedit::PolicyLevels);
    if(v!=sedit::policy_trait_level(word))put_policy({sedit::Op{sedit::OpKind::PolicyTrait,id,0,sedit::policy_trait_word(sedit::policy_trait_number(word),v)}});
    return true;
}
