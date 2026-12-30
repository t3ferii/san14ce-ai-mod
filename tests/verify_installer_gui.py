import sys as _s, os as _o; _s.path.insert(0, _o.path.dirname(_o.path.abspath(__file__))); import ga_expand  # user 2026-11-05 patch resilience: sources spell addresses as GA(GA_x)
"""Static check: the GUI installer catalog (installer/InstallerGui.cs) equals the
distribution/FeatureSelect.ps1 catalog (section/key/default/group/requires/inherit/tab), the
DLL applies every Requires as an AND, and the GUI delegates DLL installation to the guarded
관리.ps1 (-NonInteractive). Not a UI/game check."""
from pathlib import Path
import ast,json,re,sys
P=Path(__file__).resolve().parents[1]
gui=(P/'installer/InstallerGui.cs').read_text(encoding='utf-8')
menu=(P/'distribution/FeatureSelect.ps1').read_text(encoding='utf-8-sig')
from hub_text import hub_text   # 2026-11-16 multi-unit refactor: hub = native_core.inl + native_patch_core.inl + native_adapter.cpp
adapter=hub_text(P)
split_manage=(P/'distribution/SplitManage.ps1').read_text(encoding='utf-8-sig')
fail=[];checks=0
def ok(cond,what):
    global checks;checks+=1
    if not cond:fail.append(what)
rows=re.findall(r'new Feature\("([^"]+)", "(\w*)", "(\w+)", "(\w+)", (\d), "([\w.]*)", "([\w.]*)"',gui)
ps=re.findall(r"Group='(\w*)'; Section='(\w+)'; Key='(\w+)'; Default=(\d); Requires='([\w.]*)'; Inherit='([\w.]*)'; Tab='([^']+)'",menu)
cs={(s,k):(g,int(d),r,i,t) for t,g,s,k,d,r,i in rows}
pm={(s,k):(g,int(d),r,i,t) for g,s,k,d,r,i,t in ps}
ok(len(rows)==len(cs) and len(ps)==len(pm),'duplicate keys')
ok(cs==pm,'GUI/PS catalogs differ: %s'%sorted(k for k in set(cs)|set(pm) if cs.get(k)!=pm.get(k)))
ids={s+'.'+k for s,k in cs}
# 사용자 결정 2026-10-28: 충돌 옵션 사용 중지 (ExcludedBy보다 우선, mission_v2 OFF도 동일).
# ??? ?? 2026-11-03: ?? ?? ?? ??? ?? ?? ?? ?? ???? ??.
# 사용자 결정: 사용 중지 키 읽기 제거 2026-11-03.
retired={'scenario_editor.extra_traits','scenario_editor.extra_tactics','battle_rules.facing','domestic.area_direct','combat.departures','combat.group_advance','combat.support','diplomacy.diplomacy_overinvest','officer_ui.unified',
         'ccz.ccz_hide_model','ccz.ccz_depth','ccz.ccz_far_keep','performance.timer_1ms',
         'combat.siege_native','extensions.scenery_skip',
         'season.season_fire','season.season_rain','diagnostics.band_dev_spawn',
         'combat.ship_repair_strike','diagnostics.duel_multi_test','diagnostics.duel_multi_motion','extensions.duel_multi',
         'diagnostics.duel_manual_test','diagnostics.duel_manual_gap','combat.wall_age_siege',
         'combat.stationary_retreat','combat.siege_no_catapult','combat.siege_no_trap','combat.siege_no_build',
         'combat.ai_catapult_block',
         # 2026-12-06 combat unification stage 1 (COMBAT_REDESIGN 10.9): build keys retired
         'combat.ai_build_control','combat.siege_fort_first','combat.siege_ring10','combat.builder_ruler_fill','combat.retake_build',
         'personnel.officer_rotation',   # 10.9 stage 3: moved to [combat] officer_rotation
         'combat.military_layer','combat.mission_v2','combat.siege_stall_near',   # 10.9 stage 4: always on
         # user 2026-12-04: the 멀티플레이 and 180 모드팩 tabs retired (code kept for a later upgrade, DLLs out of the package)
         'multiplay.hotseat','groups.modpack','season.season_map','season.season_weather','season.season_disaster',
         'season.season_damage','season.season_news','season.season_domestic','season.season_cloud','season.season_tiles',
         # user 2026-12-06 (local400): 개성 9칸 and 능력치 상한 200 folded into the scenario editor
         'extensions.traits9','extensions.stats200',
         # user 2026-12-07 「하나로 묶어」: folded into 모드 전투 지휘 (always on) or into combat.aggression / combat.neutral_wall
         'combat.sortie_formation','combat.supply_relay','combat.saturated_departures','combat.garrison_recall','combat.recall_veto',
         'combat.front_hire','combat.ai_wall_block','combat.tribe_terrain_path','combat.district_intercept_block','combat.siege_no_watchtower',
         'combat.ai_max_aggression','combat.attack_eval70','combat.retreat_eval60','combat.combat_cut','combat.hit_response',
         'combat.ranged_facility_kill','combat.siege_guard','combat.siege_guard_range','combat.obstacle','combat.path_wall',
         'combat.wall_age_pick','combat.path_wall_siege','combat.wall_hold_chase',
         # user 2026-12-07: 논공 친애·군주 가족 retired; 능력치 100 이후 성장 folded into the scenario editor
         'personnel.merit_friendship','personnel.merit_bond16','extensions.stats200_growth',
         'domestic.domestic_direct',
         # user 2026-12-07 「종속기능 본기능에 합치기」: folded children and the choice keys moved into their parent switch
         'game_flow.briefing16','battle_rules.expert_ingame','domestic.region_officer_traits','officer_ui.drag_learn_multi','domestic.domestic_free',
         'personnel.ai_search2','personnel.officer_first',   # s65 (2026-12-16): follow groups.combat
         'personnel.awards_horse','personnel.awards_v16','personnel.ai_learn','personnel.merit_troops_level','domestic.population_rate',
         'extensions.duel_relay_gap','extensions.duel_relay_join','ccz.band_troops','ccz.band_morale',
         'game_flow.destruction_ticket','personnel.injury_herbal',
         # user 2026-12-09 「스위치 다 퇴역시키고 렉제거 하나로」: every acceleration follows groups.performance (게임 렉 제거)
         'performance.distance','performance.name_lookup','performance.layout_keep','performance.fast_menu','performance.appear_batch',
         'performance.area_index','performance.path_fast','performance.path_alt','performance.sort_cache','performance.path_city_ring',
         'performance.face_keep','performance.face_prefetch','performance.rank_fast','progress_native.geometry','game_flow.fast_save',
         # user 2026-12-11 compat1210g-07 「콜라보, 능력치 200, 전법서 다중 습득, -> 우리껄로해」: fixed ours, the choice rows retired
         'compat.collab','compat.drag_learn','compat.stats200',
         # user 2026-12-12 compat1212-22 「논공 가챠 코드만 호환시키고 남은건 우리쪽에서 기능포기」: every choice row but merit_gacha retired
         'compat.range_wedge','compat.battle_deaths','compat.speed_buttons','compat.scene_summary','compat.auto_personnel',
         'compat.fast_menu','compat.domestic_selection','compat.population'}   # user 2026-12-07 「군사제안도 … 1개로 합쳐」   # user 2026-12-07 「군주 직할대 자동내정은 퇴역시켜줘」   # 2026-11-30 combat redesign stage 1: replaced by combat.ai_build_control / always on; local248: band_dev_spawn folded into the band idle rule; 2026-11-12: scenery skip became a briefing topic; v15.17: season fire/rain off since local133
retired_body=re.search(r'HashSet<string> Retired = new HashSet<string> \{(.*?)\};',gui,re.S)
ok(retired_body is not None and set(re.findall(r'"([\w.]+)"',retired_body[1]))==retired,'GUI retired set')
ps_retired={s+'.'+k for s,k in re.findall(r"Section='(\w+)'; Key='(\w+)';[^\r\n]*Retired=\$true",menu)}
ok(ps_retired==retired,'PS retired set equals GUI')
ok((P/'FeatureSelect.ps1').read_text(encoding='utf-8-sig')==menu,'game-folder PS catalog equals distribution')
ok((P/'SplitManage.ps1').read_text(encoding='utf-8-sig')==split_manage,'game-folder guarded manager equals distribution')
# v18.1 (user 2026-12-10 pub1210-1, docs/V18_1_FIX.md 4): a changed own module (the old v15.1 local14 CCZ case included) is backed up
# and replaced instead of stopping the update; the loader is found by content and is never written to the chain file.
ok("$taskRepaired+=$taskName" in split_manage and 'function Get-AiLoaderPlan' in split_manage and "Test-AiLoader $taskChain" in split_manage
   and '설치된 입력 DLL 또는 보존 DLL이 변경되었습니다' not in split_manage.replace('「설치된 입력 DLL 또는 보존 DLL이','')
   ,'v18.1 repairs a changed module / foreign loader instead of refusing')
ok('f.departures = f.group_advance = f.support = false;' in adapter and
   'if (f.mission_v2) { f.departures = false;' not in adapter,'DLL retired switches unconditionally OFF')
# 사용자 결정: 사용 중지 키 읽기 제거 2026-11-03.
for key in ('departures','group_advance','support'):
    ok(not re.search(r'feature_key\(config, L"combat", L"%s"'%key,adapter),'retired combat key is not read: '+key)
ok('retired 2026-10-28 (mission_v2 conflict); keys no longer read' in adapter,'DLL combat retirement decision recorded')
ok('diplomacy_overinvest' not in adapter,'archived diplomacy key is not read (2026-12-07)')
ok(gui.count('Catalog.Counted(f) && Catalog.Listed(f)')==2 and 'public static bool Listed(Feature f) { return !Retired.Contains(f.Id) && f.Section != "compat"; }' in gui and 'public static bool Counted(Feature f) { return !f.IsMaster || !Items.Any(c => !c.IsMaster && c.Group == f.Key && !Retired.Contains(c.Id)); }' in gui,'tab denominator excludes retired rows and group masters, counts a standalone master (맵에디터) and a master whose children are all retired (게임 렉 제거, 2026-12-09)')
ok(menu.count("Retired=$true;")==122 and   # 2026-12-30 +2 scenario_editor.extra_traits, extra_tactics (into the scenario editor);   # 2026-12-28 +1 battle_rules.facing (into the scenario editor);   # 2026-12-16 +2 (ai_search2, officer_first);   # 2026-12-12 +8 compat choice rows (compat1212-22);   # 2026-12-11 +3 compat fixed rows (collab, drag_learn, stats200)
     # 2026-12-09 +15 게임 렉 제거 children;   # +1 injury_herbal;   # +1 destruction_ticket;   # 2026-12-07 +14 folded children / choice keys;   # 2026-12-07 +1 domestic_direct;   # 2026-12-07 +3 (merit_friendship, merit_bond16, stats200_growth); 2026-12-07 +23 (combat switch consolidation); 2026-12-06 +2 (traits9, stats200 into the scenario editor); 10.9 stage 1 +5 (build keys)
     # 2026-11-22 +1 extensions.duel_multi (multi-duel removed); v16.7 +2 relay dev keys moved; local316 +1 combat.wall_age_siege; 2026-11-30 stage 1 +5; 2026-12-04 +10 (멀티플레이·180 tabs)
   menu.count("Note='\uc784\ubb34 \uc77c\uad00\uc131 v2\uc640 \ucda9\ub3cc\ud574 \uc0ac\uc6a9\uc774 \uc911\uc9c0\ub41c \uae30\ub2a5\uc785\ub2c8\ub2e4.'")==3 and
   menu.count("Note='\uac1c\ubc1c \uc911\uc9c0\ub85c \uc81c\uac70\ub41c \uae30\ub2a5\uc785\ub2c8\ub2e4.'")==1 and
   '\uac1c\ubc1c \uc911\uc9c0\ub85c \uc81c\uac70\ub41c \uae30\ub2a5' in gui,'user decision 2026-11-03: retirement explanations')
ok(cs.get(('diagnostics','terrain_diag_mode'))==('diagnostics',0,'','','기타(개발용)'),'terrain diagnostic mode catalog/default/group/tab')
ok('Math.Max(0, Math.Min(3, n))' in gui and "[Math]::Max(0, [Math]::Min(3, $taskNumber))" in menu,'terrain diagnostic mode keeps 0..3')
ok('0 — 기준: foam ON / renderer ON' in gui and '[0 기준]' in menu and '번호=값' in menu,'GUI/PS expose four terrain diagnostic choices')
ok('A/B/C는 진단 전용입니다.' in gui and '실제 지형 편집·저장에는 사용하지 마세요.' in menu,'terrain diagnostic warning')
ok('AssemblyVersion("15.4.0.0")' in gui,'installer assembly version 15.4.0.0')
tabs=('게임렉제거(성능)','전투','편의성','게임성','조조전','맵에디터','기타(개발용)')
# user 2026-12-04: the 멀티플레이 and 180 모드팩 tabs are retired; their rows stay in the catalog (Retired, hidden) with the old tab name.
retired_tabs=('멀티플레이','180(wprkfdid12-ux) 모드팩 호환')
ok('public static readonly string[] Tabs = { "%s" };'%'", "'.join(tabs) in gui,'GUI tab order')
layout_core=(P/'src/native_layout_core.inl').read_text(encoding='utf-8')   # compat1210: Layout reads the [compat] choices
for (s,k),(g,d,r,i,t) in cs.items():
    ok(t in tabs or (t in retired_tabs and s+'.'+k in retired),'unknown tab %s'%t)
    ok(g=='' or ('groups.'+g) in ids,'unknown group for %s.%s'%(s,k))
    ok(r=='' or r in ids,'unknown parent for %s.%s'%(s,k))
    ok(i=='' or i in ids,'unknown inherit for %s.%s'%(s,k))
    if (s,k)==('diagnostics','ai_trace_original'):
        ok('f.trace_original = f.ai_trace && GetPrivateProfileIntW(L"diagnostics", L"ai_trace_original"' in adapter,'DLL does not AND ai_trace_original with ai_trace')
    elif (s,k)==('diagnostics','ai_trace_capture'):
        ok('f.ai_trace_capture = f.trace_original && GetPrivateProfileIntW(L"diagnostics", L"ai_trace_capture"' in adapter,'DLL does not AND ai_trace_capture with ai_trace_original')
    elif (s,k)==('diagnostics','ai_trace_seed'):   # a number (the seed), read only with ai_trace_original
        ok('f.ai_trace_seed_value = f.trace_original ? static_cast<unsigned>(GetPrivateProfileIntW(L"diagnostics", L"ai_trace_seed"' in adapter,'DLL does not gate ai_trace_seed by ai_trace_original')
    elif s=='compat' and s+'.'+k not in retired:   # compat1210: Layout reads the choice itself and ANDs the parent key (and its group) before acting
        ps,pk=r.split('.')
        # compat1210g: the owner may differ from the key (auto_personnel -> owner auto_reward); a choice row is never a fixed row
        row=re.search(r'\{"\w+",L"%s",L"%s",L"%s",(.*?)\},'%(k,ps,pk),layout_core,re.S)
        # compat1212-18: an optional 14th field peer_first (missing key = 0) follows fixed=false; fixed must stay false
        tail=row[1].replace(' ','').replace('\r','').replace('\n','') if row else ''
        ok(row is not None and (not tail.endswith('true') or tail.endswith('false,true')) and
           'GetPrivateProfileIntW(c.our_section,c.our_key,0,config)!=0 &&' in layout_core and
           '(c.fixed || GetPrivateProfileIntW(L"compat",c.key,c.peer_first?0:1,config)!=0)' in layout_core,'Layout does not AND compat.%s with %s'%(k,r))
        if row is not None and tail.endswith('false,true'):
            ok(str(d)=='0','compat.%s reads a missing key as 0 (peer first): the installer default must be 0 too'%k)
    elif r and s+'.'+k not in retired and (s,k) not in {('progress_native','geometry'),('ccz','ccz_hide_model'),('ccz','ccz_depth'),('ccz','ccz_far_keep'),('domestic','population_rate'),('personnel','merit_troops_level'),('combat','siege_guard_range'),('ccz','band_troops'),('ccz','band_morale'),('ccz','band_setting'),('extensions','duel_relay_gap'),('extensions','duel_relay_join'),('season','season_fire'),('season','season_rain'),('season','season_weather'),('season','season_disaster'),('season','season_damage'),('season','season_news'),('season','season_domestic'),('season','season_cloud'),('season','season_tiles'),('diagnostics','band_dev_spawn')}:  # season_*: retired (fire/rain local133, rest 2026-12-04); band_dev_spawn: ccz_bands && dev_group() + raw diagnostics read
        # The DLL must AND the parent so a child can never run alone.
        parent={'scenario_editor.enabled':'scenario_editor'}.get(r,r.split('.')[1])   # the field of the editor's own switch
        ok(re.search(r'f\.%s = f\.%s && feature_key\(config, L"%s", L"%s"'%(k,parent,s,k),adapter) is not None,'DLL does not AND %s with %s'%(k,parent))
    if i:
        # combat-group keys are read without `on &&`: they follow [groups] combat, not the convenience master.
        ok(re.search(r'f\.%s = %sfeature_key\(config, L"%s", L"%s", f\.%s\)'%(k,'' if g=='combat' else 'on && ',s,k,i.split('.')[1]),adapter) is not None,'DLL inherit differs for %s'%k)
masters={k for (s,k),(g,_,r,*_) in cs.items() if g=='' and r==''}
# W9 dependency audit: every feature-level AND / split inheritance in the DLL must be a child row in the installer.
expected_requires={
 ('scenario_editor','pack_seungrii'):'scenario_editor.enabled',
 ('combat','wall_age_pick'):'combat.path_wall',
 ('combat','wall_hold_chase'):'combat.obstacle',
 ('combat','path_wall_siege'):'combat.path_wall',
 ('domestic','region_officer_traits'):'domestic.region_officers',
 ('domestic','region_officer_trait_text'):'domestic.region_officers',
 # ('personnel','awards_ai'): independent since 2026-12-07 (user 「명품 자동배분은 코드를 나누자」)
 
 ('personnel','merit_friendship'):'personnel.merit',
 ('domestic','domestic_free'):'domestic.domestic',

 ('performance','face_prefetch'):'performance.face_keep',
 ('performance','path_alt'):'performance.path_fast',
 ('performance','sort_cache'):'performance.path_fast',
 ('performance','path_city_ring'):'performance.path_fast',
 ('diagnostics','ai_trace_original'):'diagnostics.ai_trace',
 ('diagnostics','ai_trace_capture'):'diagnostics.ai_trace_original',   # local343
 ('diagnostics','ai_trace_seed'):'diagnostics.ai_trace_original',      # local371
 ('real_estate','terrain_edit'):'game_flow.advisor_briefing',
 ('personnel','recruit'):'game_flow.advisor_briefing',   # hireadv1218-3
 ('extensions','duel_relay_gap'):'extensions.duel_relay',   # v16.7
 ('extensions','duel_relay_join'):'extensions.duel_relay',   # local313
 ('extensions','duel_relay_cam'):'extensions.duel_relay',   # local447
 ('combat','ai_tactic_rate'):'combat.ai_tactic_order',   # 2026-12-12 전법 발동률 균형 (1 = computer row, 2 = player row)
 ('compat','battle_deaths'):'extensions.battle_deaths',   # compat1210 same-feature choices (Layout reads them)
 ('compat','drag_learn'):'officer_ui.drag_learn',
 ('compat','speed_buttons'):'game_flow.speed_buttons',
 ('officer_ui','board_routes'):'officer_ui.group_board',   # groupmove1224
}
for (s,k),parent in expected_requires.items():
    ok(cs.get((s,k),(None,None,None,None,None))[2]==parent,'installer Requires missing for %s.%s -> %s'%(s,k,parent))
expected_inherit={}   # 2026-12-07: recruit_ai / injury_herbal shown independent (they never needed the parent)
for (s,k),parent in expected_inherit.items():
    ok(cs.get((s,k),(None,None,None,None,None))[3]==parent,'installer Inherit missing for %s.%s -> %s'%(s,k,parent))
# Player-facing descriptions: every active non-development item explains itself and keeps internal evidence out.
imap_data=json.loads((P/'development/installer_map.json').read_text(encoding='utf-8-sig'))
for item in imap_data['items']:
    if item.get('retired') or item['section'] in ('groups','diagnostics'):
        continue
    note=item.get('note','')
    ok(len(note)>=30 and not re.search(r'GA_|0x[0-9A-Fa-f]|RVA|훅|hook',note),
       'installer description is too short or technical: %s.%s'%(item['section'],item['key']))
# 2026-12-09 (user 「이거 설치기에 0/0으로 뜨는문제 해결좀해줘 맵에디터떄도 그러더니」, 2026-12-04 맵에디터 same): the tab
# counter (Catalog.Counted) must never show n/0 on a tab that has a live switch. Same rule as the C#: a groups master counts
# unless at least one live (non-retired) child names it as group. Master = empty group (Feature.IsMaster), as in the C#.
_live=[i for i in imap_data['items'] if not i.get('retired')]
for _tab in sorted({i['tab'] for i in _live}):
    _counted=[i for i in _live if i['tab']==_tab and (i.get('group','')!='' or
              not any(c.get('group','')!='' and c['group']==i['key'] for c in _live))]
    ok(len(_counted)>0,'installer tab %s would show 0/0 (no counted live switch)'%_tab)
# local316: the Apply step writes every label/note as a comment line into 기능설정.ini, and install_local.py counts '[section]'
# in the whole file (Duplicate [combat] section). No label or note, retired ones included, may spell a section header.
ini_sections={it['section'] for it in imap_data['items']}
for item in imap_data['items']:
    text=item.get('label','')+' '+item.get('note','')
    ok(not any('['+s+']' in text for s in ini_sections),'installer text spells an INI section header: %s.%s'%(item['section'],item['key']))
ok(cs.get(('combat','district_intercept_block'))==('convenience',1,'','','게임성'),'retired district intercept key keeps its row (older ini files hold it)')
# s65 (refactor1214-34 「설치기에 스위치 생겨야함 편의성탭으로」): the limit has its own switch on the 편의성 tab, default on, no combat AI needed.
ok(cs.get(('game_flow','district_policy'))==('convenience',1,'','','편의성'),'delegated corps departure limit: own 편의성 switch, default on')
_dp=[i for i in imap_data['items'] if (i['section'],i['key'])==('game_flow','district_policy')]
ok(len(_dp)==1 and not _dp[0]['retired'],'delegated corps departure limit must be a live switch')
# s65 (refactor1214-35/36): folded into 모드 전투 지휘; the credit of the search rule moved with it.
ok(all(i['retired'] for i in imap_data['items'] if (i['section'],i['key']) in (('personnel','ai_search2'),('personnel','officer_first'))),'ai_search2 / officer_first follow groups.combat')
ok(any(i['section']=='groups' and i['key']=='combat' and '삼갤 주딱' in i['note'] for i in imap_data['items']),'search rule credit stays in the combat description')
ok(cs.get(('stratagem','building_destruction_all'))==('convenience',0,'','','게임성'),'area building destruction must be an opt-in convenience gameplay option')
# Dependent rows: the checkbox starts after the measured width of the "└ 종속" tag (any DPI), and the tag toggles it too.
ok('int tagWidth = nested ? TextRenderer.MeasureText(tag.Text, tag.Font).Width : 0;' in gui and 'nested ? Skin.S(28) + tagWidth + Skin.S(16)' in gui,'dependent tag must not overlap its checkbox')
ok('tag.Click += (s, e) => { if (Box.Enabled) Box.Checked = !Box.Checked; };' in gui,'dependent tag click toggles its checkbox')
# user 2026-12-04: [scenario_editor] enabled is its own master on the 맵에디터 tab (not under the convenience group).
ok(masters=={'combat','convenience','performance','diagnostics','ccz','modpack','enabled'},'master switches %s'%sorted(masters))
ok(cs.get(('scenario_editor','enabled'),(None,)*5)[0]=='' and cs[('scenario_editor','enabled')][4]=='맵에디터','scenario editor row: own master on the 맵에디터 tab')
for t in tabs:ok(any(v[4]==t for v in cs.values()),'empty tab %s'%t)
# User classification (2026-10-19): combat tab = AI behaviour correction only.
ok(all(g=='combat' or (s,k)==('groups','combat') for (s,k),(g,d,r,i,t) in cs.items() if t=='전투'),'non-combat item in 전투 tab')
for key,tab in (('battle_rules','편의성'),('battle_deaths','편의성'),('awards','편의성'),('recruit','편의성'),
                ('merit','게임성'),('injury','게임성'),('domestic','게임성')):
    ok(any(k==key and v[4]==tab for (s,k),v in cs.items()),'%s must be in %s'%(key,tab))
ok('1군단' in gui[gui.index('"domestic", "domestic"'):][:400] and '"domestic_direct", 0' in gui,'auto domestic must state the ruler direct-corps exclusion')
ok("-NonInteractive" in gui and '관리.ps1' in gui,'installer must delegate to guarded 관리.ps1 non-interactively')
ok('WriteAllBytes' not in gui and 'dinput8.dll' not in gui,'GUI must not write mod DLLs directly')
ok('package_files.txt' in gui and 'EndsWith(".dll"' in gui and 'StartsWith(root' in gui,'package copy limited to listed files inside the game folder')
ok('게임 폴더 변경' in gui and 'libraryfolders.vdf' in gui,'folder picker and Steam library lookup present')
exe=Path(sys.argv[1]) if len(sys.argv)>1 else None
# 사용자 결정 2026-10-30: 기능 설명뿐 아니라 출처 탭 전체 목록과 배포 차단을 검증한다.
credits=[line for line in (P/'docs/CREDITS.md').read_text(encoding='utf-8-sig').splitlines() if line.startswith('- ')]
credits_body=re.search(r'static class Credits \{.*?string\[\] Lines = \{(.*?)\};',gui,re.S)
ok(len(credits)==19 and credits_body is not None and re.findall(r'"([^"]+)"',credits_body[1])==credits,'credits tab matches all nineteen canonical lines in order')   # 2026-12-24: + 석군, 승리이. v17: + scenario editor (SAN14CE Editor, Noto Sans KR)
ok('pages["출처"] = creditsPage;' in gui and 'new[] { LibraryTab, ReportTab, "업데이트", "출처", "작업 기록" }' in gui,'credits page registered as a peer tab')
for key,source in re.findall(r'^\* `(\w+)` = (.+)$',(P/'docs/CREDITS.md').read_text(encoding='utf-8-sig'),re.M):
    ok(any('"'+key+'",' in row and '출처: '+source in row for row in gui.splitlines()),'GUI credit note: '+key)
    ok(any("Key='"+key+"';" in row and '출처: '+source in row for row in menu.splitlines()),'PS credit note: '+key)
if exe:
    data=exe.read_bytes();ok(data[:2]==b'MZ' and b'BSJB' in data,'managed PE produced')
    for line in credits:ok(line.encode('utf-16-le') in data,'EXE credits tab line: '+line)
    # Run only build_share's real credits preflight block; never execute ZIP/package writes.
    share_tree=ast.parse((P/'tools/build_share.py').read_text(encoding='utf-8-sig'))
    credit_blocks=[node for node in share_tree.body if isinstance(node,ast.If) and any(isinstance(child,ast.Name) and child.id=='gui_bytes' for child in ast.walk(node))]
    ok(len(credit_blocks)==1,'share credits-only preflight found once')
    if len(credit_blocks)==1:
        preflight=compile(ast.Module(body=credit_blocks,type_ignores=[]),'build_share.py credits preflight','exec')
        class Payload:
            def __init__(self,content):self.content=content
            def __truediv__(self,name):return self
            def read_bytes(self):return self.content
        sources=re.findall(r'^\* `(\w+)` = (.+)$',(P/'docs/CREDITS.md').read_text(encoding='utf-8-sig'),re.M)
        def run_preflight(content,without_gui=False):
            exec(preflight,{'manifest':{'gui_installer':{'file':'fixture.exe'}},'WITHOUT_GUI':without_gui,
                            'PAYLOAD':Payload(content),'credits':credits,'installer_credits':sources,
                            'json':json,'PROJECT':P})   # json/PROJECT: the catalog-key check (2026-11-19)
        run_preflight(data);ok(True,'share accepts rebuilt EXE credits')
        for line in credits:
            encoded=line.encode('utf-16-le')
            try:
                run_preflight(data.replace(encoded,b'\0'*len(encoded)))
            except RuntimeError as error:
                ok(str(error)=='Installer EXE lacks credits tab line: '+line+'; rebuild it.','share rejects missing line with rebuild guidance: '+line)
            else:ok(False,'share accepted missing credits line: '+line)
        run_preflight(b'',without_gui=True);ok(True,'share credits preflight preserves without-GUI packages')
# 2026-12-12 (local563 first try rolled back: the installer read combat.ai_tactic_rate=2 as a 0/1 switch and wrote 1; user 「모드탭
# 바로적용으로 새 모드키 만들때 지켜야하는 규칙들이 확립이 안되서 … 문서화해서 잘정리해 그리고 다른세션이 새로 만들땐 제대로 만들게」).
# Every key with a value list (Catalog.Choices) keeps its numbers through the installer: the GUI value reader names it, the
# FeatureSelect.ps1 value reader names it (else 2+ becomes 1), and a switch + list key (SwitchChoice) has a roundtrip range case.
_ch=re.search(r'Choices\s*=\s*new Dictionary.*?\n\s*\};',gui,re.S)
_choice_ids=re.findall(r'\{ "([a-z_]+\.[a-z_0-9]+)", new\[\]',_ch.group(0)) if _ch else []
ok(bool(_choice_ids),'Catalog.Choices not found in InstallerGui.cs')
_gui_rest=gui.replace(_ch.group(0),'') if _ch else gui
_ps_read=next((l for l in menu.splitlines() if 'TryParse' in l and '$taskNumber' in l and '[Math]::Max' in l),'')
_switch=set(re.findall(r'id == "([a-z_]+\.[a-z_0-9]+)"',(re.search(r'static bool SwitchChoice\(string id\)[^\n]*',gui) or re.search('','')).group(0)))
_rt=(P/'tests/installer_gui_roundtrip.ps1').read_text(encoding='utf-8-sig')
for _id in _choice_ids:
    _key=_id.split('.')[1]
    ok(('f.Id == "%s"'%_id) in _gui_rest,'%s: value list without a range in the GUI value reader (InstallerGui.cs Value: f.Id == "%s" ? Math.Max(..)) - docs/FEATURE_CHANGE_CHECKLIST.md 2-1'%(_id,_id))
    ok(("'%s'"%_key) in _ps_read,"%s: value list without a range in FeatureSelect.ps1's value reader (Key -eq '%s'): the installer would write 2+ as 1 - FEATURE_CHANGE_CHECKLIST 2-1"%(_id,_key))
    if _id in _switch:
        ok(("Id='%s'"%_id) in _rt,'%s: switch + value list without a range case in tests/installer_gui_roundtrip.ps1 - FEATURE_CHANGE_CHECKLIST 2-1'%_id)
# 사용자 2026-12-21: 설치 관리자(루트 .exe)는 게임 폴더로 복사하지 않고 실행한 자리에서만 바꾼다(회귀 고정).
ok('Folders.PackageFiles' in gui or 'public static List<string> PackageFiles' in gui,'PackageFiles present')
_pf=gui[gui.index('public static List<string> PackageFiles'):gui.index('public static int Changed')]
ok('.exe' in _pf and 'continue' in _pf,'PackageFiles skips the root installer .exe (never copied into the game folder)')
ok('gameInstaller' not in gui,'no relaunch of an installer copy in the game folder (update replaces the running installer in place)')
print(json.dumps({'status':'installer_gui_static_verified' if not fail else 'failed','checks':checks,'items':len(rows),
                  'failures':fail,'ui_verified':False},ensure_ascii=False))
sys.exit(1 if fail else 0)
