// map1224-42~46: folders of changed game files (the way scenarios were shared before) under 시나리오\가져오기 become scenarios of ours: `이름.s14scn` and, with added
// faces, `이름.s14art` in 시나리오, and what went over and what did not in `가져온 결과.txt` beside the files. Looked for with every look at the scenario folder; a
// folder with that text is done (the player deletes it to have it read again). Their files are only read, and nothing of the game's own is written.
// Included by scenario_editor_dll.cpp before the scenario library; the conversion itself: scenario_import.h.
#include "scenario_import.h"
#include "scenario_editor_art.h"
#include "scenario_tactic_pictures.h"
static std::wstring free_file(const std::wstring &dir,const std::wstring &name);
namespace import_old {
static const wchar_t Done[]=L"\\가져온 결과.txt";
struct Pack {
    std::vector<std::wstring> scenes,odd;std::wstring common,texts,screens;std::map<std::wstring,std::wstring> faces;   // screens: their ScreenLayout.rdb; faces: name of the file -> path
    unsigned pictures=0,programs=0,seen=0;
};
static std::wstring lower(std::wstring s) {for(wchar_t &c:s)if(c>=L'A' && c<=L'Z')c=static_cast<wchar_t>(c+32);return s;}
static bool ends(const std::wstring &s,const wchar_t *e) {const size_t n=wcslen(e);return s.size()>=n && !s.compare(s.size()-n,n,e);}
static void walk(const std::wstring &dir,Pack &p,unsigned depth) {
    WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((dir+L"\\*").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return;
    do {
        const std::wstring name=fd.cFileName,path=dir+L"\\"+name,low=lower(name);
        if(name==L"." || name==L".." || (fd.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) || ++p.seen>6000)continue;
        if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) {if(depth<6)walk(path,p,depth+1);continue;}
        if(scenario_import::scene_number(name))p.scenes.push_back(path);
        else if(low==L"fixdataexce.s14")p.common=path;
        else if(low==L"msgdata_exce.bin")p.texts=path;
        else if(!low.compare(0,9,L"edit_kao_") && ends(low,L".s14.zp"))p.faces[low]=path;
        else if(low==L"screenlayout.rdb")p.screens=path;
        else if(!low.compare(0,20,L"screenlayout.rdb.bin")) {}
        else if(low.find(L".rdb")!=std::wstring::npos || ends(low,L".g1t"))++p.pictures;
        else if(ends(low,L".exe") || ends(low,L".dll") || ends(low,L".bat") || ends(low,L".cmd") || ends(low,L".ps1") || ends(low,L".asi"))++p.programs;
        else if(!ends(low,L".txt"))p.odd.push_back(name);
    } while(FindNextFileW(h,&fd));
    FindClose(h);
}
static std::string utf8(const std::wstring &w) {
    if(w.empty())return {};
    const int n=WideCharToMultiByte(CP_UTF8,0,w.c_str(),static_cast<int>(w.size()),nullptr,0,nullptr,nullptr);std::string s(static_cast<size_t>(n),'\0');
    WideCharToMultiByte(CP_UTF8,0,w.c_str(),static_cast<int>(w.size()),&s[0],n,nullptr,nullptr);return s;
}
struct Picture {std::string bytes[sedit::FaceParts];uint32_t check[sedit::FaceParts]={},tag=0;};
static bool write_pictures(const std::wstring &path,const std::vector<const Picture *> &list) {
    std::vector<sedit::ArtPart> parts;std::string body;
    for(const Picture *p:list)for(unsigned k=0;k<sedit::FaceParts;++k) {sedit::ArtPart a;a.tag=p->tag;a.part=k;a.size=static_cast<uint32_t>(p->bytes[k].size());a.check=p->check[k];parts.push_back(a);body+=p->bytes[k];}
    return write_file(path,sedit::art_head(parts)+body);
}
// map1224-62: the cut-ins and writings somebody put into ScreenLayout (0002): the textures of the tactics whose body lies in a bank of the folder and is not this game's own.
struct Art {unsigned tactic=0;bool letter=false;face_files::Entry mine;Picture picture;bool read=false;};
static std::wstring screens_here() {return game_folder()+L"\\0002\\ScreenLayout.rdb";}
static bool index_of(const std::wstring &path,std::map<uint32_t,face_files::Entry> &out) {
    std::string b;std::vector<face_files::Entry> all;if(!read_file(path,b) || !face_files::parse_index(reinterpret_cast<const uint8_t *>(b.data()),b.size(),all))return false;
    for(const auto &e:all)if(e.type==face_files::kTypeG1T && e.body && e.size && e.size<=face_files::kEntryLimit)out[e.ktid]=e;
    return true;
}
static bool stored(const std::wstring &rdb,const face_files::Entry &e,std::string &raw) {
    const size_t cut=rdb.rfind(L'\\');return share::read_part(rdb.substr(0,cut+1)+face_files::bank_file(L"ScreenLayout",e.bank,e.sub),e.offset,static_cast<uint32_t>(e.size),raw);
}
static std::vector<Art> find_art(const std::wstring &rdb) {
    std::vector<Art> list;std::map<uint32_t,face_files::Entry> mine,here;if(rdb.empty() || !index_of(rdb,mine) || !index_of(screens_here(),here))return list;
    for(unsigned id=1;id<=tactic_pictures::Count;++id)for(unsigned k=0;k<2;++k) {
        const uint32_t key=k?tactic_pictures::table[id-1].letter:tactic_pictures::table[id-1].cut;const auto m=key?mine.find(key):mine.end(),h=here.find(key);if(m==mine.end())continue;
        std::string a,b;if(!stored(rdb,m->second,a) || (h!=here.end() && stored(screens_here(),h->second,b) && a==b))continue;   // the folder does not carry it, or it is the game's own
        Art one;one.tactic=id;one.letter=k!=0;one.mine=m->second;list.push_back(one);
    }
    std::atomic<size_t> next{0};
    const auto work=[&] {for(size_t i;(i=next++)<list.size();)try {
        Art &o=list[i];std::string raw;std::vector<uint8_t> g;if(!stored(rdb,o.mine,raw) || !face_files::decompress_entry(reinterpret_cast<const uint8_t *>(raw.data()),raw.size(),g))continue;
        art::Parts p=art::texture_parts(g.data(),g.size(),o.letter);if(!p.good() || !share::picture_ok(p.large,0) || !share::picture_ok(p.small_,2))continue;
        o.picture.bytes[0].swap(p.large);o.picture.bytes[2].swap(p.small_);for(const unsigned k:{0u,2u})o.picture.check[k]=sedit::tag_hash(o.picture.bytes[k].data(),o.picture.bytes[k].size());
        o.picture.tag=sedit::face_tag(o.picture.check);o.read=true;
    } catch(...) {}};
    std::vector<std::thread> hands;for(unsigned k=0;k<3 && k+1<list.size();++k)hands.emplace_back(work);
    work();for(auto &t:hands)t.join();
    return list;
}
static void one(const std::wstring &dir,const std::wstring &folder) {
    Pack p;walk(dir,p,0);std::sort(p.scenes.begin(),p.scenes.end());std::wstring report;std::map<uint32_t,Picture> pictures;std::set<uint64_t> done;unsigned made=0;
    const auto face=[&](uint32_t v)->uint32_t {
        const auto was=pictures.find(v);if(was!=pictures.end())return was->second.tag;
        Picture &one=pictures[v];static const wchar_t part[]=L"lms";
        for(unsigned k=0;k<sedit::FaceParts;++k) {
            const auto f=p.faces.find(std::wstring(L"edit_kao_")+part[k]+L"_"+std::to_wstring(v-sedit::FirstOwnFace)+L".s14.zp");
            if(f==p.faces.end() || !read_file(f->second,one.bytes[k]) || one.bytes[k].size()>sedit::ArtPartMost || !share::picture_ok(one.bytes[k],k))return 0;
            one.check[k]=sedit::tag_hash(one.bytes[k].data(),one.bytes[k].size());
        }
        return one.tag=sedit::face_tag(one.check);
    };
    const std::vector<Art> arts=p.scenes.empty()?std::vector<Art>():find_art(p.screens);unsigned unread=0;for(const Art &a:arts)unread+=!a.read;
    const auto art=[&](unsigned id,bool letter)->uint32_t {for(const Art &a:arts)if(a.tactic==id && a.letter==letter)return a.read?a.picture.tag:0u;return 0u;};
    for(const std::wstring &path:p.scenes) {
        const std::wstring file=path.substr(path.rfind(L'\\')+1);const unsigned base=scenario_import::scene_number(file);
        scenario_import::Files f;f.folder=folder;report+=L"["+file+L"]\r\n";
        if(!read_file(path,f.scene) || !read_original(static_cast<int>(base),f.scene_here)) {report+=L"  이 PC에 같은 번호의 원본 시나리오가 없어 가져오지 못했습니다.\r\n\r\n";continue;}
        if(!done.insert(sedit::file_check(f.scene)).second) {report+=L"  앞의 파일과 같아 건너뛰었습니다.\r\n\r\n";continue;}
        if(!sedit::scenario_header_ok(f.scene)) {DlcBody d;std::string at;d.on=original_path(base,at,&d.state)==1;if(d.on)sedit::dlc_stream(f.scene,d.state);}
        std::string at;original_path(base,at,nullptr);const size_t cut=at.find_last_of("/\\");
        if(cut!=std::string::npos) {
            const std::string home=at.substr(0,cut);const size_t up=home.find_last_of("/\\"),name=up==std::string::npos?0:up+1;
            if(!p.common.empty()) {read_file(p.common,f.common);read_file_a(home+"/fixdataexce.s14",f.common_here);}
            if(!p.texts.empty() && !home.compare(name,4,"0010")) {read_file(p.texts,f.texts);read_file_a(home.substr(0,name)+"0001"+home.substr(name+4)+"/msgdata_exce.bin",f.texts_here);}
        }
        scenario_import::Result r=scenario_import::import(f,face,art);
        if(!r.error.empty()) {report+=L"  "+r.error+L". 가져오지 못했습니다.\r\n\r\n";continue;}
        if(r.moved.empty() && f.scene==f.scene_here) {report+=L"  원본과 같은 파일이라 건너뛰었습니다.\r\n\r\n";continue;}
        if(!p.common.empty() && f.common_here.empty())r.left.push_back(L"이 PC의 공통 자료를 읽지 못해 개성·전법·국호는 옮기지 않았습니다");
        if(!p.texts.empty() && f.texts_here.empty())r.left.push_back(L"이 PC의 글 파일을 읽지 못해 열전은 옮기지 않았습니다");
        const std::wstring to=free_file(share_folder(),r.s.name);
        std::vector<const Picture *> list;std::set<uint32_t> tags;for(const uint32_t v:r.faces)if(tags.insert(pictures[v].tag).second)list.push_back(&pictures[v]);
        for(const Art &a:arts)if(a.read && tags.insert(a.picture.tag).second)list.push_back(&a.picture);
        if(!list.empty() && !write_pictures(share::art_of(share_folder()+L"\\"+to),list))r.left.push_back(L"그림 파일을 쓰지 못했습니다");
        if(!write_file(share_folder()+L"\\"+to,sedit::serialize_scenario(r.s))) {report+=L"  시나리오 파일을 쓰지 못했습니다.\r\n\r\n";continue;}
        ++made;report+=L"  만든 시나리오: "+r.s.name+L"\r\n  만든 파일: "+to+(list.empty()?L"":L" 과 같은 이름의 .s14art (공유할 때 두 개를 함께 보내세요)")+L"\r\n  옮긴 것\r\n";
        for(const auto &m:r.moved)report+=L"    · "+m+L"\r\n";
        if(!r.left.empty()) {report+=L"  옮기지 못한 것\r\n";for(const auto &m:r.left)report+=L"    · "+m+L"\r\n";}
        report+=L"\r\n";
    }
    if(p.scenes.empty())report+=L"시나리오 파일(scedaexce숫자.s14)이 없습니다. 압축 파일이면 이 폴더에 풀어서 넣으세요.\r\n\r\n";
    if(unread)report+=L"전법 그림 "+std::to_wstring(unread)+L"장은 읽지 못했습니다. 원래 그림으로 나옵니다.\r\n";
    if(p.pictures)report+=L"화면의 다른 그림 파일 "+std::to_wstring(p.pictures)+L"개는 옮기지 않았습니다.\r\n";
    if(p.programs)report+=L"실행 파일 "+std::to_wstring(p.programs)+L"개는 열지 않았습니다.\r\n";
    if(!p.odd.empty()) {report+=L"쓰지 않은 파일 "+std::to_wstring(p.odd.size())+L"개:";for(size_t i=0;i<p.odd.size() && i<10;++i)report+=L" "+p.odd[i];report+=L"\r\n";}
    report+=L"다시 가져오려면 이 글 파일을 지우고 게임의 시나리오 목록을 여세요.\r\n";
    write_file(dir+Done,"\xEF\xBB\xBF"+utf8(report));
    editor_log("scenario_editor_import",made|(static_cast<unsigned>(p.scenes.size())<<16),static_cast<unsigned>(p.faces.size()));
}
static void look() {
    const std::wstring root=share_folder()+L"\\가져오기";CreateDirectoryW(root.c_str(),nullptr);
    std::vector<std::wstring> folders;bool whole=false;WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((root+L"\\*").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return;
    do {
        const std::wstring name=fd.cFileName;if(name==L"." || name==L"..")continue;
        if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) {whole=whole || scenario_import::scene_number(name);continue;}
        if(fd.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)continue;
        const std::wstring low=lower(name);whole=whole || low==L"add_face" || !low.compare(0,5,L"0010_") || !low.compare(0,5,L"0001_");   // the game's own folders lie here: all of it is one
        folders.push_back(name);
    } while(FindNextFileW(h,&fd));
    FindClose(h);
    const auto fresh=[](const std::wstring &dir) {return GetFileAttributesW((dir+Done).c_str())==INVALID_FILE_ATTRIBUTES;};
    try {
        if(whole) {if(fresh(root))one(root,L"가져온 시나리오");return;}
        for(const auto &f:folders)if(fresh(root+L"\\"+f))one(root+L"\\"+f,f);
    } catch(...) {editor_log("scenario_editor_import_failed",static_cast<unsigned>(folders.size()),0);}
}
}
