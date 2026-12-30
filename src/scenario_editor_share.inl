// map1224-42..47: the second file of a scenario, `이름.s14art` (scenario_share.h), and the pictures of 7000..7999 the game shows (docs/SCENARIO_SHARE_DESIGN.md).
// The game reads such a picture from the player's documents folder: ADD_FACE\EDIT_KAO_x\EDIT_KAO_x_<n-7000>.s14.zp (932DD0, 8AD790), when the list of the game's own tool says it
// is there (8ACC40). 932DD0 only looks whether the file is there; the reading itself makes the name once more, through the table of all pictures (8744C0 -> 8ACF20 ->
// 8AA700 -> 8AA620, a function pointer there). A picture that came with a scenario has a number of this PC (FaceBook) that no picture of the player holds, and at those
// three calls the answer is ours: a file under data\scenario_editor\faces. Nothing is written into the documents folder. Included by scenario_editor_dll.cpp before namespace library.
namespace share {
constexpr const char *FaceOwner="scenario_editor_shared_faces";static const wchar_t *const ArtExtension=L".s14art";
static CRITICAL_SECTION lock;static bool ready;   // InitializeCriticalSection in install(): the list hooks run after it
struct Guard {bool on=ready;Guard() {if(on)EnterCriticalSection(&lock);} ~Guard() {if(on)LeaveCriticalSection(&lock);} Guard(const Guard &)=delete;Guard &operator=(const Guard &)=delete;};
static const wchar_t part_letter[sedit::FaceParts]={L'L',L'M',L'S'};
// ---- the player's own pictures (only read)
static std::wstring own_folder() {
    static std::wstring at;static bool asked;if(asked)return at;asked=true;
#ifdef SEDIT_HARNESS
    at=game_folder()+L"\\ADD_FACE\\";if(!at.empty())return at;   // the check never looks into the documents of whoever runs it
#endif
    using Folder=HRESULT(WINAPI *)(HWND,int,HANDLE,DWORD,LPWSTR);wchar_t path[MAX_PATH]{};
    HMODULE shell=LoadLibraryExW(L"shell32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!shell)return at;
    const auto ask=reinterpret_cast<Folder>(reinterpret_cast<void *>(GetProcAddress(shell,"SHGetFolderPathW")));   // 5 = Documents, wherever it was moved to
    if(ask && SUCCEEDED(ask(nullptr,5,nullptr,0,path)))at=std::wstring(path)+L"\\KoeiTecmo\\SAN14\\ADD_FACE\\";
    return at;
}
static std::wstring own_file(unsigned number,unsigned part) {
    const std::wstring kind=std::wstring(L"EDIT_KAO_")+part_letter[part];return own_folder()+kind+L"\\"+kind+L"_"+std::to_wstring(number-sedit::FirstOwnFace)+L".s14.zp";
}
struct Stamp {uint64_t size=0,time=0;bool operator==(const Stamp &o) const {return size==o.size && time==o.time;}};
static bool stamp_of(const std::wstring &path,Stamp &s) {
    WIN32_FILE_ATTRIBUTE_DATA a{};if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&a) || (a.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))return false;
    s.size=static_cast<uint64_t>(a.nFileSizeHigh)<<32|a.nFileSizeLow;s.time=static_cast<uint64_t>(a.ftLastWriteTime.dwHighDateTime)<<32|a.ftLastWriteTime.dwLowDateTime;return s.size!=0;
}
static bool theirs(uint32_t number) {if(own_folder().empty())return false;Stamp s;for(unsigned k=0;k<sedit::FaceParts;++k)if(stamp_of(own_file(number,k),s))return true;return false;}
struct Own {Stamp stamp[sedit::FaceParts];sedit::ArtPart part[sedit::FaceParts];};
static std::map<uint32_t,Own> own_read;   // number -> what its files were when they were last read
static const Own *own_picture(uint32_t number) {   // nullptr = not all three sizes are there
    Own now;for(unsigned k=0;k<sedit::FaceParts;++k)if(!stamp_of(own_file(number,k),now.stamp[k]) || now.stamp[k].size>sedit::ArtPartMost)return nullptr;
    const auto was=own_read.find(number);if(was!=own_read.end() && was->second.stamp[0]==now.stamp[0] && was->second.stamp[1]==now.stamp[1] && was->second.stamp[2]==now.stamp[2])return &was->second;
    uint32_t checks[sedit::FaceParts]={};std::string bytes;
    for(unsigned k=0;k<sedit::FaceParts;++k) {if(!read_file(own_file(number,k),bytes) || bytes.empty())return nullptr;now.part[k].part=k;now.part[k].size=static_cast<uint32_t>(bytes.size());checks[k]=now.part[k].check=sedit::tag_hash(bytes.data(),bytes.size());}
    for(auto &p:now.part)p.tag=sedit::face_tag(checks);
    return &(own_read[number]=now);
}
// ---- the pictures of the art files that lie in the scenario folders
struct Art {std::wstring file[sedit::FaceParts];sedit::ArtPart part[sedit::FaceParts];bool loose=false;};   // loose: files of its own, made on this PC (map1224-62)
static std::map<uint32_t,Art> arts;struct ArtFile {Stamp stamp;std::vector<sedit::ArtPart> parts;};static std::map<std::wstring,ArtFile> art_files;
static bool read_part(const std::wstring &file,uint64_t at,uint32_t size,std::string &out) {
    out.clear();HANDLE h=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER p{};p.QuadPart=static_cast<long long>(at);DWORD got=0;out.resize(size);
    const bool ok=SetFilePointerEx(h,p,nullptr,FILE_BEGIN) && ReadFile(h,&out[0],size,&got,nullptr) && got==size;CloseHandle(h);if(!ok)out.clear();return ok;
}
static bool read_art_head(const std::wstring &file,uint64_t size,std::vector<sedit::ArtPart> &parts) {
    std::string head;parts.clear();if(size<sedit::ArtHead || !read_part(file,0,static_cast<uint32_t>(sedit::ArtHead),head))return false;
    const uint32_t n=sedit::art_count(head);const uint64_t all=sedit::ArtHead+static_cast<uint64_t>(n)*sedit::ArtRow;
    return n && all<=size && read_part(file,0,static_cast<uint32_t>(all),head) && sedit::art_read(head,size,parts);
}
// ---- pictures made on this PC: <tag>_L.zp and <tag>_S.zp of a tactic; with <tag>_M.zp it is a face (audit1226-11, tools/picture_maker.py). `made` = from a file of the player's, they stay; `faces\w<tag>` = the writing of a name, made again when it is gone.
static std::map<uint32_t,Art> loose;
static bool add_loose(const std::wstring &dir,const wchar_t *head,uint32_t tag,bool checked) {   // the files are there: known from now on
    Art a;a.loose=true;uint32_t checks[sedit::FaceParts]={};std::string bytes;
    for(const unsigned k:{0u,1u,2u}) {
        wchar_t name[32];swprintf_s(name,L"\\%s%08x_%c.zp",head,tag,part_letter[k]);a.file[k]=dir+name;Stamp s;
        if(k==1 && (!checked || !stamp_of(a.file[k],s))) {a.file[k].clear();continue;}   // no middle size: a cut-in or a writing
        if(!stamp_of(a.file[k],s) || s.size>sedit::ArtPartMost)return false;
        a.part[k].size=static_cast<uint32_t>(s.size);if(checked) {if(!read_file(a.file[k],bytes))return false;checks[k]=a.part[k].check=sedit::tag_hash(bytes.data(),bytes.size());}
    }
    if(checked && sedit::face_tag(checks)!=tag)return false;
    for(unsigned k=0;k<sedit::FaceParts;++k) {a.part[k].tag=tag;a.part[k].part=k;}
    loose[tag]=a;arts.emplace(tag,a);return true;
}
static std::wstring made_folder() {return data_folder(L"made");}
static void look_made() {
    WIN32_FIND_DATAW fd{};const std::wstring dir=made_folder();HANDLE h=FindFirstFileW((dir+L"\\????????_L.zp").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return;
    do {const uint32_t tag=static_cast<uint32_t>(wcstoul(fd.cFileName,nullptr,16));if(tag && !loose.count(tag))add_loose(dir,L"",tag,true);} while(FindNextFileW(h,&fd));
    FindClose(h);
}
static volatile LONG art_changes;   // the folders were looked at again: who shows a picture 7000..7999 reads it again (audit1226-8, a file put in while the game runs)
static uint32_t number_for(uint32_t tag,uint32_t wanted);
static bool looked;   // a save can be opened before anybody looks at the scenario folder: seat() looks then (s14scn1225-10)
static void look() {   // with every look at the scenario folder: a file is opened again only when it changed
    const Guard hold;looked=true;std::map<std::wstring,ArtFile> now;const std::wstring dir=share_folder();unsigned wrong=0;
    for(const wchar_t *sub:{L"",L"\\프리셋",L"\\삭제됨",L"\\프리셋\\삭제됨"}) {
        WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((dir+sub+L"\\*"+ArtExtension).c_str(),&fd);if(h==INVALID_HANDLE_VALUE)continue;
        do {
            if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
            const std::wstring path=dir+sub+L"\\"+fd.cFileName;ArtFile f;if(!stamp_of(path,f.stamp))continue;
            const auto was=art_files.find(path);
            if(was!=art_files.end() && was->second.stamp==f.stamp)f.parts=was->second.parts;else if(!read_art_head(path,f.stamp.size,f.parts))++wrong;
            now[path]=std::move(f);
        } while(FindNextFileW(h,&fd));
        FindClose(h);
    }
    art_files.swap(now);arts.clear();
    for(const auto &f:art_files)for(size_t i=0;i+sedit::FaceParts<=f.second.parts.size();i+=sedit::FaceParts) {Art a;for(unsigned k=0;k<sedit::FaceParts;++k) {a.file[k]=f.first;a.part[k]=f.second.parts[i+k];}arts.emplace(a.part[0].tag,a);}
    look_made();for(const auto &a:loose)arts.emplace(a.first,a.second);
    for(const auto &a:loose)if(a.second.part[1].size)number_for(a.first,0);   // a face put into the folder is one to choose: it needs a number of this PC, when every picture is known
    InterlockedIncrement(&art_changes);
    if(wrong)editor_log("scenario_editor_art_wrong",wrong,static_cast<unsigned>(art_files.size()));
}
// ---- numbers of this PC
static sedit::FaceBook book;static bool book_read;
static std::wstring book_path() {return data_folder(L"faces")+L"\\numbers.txt";}
static void open_book() {if(book_read)return;std::string text;if(!read_file(book_path(),text) && held_away(book_path()))return;book_read=true;book.read(text);}   // edui1227-35: one that cannot be read now is read later and never written over
static bool same(uint32_t number,uint32_t tag) {
    const auto a=arts.find(tag);
    if(a!=arts.end()) {Stamp s;if(a->second.loose)return false;for(unsigned k=0;k<sedit::FaceParts;++k)if(!stamp_of(own_file(number,k),s) || s.size!=a->second.part[k].size)return false;}   // most others end here, unread
    const Own *o=own_picture(number);return o && o->part[0].tag==tag;
}
static uint32_t number_for(uint32_t tag,uint32_t wanted) {
    const Guard hold;open_book();
    const auto before=book.at;uint32_t n=book.number_for(tag,wanted,[&](uint32_t v) {return same(v,tag);},[](uint32_t v) {return theirs(v);});
    if(!n) {   // a thousand pictures: the ones no file has any more make room
        for(auto i=book.at.begin();i!=book.at.end();)if(!arts.count(i->second))i=book.at.erase(i);else ++i;
        n=book.number_for(tag,wanted,[&](uint32_t v) {return same(v,tag);},[](uint32_t v) {return theirs(v);});
    }
    if(book.at!=before && book_read)write_file(book_path(),book.text());
    return n;
}
static uint32_t tag_of(uint32_t number) {   // the picture that number shows on this PC, 0 = none
    const Guard hold;if(!sedit::own_face_number(number))return 0;
    if(theirs(number)) {const Own *o=own_picture(number);return o?o->part[0].tag:0u;}
    const auto b=book.at.find(number);return b!=book.at.end() && arts.count(b->second)?b->second:0u;
}
// artmix1226 시나리오 그림: the bytes of one part straight out of its file. Looking at a picture makes no loose copy and takes no number (there are a thousand).
static bool art_bytes(uint32_t tag,unsigned part,std::string &out) {
    std::wstring file;sedit::ArtPart p;{const Guard hold;const auto a=arts.find(tag);if(a==arts.end() || part>=sedit::FaceParts)return false;file=a->second.file[part];p=a->second.part[part];}
    return p.size && read_part(file,p.at,p.size,out) && (!p.check || sedit::tag_hash(out.data(),out.size())==p.check);
}
static std::vector<uint32_t> board;   // place -> tag of what the boards show; only ever longer, so a place always means the same picture (Guard: the reader's worker asks too)
static unsigned board_place(uint32_t tag) {
    const Guard hold;static std::map<uint32_t,unsigned> places;const auto was=places.find(tag);if(was!=places.end())return was->second;
    board.push_back(tag);return places[tag]=static_cast<unsigned>(board.size()-1);
}
static uint32_t board_tag(unsigned place) {const Guard hold;return place<board.size()?board[place]:0u;}
static bool board_bytes(unsigned place,std::vector<uint8_t> &z) {std::string b;const uint32_t tag=board_tag(place);if(!tag || !art_bytes(tag,2,b))return false;z.assign(b.begin(),b.end());return true;}
static std::wstring sizes_missing(uint32_t number) {   // of a picture of the player's own tool: the game needs all three, and only a whole one can go into the shared file
    std::wstring out;Stamp s;if(!sedit::own_face_number(number) || !theirs(number))return out;
    static const wchar_t *const word[sedit::FaceParts]={L"대",L"중",L"소"};for(unsigned k=0;k<sedit::FaceParts;++k)if(!stamp_of(own_file(number,k),s))out+=(out.empty()?L"":L"·")+std::wstring(word[k]);
    return out;
}
static uint32_t shown(uint32_t number) {   // the tag when the picture of that number is ours to give
    if(!sedit::own_face_number(number) || theirs(number))return 0;
    open_book();
    const auto b=book.at.find(number);return b!=book.at.end()?b->second:0u;
}
// map1225-1: the faces that came with a scenario and have a number of this PC, for the board of faces. The pictures of tactics have no middle size: they are no faces.
static std::vector<uint32_t> faces_here() {
    const Guard hold;open_book();std::vector<uint32_t> out;
    for(const auto &b:book.at) {const auto a=arts.find(b.second);if(a!=arts.end() && a->second.part[1].size)out.push_back(b.first);}
    return out;
}
// A picture that came from another PC goes to the game only when it is the kind of file the game's own tool makes: whole, its check right, one page of the size it has to have.
static bool picture_ok(const std::string &z,unsigned part) {
    std::vector<uint8_t> g;if(!face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g) || g.size()<0x20 || memcmp(g.data(),"GT1G",4))return false;
    uint32_t table=0,count=0,first=0;memcpy(&table,g.data()+0xC,4);memcpy(&count,g.data()+0x10,4);if(count!=1 || table>g.size()-4)return false;
    memcpy(&first,g.data()+table,4);const size_t head=static_cast<size_t>(table)+first;if(head>g.size() || g.size()-head<8)return false;
    const unsigned wide=1u<<(g[head+2]&15u),high=1u<<(g[head+2]>>4);const bool half=g[head+1]==0x59 || g[head+1]==0x06,full=g[head+1]==0x5B || g[head+1]==0x08;   // BC1, BC3; the tool writes 08 08 06
    if((!half && !full) || wide!=(part==2?512u:1024u) || (high!=wide && (high*4!=wide || part==1)))return false;   // map1224-62: the writing of a tactic is a quarter as high
    return g.size()-head>static_cast<size_t>(wide)*high/(half?2:1);
}
static std::wstring file_of(uint32_t tag,unsigned part) {   // the loose copy the game opens, made when it is first asked for
    const Guard hold;const auto a=arts.find(tag);if(part>=sedit::FaceParts)return {};
    if(part==1 && a!=arts.end() && !a->second.part[1].size)part=0;   // no middle size: the large one
    const bool drawn=a!=arts.end() && !a->second.part[1].size;   // a picture of a tactic: made by us, by an older version perhaps (s14scn1225-8)
    if(a!=arts.end() && a->second.loose && (!drawn || !a->second.part[part].check))return a->second.file[part];   // the writing of a name: always of this version
    wchar_t name[24];swprintf_s(name,L"\\%08x_%c.zp",tag,part_letter[part]);const std::wstring path=data_folder(L"faces")+name;Stamp s;
    const bool there=stamp_of(path,s);static std::set<std::wstring> good;   // drawn ones: looked into once a run
    if(a==arts.end()) {   // its file is gone: the copy that is left, mended when an older version made it
        if(part==1 && !there)return file_of(tag,0);   // a drawn one has no middle size
        if(there && !good.count(path)) {
            std::string left;if(!read_file(path,left))return {};
            const std::string was=left;if(!art::mend(left) || (left!=was && !write_file(path,left)))return {};
            good.insert(path);editor_log("scenario_editor_art_left",tag,part|(left!=was?0x100u:0u));
        }
        return there?path:std::wstring();
    }
    const sedit::ArtPart &p=a->second.part[part];
    if(there && (drawn?good.count(path)!=0:s.size==p.size))return path;
    std::string bytes,was;
    if(!read_part(a->second.file[part],p.at,p.size,bytes) || sedit::tag_hash(bytes.data(),bytes.size())!=p.check || !picture_ok(bytes,part)) {editor_log("scenario_editor_art_refused",tag,part);return {};}
    if(drawn) {
        if(!art::mend(bytes)) {editor_log("scenario_editor_art_refused",tag,part|0x100u);return {};}
        if(there && read_file(path,was) && was==bytes) {good.insert(path);return path;}
    }
    if(!write_file(path,bytes))return {};
    if(drawn) {good.insert(path);if(there)editor_log("scenario_editor_art_renewed",tag,part);}
    return path;
}
static uint32_t take(uint32_t tag,uint32_t wanted,std::wstring &why) {   // a picture of the board gets its number of this PC; its loose copies are made here, so a broken one is told now and not in a battle
    const Guard hold;const auto a=arts.find(tag);
    if(a==arts.end()) {why=L"이 그림이 든 파일이 없어졌습니다. 「시나리오 그림」을 다시 눌러 목록을 새로 읽으세요.";return 0;}
    for(unsigned k=0;k<sedit::FaceParts;++k)if(a->second.part[k].size && file_of(tag,k).empty()) {why=L"이 그림은 파일이 깨져 있어 쓸 수 없습니다.";return 0;}
    const uint32_t n=number_for(tag,wanted);if(!n)why=L"그림을 더 넣을 수 없습니다. 추가 그림은 모두 합쳐 1000장까지입니다.";
    editor_log("scenario_editor_art_taken",tag,n);return n;
}
static bool swept;
static void sweep() {   // once a run: loose copies whose picture lies in no file any more
    if(swept)return;swept=true;const Guard hold;WIN32_FIND_DATAW fd{};const std::wstring dir=data_folder(L"faces");unsigned n=0;
    for(const std::wstring &at:{share_folder(),data_folder(nullptr),data_folder(L"saves"),data_folder(L"cache"),data_folder(L"made"),dir})for(const wchar_t *kind:{L"\\*.s14scn.tmp",L"\\*.s14art.tmp",L"\\*.txt.tmp",L"\\*.s14.tmp",L"\\*.zp.tmp",L"\\*.map.tmp",L"\\*.mark.tmp"}) {   // edui1227-35: halves of files the game was closed over
        HANDLE t=FindFirstFileW((at+kind).c_str(),&fd);if(t==INVALID_HANDLE_VALUE)continue;
        do if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))DeleteFileW((at+L"\\"+fd.cFileName).c_str());while(FindNextFileW(t,&fd));
        FindClose(t);
    }
    HANDLE h=FindFirstFileW((dir+L"\\????????_?.zp").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return;
    do {if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) && !arts.count(static_cast<uint32_t>(wcstoul(fd.cFileName,nullptr,16))) && DeleteFileW((dir+L"\\"+fd.cFileName).c_str()))++n;} while(FindNextFileW(h,&fd));
    FindClose(h);if(n)editor_log("scenario_editor_art_swept",n,0);
    std::vector<std::wstring> words;h=FindFirstFileW((dir+L"\\w????????_?.zp").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return;
    do words.push_back(dir+L"\\"+fd.cFileName);while(FindNextFileW(h,&fd));
    FindClose(h);if(words.size()>800)for(const auto &f:words)DeleteFileW(f.c_str());   // map1224-62: the writings of names, about 60 KB each
}
// ---- the numbers of a list for this PC; returns how many pictures no file has
static unsigned seat(std::vector<sedit::Op> &ops,int *faces=nullptr,const uint32_t *face_tags=nullptr) {
    const Guard hold;if(!looked)look();
    sedit::Numbers n;unsigned missing=0;
    const sedit::Tags tags=sedit::tags_of(ops,sedit::NumberFace);
    for(const auto &t:tags)if(const uint32_t at=number_for(t.second,t.first)) {if(at!=t.first)n.face[t.first]=at;if(!tag_of(at))++missing;} else ++missing;
    sedit::renumber(ops,n);
    if(faces && face_tags)for(unsigned i=0;i<sedit::HeaderFaces;++i)if(faces[i]>=0 && face_tags[i] && sedit::own_face_number(static_cast<uint32_t>(faces[i])))if(const uint32_t at=number_for(face_tags[i],static_cast<uint32_t>(faces[i])))faces[i]=static_cast<int>(at);
    if(!n.face.empty() || missing)editor_log("scenario_editor_faces_seated",static_cast<unsigned>(tags.size())|(static_cast<unsigned>(n.face.size())<<16),missing);
    return missing;
}
static void seat_save(const sedit::World &w,sedit::EditSet &set) {   // a save holds the numbers of the PC and the day it was begun on
    std::vector<sedit::Op> before=set.ops;seat(set.ops);std::map<uint32_t,uint32_t> to;
    for(size_t i=0;i<before.size();++i)if(before[i].kind==sedit::OpKind::NumberTag && before[i].a==sedit::NumberFace && before[i].b!=set.ops[i].b)to[before[i].b]=set.ops[i].b;
    if(!to.empty())sedit::each_person(w,[&](unsigned,uint8_t *p) {uint16_t &f=sedit::field<uint16_t>(p,0xA6);const auto k=to.find(f);if(k!=to.end())f=static_cast<uint16_t>(k->second);});
}
// What the list says before it is opened: pictures that are not here, more new officers than there is room for. Empty = nothing to say.
static std::wstring notice(const sedit::Scenario &s) {
    std::wstring out;const Guard hold;unsigned missing=0;const size_t people=sedit::made_of(s.edits.ops,sedit::NumberPerson).size();const unsigned room=sedit::last_new_person()-sedit::FirstNewPerson+1;
    if(people>room)out+=L"[신무장 "+std::to_wstring(people)+L"명 중 "+std::to_wstring(room)+L"명만 나옵니다] ";
    for(const auto &t:sedit::tags_of(s.edits.ops,sedit::NumberFace))if(!arts.count(t.second) && !(theirs(t.first) && same(t.first,t.second)))++missing;
    if(missing)out+=L"[추가 그림 "+std::to_wstring(missing)+L"장이 없어 기본 그림으로 나옵니다. 같은 이름의 .s14art 파일도 함께 넣으세요] ";
    return out;
}
// ---- beside the scenario file
static std::wstring art_of(const std::wstring &file) {const size_t dot=file.rfind(L'.');return (dot==std::wstring::npos?file:file.substr(0,dot))+ArtExtension;}
static bool move_art(const std::wstring &from,const std::wstring &to) {   // paths of the two scenario files
    const std::wstring a=art_of(from),b=art_of(to);return GetFileAttributesW(a.c_str())==INVALID_FILE_ATTRIBUTES || MoveFileExW(a.c_str(),b.c_str(),0)!=0;
}
static bool write_art(const std::wstring &scenario,const sedit::Scenario &s,unsigned &pictures) {
    const Guard hold;look();std::set<uint32_t> want;std::map<uint32_t,uint32_t> number;
    for(const auto &t:sedit::tags_of(s.edits.ops,sedit::NumberFace)) {want.insert(t.second);number[t.second]=t.first;}
    for(unsigned i=0;i<sedit::HeaderFaces;++i)if(s.face_tags[i]) {want.insert(s.face_tags[i]);number[s.face_tags[i]]=static_cast<uint32_t>(s.faces[i]);}
    const std::wstring path=art_of(scenario);pictures=static_cast<unsigned>(want.size());if(want.empty())return true;
    {const auto f=art_files.find(path);if(f!=art_files.end()) {std::set<uint32_t> have;for(const auto &p:f->second.parts)have.insert(p.tag);if(have==want)return true;}}
    struct From {std::wstring file;uint64_t at;uint32_t size,check;};std::vector<From> from;std::vector<sedit::ArtPart> parts;
    for(const uint32_t t:want) {
        const auto a=arts.find(t);const uint32_t v=number[t];const Own *o=a==arts.end() && sedit::own_face_number(v)?own_picture(v):nullptr;if(o && o->part[0].tag!=t)o=nullptr;
        if(a==arts.end() && !o)continue;
        for(unsigned k=0;k<sedit::FaceParts;++k) {const sedit::ArtPart &p=o?o->part[k]:a->second.part[k];from.push_back({o?own_file(v,k):a->second.file[k],o?0:p.at,p.size,p.check});parts.push_back(p);}
    }
    if(parts.size()<want.size()*sedit::FaceParts && GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES)return false;   // never a poorer file over a richer one
    if(parts.empty())return false;
    const bool whole=parts.size()==want.size()*sedit::FaceParts;const std::wstring temp=path+L".tmp";
    HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)return false;
    const auto put=[&](const std::string &b) {DWORD n=0;return WriteFile(h,b.data(),static_cast<DWORD>(b.size()),&n,nullptr) && n==b.size();};
    bool ok=put(sedit::art_head(parts));std::string bytes;
    for(size_t i=0;ok && i<from.size();++i)ok=!from[i].size || (read_part(from[i].file,from[i].at,from[i].size,bytes) && sedit::tag_hash(bytes.data(),bytes.size())==from[i].check && put(bytes));
    CloseHandle(h);if(ok)ok=MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING)!=0;if(!ok)DeleteFileW(temp.c_str());
    look();editor_log("scenario_editor_art_written",static_cast<unsigned>(parts.size()/sedit::FaceParts),ok?1u:0u);return ok && whole;
}
// A picture made here goes into the folder, gets its number and is one like any other; 0 = could not be written, or no number is left.
// middle: only a face has one (audit1226-31).
static uint32_t keep_made(const std::string &large,const std::string &little,const std::string &middle=std::string(),std::wstring *why=nullptr) {
    const uint32_t checks[sedit::FaceParts]={sedit::tag_hash(large.data(),large.size()),middle.empty()?0u:sedit::tag_hash(middle.data(),middle.size()),sedit::tag_hash(little.data(),little.size())},tag=sedit::face_tag(checks);
    if(why)*why=L"그림을 저장하지 못했습니다. 게임 폴더에 쓸 수 있는지 확인하세요.";
    if(!picture_ok(large,0) || !picture_ok(little,2) || (!middle.empty() && !picture_ok(middle,1)))return 0;
    const Guard hold;const std::wstring dir=made_folder();const std::string *part[sedit::FaceParts]={&large,&middle,&little};std::vector<std::wstring> fresh;bool ok=true;const bool known=loose.count(tag)!=0;
    for(const unsigned k:{1u,2u,0u}) {   // the large one last: look_made() goes by it
        if(part[k]->empty() || !ok)continue;
        wchar_t name[24];swprintf_s(name,L"\\%08x_%c.zp",tag,part_letter[k]);if(GetFileAttributesW((dir+name).c_str())==INVALID_FILE_ATTRIBUTES)fresh.push_back(dir+name);
        ok=write_file(dir+name,*part[k]);
    }
    const uint32_t n=ok && add_loose(dir,L"",tag,true)?number_for(tag,0):0u;
    if(!n && !known) {   // nothing stays behind that nobody can choose
        if(ok && loose.count(tag)) {if(why)*why=L"그림을 더 넣을 수 없습니다. 추가 그림은 모두 합쳐 1000장까지입니다.";const auto a=arts.find(tag);if(a!=arts.end() && a->second.loose)arts.erase(a);loose.erase(tag);}
        for(const std::wstring &f:fresh)DeleteFileW(f.c_str());
    }
    InterlockedIncrement(&art_changes);return n;
}
static bool made_face(uint32_t number) {const Guard hold;const auto a=loose.find(shown(number));return a!=loose.end() && a->second.part[1].size!=0;}   // made here out of a picture of the player's
// The numbers that may have a picture of the player's own, out of the names in his three folders; read anew each time, he may put files there while the game runs (edui1228-33: to ask for 3,000
// files that are not there took 5 ms and more). Only the names count here: whether a file is one is still asked of theirs(). false = a folder could not be read, ask for every number.
static bool theirs_maybe(std::vector<uint8_t> &may) {
    constexpr unsigned count=sedit::LastOwnFace-sedit::FirstOwnFace+1;may.assign(count,0);if(own_folder().empty())return true;
    for(unsigned k=0;k<sedit::FaceParts;++k) {
        const std::wstring kind=std::wstring(L"EDIT_KAO_")+part_letter[k];WIN32_FIND_DATAW f{};
        const HANDLE h=FindFirstFileExW((own_folder()+kind+L"\\*").c_str(),FindExInfoBasic,&f,FindExSearchNameMatch,nullptr,FIND_FIRST_EX_LARGE_FETCH);
        if(h==INVALID_HANDLE_VALUE) {const DWORD e=GetLastError();if(e==ERROR_FILE_NOT_FOUND || e==ERROR_PATH_NOT_FOUND)continue;return false;}
        do {
            const wchar_t *c=f.cFileName;if(_wcsnicmp(c,(kind+L"_").c_str(),kind.size()+1))continue;
            unsigned v=0,digits=0;for(c+=kind.size()+1;*c>=L'0' && *c<=L'9' && digits<4;++c,++digits)v=v*10+static_cast<unsigned>(*c-L'0');
            if(digits && v<count && !_wcsicmp(c,L".s14.zp"))may[v]=1;
        } while(FindNextFileW(h,&f));
        const DWORD e=GetLastError();FindClose(h);if(e!=ERROR_NO_MORE_FILES)return false;
    }
    return true;
}
static unsigned numbers_used() {
    const Guard hold;open_book();std::vector<uint8_t> may;const bool read=theirs_maybe(may);unsigned n=0;
    for(uint32_t v=sedit::FirstOwnFace;v<=sedit::LastOwnFace;++v) {const auto b=book.at.find(v);n+=(b!=book.at.end() && arts.count(b->second)) || ((!read || may[v-sedit::FirstOwnFace]) && theirs(v));}
#ifdef SEDIT_HARNESS
    count_checked(n,[] {unsigned all=0;for(uint32_t v=sedit::FirstOwnFace;v<=sedit::LastOwnFace;++v) {const auto b=book.at.find(v);all+=(b!=book.at.end() && arts.count(b->second)) || theirs(v);}return all;});   // the way before, number by number
#endif
    return n;
}
static bool there(uint32_t number) {   // the game would find a picture under this number
    const Guard hold;if(!sedit::own_face_number(number) || theirs(number))return number!=0;
    const uint32_t tag=shown(number);return tag && !file_of(tag,0).empty() && !file_of(tag,2).empty();
}
// ---- the two calls of 932DD0 and the one of the reading (map, portrait and loading threads of the game)
using NameFn=void(__fastcall *)(char *,const char *,int);using BitFn=int(__fastcall *)(uint8_t *,int,int);
using EntryFn=void(__fastcall *)(uint8_t *,char *,int);
static NameFn next_name;static BitFn next_bit;static EntryFn next_entry;
static bool narrow_path(const std::wstring &path,char *out) {   // the game opens a char path: from its own folder when that is where it stands, letters of ours are plain
    const std::wstring root=game_folder()+L"\\";wchar_t here[MAX_PATH]{};const DWORD n=GetCurrentDirectoryW(MAX_PATH,here);
    const bool below=path.size()>root.size() && !_wcsnicmp(path.c_str(),root.c_str(),root.size()) && n && n<MAX_PATH && !_wcsicmp((std::wstring(here)+L"\\").c_str(),root.c_str());
    const std::wstring p=below?path.substr(root.size()):path;BOOL lossy=FALSE;
    const int size=WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,p.c_str(),-1,out,1024,nullptr,&lossy);return size>0 && !lossy;
}
static void __fastcall hook_name(char *out,const char *kind,int face) {
    next_name(out,kind,face);if(!out || !kind)return;
    const Guard hold;const uint32_t tag=shown(static_cast<uint32_t>(face));if(!tag)return;
    const size_t n=strlen(kind);const unsigned part=!n?3u:kind[n-1]=='L'?0u:kind[n-1]=='M'?1u:kind[n-1]=='S'?2u:3u;const std::wstring path=file_of(tag,part);
    char mine[1024];if(!path.empty() && narrow_path(path,mine))memcpy(out,mine,strlen(mine)+1);
}
static void __fastcall hook_entry(uint8_t *entry,char *out,int face) {   // entry +0 = the kind of the list: 9 M, 10 S, 0xB L
    next_entry(entry,out,face);if(!entry || !out || !sedit::own_face_number(static_cast<uint32_t>(face)))return;
    const uint32_t kind=*reinterpret_cast<const uint32_t *>(entry);if(kind<9 || kind>0xB)return;
    const Guard hold;const uint32_t tag=shown(static_cast<uint32_t>(face));if(!tag)return;
    const std::wstring path=file_of(tag,kind==9?1u:kind==10?2u:0u);char mine[1024];if(!path.empty() && narrow_path(path,mine))memcpy(out,mine,strlen(mine)+1);
}
static int __fastcall hook_bit(uint8_t *table,int zero,int n) {
    {const Guard hold;const uint32_t tag=n>=0 && n<1000?shown(sedit::FirstOwnFace+static_cast<uint32_t>(n)):0u;
     if(tag) {
        const bool all=!file_of(tag,0).empty() && !file_of(tag,1).empty() && !file_of(tag,2).empty();
        if(!all) {static unsigned told;if(told<20) {++told;editor_log("scenario_editor_stand_in",sedit::FirstOwnFace+static_cast<uint32_t>(n),tag);}}   // the game shows its face 2000 instead (s14scn1225-10)
        return all;
     }}
    return next_bit(table,zero,n);
}
static std::wstring reader_path(unsigned face) {const Guard hold;const uint32_t tag=shown(face);return tag?file_of(tag,2):std::wstring();}   // the editor's own pictures
static uint32_t __cdecl small_file(uint32_t face,wchar_t *out,uint32_t room) {   // editor.faces: the same for the other DLLs (audit1226-1)
    if(!out || !sedit::own_face_number(face))return 0;
    const std::wstring path=reader_path(face);if(path.empty() || path.size()+1>room)return 0;
    memcpy(out,path.c_str(),(path.size()+1)*sizeof(wchar_t));return static_cast<uint32_t>(path.size());
}
static const San14EditorFacesV1 faces_service={sizeof(San14EditorFacesV1),&small_file};
static void prepare() {if(!ready) {InitializeCriticalSection(&lock);ready=true;}}
static void install() {
    for(unsigned id:{GA_933019,GA_8AD790,GA_932F98,GA_8ACC40,GA_8AA860,GA_8AA620})if(!GA(id)) {editor_log("scenario_editor_share_unresolved",id,0);return;}
    const uint32_t flags=LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE;next_name=fn<NameFn>(GA_8AD790);next_bit=fn<BitFn>(GA_8ACC40);next_entry=fn<EntryFn>(GA_8AA620);unsigned ok=0;
    ok+=layout->hook_call(FaceOwner,GA(GA_933019),GA(GA_8AD790),reinterpret_cast<void *>(&hook_name),reinterpret_cast<void **>(&next_name),flags)>0;
    ok+=layout->hook_call(FaceOwner,GA(GA_932F98),GA(GA_8ACC40),reinterpret_cast<void *>(&hook_bit),reinterpret_cast<void **>(&next_bit),flags)>0;
    ok+=layout->hook_call(FaceOwner,GA(GA_8AA860),GA(GA_8AA620),reinterpret_cast<void *>(&hook_entry),reinterpret_cast<void **>(&next_entry),flags)>0;
    editor_log("scenario_editor_share_init",ok,3);
}
}
