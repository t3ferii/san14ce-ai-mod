// 국호·깃발 글자·군주·시정·정책 (map1224-20..23, user 2026-12-24 「이 국호나 깃발을 정할 수 있어야겠는데?」, 「정책효과도 새로 만들거나 기존
// 정책효과를 수정하거나할 수 있었으면 좋겠어」, 「제안대로 만들고」). The words of the edits; what they do to a world is in scenario_force_model.h.
// Included by scenario_editor_model.h inside namespace sedit, before op_valid.
//   forceset <force> 2 <국호 0..100>                       scenario data (+0x48), kept by the save
//   forceset <force> 3 <군사>, 4 <주의 경험>, 10.. <시정 자리>, 50.. <전법서 수>, 101.. <방책 0/1>       the same
//   rulerset <force> <officer> 0                          structural: the officer becomes the ruler
//   flagletter <force> 0 <letter | whose << 16>           keyed, load level (a table of the DLL)
//   text <국호 49..100> 8 <name>, text <정책> 9 <name>, 10 <description>      keyed, load level (common data, the save does not hold it)
//   policydef <policy> <PolicyField> <value>              keyed, load level (common data)
//   policylevel <effect> <level 0..9> <value>             keyed, load level (common data)
//   principledef <주의 1..6> <row, 5 + row> <seats at the start, how far it may be widened>      keyed, load level (common data)
//   councilrule <force> <row> <256 | open | most << 4>      keyed, load level (the table council_rules): this force alone, whatever its 주의 gives
//   forceset <force> 45.. <seats of the row opened later>          scenario data, kept by the save
//   policytrait <policy> 0 <trait | from level << 16>     keyed, load level (a table of the DLL)
constexpr unsigned ForceFieldKingdom=2,ForceFieldAdvisor=3,ForceFieldDoctrine=4,ForceFieldFortune=5,ForceFieldSeat=10,ForceFieldOpened=45,ForceFieldBook=50,ForceFieldPlan=100;
constexpr unsigned CouncilRowCount=5,CouncilSeatCount=7,ForceSeatFields=CouncilRowCount*CouncilSeatCount,ForceBookFields=31,ForcePlanFields=80;
constexpr unsigned MaxKingdom=100,FirstOwnKingdom=49,KingdomNameChars=3,PolicyNameChars=5,PolicyDescChars=45,BookCountMax=99,DoctrineMax=9999999;
constexpr unsigned KingdomTurban=6,KingdomEmpire=44,KingdomAlliance=45;   // 황건, 제국, 동맹: their own rank and post systems
inline bool force_seat_field(unsigned f) {return f>=ForceFieldSeat && f<ForceFieldSeat+ForceSeatFields;}
inline bool force_opened_field(unsigned f) {return f>=ForceFieldOpened && f<ForceFieldOpened+CouncilRowCount;}
inline bool force_book_field(unsigned f) {return f>=ForceFieldBook && f<ForceFieldBook+ForceBookFields;}
inline bool force_plan_field(unsigned f) {return f>ForceFieldPlan && f<ForceFieldPlan+ForcePlanFields;}   // the number of the 방책, 1..79; its bit is number - 1 (22DB30, 2EF700)
inline bool force_person_field(unsigned f) {return f==ForceFieldAdvisor || force_seat_field(f);}   // the value is an officer number
// More than the colour (0) and the rank (1), which op_valid checks itself.
inline bool force_field_ok(unsigned f,uint32_t v,bool person) {
    if(f==ForceFieldKingdom)return v<=MaxKingdom;
    if(force_person_field(f))return !v || person;
    if(f==ForceFieldDoctrine)return v<=DoctrineMax;
    if(f==ForceFieldFortune)return v<=1;   // map1224-86 천시: bit 3 of +0x12, the first year's (2925E0 gives it anew every January)
    if(force_opened_field(f))return v<=CouncilSeatCount;
    if(force_book_field(f))return v<=BookCountMax;
    return force_plan_field(f) && v<=1;
}
// ---- the letter of a flag. The original (2AF080) shows the first letter of the 국호, without one of the ruler's name. A letter of the player's own stands
// only for the force it was made for: a force with a 국호 is known by it, one without by its ruler (a dead force's number is used again by a new force).
constexpr uint32_t FlagKingdom=6144;   // whose: an officer number (1..6000) or FlagKingdom + 국호
inline uint32_t flag_whose(unsigned kingdom,unsigned ruler) {return kingdom?FlagKingdom+kingdom:ruler;}
inline uint32_t flag_word(uint32_t letter,unsigned kingdom,unsigned ruler) {return (letter&0xFFFFu)|(flag_whose(kingdom,ruler)<<16);}
inline bool flag_letter_ok(uint32_t c) {return c>32 && c!=0x3000 && !(c>=0xD800 && c<=0xDFFF) && c<0xFFFE;}
inline bool flag_word_ok(uint32_t c) {const uint32_t who=c>>16;return !c || (flag_letter_ok(c&0xFFFFu) && who && (who<=6000 || (who>FlagKingdom && who<=FlagKingdom+MaxKingdom)));}
inline wchar_t flag_letter_of(uint32_t word,unsigned kingdom,unsigned ruler) {return word && (word>>16)==flag_whose(kingdom,ruler)?static_cast<wchar_t>(word&0xFFFFu):wchar_t(0);}
// ---- 주의 (왕도 패도 아도 할거 명리 예교): how many seats each row of the council has. Fields: 0..4 the seats at the start by row, 5..9 how far the row may be
// widened with 방책 경험 (6D2150, 53790). A row has seven places in the force record: the original adds the two numbers without looking (22ECF0).
constexpr unsigned MaxPrinciple=6,PrincipleFields=CouncilRowCount*2;
// ---- 세력별 시정 칸 (map1224-33, user 2026-12-24 「세력마다 주의를 동적으로 조절하고 싶은건데 같은 주의끼리 다바뀌면 의미없지..」): the seats a row of one force has open at
// the start and how far it may be widened (the locks of the 시정 screen). It takes the place of the two numbers of the ruler's 주의; the seats the game opens
// later (+0x70) still come on top. By the number of the force: a new ruler keeps it, a force that takes a dead one's number would too.
constexpr uint32_t CouncilRuleOn=256;
inline uint32_t council_word(unsigned open,unsigned most) {return CouncilRuleOn|open|(most<<4);}
inline unsigned council_word_open(uint32_t c) {return c&15u;}
inline unsigned council_word_most(uint32_t c) {return c>>4&15u;}
inline bool council_word_ok(uint32_t c) {return c>>8==1u && council_word_open(c)<=council_word_most(c) && council_word_most(c)<=CouncilSeatCount;}
inline volatile uint32_t council_rules[MaxForce+1][CouncilRowCount]={};   // 0 = as the 주의; one word, so the AI threads never see half of it
inline void clear_council_rules() {for(auto &f:council_rules)for(auto &r:f)r=0;}
// ---- policies. Fields: 0..7 the effects, 8 분야 (0 전투 1 지원 2 모략 3 내정 4 인사), 9 비용.
// The places of the policy table the game itself leaves empty (「정책」 without an effect, table 18 of its fixdata): what a scenario makes new stands there. The others are the game's, they keep their number.
inline bool new_policy_place(uint32_t id) {return id==9 || (id>=15 && id<=18) || (id>=25 && id<=27) || (id>=33 && id<=36) || (id>=42 && id<=45) || (id>=51 && id<=120);}
constexpr unsigned PolicyEffects=8,PolicyFieldRow=8,PolicyFieldCost=9,PolicyFields=10,PolicyCostMax=99,PolicyLevels=10,MaxPolicyEffect=100,PolicyLevelMax=9999;
// The effects some code asks for (41E570 / 41E7B0 with a constant number, build 1a4a447d); the others have a name or a place in the table and do nothing.
inline bool policy_effect_works(unsigned e) {return (e>=1 && e<=14) || (e>=19 && e<=25) || (e>=28 && e<=32) || (e>=37 && e<=42);}
// Read by its level only (41E7B0): the numbers of the table are not used.
inline bool policy_effect_by_level(unsigned e) {return e==13 || e==14 || e==19 || e==24;}
inline uint32_t policy_trait_word(unsigned trait,unsigned level) {return (trait&0xFFFFu)|(level<<16);}
inline unsigned policy_trait_number(uint32_t c) {return c&0xFFFFu;}
inline unsigned policy_trait_level(uint32_t c) {return c>>16;}
inline bool policy_value_ok(unsigned f,uint32_t v) {return f<PolicyEffects?!v || policy_effect_works(v):f==PolicyFieldRow?v<CouncilRowCount:f==PolicyFieldCost && v<=PolicyCostMax;}
