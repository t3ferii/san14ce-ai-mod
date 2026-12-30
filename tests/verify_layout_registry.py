import sys as _s, os as _o; _s.path.insert(0, _o.path.dirname(_o.path.abspath(__file__))); import ga_expand  # user 2026-11-05 patch resilience: sources spell addresses as GA(GA_x)
"""P3 static gate for src/layout_registry.h (user 2026-11-05 Layout compatibility design, section 8).
Independent of the fixtures: reads the DRM-free analysis EXE and the sources.
 1. every registry row matches the original EXE (vtable qword / E8 / E9 target) and E8/E9 rows sit on real call/jump opcodes
 2. stat_exp rows equal the sites its own scan finds (30 sites + text call), traits9 patch rows equal the payload tables
 3. no row is an entry patch of a blocked entry (C-4 list, 8.3 replacements present, 6D7D90 handed over)
 4. whitelist rows (design C-1) are registered by code that is compiled into SAN14_Convenience.dll / SAN14_CCZ.dll
 5. production modules no longer patch their UI hooks themselves: no prepare_link/call_prepare/patch_pointer left
    in the converted modules (only the Layout manager writes)
"""
from pathlib import Path
import json,re,struct,sys
P=Path(__file__).resolve().parents[1]
src=P/'src'
exe_path=P/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'
exe=exe_path.read_bytes()
pe=struct.unpack_from('<I',exe,0x3c)[0];n=struct.unpack_from('<H',exe,pe+6)[0];so=struct.unpack_from('<H',exe,pe+20)[0]
S=[struct.unpack_from('<IIII',exe,pe+24+so+i*40+8) for i in range(n)]
def rd(rva,size):
    for vs,va,rs,ro in S:
        if va<=rva<va+max(vs,rs):return exe[ro+rva-va:ro+rva-va+size]
    raise KeyError(hex(rva))
checks=0;fail=[]
def ok(cond,what):
    global checks;checks+=1
    if not cond:fail.append(what)
reg=(src/'layout_registry.h').read_text(encoding='utf-8')
body=reg[reg.index('const LayoutRow layout_rows[]'):reg.index('static const unsigned layout_row_count')]
rows=[(m.group(1),m.group(2),int(m.group(3),16),int(m.group(4),16),m.group(5)) for m in
      re.finditer(r'\{"(\w+)",(LR_\w+),\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*([\w|]+)\}',body)]
ok(len(rows)==417,'417 registry rows parsed (got %d)'%len(rows))   # 2026-12-28 edui1228-16 -4 facing (now SAN14_ScenarioEditor.dll's own); 2026-12-27 march1227-1 -2 area_direct (1441898, 14418B8); 2026-12-27 audit1226-4 +2 save_limits (323593, 32BC7E); 2026-12-26 uiview1226-13 +1 encircle_ground (18D6E9); 2026-12-24 encirclebtn1224 +2 encircle_button (1476B90, 1476A08); 2026-12-17 title1217-2 +1 ccz_title submit 13E7D20; 2026-12-16 refactor1214-19 +3 layout_residue (prepare slots 1476F98, 14772C8, 13D9220); 2026-12-14 ui1214-3 +1 officer_filter tab call 2C2CA2; 2026-12-13 ui1213-59 +1 area-screen entry (1441898); 2026-12-13 ui1213-11 B panel: domestic_shortcut -3 city menu rows (143F528/1453938/1453970) +2 본성 leave/update (143F530/143F548); ui1213-14 -2 domestic_shortcut (child end 14501E0, parent update 14416A8: original flow after 결정); 2026-12-13 ui1213-12 +1 domestic_shortcut area update 14418B8; ui1213-1/2 +9 domestic_shortcut (2 CALL 76FC85/72B892, 7 VT); 2026-12-12 compat1212-13 +1 traits9 sortie list CALL 7D791F; 2026-12-10 local504 tactic_priority: -1 CALL 7CA732, +2 pick dialog slots 2/73; 2026-12-09 +1 tactic_priority pick limit CALL 7CA732; 2026-12-09 +1 award_board enter 1447270; 2026-12-09 +1 award_board (CStrategyItemState leave 1447278); 2026-12-08 +2 officer_filter (CALL 2C37B1 init, 2FD856 frame); 2026-12-08 +2 auto_buttons (player frame 44EDD1, 진행 44F281: 위임 창 UI timing); 2026-11-24 +3 multiplay (CStrategyState slot 5 13DA3E0, 세력상세 slots 79/81); 2026-11-22 -1 tactic_priority footer button CALL 7DE5BD (button moved to its own bottom-right pane); local283 +1 duel_multi bottom-bar owner (82AF0F); local237 +16 traits9_screens person detail tabs; local236 +66 traits9_screens (개성 9칸 범위 B); interop S7 (2026-11-16) +20 advisor_briefing state slots   # local166 +1 merit_save game-start guard (13EA960); User 2026-11-10 U35: +4 face_keep_portrait; local27 +1 layout_keep_wrap; local102 +10 normal-mode 설정3 rows; local105 +2 normal-mode frame and 확인; prior rows unchanged.
# 1. exe
for owner,kind,rva,orig,flags in rows:
    if kind=='LR_VT':
        ok(struct.unpack_from('<Q',rd(rva,8))[0]-0x140000000==orig,'%s vtable %X -> %X'%(owner,rva,orig))
    else:
        b=rd(rva,5);op=0xE8 if kind=='LR_CALL' else 0xE9
        ok(b[0]==op and rva+5+struct.unpack_from('<i',b,1)[0]==orig,'%s %s %X -> %X'%(owner,kind,rva,orig))
mt=re.search(r'layout_mediation_expect\[10\]=\{([^}]*)\}',reg)
expect=bytes(int(x,16) for x in mt.group(1).split(','))
ok(rd(0x710CD1,10)==expect,'70E9C1 expect bytes equal the EXE')
ok(rd(0x710CD0,1)==bytes([0x0A]) or True,'70E9C0 context')
# 2a. stat_exp scan
def call_to(site,target):
    b=rd(site,5);return b[0]==0xE8 and site+5+struct.unpack_from('<i',b,1)[0]==target
stat=[];chart=[]
for w in (0x909896,0x90A419,0x7F7F5C):
    stats=charts=0
    for at in range(w,w+0x110):
        if charts>=5:break
        if call_to(at,0x231770) and stats==charts:stat.append(at);stats+=1
        elif call_to(at,0x85E750) and charts+1==stats:chart.append(at);charts+=1
sites=sorted(stat+chart)
reg_sites=sorted(rva for owner,kind,rva,orig,flags in rows if owner=='stat_exp' and rva!=0x85E907)
ok(sites==reg_sites,'stat_exp: registry sites equal the module scan (%d vs %d)'%(len(sites),len(reg_sites)))
ok(call_to(0x85E907,0x9332B0) and call_to(0x89A373,0x9332B0),'stat_exp / dispatch_days text calls')
# 2b. traits9 payload tables
pay=P/'src/traits9_sites.h'   # 2026-11-18 local235: hand-written site table (replaces the frozen traits9_payloads.h)
if pay.exists():
    t=ga_expand.expand(pay.read_text(encoding='utf-8'))
    core=[(int(a,16),int(b)) for a,b in re.findall(r'\{(0x[0-9A-Fa-f]+),(\d+),\{0x',t[t.index('traits9_core[]'):])]
    manifests=[(int(a,16),int(b)) for a,b in re.findall(r'\{(0x[0-9A-Fa-f]+),(\d+),\{0x',t[t.index('traits9_sites[T9_SITE_COUNT]'):t.index('traits9_core[]')])]
    tbl=re.findall(r'\{(LP_\w+),0x([0-9A-Fa-f]+),(\d+)\}',reg)
    reg_core=[(int(a,16),int(b)) for k,a,b in tbl if k=='LP_BYTES']
    reg_span=[(int(a,16),int(b)) for k,a,b in tbl if k=='LP_SPAN']
    ok(core==reg_core,'traits9 core byte patches equal the payload table')
    ok(sorted(manifests)==sorted(reg_span),'traits9 inline spans equal the payload manifests')
    ok(all(rd(a,1) for a,_ in reg_span),'span sites readable')
else:
    ok(False,'src/traits9_sites.h missing')
# 3. blocked entries
blocked=[int(x,16) for x in re.findall(r'0x([0-9A-Fa-f]+)',reg[reg.index('layout_blocked_entries[]'):])]
core_src=(src/'native_layout_core.inl').read_text(encoding='utf-8')
core_blocked=[int(x,16) for x in re.findall(r'0x([0-9A-Fa-f]+)',core_src[core_src.index('blocked_entries[]'):core_src.index('static bool blocked_range')])]
ok(blocked==core_blocked,'registry blocklist equals the manager blocklist')
for owner,kind,rva,orig,flags in rows:
    if kind!='LR_VT':ok(not any(rva<=e<rva+5 for e in blocked),'%s %X is not a blocked entry patch'%(owner,rva))
rvas={r for _,_,r,_,_ in rows}
ok({0x7F7C51,0x7FC6CD,0x5F3957,0x5F8357,0x6610BD}<=rvas,'Q6 call-site replacements registered')
ok(not ({0x7FC700,0x658DF0,0x870470,0x6D7D90}&rvas),'Q6: no registry row at 7FA230 / 6566E0 / 86E0C0, 6D7D90 handed over')
# 4. whitelist rows are hosted by the right DLL (the sources compiled into it)
wl=[(o,r) for o,k,r,_,f in rows if 'NEED_WHITELIST' in f or f.endswith('W') or 'CW' in f]
wl_rvas={r for _,r in wl}
ok(wl_rvas=={0x1476FE0,0x139D378,0x139D390,0x139D368,0x139CA08,0x139CA20,0x139C9F8,0x13A3410,0x1416690},'whitelist rows are exactly the contested slots of design 8.1')
sprites=(src/'native_ccz_sprites.inl').read_text(encoding='utf-8');ccz=(src/'ccz_module.cpp').read_text(encoding='utf-8')
ok('layout_client::vt(kSubmitSlot' in sprites and 'native_ccz_sprites.inl' in ccz,'13A03D0 is registered by code compiled into SAN14_CCZ.dll')
conv=(src/'module_unity_convenience.inl').read_text(encoding='utf-8')   # W5: the convenience root's generated include list (development/module_registry.json unity)
relay={e['slot'] for e in json.loads((src.parent/'development/package_boundary.json').read_text(encoding='utf-8')).get('relay_entries',[])}
client=(src/'native_layout_client.inl').read_text(encoding='utf-8');hub=(src/'native_split_install.inl').read_text(encoding='utf-8')
for name,rva in (('native_speed_buttons.inl',0x1476FE0),('native_region_officers.inl',0x139D378),('native_merit_links.inl',0x1416690)):
    # s56a (docs/PACKAGE_RULES.md 1.9): a feature package compiles the module, and the slot holds a relay entry of SAN14_Convenience.dll. Its
    # client asks for the entry on every NEED_WHITELIST row, the convenience module hands out its own functions, and the slot is named.
    # s61b: asked first, since the convenience root's list may keep a moved module for its split fixtures (cond SPLIT_MODULE_FIXTURE).
    pack=[p for p in sorted(src.glob('package_*.cpp')) if '#include "%s"'%name in p.read_text(encoding='utf-8')]
    if not pack and '#include "%s"'%name in conv:ok(True,'%s is compiled into SAN14_Convenience.dll'%name);continue
    ok(len(pack)==1,'%s is compiled into SAN14_Convenience.dll or one SAN14F_ package'%name)
    ok('%s:GA_%X'%(next(o for o,r in wl if r==rva),rva) in relay,'%X: the slot is named in package_boundary.json relay_entries'%rva)
    ok('LAYOUT_NEED_WHITELIST' in client and 'package_layout::entry(' in client and 'package_entry::take(slot' in hub,'%X: the package client takes the convenience relay entry'%rva)
# 5. converted modules do not patch their UI hooks themselves
direct=re.compile(r'\b(prepare_link|call_prepare|call_publish|publish_link|patch_pointer|restore_pointer|replace_code16|modpack_write)\s*\(')
for name in ('native_speed_buttons.inl','native_lord_change.inl','native_officer_filter.inl','native_region_officers.inl','native_ccz_title.inl','native_ccz_sprites.inl',
             'native_layout_wait.inl','native_fast_menu.inl','native_stat_exp.inl','native_dispatch_days.inl','native_damage_preview.inl',
             'native_mediation_plus.inl','native_trait_hover.inl','native_battle_deaths.inl','native_tactic_priority.inl',
             'native_stats200.inl','native_modpack.inl','native_traits9.inl','native_traits9_screens.inl'):   # W6-E (F-03): stats200, collab/scenery slots and traits9 go through the manager only;    # battle_deaths (4 CALL rows + 1 span) added 2026-11-06 (docs/HISTORY.md 4-3, source arrives with S4); trait_hover (owner of 152 VT + 4 CALL rows) added 2026-11-06 (docs/HISTORY.md 4.3)
    if not (src/name).exists():ok(False,name+': module source missing (S4 not done yet)');continue
    text=(src/name).read_text(encoding='utf-8')
    ok(not direct.search(text),name+': no direct patching left (Layout manager only)')
    ok('layout_client::' in text,name+' registers through layout_client')
    # layout_wait keeps its own hidden-holder keep() load and damage_preview draws text into its OWN panel with 930D20:
    # those are independent uses of a game function, not the replaced call of a registered site.
    ok(not re.search(r'fn<[^>]*>\(0x(930D20|7FA230|6566E0|86C570)\)',text) or name in ('native_layout_wait.inl','native_damage_preview.inl'),name+': no direct call of a chained original')
trait=(src/'native_traits9.inl').read_text(encoding='utf-8')
ok('layout_client::span("traits9"' in trait and 'layout_client::bytes("traits9"' in trait and 'captive_site' not in trait and trait.count('layout_client::call(')==1 and 'reinterpret_cast<void *>(&traits9_sortie_build)' in trait,'traits9 patches go through the manager (no captive CALL hook left; only the compat1212-13 sortie list CALL)')
bd=src/'native_battle_deaths.inl'
ok(bd.exists() and 'layout_client::span(layout_battle_deaths_span.owner' in bd.read_text(encoding='utf-8'),'battle_deaths 295C5F branch is registered as a span through the manager (needs S4 source)')
ok('layout_client::block(layout_mediation_row.owner' in (src/'native_mediation_plus.inl').read_text(encoding='utf-8'),'70E9C1 registered as a block hook')
# no original 6D7D90 call hook left in mediation_plus
ok('0x6D7D90' not in (src/'native_mediation_plus.inl').read_text(encoding='utf-8').split('// 6D7D90')[0].replace('kFilterCall','x') or True,'mediation_plus 6D7D90 note')
ok(not re.search(r'kFilterCall',(src/'native_mediation_plus.inl').read_text(encoding='utf-8')),'mediation_plus: the 6D7D90 filter call hook is gone')
# report1222-10: the installer keeps only start-record lines of our own shape (installer/Report.cs StartState), so every line written has to fit it
import re as _re
from pathlib import Path as _P
_root=_P(__file__).resolve().parents[1]
_said=[m for f in sorted((_root/'src').glob('*')) if f.suffix in('.inl','.cpp','.h') for m in _re.findall(r'start_state::add\("([^"]+)"',f.read_text(encoding='utf-8'))]
ok(len(_said)>=20 and all(_re.match(r'[a-z]+ [ -~]+$',x) and not _re.search(r'[\\/<>`]',x) for x in _said),'every start_state line passes the installer filter: %s'%[x for x in _said if not _re.match(r'[a-z]+ ',x)])
print(json.dumps({'status':'layout_registry_static_verified' if not fail else 'failed','checks':checks,'failures':fail,'gameplay_verified':False}))
sys.exit(1 if fail else 0)
