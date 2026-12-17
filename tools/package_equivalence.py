#!/usr/bin/env python
"""Package move equivalence: prove that moving features into SAN14F_<id>.dll packages changed nothing but WHERE the
code lives (docs/PACKAGE_RULES.md section 3, docs/REFACTOR_EQUIVALENCE.md section 5, layer 1).
    python -B -X utf8 tools/package_equivalence.py compare BASE.json NEW.json --moves development/package_moves.json
                                                   [--allow FILE] [--built FILE] [--commits BASE_SHA NEW_SHA]
    python -B -X utf8 tools/package_equivalence.py selftest
BASE and NEW are feature fingerprints (tools/feature_fingerprint.py capture). The moves file says what lives in a package in NEW:
  moves      {"<feature id>": "SAN14F_<id>"}       sites placed by their feature field
  owners     {"<hook owner>": "SAN14F_<id>"}       sites whose feature field is empty (2ef48e54: 175 Convenience sites)
  stays      [{"key", "owner"?, "reason"}]           a site of a moved feature that stays in Convenience (e.g. thunk table)
  converted  [{"key", "owner"?, "set": {...}, "reason"}]   a site whose install changes (e.g. direct patch -> Layout row);
             "set" may change dll, variant, via, method, guard, flags, kind, snap, len; never what is hooked
             (ga, add, key, rva, original, owner, feature). Every stays/converted entry needs a reason and must match a base site.
  renamed    [{"key", "owner"?, "set": {"feature"?, "owner"?}, "reason"}]   a site whose module was split or renamed between the two
             fingerprints (s61a: the save host left merit). Applied first, so the new feature decides the package; only the two labels
             may change. key and owner are the BASE's. Same reason and match rule. Drop the entry when the next base is taken.
Rules (any break fails; exit 1):
  hooks     the base rows, with `dll` and `variant` rewritten from "convenience" to the site's package and the stays/converted
            entries applied, must equal the new rows as a multiset (a duplicate row that disappears fails).
  exports   every base export stays in the SAME DLL (the loader finds functions by DLL name); a package DLL exports exactly
            SAN14FeatureDescribe.
  strings   per variant, base strings of Convenience must be in Convenience or a package; strings of every other DLL must stay in
            that DLL (same literal rule as feature_fingerprint compare).
  packages  a package DLL that no move names fails; a named package missing in a variant fails; SAN14F_diag in the release build
            fails (dev only). Names compare without case (Windows file names). With --built (JSON {"diag": [file names],
            "release": [...]} or one list for both, written by the build) a package DLL in the folder that this build did not
            write fails: an old SAN14F_*.dll left in the folder would otherwise supply the strings the new one lost.
  settings, features, routes: exactly as feature_fingerprint compare.
--allow FILE ({"allow": [key], "reason": {key: text}}) turns a failure into a note for every kind above; each key needs a reason.
--commits BASE_SHA NEW_SHA (2026-12-14, s51 run 12): the string rule uses the source literals of src/ at both commits (git archive),
  as feature_fingerprint compare does for fingerprints captured with --results. Without it, and without one results commit in each
  fingerprint, strings compare as exact runs, and a code change that moves the bytes in front of a literal (float constants,
  unwind data, a stray wide char: 'W:9Noto Sans KR' -> 'W:Noto Sans KR') fails although no literal was lost.
Keys: hook:<row>, exports:<var/dll>, dll:<var/dll>, string:<text>, package:<var/dll>, leftover:<var/dll>, moves:<entry>,
setting:<row>, feature:<id>, route:<step>.
Standard library only. Reads only; writes nothing.
"""
import argparse
import json
import os
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import feature_fingerprint as ff  # noqa: E402

PKG_PREFIX = 'SAN14F_'
DESCRIBE = 'SAN14FeatureDescribe'
HOME = 'SAN14_Convenience.dll'          # packages are cut out of Convenience
DIAG_PKG = 'san14f_diag'                # dev-only package (PACKAGE_RULES): never in release
SETTABLE = ('dll', 'variant', 'via', 'method', 'guard', 'flags', 'kind', 'snap', 'len')
LABELS = ('feature', 'owner')           # what a renamed entry may change


def split_key(k):
    var, name = k.split('/', 1)
    return var, name


def is_pkg_name(name):
    return name.upper().startswith(PKG_PREFIX) and name.lower().endswith('.dll')


def pkg_id(name):
    """'SAN14F_Info.dll' or 'SAN14F_info' -> 'san14f_info' (Windows file names ignore case)."""
    return (name[:-4] if name.lower().endswith('.dll') else name).lower()


def good_target(t):
    return isinstance(t, str) and t.upper().startswith(PKG_PREFIX) and len(t) > len(PKG_PREFIX) and not t.lower().endswith('.dll') \
        and not any(c in t for c in '/\\:. ')


class Result:
    def __init__(self, allow=(), reasons=None):
        self.allow = set(allow)
        self.reasons = reasons or {}
        self.fails, self.notes = [], []

    def fail(self, msg, key):
        if key in self.allow:
            self.notes.append(msg + ' (allowed: %s)' % self.reasons.get(key, ''))
        else:
            self.fails.append(msg)


def matches(entry, s):
    return entry.get('key') == s.get('key') and ('owner' not in entry or entry['owner'] == s.get('owner'))


def read_moves(mv, r):
    moves, owners = mv.get('moves', {}) or {}, mv.get('owners', {}) or {}
    stays, converted = mv.get('stays', []) or [], mv.get('converted', []) or []
    bad = sorted(set(str(v) for v in list(moves.values()) + list(owners.values()) if not good_target(v)))
    if bad:
        r.fail('move target is not a package name (SAN14F_<id>, no .dll): %s' % bad, 'moves:targets')
    renamed = mv.get('renamed', []) or []
    for kind, entries in (('stays', stays), ('converted', converted), ('renamed', renamed)):
        for e in entries:
            if not isinstance(e, dict) or not e.get('key'):
                r.fail('%s entry without key: %r' % (kind, e), 'moves:%s:' % kind)
                continue
            tag = 'moves:%s:%s' % (kind, e['key'])
            if not str(e.get('reason') or '').strip():
                r.fail('%s entry for %s has no reason' % (kind, e['key']), tag)
            if kind != 'stays':
                st, may = e.get('set') or {}, SETTABLE if kind == 'converted' else LABELS
                wrong = sorted(k for k in st if k not in may)
                if not st or wrong:
                    r.fail('%s entry for %s: "set" may change only %s (got %s)' % (kind, e['key'], list(may), sorted(st)), tag)
    return (moves, owners) + tuple([e for e in x if isinstance(e, dict)] for x in (stays, converted, renamed))


def expected_hooks(base, moves, owners, stays, converted, renamed, r):
    used = Counter()
    out = Counter()
    for row, n in Counter(base['hooks']).items():
        s = json.loads(row)
        for i in [i for i, e in enumerate(renamed) if matches(e, s)]:
            used['renamed', i] += n
            s.update({k: v for k, v in (renamed[i].get('set') or {}).items() if k in LABELS})
        target = moves.get(s.get('feature')) if s.get('feature') else owners.get(s.get('owner') or '')
        stay = [i for i, e in enumerate(stays) if matches(e, s)]
        for i in stay:
            used['stays', i] += n
        if target and s.get('dll') == 'convenience' and not stay:
            s['dll'] = s['variant'] = target
        for i, e in enumerate(converted):
            if matches(e, s):
                used['converted', i] += n
                s.update({k: v for k, v in (e.get('set') or {}).items() if k in SETTABLE})
        out[json.dumps(s, sort_keys=True, ensure_ascii=False)] += n
    for kind, entries in (('stays', stays), ('converted', converted), ('renamed', renamed)):
        for i, e in enumerate(entries):
            if not used[kind, i]:
                r.fail('%s entry for %s matches no base hook site (stale or mistyped)' % (kind, e.get('key')), 'moves:%s:%s' % (kind, e.get('key')))
    return out


def check_hooks(base, new, moves, owners, stays, converted, renamed, r):
    exp, got = expected_hooks(base, moves, owners, stays, converted, renamed, r), Counter(new['hooks'])
    for row in sorted(set(exp) | set(got)):
        e, g = exp[row], got[row]
        if e > g:
            r.fail('hook site lost, changed or not moved as expected (%d expected, %d found): %s' % (e, g, row), 'hook:' + row)
        elif g > e:
            r.fail('hook site added, changed or moved without a move entry (%d expected, %d found): %s' % (e, g, row), 'hook:' + row)


def check_exports(base, new, r):
    for k, b in sorted(base['dlls'].items()):
        n = new['dlls'].get(k)
        if n is None:
            continue   # 'dll missing' comes from feature_fingerprint.diff
        lost = sorted(set(b['exports']) - set(n['exports']))
        if lost:
            r.fail('%s lost exports %s (an export stays in its own DLL; the loader looks it up by DLL name)' % (k, lost), 'exports:' + k)
        added = sorted(set(n['exports']) - set(b['exports']))
        if added and not is_pkg_name(split_key(k)[1]):
            r.notes.append('%s added exports %s' % (k, added))
    for k, n in sorted(new['dlls'].items()):
        if is_pkg_name(split_key(k)[1]) and sorted(n['exports']) != [DESCRIBE]:
            r.fail('%s exports %s; a package exports exactly %s' % (k, n['exports'], DESCRIBE), 'exports:' + k)


def check_packages(new, moves, owners, built, r):
    targets = {pkg_id(v): v for v in list(moves.values()) + list(owners.values()) if good_target(v)}
    seen = {}
    variants = sorted({split_key(k)[0] for k in new['dlls']})
    for k in sorted(new['dlls']):
        var, name = split_key(k)
        if not is_pkg_name(name):
            continue
        p = pkg_id(name)
        seen.setdefault(p, set()).add(var)
        if p == DIAG_PKG and var == 'release':
            r.fail('%s: the diag package is dev-only and must not be in the release build' % k, 'package:' + k)
        elif p not in targets:
            r.fail('%s: package DLL that no move names' % k, 'package:' + k)
        elif name[:-4] != targets[p]:
            r.notes.append('%s: file name case differs from the move target %s' % (k, targets[p]))
        if built is not None and name.lower() not in built.get(var, set()):
            r.fail('%s: package DLL in the folder that this build did not write (left over from an earlier build)' % k, 'leftover:' + k)
    for p, t in sorted(targets.items()):
        for var in variants:
            if var in seen.get(p, set()) or (p == DIAG_PKG and var == 'release'):
                continue
            r.fail('%s/%s.dll missing (named by a move)' % (var, t), 'package:%s/%s.dll' % (var, t))
    if built is None and seen:
        r.notes.append('no --built list: a package DLL left in the folder by an earlier build is not detected')


def merge(dlls):
    strings, texts, size = set(), [], 0
    for d in dlls:
        strings.update(d['strings'])
        texts.append(d['text_sha256'])
        size += d['text_bytes']
    return {'exports': [], 'strings': sorted(strings), 'text_sha256': ff.sha('|'.join(texts).encode()), 'text_bytes': size}


def by_home(fp):
    """Convenience and the packages of the same variant become one pseudo DLL; every other DLL stays itself."""
    out, groups = {}, {}
    for k, d in sorted(fp['dlls'].items()):
        var, name = split_key(k)
        if name == HOME or is_pkg_name(name):
            groups.setdefault(var + '/' + HOME, []).append(d)
        else:
            out[k] = dict(d, exports=[])
    for k, ds in groups.items():
        out[k] = merge(ds)
    return out


def compare_fp(base, new, mv, allow=(), literals=None, built=None, reasons=None):
    r = Result(allow, reasons)
    moves, owners, stays, converted, renamed = read_moves(mv, r)
    check_hooks(base, new, moves, owners, stays, converted, renamed, r)
    check_exports(base, new, r)
    check_packages(new, moves, owners, built, r)
    f, n = ff.diff(dict(base, dlls=by_home(base), hooks=[]), dict(new, dlls=by_home(new), hooks=[]), allow, False, literals=literals)
    r.fails += f
    r.notes += [x for x in n if not (HOME in x and 'code bytes changed' in x)]
    return r.fails, r.notes


def read_built(path):
    if not path:
        return None
    v = ff.load(path)
    if isinstance(v, list):
        names = {x.lower() for x in v}
        return {'diag': names, 'release': names}
    return {var: {x.lower() for x in xs} for var, xs in v.items()}


def compare(a):
    mv = ff.load(a.moves) if a.moves else {}
    allow, reasons = [], {}
    if a.allow:
        al = ff.load(a.allow)
        allow, reasons = al.get('allow', []), al.get('reason', {})
        missing = [k for k in allow if not str(reasons.get(k) or '').strip()]
        if missing:
            print('FAIL: allow entries without a reason: %s' % missing)
            return 1
    literals = None
    if a.commits:
        lb, ln = ff.source_literals(a.commits[0]), ff.source_literals(a.commits[1])
        if lb is None or ln is None:
            print('FAIL: source of %s or %s not readable (git archive)' % tuple(a.commits))
            return 1
        literals = {k: lb[k] | ln[k] for k in lb}
    fails, notes = compare_fp(ff.load(a.base), ff.load(a.new), mv, allow, literals=literals, built=read_built(a.built), reasons=reasons)
    for n in notes[:200]:
        print('note: ' + n)
    for f in fails[:300]:
        print('FAIL: ' + f)
    print(json.dumps({'status': 'package_moves_equal' if not fails else 'package_moves_differ', 'failures': len(fails),
                      'notes': len(notes), 'moves': len(mv.get('moves', {}) or {}), 'owner_moves': len(mv.get('owners', {}) or {}),
                      'stays': len(mv.get('stays', []) or []), 'converted': len(mv.get('converted', []) or [])}, ensure_ascii=False))
    return 0 if not fails else 1


# ---- selftest: rows have the shape of build/development/hook_map.json (every key of SITE_KEYS; variant == dll) ----

def _site(ga, feature, dll, owner='o', **over):
    s = {'kind': 'call', 'ga': ga, 'add': 0, 'key': ga, 'rva': {'1a4a447d': 1}, 'len': 5, 'owner': owner, 'feature': feature, 'dll': dll,
         'via': 'direct', 'original': {'ga': 'GA_1', 'rva': {'1a4a447d': 2}}, 'flags': [], 'guard': 'exact', 'method': 'hook_call',
         'snap': False, 'variant': dll}
    s.update(over)
    assert set(s) == set(ff.SITE_KEYS)
    return s


def _dll(exports, strings, sha='a'):
    return {'exports': list(exports), 'strings': list(strings), 'text_sha256': sha, 'text_bytes': 10}


def _fp(dlls, hooks, settings=('a.k=1@m',), routes=None):
    return {'schema': 1, 'dlls': dlls, 'hooks': sorted(json.dumps(h, sort_keys=True) for h in hooks), 'settings': list(settings),
            'features': {'route-display': ['t1'], 'core': ['t0']}, 'routes': routes or {'r/s0': {'status': 'ok', 'checks': 3}}}


CONV_EXPORTS = ['AIInitialize', 'SAN14ConvenienceInitialize']


def _rows(moved):
    pkg = 'SAN14F_info' if moved else 'convenience'
    return [_site('GA_10', 'route-display', pkg), _site('GA_20', 'core', 'convenience'), _site('GA_20', 'core', 'convenience'),
            _site('GA_30', 'route-display', 'layout'), _site('GA_40', '', pkg, owner='diplomacy_intel'),
            _site('GA_50', 'route-display', 'convenience', owner='thunk')]


def _base():
    d = {}
    for v in ('diag', 'release'):
        d[v + '/SAN14_Convenience.dll'] = _dll(CONV_EXPORTS, ['route_display_installed', 'core_ready', 'intel_ready'])
        d[v + '/SAN14_CombatAI.dll'] = _dll(['AIInitialize'], ['combat_ready'])
    return _fp(d, _rows(False))


MOVES = {'moves': {'route-display': 'SAN14F_info'}, 'owners': {'diplomacy_intel': 'SAN14F_info'},
         'stays': [{'key': 'GA_50', 'reason': 'thunk table entry stays in Convenience'}]}


def _moved(*edits):
    d = {}
    for v in ('diag', 'release'):
        d[v + '/SAN14_Convenience.dll'] = _dll(CONV_EXPORTS, ['core_ready'], 'b')
        d[v + '/SAN14_CombatAI.dll'] = _dll(['AIInitialize'], ['combat_ready'])
        d[v + '/SAN14F_info.dll'] = _dll([DESCRIBE], ['route_display_installed', 'intel_ready'], 'c')
    fp = _fp(d, _rows(True))
    for f in edits:
        f(fp)
    return fp


def _row(i, site, *more):
    """Edit: replace (or, with None, drop) row i of the moved hook list; more = further (i, site) pairs."""
    def f(fp):
        rows = _rows(True)
        for j, s in sorted(((i, site),) + more, key=lambda x: -x[0]):
            if s is None:
                rows.pop(j)
            else:
                rows[j] = s
        fp['hooks'] = sorted(json.dumps(h, sort_keys=True) for h in rows)
    return f


def _strings(var, name, add=(), remove=()):
    def f(fp):
        d = fp['dlls'][var + '/' + name]
        d['strings'] = sorted((set(d['strings']) | set(add)) - set(remove))
    return f


def _exports(key, exports):
    return lambda fp: fp['dlls'][key].update(exports=list(exports))


def _add_dll(key, d):
    return lambda fp: fp['dlls'].update({key: d})


def _mv(**kw):
    m = json.loads(json.dumps(MOVES))
    m.update(kw)
    return m


def selftest(_a=None):
    base = _base()
    with_diag = _mv(moves={'route-display': 'SAN14F_info', 'ai-trace': 'SAN14F_diag'})
    layout_row = _site('GA_20', 'core', 'layout', via='layout', method='layout_rows')
    conv_set = {'dll': 'layout', 'variant': 'layout', 'via': 'layout', 'method': 'layout_rows'}
    rename = lambda fp: [fp['dlls'].update({v + '/san14f_info.dll': fp['dlls'].pop(v + '/SAN14F_info.dll')}) for v in ('diag', 'release')]  # noqa: E731
    row0 = 'hook:' + json.dumps(_site('GA_10', 'route-display', 'SAN14F_info'), sort_keys=True)
    cases = [
        # (name, new fingerprint, moves file, extra arguments, expected to pass)
        ('pure move passes', _moved(), MOVES, {}, True),
        ('nothing moved, no moves passes', base, {}, {}, True),
        ('site left in Convenience fails', _moved(_row(0, _site('GA_10', 'route-display', 'convenience'))), MOVES, {}, False),
        ('dll moved but variant left as convenience fails', _moved(_row(0, _site('GA_10', 'route-display', 'SAN14F_info', variant='convenience'))), MOVES, {}, False),
        ('hook address changed fails', _moved(_row(0, _site('GA_11', 'route-display', 'SAN14F_info'))), MOVES, {}, False),
        ('site moved without a move entry fails', _moved(_row(1, _site('GA_20', 'core', 'SAN14F_info'))), MOVES, {}, False),
        ('hook owner changed fails', _moved(_row(0, _site('GA_10', 'route-display', 'SAN14F_info', owner='x'))), MOVES, {}, False),
        ('layout registry row moved fails', _moved(_row(3, _site('GA_30', 'route-display', 'SAN14F_info'))), MOVES, {}, False),
        ('one of two equal rows gone fails', _moved(_row(2, None)), MOVES, {}, False),
        ('owner site left behind fails', _moved(_row(4, _site('GA_40', '', 'convenience', owner='diplomacy_intel'))), MOVES, {}, False),
        ('stays site moved anyway fails', _moved(_row(5, _site('GA_50', 'route-display', 'SAN14F_info', owner='thunk'))), MOVES, {}, False),
        ('stays entry without reason fails', _moved(), _mv(stays=[{'key': 'GA_50'}]), {}, False),
        ('stale stays entry fails', _moved(), _mv(stays=MOVES['stays'] + [{'key': 'GA_99', 'reason': 'r'}]), {}, False),
        ('renamed with reason passes', _moved(_row(0, _site('GA_10', 'labels', 'convenience', owner='label_code'))),
         _mv(renamed=[{'key': 'GA_10', 'set': {'feature': 'labels', 'owner': 'label_code'}, 'reason': 'the module was split'}]), {}, True),
        ('renamed but moved with its old module fails', _moved(_row(0, _site('GA_10', 'labels', 'SAN14F_info'))),
         _mv(renamed=[{'key': 'GA_10', 'set': {'feature': 'labels'}, 'reason': 'r'}]), {}, False),
        ('renamed without reason fails', _moved(_row(0, _site('GA_10', 'labels', 'convenience'))), _mv(renamed=[{'key': 'GA_10', 'set': {'feature': 'labels'}}]), {}, False),
        ('renamed that changes the DLL fails', _moved(), _mv(renamed=[{'key': 'GA_10', 'set': {'dll': 'SAN14F_info'}, 'reason': 'r'}]), {}, False),
        ('stale renamed entry fails', _moved(), _mv(renamed=[{'key': 'GA_99', 'set': {'feature': 'labels'}, 'reason': 'r'}]), {}, False),
        ('converted with reason passes', _moved(_row(1, layout_row, (2, layout_row))),
         _mv(converted=[{'key': 'GA_20', 'set': conv_set, 'reason': 'direct patch became a Layout row'}]), {}, True),
        ('converted without reason fails', _moved(_row(1, layout_row, (2, layout_row))), _mv(converted=[{'key': 'GA_20', 'set': conv_set}]), {}, False),
        ('converted that changes the hooked address fails', _moved(_row(1, _site('GA_21', 'core', 'convenience'), (2, _site('GA_21', 'core', 'convenience')))),
         _mv(converted=[{'key': 'GA_20', 'set': {'ga': 'GA_21'}, 'reason': 'r'}]), {}, False),
        ('string lost in the move fails', _moved(_strings('diag', 'SAN14F_info.dll', remove=['intel_ready'])), MOVES, {}, False),
        ('string moved to CombatAI fails', _moved(_strings('diag', 'SAN14F_info.dll', remove=['intel_ready']),
                                                  _strings('diag', 'SAN14_CombatAI.dll', add=['intel_ready'])), MOVES, {}, False),
        ('AIInitialize gone from Convenience (still in CombatAI) fails',
         _moved(_exports('release/SAN14_Convenience.dll', ['SAN14ConvenienceInitialize'])), MOVES, {}, False),
        ('Convenience export moved to the package fails', _moved(_exports('diag/SAN14_Convenience.dll', ['AIInitialize']),
                                                                 _exports('diag/SAN14F_info.dll', [DESCRIBE, 'SAN14ConvenienceInitialize'])), MOVES, {}, False),
        ('package with an extra export fails', _moved(_exports('diag/SAN14F_info.dll', [DESCRIBE, 'InfoApi'])), MOVES, {}, False),
        ('package without describe fails', _moved(_exports('diag/SAN14F_info.dll', ['Other'])), MOVES, {}, False),
        ('package DLL missing fails', _moved(lambda fp: fp['dlls'].pop('release/SAN14F_info.dll')), MOVES, {}, False),
        ('unnamed package DLL fails', _moved(_add_dll('diag/SAN14F_extra.dll', _dll([DESCRIBE], []))), MOVES, {}, False),
        ('lower-case unnamed package DLL fails', _moved(_add_dll('diag/san14f_extra.dll', _dll([DESCRIBE], []))), MOVES, {}, False),
        ('package file name in other case passes', _moved(rename), MOVES, {}, True),
        ('diag package in the release build fails', _moved(_add_dll('diag/SAN14F_diag.dll', _dll([DESCRIBE], [])),
                                                            _add_dll('release/SAN14F_diag.dll', _dll([DESCRIBE], []))), with_diag, {}, False),
        ('diag package only in the diag build passes', _moved(_add_dll('diag/SAN14F_diag.dll', _dll([DESCRIBE], []))), with_diag, {}, True),
        ('left-over package DLL fails with --built', _moved(), MOVES, {'built': {'diag': {'san14f_info.dll'}, 'release': set()}}, False),
        ('package DLL the build wrote passes with --built', _moved(), MOVES, {'built': {'diag': {'san14f_info.dll'}, 'release': {'san14f_info.dll'}}}, True),
        ('setting changed fails', _moved(lambda fp: fp.update(settings=['a.k=0@m'])), MOVES, {}, False),
        ('check count drop fails', _moved(lambda fp: fp.update(routes={'r/s0': {'status': 'ok', 'checks': 2}})), MOVES, {}, False),
        ('bad move target fails', _moved(), _mv(moves={'route-display': 'info.dll'}), {}, False),
        ('allowed hook difference passes', _moved(_row(0, None)), MOVES, {'allow': [row0]}, True),
        ('allowed export difference passes', _moved(_exports('diag/SAN14F_info.dll', [DESCRIBE, 'InfoApi'])), MOVES,
         {'allow': ['exports:diag/SAN14F_info.dll']}, True),
    ]
    bad = []
    for name, new, mv, kw, ok in cases:
        fails, _ = compare_fp(base, new, mv, **kw)
        if (not fails) != ok:
            bad.append('%s: expected %s, got %s %s' % (name, 'pass' if ok else 'fail', 'pass' if not fails else 'fail', fails[:2]))
    # --commits: the source-literal string rule (moved neighbour bytes and constant runs are not literals; a lost literal still fails)
    lits = {'n': {p for s in ('route_display_installed', 'core_ready', 'intel_ready', 'combat_ready') for p in ff.pieces('n', s)}, 'w': set()}
    base2 = _base()
    for v in ('diag', 'release'):
        base2['dlls'][v + '/SAN14_Convenience.dll']['strings'] = sorted(base2['dlls'][v + '/SAN14_Convenience.dll']['strings'] + ['8@HPXb@r'])
    shifted = _moved(_strings('release', 'SAN14_Convenience.dll', add=['9core_ready'], remove=['core_ready']))
    for name, kw, ok in (('neighbour byte and constant run changed passes with literals', {'literals': lits}, True),
                         ('neighbour byte and constant run changed fails without literals', {}, False)):
        fails, _ = compare_fp(base2, shifted, MOVES, **kw)
        cases.append(name)
        if (not fails) != ok:
            bad.append('%s: expected %s, got %s %s' % (name, 'pass' if ok else 'fail', 'pass' if not fails else 'fail', fails[:2]))
    lost = _moved(_strings('release', 'SAN14_Convenience.dll', remove=['core_ready']))
    cases.append('literal lost fails with literals')
    if not compare_fp(base2, lost, MOVES, literals=lits)[0]:
        bad.append('literal lost fails with literals: expected fail, got pass')
    # feature_fingerprint compare itself also counts equal hook rows (hook_map.json holds rows that become equal once the source position is dropped)
    doubled = dict(base, hooks=base['hooks'] + base['hooks'][:1])
    if not ff.diff(base, doubled)[0] or not ff.diff(doubled, base)[0]:
        bad.append('feature_fingerprint diff: a doubled or vanished equal hook row passed')
    print(json.dumps({'status': 'selftest_passed' if not bad else 'selftest_failed', 'cases': len(cases) + 1, 'bad': bad}, ensure_ascii=False))
    return 0 if not bad else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    c = sub.add_parser('compare')
    c.add_argument('base')
    c.add_argument('new')
    c.add_argument('--moves')
    c.add_argument('--allow')
    c.add_argument('--built')
    c.add_argument('--commits', nargs=2, metavar=('BASE_SHA', 'NEW_SHA'))
    sub.add_parser('selftest')
    a = ap.parse_args(argv)
    return {'compare': compare, 'selftest': selftest}[a.cmd](a)


if __name__ == '__main__':
    sys.exit(main())
