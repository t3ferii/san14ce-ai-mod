import sys as _s, os as _o; _s.path.insert(0, _o.path.dirname(_o.path.abspath(__file__))); import ga_expand  # user 2026-11-05 patch resilience: sources spell addresses as GA(GA_x)
"""Static feature switch audit: menu catalog, native config reads, and gates."""
from pathlib import Path
import re, sys, json
P=Path(__file__).resolve().parents[1]
menu=(P/'distribution/FeatureSelect.ps1').read_text(encoding='utf-8-sig')
src=P/'src'
sources={q.name:q.read_text(encoding='utf-8',errors='replace') for q in src.iterdir() if q.is_file() and q.suffix.lower() in {'.cpp','.h','.inl'}}
split=sources['native_split_install.inl']
checks=0; failures=[]
def ok(condition,message):
    global checks
    checks+=1
    if not condition: failures.append(message)
# Parse catalog lines, excluding Retired=$true menu entries.
menu_keys=set(); retired=set(); item_count=0
for line in menu.splitlines():
    if not line.strip().startswith('@{Group='): continue
    sec=re.search(r"Section\s*=\s*'([^']+)'",line)
    key=re.search(r"Key\s*=\s*'([^']+)'",line)
    if not sec or not key: continue
    item_count+=1; pair=(sec.group(1),key.group(1))
    if re.search(r'Retired\s*=\s*\$true',line): retired.add(pair)
    else: menu_keys.add(pair)
# DLL switch reads across every native source translation unit/include.
dll_keys=set(); retired_reads=set(); feature_keys=set()
feature_pattern=r'feature_key\s*\(\s*config\s*,\s*L"([^"]+)"\s*,\s*L"([^"]+)"'
patterns=[feature_pattern,
          r'GetPrivateProfileIntW\s*\(\s*L"([^"]+)"\s*,\s*L"([^"]+)"',
          r'mod_setting\s*\(\s*L"([^"]+)"\s*,\s*L"([^"]+)"']
for name,text in sources.items():
    for pattern in patterns:
        dll_keys.update((a,b) for a,b in re.findall(pattern,text))
    feature_keys.update((a,b) for a,b in re.findall(feature_pattern,text))
    dll_keys.update(('groups',k) for k in re.findall(r'group_enabled\s*\(\s*L"([^"]+)"\s*\)',text))
    # compat1211-25: [groups] masters pinned to their start value after settings_live::begin (native_core.inl group_value)
    dll_keys.update(('groups',k) for k in re.findall(r'group_value\s*\(\s*\w+\s*,\s*L"([^"]+)"',text))
    # compat1210: Layout reads [compat] <key> for each compat_choices row ({"owner",L"key",L"our_section",L"our_key",L"path",...}).
    if 'GetPrivateProfileIntW(L"compat",c.key,c.peer_first?0:1,config)' in text:   # compat1212-18 peer_first rows
        # compat1210g: a fixed row (last field true, user 「우리껄로해」) reads no [compat] key
        dll_keys.update(('compat',k) for k,rest in re.findall(r'\{"\w+",L"(\w+)",L"\w+",L"\w+",L"[^"]+",(?:L"\w+"|nullptr),(?:L"\w+"|nullptr),(.*?)\},',text,re.S) if not rest.rstrip().endswith('true') or rest.replace(' ','').replace('\n','').replace('\r','').endswith('false,true'))
        # compat1212-22: Layout reads the [compat] key only for the kept row(s) (const bool kept=!strcmp(c.owner,"merit_gacha"))
        kept=re.findall(r'const bool kept=!strcmp\(c\.owner,"(\w+)"\)',text)
        if kept:dll_keys-={('compat',k) for (sec,k) in list(dll_keys) if sec=='compat' and k not in kept}
menu_raw=re.search(r'RawSettings\s*=\s*\{([^}]+)\}',(P/'installer/InstallerGui.cs').read_text(encoding='utf-8'))
raw={tuple(s.split('.',1)) for s in re.findall(r'"([\w]+\.[\w]+)"',menu_raw.group(1) if menu_raw else '')}
dll_keys-=raw
dll_keys-={('Ijok','Enable'),('Ijok','AiAttackTribes')}  # compat1210g-19: 이민족 모드's own San14ModSettings.ini [Ijok] (compat_ijok.h ini_mode), not 기능설정.ini
dll_keys-={('Features','Patch27Features')}  # compat1210h: 통합패치 25번's own SAN14Mods\Patch27\Options.ini (Layout migrate_battle_deaths), not 기능설정.ini
dll_keys.discard(('Mod','Enabled'))  # Layout reads other R1 modules' own ini ([Mod] Enabled in SAN14Mods\modules\*.ini), not 기능설정.ini (native_layout_core.inl)
ok(menu_keys==dll_keys,'menu/DLL key sets differ: menu-only=%s DLL-only=%s'%(sorted(menu_keys-dll_keys),sorted(dll_keys-menu_keys)))
for pair in retired:
    found=pair in dll_keys
    ok(not found,'retired menu key is still read by native code: %s.%s'%pair)
# Keep the prior switch-gates-code audit for each config read (group masters are loader routing).
all_native='\n'.join(sources.values())
for section,key in sorted(feature_keys):
    if section=='groups': continue
    # [ccz] bands -> mod_features.ccz_bands (local217); s65: the new key drives the old departure-limit field
    escaped=re.escape({('ccz','bands'):'ccz_bands',('game_flow','district_policy'):'district_intercept_block'}.get((section,key),key))
    use=re.search(r'mod_features\.'+escaped+r'\b|\bf\.'+escaped+r'\b',all_native)
    ok(bool(use),'switch gates nothing: %s.%s'%(section,key))
ok('split_core_enabled' in split and 'split_pointer_enabled' in split,'publish gates present')
# User decision 2026-11-03: retired CCZ switches stay OFF; sprites own their paired behavior.
from hub_text import hub_text   # 2026-11-16 multi-unit refactor: hub = native_core.inl + native_patch_core.inl + native_adapter.cpp
adapter=hub_text(P)
# 2026-12-07: the rate lives in [domestic] population (0 off, 1..3 = x4/x3/x2); population_rate retired
ok('const unsigned population_choice = (std::min)(3u, GetPrivateProfileIntW(L"domestic", L"population", 1, config));' in adapter and
   'f.population_rate = population_choice ? 5u - population_choice : 4u;' in adapter and
   'mod_features.population_rate<=1)return original_population_growth(city);' in sources['native_population.inl'] and   # local315 O06: 1x returns before sampling
   '(std::min)(60000u,s.before+mod_features.population_rate*(now-s.before))' in sources['native_population.inl'],
   'population choice 0..3 (x4/x3/x2), 1x uses original growth, and growth keeps the 60000 cap')
# User decision 2026-11-05 (local6): merit stage 1/2 troops are chosen 1500/2000/2500/3000 (default 3000), stage 3 friendship is a switch (default on).
merit_src=sources['native_merit.inl']
# 2026-12-07 (user 「논공에 군주친애 군주가족은 퇴역하자」): merit_friendship / merit_bond16 retired, always off, keys not read.
ok('f.merit_friendship = false;' in adapter and 'L"merit_friendship"' not in adapter and
   'const unsigned merit_choice = (std::min)(4u, GetPrivateProfileIntW(L"personnel", L"merit", 1, config));' in adapter and
   'f.merit_troops_level = merit_choice ? 5u - merit_choice : 4u;' in adapter and
   'merit_troops_choices[]={1500,2000,2500,3000}' in merit_src and 'merit_troops_choices[(mod_features.merit_troops_level-1)&3]' in merit_src and
   merit_src.count('mod_features.merit_friendship')>=7 and 'merit_friendship && now.force==old.force' in merit_src,
   'merit choice 0..4 in [personnel] merit (1 = 3000 default); merit_friendship retired (off) and its gates stay in native_merit.inl')
ok('const bool ccz = group_value(group_pin_ccz, L"ccz", config) != 0;' in adapter and
   'f.ccz_sprites = on && ccz && feature_key(config, L"ccz", L"ccz_sprites", false);' in adapter and
   'f.ccz_hide_model = f.ccz_sprites;' in adapter and 'f.ccz_depth = f.ccz_sprites;' in adapter and
   'f.ccz_far_keep = false;' in adapter and
   'f.ccz_block = on && ccz && feature_key(config, L"ccz", L"ccz_block", false);' in adapter and
   'f.ccz_critical = on && ccz && feature_key(config, L"ccz", L"ccz_critical", false);' in adapter,
   'ccz_sprites enables hide/depth, far_keep stays OFF, and groups.ccz gates all three active features')
ok('if(mod_features.distance)install_progress_native();' in adapter or
   '{"progress_native",0,[]{return mod_features.distance;}' in sources.get('module_table_convenience.inl', ''),
   'distance=0 prevents progress_native installation')
# User decision 2026-12-09 (「스위치 다 퇴역시키고 렉제거 하나로 합치고 싶어」, 「성7칸도 렉제거에 넣는게 맞아」): [groups] performance
# (설치기 「게임 렉 제거」) alone switches every acceleration; no child key is read. Locked so a later change cannot split it again.
perf_children=('fast_menu','area_index','path_fast','path_alt','sort_cache','path_city_ring','appear_batch','rank_fast',
               'face_keep','face_prefetch','distance','name_lookup','layout_keep','fast_save')
ok('f.performance = GetPrivateProfileIntW(L"groups", L"performance", 1, config) != 0;' in adapter and
   'const bool on = f.convenience, fast = f.performance;' in adapter and
   all(re.search(r'\bf\.'+k+r' = fast;',adapter) for k in perf_children) and
   not re.search(r'L"performance"\s*,\s*L"\w+"',adapter) and 'L"fast_save"' not in adapter and
   'progress_native_geometry=mod_features.distance;' in sources['native_progress.inl'] and
   'L"geometry"' not in sources['native_progress.inl'],
   '게임 렉 제거: every acceleration (incl. 성 7칸, fast_save) follows [groups] performance only; child keys are not read')
print(json.dumps({'status':'feature_switches_static_verified' if not failures else 'failed','checks':checks,'menu_items':len(menu_keys),'retired_items':len(retired),'native_keys':len(dll_keys),'failures':failures,'gameplay_verified':False},ensure_ascii=False))
sys.exit(1 if failures else 0)
