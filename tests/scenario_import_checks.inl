// map1224-42~46: a folder of changed game files -> a scenario of ours. Made-up files of the right shape; not an in-game check.
#include "../src/scenario_import.h"
static void put_words(std::string &b,size_t at,const std::wstring &s) {for(size_t i=0;i<=s.size();++i) {const uint16_t c=i<s.size()?static_cast<uint16_t>(s[i]):uint16_t(0);memcpy(&b[at+i*2],&c,2);}}
static void put_head(std::string &b,const scenario_import::Table &t) {memcpy(&b[t.at-8],&t.id,4);memcpy(&b[t.at-4],&t.rows,4);}
static std::string text_file(const std::vector<std::wstring> &lines,char kind=2) {
    std::string t(0x18,'\0');t[0]='X';t[1]='L';const uint16_t ver=0x13,n=static_cast<uint16_t>(lines.size()),stride=4;const uint32_t base=0x18;memcpy(&t[2],&ver,2);memcpy(&t[8],&n,2);memcpy(&t[10],&stride,2);memcpy(&t[16],&base,4);
    std::string places,body;for(const auto &l:lines) {const uint32_t at=static_cast<uint32_t>(lines.size()*4+body.size());places.append(reinterpret_cast<const char *>(&at),4);std::string s((l.size()+1)*2,'\0');put_words(s,0,l);body+=s;}
    t+=places+body;const uint32_t in[3]={1,12,static_cast<uint32_t>(t.size())},out[3]={1,12,static_cast<uint32_t>(t.size()+12)};
    const std::string plain=std::string(reinterpret_cast<const char *>(out),12)+std::string(reinterpret_cast<const char *>(in),12)+t;
    std::string f(0x800,'\0');memcpy(&f[0],"zp1",3);f[3]=kind;const uint32_t size=static_cast<uint32_t>(plain.size()),chunk=0x40000,count=1;memcpy(&f[4],&size,4);memcpy(&f[8],&chunk,4);memcpy(&f[12],&count,4);memcpy(&f[16],&size,4);return f+plain;
}
static void test_scenario_import() {
    using namespace scenario_import;
    CHECK(scene_number(L"scedaexce63.s14")==63 && scene_number(L"SCEDAEXCE03.S14")==3 && !scene_number(L"scedaexce110.s14") && !scene_number(L"scedaexce.s14") && !scene_number(L"scedaexce6a.s14") && !scene_number(L"fixdataexce.s14"));
    CHECK(scene_number(L"scedaexce08(간웅 천하를훔치다 이민족o).s14")==8 && scene_number(L"scedaexce21(황제난립).s14")==21 && !scene_number(L"scedaexce110(x).s14") && !scene_number(L"scedaexce08(x.s14") && !scene_number(L"scedaexce(8).s14"));
    std::string head(HeadSize,'\0'),body(SceneSize,'\1'),common(CommonSize,'\2');head[0]=0x66;memcpy(&head[4],"SN14SCEXVER0001",15);head[HeaderNumberAt]=22;head[HeaderCategoryAt]=1;head[HeaderYearAt]=static_cast<char>(200);head[HeaderMonthAt]=1;
    put_header_text(head,HeaderNameAt,NameChars,L"적벽대전");put_header_text(head,HeaderIntroAt,IntroChars,L"원래 소개");put_head(body,People);
    for(const Table &t:{Tactics,Kingdoms,Traits}) {put_head(common,t);for(unsigned k=0;k<t.rows;++k)put_words(common,t.at+k*t.row,L"가");}
    for(unsigned k=0;k<People.rows;++k) {const uint16_t n=static_cast<uint16_t>(k),face=static_cast<uint16_t>(k);memcpy(&body[People.at+k*People.row+PersonOwn],&n,2);memcpy(&body[People.at+k*People.row+PersonFace],&face,2);}
    std::vector<std::wstring> lines(0x188+40,L"원래 글");
    Files f;f.folder=L"조선";f.scene_here=scenario_body::pack(head,body);f.common_here=scenario_body::pack(std::string(HeadSize,'\0'),common);f.texts_here=text_file(lines);
    std::string h=head,b=body,c=common;put_header_text(h,HeaderNameAt,NameChars,L"임진년");h[HeaderYearAt]=static_cast<char>(210);h[HeaderMonthAt]=4;
    const uint16_t own=7003,none=7009;memcpy(&b[People.at+5*People.row+PersonFace],&own,2);memcpy(&b[People.at+6*People.row+PersonFace],&none,2);b[40]=77;b[600000]=9;
    put_words(c,Traits.at+220*Traits.row,L"학익진");c[Traits.at+220*Traits.row+0x95]=3;const int32_t value=-500;memcpy(&c[Traits.at+220*Traits.row+0xA4],&value,4);put_words(c,Traits.at+220*Traits.row+0x2C,L"배의 설명");
    put_words(c,Tactics.at+174*Tactics.row,L"거북선");c[Tactics.at+174*Tactics.row+0x50]=3;put_words(c,Kingdoms.at+49*Kingdoms.row,L"조선");put_words(c,Kingdoms.at+49*Kingdoms.row+0x16,L"나라 설명");
    lines[0x188+5]=L"충무공의 글";lines[3]=L"다른 글";
    f.scene=scenario_body::pack(h,b);f.common=scenario_body::pack(std::string(HeadSize,'\0'),c);f.texts=text_file(lines);
    const auto face=[](uint32_t v)->uint32_t {return v==7003?555u:0u;};const Result r=import(f,face);const auto &ops=r.s.edits.ops;
    CHECK(r.error.empty() && r.s.base==22 && r.s.name==L"임진년" && r.s.year==210 && r.s.month==4 && r.s.fact==-1 && r.faces.size()==1 && r.faces[0]==7003);
    const auto has=[&](OpKind k,uint32_t a,uint32_t field_no,uint32_t v) {for(const Op &o:ops)if(o.kind==k && o.a==a && o.b==field_no)return o.c==v;return false;};
    const auto said=[&](uint32_t a,uint32_t kind) {for(const Op &o:ops)if(o.kind==OpKind::Text && o.a==a && o.b==kind)return text_of(o.c);return std::wstring();};
    CHECK(has(OpKind::PersonFieldSet,5,FieldFace,7003) && has(OpKind::PersonFieldSet,6,FieldFace,7009) && has(OpKind::NumberTag,NumberFace,7003,555));
    CHECK(has(OpKind::TraitDef,220,2,3) && has(OpKind::TraitDef,220,3,static_cast<uint32_t>(value)) && !has(OpKind::TraitDef,220,0,2) && said(220,TextTraitDesc)==L"배의 설명" && has(OpKind::TacticDef,174,0,3) && said(174,TextTacticName)==L"거북선");
    CHECK(said(49,TextKingdomName)==L"조선" && said(49,TextKingdomDesc)==L"나라 설명" && said(5,TextBio)==L"충무공의 글");
    bool other_words=false,no_picture=false;for(const auto &l:r.left) {other_words=other_words || l.find(L"열전이 아닌 글 1")!=std::wstring::npos;no_picture=no_picture || l.find(L"그림이 없는")!=std::wstring::npos;}CHECK(other_words && no_picture);
    {   // map1224-62: pictures put in place of the game's own: numbers from the last one down, one number for one picture, never a number a face has
        const auto art=[](unsigned id,bool letter)->uint32_t {return id==174?(letter?901u:900u):id==175 && !letter?900u:0u;};const Result p=import(f,face,art);unsigned cut=0,word=0,tags=0;
        for(const Op &o:p.s.edits.ops) {cut+=o.kind==OpKind::TacticDef && o.b==TacticFieldCutFace && o.c==7999 && (o.a==174 || o.a==175);word+=o.kind==OpKind::TacticDef && o.a==174 && o.b==TacticFieldLetter && o.c==7998;tags+=o.kind==OpKind::NumberTag && o.a==NumberFace && ((o.b==7999 && o.c==900) || (o.b==7998 && o.c==901));}
        CHECK(cut==2 && word==1 && tags==2 && p.art.size()==2 && p.faces.size()==1);
        unsigned wrong=9;Scenario again;CHECK(parse_scenario(serialize_scenario(p.s),again,&wrong) && !wrong && again.edits.ops.size()==p.s.edits.ops.size());
    }
    // the file: read again, and the body the game gets is the maker's
    Scenario back;unsigned bad=9;CHECK(parse_scenario(serialize_scenario(r.s),back,&bad) && !bad && back.body==r.s.body && back.edits.ops.size()==ops.size());
    std::string plain=body;CHECK(scenario_body::apply_line(plain,back.body)==scenario_body::Good && plain==b);
    // the same files, another edition of the game, something else
    Files same;same.folder=L"같음";same.scene=same.scene_here=f.scene_here;const Result s=import(same,face);CHECK(s.error.empty() && s.moved.empty() && s.s.body.empty() && s.s.edits.ops.empty() && s.s.name==L"같음");
    Files wrong=f;wrong.scene=scenario_body::pack(h,b.substr(0,b.size()-4));CHECK(!import(wrong,face).error.empty());wrong.scene=f.scene.substr(0,5000);CHECK(!import(wrong,face).error.empty());wrong.scene="x";CHECK(!import(wrong,face).error.empty());
    wrong=f;wrong.common=wrong.common.substr(0,900);wrong.texts=wrong.texts.substr(0,0x810);const Result w=import(wrong,face);CHECK(w.error.empty() && w.left.size()>=2);
    std::string out;CHECK(!text_unpack(text_file(lines,0),out) && !text_unpack("zp1",out));   // said to be packed and is not
    CHECK(bio_line(1)==0x189 && bio_line(2001)==0x7D1-0x260 && !bio_line(3001) && !bio_line(4201) && bio_line(5101)==5101-0xCEC);
}
