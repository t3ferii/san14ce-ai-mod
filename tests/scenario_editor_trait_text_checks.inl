// Trait sentences and the 「조합 불가」 verdict of the scenario editor (te1223-16..18). Included by scenario_editor_fixture.cpp.
// recon_pairs: San14Library/recon ran the original's 2FF450 on 2026-12-23 (scenario 03, turn 2) for every condition 1 x condition 2 (0..42) over ten
// terrain classes, two formations and two unit kinds, 자기 부대 0, effect 공군 +1; 1 = the holder got it, 2 = a friend near, 4 = an enemy near.
// Its limits: every leader near the holder was a man (columns 21..24 of a range row), condition 38 had no evaluator in the engine yet.
static const char *const recon_pairs[43]={
    "...........................................",
    ".11111111..11.1111111111111.1..11.1.11...1.",
    ".22.222222.2222222222....2..2..22.2.22...2.",
    ".44444444444444444444....44.4...4...44...4.",
    ".11111111..1111111111111111.1..11.1.11...1.",
    ".11111111..1111111111111111.1..11.1.11...1.",
    ".11111111..1111111111111111.1..11.1.11...1.",
    ".11111111..1111111111111111.1..11.1.11...1.",
    ".11111111..1111111111111111.1..11.1.11...1.",
    ".22.22222222222222222....2..2..22.2.22...2.",
    ".44444444444444444444....44.4...4...44...4.",
    ".11111111..1111111111111111.1..11.1.11...1.",
    ".11111111..1111111111111111.1..11.1.1......",
    "..1111111..1111111111111111.1..11.1.1......",
    ".11111111..1111.....1111111....11.1.1......",
    ".11111111..111.1.1.11111111....11.1.11...1.",
    ".11111111..111..1..11111111....11.1.11...1.",
    ".11111111..111.1.1.11111111....11.1.11...1.",
    ".11111111..111....111111111....11.1.11...1.",
    ".11111111..111.111111111111.1..11.1.11...1.",
    ".11111111..1111111111111111.1..11.1.11...1.",
    ".22.22222222222222222....2..2..22.2.22...2.",
    ".44444444444444444444....44.4...4...44...4.",
    ".22.222222.2222222222....2..2..22.2.22...2.",
    ".44444444444444444444....44.4...4...44...4.",
    ".11111111..1111111111111111.1..11.1.11...1.",
    ".11111111..1111111111111111.1..11.1.11...1.",
    "...........................................",
    ".11111111..111.....11111111.1..11.1.11...1.",
    "...........................................",
    "...........................................",
    ".11111111111111111111111111.1..11.1.11...1.",
    ".11111111111111111111111111.1..11.1.11...1.",
    "...........................................",
    ".11111111..1111111111111111.1..11.1.11...1.",
    "...........................................",
    ".11111111..1111111111111111.1..11.1.11...1.",
    ".11111111..1...111111111111.1..11.1.11...1.",
    "...........................................",
    "...........................................",
    "...........................................",
    ".11111111..1...111111111111.1..11.1.11...1.",
    "...........................................",
};
struct OriginalTrait {int id,c1,c2,e1,e2,cv1,cv2,self,v1,v2;};
static const OriginalTrait original_traits[]={   // the 205 traits of the original data
    {1,0,0,1,0,0,0,-1,1,0},{2,0,0,2,0,0,0,-1,1,0},{3,0,0,3,0,0,0,-1,1,0},{4,37,37,4,0,0,0,0,6,0},{5,37,37,5,0,0,0,0,6,0},{6,37,37,6,0,0,0,0,6,0},
    {7,37,37,7,0,0,0,0,6,0},{8,37,37,8,0,0,0,0,6,0},{9,12,1,6,8,0,0,0,4,4},{10,9,37,5,0,0,0,0,3,0},{11,9,37,6,0,0,0,0,3,0},{12,9,37,7,0,0,0,0,3,0},
    {13,9,37,8,0,0,0,0,3,0},{14,9,37,19,0,0,0,0,2,0},{15,10,37,5,0,0,0,0,-3,0},{16,10,37,6,0,0,0,0,-3,0},{17,10,37,7,0,0,0,0,-3,0},
    {18,10,37,8,0,0,0,0,-3,0},{19,10,37,19,0,0,0,0,-2,0},{20,0,0,13,0,0,0,-1,20,0},{21,9,1,13,0,0,0,0,10,0},{22,10,1,13,80,0,0,0,-10,-4},
    {23,9,1,80,0,0,0,0,10,0},{24,10,1,80,0,0,0,0,-10,0},{25,30,1,13,0,0,0,12,30,0},{26,40,1,79,0,0,0,-1,10,0},{27,40,11,79,0,0,0,-1,10,0},
    {28,39,1,79,0,0,0,-1,10,0},{29,39,1,79,0,0,0,-1,-10,0},{30,0,0,20,0,0,0,-1,20,0},{31,0,0,20,0,0,0,-1,-20,0},{32,9,1,20,0,0,0,0,20,0},
    {33,4,1,13,7,0,0,0,10,4},{34,4,1,13,0,0,0,0,-10,0},{35,4,1,19,0,0,0,0,-2,0},{36,0,0,96,0,0,0,-1,1,0},{37,0,0,21,0,0,0,-1,1,0},
    {38,0,0,22,0,0,0,-1,1,0},{39,0,0,23,0,0,0,-1,1,0},{40,0,0,24,0,0,0,-1,1,0},{41,0,0,9,0,0,0,-1,-20,0},{42,0,0,10,0,0,0,-1,-20,0},
    {43,0,0,11,0,0,0,-1,-20,0},{44,0,0,12,0,0,0,-1,-20,0},{45,9,1,10,0,0,0,0,50,0},{46,9,1,11,0,0,0,0,50,0},{47,9,1,12,0,0,0,0,50,0},
    {48,9,1,9,0,0,0,0,50,0},{49,10,1,10,0,0,0,0,-20,0},{50,10,1,11,0,0,0,0,-20,0},{51,10,1,12,0,0,0,0,-20,0},{52,10,1,9,0,0,0,0,-20,0},
    {53,0,0,25,0,0,0,-1,1,0},{54,0,0,26,0,0,0,-1,30,0},{55,0,0,81,0,0,0,-1,1,0},{56,0,0,27,0,0,0,-1,30,0},{57,0,0,27,0,0,0,-1,-30,0},
    {58,0,0,28,0,0,0,-1,30,0},{59,0,0,14,0,0,0,-1,30,0},{60,0,0,14,0,0,0,-1,-30,0},{61,0,0,29,0,0,0,-1,30,0},{62,0,0,30,0,0,0,-1,30,0},
    {63,0,0,32,0,0,0,-1,20,0},{64,0,0,94,0,0,0,-1,30,0},{65,28,1,19,0,0,0,0,2,0},{66,28,1,62,0,0,0,0,10,0},{67,19,37,51,55,0,0,0,1,1},
    {68,14,1,19,0,0,0,0,2,0},{69,16,1,19,0,0,0,0,2,0},{70,15,1,19,0,0,0,0,2,0},{71,16,1,88,19,0,0,0,1,2},{72,16,1,89,19,0,0,0,1,2},
    {73,16,1,93,19,0,0,0,1,2},{74,16,1,90,19,0,0,0,1,2},{75,17,1,91,19,0,0,0,1,2},{76,15,1,92,19,0,0,0,1,2},{77,0,0,52,0,0,0,-1,1,0},
    {78,0,0,56,0,0,0,-1,1,0},{80,28,1,95,0,0,0,0,10,0},{81,0,0,49,0,0,0,-1,1,0},{84,0,0,82,0,0,0,-1,10,0},{85,0,0,57,0,0,0,-1,30,0},
    {86,9,1,53,106,0,0,0,1,1},{87,9,1,54,0,0,0,0,1,0},{88,0,0,53,54,0,0,-1,1,1},{91,34,1,19,0,0,0,0,2,0},{92,20,1,19,0,3000,0,0,2,0},
    {93,20,1,19,0,3000,0,0,-2,0},{94,22,1,19,0,0,0,0,-2,0},{95,22,1,9,0,0,0,0,-20,0},{96,21,1,19,0,0,0,0,2,0},{97,41,37,4,51,0,0,0,6,1},
    {98,25,1,7,0,0,0,0,6,0},{99,25,1,19,0,0,0,0,-2,0},{105,31,1,19,0,0,0,0,4,0},{106,32,1,19,0,0,0,0,4,0},{107,9,1,62,0,0,0,0,10,0},
    {108,26,1,55,0,0,0,0,1,0},{109,0,0,15,0,0,0,0,10,0},{110,0,0,33,0,0,0,0,30,0},{111,0,0,34,0,0,0,0,30,0},{112,0,0,35,0,0,0,0,30,0},
    {113,0,0,36,0,0,0,0,30,0},{114,0,0,37,0,0,0,0,30,0},{115,0,0,38,0,0,0,0,30,0},{116,0,0,39,0,0,0,0,30,0},{117,0,0,17,0,0,0,0,30,0},
    {118,0,0,16,0,0,0,0,30,0},{119,0,0,18,0,0,0,0,50,0},{120,0,0,63,0,0,0,0,30,0},{121,0,0,64,0,0,0,0,30,0},{122,0,0,65,0,0,0,0,30,0},
    {123,0,0,66,0,0,0,0,1,0},{124,0,0,83,0,0,0,0,1,0},{125,0,0,84,0,0,0,0,1,0},{126,0,0,85,0,0,0,0,1,0},{127,0,0,86,0,0,0,0,1,0},
    {128,0,0,87,0,0,0,0,1,0},{129,0,0,67,0,0,0,0,30,0},{130,0,0,68,0,0,0,0,30,0},{132,0,0,43,0,0,0,0,30,0},{133,0,0,44,0,0,0,0,30,0},
    {134,0,0,70,0,0,0,0,20,0},{135,0,0,71,0,0,0,0,500,0},{136,0,0,72,0,0,0,0,1000,0},{138,0,0,45,126,0,0,0,30,1},{139,0,0,74,0,0,0,0,30,0},
    {140,0,0,46,0,0,0,0,50,0},{141,0,0,46,0,0,0,0,-100,0},{142,0,0,47,0,0,0,-1,30,0},{143,0,0,47,0,0,0,-1,-30,0},{144,0,0,31,0,0,0,-1,3,0},
    {145,0,0,75,0,0,0,0,30,0},{146,0,0,76,0,0,0,0,30,0},{147,0,0,48,0,0,0,0,100,0},{148,0,0,77,0,0,0,0,1000,0},{149,0,0,50,0,0,0,0,1,0},
    {150,9,1,5,7,0,0,0,6,6},{151,0,0,98,21,0,0,-1,-30,1},{152,10,1,99,0,0,0,0,30,0},{153,10,1,5,7,0,0,0,-6,-6},{154,14,1,51,0,0,0,0,1,0},
    {155,0,0,28,33,0,0,-1,100,100},{156,0,0,13,7,0,0,-1,10,3},{157,0,0,98,21,0,0,-1,-20,1},{158,9,1,62,9,0,0,0,10,50},{159,32,1,19,13,0,0,0,1,10},
    {160,37,37,4,51,0,0,0,2,1},{161,37,37,19,0,0,0,0,4,0},{162,9,1,9,0,0,0,0,50,0},{163,0,0,98,21,0,0,-1,-30,1},{164,9,1,5,7,0,0,0,4,4},
    {165,0,0,65,0,0,0,0,50,0},{166,0,0,4,0,0,0,-1,9,0},{167,10,1,4,7,0,0,0,-6,-6},{168,21,1,80,0,0,0,0,14,0},{169,9,1,80,62,0,0,0,5,5},
    {170,40,11,79,0,0,0,-1,15,0},{171,21,1,9,0,0,0,0,50,0},{172,4,1,19,0,0,0,0,4,0},{173,37,37,5,0,0,0,0,7,0},{174,0,0,82,0,0,0,-1,11,0},
    {175,0,0,44,0,0,0,0,31,0},{176,0,0,77,0,0,0,0,2000,0},{177,0,0,97,13,0,0,-1,3,10},{178,37,37,6,8,0,0,0,4,4},{179,0,0,15,0,0,0,0,11,0},
    {180,0,0,50,0,0,0,0,1,0},{181,0,0,100,0,0,0,0,1,0},{182,0,0,101,0,0,0,0,1,0},{183,0,0,102,0,0,0,-1,1,0},{184,0,0,103,0,0,0,-1,200,0},
    {185,0,0,113,0,0,0,0,20,0},{186,0,0,114,0,0,0,0,10,0},{187,0,1,115,0,0,0,-1,1,0},{188,0,1,116,0,0,0,-1,8,0},{189,9,1,117,0,0,0,0,1,0},
    {190,0,0,118,0,0,0,-1,30,0},{191,0,0,109,110,0,0,-1,100,500},{192,0,0,108,0,0,0,-1,25,0},{193,0,0,111,0,0,0,-1,20,0},{194,0,0,111,0,0,0,-1,-20,0},
    {195,0,0,112,0,0,0,-1,50,0},{196,0,0,107,0,0,0,0,1,0},{197,0,0,57,0,0,0,-1,35,0},{198,0,0,54,4,0,0,-1,1,6},{199,9,37,7,0,0,0,0,5,0},
    {200,0,0,63,0,0,0,0,40,0},{202,9,1,62,9,0,0,0,10,60},{203,0,0,13,7,0,0,-1,10,5},{204,0,0,98,21,0,0,-1,-35,1},{205,9,37,5,0,0,0,0,5,0},
    {206,0,0,18,0,0,0,0,60,0},{207,15,1,19,0,0,0,0,4,0},{208,0,0,71,72,0,0,0,500,1000},{209,0,0,44,0,0,0,0,31,0},{210,10,1,13,80,0,0,0,-10,-10},
    {211,0,0,119,0,0,0,0,50,0},{212,0,0,120,0,0,0,0,30,1},{213,0,0,122,0,0,0,0,30,0},{214,0,0,122,0,0,0,0,-30,0},{215,0,0,123,0,0,0,0,10,0},
    {216,28,1,80,0,0,0,0,20,0},{217,0,0,124,0,0,0,-1,200,0},{218,0,0,125,0,0,0,0,1,0},{219,0,0,126,0,0,0,0,1,0},
};
static names::TraitView trait_case(unsigned id,unsigned c1,int cv1,unsigned c2,int cv2,int self,unsigned e1,int v1,unsigned e2=0,int v2=0,bool lasting=false) {
    names::TraitView t{};t.id=id;t.c1=c1;t.cv1=cv1;t.c2=c2;t.cv2=cv2;t.self=self;t.e1=e1;t.v1=v1;t.e2=e2;t.v2=v2;t.lasting=lasting;return t;
}
// What a player must never read: raw numbers for kinds, broken joins, cut words.
static const wchar_t *bad_words(const std::wstring &s,bool brief) {
    static const wchar_t *const bad[]={L"조건 1",L"조건 2",L"조건 3",L"조건 4",L"효과 4",L"효과 5",L"효과 6",L"(값",L"  ",L"..",L",,",L" .",L" ,",L"이면면",L"면 면",L"니다 ",L"는 는",L"null",L"면 또",L"-",L"안의 둘레",L"면 나이가",L"면 수송 부대를",L"면 「위보」에 걸려"};
    for(const wchar_t *b:bad)if(s.find(b)!=std::wstring::npos)return b;
    if(s.empty())return L"empty";
    if(!brief && s.back()!=L'.')return L"no full stop";
    if(brief && (s.back()==L' ' || s.back()==L',' || s.back()==L'.' || s.back()==L'·'))return L"cut";
    int open=0;for(const wchar_t c:s) {if(c==L'(' || c==L'「')++open;if(c==L')' || c==L'」')--open;}
    return open?L"bracket":nullptr;
}
static unsigned trait_text_seen,trait_text_bad,trait_brief_cut;
static void trait_text_case(const names::TraitView &t) {
    using namespace names;
    ++trait_text_seen;
    const std::wstring s=trait_sentence(t),b=trait_brief(t),p=trait_problems(t);
    const wchar_t *why=bad_words(s,false);
    if(!why)why=bad_words(b,true);
    if(!why && b.size()>50)why=L"over 50";
    const EffectFit f1=effect_fit(t,0),f2=effect_fit(t,1);
    const bool wrong=f1.fit==Fit::Never || f1.fit==Fit::Always || f2.fit==Fit::Never || f2.fit==Fit::Always || (new_trait(t.id) && !t.e1);
    if(!why && wrong!=!p.empty())why=L"verdict and warning differ";
    if(!why && (f1.fit==Fit::Never || f1.fit==Fit::Empty) && (f2.fit==Fit::Never || f2.fit==Fit::Empty) && (t.e1 || t.e2) && !rout_morale(t,0) && !rout_morale(t,1) &&
        effect_reach(t.e1)!=Reach::Mixed && effect_reach(t.e2)!=Reach::Mixed && s.find(L"아무 효과도")==std::wstring::npos && t.e1!=52 && t.e2!=52)why=L"promises an effect";
    TraitClause c[6];const unsigned n=trait_clauses(t,true,c);
    if(n>1 && b.find(c[n-1].brief)==std::wstring::npos)++trait_brief_cut;
    if(!why && n && !c[0].head.empty() && b.compare(0,c[0].brief.size(),c[0].brief)==0)why=L"the condition is missing";
    if(why && ++trait_text_bad<=12) {
        std::string out;
        for(const wchar_t w:std::wstring(why)+L" | "+s+L" | "+b) {   // UTF-8; no character here is outside the first plane
            const unsigned u=static_cast<uint16_t>(w);
            if(u<0x80)out+=static_cast<char>(u);
            else if(u<0x800) {out+=static_cast<char>(0xC0|u>>6);out+=static_cast<char>(0x80|(u&63));}
            else {out+=static_cast<char>(0xE0|u>>12);out+=static_cast<char>(0x80|(u>>6&63));out+=static_cast<char>(0x80|(u&63));}
        }
        printf("trait text %u: %u(%d) %u(%d) self %d, %u %d / %u %d: %s\n",t.id,t.c1,t.cv1,t.c2,t.cv2,t.self,t.e1,t.v1,t.e2,t.v2,out.c_str());
    }
}
static void test_trait_text() {
    using namespace names;
    // 1. the verdict against what the original did
    for(unsigned a=0;a<43;++a)for(unsigned b=0;b<43;++b) {
        const EffectFit f=effect_fit(trait_case(300,a,a==20?60000:0,b,b==20?60000:0,0,5,1),0);
        const char r=recon_pairs[a][b];const bool men=range_condition(a) && b>=21 && b<=24;
        if(r!='.')CHECK(f.fit==Fit::Works && f.own==(r=='1') && f.range==(r!='1'));
        else if(a==30 || a==38 || b==38 || rout_condition(a) || men || (range_condition(a) && f.range))continue;   // read elsewhere, not run, or no such unit stood there
        else {if(f.fit!=Fit::Never)printf("pair %u %u\n",a,b);CHECK(f.fit==Fit::Never);}
    }
#ifndef NO_RUNTIME_LOG   // about ten seconds and the same code in both builds: once is enough
    // 2. every condition pair x effect x 자기 부대, then every effect pair under the shapes of a trait
    const int signs[3]={-3,0,3};
    for(unsigned a=0;a<43;++a)for(unsigned b=0;b<43;++b)for(unsigned e=0;e<128;++e)for(int self:{-1,0,12}) {   // 250: a trait whose 자기 부대 the user sets
        const int v=signs[(a+b+e)%3];
        trait_text_case(trait_case(250,a,3,b,3,self,e,switch_effect(e)?1:v?v:3,0,0,self==12));
    }
    for(unsigned e=0;e<128;++e)for(int v:{-32768,-300,-100,-1,0,1,30,2000,32767})for(unsigned a:{0u,9u,20u,25u,30u,37u,39u,40u})trait_text_case(trait_case(300,a,a==20?99999999:v,1,0,a==0?-1:a==30?12:0,e,v,0,0,a==30));
    struct Shape {unsigned c1,c2;int self;};
    const Shape shapes[]={{0,0,-1},{0,0,0},{25,1,0},{25,37,0},{37,37,0},{9,1,0},{9,25,-1},{10,37,0},{21,5,0},{30,1,12},{39,1,-1},{40,1,-1},{17,20,0},{41,31,0}};
    for(const Shape &h:shapes)for(unsigned e1=0;e1<128;++e1)for(unsigned e2=0;e2<128;++e2)
        for(unsigned id:{250u,300u})trait_text_case(settled(trait_case(id,h.c1,3,h.c2,3000,h.self,e1,switch_effect(e1)?1:30,e2,switch_effect(e2)?1:-20,h.self==12)));
    printf("trait text: %u combinations, %u bad, %u descriptions without the last effect\n",trait_text_seen,trait_text_bad,trait_brief_cut);
#endif
    CHECK(trait_text_bad==0);
    // 3. the original's own traits work, but for the markers, the empty ones and 해독 by its number
    for(const OriginalTrait &o:original_traits) {
        const TraitView t=trait_case(o.id,o.c1,o.cv1,o.c2,o.cv2,o.self,o.e1,o.v1,o.e2,o.v2,o.self==12);
        trait_text_case(t);
        for(unsigned k=0;k<2;++k) {
            const unsigned e=k?t.e2:t.e1;const Fit f=effect_fit(t,k).fit;
            if(!marker_effect(e) && f!=Fit::Empty && f!=Fit::Works) {printf("original trait %d effect %u: %d\n",o.id,e,static_cast<int>(f));CHECK(false);}
        }
    }
    CHECK(trait_text_bad==0);
    // 4. sentences the user reads
    CHECK(!trait_problems(trait_case(300,1,0,1,0,0,0,0)).empty() && trait_problems(trait_case(120,1,0,1,0,0,0,0)).empty());   // 235C10: no effect = no such trait, for a new number only
    CHECK(trait_sentence(trait_case(300,25,0,1,0,0,5,3))==L"퇴각 중이면 공군이 3단계(15%) 오릅니다.");
    CHECK(trait_sentence(trait_case(300,25,0,6,0,0,5,3,51,1))==L"퇴각 중이고 혼란에 빠지면 공군이 3단계(15%) 오르고 적의 ZOC를 무시하고 움직입니다.");
    CHECK(trait_sentence(trait_case(300,9,5,25,0,0,7,-2))==L"둘레 5칸 안의 퇴각 중인 다른 아군 부대는 방어가 2단계(10%) 떨어집니다.");
    CHECK(trait_sentence(trait_case(300,25,0,1,0,0,5,3,46,20))==L"퇴각 중이면 공군이 3단계(15%) 오릅니다. 조건과 상관없이 늘 봉록이 20% 줄어듭니다.");
    CHECK(trait_problems(trait_case(300,25,0,1,0,0,5,3,46,20)).find(L"봉록")!=std::wstring::npos);
    CHECK(trait_sentence(trait_case(300,30,0,1,0,12,13,30,0,0,true))==L"공격받으면 하루 동안 사기가 30% 덜 떨어집니다.");
    CHECK(effect_fit(trait_case(300,30,0,1,0,12,13,30),0).fit==Fit::Never);          // no lasting flag: recon turned it off at once
    CHECK(trait_sentence(trait_case(300,39,0,1,0,-1,79,10))==L"둘레 3칸 안에서 아군 부대가 무너지면 사기가 10 오릅니다.");
    CHECK(effect_fit(trait_case(300,40,0,11,0,-1,79,10),0).fit==Fit::Never && effect_fit(trait_case(27,40,0,11,0,-1,79,10),0).range);
    CHECK(effect_fit(trait_case(300,0,0,0,0,-1,51,1),0).fit==Fit::Never && effect_fit(trait_case(300,36,0,1,0,0,51,1),0).fit==Fit::Works);
    CHECK(effect_fit(trait_case(300,0,0,0,0,0,54,1),0).fit==Fit::Never && effect_fit(trait_case(300,9,0,1,0,0,54,1),0).range);
    CHECK(trait_radius(300,21,9)==3 && trait_radius(300,9,9)==9 && trait_radius(20,9,9)==3 && trait_radius(300,2,9)==1);
    CHECK(trait_sentence(trait_case(9,12,0,1,0,0,6,4,8,4))==L"병기 진형이면 공성과 파성이 4단계(20%) 오릅니다.");
    CHECK(trait_sentence(trait_case(300,25,0,1,0,0,97,3))==L"퇴각 중이고 나이가 많으면 모든 능력이 3단계(15%) 이상 오릅니다.");
    CHECK(trait_sentence(trait_case(300,10,0,32,0,0,5,-3))==L"둘레 3칸 안의 적 부대 가운데 둘레 3칸 안에 적 부대가 3개 이상인 부대는 공군이 3단계(15%) 떨어집니다.");
    CHECK(trait_brief(trait_case(10,9,0,37,0,0,5,3))==L"둘레 3칸 다른 아군 부대 공군 +3단계(함선, 병기 외)");
    CHECK(kind_fits(trait_case(300,0,0,0,0,-1,0,0),5,124) && listed_kind(false,124) && !listed_kind(false,58));
    // 39 / 40 with another effect (25A880 reads +0xB8 and +0xBC, recon: 공군 +10 under 40 = morale 50 -> 60): what happens is said, and the warning stays
    {const TraitView t=trait_case(300,39,0,1,0,-1,5,3);CHECK(effect_fit(t,0).fit==Fit::Always && !trait_problems(t).empty());
        CHECK(trait_sentence(t)==L"둘레 3칸 안에서 아군 부대가 무너지면 사기가 3 오릅니다. 조건과 상관없이 늘 공군이 3단계(15%) 오릅니다.");}
    CHECK(trait_sentence(trait_case(250,40,0,1,0,0,5,3))==L"둘레 3칸 안에서 아군이 적 부대를 격파하면 사기가 3 오릅니다.");
    CHECK(trait_sentence(trait_case(300,39,0,1,0,-1,79,10,79,5))==L"둘레 3칸 안에서 아군 부대가 무너지면 사기가 15 오릅니다.");
    CHECK(rout_morale(trait_case(300,40,0,37,0,-1,79,10,5,-3),0)==0 && rout_morale(trait_case(300,40,0,37,0,-1,79,10,5,-3),1)==1);
    // a new trait: 자기 부대 and 지속 as 21A220 leaves them
    CHECK(settled(trait_case(300,0,0,0,0,0,5,3)).self==-1 && settled(trait_case(300,0,0,0,0,-1,77,1000)).self==0 && settled(trait_case(300,25,0,1,0,-1,5,3)).self==0);
    CHECK(settled(trait_case(300,40,0,1,0,0,79,3)).self==-1 && settled(trait_case(255,25,0,1,0,-1,5,3)).self==-1);
    {const TraitView t=settled(trait_case(300,30,0,1,0,-1,13,30));CHECK(t.self==12 && t.lasting && effect_fit(t,0).fit==Fit::Works && trait_problems(t).empty());}
    CHECK(effect_fit(settled(trait_case(300,25,0,1,0,0,0,0,5,3)),1).fit==Fit::Never && effect_fit(trait_case(250,25,0,1,0,0,0,0,5,3),1).fit==Fit::Works);
    CHECK(kind_fits(trait_case(300,0,0,0,0,-1,5,3),0,30) && !kind_fits(trait_case(250,0,0,0,0,-1,5,3),0,30));
    // 5. the pickers
    CHECK(kind_fits(trait_case(300,0,0,0,0,-1,5,3),0,25) && !kind_fits(trait_case(300,0,0,0,0,-1,46,20),0,25) && !kind_fits(trait_case(300,14,0,1,0,0,5,3),2,15));
    CHECK(!kind_fits(trait_case(300,25,0,1,0,0,0,0),5,117) && kind_fits(trait_case(300,9,0,1,0,0,0,0),5,117) && !kind_fits(trait_case(300,0,0,0,0,0,0,0),0,33));
}
