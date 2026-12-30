// formrules1228: 진형 규칙 of the start menu through the DLL's own new game, save and load. h.exe <fonts> <png> common. Mock world, not an in-game check.
static void check_common_forms(const sedit::World &w) {
    using namespace sedit;using K=OpKind;const auto miss=[](const char *what,long long a=0,long long b=0){printf("MISS common %s %lld %lld\n",what,a,b);++total_misses;};
    wchar_t folder[MAX_PATH];GetTempPathW(MAX_PATH,folder);common_forms::harness_ini=std::wstring(folder)+L"form_rules_"+std::to_wstring(GetCurrentProcessId())+L".ini";
    {std::string head("\xFF\xFE",2);const std::wstring body=L"[combat]\r\nkeep=1\r\n";head.append(reinterpret_cast<const char *>(body.data()),body.size()*2);write_file(common_forms::harness_ini,head);}   // UTF-16, as 기능설정.ini
    const LoadFn was_new=next_new_game,was_load=next_load,was_save=next_save;next_new_game=next_load=next_save=[](uint8_t *,int,const char *){return 0;};
    const FormRules &r=form_rules();const auto rows=[&]{std::vector<uint8_t> v;for(unsigned f=1;f<=MaxFormation;++f)if(const uint8_t *p=formation_at(w,f))v.insert(v.end(),p,p+0xD0);return v;};
    const auto name=[&](const char *s,std::vector<uint8_t> &ctx,std::string &path){path=s;ctx.assign(0x100,0);*reinterpret_cast<const char **>(&ctx[0x50])=path.c_str();*reinterpret_cast<uint64_t *>(&ctx[0x60])=*reinterpret_cast<uint64_t *>(&ctx[0x68])=path.size();};
    std::string p1,p2;std::vector<uint8_t> plain_save,our_save;name("C:\\Users\\x\\Documents\\common_plain.s14",plain_save,p1);name("C:\\Users\\x\\Documents\\common_ours.s14",our_save,p2);DeleteFileW(marker_path(p1).c_str());DeleteFileW(marker_path(p2).c_str());
    uint32_t &id=field<uint32_t>(w.root,off::ScenarioId);const uint32_t id_was=id;id=3;uint8_t ctx[0x100]={};
    fixdefs::restore();for(unsigned i=0;i<CommonPlaces;++i)for(unsigned k=0;k<CommonStats;++k)formation_at(w,common_form(i))[formation_field(k).offset]=static_cast<uint8_t>(common_first_stat(common_form(i),k));
    formations::reset();const std::vector<uint8_t> clean=rows();
    const auto quiet=[&](const char *what){if(r.common || r.on || ships::fights() || r.matches)miss(what,r.common,r.on);if(rows()!=clean)miss(what,-1);if(common_forms::stats_in)miss(what,-2);};
    hook_new_game(ctx,3,nullptr);quiet("nothing saved: a new game of the original");hook_load(plain_save.data(),0,nullptr);quiet("nothing saved: a save");
    CommonForms c;put_common_stat(c,2,0,200);put_common_stat(c,9,3,1);put_common_match(c,2,3,MatchShare,150);put_common_match(c,3,2,MatchLess,999);recommend_common(c,5);put_common_share(c,5,FrontRear,400);
    if(!common_forms::save(c) || common_forms::load()!=c)miss("saved and read");if(GetPrivateProfileIntW(L"combat",L"keep",0,common_forms::harness_ini.c_str())!=1)miss("the rest of the file stays");
    const auto counts=[&](const char *what){
        if(!r.common || r.on || !ships::fights() || ships::on())miss(what,r.common,r.on);if(!edit::current.ops.empty())miss("no edit of a scenario",static_cast<long long>(edit::current.ops.size()));
        for(unsigned i=0;i<CommonPlaces;++i)for(unsigned k=0;k<CommonStats;++k)if(formations::read(w,common_form(i),k)!=common_stat(c,common_form(i),k))miss(what,common_form(i)*10+k,formations::read(w,common_form(i),k));
        for(unsigned f=1;f<=14;++f)for(unsigned k=0;k<FrontParts;++k)if(common_index(f)>=0 && front_value(r,f,k)!=c.face[f][k])miss(what,f*100+k);
        if(matched(r,2,3,300,0)!=450 || matched(r,3,2,300,0)!=1 || matched(r,1,2,300,0)!=300)miss("the blow",matched(r,2,3,300,0),matched(r,3,2,300,0));
    };
    hook_new_game(ctx,3,nullptr);counts("a new game of the original");const std::vector<uint8_t> told=rows();
    hook_save(plain_save.data(),0,nullptr);if(GetFileAttributesW(marker_path(p1).c_str())!=INVALID_FILE_ATTRIBUTES)miss("no file beside a save of the original");
    for(int turn=0;turn<20;++turn) {hook_load(plain_save.data(),0,nullptr);counts("a save of the original");if(rows()!=told)miss("again and again the same",turn);}
    // the same answers as a scenario that says the same
    {
        const auto tables=[&]{std::vector<uint16_t> v;for(const auto &f:r.face)for(const uint16_t x:f)v.push_back(x);for(const auto &a:r.match)for(const auto &d:a)for(const uint16_t x:d)v.push_back(x);v.push_back(static_cast<uint16_t>(r.matches));return v;};const std::vector<uint16_t> mine=tables();fixdefs::restore();common_forms::stats_in=false;quiet("put back");EditSet s;for(unsigned i=0;i<CommonPlaces;++i) {const unsigned f=common_form(i);for(unsigned k=0;k<CommonStats;++k)if(c.stat[f][k])s.ops.push_back(Op{K::FormationDef,f,k,c.stat[f][k]});for(unsigned k=0;k<FrontParts;++k)if(c.face[f][k])s.ops.push_back(Op{K::FormFacing,f,k,c.face[f][k]});}
        s.ops.push_back(Op{K::FormMatch,2,3|MatchShare<<8,150});s.ops.push_back(Op{K::FormMatch,3,2|MatchLess<<8,999});
        const Counts n=fixdefs::apply(w,s);if(n.refused)miss("the scenario's own",n.refused);if(rows()!=told || mine!=tables() || !r.on || r.common)miss("the scenario's own rules are the same tables",r.on,r.common);
        fixdefs::restore();quiet("and put back");
    }
    // where it does not count
    for(const int other:{static_cast<int>(FirstNumber),static_cast<int>(LastNumber)}) {hook_new_game(ctx,other,nullptr);quiet("the number of an edited scenario whose file is gone");id=static_cast<uint32_t>(other);hook_load(plain_save.data(),0,nullptr);quiet("and its save");id=3;}
    InterlockedExchange(&session::requested,1);hook_new_game(ctx,3,nullptr);quiet("while a scenario is made");hook_load(plain_save.data(),0,nullptr);quiet("and a save there");InterlockedExchange(&session::requested,0);
    write_file(marker_path(p1),"broken");hook_load(plain_save.data(),0,nullptr);quiet("a save of the editor's whose file cannot be read");DeleteFileW(marker_path(p1).c_str());
    hook_new_game(ctx,3,nullptr);counts("the original after all that");
    // original -> edited -> original
    edit::reset_current(3);edit::current.ops={Op{K::FormationDef,1,0,77}};fixdefs::restore();fixdefs::apply(w,edit::current);hook_save(our_save.data(),0,nullptr);if(GetFileAttributesW(marker_path(p2).c_str())==INVALID_FILE_ATTRIBUTES)miss("the file beside an edited save");
    hook_load(plain_save.data(),0,nullptr);counts("the original after an edited one");hook_load(our_save.data(),0,nullptr);if(r.common || formations::read(w,1,0)!=77 || formations::read(w,2,0)!=20)miss("an edited save has its own alone",formations::read(w,1,0),formations::read(w,2,0));hook_load(plain_save.data(),0,nullptr);counts("and back");
    // broken, one thing alone, nothing again; another mod in the way
    WritePrivateProfileStringW(common_forms::Section,L"match",L"2.3.0=150;garbage;3.2.2=999;",common_forms::harness_ini.c_str());hook_new_game(ctx,3,nullptr);counts("a broken piece is left out");
    {CommonForms s;put_common_stat(s,8,4,200);common_forms::save(s);hook_new_game(ctx,3,nullptr);if(r.common || ships::fights() || formations::read(w,8,4)!=200 || !common_forms::stats_in)miss("a value alone puts nothing into the fight",r.common,formations::read(w,8,4));}
    {CommonForms s;put_common_share(s,1,FrontSide,1);common_forms::save(s);hook_new_game(ctx,3,nullptr);if(!r.common || r.matches || rows()!=clean)miss("a side alone",r.common,r.matches);}
    common_forms::save(CommonForms());hook_new_game(ctx,3,nullptr);quiet("모두 원작으로");
    common_forms::save(c);harness_hooks=false;hook_new_game(ctx,3,nullptr);hook_load(plain_save.data(),0,nullptr);harness_hooks=true;hook_new_game(ctx,3,nullptr);counts("another mod in the way, then not");
    common_forms::harness_ini=std::wstring(folder)+L"no such folder\\x.ini";if(common_forms::save(c))miss("a file that cannot be written says so");hook_new_game(ctx,3,nullptr);quiet("no file at all");
    common_forms::harness_ini=std::wstring(folder)+L"form_rules_"+std::to_wstring(GetCurrentProcessId())+L".ini";DeleteFileW(common_forms::harness_ini.c_str());common_forms::harness_ini.clear();
    DeleteFileW(marker_path(p1).c_str());DeleteFileW(marker_path(p2).c_str());id=id_was;next_new_game=was_new;next_load=was_load;next_save=was_save;fixdefs::restore();edit::reset_current(3);
}
