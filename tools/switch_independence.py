#!/usr/bin/env python
"""Switch independence: one installer switch must not need another one that its requires do not name (refactor stage 4.7).

User 2026-12-15 (refactor1214-11): a switchable feature that leans on another feature without a declared dependency has to be
found and split into a backend that each switch reaches on its own. tools/switch_deps.py finds the one-line-predicate case. This
gate finds the three other ways one switch reaches into another:

  depends   a switch module's module.json "depends" names another switch module, and none of the other module's keys is in
            the requires closure of this module's keys (development/installer_map.json). The code then calls into a module that
            the user may have switched off.
  flag      a file the module owns reads mod_features.G, and G's installer key is neither one of the module's keys nor in their
            requires closure.
  service   a service subscriber (module_registry.json "subscriptions") is live under its own switch, but the service's host row
            (the registry row of the module whose code calls services::run_<service>) is wanted only under other switches. The
            host is a backend when its wanted is "true", contains services::<service>.any(), or reads every flag the subscriber
            reads. Flags that load_mod_features sets from one value (f.a = fast; f.b = fast; or f.b = f.a) are one switch here:
            the user cannot turn one on without the other (s53d).

Every finding needs a row in development/switch_links.json: class "helper" (only pure functions or game-state readers are
shared: off-safe), "backend" (the shared code is installed when any of its switches is on, each switch keeps its own
effect: the fix for an "open" row), "part" (an intended piece of the other switch's screen or data), "log" (diagnostic logging only),
"declared" (a real need, written into the installer requires or the label) or "open" (a hidden dependency still to fix).
Ratchet: a finding without a row fails, a row that no longer matches a finding warns (stale), an "open" row is reported.
Services whose host is not a registry row (a core link, a pointer slot, each subscriber's own install, the save host) are listed
in "service_hosts" with a probe string that must stay in the named source file.

  python -X utf8 tools/switch_independence.py --check
  python -X utf8 tools/switch_independence.py --list      (every finding with its class)
  python -X utf8 tools/switch_independence.py --selftest
Standard library only.
"""
import argparse
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LINKS = 'development/switch_links.json'
CLASSES = ('helper', 'backend', 'part', 'log', 'declared', 'open')
FLAG = re.compile(r'\bmod_features\.(\w+)\b')
ASSIGN = re.compile(r'^\s*f\.(\w+)\s*=\s*(.*?);', re.M)
KEY = re.compile(r'feature_key\s*\(\s*config\s*,\s*L"([^"]+)"\s*,\s*L"([^"]+)"')
RUN = re.compile(r'\bservices::run_(\w+)\s*\(')


def read(root, rel):
    try:
        with open(os.path.join(root, rel), encoding='utf-8-sig', errors='replace') as f:
            return f.read()
    except OSError:
        return ''


def load_json(root, rel, default):
    text = read(root, rel)
    if not text:
        return default
    try:
        return json.loads(text)
    except ValueError:
        return default


def flag_keys(root):
    """flag -> 'section.key' from load_mod_features (the hub: native_core.inl, native_patch_core.inl, native_adapter.cpp)."""
    hub = '\n'.join(read(root, 'src/' + n) for n in ('native_core.inl', 'native_patch_core.inl', 'native_adapter.cpp'))
    out = {}
    for name, expr in ASSIGN.findall(hub):
        k = KEY.search(expr)
        if k and name not in out:
            out[name] = '%s.%s' % k.groups()
    return out


SIMPLE = re.compile(r'^(?:f\.)?(\w+)$')


def flag_sources(root):
    """flag -> the value load_mod_features sets it from, when that value is one name (a local such as fast, or another flag)."""
    hub = '\n'.join(read(root, 'src/' + n) for n in ('native_core.inl', 'native_patch_core.inl', 'native_adapter.cpp'))
    out = {}
    for name, expr in ASSIGN.findall(hub):
        m = SIMPLE.match(expr.strip())
        if m and name not in out and m.group(1) not in ('true', 'false'):
            out[name] = ('f.' if expr.strip().startswith('f.') else '') + m.group(1)
    return out


class Model:
    def __init__(self, root):
        self.root = root
        self.sources = flag_sources(root)
        items = load_json(root, 'development/installer_map.json', {}).get('items', [])
        self.items = {'%s.%s' % (i['section'], i['key']): i for i in items}
        self.flags = flag_keys(root)
        self.modules = {}
        for path in sorted(glob.glob(os.path.join(root, 'development', 'modules', '*', 'module.json'))):
            try:
                with open(path, encoding='utf-8-sig') as f:
                    m = json.load(f)
            except (OSError, ValueError):
                continue
            self.modules[m.get('id', os.path.basename(os.path.dirname(path)))] = m
        reg = load_json(root, 'development/module_registry.json', {})
        self.rows = reg.get('rows', [])
        self.subs = reg.get('subscriptions', [])
        self._memo = {}

    def live(self, key):
        it = self.items.get(key)
        return bool(it) and not it.get('retired')

    def requires(self, key):
        r = self.items.get(key, {}).get('requires') or ''
        return [x.strip() for x in re.split(r'[,;+]', r) if x.strip()]

    def closure(self, keys):
        out = set()
        todo = list(keys)
        while todo:
            k = todo.pop()
            if k in out:
                continue
            out.add(k)
            todo.extend(self.requires(k))
        return out

    def keys(self, mid):
        """The live installer keys of a module (its module.json ini rows)."""
        m = self.modules.get(mid, {})
        ks = {'%s.%s' % (x['section'], x['key']) for x in m.get('ini', [])}
        return {k for k in ks if self.live(k)}

    def flag_key(self, flag):
        return self.flags.get(flag)

    def switch_of(self, flag, seen=None):
        """One id per user switch: flags set from the same single value share it (s53d)."""
        seen = seen or set()
        src = self.sources.get(flag)
        if not src or flag in seen:
            return 'flag:' + flag
        seen.add(flag)
        if src.startswith('f.'):
            return self.switch_of(src[2:], seen)
        return 'value:' + src


def find_depends(md):
    out = []
    for mid in sorted(md.modules):
        mine = md.keys(mid)
        if not mine:
            continue
        reach = md.closure(mine)
        for dep in md.modules[mid].get('depends', []):
            theirs = md.keys(dep)
            if dep == mid or not theirs or theirs & reach:
                continue
            out.append({'kind': 'depends', 'from': mid, 'to': dep, 'needs': sorted(theirs)[:3], 'at': 'module.json depends'})
    return out


def find_flags(md):
    found = {}
    for mid in sorted(md.modules):
        mine = md.keys(mid)
        if not mine:
            continue
        reach = md.closure(mine)
        for rel in md.modules[mid].get('owns', []):
            if not rel.startswith('src/'):
                continue
            for n, line in enumerate(read(md.root, rel).splitlines(), 1):
                for g in FLAG.findall(line):
                    gk = md.flag_key(g)
                    if not gk or gk in reach or not md.live(gk):
                        continue
                    found.setdefault((mid, gk), {'kind': 'flag', 'from': mid, 'to': gk, 'needs': [gk], 'at': '%s:%d' % (rel, n)})
    return [found[k] for k in sorted(found)]


def owner_of(md, rel):
    for mid, m in md.modules.items():
        if rel in m.get('owns', []):
            return mid
    return None


def find_services(md, hosts_declared):
    """Subscribers whose live switch the service host does not install for."""
    run_at = {}
    for path in sorted(glob.glob(os.path.join(md.root, 'src', '*.inl')) + glob.glob(os.path.join(md.root, 'src', '*.cpp'))):
        rel = os.path.relpath(path, md.root).replace('\\', '/')
        for m in RUN.finditer(read(md.root, rel)):
            run_at.setdefault(m.group(1), set()).add(rel)
    rows_by_module = {}
    for r in md.rows:
        rows_by_module.setdefault(r.get('module'), []).append(r)
    rows_by_name = {r.get('name'): r for r in md.rows}
    out, missing = [], []
    for svc in sorted({s.get('service') for s in md.subs}):
        if svc in hosts_declared:
            continue
        host_rows = []
        for rel in sorted(run_at.get(svc, ())):
            host_rows += rows_by_module.get(owner_of(md, rel), [])
        if not host_rows:
            missing.append(svc)
            continue
        wanted = [r.get('wanted', '') for r in host_rows]
        if any(w.strip() == 'true' or ('services::%s.any()' % svc) in w for w in wanted):
            continue
        host_flags = set()
        for w in wanted:
            host_flags |= set(FLAG.findall(w))
        for s in md.subs:
            if s.get('service') != svc or s.get('kind') != 'add':
                continue
            sub_flags = set(FLAG.findall(s.get('expr', '')))
            if not sub_flags:
                own = rows_by_name.get(s.get('owner'), {})
                sub_flags = set(FLAG.findall(own.get('wanted', '')))
            if sub_flags and {md.switch_of(x) for x in sub_flags} <= {md.switch_of(x) for x in host_flags}:
                continue
            out.append({'kind': 'service', 'from': s.get('owner'), 'to': svc,
                        'needs': sorted(host_flags) or ['(host never wanted)'],
                        'at': 'host %s wanted %s' % ('/'.join(r.get('name', '') for r in host_rows), ' | '.join(wanted))})
    return out, missing


def analyse(root):
    md = Model(root)
    table = load_json(root, LINKS, {})
    hosts = table.get('service_hosts', {})
    found = find_depends(md) + find_flags(md)
    svc, missing = find_services(md, hosts)
    found += svc
    return md, table, found, missing


def check(root, listing=False):
    md, table, found, missing = analyse(root)
    links = table.get('links', [])
    errors = 0
    rows = {}
    for row in links:
        k = (row.get('kind'), row.get('from'), row.get('to'))
        if row.get('class') not in CLASSES:
            print('ERROR %s: %s -> %s has class %r (one of %s)' % (LINKS, k[1], k[2], row.get('class'), ', '.join(CLASSES)))
            errors += 1
        if not (row.get('why') or '').strip():
            print('ERROR %s: %s -> %s has no why' % (LINKS, k[1], k[2]))
            errors += 1
        rows[k] = row
    seen = set()
    counts = dict((c, 0) for c in CLASSES)
    for f in found:
        k = (f['kind'], f['from'], f['to'])
        seen.add(k)
        row = rows.get(k)
        if not row:
            print('ERROR undeclared switch link (%s): %s -> %s needs %s at %s; split it into a backend both switches reach, add the '
                  'installer requires, or classify it in %s' % (f['kind'], f['from'], f['to'], ', '.join(f['needs']), f['at'], LINKS))
            errors += 1
            continue
        counts[row.get('class')] = counts.get(row.get('class'), 0) + 1
        if listing or row.get('class') == 'open':
            print('%-5s %-8s %s -> %s (%s) %s' % ('OPEN' if row.get('class') == 'open' else 'ok', f['kind'], f['from'], f['to'],
                                               row.get('class'), f['at']))
    for k in sorted(set(rows) - seen):
        print('WARN  stale %s row: %s %s -> %s (no longer found; remove it)' % (LINKS, k[0], k[1], k[2]))
    for svc in missing:
        print('ERROR service %s has no registry host row (no module owns a services::run_%s call); list it in %s service_hosts'
              % (svc, svc, LINKS))
        errors += 1
    for svc, h in sorted(table.get('service_hosts', {}).items()):
        probe, at = h.get('probe', ''), h.get('file', '')
        if not probe or probe not in read(root, at):
            print('ERROR service_hosts %s: probe %r is not in %s any more (re-check how the host installs)' % (svc, probe, at))
            errors += 1
    print('switch independence: %d links (%s), %d new, %d stale, %d hosts declared' % (
        len(found), ', '.join('%s %d' % (c, counts[c]) for c in CLASSES if counts[c]), errors, len(set(rows) - seen),
        len(table.get('service_hosts', {}))))
    return 1 if errors else 0


def selftest():
    import tempfile
    ok = True

    def expect(cond, what):
        nonlocal ok
        print('%s %s' % ('PASS' if cond else 'FAIL', what))
        ok &= bool(cond)

    with tempfile.TemporaryDirectory() as t:
        def w(rel, s):
            os.makedirs(os.path.dirname(os.path.join(t, rel)), exist_ok=True)
            with open(os.path.join(t, rel), 'w', encoding='utf-8') as f:
                f.write(s if isinstance(s, str) else json.dumps(s))
        w('src/native_core.inl', 'void load(){\n    f.route = on && feature_key(config, L"ui", L"route", false);\n'
          '    f.estimate = on && feature_key(config, L"ui", L"estimate", false);\n'
          '    f.batch = on && feature_key(config, L"perf", L"batch", false);\n'
          '    f.prefetch = on && feature_key(config, L"perf", L"prefetch", false);\n}\n')
        w('src/route.inl', 'void edit(){ if(mod_features.estimate) label(); }\n')
        w('src/estimate.inl', 'void days(){}\n')
        w('src/batch.inl', 'void frame(){ services::run_appear(state); }\n')
        w('src/prefetch.inl', 'void face(){}\n')
        items = [{'section': 'ui', 'key': 'route'}, {'section': 'ui', 'key': 'estimate'},
                 {'section': 'perf', 'key': 'batch'}, {'section': 'perf', 'key': 'prefetch'}]
        w('development/installer_map.json', {'items': items})
        w('development/modules/route/module.json', {'id': 'route', 'depends': ['estimate'], 'owns': ['src/route.inl'],
                                                    'ini': [{'section': 'ui', 'key': 'route'}]})
        w('development/modules/estimate/module.json', {'id': 'estimate', 'depends': [], 'owns': ['src/estimate.inl'],
                                                       'ini': [{'section': 'ui', 'key': 'estimate'}]})
        w('development/modules/batch/module.json', {'id': 'batch', 'depends': [], 'owns': ['src/batch.inl'],
                                                    'ini': [{'section': 'perf', 'key': 'batch'}]})
        w('development/modules/prefetch/module.json', {'id': 'prefetch', 'depends': [], 'owns': ['src/prefetch.inl'],
                                                       'ini': [{'section': 'perf', 'key': 'prefetch'}]})
        reg = {'rows': [{'name': 'batch', 'module': 'batch', 'wanted': 'mod_features.batch'},
                        {'name': 'prefetch', 'module': 'prefetch', 'wanted': 'mod_features.prefetch'}],
               'subscriptions': [{'service': 'appear', 'owner': 'prefetch', 'kind': 'add',
                                  'expr': 'services::appear.add("prefetch",&f,[]{return mod_features.prefetch;},10)'}]}
        w('development/module_registry.json', reg)
        _, _, found, missing = analyse(t)
        kinds = sorted((f['kind'], f['from'], f['to']) for f in found)
        expect(kinds == [('depends', 'route', 'estimate'), ('flag', 'route', 'ui.estimate'), ('service', 'prefetch', 'appear')],
               'depends, flag and service links are found (%s)' % kinds)
        expect(not missing, 'the service host is found through the module that owns its run_ call')
        expect(check(t) == 1, 'undeclared links fail')
        w(LINKS, {'links': [{'kind': 'depends', 'from': 'route', 'to': 'estimate', 'class': 'open', 'why': 'w'},
                            {'kind': 'flag', 'from': 'route', 'to': 'ui.estimate', 'class': 'open', 'why': 'w'},
                            {'kind': 'service', 'from': 'prefetch', 'to': 'appear', 'class': 'open', 'why': 'w'}]})
        expect(check(t) == 0, 'classified links pass (open ones are reported)')
        items[0]['requires'] = 'ui.estimate'
        w('development/installer_map.json', {'items': items})
        reg['rows'][0]['wanted'] = 'mod_features.batch || services::appear.any()'
        w('development/module_registry.json', reg)
        _, _, found, _ = analyse(t)
        expect(not found, 'installer requires and a backend host (.any()) clear them (%s)' % found)
        expect(check(t) == 0, 'stale rows only warn')
        reg['subscriptions'].append({'service': 'flush', 'owner': 'prefetch', 'kind': 'add', 'expr': 'services::flush.add(...)'})
        w('development/module_registry.json', reg)
        expect(check(t) == 1, 'a service without a host row fails')
        w(LINKS, {'links': [], 'service_hosts': {'flush': {'file': 'src/batch.inl', 'probe': 'run_appear(state)', 'why': 'w'}}})
        expect(check(t) == 0, 'a declared host with a live probe passes')
        w(LINKS, {'links': [], 'service_hosts': {'flush': {'file': 'src/batch.inl', 'probe': 'gone()', 'why': 'w'}}})
        expect(check(t) == 1, 'a declared host whose probe vanished fails')
        items[1]['retired'] = True
        items[0]['requires'] = ''
        w('development/installer_map.json', {'items': items})
        w(LINKS, {'links': [], 'service_hosts': {'flush': {'file': 'src/batch.inl', 'probe': 'run_appear(state)', 'why': 'w'}}})
        _, _, found, _ = analyse(t)
        expect(not found, 'a retired key (always off for users) is not a switch link (%s)' % found)
        reg['rows'][0]['wanted'] = 'mod_features.batch'
        reg['subscriptions'] = reg['subscriptions'][:1]
        w('development/module_registry.json', reg)
        w(LINKS, {'links': []})
        _, _, found, _ = analyse(t)
        expect([f['from'] for f in found] == ['prefetch'], 'a host on another switch is found again (%s)' % found)
        w('src/native_core.inl', 'void load(){\n    f.batch = fast;\n    f.prefetch = f.batch;\n}\n')
        _, _, found, _ = analyse(t)
        expect(not found, 'flags set from one value are one switch (f.batch = fast; f.prefetch = f.batch) (%s)' % found)
    print('switch_independence self test %s' % ('passed' if ok else 'FAILED'))
    return 0 if ok else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--root', default=ROOT)
    a = ap.parse_args(argv)
    if a.selftest:
        return selftest()
    return check(a.root, listing=a.list)


if __name__ == '__main__':
    sys.exit(main())
