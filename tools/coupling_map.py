#!/usr/bin/env python
"""Code coupling map for the code-based package boundary (docs/PACKAGE_RULES.md section 4, refactor stage 4.7).

Stage 4.7 draws the package boundary from how the code actually touches, not from human feature groups. This tool gathers,
per feature module, everything that ties it to another module or DLL and writes one table:

  symbol / include / flag   module -> module edges of tools/feature_deps.py (build/development/feature_deps/edges.json);
                            edges into hub modules (core, address-table, game-view, layout, host ...) are backend use, not
                            coupling between features
  site                      original sites (hook_map key) hooked by two or more feature modules; `vt` slots shared this way
                            are hard (the modules cannot be switched apart today)
  after                     module_registry.json rows ordered after a row of another feature module
  service                   core_services subscriptions (they go through Host extension points once moved)
  whitelist                 Layout registry rows that need the external-mod whitelist (the entry stays in a backend DLL)
  dll link                  every place src/ names one of our DLLs (L"SAN14_*.dll"), classified as
                              call      the same function also looks up a function there (GetProcAddress):
                                        the target of stage 4.7 (replace with a Host service)
                              load      LoadLibrary* (loader and Host only)
                              identify  GetModuleHandle* without a function lookup (is it loaded, is it ours)
                              name      the name only (lists of names, logs)
                              host      any use inside the loader or Host (they load DLLs on purpose)
                              self      a DLL naming itself (its own module handle)
                            names of DLLs that are not ours (other mods, old install names) are listed apart

Groups: modules joined by a hard tie (shared vt slot, same site with two replacements) form one group; they need one package
folder or a backend hook first. Symbol ties between feature modules are listed with counts so a person can decide to merge,
move the shared part to a backend, or put it behind a contract.

    python -B -X utf8 tools/coupling_map.py [--edges build/development/feature_deps/edges.json]
                                            [--hook-map build/development/hook_map.json] [--json OUT] [--md OUT]
    python -B -X utf8 tools/coupling_map.py selftest
    python -B -X utf8 tools/coupling_map.py check      (the direct-link rule, docs/PACKAGE_RULES.md 4.4: a gate)

check (refactor stage 4.7, 2026-12-14): every place where one of our DLLs looks up a function of another of our DLLs by name (class
`call`, ours) must be listed in development/direct_links.json with a reason, and every listed entry must still match such a place, so
the list can only shrink. A new lookup fails: offer the function as a Host service (src/service_contracts.h) instead. Only needs
development/features.json and src/; exit 1 on a finding.
Run tools/feature_deps.py scan and tools/hook_map.py --no-exe first. Writes only below build/development/. Standard library
only. map: exit 0 unless an input is missing (it is a map, not a gate); check: exit 1 on a finding; selftest: exit 1 on a failure.
"""
import argparse
import collections
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_package_boundary as cpb  # noqa: E402  (owner names -> module, whitelist rows)

FEATURES = os.path.join(ROOT, 'development', 'features.json')
REGISTRY = os.path.join(ROOT, 'development', 'module_registry.json')
TABLE = os.path.join(ROOT, 'development', 'package_boundary.json')
EDGES = os.path.join(ROOT, 'build', 'development', 'feature_deps', 'edges.json')
HOOK_MAP = os.path.join(ROOT, 'build', 'development', 'hook_map.json')
OUT_JSON = os.path.join(ROOT, 'build', 'development', 'coupling_map.json')
OUT_MD = os.path.join(ROOT, 'build', 'development', 'coupling_map.md')
DIRECT_LINKS = os.path.join(ROOT, 'development', 'direct_links.json')

FEATURE_DLLS = ('convenience', 'combat', 'ccz', 'editor')
OUR_DLLS = {'SAN14_Convenience.dll', 'SAN14_CombatAI.dll', 'SAN14_Layout.dll', 'SAN14_Host.dll', 'SAN14_CCZ.dll',
            'SAN14_ScenarioEditor.dll', 'dinput8.dll'}
DLL_NAME = re.compile(r'L?"(SAN14[F]?_[A-Za-z0-9_]+\.dll)"', re.I)
CALL_WORDS = ('GetProcAddress',)
LOAD_WORDS = ('LoadLibraryW', 'LoadLibraryExW', 'LoadLibraryA', 'LoadLibrary(')
IDENT_WORDS = ('GetModuleHandleW', 'GetModuleHandleExW', 'GetModuleHandleA')
LOADER_HOST = ('dll-split', 'host')   # loader (dinput8) and Host modules: loading and bridging is their job


def load(path):
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def feature_modules(features):
    """Feature modules: active code in a DLL that features live in (hubs and tools excluded)."""
    out = {}
    for m, v in features['modules'].items():
        if v.get('hub') or v.get('status') not in ('active',) or v.get('dll') not in FEATURE_DLLS:
            continue
        out[m] = v
    return out


def is_our(dll):
    return dll in OUR_DLLS or dll.upper().startswith('SAN14F_')


def function_span(lines, i):
    """Line range of the top-level function around line i: back to the last column-0 line with '(', on to the column-0 '}'."""
    a = i
    while a > 0:
        s = lines[a]
        if s and not s[0].isspace() and '(' in s and not s.startswith(('#', '//', '/*', '}')):
            break
        if s.startswith('}') and a != i:
            a += 1
            break
        a -= 1
    z = i
    while z < len(lines) - 1 and not lines[z].startswith('}'):
        z += 1
    return a, z


def classify_link(region):
    if any(w in region for w in CALL_WORDS):
        return 'call'
    if any(w in region for w in LOAD_WORDS):
        return 'load'
    if any(w in region for w in IDENT_WORDS):
        return 'identify'
    return 'name'


def scan_dll_links(root, file_module, module_dll):
    """Every L"SAN14_*.dll" in src/: (file, line, module, from DLL, target, class)."""
    out = []
    src = os.path.join(root, 'src')
    for dp, _, fs in os.walk(src):
        for fn in sorted(fs):
            if not fn.endswith(('.inl', '.h', '.cpp', '.c', '.hpp')):
                continue
            p = os.path.join(dp, fn)
            rel = os.path.relpath(p, root).replace(os.sep, '/')
            with open(p, encoding='utf-8', errors='replace') as f:
                lines = f.read().split('\n')
            for i, line in enumerate(lines):
                code = line.split('//', 1)[0]
                for m in DLL_NAME.finditer(code):
                    target = m.group(1)
                    mod = file_module.get(rel)
                    a, z = function_span(lines, i)
                    cls = classify_link('\n'.join(lines[a:z + 1]))
                    if mod in LOADER_HOST:
                        cls = 'host'
                    elif module_dll.get(mod) == target:
                        cls = 'self'
                    out.append({'file': rel, 'line': i + 1, 'module': mod, 'from': module_dll.get(mod),
                                'target': target, 'ours': is_our(target), 'class': cls})
    return out


def union_groups(nodes, pairs):
    parent = {n: n for n in nodes}

    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    for a, b in pairs:
        if a in parent and b in parent:
            parent[find(a)] = find(b)
    groups = collections.defaultdict(list)
    for n in nodes:
        groups[find(n)].append(n)
    return sorted((sorted(g) for g in groups.values() if len(g) > 1), key=lambda g: (-len(g), g))


def build(features, registry, table, edges, hook_map, whitelist_rows, dll_links):
    feats = feature_modules(features)
    model = cpb.Model(table, features, registry, hook_map or {'sites': []}, whitelist_rows)
    rows = {m: {'module': m, 'dll': v.get('dll'), 'src_files': sum(1 for f in v.get('owns', []) if f.startswith('src/')),
                'sites': 0, 'shared_sites': collections.Counter(), 'hard_with': set(), 'uses': {}, 'used_by': {},
                'after': set(), 'services': 0, 'whitelist': 0, 'dll_calls': 0, 'depends': [d for d in v.get('depends', [])
                                                                                          if d in feats]}
            for m, v in feats.items()}
    # symbol / include / flag edges between feature modules
    for e in edges.get('edges', []):
        a, b = e['from'], e['to']
        if a in rows and b in rows and a != b:
            n = sum(v[0] if isinstance(v, list) else 1 for v in e.get('symbols', {}).values())
            rows[a]['uses'][b] = {'kinds': sorted(set(e.get('kinds', [])) - {'hook'}), 'refs': n}
            rows[b]['used_by'][a] = n
    # hook sites
    by_key = collections.defaultdict(list)
    for s in (hook_map or {}).get('sites', []):
        m = model.site_module(s)
        if m in rows:
            rows[m]['sites'] += 1
            by_key[s.get('key')].append((m, s))
    hard = []
    for key, lst in by_key.items():
        mods = sorted({m for m, _ in lst})
        if len(mods) < 2:
            continue
        kinds = {s.get('kind') for _, s in lst}
        is_hard = 'vt' in kinds or len({s.get('src') for _, s in lst}) > 1 and kinds & {'jump', 'call', 'bytes', 'span', 'block'}
        for a in mods:
            for b in mods:
                if a != b:
                    rows[a]['shared_sites'][b] += 1
                    if is_hard:
                        rows[a]['hard_with'].add(b)
        if is_hard:
            for b in mods[1:]:
                hard.append((mods[0], b))
    # registry after / subscriptions
    row_module = {r['name']: r['module'] for r in registry.get('rows', [])}
    for r in registry.get('rows', []):
        if r['module'] in rows:
            for x in r.get('after', []):
                om = row_module.get(x) or model.owner(x)
                if om in rows and om != r['module']:
                    rows[r['module']]['after'].add(om)
    for s in registry.get('subscriptions', []):
        m = model.owner(s.get('owner', ''))
        if m in rows:
            rows[m]['services'] += 1
    for owner, _ in whitelist_rows:
        m = model.owner(owner)
        if m in rows:
            rows[m]['whitelist'] += 1
    for l in dll_links:
        if l['class'] == 'call' and l['ours'] and l['module'] in rows:
            rows[l['module']]['dll_calls'] += 1
    # summary per module
    out_rows = []
    for m in sorted(rows):
        r = rows[m]
        ties = set(r['uses']) | set(r['used_by']) | set(r['shared_sites']) | r['after'] | set(r['depends'])
        level = 'hard' if r['hard_with'] else ('tied' if ties else 'free')
        out_rows.append({'module': m, 'dll': r['dll'], 'src_files': r['src_files'], 'sites': r['sites'],
                         'level': level, 'ties': len(ties), 'hard_with': sorted(r['hard_with']),
                         'uses': r['uses'], 'used_by': r['used_by'], 'shared_sites': dict(r['shared_sites']),
                         'after': sorted(r['after']), 'depends': r['depends'], 'services': r['services'],
                         'whitelist': r['whitelist'], 'dll_calls': r['dll_calls']})
    link_summary = collections.Counter((l['class'], l['ours']) for l in dll_links)
    return {'schema': 1, 'modules': out_rows, 'hard_groups': union_groups(list(rows), hard),
            'dll_links': dll_links,
            'dll_link_counts': {'%s/%s' % (c, 'ours' if o else 'other'): n for (c, o), n in sorted(link_summary.items())},
            'hook_map': bool(hook_map)}


def markdown(res):
    L = ['# 결합 지도 (tools/coupling_map.py, 4.7단계)', '']
    mods = res['modules']
    lv = collections.Counter(r['level'] for r in mods)
    L.append('기능 모듈 %d개: 따로 떼기 쉬움(free) %d, 다른 기능과 이어짐(tied) %d, 같은 자리를 나눠 써 지금은 함께 묶임(hard) %d.'
             % (len(mods), lv['free'], lv['tied'], lv['hard']))
    if not res['hook_map']:
        L.append('hook_map.json 없음: 자리(site) 정보는 빠짐.')
    L += ['', '## DLL 사이 직접 연결', '', '| 종류 | 우리 DLL | 다른 DLL |', '|---|---|---|']
    c = res['dll_link_counts']
    for k in ('call', 'identify', 'name', 'load', 'host', 'self'):
        L.append('| %s | %d | %d |' % (k, c.get(k + '/ours', 0), c.get(k + '/other', 0)))
    calls = [l for l in res['dll_links'] if l['class'] == 'call' and l['ours']]
    if calls:
        L += ['', '바꿀 대상(우리 DLL 함수를 이름으로 찾아 부름):', '', '| 파일 | 모듈 | 부르는 쪽 | 대상 |', '|---|---|---|---|']
        for l in calls:
            L.append('| %s:%d | %s | %s | %s |' % (l['file'], l['line'], l['module'] or '-', l['from'] or '-', l['target']))
    L += ['', '## 함께 묶일 수밖에 없는 묶음(hard)', '']
    for g in res['hard_groups']:
        L.append('- ' + ', '.join(g))
    if not res['hard_groups']:
        L.append('- 없음')
    L += ['', '## 모듈별', '',
          '| 모듈 | DLL | 수준 | src | 훅 | 쓰는 기능(참조 수) | 쓰이는 곳 | 같은 자리 | after | 서비스 | 화이트리스트 | DLL 호출 |',
          '|---|---|---|---|---|---|---|---|---|---|---|---|']
    order = {'free': 0, 'tied': 1, 'hard': 2}
    for r in sorted(mods, key=lambda r: (order[r['level']], r['ties'], r['module'])):
        uses = ', '.join('%s(%d)' % (k, v['refs']) for k, v in sorted(r['uses'].items(), key=lambda kv: -kv[1]['refs']))
        used = ', '.join(sorted(r['used_by']))
        shared = ', '.join('%s(%d)' % kv for kv in sorted(r['shared_sites'].items()))
        L.append('| %s | %s | %s | %d | %d | %s | %s | %s | %s | %d | %d | %d |' % (
            r['module'], r['dll'], r['level'], r['src_files'], r['sites'], uses or '-', used or '-', shared or '-',
            ', '.join(r['after']) or '-', r['services'], r['whitelist'], r['dll_calls']))
    return '\n'.join(L) + '\n'


def file_modules(features):
    file_module, module_dll = {}, {}
    for m, v in features['modules'].items():
        module_dll[m] = cpb.FIXED.get(v.get('dll'))
        if v.get('status') in ('alias', 'aggregate'):
            continue
        for fn in v.get('owns', []):
            file_module.setdefault(fn, m)
    return file_module, module_dll


def check_links(links, allow):
    """The direct-link rule: (code, key, text) findings. allow = development/direct_links.json 'allow' rows (file, target, reason)."""
    out, listed = [], {}
    for row in allow:
        key = (row.get('file'), row.get('target'))
        if not row.get('file') or not row.get('target'):
            out.append(('D0', '%s->%s' % key, 'entry needs file and target'))
            continue
        if not str(row.get('reason', '')).strip():
            out.append(('D0', '%s->%s' % key, 'entry needs a reason'))
        if key in listed:
            out.append(('D0', '%s->%s' % key, 'listed twice'))
        listed[key] = 0
    for l in links:
        if l['class'] != 'call' or not l['ours']:
            continue
        key = (l['file'], l['target'])
        if key in listed:
            listed[key] += 1
        else:
            out.append(('D1', '%s:%d->%s' % (l['file'], l['line'], l['target']),
                        '%s (%s) looks up a function of %s by name: offer it as a Host service (src/service_contracts.h)'
                        % (l['module'], l['from'], l['target'])))
    for key, n in listed.items():
        if not n:
            out.append(('D2', '%s->%s' % key, 'no such lookup any more: remove the entry (the list only shrinks)'))
    return sorted(out)


def check(path=DIRECT_LINKS):
    features = load(FEATURES)
    file_module, module_dll = file_modules(features)
    links = scan_dll_links(ROOT, file_module, module_dll)
    allow = load(path).get('allow', []) if os.path.exists(path) else []
    found = check_links(links, allow)
    for code, key, text in found:
        print('%s %s: %s' % (code, key, text))
    calls = sum(1 for l in links if l['class'] == 'call' and l['ours'])
    if found:
        print('coupling_map check FAILED: %d finding(s) (%d lookups by name between our DLLs, %d listed)' % (len(found), calls, len(allow)))
        return 1
    print('coupling_map check passed: %d lookup(s) by name between our DLLs, all listed with a reason' % calls)
    return 0


def run(args):
    for p in (args.edges,):
        if not os.path.exists(p):
            print('coupling_map: %s missing (run tools/feature_deps.py scan first)' % os.path.relpath(p, ROOT))
            return 2
    features, registry, table = load(FEATURES), load(REGISTRY), load(TABLE)
    hook_map = load(args.hook_map) if os.path.exists(args.hook_map) else None
    with open(cpb.LAYOUT_REGISTRY, encoding='utf-8') as f:
        wl = cpb.layout_whitelist_rows(f.read())
    file_module, module_dll = file_modules(features)
    links = scan_dll_links(ROOT, file_module, module_dll)
    res = build(features, registry, table, load(args.edges), hook_map, wl, links)
    os.makedirs(os.path.dirname(args.json), exist_ok=True)
    with open(args.json, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(res, f, ensure_ascii=False, indent=1)
    with open(args.md, 'w', encoding='utf-8', newline='\n') as f:
        f.write(markdown(res))
    lv = collections.Counter(r['level'] for r in res['modules'])
    print('coupling_map: %d feature modules (free %d, tied %d, hard %d), hard groups %d, dll links %s -> %s'
          % (len(res['modules']), lv['free'], lv['tied'], lv['hard'], len(res['hard_groups']),
             json.dumps(res['dll_link_counts']), os.path.relpath(args.md, ROOT)))
    return 0


def selftest():
    fails = []

    def ok(cond, what):
        if not cond:
            fails.append(what)
    lines = ['static int f(int a) {', '    HMODULE m=GetModuleHandleW(L"SAN14_CombatAI.dll");', '    return 0;', '}',
             'static void g() {', '    auto p=GetProcAddress(GetModuleHandleW(L"SAN14_CombatAI.dll"),"X");', '}',
             'static const wchar_t *names[]={L"SAN14_CCZ.dll"};']
    a, z = function_span(lines, 1)
    ok((a, z) == (0, 3), 'span of f %r' % ((a, z),))
    ok(classify_link('\n'.join(lines[a:z + 1])) == 'identify', 'identify')
    a, z = function_span(lines, 5)
    ok(classify_link('\n'.join(lines[a:z + 1])) == 'call', 'call')
    ok(classify_link('L"SAN14_CCZ.dll"') == 'name', 'name')
    ok(classify_link('LoadLibraryW(L"SAN14_Host.dll")') == 'load', 'load')
    ok(is_our('SAN14_CombatAI.dll') and is_our('SAN14F_quick.dll') and not is_our('SAN14_FogTrial.dll'), 'ours')
    ok(union_groups(['a', 'b', 'c', 'd'], [('a', 'b'), ('b', 'c')]) == [['a', 'b', 'c']], 'groups')
    import tempfile
    with tempfile.TemporaryDirectory() as td:
        os.makedirs(os.path.join(td, 'src'))
        for fn, body in (('w.inl', 'static void g() {\n    auto p=GetProcAddress(GetModuleHandleW(L"SAN14_CombatAI.dll"),"X");\n}\n'),
                         ('host.cpp', 'static void h() {\n    LoadLibraryW(L"SAN14_Layout.dll");\n}\n'),
                         ('c.inl', 'static bool me() {return GetModuleHandleW(L"SAN14_CombatAI.dll")!=nullptr;}\n')):
            with open(os.path.join(td, 'src', fn), 'w', encoding='utf-8') as f:
                f.write(body)
        got = {(l['file'], l['class']) for l in scan_dll_links(
            td, {'src/w.inl': 'w', 'src/host.cpp': 'host', 'src/c.inl': 'z'},
            {'w': 'SAN14_Convenience.dll', 'host': 'SAN14_Host.dll', 'z': 'SAN14_CombatAI.dll'})}
        ok(got == {('src/w.inl', 'call'), ('src/host.cpp', 'host'), ('src/c.inl', 'self')}, 'scan classes %r' % sorted(got))
    features = {'modules': {
        'x': {'dll': 'convenience', 'status': 'active', 'owns': ['src/x.inl'], 'depends': []},
        'y': {'dll': 'convenience', 'status': 'active', 'owns': ['src/y.inl'], 'depends': ['x']},
        'z': {'dll': 'combat', 'status': 'active', 'owns': ['src/z.inl'], 'depends': []},
        'w': {'dll': 'convenience', 'status': 'active', 'owns': ['src/w.inl'], 'depends': []},
        'core': {'dll': 'convenience', 'status': 'active', 'hub': True, 'owns': ['src/core.inl'], 'depends': []}}}
    registry = {'rows': [{'name': 'y_row', 'module': 'y', 'after': ['x_row']}, {'name': 'x_row', 'module': 'x', 'after': []}],
                'subscriptions': [{'service': 'map_tick', 'owner': 'x'}]}
    edges = {'edges': [{'from': 'y', 'to': 'x', 'kinds': ['symbol'], 'symbols': {'f': [3, 'x.inl', 1]}},
                       {'from': 'x', 'to': 'core', 'kinds': ['symbol'], 'symbols': {'g': [9, 'core.inl', 1]}}]}
    hook_map = {'sites': [{'key': 'GA_1', 'kind': 'vt', 'feature': 'x', 'src': 'src/x.inl:1'},
                          {'key': 'GA_1', 'kind': 'vt', 'feature': 'z', 'src': 'src/z.inl:1'},
                          {'key': 'GA_2', 'kind': 'call', 'feature': 'w', 'src': 'src/w.inl:1'}]}
    links = [{'file': 'src/w.inl', 'line': 1, 'module': 'w', 'from': 'SAN14_Convenience.dll', 'target': 'SAN14_CombatAI.dll',
              'ours': True, 'class': 'call'}]
    res = build(features, registry, {}, edges, hook_map, [], links)
    rows = {r['module']: r for r in res['modules']}
    ok('core' not in rows, 'hub excluded')
    ok(rows['w']['level'] == 'free' and rows['w']['dll_calls'] == 1, 'w free with one dll call')
    ok(rows['x']['level'] == 'hard' and rows['x']['hard_with'] == ['z'], 'x hard with z')
    ok(rows['y']['uses'] == {'x': {'kinds': ['symbol'], 'refs': 3}} and rows['y']['after'] == ['x'], 'y uses x, after x')
    ok(rows['x']['services'] == 1 and rows['x']['used_by'] == {'y': 3}, 'x services and used_by')
    ok(res['hard_groups'] == [['x', 'z']], 'hard groups %r' % res['hard_groups'])
    ok('| w | convenience | free |' in markdown(res), 'markdown row')
    call = {'file': 'src/w.inl', 'line': 2, 'module': 'w', 'from': 'SAN14_Convenience.dll', 'target': 'SAN14_CombatAI.dll',
            'ours': True, 'class': 'call'}
    other = dict(call, target='SAN14_FogTrial.dll', ours=False)
    host = dict(call, file='src/host.cpp', **{'class': 'host'})
    ok([c for c, _, _ in check_links([call, other, host], [])] == ['D1'], 'check: an unlisted lookup fails, other mods and Host do not')
    ok(check_links([call], [{'file': 'src/w.inl', 'target': 'SAN14_CombatAI.dll', 'reason': 'r'}]) == [], 'check: a listed lookup passes')
    ok([c for c, _, _ in check_links([], [{'file': 'src/w.inl', 'target': 'SAN14_CombatAI.dll', 'reason': 'r'}])] == ['D2'],
       'check: a stale entry fails (the list only shrinks)')
    ok([c for c, _, _ in check_links([call], [{'file': 'src/w.inl', 'target': 'SAN14_CombatAI.dll', 'reason': ' '}])] == ['D0'],
       'check: an entry without a reason fails')
    if fails:
        for f in fails:
            print('FAIL', f)
        print('coupling_map selftest FAILED (%d)' % len(fails))
        return 1
    print('coupling_map selftest passed (18)')
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('cmd', nargs='?', default='map', choices=['map', 'selftest', 'check'])
    ap.add_argument('--edges', default=EDGES)
    ap.add_argument('--hook-map', default=HOOK_MAP)
    ap.add_argument('--json', default=OUT_JSON)
    ap.add_argument('--md', default=OUT_MD)
    a = ap.parse_args()
    if a.cmd == 'check':
        return check()
    return selftest() if a.cmd == 'selftest' else run(a)


if __name__ == '__main__':
    sys.exit(main())
