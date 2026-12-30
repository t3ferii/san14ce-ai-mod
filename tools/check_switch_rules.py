#!/usr/bin/env python
"""스위치 규칙 관문 (사용자 2026-12-22 「미래 기능 스위치 코드에 대해서 하네스로 걸러내게하는 방법 없나? 문서는 너무 약한 느낌이네」).

이름을 아는 기능만 보지 않고 소스와 등록 파일 전체를 훑는다. 그래서 아직 없는 스위치도 규칙을 어기면 걸린다. 실패하면 DLL을 만들지
못하고(tools/build_split.ps1 첫 단계) 설치하지도 못한다(features.json always, local_install.ps1).

  L1  새 설치기 키는 시작 화면 「모드」 창에서 바로 적용된다. 예외는 사용자 결정 날짜가 있어야 한다.
  D1  우리 DLL이 올라와 있는지로 판단하지 않는다(GetModuleHandle). 올라왔어도 훅이 거절됐을 수 있다.
  D2  다른 DLL과 잇는 이름(칸·combat.links)은 상대가 없을 때 하는 일(absent)과 그것을 시험하는 검사(check)를 적는다.
  D3  소스에서 다른 스위치에 묶인 키(f.A = f.B && ...)는 설치기 requires에도 그 부모가 있다.
  D4  설치기 설명이 다른 스위치를 요구하면 requires에도 있다(말로만 알리는 의존 금지).
  D5  설치 도중 DLL 전체를 멈추는 출구를 늘리지 않는다.
  D6  전투 DLL의 노드 칸은 거절됐을 때 끌 스위치(combat_place_refused)와 거절 검사(--node-*)가 있다.
  D7  새 설치 줄은 거절됐을 때 끌 스위치가 있다(off_id 또는 refused). 두 스위치가 한 줄을 쓰면 D2처럼 적는다.
  T1  픽스처(tests/*_fixture.cpp)는 어느 검사 경로에서든 실제로 돌아야 한다.

예외 목록: development/switch_rules.json. 관문 이전 항목은 아래 LEGACY·WHOLE_STOPS·COMMAND_PLACES에 이름으로 굳어 있다.
사라진 항목은 지워야 통과한다.
    python -B -X utf8 tools/check_switch_rules.py            검사(어기면 1)
    python -B -X utf8 tools/check_switch_rules.py --selftest 가짜 새 스위치로 규칙마다 잡는지 확인
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GUIDE = 'docs/NEW_FEATURE_GUIDE.md 0-1절'
OURS = r'SAN14_(?:Convenience|CombatAI|Layout|Host|CCZ|ScenarioEditor|ModPack|Multiplay)\.dll|SAN14F_\w+\.dll'
USER = re.compile(r'사용자 20\d\d-\d\d-\d\d')
# 관문 이전(2026-12-22) 항목. 이름으로 굳혔다. 새 이름을 더하지 않는다. 고친 항목은 지운다(남아 있으면 검사가 지우라고 한다).
LEGACY = {'links': 'advisor_bridge.ambush advisor_briefing.report advisor_overlay.companion advisor_overlay.table building_destruction.ticket_ready '
          'building_destruction.ticket_use collab.bootstrap combat.links:describe_army combat.links:season_mobility combat.links:trace_step '
          'diplomacy_intel.phase_link duel_grid.close duel_grid.hide duel_grid.note hire.title ic_gate.late person_list_tables.traits9 '
          'recruit_advice.frame scenery_collect_live terrain_edit.screen',
 'not_live': 'ccz.ccz_sprites ccz.sprite_fallback compat.merit_gacha diagnostics.ai_trace diagnostics.ai_trace_capture diagnostics.ai_trace_original '
             'diagnostics.ai_trace_seed diagnostics.area_index_verify diagnostics.army_mod_label diagnostics.call_trace diagnostics.ccz_draw_probe '
             'diagnostics.ccz_sprite_fault diagnostics.cost_profile diagnostics.day_stage diagnostics.enabled diagnostics.fps_120 diagnostics.frame_profile '
             'diagnostics.gpu_profile diagnostics.layout_wait diagnostics.native_panel_test diagnostics.path_count diagnostics.path_fast_verify '
             'diagnostics.present_uncap diagnostics.reuse_handle diagnostics.scenario_editor_verify diagnostics.season_probe diagnostics.terrain_diag_mode '
             'diagnostics.water_diag extensions.tooltip_collab groups.ccz groups.combat groups.convenience groups.diagnostics progress_native.profile '
             'real_estate.terrain_edit scenario_editor.enabled',
 'orphans': 'cost_profile_fixture save_codec_fixture season_bake_fixture season_dxbc_fixture terrain_render_cliff_fixture terrain_render_overlay_fixture '
            'terrain_render_r2_fixture terrain_render_r2b_fixture terrain_render_water_mask_fixture',
 'rows': 'ai_trace appear_batch area_index duel_multi '
         'face_keep face_timing fast_menu fast_save gpu_profile layout_wait name_lookup occupy_fast path_count path_fast progress_native rank_fast '
         'season_rules strategy_chain terrain_diag_log terrain_foam terrain_height_link terrain_profile_init terrain_render_early',
 'shared_rows': ''}
WHOLE_STOPS = {'split_guards_match: if(!alone)return false;': 1,
 'split_guards_match: if(!sortie_guards_match())return split_guard_refused(5,sortie_plan_sites[0],split_code_value(sortie_plan_sites[0]));': 1,
 'split_guards_match: if(ga::mcmp(image,GA_27AAC0,0,kBuildPermissionEntryBytes,5))return split_guard_refused(4,GA(GA_27AAC0),split_code_value(GA(GA_27AAC0)));': 1,
 'split_guards_match: if(ga::mcmp(image,GA_D3516,0,kCutCallBytes,5))return split_guard_refused(2,GA(GA_D3516),split_code_value(GA(GA_D3516)));': 1,
 'split_prepare: VirtualFree(r,0,MEM_RELEASE);s={};split_services_reset();return false;': 1,
 'split_prepare: if(!split_guards_match()) {split_services_reset();return false;}': 1,
 'split_prepare: if(split_fixture_fail_after==1000)return false;': 1,
 'split_prepare: if(split_install.prepared)return false;': 1,
 'split_prepare: s.relay=allocate_near(image+GA(GA_16AEF4),0x2000);if(!s.relay) {split_services_reset();return false;}': 1,
 'split_publish: if(!combat_place_refused(p.original,3)) {split_rollback();return false;}': 1,
 'split_publish: if(!ok) {split_rollback();return false;}': 1,
 'split_publish: if(!s.prepared || s.attempted) {log_event("split_publish_skipped",s.prepared?1u:0u,s.attempted?1u:0u,0);return false;}': 1,
 'split_publish: if(!split_guards_match())return false;': 1,
 'split_publish: split_core_fail(i);split_rollback();return false;': 1}   # DLL 전체를 멈추는 출구와 수
COMMAND_PLACES = {'1F380': '병참 끊기 노드: 모드 전투 지휘의 뼈대', '201C0': '출진 노드: 모드 전투 지휘의 뼈대', '61C90': '퇴각 노드: 모드 전투 지휘의 뼈대', '69AB0': '도시 노드: 모드 전투 지휘의 뼈대'}   # 거절되면 「모드 전투 지휘」 전체가 멈추는 노드
GROUPS = {'convenience', 'performance', 'scenario_editor', 'diagnostics', 'ccz', 'combat', 'on'}


def strip(text):
    """주석을 지운다(문자열 안의 // 는 우리 소스에 없다)."""
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
    return re.sub(r'//[^\n]*', '', text)


def body(text, head):
    """head로 시작하는 함수의 본문(짝이 맞는 중괄호까지). 정의가 없으면 ''."""
    for m in re.finditer(re.escape(head), text):
        i = text.find('{', m.end() - 1 if head.endswith('{') else m.end())
        semi = text.find(';', m.end())
        if i < 0 or (0 <= semi < i and not head.endswith('{')):
            continue
        depth = 0
        for j in range(i, len(text)):
            depth += (text[j] == '{') - (text[j] == '}')
            if not depth:
                return text[i:j + 1]
    return ''


def load():
    src = {}
    for p in sorted((ROOT / 'src').rglob('*')):
        if p.suffix in ('.inl', '.h', '.cpp') and p.is_file():
            src[p.relative_to(ROOT).as_posix()] = strip(p.read_text(encoding='utf-8', errors='replace'))
    read = lambda n: json.loads((ROOT / n).read_text(encoding='utf-8'))
    gen = (ROOT / 'tools/gen_installer_catalog.py').read_text(encoding='utf-8')
    live = set(re.findall(r"'([\w.]+)'", re.search(r'LIVE_KEYS = \{([^}]*)\}', gen, re.S).group(1)))
    tests = '\n'.join(p.read_text(encoding='utf-8', errors='replace') for p in sorted((ROOT / 'tests').glob('*')) if p.suffix in ('.cpp', '.inl', '.py', '.ps1'))
    routes = json.dumps(read('development/features.json')['routes']) + '\n'.join(
        p.read_text(encoding='utf-8', errors='replace') for d in ('tests', 'tools') for p in sorted((ROOT / d).glob('*')) if p.suffix in ('.ps1', '.py') and p.name != 'check_switch_rules.py')
    return {'fixtures': [p.stem for p in sorted((ROOT / 'tests').glob('*_fixture.cpp'))], 'runs': routes, 'src': src, 'items': read('development/installer_map.json')['items'], 'live': live,
            'not_live': read('development/not_live_keys.json')['keys'], 'rows': read('development/module_registry.json')['rows'],
            'tests': tests, 'features': (ROOT / 'development/features.json').read_text(encoding='utf-8'), 'policy': read('development/switch_rules.json')}


def ident(item):
    return '%s.%s' % (item['section'], item['key'])


def listed(out, code, what, found, policy, name, need):
    """found의 이름마다 legacy 목록이나 이유가 적힌 항목이 있는지, 목록에 남은 옛 이름이 없는지."""
    legacy, entries = set(LEGACY[name].split()), policy.get(name, {})
    for key in sorted(found):
        if key in legacy:
            continue
        gap = [f for f in need if not str(entries.get(key, {}).get(f, '')).strip()]
        if gap:
            out.append((code, key, '%s. development/switch_rules.json "%s"에 %s를 적으세요' % (what, name, '·'.join(gap))))
    for key in sorted((legacy | set(entries)) - set(found)):
        out.append((code, key, '이제 없는 항목입니다. LEGACY나 development/switch_rules.json "%s"에서 지우세요' % name))


def links(src):
    """이름 붙은 연결: 칸(FnCell·bridge_cell)과 combat.links의 함수. {이름: 쓰는 파일들}"""
    found = {}
    for name, text in src.items():
        for m in re.finditer(r'(?:FnCell<[^;]*?\{|bridge_cell\()"([^"]+)"', text):
            found.setdefault(m.group(1), set()).add(name)
        for m in re.finditer(r'San14CombatLinksV1::(\w+)', text):
            found.setdefault('combat.links:' + m.group(1), set()).add(name)
    return found


def check(d):
    out, src, policy = [], d['src'], d['policy']
    items = [i for i in d['items'] if not i.get('retired')]
    # L1
    legacy = set(LEGACY['not_live'].split())
    for k in sorted(legacy - {ident(i) for i in items if ident(i) not in d['live']}):
        out.append(('L1', k, '이제 예외가 아닙니다. LEGACY에서 지우세요'))
    for i in items:
        k = ident(i)
        if k in d['live']:
            continue
        if k not in d['not_live']:
            out.append(('L1', k, '시작 화면 「모드」 창에서 바로 적용되지 않습니다. LIVE_KEYS와 kLive에 넣으세요(docs/FEATURE_CHANGE_CHECKLIST.md 2-1절 3단계)'))
        elif k not in legacy and not USER.search(d['not_live'][k]):
            out.append(('L1', k, '바로 적용의 예외는 사용자 결정이어야 합니다. 이유에 「사용자 YYYY-MM-DD」와 사용자의 말을 적거나 바로 적용으로 만드세요'))
    # D1
    allow = {(a['file'], a['target']): a for a in policy['presence']}
    seen = set()
    for name, text in src.items():
        for m in re.finditer(r'GetModuleHandle(?:Ex)?[AW]?\s*\([^;"]*L?"(%s)"' % OURS, text):
            key = (name, m.group(1));seen.add(key)
            if not str(allow.get(key, {}).get('reason', '')).strip():
                out.append(('D1', '%s -> %s' % key, 'DLL이 올라와 있는지로 판단합니다. 상대가 실제로 켜졌는지 알려 주는 칸이나 Host 서비스로 물으세요(본보기: 칸 combat.owner)'))
    for key in sorted(set(allow) - seen):
        out.append(('D1', '%s -> %s' % key, '이제 없는 예외입니다. "presence"에서 지우세요'))
    # D2
    found = links(src)
    listed(out, 'D2', '다른 DLL과 잇는 이름인데 상대가 없을 때를 적지 않았습니다', found, policy, 'links', ('absent', 'check'))
    for key, e in policy.get('links', {}).items():
        if key in found and e.get('check') and e['check'] not in d['tests'] and e['check'] not in d['features']:
            out.append(('D2', key, '적어 둔 검사 「%s」가 tests/나 features.json에 없습니다' % e['check']))
    # D3, D4
    flag_key, parents = {}, {}
    core = body(src.get('src/native_core.inl', ''), 'load_mod_features_into(ModFeatures &f)')
    for m in re.finditer(r'\bf\.(\w+)\s*=([^;]*?)feature_key\(\s*config\s*,\s*L"(\w+)"\s*,\s*L"(\w+)"', core):
        flag_key[m.group(1)] = '%s.%s' % (m.group(3), m.group(4));parents[m.group(1)] = re.findall(r'\bf\.(\w+)', m.group(2))
    by_id = {ident(i): i for i in items}
    if len(flag_key) < 40:   # 찾는 모양이 바뀌면 조용히 통과하지 않는다
        out.append(('D3', 'load_mod_features', '키를 읽는 줄을 찾지 못했습니다(%d개). 검사기를 새 모양에 맞추세요' % len(flag_key)))

    def ancestors(k, seen=()):
        r = {x.strip() for x in re.split(r'[,;|&\s]+', by_id.get(k, {}).get('requires', '')) if x.strip()}
        for x in list(r):
            if x not in seen:
                r |= ancestors(x, tuple(seen) + (k,))
        return r
    for flag, ps in sorted(parents.items()):
        k = flag_key[flag]
        if k not in by_id:
            continue
        for p in ps:
            if p in GROUPS or p not in flag_key or flag_key[p] == k:
                continue
            if flag_key[p] not in ancestors(k):
                out.append(('D3', k, '소스에서 「%s」에 묶였는데 설치기 requires에 없습니다. requires를 적거나 묶음을 푸세요' % flag_key[p]))
    for i in items:
        for line in i.get('note', '').split('\n'):
            if (line.startswith('필요:') or re.search(r'」[^.」]*도 켜야', line)) and '」' in line:
                for label in re.findall(r'「([^」]+)」', line):
                    t = [x for x in items if x['label'] == label or x['label'].startswith(label + ' (')]
                    if t and ident(t[0]) not in ancestors(ident(i)):
                        out.append(('D4', ident(i), '설명이 「%s」를 요구하는데 requires에 없습니다. 의존을 없애거나 requires로 드러내세요' % label))
    # D5
    install = src.get('src/native_split_install.inl', '')
    stops = {}
    for fn in ('static bool split_guards_match() {', 'static bool split_prepare() {', 'static bool split_publish() {'):
        name = re.search(r'(\w+)\(\)', fn).group(1)
        for line in body(install, fn).split('\n'):
            for _ in re.finditer(r'\breturn\s+(?:false|split_guard_refused)\b|\breturn ok\b', line):
                key = name + ': ' + re.sub(r'\s+', ' ', line.strip());stops[key] = stops.get(key, 0) + 1
    if len({k.split(':')[0] for k in stops}) < 3:
        out.append(('D5', 'split_publish', '설치 함수 셋을 찾지 못했습니다. 검사기를 새 모양에 맞추세요'))
    for key, n in sorted(stops.items()):
        if n > WHOLE_STOPS.get(key, 0):
            out.append(('D5', key, 'DLL 전체를 멈추는 출구가 늘었습니다. 거절된 자리를 쓰는 스위치만 끄세요(split_feature_off, 본보기 split_core_refused)'))
    for key, n in sorted(WHOLE_STOPS.items()):
        if stops.get(key, 0) < n:
            out.append(('D5', key, '이제 없는 출구입니다. WHOLE_STOPS에서 지우세요'))
    # D6
    ptr = src.get('src/module_pointers.inl', '')
    m = re.search(r'split_pointers\[\]=\{\s*#ifdef SPLIT_COMBAT(.*?)#else', ptr, re.S)
    refused = body(install, 'static bool combat_place_refused(')
    command = COMMAND_PLACES
    if not m or not refused:
        out.append(('D6', 'split_pointers', '전투 DLL의 칸 표나 combat_place_refused를 찾지 못했습니다. 검사기를 새 모양에 맞추세요'))
    nodes = set()
    for slot, original in re.findall(r'\{GA\(GA_(\w+)\),GA\(GA_(\w+)\)', m.group(1) if m else ''):
        nodes.add(original)
        if original in command:
            continue
        if 'GA_%s)' % original not in refused:
            out.append(('D6', original, '전투 DLL 노드 칸에 거절됐을 때 끌 스위치가 없습니다. combat_place_refused에 넣으세요'))
        if not re.search(r'"--node-[\w-]+",0x%s,0x%s,' % (slot, original), d['tests']):
            out.append(('D6', original, '거절 검사가 없습니다. tests/split_module_fixture.cpp nodes[]와 features.json r_node-*에 넣으세요'))
    for case in re.findall(r'\{"(--node-[\w-]+)",', d['tests']):
        for x in (case, case + '-g'):
            if '"%s"' % x not in d['features']:
                out.append(('D6', x, '검사 경우가 features.json split-module 경로에 없습니다'))
    for key in sorted(set(command) - nodes):
        out.append(('D6', key, '이제 없는 칸입니다. COMMAND_PLACES에서 지우세요'))
    # D7
    listed(out, 'D7', '설치 줄이 거절됐을 때 끌 스위치가 없습니다(off_id·refused가 모두 비었음)',
           {r['name'] for r in d['rows'] if not r['off_id'] and not r['refused']}, policy, 'rows', ('reason',))
    listed(out, 'D7', '두 스위치가 한 설치 줄을 씁니다', {r['name'] for r in d['rows'] if len(set(re.findall(r'mod_features\.(\w+)', r['wanted']))) > 1},
           policy, 'shared_rows', ('refused', 'check'))
    listed(out, 'T1', '이 픽스처를 돌리는 검사 경로가 없습니다(features.json routes). 등록하거나 돌리지 않는 이유가 필요합니다',
           {x for x in d['fixtures'] if x not in d['runs']}, policy, 'orphans', ('reason',))
    return out


def selftest():
    import copy
    base = load()
    assert not check(base), '먼저 지금 소스가 통과해야 합니다'

    def case(code, change):
        d = copy.deepcopy(base);change(d);got = [x for x in check(d) if x[0] == code]
        assert got, '%s: 가짜 위반을 잡지 못했습니다' % code
    new = {'section': 'game_flow', 'key': 'future_switch', 'requires': '', 'label': '미래 기능', 'note': '', 'retired': False}

    def add(d, **kw):
        d['items'].append(dict(new, **kw))
    case('L1', lambda d: add(d))
    case('L1', lambda d: (add(d), d['not_live'].update({'game_flow.future_switch': '어려워서'})))
    case('D1', lambda d: d['src'].update({'src/native_future.inl': 'bool on() {return GetModuleHandleW(L"SAN14_CombatAI.dll")!=nullptr;}'}))
    case('D1', lambda d: d['src'].update({'src/native_future.inl': 'bool on() {return GetModuleHandleW(L"SAN14F_future.dll")!=nullptr;}'}))
    case('D2', lambda d: d['src'].update({'src/native_future.inl': 'inline services::FnCell<int *> x{"future.cell"};'}))
    case('D2', lambda d: d['src'].update({'src/native_future.inl': 'auto l=host_links::combat_fn(&San14CombatLinksV1::future);'}))
    case('D2', lambda d: d['policy']['links'].update({'combat.owner': {'absent': 'x', 'check': '--no-such-case'}}))
    key = 'f.future_switch = f.advisor_briefing && feature_key(config, L"game_flow", L"future_switch", false);'

    def core(d):
        t = d['src']['src/native_core.inl'];i = t.index('feature_key(config', t.index('load_mod_features_into(ModFeatures &f)'));i = t.index('\n', i)
        d['src']['src/native_core.inl'] = t[:i + 1] + key + t[i + 1:]
    case('D3', lambda d: (add(d), core(d)))
    case('D4', lambda d: add(d, note='필요: 「모드 전투 지휘」(전투 탭)'))

    def stop(d):
        t = d['src']['src/native_split_install.inl'];h = 'static bool split_publish() {';i = t.rindex(h) + len(h)
        d['src']['src/native_split_install.inl'] = t[:i] + '\nif(!future())return false;\n' + t[i:]
    case('D5', stop)

    def node(d):
        n = 'src/module_pointers.inl'
        d['src'][n] = re.sub(r'(split_pointers\[\]=\{\s*#ifdef SPLIT_COMBAT)', r'\1\n{GA(GA_1111111),GA(GA_22222),nullptr},', d['src'][n])
    case('D6', node)
    case('D3', lambda d: d['src'].update({'src/native_core.inl': ''}))
    case('D5', lambda d: d['src'].update({'src/native_split_install.inl': ''}))
    case('L1', lambda d: (add(d), d['not_live'].update({'game_flow.future_switch': '어려워서'}), d['policy'].update({'legacy': {'not_live': ['game_flow.future_switch']}})))
    case('D5', lambda d: (stop(d), d['policy'].update({'whole_stops': {'split_publish: if(!future())return false;': 1}})))
    case('D7', lambda d: d['rows'].append({'name': 'future', 'off_id': 0, 'refused': '', 'wanted': 'mod_features.future'}))
    case('D7', lambda d: d['rows'].append({'name': 'future', 'off_id': 9, 'refused': '', 'wanted': 'mod_features.future || mod_features.recruit'}))
    case('T1', lambda d: d['fixtures'].append('future_fixture'))
    print('check_switch_rules selftest passed: 18 fake violations caught')


def main():
    if '--selftest' in sys.argv:
        return selftest()
    found = check(load())
    for code, key, text in found:
        print('%s %s: %s' % (code, key, text))
    if found:
        print('check_switch_rules FAILED: %d건. 고치는 순서: %s' % (len(found), GUIDE))
        return 1
    print('check_switch_rules passed')


if __name__ == '__main__':
    sys.exit(main() or 0)
