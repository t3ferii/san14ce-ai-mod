// map1224-57·59: scenarios that come with the mod. AI_TacticsMod\assets\scenarios\<pack>\*.s14scn with list.txt (tools/scenario_packs.py). Each is put into 시나리오
// once, and data\scenario_editor\packs.txt keeps what was given: one the player took away does not come back, one he changed is his and stays (the new version
// stands beside it, map1225-27), one he did not touch follows the mod. A pack whose switch is off is only left out of the list; nothing is deleted. Included by scenario_editor_dll.cpp before the scenario library.
namespace packs {
struct Pack {const wchar_t *folder,*key;};   // key: [scenario_editor], nullptr = always there
static constexpr Pack kPacks[]={{L"battles",nullptr},{L"seungrii",L"pack_seungrii"}};
static std::vector<sedit::PackRow> given;static bool ready;
static bool on(const Pack &p) {return !p.key || GetPrivateProfileIntW(L"scenario_editor",p.key,0,(game_folder()+L"\\AI_TacticsMod\\기능설정.ini").c_str())!=0;}
static std::wstring record() {return data_folder(nullptr)+L"\\packs.txt";}
// audit1226-2: the pictures of one that has new faces or cut-ins come beside it, `이름.s14art`. The editor finds a picture by what it is, not by the name of its file,
// so a file of that name that was not given stays and ours stands next to it (Library.PutPictures of the installer does the same).
static bool same_file(const std::wstring &a,const std::wstring &b) {   // a piece at a time: with new faces for a whole scenario they are hundreds of MB (cast1228-7)
    share::Stamp x,y;if(!share::stamp_of(a,x) || !share::stamp_of(b,y) || x.size!=y.size)return false;
    std::string one,two;
    for(uint64_t at=0;at<x.size;at+=one.size()) {
        const uint32_t n=static_cast<uint32_t>(x.size-at<(4u<<20)?x.size-at:4u<<20);
        if(!share::read_part(a,at,n,one) || !share::read_part(b,at,n,two) || one!=two)return false;
    }
    return true;
}
static bool give_art(const std::wstring &from,const std::wstring &folder,const std::wstring &file,bool ours) {
    if(!held_away(from))return true;   // it has none
    const std::wstring name=folder+L"\\"+file.substr(0,file.size()-7);const bool there=held_away(name+L".s14art");if(there && same_file(from,name+L".s14art"))return true;
    const std::wstring to=name+(there && !ours?L" (그림).s14art":L".s14art"),temp=to+L".tmp";
    if(CopyFileW(from.c_str(),temp.c_str(),FALSE) && SetFileAttributesW(temp.c_str(),FILE_ATTRIBUTE_NORMAL) && MoveFileExW(temp.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING))return true;
    DeleteFileW(temp.c_str());return false;   // tried again in the next run
}
static bool done[sizeof(kPacks)/sizeof(kPacks[0])];
static void look() {   // before the scenario folder is read; the lists are read once in a run, a pack that comes on later is given then
    unsigned made=0,kept=0,broken=0,beside=0;bool changed=false;
    if(!ready) {ready=true;std::string text;if(read_file(record(),text))given=sedit::parse_pack(text,true);}
    for(size_t i=0;i<sizeof(kPacks)/sizeof(kPacks[0]);++i) {
        if(done[i] || !on(kPacks[i]))continue;
        done[i]=true;const std::wstring pack=kPacks[i].folder,from=game_folder()+L"\\AI_TacticsMod\\assets\\scenarios\\"+pack,to=share_folder();std::string text;
        if(!read_file(from+L"\\list.txt",text))continue;
        for(sedit::PackRow r:sedit::parse_pack(text,false)) {
            r.pack=pack;const sedit::PackRow *was=sedit::pack_row(given,pack,r.file);
            if(was && was->check==r.check)continue;   // this version was given
            const std::wstring at=sedit::pack_target(given,r,[&](const std::wstring &f,uint64_t &check) {
                std::string have;if(!read_file(to+L"\\"+f,have))return false;
                check=sedit::file_check(have);return true;});
            const auto note=[&](const std::wstring &f,uint64_t check) {if(sedit::PackRow *g=sedit::pack_row(given,pack,f))g->check=check;else {sedit::PackRow n;n.pack=pack;n.file=f;n.check=check;given.push_back(n);}};
            if(!at.empty()) {
                std::string fresh;
                if(!read_file(from+L"\\"+r.file,fresh) || sedit::file_check(fresh)!=r.check) {++broken;continue;}   // tried again in the next run
                if(at!=r.file) {fresh=sedit::pack_titled(fresh,at);++beside;}
                if(!give_art(from+L"\\"+r.file.substr(0,r.file.size()-7)+L".s14art",to,at,sedit::pack_row(given,pack,at)!=nullptr) || !write_file(to+L"\\"+at,fresh)) {++broken;continue;}
                note(at,sedit::file_check(fresh));++made;
            } else ++kept;
            note(r.file,r.check);changed=true;
        }
    }
    if(changed)write_file(record(),sedit::pack_text(given));
    if(made || kept)editor_log("scenario_editor_packs",made|(beside<<16),kept);   // beside: the player changed his, the new version stands next to it
    if(broken) {editor_log("scenario_editor_packs_failed",broken,made);fail_note::add("editor.packs","files %u",broken);}
}
static bool hidden(const std::wstring &file,uint64_t check) {   // one of a pack that is off, as it was given
    for(const auto &g:given)if(g.file==file && g.check==check)for(const Pack &p:kPacks)if(g.pack==p.folder)return !on(p);
    return false;
}
}
