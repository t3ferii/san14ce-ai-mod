#!/usr/bin/env python
"""Package boundary table check (docs/PACKAGE_RULES.md sections 1.2 and 2, refactor stage 1.5).

The boundary table development/package_boundary.json says which DLL every module ends up in: a fixed DLL (Layout, Host,
Convenience, CombatAI, CCZ, ScenarioEditor) or a feature package SAN14F_<id>.dll. A module the table does not list stays in the
DLL its features.json entry names. This tool fails when the table would split something that only works inside one DLL:

  B0 owner      a subscription owner or an `after` name that maps to no module (add it to the table `owners`)
  B1 table      unknown or alias module ids, a module in two packages, a package without modules
  B2 depends    a package module depends on a module of another package or of a fixed DLL other than the backends
                (Convenience, Layout, Host); a backend module depends on a package module
  B3 site       one original site (hook_map key) is hooked by modules that land in different DLLs while one of them is a package
  B4 after      a module_registry.json row is ordered `after` a row that lands in another DLL while one of them is a package (not
                counted once the package side runs through package_rows::install: the convenience table keeps the order)
  B5 service    a core_services subscription (module_registry.json `subscriptions`) belongs to a package module while that
                service is not yet a Host extension point (table field host_services)
  B6 doc        the module ids of the PACKAGE_RULES.md section 2 table differ from the json table
  B7 whitelist  a package module owns a Layout registry row that needs the whitelist (src/layout_registry.h LF_*W): other mods
                (fog 1.7, yuga) accept those slots only when the pointer lies in SAN14_Convenience/CombatAI/CCZ.dll by name
                (docs/LAYOUT_DLL_COMPAT_DESIGN.md C-1), so the replacement cannot live in a SAN14F_*.dll
  B8 register   a package source src/package_<id>.cpp that one of the hand-kept lists forgets. Each omission is silent in the game:
                no table entry, no development/package_moves.json entry, no name in $taskPackageModules of a SplitManage.ps1 copy
                (the installer then refuses or drops the DLL), or a core.module row and its package_rows::install("<row>") line in
                module_registry.json without the other (the feature loads and never installs). docs/NEW_FEATURE_GUIDE.md section 4

Findings that the stage 4.5 audit has not resolved yet are listed in the table's `pending` list with a reason; a pending
entry that no longer matches a finding is reported as stale and fails too, so the list only shrinks.

    python -B -X utf8 tools/check_package_boundary.py [--hook-map build/development/hook_map.json] [--json OUT]
    python -B -X utf8 tools/check_package_boundary.py selftest
Exit 0 = no unresolved finding. Standard library only. The hook map comes from tools/hook_map.py --no-exe (run it first);
without it B3 is skipped and reported as skipped.
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TABLE = os.path.join(ROOT, 'development', 'package_boundary.json')
FEATURES = os.path.join(ROOT, 'development', 'features.json')
REGISTRY = os.path.join(ROOT, 'development', 'module_registry.json')
HOOK_MAP = os.path.join(ROOT, 'build', 'development', 'hook_map.json')
RULES_DOC = os.path.join(ROOT, 'docs', 'PACKAGE_RULES.md')
LAYOUT_REGISTRY = os.path.join(ROOT, 'src', 'layout_registry.h')
MOVES = os.path.join(ROOT, 'development', 'package_moves.json')
EDITOR_ROWS = 'scenario_editor_rows.cpp'   # second unit of SAN14_ScenarioEditor.dll: core.module rows of a fixed DLL
MANAGE = ('SplitManage.ps1', 'distribution/SplitManage.ps1')

FIXED = {'loader': 'dinput8.dll', 'layout': 'SAN14_Layout.dll', 'host': 'SAN14_Host.dll',
         'convenience': 'SAN14_Convenience.dll', 'combat': 'SAN14_CombatAI.dll', 'ccz': 'SAN14_CCZ.dll',
         'editor': 'SAN14_ScenarioEditor.dll', 'tool': None}
BACKENDS = {'SAN14_Convenience.dll', 'SAN14_Layout.dll', 'SAN14_Host.dll'}


def load(path):
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def layout_whitelist_rows(text):
    """(owner, GA id) of every src/layout_registry.h row whose flags need the whitelist (LF_CW, LF_CYW, LAYOUT_NEED_WHITELIST)."""
    out = []
    for m in re.finditer(r'\{"([A-Za-z0-9_]+)",\s*LR_\w+,\s*GA\((GA_[0-9A-Fa-f]+)\)[^}\n]*?,\s*([A-Z_|]+)\s*\}', text):
        flags = m.group(3)
        if re.search(r'\bLF_\w*W\b', flags) or 'LAYOUT_NEED_WHITELIST' in flags:
            out.append((m.group(1), m.group(2)))
    return out


def is_package(dll):
    return bool(dll) and dll.startswith('SAN14F_')


class Model:
    """Where each module, registry row, subscription owner and hook site lands under the table."""

    def __init__(self, table, features, registry, hook_map, whitelist_rows=()):
        self.table, self.features, self.registry, self.hook_map = table, features, registry, hook_map
        self.whitelist_rows = list(whitelist_rows)
        self.mods = features['modules']
        self.target = {}            # module id -> DLL file name (None for tools)
        self.problems = []
        for m, v in self.mods.items():
            self.target[m] = FIXED.get(v.get('dll'))
        seen = {}
        for pkg, p in sorted(table.get('packages', {}).items()):
            dll = 'SAN14F_%s.dll' % pkg
            if not re.fullmatch(r'[a-z0-9_]+', pkg):
                self.problems.append(('B1', 'package:' + pkg, 'package id must be [a-z0-9_]+'))
            if not p.get('modules'):
                self.problems.append(('B1', 'package:' + pkg, 'package lists no modules'))
            for m in p.get('modules', []):
                if m not in self.mods:
                    self.problems.append(('B1', 'module:' + m, 'unknown module id in package %s' % pkg))
                    continue
                if self.mods[m].get('status') == 'alias':
                    self.problems.append(('B1', 'module:' + m, 'alias module in package %s (use the real id)' % pkg))
                if m in seen:
                    self.problems.append(('B1', 'module:' + m, 'module in two packages: %s and %s' % (seen[m], pkg)))
                seen[m] = pkg
                self.target[m] = dll
        # owner names (registry rows, subscriptions, hook owners) -> module id
        self.owner_module = dict(table.get('owners', {}))
        for r in registry.get('rows', []):
            self.owner_module.setdefault(r['name'], r['module'])
        self.file_module = {}
        for m, v in self.mods.items():
            if v.get('status') in ('alias', 'aggregate'):
                continue
            for f in v.get('owns', []):
                self.file_module.setdefault(f, m)

    def owner(self, name):
        """Module of an owner name: table owners, registry rows, then a module of the same id (_ or -)."""
        if name in self.owner_module:
            return self.owner_module[name]
        for cand in (name, name.replace('_', '-')):
            if cand in self.mods and self.mods[cand].get('status') != 'alias':
                return cand
        return None

    def site_target(self, s):
        """(module, DLL) of a hook site: a module in a package lands there, anything else stays where the site is today."""
        m = self.site_module(s)
        if m and is_package(self.target.get(m)):
            return m, self.target[m]
        return m, FIXED.get(s.get('dll'))

    def site_module(self, s):
        if s.get('feature') and s['feature'] in self.mods:
            return s['feature']
        m = self.owner(s.get('owner') or '')
        if m:
            return m
        src = (s.get('src') or '').split(':')[0]
        return self.file_module.get(src)


def findings(model, doc_text=None):
    out = list(model.problems)
    t = model.target
    backend_dll = BACKENDS
    # B2 depends
    for m, v in sorted(model.mods.items()):
        if v.get('status') == 'alias':
            continue
        a = t.get(m)
        for d in v.get('depends', []):
            b = t.get(d)
            if d not in model.mods or a == b or a is None or b is None:
                continue
            if is_package(a) and not (b in backend_dll):
                out.append(('B2', 'depends:%s->%s' % (m, d), '%s (%s) depends on %s (%s)' % (m, a, d, b)))
            elif is_package(b) and a in backend_dll:
                out.append(('B2', 'depends:%s->%s' % (m, d), 'backend module %s (%s) depends on package module %s (%s)' % (m, a, d, b)))
    # B3 shared original sites
    if model.hook_map is not None:
        by_key = {}
        for s in model.hook_map.get('sites', []):
            if s.get('dll') == 'unreached':
                continue
            if s.get('method') == 'raw_write' and 'CHAIN_OK' in (s.get('flags') or []):
                continue        # judged in hook_sites.json raw_writes: it stands over whatever holds the slot and calls it on (the AI trace)
            m, dll = model.site_target(s)
            by_key.setdefault(s['key'], {}).setdefault(dll, set()).add(m or s.get('owner') or '?')
        for key, dlls in sorted(by_key.items()):
            if len(dlls) > 1 and any(is_package(d) for d in dlls):
                desc = '; '.join('%s: %s' % (d, ','.join(sorted(ms))) for d, ms in sorted(dlls.items(), key=lambda x: str(x[0])))
                out.append(('B3', 'site:' + key, desc))
    # B4 after across DLLs
    rows = {r['name']: r for r in model.registry.get('rows', [])}
    for r in model.registry.get('rows', []):
        for x in r.get('after', []):
            if x not in rows:
                out.append(('B0', 'after:%s->%s' % (r['name'], x), 'after names an unknown row %s' % x))
                continue
            a, b = t.get(r['module']), t.get(rows[x]['module'])
            # A moved row keeps its place in the convenience table and runs through core.module (PACKAGE_RULES 1.6), so the table still
            # keeps the order of a pair whose package sides are all moved that way.
            kept = all(not is_package(d) or 'package_rows::install("%s")' % q['name'] in q.get('install', '') for d, q in ((a, r), (b, rows[x])))
            if a != b and (is_package(a) or is_package(b)) and not kept:
                out.append(('B4', 'after:%s->%s' % (r['name'], x), '%s (%s) is ordered after %s (%s)' % (r['name'], a, x, b)))
    # B5 core_services subscriptions of package modules
    hosted = set(model.table.get('host_services', []))
    for s in model.registry.get('subscriptions', []):
        m = model.owner(s['owner'])
        if m is None:
            out.append(('B0', 'owner:' + s['owner'], 'subscription owner %s has no module: add it to the table owners' % s['owner']))
            continue
        if is_package(t.get(m)) and s['service'] not in hosted:
            out.append(('B5', 'service:%s:%s' % (s['service'], s['owner']),
                        '%s (%s) subscribes to %s, which is not a Host extension point yet' % (s['owner'], t.get(m), s['service'])))
    # B7 whitelist rows of package modules. A relay entry (src/package_entry.h, PACKAGE_RULES 1.9) keeps the slot's function in
    # SAN14_Convenience.dll; the table names each such slot with the replacement's argument count (the entry passes four registers).
    relayed = {}
    for e in model.table.get('relay_entries', []):
        relayed[e.get('slot')] = e
        if not e.get('reason') or not isinstance(e.get('args'), int) or not 0 < e['args'] <= 4:
            out.append(('B7', 'relay:%s' % e.get('slot'), 'relay entry %s needs a reason and 1 to 4 register arguments' % e.get('slot')))
    owned = {'%s:%s' % (o, ga) for o, ga in model.whitelist_rows if model.owner(o) and is_package(t.get(model.owner(o)))}
    for slot in sorted(set(relayed) - owned, key=str):
        out.append(('B7', 'relay:%s' % slot, 'relay entry %s matches no whitelist slot of a package module: remove it' % slot))
    for owner, ga in model.whitelist_rows:
        m = model.owner(owner)
        if m is None:
            out.append(('B0', 'owner:' + owner, 'layout registry owner %s has no module: add it to the table owners' % owner))
        elif is_package(t.get(m)) and '%s:%s' % (owner, ga) not in relayed:
            out.append(('B7', 'whitelist:%s:%s' % (owner, ga), '%s (%s) owns whitelist slot %s; other mods accept it only inside '
                        'SAN14_Convenience/CombatAI/CCZ.dll' % (owner, t.get(m), ga)))
    # B6 doc table
    if doc_text is not None:
        doc_ids = doc_table_modules(doc_text)
        json_ids = set()
        for p in model.table.get('packages', {}).values():
            json_ids |= set(p.get('modules', []))
        for m in sorted(doc_ids ^ json_ids):
            out.append(('B6', 'doc:' + m, 'module %s is in %s but not in %s' % (
                m, 'PACKAGE_RULES.md' if m in doc_ids else 'package_boundary.json',
                'package_boundary.json' if m in doc_ids else 'PACKAGE_RULES.md')))
    seen, unique = set(), []
    for f in out:                      # one finding per (rule, key): a fail row and an add row of one owner are one finding
        if (f[0], f[1]) not in seen:
            seen.add((f[0], f[1]))
            unique.append(f)
    return unique


def doc_table_modules(text):
    """Module ids in the package rows (SAN14F_*) of PACKAGE_RULES.md section 2."""
    ids = set()
    for line in text.splitlines():
        if not line.startswith('| `SAN14F_'):
            continue
        cell = line.split('|')[2]
        cell = re.sub(r'\([^)]*\)', '', cell)          # notes in brackets
        for part in cell.split(','):
            part = part.strip()
            m = re.match(r'([a-z0-9_-]+)', part)
            if m and part != '등':
                ids.add(m.group(1))
    return ids


def package_sources(src_dir):
    """{package id: text} of every src/package_<id>.cpp."""
    out = {}
    for name in sorted(os.listdir(src_dir)):
        m = re.fullmatch(r'package_([a-z0-9_]+)\.cpp', name)
        if m:
            with open(os.path.join(src_dir, name), encoding='utf-8-sig') as f:
                out[m.group(1)] = f.read()
    return out


def register_findings(sources, table, registry, moves, manage, fixed=None):
    """B8: what a package source needs in the hand-kept lists. manage = {file: text of a SplitManage.ps1 copy}.
    fixed = {DLL: text of the unit of a fixed DLL that offers rows} (edui1228-5: the scenario editor)."""
    out, provided = [], {}
    rows_of = lambda text: re.findall(r'sizeof\(San14CoreModuleV1\),\s*"[^"]+",\s*"([^"]+)"', text)
    for dll, text in (fixed or {}).items():
        provided.update({row: dll for row in rows_of(text)})
    for pkg, text in sorted(sources.items()):
        dll = 'SAN14F_' + pkg
        if pkg not in table.get('packages', {}):
            out.append(('B8', 'table:' + dll, 'src/package_%s.cpp has no entry in development/package_boundary.json packages' % pkg))
        for m in table.get('packages', {}).get(pkg, {}).get('modules', []):
            if moves.get(m) != dll:
                out.append(('B8', 'moves:' + m, 'module %s of %s is not in development/package_moves.json moves' % (m, dll)))
        for name, body in sorted(manage.items()):
            listed = re.search(r'^\$taskPackageModules=@\(([^)]*)\)', body, re.M)
            if not listed or "'%s.dll'" % dll not in listed.group(1):
                out.append(('B8', 'manage:%s:%s' % (name, dll), '%s.dll is not in $taskPackageModules of %s' % (dll, name)))
        for row in rows_of(text):
            if row in provided:
                out.append(('B8', 'twice:' + row, '%s and %s both offer the row %s: the second one is refused' % (provided[row], dll, row)))
            provided[row] = dll
    called = set()
    for r in registry.get('rows', []):
        called |= set(re.findall(r'package_rows::install\("([^"]+)"\)', r.get('install', '')))
    for row in sorted(set(provided) - called):
        out.append(('B8', 'row:' + row, '%s offers the row %s, but no module_registry.json row calls package_rows::install("%s"): '
                    'it would never install' % (provided[row], row, row)))
    for row in sorted(called - set(provided)):
        out.append(('B8', 'row:' + row, 'module_registry.json calls package_rows::install("%s"), but neither a src/package_*.cpp nor a fixed DLL offers it' % row))
    return out


def resolve(found, pending, skipped=()):
    keys = {}
    for p in pending:
        keys.setdefault(p.get('key'), p)
    unresolved, waived, problems = [], [], []
    for f in found:
        if f[1] in keys:
            waived.append(f)
        else:
            unresolved.append(f)
    live = {f[1] for f in found}
    for p in pending:
        if not p.get('reason'):
            problems.append(('PENDING', p.get('key'), 'pending entry without a reason'))
        if p.get('key') not in live and p.get('rule') not in skipped:
            problems.append(('PENDING', p.get('key'), 'stale pending entry (no finding matches any more): remove it'))
    return unresolved, waived, problems


def run(table_path, features_path, registry_path, hook_map_path, doc_path):
    table = load(table_path)
    hook_map = load(hook_map_path) if hook_map_path and os.path.exists(hook_map_path) else None
    doc = open(doc_path, encoding='utf-8').read() if doc_path and os.path.exists(doc_path) else None
    rows = layout_whitelist_rows(open(LAYOUT_REGISTRY, encoding='utf-8').read()) if os.path.exists(LAYOUT_REGISTRY) else []
    model = Model(table, load(features_path), load(registry_path), hook_map, rows)
    found = findings(model, doc)
    manage = {}
    for name in MANAGE:
        with open(os.path.join(ROOT, name), encoding='utf-8-sig') as f:
            manage[name] = f.read()
    with open(os.path.join(ROOT, 'src', EDITOR_ROWS), encoding='utf-8-sig') as f:
        fixed = {'SAN14_ScenarioEditor': f.read()}
    found += register_findings(package_sources(os.path.join(ROOT, 'src')), table, model.registry, load(MOVES)['moves'], manage, fixed)
    unresolved, waived, problems = resolve(found, table.get('pending', []), () if hook_map is not None else ('B3',))
    return {'status': 'boundary_passed' if not unresolved and not problems else 'boundary_failed',
            'modules_in_packages': sum(1 for d in model.target.values() if is_package(d)),
            'packages': len(table.get('packages', {})), 'b3_checked': hook_map is not None,
            'unresolved': [{'rule': r, 'key': k, 'msg': m} for r, k, m in unresolved],
            'pending': len(waived), 'problems': [{'rule': r, 'key': k, 'msg': m} for r, k, m in problems]}


# 4.5단계 감사 (2026-12-14): what each package still waits on. A pending finding blocks every package its message names.
NEXT = {'B2': 'move the dependency into the same package or cut it with a Host service',
        'B3': 'put the modules sharing the site in one package, or leave the driving hook in Convenience (section 1.2)',
        'B4': 'nothing to do beforehand: the moved row keeps its table place and runs through core.module (package_rows::install)',
        'B5': 'open the service as a Host extension point or keep the subscriber in Convenience',
        'B7': 'name the slot in relay_entries (src/package_entry.h, up to four register arguments), or leave the module out of the package'}


def audit(model, found):
    out = {}
    for name, p in sorted(model.table.get('packages', {}).items(), key=lambda x: (x[1].get('stage', 9), x[0])):
        out['SAN14F_' + name] = {'stage': p.get('stage'), 'modules': p.get('modules', []), 'blockers': {}}
    for rule, key, msg in found:
        for pkg in sorted(set(re.findall(r'SAN14F_\w+', msg))):
            if pkg in out:
                out[pkg]['blockers'].setdefault(rule, []).append(key)
    for v in out.values():
        v['ready'] = not v['blockers']
        v['next'] = {r: NEXT.get(r, '') for r in sorted(v['blockers'])}
    return out


def selftest():
    feats = {'modules': {
        'core': {'status': 'active', 'dll': 'convenience', 'depends': [], 'owns': ['src/core.inl']},
        'a': {'status': 'active', 'dll': 'convenience', 'depends': ['core'], 'owns': ['src/a.inl']},
        'b': {'status': 'active', 'dll': 'convenience', 'depends': ['a'], 'owns': ['src/b.inl']},
        'c': {'status': 'active', 'dll': 'convenience', 'depends': [], 'owns': ['src/c.inl']},
        'ai': {'status': 'active', 'dll': 'combat', 'depends': [], 'owns': []},
        'al': {'status': 'alias', 'dll': 'convenience', 'depends': [], 'owns': []}}}
    reg = {'rows': [{'name': 'a_row', 'module': 'a', 'after': []}, {'name': 'b_row', 'module': 'b', 'after': ['a_row']},
                    {'name': 'c_row', 'module': 'c', 'after': ['a_row']}],
           'subscriptions': [{'service': 'map_tick', 'owner': 'c_row'}, {'service': 'overlay', 'owner': 'a_row'}]}
    hm = {'sites': [{'key': 'GA_1', 'owner': 'x', 'feature': 'a', 'dll': 'convenience'},
                    {'key': 'GA_1', 'owner': 'y', 'feature': '', 'src': 'src/c.inl:3', 'dll': 'convenience'},
                    {'key': 'GA_2', 'owner': 'b_row', 'feature': '', 'dll': 'convenience'},
                    {'key': 'GA_2', 'owner': 'z', 'feature': 'a', 'dll': 'convenience'}]}
    cases = []

    def case(name, table, want, doc=None):
        got = sorted({(r, k) for r, k, _ in findings(Model(table, feats, reg, hm), doc)})
        cases.append((name, got == sorted(want), got))

    case('empty table', {'packages': {}}, [])
    wl = layout_whitelist_rows('    {"a_row",LR_VT,  GA(GA_10),GA(GA_20),LF_CYW},   // note\n    {"c_row",LR_CALL,GA(GA_11),GA(GA_21),LF_C},\n'
                               '    {"b_row",LR_VT,GA(GA_12),GA(GA_22),LF_C|LAYOUT_NEED_WHITELIST},\n')
    cases.append(('whitelist rows parsed', wl == [('a_row', 'GA_10'), ('b_row', 'GA_12')], wl))
    got = sorted({(r, k) for r, k, _ in findings(Model({'packages': {'q': {'modules': ['b']}}}, feats, reg, hm, wl))})
    cases.append(('whitelist row of a package module', got == sorted([('B3', 'site:GA_2'), ('B4', 'after:b_row->a_row'),
                                                                       ('B7', 'whitelist:b_row:GA_12')]), got))
    for label, entry, want in (('relay entry settles a whitelist row', {'slot': 'b_row:GA_12', 'args': 4, 'reason': 'r'}, []),
                               ('relay entry: five arguments', {'slot': 'b_row:GA_12', 'args': 5, 'reason': 'r'}, [('B7', 'relay:b_row:GA_12')]),
                               ('relay entry: no reason', {'slot': 'b_row:GA_12', 'args': 2}, [('B7', 'relay:b_row:GA_12')]),
                               ('relay entry: stale', {'slot': 'a_row:GA_10', 'args': 2, 'reason': 'r'},
                                [('B7', 'relay:a_row:GA_10'), ('B7', 'whitelist:b_row:GA_12')])):
        got = sorted({(r, k) for r, k, _ in findings(Model({'packages': {'q': {'modules': ['b']}}, 'relay_entries': [entry]}, feats, reg, hm, wl))
                      if r == 'B7'})
        cases.append((label, got == want, got))
    case('a and b together', {'packages': {'p': {'modules': ['a', 'b']}}},
         [('B3', 'site:GA_1'), ('B4', 'after:c_row->a_row'), ('B5', 'service:overlay:a_row')])
    case('b alone', {'packages': {'q': {'modules': ['b']}}},
         [('B3', 'site:GA_2'), ('B4', 'after:b_row->a_row')])
    case('backend depends on package', {'packages': {'q': {'modules': ['core']}}},
         [('B2', 'depends:a->core')])
    case('package depends on combat', {'packages': {'q': {'modules': ['c']}}, },
         [('B3', 'site:GA_1'), ('B4', 'after:c_row->a_row'), ('B5', 'service:map_tick:c_row')])
    reg['rows'][2]['install'] = 'x(package_rows::install("c_row"))'
    case('a moved row keeps the table order', {'packages': {'p': {'modules': ['c']}}}, [('B3', 'site:GA_1'), ('B5', 'service:map_tick:c_row')])
    case('the other side not moved yet', {'packages': {'p': {'modules': ['c']}, 'q': {'modules': ['a', 'b']}}},
         [('B3', 'site:GA_1'), ('B4', 'after:c_row->a_row'), ('B5', 'service:map_tick:c_row'), ('B5', 'service:overlay:a_row')])
    del reg['rows'][2]['install']
    case('two packages', {'packages': {'p': {'modules': ['a']}, 'q': {'modules': ['b']}}},
         [('B2', 'depends:b->a'), ('B3', 'site:GA_1'), ('B3', 'site:GA_2'), ('B4', 'after:b_row->a_row'),
          ('B4', 'after:c_row->a_row'), ('B5', 'service:overlay:a_row')])
    case('hosted service', {'packages': {'p': {'modules': ['a', 'b', 'c']}}, 'host_services': ['overlay', 'map_tick']}, [])
    case('bad table', {'packages': {'P': {'modules': ['nope', 'al']}, 'e': {'modules': []}}},
         [('B1', 'module:al'), ('B1', 'module:nope'), ('B1', 'package:P'), ('B1', 'package:e')])
    feats['modules']['c']['depends'] = ['ai']
    case('package -> combat dll', {'packages': {'p': {'modules': ['a', 'b', 'c']}}, 'host_services': ['overlay', 'map_tick']},
         [('B2', 'depends:c->ai')])
    feats['modules']['c']['depends'] = []
    doc = '| `SAN14F_p.dll` | a, b (note, x) | 2 | |\n| `SAN14_Layout.dll` | layout | | |\n'
    case('doc in sync', {'packages': {'p': {'modules': ['a', 'b', 'c']}}, 'host_services': ['overlay', 'map_tick']},
         [('B6', 'doc:c')], doc)
    found = [('B3', 'site:GA_1', ''), ('B4', 'after:b_row->a_row', '')]
    u, w, pr = resolve(found, [{'key': 'site:GA_1', 'reason': 'audit'}, {'key': 'site:GA_9', 'reason': 'old'}])
    cases.append(('pending waives and stale fails', len(u) == 1 and len(w) == 1 and len(pr) == 1, (u, w, pr)))
    u, w, pr = resolve(found, [{'key': 'site:GA_1'}])
    cases.append(('pending needs a reason', len(pr) == 1, pr))
    am = Model({'packages': {'p': {'stage': 2, 'modules': ['a']}, 'q': {'stage': 5, 'modules': ['b']}}}, feats, {'rows': [], 'subscriptions': []}, None, [])
    ad = audit(am, [('B3', 'site:GA_1', 'SAN14F_q: b; convenience: c'), ('B2', 'depends:b->x', 'b (SAN14F_q) depends on x (SAN14F_r)')])
    cases.append(('audit: a package no finding names is ready', ad['SAN14F_p']['ready'] and not ad['SAN14F_q']['ready'] and
                  sorted(ad['SAN14F_q']['blockers']) == ['B2', 'B3'] and list(ad) == ['SAN14F_p', 'SAN14F_q'] and 'SAN14F_r' not in ad, ad))
    src = {'p': 'x={sizeof(San14CoreModuleV1),"a","a_row",&f};'}
    reg = {'rows': [{'name': 'a_row', 'module': 'a', 'install': '(package_rows::install("a_row"),true)'}]}
    tab, mv = {'packages': {'p': {'modules': ['a']}, 'plan': {'modules': ['b']}}}, {'a': 'SAN14F_p'}
    man = {'m': "$taskPackageModules=@('SAN14F_p.dll')\n"}
    for name, args, want in (
            ('registered package', (src, tab, reg, mv, man), []),
            ('package without a table entry', (src, {'packages': {}}, reg, mv, man), ['table:SAN14F_p']),
            ('module without a moves entry', (src, tab, reg, {}, man), ['moves:a']),
            ('DLL missing in the installer list', (src, tab, reg, mv, {'m': "$taskPackageModules=@('SAN14F_q.dll')\n"}), ['manage:m:SAN14F_p']),
            ('package row nobody installs', (src, tab, {'rows': []}, mv, man), ['row:a_row']),
            ('install row nobody offers', ({'p': ''}, tab, reg, mv, man), ['row:a_row'])):
        got = [k for _r, k, _m in register_findings(*args)]
        cases.append((name, got == want, got))
    bad = [(n, g) for n, ok, g in cases if not ok]
    print(json.dumps({'status': 'selftest_passed' if not bad else 'selftest_failed', 'cases': len(cases), 'bad': bad},
                     ensure_ascii=False))
    return 0 if not bad else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('cmd', nargs='?', default='check', choices=['check', 'selftest', 'audit'])
    ap.add_argument('--table', default=TABLE)
    ap.add_argument('--hook-map', default=HOOK_MAP)
    ap.add_argument('--json', help='write the full result here')
    a = ap.parse_args()
    if a.cmd == 'selftest':
        return selftest()
    if a.cmd == 'audit':
        table = load(a.table)
        hook_map = load(a.hook_map) if a.hook_map and os.path.exists(a.hook_map) else None
        rows = layout_whitelist_rows(open(LAYOUT_REGISTRY, encoding='utf-8').read()) if os.path.exists(LAYOUT_REGISTRY) else []
        model = Model(table, load(FEATURES), load(REGISTRY), hook_map, rows)
        res = audit(model, findings(model))
        for pkg, v in res.items():
            blockers = ', '.join('%s %d' % (r, len(k)) for r, k in sorted(v['blockers'].items())) or '-'
            print('%-20s stage %-2s %-6s %s' % (pkg, v['stage'], 'ready' if v['ready'] else 'wait', blockers))
        if a.json:
            with open(a.json, 'w', encoding='utf-8', newline='\n') as f:
                json.dump(res, f, ensure_ascii=False, indent=1)
        print(json.dumps({'status': 'boundary_audit', 'b3_checked': hook_map is not None,
                          'ready': [p for p, v in res.items() if v['ready']], 'waiting': [p for p, v in res.items() if not v['ready']]}))
        return 0
    res = run(a.table, FEATURES, REGISTRY, a.hook_map, RULES_DOC)
    if a.json:
        with open(a.json, 'w', encoding='utf-8', newline='\n') as f:
            json.dump(res, f, ensure_ascii=False, indent=1)
    for f in res['unresolved'] + res['problems']:
        print('%-7s %-40s %s' % (f['rule'], f['key'], f['msg']))
    print(json.dumps({k: res[k] for k in ('status', 'packages', 'modules_in_packages', 'b3_checked', 'pending')}
                     | {'unresolved': len(res['unresolved']), 'problems': len(res['problems'])}, ensure_ascii=False))
    return 0 if res['status'] == 'boundary_passed' else 1


if __name__ == '__main__':
    sys.exit(main())
