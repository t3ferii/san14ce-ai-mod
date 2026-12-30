// 진형 규칙 (formrules1228): what the start menu says about the fourteen formations of the original, in a game of an original scenario. Model and text: scenario_common_forms.h.
// Included by scenario_editor_dll.cpp after namespace fixdefs. Read from 기능설정.ini at every new game and every load, so what was saved counts from the next one; nothing of it goes into a save.
// The five values are written as the editor writes them and put back by fixdefs::restore, which runs before every new game and load. 상성 and 앞·옆·뒤 are answered by the hooks of the editor
// (ships::fights); FormRules.on stays 0, so a troop, a save and a picture are the original's in every other way and hook_save makes no marker.
static std::wstring marker_path(const std::string &save);   // the file of the editor beside a save (scenario_editor_dll.cpp)
namespace common_forms {
constexpr wchar_t Section[]=L"form_rules";
#ifdef SEDIT_HARNESS
static std::wstring harness_ini;
static std::wstring ini() {return harness_ini;}
#else
static std::wstring ini() {return game_folder()+L"\\AI_TacticsMod\\기능설정.ini";}
#endif
static std::wstring text_of(const wchar_t *key) {
    const std::wstring at=ini();if(at.empty())return L"";
    std::wstring s(32768,L'\0');s.resize(GetPrivateProfileStringW(Section,key,L"",&s[0],static_cast<DWORD>(s.size()),at.c_str()));return s;
}
static sedit::CommonForms load() {
    unsigned bad=0;const sedit::CommonForms c=sedit::read_common({text_of(L"stats"),text_of(L"front"),text_of(L"match")},&bad);
    if(bad)editor_log("scenario_editor_common_unread",bad,0);
    return c;
}
static bool save(const sedit::CommonForms &c) {
    const std::wstring at=ini();if(at.empty())return false;
    const sedit::CommonText t=sedit::write_common(c);bool ok=true;
    for(const auto &r:{std::pair<const wchar_t *,const std::wstring *>{L"stats",&t.stats},{L"front",&t.front},{L"match",&t.match}})ok=WritePrivateProfileStringW(Section,r.first,r.second->c_str(),at.c_str())!=0 && ok;
    return ok && sedit::read_common({text_of(L"stats"),text_of(L"front"),text_of(L"match")})==c;   // what is there now, not what was asked for
}
static bool stats_in;   // rows of the original are changed in this game: verify::run_pending leaves them out
static void put(const sedit::World &w,unsigned from,const sedit::CommonForms &c) {
    if(sedit::common_plain(c))return;
    unsigned wrote=0,refused=0;
    for(unsigned i=0;i<sedit::CommonPlaces;++i)for(unsigned k=0;k<sedit::CommonStats;++k) {
        const unsigned f=sedit::common_form(i),v=std::min<unsigned>(c.stat[f][k],caps::limit(k));if(!v)continue;   // the limit is lower when another mod holds the caps
        const sedit::Op o{sedit::OpKind::FormationDef,f,k,v};fixdefs::note_op(w,o);if(formations::write(w,o))++wrote;else ++refused;
    }
    stats_in=wrote!=0;
    bool front=false;for(unsigned i=0;i<sedit::CommonPlaces;++i)front=front || !sedit::common_front_plain(c,sedit::common_form(i));
    const bool pairs=[&]{for(unsigned i=0;i<sedit::CommonPlaces;++i)if(sedit::common_matches(c,sedit::common_form(i)))return true;return false;}();
    const bool hooked=pairs && ships::install(),turned=front && facing::install();   // refused = the original's fight, and the window says so
    if(front || pairs)sedit::put_common(sedit::form_rules(),c);
    editor_log("scenario_editor_common_forms",from|wrote<<4|refused<<12,(pairs?1u:0u)|(hooked?2u:0u)|(front?4u:0u)|(turned?8u:0u));
}
static void apply(const sedit::World &w,unsigned from,bool here) {   // from: 1 a new game, 2 a load; here: a game of the original. Behind fixdefs::restore
    stats_in=false;if(here && w.root)put(w,from,load());
}
static bool original_save(const std::string &save) {   // no marker beside it. One that is there and cannot be read is a save of the editor's all the same
    if(save.empty())return false;
    SetLastError(0);if(GetFileAttributesW(marker_path(save).c_str())!=INVALID_FILE_ATTRIBUTES)return false;
    const DWORD why=GetLastError();return why==ERROR_FILE_NOT_FOUND || why==ERROR_PATH_NOT_FOUND;
}
static bool original_scenario(int id) {   // the number of an edited scenario stays one when its file is gone
    return id>=0 && !sedit::list_number(static_cast<unsigned>(id)) && !InterlockedCompareExchange(&session::requested,0,0);
}
}
// ---- asked by the window (scenario_editor_rows.h; the start menu's frame)
void editor_forms_load(sedit::CommonForms &to) {to=common_forms::load();}
bool editor_forms_save(const sedit::CommonForms &c) {
    if(!common_forms::save(c))return false;
    bool front=false,pairs=false;for(unsigned i=0;i<sedit::CommonPlaces;++i) {const unsigned f=sedit::common_form(i);front=front || !sedit::common_front_plain(c,f);pairs=pairs || sedit::common_matches(c,f)!=0;}
    if(pairs)ships::install();   // so the window can say at once that another mod holds the places
    if(front)facing::install();
    return true;
}
EditorFormsState editor_forms_state() {
    EditorFormsState s{};for(unsigned k=0;k<sedit::CommonStats;++k)s.cap[k]=caps::limit(k);
    s.front_blocked=!facing::works();s.match_blocked=!ships::matchup_works();return s;
}
