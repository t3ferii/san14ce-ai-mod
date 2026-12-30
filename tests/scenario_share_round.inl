// map1224-71: the two shared files from one PC to another, with the real file code (scenario_editor_share.inl, scenario_editor_import.inl, the scan of the library) and a
// folder for each PC. One process = one PC = one start of the game. Run by tests/scenario_share_round.ps1; steps: make, open, add, second, mix, pick, guests, again, bare. Not an in-game check.
#include <fstream>
namespace round_trip {
static std::string originals;   // <game>\0010_KO
static unsigned bad;static void miss(const char *what,long long v=0) {++bad;if(bad<=40)printf("MISS %s %lld\n",what,v);}
static long long __fastcall path_here(unsigned id,char *out,unsigned *key) {   // 32F4D0
    char name[40];sprintf_s(name,"/scedaexce%02u.s14",id);const std::string p=originals+name;if(key)*key=0;
    if(GetFileAttributesA(p.c_str())==INVALID_FILE_ATTRIBUTES) {out[0]=0;return 0;}
    strcpy_s(out,0x1000,p.c_str());return 0;
}
static void __fastcall no_entry(uint8_t *,char *,int) {}
static std::string plain(const std::wstring &w) {return import_old::utf8(w);}
static void start(const std::wstring &game) {
    originals=plain(game)+"/0010_KO";InitializeCriticalSection(&library::scan_lock);
    const unsigned at=GA(GA_32F4D0);SYSTEM_INFO si{};GetSystemInfo(&si);
    image=static_cast<Obj>(VirtualAlloc(nullptr,0x4000000,MEM_RESERVE,PAGE_EXECUTE_READWRITE));if(!at || !image || !VirtualAlloc(image+(at&~0xFFFu),0x2000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)) {miss("no place for the function");return;}
    uint8_t *f=image+at;f[0]=0x48;f[1]=0xB8;void *to=reinterpret_cast<void *>(&path_here);memcpy(f+2,&to,8);f[10]=0xFF;f[11]=0xE0;   // mov rax,.. / jmp rax
    share::next_entry=&no_entry;
}
struct Opened {std::wstring file;sedit::Scenario s;};
static std::vector<Opened> open_all() {   // as the game does with an entry of the list: read, then every picture gets a number of this PC
    std::vector<Opened> all;library::scan();
    WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((share_folder()+L"\\*"+ShareExtension).c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return all;
    do {Opened o;o.file=fd.cFileName;std::string t;if(!read_file(share_folder()+L"\\"+o.file,t) || !sedit::parse_scenario(t,o.s)) {miss("a scenario is not read");continue;}all.push_back(o);} while(FindNextFileW(h,&fd));
    FindClose(h);std::sort(all.begin(),all.end(),[](const Opened &a,const Opened &b) {return a.file<b.file;});return all;
}
static uint64_t sum(const std::string &b) {return sedit::file_check(b);}
// What a scenario shows, without the numbers of this PC: every op with its picture written as the picture's own tag, and the bytes the game would get for it.
static void tell(Opened &o,std::ofstream &out) {
    if(!share::notice(o.s).empty())out<<"notice\n";
    share::seat(o.s.edits.ops,o.s.faces,o.s.face_tags);
    const sedit::Tags tags=sedit::tags_of(o.s.edits.ops,sedit::NumberFace);std::map<uint32_t,uint32_t> places;unsigned shown=0,lost=0;
    out<<"scenario "<<plain(o.file)<<" name "<<plain(o.s.name)<<" base "<<o.s.base<<" body "<<sum(o.s.body)<<" ops "<<o.s.edits.ops.size()<<"\n";
    std::vector<std::string> pictures;
    for(const auto &t:tags) {
        if(places.count(t.second))miss("two numbers for one picture after it was opened",t.first);
        places[t.second]=t.first;uint8_t entry[16]={};std::string line="picture "+std::to_string(t.second);bool whole=true;
        for(const int kind:{0xB,9,10}) {
            *reinterpret_cast<int *>(entry)=kind;char path[1024]="none";share::hook_entry(entry,path,static_cast<int>(t.first));std::string b;
            if(share::theirs(t.first)) {const unsigned k=kind==0xB?0u:kind==9?1u:2u;if(!read_file(share::own_file(t.first,k),b))b.clear();}
            else if(!strcmp(path,"none") || !read_file_a(path,b))b.clear();   // the game opens the path from its own folder: so does this
            if(!b.empty() && !share::theirs(t.first)) {std::vector<uint8_t> g;if(!face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(b.data()),b.size(),g) || !art::game_page(g))miss("the game refuses the head of a picture (9570E0)",t.first);}   // s14scn1225-8
            whole=whole && !b.empty() && share::picture_ok(b,kind==0xB?0u:kind==10?2u:(b.size()?(share::arts.count(t.second) && !share::arts[t.second].part[1].size?0u:1u):1u));line+=" "+std::to_string(b.empty()?0:sum(b));
        }
        ++(whole?shown:lost);pictures.push_back(line+(whole?"":" lost"));
        if(whole!=(share::there(t.first)))miss("there() says something else than the files",t.first);
    }
    std::sort(pictures.begin(),pictures.end());for(const auto &l:pictures)out<<l<<"\n";   // the numbers, and so their order, are of this PC
    std::map<uint32_t,uint32_t> back;for(const auto &p:places)back[p.second]=p.first;
    std::vector<std::string> lines;
    for(const sedit::Op &op:o.s.edits.ops) {
        if(op.kind==sedit::OpKind::NumberTag && op.a==sedit::NumberFace)continue;
        const bool face=(op.kind==sedit::OpKind::PersonFieldSet && op.b==sedit::FieldFace) || (op.kind==sedit::OpKind::TacticDef && (op.b==sedit::TacticFieldCutFace || op.b==sedit::TacticFieldLetter));
        std::string l=std::to_string(static_cast<unsigned>(op.kind))+" "+std::to_string(op.a)+" "+std::to_string(op.b)+" ";
        if(op.kind==sedit::OpKind::Text)l+=plain(sedit::text_of(op.c));else if(face && back.count(op.c))l+="tag"+std::to_string(back[op.c]);else {l+=std::to_string(op.c);if(face && sedit::own_face_number(op.c))l+=" untagged";}
        lines.push_back(l);
    }
    for(const auto &l:lines)out<<l<<"\n";
    for(unsigned i=0;i<sedit::HeaderFaces;++i)if(o.s.face_tags[i])out<<"head "<<i<<" "<<o.s.face_tags[i]<<" "<<(share::shown(static_cast<uint32_t>(o.s.faces[i]))==o.s.face_tags[i]?"shown":"not shown")<<"\n";
    unsigned cuts=0,words=0;const sedit::World w=game_world();   // and the calls of the battle
    for(unsigned id=1;id<=sedit::MaxTactic;++id)sedit::tactic_arts()[id]=sedit::TacticArt{};
    for(const sedit::Op &op:o.s.edits.ops)if(op.kind==sedit::OpKind::TacticDef && op.b>=sedit::TacticFieldCut)sedit::apply_tactic_plain(w,op);
    for(unsigned id=1;id<=sedit::MaxTactic;++id) {const auto c=tactic_art::cut_of(id),l=tactic_art::letter_of(id,true);cuts+=c.kind==tactic_art::KindLarge;words+=l.kind==tactic_art::KindLarge && sedit::tactic_arts()[id].letter>=sedit::PictureFirst && l.number==static_cast<int>(sedit::tactic_arts()[id].letter);}
    fixdefs::restore();   // an untouched scenario after this one: nothing of the pictures stays (the calls answer nothing of ours)
    for(unsigned id=1;id<=sedit::MaxTactic;++id) {const sedit::TacticArt &a=sedit::tactic_arts()[id];if(a.cut || a.face || a.letter || tactic_art::cut_of(id))miss("a picture stays after the scenario");}
    out<<"battle "<<cuts<<" "<<words<<"\n";
    printf("%s: %u pictures shown, %u lost, %u cut-ins, %u writings, %zu edits\n",plain(o.file).c_str(),shown,lost,cuts,words,o.s.edits.ops.size());
}
// s14scn1225-10: a save is opened and nobody looked at the scenario folder before (no library::scan): what the officers and the battle get then. The first round only went
// through the list, and the player saw grey boxes and the game's stand-in face.
static void load(const Opened &o) {
    sedit::EditSet set=o.s.edits;share::seat_save(game_world(),set);unsigned faces=0,stand_in=0,drawn=0,grey=0;
    for(const auto &t:sedit::tags_of(set.ops,sedit::NumberFace)) {
        const auto a=share::arts.find(t.second);bool whole=true,middle=a!=share::arts.end() && a->second.part[1].size;
        for(const int kind:{0xB,9,10}) {
            uint8_t entry[16]={};*reinterpret_cast<int *>(entry)=kind;char path[1024]="none";share::hook_entry(entry,path,static_cast<int>(t.first));std::string b;std::vector<uint8_t> g;
            if(!strcmp(path,"none") || !read_file_a(path,b) || !face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(b.data()),b.size(),g) || g.size()<8 || memcmp(g.data()+4,"0600",4))whole=false;
        }
        bool tactic=false;for(const sedit::Op &op:set.ops)tactic=tactic || (op.kind==sedit::OpKind::TacticDef && (op.b==sedit::TacticFieldCutFace || op.b==sedit::TacticFieldLetter) && op.c==t.first);
        (void)middle;++(tactic?drawn:faces);if(!whole)++(tactic?grey:stand_in);
    }
    unsigned cuts=0,words=0,want_cuts=0,want_words=0;const sedit::World w=game_world();
    for(unsigned id=1;id<=sedit::MaxTactic;++id)sedit::tactic_arts()[id]=sedit::TacticArt{};
    for(const sedit::Op &op:set.ops)if(op.kind==sedit::OpKind::TacticDef && op.b>=sedit::TacticFieldCut) {sedit::apply_tactic_plain(w,op);want_cuts+=op.b==sedit::TacticFieldCutFace;want_words+=op.b==sedit::TacticFieldLetter;}
    for(unsigned id=1;id<=sedit::MaxTactic;++id) {const auto c=tactic_art::cut_of(id),l=tactic_art::letter_of(id,true);cuts+=c.kind==tactic_art::KindLarge;words+=l.kind==tactic_art::KindLarge && sedit::tactic_arts()[id].letter>=sedit::PictureFirst && l.number==static_cast<int>(sedit::tactic_arts()[id].letter);}
    fixdefs::restore();
    printf("save of %s: faces %u, the stand-in instead %u; pictures of tactics %u, refused or not there %u; cut-ins %u of %u, writings %u of %u\n",plain(o.file).c_str(),faces,stand_in,drawn,grey,cuts,want_cuts,words,want_words);
    if(stand_in || grey || cuts!=want_cuts || words!=want_words)miss("a save does not show its pictures",static_cast<long long>(stand_in)+grey);
}
static void make_stale() {   // the loose copies of the pictures of tactics as v19..v19.1.1 left them: "0060" in the head
    unsigned n=0;for(const auto &a:share::arts)if(!a.second.loose && !a.second.part[1].size)for(const unsigned k:{0u,2u}) {
        const std::wstring p=share::file_of(a.first,k);std::string b;std::vector<uint8_t> g;if(p.empty() || !read_file(p,b) || !face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(b.data()),b.size(),g))continue;
        memcpy(&g[4],"0060",4);if(write_file(p,art::zp1_of(std::string(g.begin(),g.end()))))++n;
    }
    printf("made old: %u files\n",n);if(!n)miss("no copy was made old");
}
static art::Image paint(unsigned seed,bool wide) {   // a picture nobody else has
    art::Image m;m.size(wide?512u:300u,wide?128u:400u);unsigned v=seed*2654435761u+1u;
    for(unsigned y=0;y<m.h;++y)for(unsigned x=0;x<m.w;++x) {uint8_t *p=m.at(x,y);const unsigned c=seed%50==1?(v=v*1664525u+1013904223u):(x/16*7+y/16*13+v)*2654435761u;p[0]=static_cast<uint8_t>(c>>24);p[1]=static_cast<uint8_t>(c>>16);p[2]=static_cast<uint8_t>(c>>8);p[3]=wide && (y<20 || y>108)?uint8_t(0):uint8_t(255);}
    return m;
}
static uint32_t add_picture(unsigned seed,bool wide) {const art::Image m=paint(seed,wide);const art::Parts p=wide?art::writing_parts(m,3):art::cut_parts(m);const uint32_t n=share::keep_made(p.large,p.small_);if(!n)miss("a picture is not kept",seed);return n;}
static void officer(std::vector<sedit::Op> &ops,unsigned v,const std::wstring &name,uint32_t face) {
    using namespace sedit;ops.push_back(Op{OpKind::PersonNew,v,0,1});ops.push_back(scenario_import::words_op(v,TextGiven,name));if(face)ops.push_back(Op{OpKind::PersonFieldSet,v,FieldFace,face});
}
static uint32_t random_tag() {static uint32_t s=0x1234567;s=s*1664525u+1013904223u;return s?s:1u;}
static void save(sedit::Scenario &s) {   // the end of the editor's own 저장 (session::save_now), without the world of the game
    sedit::give_tags(s.edits.ops,&random_tag,&share::tag_of);for(unsigned i=0;i<sedit::HeaderFaces;++i)s.face_tags[i]=s.faces[i]>=0?share::tag_of(static_cast<uint32_t>(s.faces[i])):0u;
    const std::wstring file=free_file(share_folder(),s.name);unsigned pictures=0;
    if(!write_file(share_folder()+L"\\"+file,sedit::serialize_scenario(s)) || !share::write_art(share_folder()+L"\\"+file,s,pictures))miss("the two files are not written",pictures);
}
// ships1226-19 (user 2026-12-26 「시나리오를 편집기로 새로 만들거나 삭제해도 정상작동하는 방법이지?」): files are read side by side; the list follows every file made, changed, broken and deleted.
static void list_follows() {
    using namespace sedit;const std::wstring dir=share_folder();std::string original;if(!read_original(3,original)) {miss("the original scenario 3 is not there");return;}
    const auto file=[](unsigned k) {return L"목록 "+std::to_wstring(k)+ShareExtension;};
    const auto put=[&](unsigned k,const std::wstring &name) {Scenario s;s.base=s.edits.base=3;s.base_check=file_check(original);s.name=name;for(unsigned h=0;h<(k<3?HexCount:k);++h)s.edits.ops.push_back(Op{OpKind::Terrain,h,1+(h+k)%14,0});if(!write_file(dir+L"\\"+file(k),serialize_scenario(s)))miss("a file of the list is not written",k);};
    const auto shown=[&](unsigned k,const std::wstring &name) {library::Slot s;const unsigned n=library::number_of(file(k));if(!n || !library::lookup(n,s) || s.name!=name || GetFileAttributesW(library::cache_file(n).c_str())==INVALID_FILE_ATTRIBUTES)miss("the list does not show a file",k);return n;};
    const size_t before=(library::scan(),library::names().size());unsigned number[12]={};
    for(unsigned k=0;k<12;++k)put(k,L"처음 "+std::to_wstring(k));
    library::scan();for(unsigned k=0;k<12;++k)number[k]=shown(k,L"처음 "+std::to_wstring(k));if(library::names().size()!=before+12)miss("made files in the list",static_cast<long long>(library::names().size()));
    put(1,L"바꿈");session::file=file(4);if(!delete_scenario())miss("the editor does not delete");
    if(GetFileAttributesW((dir+L"\\"+file(4)).c_str())!=INVALID_FILE_ATTRIBUTES || GetFileAttributesW((dir+L"\\삭제됨\\"+file(4)).c_str())==INVALID_FILE_ATTRIBUTES)miss("a deleted file is not in its folder");
    if(library::number_of(file(4)) || GetFileAttributesW(library::cache_file(number[4]).c_str())!=INVALID_FILE_ATTRIBUTES)miss("a deleted scenario stays in the list");
    write_file(dir+L"\\"+file(5),"broken");put(12,L"새로");library::scan();shown(12,L"새로");if(library::number_of(file(5)))miss("a broken file is in the list");
    for(unsigned k=0;k<12;++k)if(k!=4 && k!=5 && shown(k,k==1?std::wstring(L"바꿈"):L"처음 "+std::to_wstring(k))!=number[k])miss("a number of the list moved",k);
    if(library::names().size()!=before+11)miss("the list after a delete",static_cast<long long>(library::names().size()));
    for(unsigned k=0;k<13;++k)DeleteFileW((dir+L"\\"+file(k)).c_str());
    library::scan();if(library::names().size()!=before)miss("the list after all are gone",static_cast<long long>(library::names().size()));printf("the list follows its files: 13 made, 1 changed, 1 broken, all deleted\n");
}
// edui1227-34: officers of a real scenario (the only one in the folder that is not 「데려온 곳」) through the functions behind the page, with the page's own reading of the original scenario.
// guests: they come, the scenario is saved. again: the next start opens it, and the page knows who is here. bare: the pictures of that scenario are not here, the player's own stand on their numbers.
static void original_bodies() {   // the reading of the game's own files, against another reader's (SAN14_GUEST_FILES: base_<N>.bin)
    wchar_t dir[MAX_PATH]{};const bool known=GetEnvironmentVariableW(L"SAN14_GUEST_FILES",dir,MAX_PATH)!=0;unsigned read_=0,compared=0;ULONGLONG worst=0;
    for(int n=1;n<200;++n) {
        std::string body;const ULONGLONG t=GetTickCount64();const bool ok=panel::guests::plain_body(n,body);worst=std::max(worst,GetTickCount64()-t);char name[40];sprintf_s(name,"/scedaexce%02d.s14",n);
        if(ok!=(GetFileAttributesA((originals+name).c_str())!=INVALID_FILE_ATTRIBUTES))miss("an original scenario is not read",n);
        if(!ok)continue;
        ++read_;if(body.size()<600000)miss("an original scenario is short",n);std::string other;if(known && read_file(std::wstring(dir)+L"\\base_"+std::to_wstring(n)+L".bin",other)) {++compared;if(other!=body)miss("another reader reads it otherwise",n);}
    }
    printf("original scenarios read %u, the same as another reader's %u, the longest %llu ms\n",read_,compared,worst);if(read_<40)miss("original scenarios",read_);
}
static const panel::guests::Source &page_of_guests() {   // the page, up to the officers of that scenario
    using namespace panel;people::officers_on=true;guests::known.clear();guests::start();while(guests::looked<guests::files.size())guests::look_on();size_t at=guests::found.size();for(size_t i=0;i<guests::found.size();++i)if(guests::found[i].name!=L"데려온 곳")at=i;
    if(at==guests::found.size())miss("no scenario with officers in the folder");else guests::open(static_cast<unsigned>(at));
    if(guests::source.people.empty())miss("nobody in it");return guests::source;
}
static int guests_step(const std::wstring &step,const std::wstring &result) {
    using namespace sedit;namespace part=guest_plan_part;base_state();std::ofstream out(result,std::ios::binary);
    if(step==L"guests" || step==L"bare") {
        if(step==L"guests")original_bodies();
        const panel::guests::Source from=page_of_guests();if(bad)return 1;unsigned pictures=0,bare=0;for(const Guest &g:from.people) {pictures+=g.picture!=0;bare+=panel::guests::no_picture(g);}
        printf("%s: %zu officers, %u with a picture of their own, %u of these are not here\n",plain(from.from.name).c_str(),from.people.size(),pictures,bare);
        if(!pictures || bare!=(step==L"bare"?pictures:0u))miss("the page says whose picture is missing",bare);
        panel::m.mk_city=5;panel::guests::all_of_them();const size_t many=panel::guests::chosen.size();panel::made_now.clear();{const Obj game_=image;image=nullptr;panel::guests::go();image=game_;}const World w=game_world();   // the image has only the function that finds the files
        if(!many || panel::made_now.size()!=many || edit::undo.size()!=1)miss("all of them come in one step",static_cast<long long>(panel::made_now.size()));
        const Tags faces=tags_of(from.ops,NumberFace),people=tags_of(edit::current.ops,NumberPerson);unsigned right=0,strange=0,cuts=0,letters=0;
        for(const Guest &g:from.people) {
            const unsigned n=guest_here(people,g);uint8_t *p=n?person_num(w,n):nullptr;if(!p)continue;const uint32_t f=read_person_field(p,*person_field(FieldFace));
            if(g.picture) {const bool ours=!share::theirs(f) && share::shown(f)==g.picture;right+=ours;strange+=!ours;if(share::there(f)!=(step==L"guests"))miss("his picture",f);}else if(f!=g.get(FieldFace))miss("a face of the game changed",f);
        }
        if(right!=pictures || strange)miss("a face is somebody else's",strange);
        for(unsigned id=1;id<=MaxTactic;++id)if(spare_tactic(id) && tactic_in_use(w,id)) {   // the pictures of the tactics that came, by the pictures' tags
            const std::wstring name=tactic_name(w,id);unsigned there=0;for(unsigned k=1;k<=MaxTactic && !there;++k)if(part::text_word(from.ops,k,TextTacticName)==name)there=k;
            for(const unsigned field_:{unsigned(TacticFieldCutFace),unsigned(TacticFieldLetter)}) {
                const Op *was=there?part::last(from.ops,OpKind::TacticDef,there,field_):nullptr,*is=part::last(edit::current.ops,OpKind::TacticDef,id,field_);const uint32_t tag=was && own_face_number(was->c)?tag_at(faces,was->c):0u;
                if(tag && (field_==TacticFieldCutFace || spare_tactic(there))) {   // a tactic of the game with another cut-in comes under another name: its writing is the name
                    if(!is || share::shown(is->c)!=tag)miss("the picture of a tactic",id);else ++(field_==TacticFieldLetter?letters:cuts);}else if(is && own_face_number(is->c))miss("a tactic has a picture nobody gave it",id);
            }
        }
        printf("%zu came: %u pictures of officers, %u cut-ins, %u writings; %s\n",many,right,cuts,letters,plain(session::message).c_str());
        Scenario s;s.base=s.edits.base=3;std::string original;if(read_original(3,original))s.base_check=file_check(original);s.name=L"데려온 곳";s.edits.ops=edit::current.ops;if(step==L"guests")save(s);
        return bad?1:0;
    }
    auto all=open_all();all.erase(std::remove_if(all.begin(),all.end(),[](const Opened &o) {return o.s.name!=L"데려온 곳";}),all.end());if(all.size()!=1) {miss("the scenario they came into",static_cast<long long>(all.size()));return 1;}
    tell(all[0],out);if(step==L"guests_open")return bad?1:0;
    edit::current.ops=all[0].s.edits.ops;const auto &from=page_of_guests();const Tags people=tags_of(edit::current.ops,NumberPerson);unsigned here=0;for(const Guest &g:from.people)here+=guest_here(people,g)!=0;
    panel::guests::all_of_them();printf("the page again: %u of %zu are here already, %zu can be chosen\n",here,from.people.size(),panel::guests::chosen.size());if(here!=std::min<size_t>(from.people.size(),150) || panel::guests::chosen.size()!=from.people.size()-here)miss("who came is known at the next start",here);
    return bad?1:0;
}
static int run(const std::wstring &step,const std::wstring &game,const std::wstring &result) {
    using namespace sedit;start(game);if(bad)return 1;
    if(step==L"guests" || step==L"bare" || step==L"again" || step==L"guests_open") {const int r=guests_step(step,result);printf("{\"misses\":%u}\n",bad);return r || bad?1:0;}
    if(step==L"load") {
        WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((share_folder()+L"\\*"+ShareExtension).c_str(),&fd);if(h==INVALID_HANDLE_VALUE) {miss("no scenario here");return 1;}
        do {Opened o;o.file=fd.cFileName;std::string t;if(!read_file(share_folder()+L"\\"+o.file,t) || !parse_scenario(t,o.s))miss("a scenario is not read");else load(o);} while(FindNextFileW(h,&fd));
        FindClose(h);printf("{\"misses\":%u}\n",bad);return bad?1:0;
    }
    if(step==L"make") {   // the maker: 1000 officers of his own with 60 pictures, 12 cut-ins, 12 writings; and the folder of changed game files, if there is one
        std::string original;if(!read_original(3,original)) {miss("the original scenario 3 is not there");return 1;}
        Scenario s;s.base=s.edits.base=3;s.base_check=file_check(original);s.name=L"천 명의 무장";s.intro=L"공유 시험";std::vector<uint32_t> faces;
        share::look();for(unsigned k=0;k<60;++k)faces.push_back(add_picture(k+1,false));
        for(unsigned k=0;k<1000;++k)officer(s.edits.ops,FirstNewPerson+k,L"장수"+std::to_wstring(k),faces[k%60]);
        for(unsigned k=0;k<12;++k) {s.edits.ops.push_back(Op{OpKind::TacticDef,40+k,TacticFieldCutFace,add_picture(100+k,false)});s.edits.ops.push_back(Op{OpKind::TacticDef,40+k,TacticFieldLetter,add_picture(200+k,true)});}
        s.faces[1]=static_cast<int>(faces[3]);save(s);
    }
    if(step==L"second") {   // another maker, whose pictures have the same numbers as the first one's (artmix1226)
        std::string original;if(!read_original(3,original)) {miss("the original scenario 3 is not there");return 1;}
        Scenario s;s.base=s.edits.base=3;s.base_check=file_check(original);s.name=L"둘째 시나리오";share::look();
        for(unsigned k=0;k<3;++k)officer(s.edits.ops,FirstNewPerson+k,L"둘째"+std::to_wstring(k),add_picture(300+k,false));
        s.edits.ops.push_back(Op{OpKind::TacticDef,40,TacticFieldCutFace,add_picture(310,false)});s.edits.ops.push_back(Op{OpKind::TacticDef,40,TacticFieldLetter,add_picture(311,true)});
        {   // artmix1226-5: an imported scenario has its names in the body and no words for them; officer 12 is another man there
            size_t head=0;std::string plain,mine;if(!scenario_body::unpack(original,head,plain))miss("the body of the original");mine=plain;bool done=false;
            for(size_t k=0;k<seat_body::PersonRows;++k) {const size_t at=seat_body::PersonAt+k*seat_body::PersonRow;if(seat_body::u16(mine,at+0x96)!=12)continue;const wchar_t name[2][8]={L"이",L"순신"};for(unsigned p=0;p<2;++p)for(unsigned i=0;i<7;++i) {const uint16_t c=static_cast<uint16_t>(name[p][i]);memcpy(&mine[at+p*0x0E+i*2],&c,2);}done=true;}
            s.body=scenario_body::make_line(plain,mine);if(!done || s.body.empty())miss("a name in the body");s.edits.ops.push_back(Op{OpKind::PersonFieldSet,12,FieldFace,add_picture(312,false)});
        }
        save(s);list_follows();
    }
    std::vector<Opened> all;
    if(step==L"pick") {   // artmix1226: the same with real files (-Real): a face, a cut-in and a writing of four letters of the first, whatever another file has besides, the writing on two tactics
        library::scan();panel::shelf::look();const auto &files=panel::shelf::files;Scenario s;s.base=s.edits.base=3;std::string original;if(read_original(3,original))s.base_check=file_check(original);s.name=L"섞은 것";std::wstring why;std::set<uint32_t> want;
        const auto page=[](uint32_t tag,unsigned part,std::vector<uint8_t> &g,art::Image &m) {std::string z;return share::art_bytes(tag,part,z) && face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g) && art::read_page(g.data(),g.size(),0,m);};
        const auto keep=[&](uint32_t n) {if(!n)miss("a real picture is not taken");want.insert(share::tag_of(n));return n;};
        const auto show=[&](uint32_t n,const wchar_t *name) {std::vector<uint8_t> g;art::Image m;if(!page(share::tag_of(n),0,g,m)) {miss("a real picture is not read again",n);return;}std::vector<uint32_t> px(static_cast<size_t>(m.w)*m.h);for(unsigned y=0;y<m.h;++y)for(unsigned x=0;x<m.w;++x) {const uint8_t *p=m.at(x,y);px[static_cast<size_t>(y)*m.w+x]=0xFF000000u|static_cast<uint32_t>(p[0]*p[3]/255)<<16|static_cast<uint32_t>(p[1]*p[3]/255)<<8|static_cast<uint32_t>(p[2]*p[3]/255);}write_png(result.substr(0,result.rfind(L'\\'))+name,px.data(),static_cast<int>(m.w),static_cast<int>(m.h));};
        unsigned heads[3]={};std::set<uint32_t> seen;for(const auto &f:files)for(const auto &p:f.pictures)if(p.kind!=panel::shelf::Face && seen.insert(p.tag).second) {std::string z;std::vector<uint8_t> g;if(share::art_bytes(p.tag,0,z) && face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g))++heads[art::game_page(g)?0:art::old_page(g)?1:2];}
        printf("pictures of tactics in the files: %u with the head of the game, %u with that of an older version, %u others\n",heads[0],heads[1],heads[2]);
        {   // every picture with its names, to be held against the files by another reader (artmix1226-5)
            std::ofstream names(result.substr(0,result.rfind(L'\\'))+L"\\names.tsv",std::ios::binary);for(const auto &f:files)for(const auto &p:f.pictures)names<<import_old::utf8(f.title)<<'\t'<<p.kind<<'\t'<<p.number<<'\t'<<p.tag<<'\t'<<import_old::utf8(p.name)<<'\t'<<import_old::utf8(panel::shelf::find(p.tag)->name)<<'\n';
        }
        unsigned officers=0,tactics=50;std::set<uint32_t> used;bool four=false;
        for(const auto &f:files) {
            const panel::shelf::Picture *face=nullptr,*cut=nullptr,*word=nullptr;
            for(const auto &p:f.pictures) {if(used.count(p.tag))continue;if(p.kind==panel::shelf::Face && !face)face=&p;if(p.kind==panel::shelf::Cut && !cut)cut=&p;if(p.kind==panel::shelf::Writing && !word) {std::vector<uint8_t> g;art::Image m;if(page(p.tag,0,g,m) && art::places_in(m)==4)word=&p;}}
            for(const auto *p:{face,cut,word})if(p)used.insert(p->tag);
            if(face)officer(s.edits.ops,FirstNewPerson+officers++,L"얼굴"+std::to_wstring(officers),keep(share::take(face->tag,face->number,why)));
            if(cut)s.edits.ops.push_back(Op{OpKind::TacticDef,tactics,TacticFieldCutFace,keep(share::take(cut->tag,cut->number,why))});
            if(word) {
                const uint32_t same=keep(share::take(word->tag,word->number,why));tactic_art::Pick p;p.kind=tactic_art::KindLarge;p.number=static_cast<int>(same);if(share::tag_of(same)!=word->tag || tactic_art::letters_of(p)!=4)miss("a real writing of four letters",same);
                for(const unsigned t:{tactics,tactics+1})s.edits.ops.push_back(Op{OpKind::TacticDef,t,TacticFieldLetter,same});if(!four) {show(same,L"\\four.png");if(cut)show(static_cast<uint32_t>(share::take(cut->tag,cut->number,why)),L"\\cut.png");}four=true;
            }
            if(cut || word)tactics+=2;
        }
        if(!officers || !four)miss("faces and writings in the real files",officers);save(s);share::look();const auto f=share::art_files.find(share_folder()+L"\\섞은 것.s14art");std::set<uint32_t> have;if(f!=share::art_files.end())for(const auto &p:f->second.parts)have.insert(p.tag);
        printf("mixed: %zu real pictures of %zu files\n",have.size(),files.size());if(have!=want || want.count(0))miss("the new file has what is used and nothing else",static_cast<long long>(have.size()));
        all=open_all();std::ofstream out(result,std::ios::binary);for(Opened &o:all)if(o.s.name==L"섞은 것")tell(o,out);printf("{\"misses\":%u}\n",bad);return bad?1:0;
    }
    if(step==L"mix") {   // artmix1226: a player who opened neither takes pictures of both and one of his own tool, through the functions behind the boards
        library::scan();panel::shelf::look();const World w=game_world();const panel::shelf::File *one=nullptr,*two=nullptr;for(const auto &f:panel::shelf::files) {if(f.title==L"천 명의 무장")one=&f;if(f.title==L"둘째 시나리오")two=&f;}
        if(!one || !two || share::book.at.size()>1) {miss("two scenarios nobody opened: only the face of the list has a number",static_cast<long long>(share::book.at.size()));return 1;}
        const auto of=[](const panel::shelf::File &f,unsigned kind,size_t at) {for(const auto &p:f.pictures)if(p.kind==kind && !at--)return p;miss("no such picture",kind);return panel::shelf::Picture();};
        {unsigned n=0;for(const auto &p:two->pictures)n+=p.kind==panel::shelf::Face && p.name==L"이순신" && panel::shelf::find(p.tag)->name==p.name;if(n!=1)miss("an officer has the name the body of his scenario gives him",n);}
        Scenario s;s.base=s.edits.base=3;std::string original;if(read_original(3,original))s.base_check=file_check(original);s.name=L"섞은 것";std::wstring why;std::set<uint32_t> want;const unsigned Face=panel::shelf::Face,Cut=panel::shelf::Cut,Writing=panel::shelf::Writing;
        const auto taken=[&](const panel::shelf::Picture &p) {const uint32_t n=share::take(p.tag,p.number,why);if(!n)miss("a picture is not taken",p.tag);want.insert(share::tag_of(n));return n;};
        officer(s.edits.ops,FirstNewPerson,L"첫째에서",taken(of(*one,Face,5)));officer(s.edits.ops,FirstNewPerson+1,L"둘째에서",taken(of(*two,Face,0)));officer(s.edits.ops,FirstNewPerson+2,L"둘째에서",taken(of(*two,Face,2)));
        s.edits.ops.push_back(Op{OpKind::TacticDef,50,TacticFieldCutFace,taken(of(*two,Cut,0))});
        {const auto p=of(*one,Writing,1);const uint32_t n=taken(p);if(share::tag_of(n)!=p.tag)miss("a writing stays as it is",n);s.edits.ops.push_back(Op{OpKind::TacticDef,50,TacticFieldLetter,n});}
        {const auto p=of(*two,Writing,0);const uint32_t n=taken(p);if(share::tag_of(n)!=p.tag)miss("a writing stays as it is",n);s.edits.ops.push_back(Op{OpKind::TacticDef,51,TacticFieldLetter,n});}
        if(!share::theirs(7000) || !share::sizes_missing(7000).empty())miss("the picture of the game's own tool");want.insert(share::tag_of(7000));s.edits.ops.push_back(Op{OpKind::TacticDef,51,TacticFieldCutFace,7000});
        (void)w;save(s);share::look();const auto f=share::art_files.find(share_folder()+L"\\섞은 것.s14art");std::set<uint32_t> have;if(f!=share::art_files.end())for(const auto &p:f->second.parts)have.insert(p.tag);
        printf("mixed: %zu pictures in the new file, of the %zu and %zu of the two\n",have.size(),one->pictures.size(),two->pictures.size());if(have!=want || want.count(0))miss("the new file has what is used and nothing else",static_cast<long long>(have.size()));
        all=open_all();all.erase(std::remove_if(all.begin(),all.end(),[](const Opened &o) {return o.s.name!=L"섞은 것";}),all.end());if(all.size()!=1)miss("the mixed scenario",static_cast<long long>(all.size()));
        std::ofstream out(result,std::ios::binary);for(Opened &o:all)tell(o,out);printf("{\"misses\":%u}\n",bad);return bad?1:0;
    }
    all=open_all();
    if(step==L"add") {   // the one who got it adds an officer, a picture and a cut-in and passes it on
        for(Opened &o:all) {
            if(o.s.name!=L"천 명의 무장")continue;
            Scenario s=o.s;share::seat(s.edits.ops,s.faces,s.face_tags);std::vector<Op> ops;for(const Op &op:s.edits.ops)if(op.a!=FirstNewPerson+999 || (op.kind!=OpKind::PersonNew && op.kind!=OpKind::PersonFieldSet && op.kind!=OpKind::Text))ops.push_back(op);
            s.edits.ops=ops;officer(s.edits.ops,FirstNewPerson+999,L"받은사람",add_picture(777,false));s.edits.ops.push_back(Op{OpKind::TacticDef,60,TacticFieldCutFace,add_picture(778,false)});s.name=L"이어 만든 것";save(s);
        }
        all=open_all();
    }
    if(step==L"stale") {make_stale();printf("{\"misses\":%u}\n",bad);return bad?1:0;}
    std::ofstream out(result,std::ios::binary);for(Opened &o:all)tell(o,out);
    {   // map1225-1: the board of faces offers every face of the opened files, and each can be drawn
        size_t faces=0,drawn=0,broken=0;std::set<uint32_t> tags;for(const Opened &o:all)for(const auto &t:tags_of(o.s.edits.ops,NumberFace)) {const auto a=share::arts.find(t.second);if(a!=share::arts.end() && a->second.part[1].size && !share::theirs(t.first) && tags.insert(t.second).second)++faces;}
        panel::faces_read::shared_path=&share::reader_path;const std::vector<uint32_t> here=share::faces_here();
        for(const uint32_t n:here) {std::vector<std::uint8_t> px;if(panel::faces_read::decode(n,px) && !px.empty())++drawn;else if(!share::there(n))++broken;}   // broken: the check of the file refused it
        printf("the board of faces: %zu of %zu, %zu drawn, %zu broken in the file\n",here.size(),faces,drawn,broken);if(here.size()<faces || drawn+broken!=here.size())miss("a face is not in the board",static_cast<long long>(drawn));
    }
    unsigned listed=0;for(unsigned n=FirstNumber;n<=LastNumber;++n)listed+=library::slots[n].used;printf("in the list %u of %zu\n",listed,all.size());if(listed!=all.size())miss("the list of the game",listed);
    printf("{\"misses\":%u}\n",bad);return bad?1:0;
}
}
