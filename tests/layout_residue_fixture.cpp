// compat1211-13: pure parts of src/native_layout_residue.inl (locator, base64, the two JSON files) on real installed values.
// Mock checks only; the in-game index swap is not run here.
#define LAYOUT_RESIDUE_FIXTURE 1
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>
#include "../src/native_layout_residue.inl"
static int failures;
#define CHECK(c) do{if(!(c)){printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#c);++failures;}}while(0)
int main() {
    using namespace layout_residue;
    unsigned long long off=0,size=0;unsigned short bp=0;
    CHECK(parse_locator("4e774@13db#2",12,off,size,bp) && off==0x4e774 && size==0x13db && bp==0xF002);
    CHECK(parse_locator("47bf5@2df",9,off,size,bp) && off==0x47bf5 && size==0x2df && bp==0xFFFF);
    CHECK(parse_locator("10@20#1e&3",10,off,size,bp) && off==0x10 && size==0x20 && bp==0x301E);
    CHECK(!parse_locator("zz@1",4,off,size,bp));
    CHECK(!parse_locator("123",3,off,size,bp));
    // 24E16FBE (main screen, auto buttons) and 40F993CE (speed popup): previous entries of the installed state, mod offsets of the patch.
    const char state[]="{\r\n\"installed\": true,\r\n\"layout\":  {\r\n  \"bank\":  30,\r\n  \"format\":  1,\r\n  \"applied\": [618753982,1090098126],\r\n"
        "  \"previous_entries\":  {\r\n   \"618753982\":  \"SURSSzAwMDBFAAAAAAAAAA0AAAAAAAAAGWEAAAAAAAAAAAAAvm/hJFGqmVUAABIAAAAAAAAAAAA0ZTc3NEAxM2RiIzIA\",\r\n"
        "   \"1090098126\":  \"SURSSzAwMDBCAAAAAAAAAAoAAAAAAAAAyAsAAAAAAAAAAAAAzpP5QFGqmVUAABIAAAAAAAAAAAA0N2JmNUAyZGYA\"\r\n  }\r\n }\r\n}\r\n";
    const char patch[]="{\r\n \"format\": 2,\r\n \"records\": [\r\n  {\r\n   \"ktid\": 618753982,\r\n   \"offset\": 2352479,\r\n   \"size\": 5394,\r\n   \"dsz\": 26685\r\n  },\r\n"
        "  {\r\n   \"ktid\": 1090098126,\r\n   \"offset\": 2306401,\r\n   \"size\": 808\r\n  }\r\n ],\r\n \"legacy_records\": [\r\n  {\r\n   \"ktid\": 618753982,\r\n   \"offset\": 1,\r\n   \"size\": 2\r\n  }\r\n ]\r\n}\r\n";
    const unsigned complete=load_texts(state,sizeof(state)-1,patch,sizeof(patch)-1);
    CHECK(complete==2);CHECK(bank==30);CHECK(record_count==kMaxRecords);
    const Record *a=nullptr,*b=nullptr;
    for(unsigned i=0;i<record_count;++i){if(records[i].ktid==0x24E16FBEu)a=&records[i];if(records[i].ktid==0x40F993CEu)b=&records[i];}
    CHECK(a && a->group==kAuto && a->have_mod && a->have_prev && a->mod_off==2352479 && a->mod_size==5394 && a->prev_off==0x4e774 && a->prev_size==0x13db && a->prev_bp==0xF002);
    CHECK(b && b->group==kSpeed && b->have_mod && b->have_prev && b->mod_off==2306401 && b->mod_size==808 && b->prev_off==0x47bf5 && b->prev_size==0x2df && b->prev_bp==0xFFFF);
    CHECK(a && should_restore(*a,false,false) && !should_restore(*a,true,false) && !should_restore(*a,false,true));
    // A record without a known previous entry is never touched; nor is an absent layout record or a bank outside 24..31.
    for(unsigned i=0;i<record_count;++i)if(records[i].ktid==0xA3B4A82Eu)CHECK(!records[i].have_prev && !should_restore(records[i],false,false));
    // refactor1214-18: the list window's record is never put back; the others move at the first visit or when nothing holds them
    {
        auto of=[](unsigned ktid) {Record r{};r.ktid=ktid;r.group=group_of(ktid);r.have_mod=r.have_prev=true;return r;};
        Record l=of(0xA3B4A82Eu),m=of(0x24E16FBEu),s=of(0x4478851Eu),p=of(0xDA74DA9Fu);
        CHECK(quiet(l.ktid) && !should_restore(l,false,false) && movable(l,false,1,false));
        CHECK(movable(m,true,1,false) && movable(m,false,0,false));
        CHECK(!movable(m,false,1,false) && !movable(m,false,1u<<24,false) && !movable(m,false,~0u,false));
        // refactor1214-19: with the screen hooks in, the main screen / speed records stay ours and never wait; put back once = exchanged
        CHECK(stays(m,true) && movable(m,false,1u<<24,true) && !should_restore(m,false,true));
        m.done=true;CHECK(!stays(m,true) && !movable(m,false,1,true) && movable(m,false,0,true));
        // the footer draws nothing of ours; the "_en" windows are opened by us alone; the preset rows of the rule window still wait
        CHECK(quiet(0xD8913AB2u) && movable(s,false,1u<<24,false) && !stays(s,true) && should_restore(s,false,true));
        CHECK(!movable(p,false,1,true) && movable(p,false,0,true) && should_restore(p,false,true));
        CHECK(entry_offset(49,50,0x400)==49*16 && entry_offset(50,50,0x400)==0x400 && entry_offset(101,50,0x400)==0x810);
    }
    // refactor1214-19: what a screen loses while its feature is off, by screen and node count; the original counts (8, 86, 90) lose nothing
    {
        const MaskPlan popup=mask_plan(kPopup,12),hud=mask_plan(kHud,32);
        CHECK(popup.group==kSpeed && popup.ktid==0x40F993CEu && popup.first==8 && popup.last==12 && popup.object_from==284 && popup.object_to==160);
        CHECK(popup.size[0].node==0 && popup.size[0].from==284 && popup.size[0].to==160 && popup.size[1].node==1 && popup.size[1].from==364 && popup.size[1].to==240);
        CHECK(hud.group==kSpeed && hud.ktid==0x454A1BCCu && hud.first==hud.last && hud.size[0].node==18 && hud.size[0].to==160 && hud.size[1].node==19 && hud.size[1].to==240 && !hud.object_to);
        for(unsigned n:{89u,92u,95u}){const MaskPlan m=mask_plan(kMain,n);CHECK(m.group==kAuto && m.ktid==0x24E16FBEu && m.first==86 && m.last==n && !m.size[0].to && !m.object_to);}
        for(unsigned n:{93u,96u,99u}){const MaskPlan m=mask_plan(kMain,n);CHECK(m.group==kAuto && m.ktid==0x036BB544u && m.first==90 && m.last==n);}
        for(unsigned n:{0u,8u,32u,86u,87u,90u,91u,100u,255u})CHECK(mask_plan(kMain,n).group==kNone);
        CHECK(mask_plan(kPopup,8).group==kNone && mask_plan(kPopup,32).group==kNone && mask_plan(kHud,12).group==kNone && mask_plan(kScreens,12).group==kNone);
        for(const Owned &o:kOwned)if(keep_of(o.ktid)==kMask)CHECK(o.group==kSpeed || o.group==kAuto);
    }
    const char bad[]="{\"layout\": {\"bank\": 2}}";
    CHECK(load_texts(bad,sizeof(bad)-1,patch,sizeof(patch)-1)==0);
    const char none[]="{\"installed\": false}";
    CHECK(load_texts(none,sizeof(none)-1,patch,sizeof(patch)-1)==0 && record_count==0);
    printf(failures?"layout residue fixture: %d failure(s)\n":"layout residue fixture: ok\n",failures);
    return failures?1:0;
}
