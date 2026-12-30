#pragma once
// map1224-42~46 (user 2026-12-24 「사람들이 기존에는 … 에디터로 원작 파일을 막 수정해서 이런식으로 공유했어 … 우리는 이걸 파일 1개로 묶고 싶은데」): a folder of
// game files that somebody changed becomes a scenario of ours. The body of the scenario goes over as it is (scenario_body.h); the common tables - 개성,
// 전법, 국호 of fixdataexce and the 열전 of msgdata_exce - and the numbers of the added faces become ordinary edits, so the PC that opens it keeps its own
// files. Pure functions, no game call. Included after scenario_editor_model.h and scenario_share.h.
// Places (San14Library data_formats_game.md 3; checked against three shared folders 2026-12-24): a table = u32 id, u32 rows, rows. The strings of a row lie
// 0x10 further in the game's object.
#include "advisor_face_files.h"
#include <functional>
namespace scenario_import {
using namespace sedit;
struct Table {size_t at,row;unsigned id,rows;};
constexpr Table Tactics{0x2E099,94,12,201},Kingdoms{0x33BD3,127,14,101},Traits{0x405CD,170,22,356},People{0xAE14,316,10,1851};
constexpr size_t PersonFace=148,PersonOwn=150,HeadSize=754,CommonSize=367805,SceneSize=668563;
inline uint32_t u32(const std::string &b,size_t at) {uint32_t v=0;memcpy(&v,b.data()+at,4);return v;}
inline uint16_t u16(const std::string &b,size_t at) {uint16_t v=0;memcpy(&v,b.data()+at,2);return v;}
inline uint8_t u8(const std::string &b,size_t at) {return static_cast<uint8_t>(b[at]);}
inline bool stands(const std::string &b,const Table &t) {return b.size()>=t.at+t.row*t.rows && u32(b,t.at-8)==t.id && u32(b,t.at-4)==t.rows;}
inline std::wstring words(const std::string &b,size_t at,unsigned most) {std::wstring s;for(unsigned i=0;i<most;++i) {const uint16_t c=u16(b,at+i*2);if(!c)break;s+=static_cast<wchar_t>(c);}return s;}
// ---- msgdata_exce: "zp1", 0, plain size, chunk size, chunks, their sizes; at 0x800 the chunks, 0x80 apart: u32 (size - 4) + zlib. "zp1", 2 (the tools people used) = plain bytes
inline bool text_unpack(const std::string &f,std::string &out) {
    out.clear();if(f.size()<0x800 || memcmp(f.data(),"zp1",3) || (f[3]!=0 && f[3]!=2))return false;
    const bool packed=f[3]==0;   // 2 = the chunks are the plain bytes
    const uint32_t plain=u32(f,4),n=u32(f,12);if(!plain || plain>(16u<<20) || !n || n>(0x800-16)/4)return false;
    size_t p=0x800;std::vector<uint8_t> part;out.reserve(plain);
    for(uint32_t i=0;i<n;++i) {
        const uint32_t size=u32(f,16+4*i);if(!size || p>f.size() || size>f.size()-p)return false;
        part.clear();
        if(!packed)out.append(f,p,size);
        else {if(size<=4 || u32(f,p)!=size-4 || !face_files::inflate_zlib(reinterpret_cast<const uint8_t *>(f.data())+p+4,size-4,part,plain))return false;out.append(part.begin(),part.end());}
        if(out.size()>plain)return false;
        p=(p+size+0x7F)&~static_cast<size_t>(0x7F);
    }
    return out.size()==plain;
}
struct Lines {   // the first of the inner tables (30E0B0 reads the 열전 there): "XL", 0x13, rows, u32 places from its base
    const std::string *b=nullptr;size_t base=0,rows=0,end=0;
    bool read(const std::string &s) {
        rows=0;if(s.size()<16 || u32(s,0)<1)return false;
        const size_t a=u32(s,4);if(a>s.size() || s.size()-a<12)return false;
        const size_t t=a+u32(s,a+4),size=u32(s,a+8);if(t>s.size() || size>s.size()-t || size<0x18 || s[t]!='X' || s[t+1]!='L' || u16(s,t+2)!=0x13)return false;
        const size_t n=u16(s,t+8),from=u32(s,t+16);if(u16(s,t+10)!=4 || from>size || n*4>size-from)return false;
        b=&s;base=t+from;rows=n;end=t+size;return true;
    }
    std::wstring line(size_t i) const {
        std::wstring s;if(!b || i>=rows)return s;
        for(size_t p=base+u32(*b,base+i*4);p+2<=end;p+=2) {const uint16_t c=u16(*b,p);if(!c)break;s+=static_cast<wchar_t>(c);}
        return s;
    }
};
inline unsigned bio_line(unsigned n) {   // 30E0B0; 0 = a number whose words are not in this file
    if((n>=3001 && n<=3150) || (n>=4201 && n<=4400))return 0;
    const unsigned at=n>=2001 && n<=2088?n-0x260:n>=5101 && n<=5200?n-0xCEC:n>=4101 && n<=4200?n-0x9CC:n+0x188;return at<0x1809?at:0;
}
struct Files {   // plain bytes of files; the ones that are not there are empty
    std::string scene,scene_here,common,common_here,texts,texts_here;std::wstring folder;
};
struct Result {Scenario s;std::vector<uint32_t> faces;std::map<uint32_t,uint32_t> art;   // art: number -> tag
    std::vector<std::wstring> moved,left;std::wstring error;};
inline void put(Result &r,const Op &o,unsigned &lost) {if(op_valid(o))r.s.edits.put(o);else ++lost;}
inline Op words_op(unsigned a,unsigned kind,const std::wstring &s) {return Op{OpKind::Text,a,kind,intern_text(s)};}
inline std::wstring count_of(const wchar_t *what,size_t n,const wchar_t *unit) {return std::wstring(what)+L" "+std::to_wstring(n)+unit;}
// The bytes of a row that differ and lie in none of the known places. The second copy of a name (the word it is sorted by) follows the name by itself.
template<size_t N> inline unsigned unknown_bytes(const std::string &a,const std::string &b,size_t at,size_t row,const size_t (&known)[N][2]) {
    unsigned n=0;for(size_t i=0;i<row;++i) {if(a[at+i]==b[at+i])continue;bool in=false;for(const auto &k:known)in=in || (i>=k[0] && i<k[1]);if(!in)++n;}return n;
}
inline void common_tables(const std::string &mine,const std::string &here,Result &r) {
    unsigned lost=0,other=0,cut=0,traits=0,tactics=0,kingdoms=0;
    if(mine.size()!=CommonSize || here.size()!=mine.size() || !stands(mine,Traits) || !stands(here,Traits) || !stands(mine,Tactics) || !stands(here,Tactics) || !stands(mine,Kingdoms) || !stands(here,Kingdoms)) {
        r.left.push_back(L"공통 자료(fixdataexce.s14): 지금 게임과 판이 달라 개성·전법·국호를 옮기지 않았습니다");return;
    }
    static const size_t trait_known[][2]={{0,0xA0},{0xA0,0xA8}},tactic_known[][2]={{0,0x34},{0x50,0x5D}},kingdom_known[][2]={{0,0x7C}};
    for(unsigned id=1;id<Traits.rows && id<=MaxTrait;++id) {
        const size_t at=Traits.at+id*Traits.row;if(!memcmp(&mine[at],&here[at],Traits.row))continue;
        ++traits;other+=unknown_bytes(mine,here,at,Traits.row,trait_known);
        const std::wstring name=words(mine,at,off::TraitNameChars);if(name!=words(here,at,off::TraitNameChars))for(const Op &o:trait_name_ops(id,name))put(r,o,lost);
        const auto value=[&](const std::string &b,unsigned f)->int32_t {
            switch(f) {
            case 0:return u8(b,at+0x94);case 1:return static_cast<int32_t>(u32(b,at+0xA0));case 2:return u8(b,at+0x95);case 3:return static_cast<int32_t>(u32(b,at+0xA4));
            case 4:return static_cast<int16_t>(u16(b,at+0x96));case 5:return u8(b,at+0x98);case 6:return static_cast<int16_t>(u16(b,at+0x99));case 7:return u8(b,at+0x9B);
            case 8:return static_cast<int16_t>(u16(b,at+0x9C));case 9:return u8(b,at+0x9E);default:return u8(b,at+0x9F);
            }
        };
        bool rule=false;
        for(unsigned f=0;f<TraitFieldBase;++f) {const int32_t v=value(mine,f);if(v==value(here,f) || (f==TraitFieldFlags && new_trait_number(id)))continue;uint32_t c=0;memcpy(&c,&v,4);put(r,Op{OpKind::TraitDef,id,f,c},lost);rule=true;}
        const std::wstring desc=words(mine,at+0x2C,off::TraitDescChars+2);cut+=desc.size()>text_limit(TextTraitDesc);if(!desc.empty() && (rule || desc!=words(here,at+0x2C,off::TraitDescChars+2)))put(r,words_op(id,TextTraitDesc,desc.substr(0,text_limit(TextTraitDesc))),lost);
    }
    for(unsigned id=1;id<Tactics.rows && id<=MaxTactic;++id) {
        const size_t at=Tactics.at+id*Tactics.row;if(!memcmp(&mine[at],&here[at],Tactics.row))continue;
        ++tactics;other+=unknown_bytes(mine,here,at,Tactics.row,tactic_known);
        const std::wstring name=words(mine,at,off::TacticNameChars);if(!name.empty() && name!=words(here,at,off::TacticNameChars))put(r,words_op(id,TextTacticName,name),lost);
        const auto value=[&](const std::string &b,unsigned f)->uint32_t {
            if(f<TacticFieldMask)return u8(b,at+0x50+f);
            switch(f) {
            case TacticFieldMask:return u32(b,at+0x59);case TacticFieldFamily:return u8(b,at+0x30);case TacticFieldWait:return u16(b,at+0x31);
            case TacticFieldSiege:return u8(b,at+0x33)&1u;case TacticFieldUsable:return u8(b,at+0x33)>>1&1u;case TacticFieldAbility:return u8(b,at+0x58);default:return 0;
            }
        };
        for(unsigned f=0;f<TacticFieldBase;++f) {const uint32_t v=value(mine,f);if(v!=value(here,f))put(r,Op{OpKind::TacticDef,id,f,v},lost);}
        if((u8(mine,at+0x33)^u8(here,at+0x33))&~3u)++other;
    }
    for(unsigned id=1;id<Kingdoms.rows && id<=MaxKingdom;++id) {
        const size_t at=Kingdoms.at+id*Kingdoms.row;if(!memcmp(&mine[at],&here[at],Kingdoms.row))continue;
        ++kingdoms;other+=unknown_bytes(mine,here,at,Kingdoms.row,kingdom_known);
        const std::wstring name=words(mine,at,4),desc=words(mine,at+0x16,KingdomDescChars);
        if(!name.empty() && name!=words(here,at,4))put(r,words_op(id,TextKingdomName,name),lost);
        if(!desc.empty() && desc!=words(here,at+0x16,KingdomDescChars))put(r,words_op(id,TextKingdomDesc,desc),lost);
    }
    size_t rest=0;for(size_t i=0;i<mine.size();++i)if(mine[i]!=here[i]) {bool in=false;for(const Table &t:{Tactics,Kingdoms,Traits})in=in || (i>=t.at && i<t.at+t.row*t.rows);rest+=!in;}
    if(traits)r.moved.push_back(count_of(L"개성",traits,L"개"));
    if(tactics)r.moved.push_back(count_of(L"전법",tactics,L"개(이름·효과·범위·진형)"));
    if(kingdoms)r.moved.push_back(count_of(L"국호",kingdoms,L"개"));
    if(lost)r.left.push_back(count_of(L"개성·전법·국호에서 우리 편집기가 받지 않는 값",lost,L"개"));
    if(cut)r.left.push_back(L"개성 설명 "+std::to_wstring(cut)+L"개는 길어서 "+std::to_wstring(text_limit(TextTraitDesc))+L"자까지만 옮겼습니다");
    if(other)r.left.push_back(count_of(L"개성·전법·국호에서 뜻을 모르는 자리",other,L"바이트"));
    if(rest)r.left.push_back(count_of(L"공통 자료의 다른 표(병종·시설·정책 등)",rest,L"바이트"));
}
// face(number) = the tag of the picture in the folder, 0 = it is not there. art(tactic, writing?) = the tag of the picture somebody put in place of the game's own
// cut-in or writing of a tactic, 0 = it is the game's own (map1224-62). Such a picture gets a number of its own, from the last one down.
inline Result import(const Files &f,const std::function<uint32_t(uint32_t)> &face,const std::function<uint32_t(unsigned,bool)> &art={}) {
    Result r;size_t head=0,head_here=0;std::string mine,here;
    if(!scenario_header_ok(f.scene) || !scenario_header_ok(f.scene_here)) {r.error=L"시나리오 파일이 아닙니다";return r;}
    const unsigned base=header_number(f.scene_here);
    if(!scenario_body::unpack(f.scene,head,mine) || !scenario_body::unpack(f.scene_here,head_here,here)) {r.error=L"시나리오 파일의 압축을 풀지 못했습니다";return r;}
    if(head!=HeadSize || head_here!=head || mine.size()!=here.size() || mine.size()!=SceneSize || !stands(mine,People) || !stands(here,People)) {r.error=L"지금 게임과 판이 다른 시나리오 파일입니다";return r;}
    Scenario &s=r.s;s.base=s.edits.base=static_cast<int>(base);s.base_check=file_check(f.scene_here);s.body=scenario_body::make_line(here,mine);
    s.name=header_name(f.scene);if(s.name.empty() || s.name==header_name(f.scene_here))s.name=f.folder.substr(0,NameChars);
    if(s.name.empty())s.name=header_name(f.scene_here)+L" 가져옴";
    s.intro=header_intro(f.scene);
    if(header_year(f.scene)!=header_year(f.scene_here))s.year=header_year(f.scene);
    if(header_month(f.scene)!=header_month(f.scene_here))s.month=header_month(f.scene);
    if(header_fact(f.scene)!=header_fact(f.scene_here))s.fact=header_fact(f.scene);
    std::set<uint32_t> faces,missing;unsigned lost=0,people=0;
    const auto own=[&](uint32_t v)->uint32_t {if(!own_face_number(v))return 0;const uint32_t t=face(v);(t?faces:missing).insert(v);return t;};
    for(unsigned i=0;i<HeaderFaces;++i) {const unsigned v=header_face(f.scene,i);if(v!=header_face(f.scene_here,i)) {s.faces[i]=static_cast<int>(v);s.face_tags[i]=own(v);}}
    {   // whatever else lies in the plain part
        std::string same=f.scene_here;int none[HeaderFaces];for(unsigned i=0;i<HeaderFaces;++i)none[i]=static_cast<int>(header_face(f.scene,i));
        unsigned n=0;for(size_t i=0;i<HeadSize;++i)if(f.scene[i]!=same[i]) {
            const bool known=(i>=HeaderNameAt && i<HeaderNameAt+2*(NameChars+1)) || (i>=HeaderIntroAt && i<HeaderIntroAt+2*(IntroChars+1)) || (i>=HeaderYearAt && i<HeaderYearAt+2u) || i==HeaderMonthAt || i==HeaderFactAt || (i>=HeaderFaceAt0 && i<HeaderFaceAt0+2*HeaderFaces) || i==HeaderNumberAt;
            n+=!known;
        }
        if(n)r.left.push_back(count_of(L"시나리오 머리말에서 뜻을 모르는 자리",n,L"바이트"));
    }
    for(unsigned k=0;k<People.rows;++k) {
        const size_t at=People.at+k*People.row;people+=memcmp(&mine[at],&here[at],People.row)!=0;
        const uint32_t v=u16(mine,at+PersonFace),n=u16(mine,at+PersonOwn);if(!n || !own_face_number(v))continue;
        own(v);put(r,Op{OpKind::PersonFieldSet,n,FieldFace,v},lost);
    }
    if(!s.body.empty())r.moved.push_back(L"시나리오 본문 전체(세력·도시·관계·날짜 등)");
    if(!s.body.empty()) {   // map1224-67: crooked values. 우호도 written on one side only: the side the maker changed is meant; the rest is tidy_world
        seat_body::Place t;unsigned pairs=0;
        if(seat_body::places(mine,t) && seat_body::places(here,t))for(unsigned a=1;a<t.forces && a<=MaxForce;++a)for(unsigned b=a+1;b<t.forces && b<=MaxForce;++b) {
            const size_t x=t.force+a*329u,y=t.force+b*329u;if(!u16(mine,x) || !u16(mine,y))continue;
            const unsigned fa=static_cast<uint8_t>(mine[x+2+b]),fb=static_cast<uint8_t>(mine[y+2+a]);if(fa==fb)continue;
            const bool ca=mine[x+2+b]!=here[x+2+b],cb=mine[y+2+a]!=here[y+2+a];if(ca==cb)continue;
            const Op o{OpKind::ForceDiplo,a,b|(static_cast<uint32_t>(DiploFriend)<<8),ca?fa:fb};if(op_valid(o)) {s.edits.ops.push_back(o);++pairs;}
        }
        if(pairs)r.moved.push_back(count_of(L"한쪽만 고친 우호도(양쪽을 같게 함)",pairs,L"쌍"));
        s.edits.ops.push_back(Op{OpKind::Tidy,0,0,0});r.moved.push_back(L"태수 빈칸·관직 중복·죽은 무장의 남은 값은 새 게임을 시작할 때 바로잡음");
    }
    if(people)r.moved.push_back(count_of(L"바뀐 무장",people,L"명"));
    if(!f.common.empty() && !f.common_here.empty()) {
        size_t a=0,b=0;std::string x,y;
        if(scenario_body::unpack(f.common,a,x) && scenario_body::unpack(f.common_here,b,y))common_tables(x,y,r);else r.left.push_back(L"공통 자료(fixdataexce.s14)를 읽지 못했습니다");
    }
    if(!f.texts.empty() && !f.texts_here.empty()) {
        std::string x,y;Lines a,b;
        if(!text_unpack(f.texts,x) || !text_unpack(f.texts_here,y) || !a.read(x) || !b.read(y) || a.rows!=b.rows)r.left.push_back(L"글 파일(msgdata_exce.bin)을 읽지 못했습니다");
        else {
            std::set<unsigned> rows;for(unsigned i=0;i<a.rows;++i)if(a.line(i)!=b.line(i))rows.insert(i);
            unsigned bios=0,cut=0;const size_t all=rows.size();std::set<unsigned> used;
            for(unsigned k=0;k<People.rows;++k) {
                const unsigned n=u16(mine,People.at+k*People.row+PersonOwn),at=n?bio_line(n):0;if(!at || !rows.count(at))continue;
                const std::wstring t=a.line(at);if(t.empty())continue;
                cut+=t.size()>text_limit(TextBio);used.insert(at);++bios;put(r,words_op(n,TextBio,t.substr(0,text_limit(TextBio))),lost);
            }
            if(bios)r.moved.push_back(count_of(L"열전",bios,L"명"));
            if(cut)r.left.push_back(L"열전 "+std::to_wstring(cut)+L"명은 길어서 "+std::to_wstring(text_limit(TextBio))+L"자까지만 옮겼습니다");
            if(all>used.size())r.left.push_back(count_of(L"열전이 아닌 글",all-used.size(),L"줄"));
        }
    }
    if(lost)r.left.push_back(count_of(L"우리 편집기가 받지 않는 무장 값",lost,L"개"));
    if(!faces.empty())r.moved.push_back(count_of(L"추가 얼굴 그림",faces.size(),L"장"));
    if(!missing.empty())r.left.push_back(count_of(L"폴더에 그림이 없는 추가 얼굴(기본 얼굴로 나옴)",missing.size(),L"장"));
    std::set<uint32_t> tags;for(const uint32_t v:faces) {const uint32_t t=face(v);tags.insert(t);s.edits.ops.push_back(Op{OpKind::NumberTag,NumberFace,v,t});r.faces.push_back(v);}
    for(unsigned id=27;id<=30;++id) {   // audit1226-13: these numbers are 일반 tactics in the original (235090), so a new one of that maker without a picture comes short, as in his game
        const bool made=std::any_of(s.edits.ops.begin(),s.edits.ops.end(),[&](const Op &o) {return o.kind==OpKind::TacticDef && o.a==id;});
        if(made && !(art && art(id,false)))s.edits.ops.push_back(Op{OpKind::TacticDef,id,TacticFieldCut,CutShort});
    }
    if(art) {
        std::map<uint32_t,uint32_t> number;unsigned cuts=0,words=0,full=0;uint32_t next=PictureLast;   // tag -> number
        for(unsigned id=1;id<=MaxTactic;++id)for(unsigned k=0;k<2;++k) {
            const uint32_t t=art(id,k!=0);if(!t)continue;
            auto at=number.find(t);
            if(at==number.end()) {while(next>=PictureFirst && (faces.count(next) || missing.count(next)))--next;if(next<PictureFirst) {++full;continue;}at=number.emplace(t,next--).first;r.art[at->second]=t;s.edits.ops.push_back(Op{OpKind::NumberTag,NumberFace,at->second,t});}
            s.edits.ops.push_back(Op{OpKind::TacticDef,id,k?TacticFieldLetter:TacticFieldCutFace,at->second});++(k?words:cuts);
        }
        if(cuts)r.moved.push_back(count_of(L"전법 컷인 그림",cuts,L"장"));
        if(words)r.moved.push_back(count_of(L"전법 글씨 그림",words,L"장"));
        if(full)r.left.push_back(count_of(L"그림 번호가 모자라 못 옮긴 전법 그림",full,L"장"));
    }
    s.edits.name=s.name;return r;
}
// The scenario number a file name of the game stands for, 0 = another file.
inline unsigned scene_number(const std::wstring &name) {
    static const wchar_t head[]=L"scedaexce";std::wstring s;for(const wchar_t c:name)s+=static_cast<wchar_t>(c>=L'A' && c<=L'Z'?c+32:c);
    if(s.size()<13 || s.compare(0,9,head) || s.compare(s.size()-4,4,L".s14"))return 0;
    if(s[11]==L'(' && s[s.size()-5]==L')')s.erase(11,s.size()-15);   // scedaexce04(제목).s14: how several of one number were kept in a folder
    unsigned n=0;for(size_t i=9;i+4<s.size();++i) {if(s[i]<L'0' || s[i]>L'9')return 0;n=n*10+static_cast<unsigned>(s[i]-L'0');if(n>=FirstNumber)return 0;}
    return n;
}
}
