#!/usr/bin/env python
"""Module manifests of the mod manager (docs/MOD_MANAGER_DESIGN.md, W9-1).

Each module gets development/modules/<id>/module.json. In this stage the central registry (development/features.json and
development/module_registry.json) stays the build input; the manifest is the module-level description used by
tools/mod_compat.py and (next stage) the installer catalog. Nothing here is compiled into a DLL or read at game runtime.

  python -X utf8 tools/gen_module_manifests.py --apply    # write/refresh manifests from the central registry
  python -X utf8 tools/gen_module_manifests.py --check    # every module has a matching manifest (always route)

Standard library only.
"""
import argparse
import fnmatch
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FEATURES = os.path.join(ROOT, 'development', 'features.json')
REGISTRY = os.path.join(ROOT, 'development', 'module_registry.json')
INSTALLER = os.path.join(ROOT, 'development', 'installer_map.json')
OUT_DIR = os.path.join(ROOT, 'development', 'modules')
CATALOG = os.path.join(ROOT, 'development', 'module_catalog.json')
LAYERS = os.path.join(ROOT, 'development', 'module_layers.json')
FOREIGN = os.path.join(ROOT, 'development', 'foreign_hooks.json')
SCHEMA = 3      # 2026-11-16 interop S2: hooks (site, kind, policy, foreign overlaps) and provides/uses
                # 2026-12-23 schema 3 (manifest1223-1): hooks carry the address in the game build the manifest names (address_build),
                # `diagnostic` (only in the diagnostic build, no player has it) and `dynamic` (address known only at run time)


# hook policy (docs/MOD_INTEROP_SPEC.md section 2): what our hook does when the site already holds another module's code
#   chain             takes the current value and calls it (Layout CHAIN_OK, sortie E8 links, window procedures, COM slots)
#   yield             steps aside when a same-function peer is detected (Layout YIELD_IF_PEER without CHAIN_OK)
#   refuse            Layout REFUSE_IF_FOREIGN
#   refuse_if_changed direct patch that needs the original bytes / slot value; otherwise that feature is not installed
#   exclusive         Layout row without chain, yield or refuse flags
def hook_policy(site):
    flags = set(site.get('flags') or [])
    if site['via'] in ('layout', 'layout_self'):
        if site['kind'] == 'com' or 'CHAIN_OK' in flags:
            return 'chain'
        if 'REFUSE_IF_FOREIGN' in flags:
            return 'refuse'
        if 'YIELD_IF_PEER' in flags:
            return 'yield'
        return 'exclusive'
    if site['kind'] == 'wndproc' or (site.get('method') == 'raw_write' and 'CHAIN_OK' in flags) or 'native_sortie_links' in (site.get('src') or ''):
        return 'chain'
    return 'refuse_if_changed'


_HOOKS = None
_GAPS = []       # why the hook lists are not complete (hook_sites fills it)
BUILD = ''       # the current game build, whose addresses the manifests hold


def hook_sites():
    """{module: [hook]} from tools/hook_map.py (address analysis only, no EXE read; deterministic for a source tree)."""
    global _HOOKS, BUILD
    if _HOOKS is not None:
        return _HOOKS
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import hook_map as H
    res = H.analyse(ROOT, nexe=True)
    BUILD = res['mp'].ga.builds[-1]
    # what the hook map could not read is missing in the manifests: never written or accepted as if it were complete
    _GAPS.extend('hook list incomplete: ' + f['msg'] for f in res['findings'] if f['rule'] == 'sites' and f['severity'] == 'error')
    try:
        fmods = {s['id']: s.get('mods') or [s.get('mod')] for s in read(FOREIGN).get('sites', [])}
    except (OSError, ValueError):
        fmods = {}
    over = {}
    for f in res['findings']:
        if f.get('rule') not in ('R5', 'R7') or len(f.get('keys') or []) < 2 or not f.get('sites'):
            continue
        fid = f['keys'][1]
        mods = fmods.get(fid)
        if mods is None:
            continue
        for sid in f['sites']:
            over.setdefault(sid, set()).update(m for m in mods if m)
    feats = read(FEATURES)['modules']
    by_file = {}
    for mid, m in sorted(feats.items(), key=lambda kv: (bool(kv[1].get('hub')), kv[0])):   # a non-hub owner wins over a hub
        if m.get('alias_of'):
            continue
        for rel in m.get('owns', []):
            by_file.setdefault(rel, mid)
    out = {}
    for s in res['mp'].sites:
        if s.get('dll') == 'unreached':
            continue
        if s.get('feature') not in feats or feats[s['feature']].get('alias_of'):
            f = (s.get('src') or '').split(':')[0]
            s = dict(s, feature=by_file.get(f) or next((mid for pat, mid in by_file.items() if '*' in pat and fnmatch.fnmatch(f, pat)), ''))
        h = {'key': s['key'], 'kind': s['kind'], 'via': s['via'], 'dll': s['dll'], 'owner': s.get('owner', ''),
             'len': s.get('len') or 0, 'policy': hook_policy(s), 'src': (s.get('src') or '').split(':')[0]}
        if s['rva'].get(BUILD) is not None:
            h['rva'] = '0x%X' % s['rva'][BUILD]
        if s.get('diag'):
            h['diagnostic'] = True
        if s.get('dynamic'):
            h['dynamic'] = s['dynamic']
        elif 'rva' not in h and s['kind'] not in ('com', 'wndproc', 'winhook'):
            _GAPS.append('hook %s (%s) has no address in build %s and is not declared dynamic' % (s['key'], h['owner'], BUILD))
        if s['id'] in over:
            h['foreign'] = sorted(over[s['id']])
        out.setdefault(s.get('feature') or '', []).append(h)
    for h in out.get('', []):
        _GAPS.append('hook %s of owner %s (%s) belongs to no module: add the owner to hook_owners in features.json' % (h['key'], h['owner'], h['src']))
    for v in out.values():
        v.sort(key=lambda h: (h['key'], h['owner'], h['src']))
    _HOOKS = out
    return out


def services():
    try:
        return read(LAYERS).get('services', {})
    except (OSError, ValueError):
        return {}


def read(path):
    with open(path, encoding='utf-8-sig') as f:
        return json.load(f)


def source_text(rel):
    try:
        with open(os.path.join(ROOT, rel), encoding='utf-8-sig', errors='replace') as f:
            return f.read()
    except OSError:
        return ''


FEATURE_KEY = re.compile(r'feature_key\s*\(\s*config\s*,\s*L"([^"]+)"\s*,\s*L"([^"]+)"')
MOD_SETTING = re.compile(r'mod_setting\s*\(\s*L"([^"]+)"\s*,\s*L"([^"]+)"')
PROFILE_INT = re.compile(r'GetPrivateProfileIntW\s*\(\s*L"([^"]+)"\s*,\s*L"([^"]+)"')
UI_SCOPE = re.compile(r'UiScope[^;()]*\(\s*"([^"]+)"')


def ini_keys(module):
    """(section,key) pairs read by the files this module owns. Hub modules are skipped: they read every key."""
    if module.get('hub'):
        return []
    pairs = []
    for rel in module.get('owns', []):
        if not rel.endswith(('.inl', '.h', '.cpp', '.c')):
            continue
        text = source_text(rel)
        for rx in (FEATURE_KEY, MOD_SETTING, PROFILE_INT):
            for a, b in rx.findall(text):
                if (a, b) not in pairs:
                    pairs.append((a, b))
    return [{'section': a, 'key': b} for a, b in sorted(pairs)]


def ui_owners(module):
    if module.get('hub'):
        return []
    names = []
    for rel in module.get('owns', []):
        if not rel.endswith(('.inl', '.h', '.cpp', '.c')):
            continue
        for name in UI_SCOPE.findall(source_text(rel)):
            if name not in names:
                names.append(name)
    return [{'owner': name, 'entry': ''} for name in sorted(names)]


def module_manifest(mid, features, registry):
    m = features['modules'][mid]
    owns = list(m.get('owns', []))
    owns_set = set(owns)
    installer = []
    try:
        imap = read(INSTALLER)
    except OSError:
        imap = {'items': []}
    for item in imap.get('items', []):
        if item.get('module') == mid:
            installer.append({'section': item['section'], 'key': item['key'],
                              **({'retired': True} if item.get('retired') else {})})
    ini = ini_keys(m)
    for item in installer:
        pair = {'section': item['section'], 'key': item['key']}
        if pair not in ini:
            ini.append(pair)
    ini.sort(key=lambda x: (x['section'], x['key']))
    return {
        'schema': SCHEMA,
        'id': mid,
        'title': mid,
        'host': m.get('dll', ''),
        'build': m.get('build', 'split'),
        'status': m.get('status', 'active'),
        'hub': bool(m.get('hub', False)),
        'alias_of': m.get('alias_of', ''),
        'depends': list(m.get('depends', [])),
        'conflicts': [],
        'owns': owns,
        'sources': list(m.get('sources', [])),
        'tests': list(m.get('tests', [])),
        'hook_owners': list(m.get('hook_owners', [])),
        'checks': list(m.get('tests', [])),
        'ini': ini,
        'installer': {'items': installer},
        'ui': ui_owners(m),
        'provides': sorted(sid for sid, sv in services().items() if sv.get('module') == mid),
        'uses': sorted(({'service': sid, 'soft': bool(u.get('soft'))} for sid, sv in services().items()
                        for u in sv.get('users', []) if u.get('module') == mid), key=lambda u: u['service']),
        'hooks': hook_sites().get(mid, []),
        'registry': {
            'rows': [r for r in registry.get('rows', []) if r.get('module') == mid],
            'subscriptions': [s for s in registry.get('subscriptions', []) if s.get('owner') == mid],
            'unity': [u for u in registry.get('unity', {}).get('entries', []) if u.get('file') in owns_set],
            'flags': [],
        },
        'address_build': BUILD,
        'notes': '',
    }


def manifests(features, registry):
    return {mid: module_manifest(mid, features, registry) for mid in sorted(features['modules'])}


def catalog(data):
    """Machine-readable installer/tool view (no source code or registry rows)."""
    modules = {}
    for mid, m in sorted(data.items()):
        modules[mid] = {k: m[k] for k in ('title', 'host', 'status', 'hub', 'depends', 'conflicts',
                                          'checks', 'ini', 'installer', 'ui', 'provides', 'uses')}
        pol = {}
        for h in m['hooks']:
            pol[h['policy']] = pol.get(h['policy'], 0) + 1
        modules[mid]['hook_policy'] = dict(sorted(pol.items()))
        modules[mid]['foreign_overlap'] = sorted({f for h in m['hooks'] for f in h.get('foreign', [])})
    return {'schema': 2, 'generated_by': 'tools/gen_module_manifests.py', 'modules': modules}


def save_catalog(data):
    with open(CATALOG, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(catalog(data), f, ensure_ascii=False, indent=1)
        f.write('\n')


def matrix(data):
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import mod_compat as C
    return C.foreign_matrix(data, C.load_foreign())


MATRIX = os.path.join(ROOT, 'development', 'compat_matrix.json')


def save_matrix(data):
    with open(MATRIX, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(matrix(data), f, ensure_ascii=False, indent=1)
        f.write('\n')


# ---- the declaration other modders compare with: the common format of the public library (MOD_MANIFEST.md in its docs, schema 2) ----
PUBLIC = os.path.join(ROOT, 'development', 't3ferii.ai-mod.san14mod.json')
PUBLIC_KIND = {'vt': 'vtable', 'call': 'call', 'jump': 'code', 'block': 'code', 'span': 'code', 'bytes': 'code'}
# What the code does when somebody else's value stands there. Layout refuses a site that is not original unless the row says CHAIN_OK
# (native_layout_core.inl install_slot / install_call / install_block), so our own word "exclusive" is a "yield" to others.
PUBLIC_POLICY = {'chain': 'chain', 'yield': 'yield', 'refuse': 'yield', 'refuse_if_changed': 'yield', 'exclusive': 'yield'}


def public_manifest(data):
    with open(os.path.join(ROOT, 'docs', 'RELEASE_NOTES.md'), encoding='utf-8-sig') as f:
        version = re.search(r'^# v(\d[\w.]*)', f.read(), re.M).group(1)          # the notes are written first in every release (PUBLISH.md)
    with open(os.path.join(ROOT, 'tools', 'install_local.py'), encoding='utf-8-sig') as f:
        text = f.read()
    names = dict(re.findall(r"'([\w-]+)':'(\w+\.dll)'", re.search(r'^NAMES=\{(.*?)\}', text, re.M).group(1)))
    dlls = sorted(v for k, v in names.items() if not k.startswith('retired-'))
    dlls += sorted('SAN14F_%s.dll' % os.path.basename(p)[len('package_'):-len('.cpp')] for p in glob.glob(os.path.join(ROOT, 'src', 'package_*.cpp')))
    shipped = [(mid, h) for mid, m in sorted(data.items()) for h in m['hooks'] if not h.get('diagnostic')]     # no player has the others
    tables = min(int(h['rva'], 16) for _m, h in shipped if h['kind'] == 'vt' and h.get('rva'))
    hooks, settings = set(), set()
    for mid, h in shipped:
        policy = PUBLIC_POLICY[h['policy']]
        if h.get('rva'):
            kind = PUBLIC_KIND[h['kind']]
            if kind == 'code' and int(h['rva'], 16) >= tables:
                kind = 'data'
            hooks.add((int(h['rva'], 16), h['len'], kind, policy, mid, ''))
        else:
            hooks.add((0, 0, 'runtime', policy, mid, h['key']))
    for m in data.values():
        settings |= {(i['section'], i['key']) for i in m['ini']}
    with open(os.path.join(ROOT, 'development', 'index_entries.json'), encoding='utf-8') as f:
        entries = ['%s:entry:%d' % (k, n) for k, v in json.load(f).items() if k != '_' for n in v]
    rows = [dict({'feature': f, 'kind': k, 'policy': p}, **({'where': w} if k == 'runtime' else {'rva': '0x%X' % r, 'length': n}))
            for r, n, k, p, f, w in sorted(hooks)]
    return {'$schema': 'https://raw.githubusercontent.com/t3ferii/san14-grand-library/main/schemas/mod-manifest.v2.schema.json',
            'schema': 2, 'id': 't3ferii.ai-mod', 'name': '삼14CE AI교정 모드', 'version': version,
            'homepage': 'https://github.com/t3ferii/san14ce-ai-mod',
            'game': {'exe': 'SAN14CE_KO.exe', 'steam_build': '25953386'}, 'complete': True,
            'files': dlls + ['SAN14_AI_PreviousInput.dll', 'AI_TacticsMod/기능설정.ini', 'AI_TacticsMod/load_list.ini'],
            'hooks': rows,
            'settings': [{'file': 'AI_TacticsMod/기능설정.ini', 'section': s, 'key': k} for s, k in sorted(settings)],
            'resources': ['0002/screenlayout.rdb:bank:%d' % n for n in range(24, 32)]
            + ['0002/kidssystemresource.rdb:bank:30', '0002/rrpreview.rdb:bank:30'] + entries,
            'depends': [], 'conflicts': [], 'provides': [], 'uses': [],
            'off_behavior': '기능마다 기능설정.ini의 스위치로 끈다. 끈 기능은 훅을 걸지 않고 원작 동작으로 돌아간다.',
            'uninstall': '설치 관리자의 해제가 넣은 파일과 화면 자료를 되돌린다.',
            'notes': 'feature는 소스의 모듈 이름이다. 뜻은 docs/MODULES.md에 있다. 소스에서 자동으로 만든다(tools/gen_module_manifests.py). 화면 자료는 bank 24~31 가운데 비어 있는 하나만 쓰고, 다른 모드가 쓰는 bank는 건드리지 않는다. 그래서 이 bank에서만 겹치면 실제로는 피해 갈 수 있다. 같은 entry가 겹치면 한쪽 화면만 나올 수 있다.'}


def dump_public(data):
    """one hook / setting per line: a changed site is one changed line"""
    m = public_manifest(data)
    line = lambda v: json.dumps(v, ensure_ascii=False)
    out = []
    for k, v in m.items():
        if isinstance(v, list) and v:
            out.append(' %s: [\n%s\n ]' % (line(k), ',\n'.join('  ' + line(x) for x in v)))
        else:
            out.append(' %s: %s' % (line(k), line(v)))
    return '{\n' + ',\n'.join(out) + '\n}\n'


def manifest_path(mid):
    return os.path.join(OUT_DIR, mid, 'module.json')


def save(mid, data):
    path = manifest_path(mid)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(data, f, ensure_ascii=False, indent=1)
        f.write('\n')


def load_existing():
    out = {}
    if not os.path.isdir(OUT_DIR):
        return out
    for mid in sorted(os.listdir(OUT_DIR)):
        path = os.path.join(OUT_DIR, mid, 'module.json')
        if os.path.isfile(path):
            out[mid] = read(path)
    return out


def check(features, registry, existing):
    errs = []
    expected = manifests(features, registry)
    errs.extend(sorted(set(_GAPS)))
    for mid in sorted(expected):
        if mid not in existing:
            errs.append('missing manifest: %s' % mid)
        elif existing[mid] != expected[mid]:
            errs.append('manifest differs from the registry: %s' % mid)
    for mid in sorted(set(existing) - set(expected)):
        errs.append('manifest has no module in features.json: %s' % mid)
    try:
        cur = read(CATALOG)
    except (OSError, ValueError):
        cur = None
    if cur != catalog(expected):
        errs.append('module catalog is stale or missing: development/module_catalog.json')
    try:
        curm = read(MATRIX)
    except (OSError, ValueError):
        curm = None
    if curm != matrix(expected):
        errs.append('foreign compat matrix is stale or missing: development/compat_matrix.json')
    try:
        with open(PUBLIC, encoding='utf-8') as f:
            curp = f.read()
    except OSError:
        curp = None
    if curp != dump_public(expected):
        errs.append('the declaration for other modders is stale or missing: development/%s' % os.path.basename(PUBLIC))
    return errs


def main(argv=None):
    ap = argparse.ArgumentParser(description='module manifests (docs/MOD_MANAGER_DESIGN.md)')
    ap.add_argument('--apply', action='store_true', help='write/refresh development/modules/<id>/module.json')
    ap.add_argument('--check', action='store_true', help='verify every manifest matches the central registry')
    a = ap.parse_args(argv)
    features = read(FEATURES)
    registry = read(REGISTRY)
    if a.apply:
        data = manifests(features, registry)
        if _GAPS:
            for e in sorted(set(_GAPS))[:40]:
                print('ERROR', e)
            print('nothing written: %d hook(s) are not declared completely' % len(set(_GAPS)))
            return 1
        for mid, manifest in data.items():
            save(mid, manifest)
        save_catalog(data)
        save_matrix(data)
        with open(PUBLIC, 'w', encoding='utf-8', newline='\n') as f:
            f.write(dump_public(data))
        print('wrote %d manifests under development/modules/, development/module_catalog.json, development/compat_matrix.json and %s' % (len(data), os.path.basename(PUBLIC)))
        return 0
    errs = check(features, registry, load_existing())
    for e in errs[:40]:
        print('ERROR', e)
    print('module manifests: %d modules, %d problem(s)' % (len(features['modules']), len(errs)))
    return 0 if not errs else 1


if __name__ == '__main__':
    sys.exit(main())
