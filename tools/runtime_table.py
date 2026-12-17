"""Layer 6 of package-move equivalence: the runtime registration table (docs/REFACTOR_EQUIVALENCE.md 5.3, 리팩토링 2단계 2026-12-14).

Layers 1-3 read the source and the DLLs; they cannot see who installed first, which state each hook site ended in, which DLL
provides which Host service, or the order the shared lists were filled in the running game. This tool builds that table from the
start-up block (day=-1) of one run in the diagnostic convenience log and compares two tables. Nothing new is logged for it: every
row comes from lines the DLLs already write (Layout's per-hook state events, Host's provider lines, svc_install / svc_ext, the
loader's package_load and path_fast's path_caller_dll).

    python -X utf8 tools/runtime_table.py extract [--log FILE ...] [--session -1] --out TABLE.json
    python -X utf8 tools/runtime_table.py compare BASE.json NEW.json [--moves development/package_moves.json] [--off SAN14F_x.dll ...] [--allow FILE]
    python -X utf8 tools/runtime_table.py selftest

Rows (a log line is `<time> day=<d> thread=<t> <event> army=<a> value=<b> hex=<c>`):
  layout      layout_<state> army=site value=why hex=hash(owner)       -> (site, owner, state, why), compared as a multiset
  host        host_service / host_extension / host_service_conflict / host_service_full army=version value=hash(name) hex=hash(owner)
  svc_install army=list id value=count hex=owner order hash             -> per id, equal count and order hash (save plugin order = id 5)
  svc_ext     army=entries taken value=refused                         (core.* entries packages added through Host, src/core_ext.h)
  packages    package_load army=line value=status hex=hash(file name)  -> the load_list order and each status (src/load_list.h)
  caller_dll  path_caller_dll army=slot value=hash(lower-case file name)
Compare: everything must be equal, counts and order included, except what package_moves.json predicts for a move:
  - each moved package logs package_load status 1 (started); the packages stand in load_list.ini order, which Apply writes in the
    order of $taskPackageModules (distribution/SplitManage.ps1, read here; s55: SAN14F_advisor loads before the older packages);
  - Host gains host_extension rows for the core.* points, and svc_ext's taken grows by exactly that many, refused unchanged;
  - each started moved feature adds one host_extension core.module row owned by its feature id, and Convenience then adds one
    host_service core.runtime row (PACKAGE_RULES 1.6, src/package_rows.h; these are not svc_ext entries); a feature without a table row
    adds a core.stage row instead, or both (s57, PACKAGE_RULES 1.12: SAN14F_modpack); a bundle package
    (s54, SAN14F_perf: several moved features) loads once and adds one such row per moved feature, none missing (PACKAGE_RULES 1.7);
    a feature that joins a package the base run already had (s54d, path-fast) adds only its own row;
    features prepared together in one core.stage entry (s62b, PACKAGE_RULES 1.15: SAN14F_personnel) have one row under one of their ids;
    package_moves.json "stage_of" names that id for the others, and they miss their row only when that one is missing;
  - path_fast gains one caller slot per started package;
  - svc_install count and order hash stay EQUAL: a subscriber that moves keeps its owner name and order, so it lands in the same row.
--off SAN14F_x.dll (the off comparison, tools/off_equivalence.py): that package must not start (status 2 = off, or no line) and
adds nothing. Remaining differences need an --allow entry with a reason: {"allow": [key], "reason": {key: why}}.
Exit 0 equal, 1 differs, 2 usage error or unreadable input.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import log_runs  # noqa: E402

PROJECT = Path(__file__).resolve().parents[1]
LOG_NAMES = ('SAN14_AITactics.old.log', 'SAN14_AITactics.log')
LINE = re.compile(r'^(\S+ \S+) day=(-?\d+) thread=(\d+) (\S+) army=(\d+) value=(\d+)(?: hex=(\d+))?')
APPLY = PROJECT / 'distribution/SplitManage.ps1'
LAYOUT_STATES = ('layout_installed', 'layout_chained', 'layout_yielded', 'layout_refused', 'layout_bypassed', 'layout_removed',
                 'layout_stuck', 'layout_pending')
HOST_EVENTS = ('host_service', 'host_extension', 'host_service_conflict', 'host_service_full')
CORE_POINTS = ('core.map_tick', 'core.domestic_tick', 'core.appear_prefetch', 'core.progress_flush', 'core.overlay', 'core.save_plugin')
STARTED, OFF = 1, 2


def fnv(text: str, lower=False) -> int:
    h = 2166136261
    for ch in text:
        h = ((h ^ ord(ch.lower() if lower else ch)) * 16777619) & 0xFFFFFFFF
    return h


CORE_HASHES = {fnv(p): p for p in CORE_POINTS}
PACKAGE_ROWS, PACKAGE_RUNTIME, RUNTIME_OWNER = ('core.module', 'core.stage'), 'core.runtime', 'convenience'
ROW_HASHES = {fnv(p): p for p in PACKAGE_ROWS}


def runs(lines):
    """Split parsed lines into runs: a run starts where day=-1 follows a game day (or at the first line), or at a second game start
    inside one start-up block (tools/log_runs.py: a start that loaded no save)."""
    return log_runs.split(lines, lambda r: r['day'], lambda r: r['event'], lambda r: r['a'], lambda r: r.get('thread', 0))


def parse_lines(text_lines):
    for line in text_lines:
        m = LINE.match(line)
        if m:
            yield {'day': int(m.group(2)), 'thread': int(m.group(3)), 'event': m.group(4), 'a': int(m.group(5)), 'b': int(m.group(6)),
                   'c': int(m.group(7)) if m.group(7) is not None else 0}


def build(records):
    """Table from the start-up records (day=-1) of one run."""
    layout, host, svc, packages, caller = Counter(), Counter(), {}, [], Counter()
    svc_ext = [0, 0]
    for r in records:
        if r['day'] != -1:
            continue
        e = r['event']
        if e in LAYOUT_STATES:
            layout[(r['a'], r['c'], e, r['b'])] += 1
        elif e in HOST_EVENTS:
            host[(e, r['b'], r['a'], r['c'])] += 1
        elif e == 'svc_install':
            svc[str(r['a'])] = [r['b'], r['c']]
        elif e == 'svc_ext':
            svc_ext = [r['a'], r['b']]
        elif e == 'package_load':
            packages.append([r['a'], r['b'] if r['b'] < 2**31 else r['b'] - 2**32, r['c']])
        elif e == 'path_caller_dll':
            caller[r['b']] += 1
    return {'schema': 1,
            'layout': sorted([list(k) + [n] for k, n in layout.items()]),
            'host': sorted([list(k) + [n] for k, n in host.items()]),
            'svc_install': dict(sorted(svc.items())),
            'svc_ext': svc_ext,
            'packages': packages,
            'caller_dll': sorted([[k, n] for k, n in caller.items()])}


def extract_text(lines, session=-1):
    rs = runs(list(parse_lines(lines)))
    if not rs:
        raise ValueError('no start-up block (day=-1) in the log')
    return build(rs[session])


def _counter(rows, width):
    return Counter({tuple(r[:width]): r[width] for r in rows})


def package_name(v: str) -> str:
    return v if v.lower().endswith('.dll') else v + '.dll'


def load_order(text):
    """Package file names in the order Apply writes load_list.ini ($taskPackageModules of distribution/SplitManage.ps1)."""
    m = re.search(r'^\$taskPackageModules=@\(([^)]*)\)', text, re.M)
    names = re.findall(r"'([^']+)'", m.group(1)) if m else []
    if not names:
        raise ValueError('no $taskPackageModules list')
    return names


def compare(base, new, moves=None, off=(), allow=None, order=()):
    """(code, report). moves: package_moves.json dict; off: package file names that must stay off; order: load_order()."""
    moves = moves or {}
    moved = []
    feature_pkg = {f: package_name(v) for f, v in moves.get('moves', {}).items()}
    for v in list(moves.get('moves', {}).values()) + list(moves.get('owners', {}).values()):
        n = package_name(v)
        if n.lower() not in [m.lower() for m in moved]:
            moved.append(n)
    off = [package_name(o) for o in off]
    allow = allow or {}
    allowed = set(allow.get('allow', []))
    reasons = allow.get('reason', {})
    problems, notes, used = [], [], set()

    def problem(key, text):
        if key in allowed:
            used.add(key)
            notes.append('allowed %s: %s (%s)' % (key, text, reasons.get(key, '')))
        else:
            problems.append({'key': key, 'what': text})

    for key in allowed:
        if not reasons.get(key):
            problems.append({'key': key, 'what': 'allow entry without a reason'})
    if base.get('schema') != 1 or new.get('schema') != 1:
        return 2, {'status': 'runtime_table_unreadable', 'problems': ['schema is not 1']}
    # layout: one multiset, never changed by a move (owners keep their names)
    bl, nl = _counter(base['layout'], 4), _counter(new['layout'], 4)
    for k in sorted(set(bl) | set(nl)):
        if bl[k] != nl[k]:
            problem('layout:%X:%08X' % (k[0], k[1]), 'site %X owner %08X %s why %d: base %d, new %d' % (k[0], k[1], k[2], k[3], bl[k], nl[k]))
    # packages: base rows, then the moved packages started (moves order); off packages not started
    def pkg_seq(rows):
        return [(r[2], r[1]) for r in rows]
    expect = pkg_seq(base['packages'])
    started_moves = [p for p in moved if p.lower() not in [o.lower() for o in off]]
    base_names = {r[2] for r in base['packages']}
    for p in started_moves:
        if fnv(p) not in base_names:
            expect.append((fnv(p), STARTED))
    rank = {fnv(n): i for i, n in enumerate(order)}
    expect.sort(key=lambda r: rank.get(r[0], len(rank)))   # stable: without an order, base rows first and then the moves order
    got = pkg_seq(new['packages'])
    off_hashes = {fnv(o) for o in off}
    for h, st in got:
        if h in off_hashes and st == STARTED:
            problem('package:%08X' % h, 'package %08X should be off but started' % h)
    got_cmp = [(h, st) for h, st in got if not (h in off_hashes and st == OFF)]
    expect = [(h, st) for h, st in expect if not (h in off_hashes and st == OFF)]
    if got_cmp != expect:
        problem('packages', 'package_load rows %s, expected %s' % (got_cmp, expect))
    # svc_install: equal per list (count and order hash)
    for k in sorted(set(base['svc_install']) | set(new['svc_install']), key=int):
        a, b = base['svc_install'].get(k), new['svc_install'].get(k)
        if a != b:
            problem('svc_install:%s' % k, 'list %s: base %s, new %s (count, order hash)' % (k, a, b))
    # host: equal except new core.* extension entries when packages were moved in
    bh, nh = _counter(base['host'], 4), _counter(new['host'], 4)
    core_new = 0
    # package rows: one core.module or core.stage entry (or one of each) per started moved feature (owner = feature id), then core.runtime from Convenience
    started_lower = [p.lower() for p in started_moves]
    row_owners = {fnv(f): f for f, p in feature_pkg.items() if p.lower() in started_lower}
    rows_new, row_seen = 0, set()
    for k in list(set(bh) | set(nh)):
        d = nh[k] - bh[k]
        if k[0] == 'host_extension' and k[1] in ROW_HASHES and k[3] in row_owners and d == 1:
            rows_new += 1
            row_seen.add(row_owners[k[3]])
            notes.append('package row: %s from %s (+1)' % (ROW_HASHES[k[1]], row_owners[k[3]]))
            bh[k] += 1
    # s54 (bundle packages): a package that added a row for one of its moved features adds one for each of them
    in_base = {f for f in feature_pkg for k in base['host'] if k[0] == 'host_extension' and k[1] in ROW_HASHES and k[3] == fnv(f)}
    # s60a: a moved feature that never had a table row (army-label) has its core.* list entries only, under its row name (feature id with _)
    listed = {f for f in feature_pkg for rows in (base['host'], new['host']) for k in rows
              if k[0] == 'host_extension' and k[1] in CORE_HASHES and k[3] == fnv(f.replace('-', '_'))}
    with_rows = {feature_pkg[g].lower() for g in row_seen | in_base}
    stage_of = {f: g for f, g in moves.get('stage_of', {}).items() if feature_pkg.get(f) == feature_pkg.get(g)}   # s62b
    listed |= {f for f, g in stage_of.items() if g in row_seen or g in in_base}
    for f, pk in sorted(feature_pkg.items()):
        if f not in row_seen and f not in in_base and f not in listed and pk.lower() in started_lower and pk.lower() in with_rows:
            problem('package_row:%s' % f, 'package %s added rows for its other moved features but none for %s' % (pk, f))
    if rows_new:
        k = next((k for k in set(bh) | set(nh) if k[0] == 'host_service' and k[1] == fnv(PACKAGE_RUNTIME) and k[3] == fnv(RUNTIME_OWNER)), None)
        if k is not None and nh[k] - bh[k] == 1:
            notes.append('package runtime: %s from %s (+1)' % (PACKAGE_RUNTIME, RUNTIME_OWNER))
            bh[k] += 1
    for k in sorted(set(bh) | set(nh)):
        d = nh[k] - bh[k]
        if d > 0 and k[0] == 'host_extension' and k[1] in CORE_HASHES and started_moves:
            core_new += d
            notes.append('package entry: %s from owner %08X (+%d)' % (CORE_HASHES[k[1]], k[3], d))
        elif d:
            problem('host:%s:%08X:%08X' % (k[0], k[1], k[3]), '%s name %08X v%d owner %08X: base %d, new %d' % (k[0], k[1], k[2], k[3], bh[k], nh[k]))
    want_ext = [base['svc_ext'][0] + core_new, base['svc_ext'][1]]
    if new['svc_ext'] != want_ext:
        problem('svc_ext', 'svc_ext (taken, refused) %s, expected %s' % (new['svc_ext'], want_ext))
    # caller_dll: base plus one slot per started package
    bc, nc = _counter(base['caller_dll'], 1), _counter(new['caller_dll'], 1)
    for p in started_moves:
        bc[(fnv(p, lower=True),)] += 1 if fnv(p) not in base_names else 0
    for k in sorted(set(bc) | set(nc)):
        if bc[k] != nc[k]:
            problem('caller_dll:%08X' % k[0], 'path_caller_dll %08X: expected %d, new %d' % (k[0], bc[k], nc[k]))
    for key in sorted(allowed - used):
        notes.append('unused allow entry %s' % key)
    code = 1 if problems else 0
    return code, {'status': ('runtime_table_equal', 'runtime_table_differs')[code], 'moved_packages': moved, 'off': off,
                  'problems': problems, 'notes': notes}


def default_logs():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from san14_paths import GAME
    return [GAME / n for n in LOG_NAMES]


def read_logs(paths):
    lines = []
    for p in paths:
        p = Path(p)
        if p.exists():
            lines += p.read_text(encoding='utf-8', errors='replace').splitlines()
    return lines


# ---- selftest: real log line shapes ----

def _line(event, a, b, c=0, day=-1):
    return '2026-12-14 10:00:00 day=%d thread=1 %s army=%d value=%d hex=%d' % (day, event, a, b, c)


def _base_log(extra=(), svc=None, packages=(), callers=()):
    svc = svc or {1: (12, 111), 4: (8, 222), 5: (9, 333)}
    lines = ['2026-12-13 09:00:00 day=-1 thread=1 old_run army=0 value=0 hex=0', _line('layout_installed', 0x100, 0, 7, day=5),
             _line('host_initialized', 1, 1, fnv('host'))]
    lines += [_line('layout_installed', 0x1148, 0, fnv('quick')), _line('layout_chained', 0x2200, 0, fnv('merit')),
              _line('layout_refused', 0x3300, 4, fnv('region_officers')),
              _line('host_service', 1, fnv('features.state'), fnv('convenience')),
              _line('host_service', 1, fnv('terrain.edit'), fnv('convenience'))]
    for i, (name, status) in enumerate(packages, 1):
        lines.append(_line('package_load', i, status & 0xFFFFFFFF, fnv(name)))
    lines += list(extra)
    for k, (n, h) in svc.items():
        lines.append(_line('svc_install', k, n, h))
    for i, name in enumerate(callers, 5):
        lines.append(_line('path_caller_dll', i, fnv(name, lower=True), 0))
    lines.append(_line('map_day', 0, 0, 0, day=0))
    return lines


def selftest(_a=None):
    cases, bad = 0, []

    def expect(name, code, b, n, **kw):
        nonlocal cases
        cases += 1
        got, rep = compare(extract_text(b), extract_text(n), **kw)
        if got != code:
            bad.append({'case': name, 'want': code, 'got': got, 'report': rep})
        return rep

    moves = {'moves': {'caravan-stay': 'SAN14F_caravan_stay'}}
    base = _base_log()
    expect('same log', 0, base, base)
    t = extract_text(['x'] + base + base[1:])
    cases += 1
    if t != extract_text(base):
        bad.append({'case': 'last run is taken'})
    # refactor-ingame-result-7: a start that loaded no save, then the played start; one start-up block in the log (tools/log_runs.py)
    title = [l.replace('thread=1 ', 'thread=9 ') for l in _base_log(packages=[('SAN14F_perf.dll', 1)])[2:-1]]
    played = [l.replace('thread=1 ', 'thread=2 ') for l in _base_log(packages=[('SAN14F_perf.dll', 1)])[2:]]
    cases += 1
    if extract_text(base[:2] + title + played) != extract_text(base[:2] + played) or len(runs(list(parse_lines(title + played)))) != 2:
        bad.append({'case': 'a start without a save day is its own run'})
    cases += 1
    if extract_text(base)['layout'] != sorted([[0x1148, fnv('quick'), 'layout_installed', 0, 1], [0x2200, fnv('merit'), 'layout_chained', 0, 1],
                                               [0x3300, fnv('region_officers'), 'layout_refused', 4, 1]]):
        bad.append({'case': 'only day=-1 rows, keyed by site and owner'})
    expect('layout state changed', 1, base, base[:3] + [_line('layout_chained', 0x1148, 0, fnv('quick'))] + _base_log()[4:])
    expect('layout row lost', 1, base, [l for l in base if 'layout_refused' not in l])
    expect('layout owner changed', 1, base, [l.replace('hex=%d' % fnv('merit'), 'hex=%d' % fnv('merit2')) for l in base])
    expect('layout row doubled', 1, base, base[:4] + [base[3]] + base[4:])
    expect('svc count changed', 1, base, _base_log(svc={1: (13, 111), 4: (8, 222), 5: (9, 333)}))
    expect('svc order hash changed', 1, base, _base_log(svc={1: (12, 112), 4: (8, 222), 5: (9, 333)}))
    expect('save plugin order changed', 1, base, _base_log(svc={1: (12, 111), 4: (8, 222), 5: (9, 334)}))
    expect('svc list lost', 1, base, _base_log(svc={1: (12, 111), 4: (8, 222)}))
    expect('host provider changed', 1, base, [l.replace('hex=%d' % fnv('convenience'), 'hex=%d' % fnv('other'), 1) for l in base])
    # a move: package started, core.* entry through Host, svc_ext +1, caller slot +1, svc_install unchanged
    pkg = 'SAN14F_caravan_stay.dll'
    ext = [_line('host_extension', 1, fnv('core.map_tick'), fnv('caravan_stay')), _line('svc_ext', 1, 0, 0)]
    moved = _base_log(extra=ext, packages=[(pkg, 1)], callers=[pkg])
    expect('a predicted move', 0, base, moved, moves=moves)
    expect('a move without moves file', 1, base, moved)
    expect('moved package failed to start', 1, base, _base_log(extra=ext, packages=[(pkg, -8)], callers=[pkg]), moves=moves)
    expect('moved package missing', 1, base, _base_log(extra=ext, callers=[pkg]), moves=moves)
    expect('svc_ext count off', 1, base, _base_log(extra=[ext[0], _line('svc_ext', 2, 0, 0)], packages=[(pkg, 1)], callers=[pkg]), moves=moves)
    expect('svc_ext refused', 1, base, _base_log(extra=[ext[0], _line('svc_ext', 1, 1, 0)], packages=[(pkg, 1)], callers=[pkg]), moves=moves)
    expect('non-core extension', 1, base, _base_log(extra=[_line('host_extension', 1, fnv('title.menu'), fnv('x')), _line('svc_ext', 1, 0, 0)],
                                                     packages=[(pkg, 1)], callers=[pkg]), moves=moves)
    expect('caller slot missing', 1, base, _base_log(extra=ext, packages=[(pkg, 1)]), moves=moves)
    expect('svc_install moved row changed order', 1, base,
           _base_log(extra=ext, packages=[(pkg, 1)], callers=[pkg], svc={1: (12, 999), 4: (8, 222), 5: (9, 333)}), moves=moves)
    two = {'moves': {'caravan-stay': 'SAN14F_caravan_stay', 'name-lookup': 'SAN14F_name_lookup.dll'}}
    p2 = 'SAN14F_name_lookup.dll'
    ok2 = _base_log(extra=[ext[0], _line('svc_ext', 1, 0, 0)], packages=[(pkg, 1), (p2, 1)], callers=[pkg, p2])
    expect('two packages in moves order', 0, base, ok2, moves=two)
    expect('two packages swapped', 1, base, _base_log(extra=[ext[0], _line('svc_ext', 1, 0, 0)], packages=[(p2, 1), (pkg, 1)], callers=[pkg, p2]), moves=two)
    # package rows (s51): core.module from the moved feature id, core.runtime from Convenience, svc_ext unchanged
    prow = [_line('host_extension', 1, fnv('core.module'), fnv('caravan-stay')), _line('host_service', 1, fnv('core.runtime'), fnv('convenience'))]
    expect('package row and runtime', 0, base, _base_log(extra=prow, packages=[(pkg, 1)], callers=[pkg]), moves=moves)
    expect('package runtime without a row', 1, base, _base_log(extra=prow[1:], packages=[(pkg, 1)], callers=[pkg]), moves=moves)
    expect('package row from another owner', 1, base,
           _base_log(extra=[_line('host_extension', 1, fnv('core.module'), fnv('name-lookup')), prow[1]], packages=[(pkg, 1)], callers=[pkg]), moves=moves)
    expect('package row twice', 1, base, _base_log(extra=[prow[0], prow[0], prow[1]], packages=[(pkg, 1)], callers=[pkg]), moves=moves)
    expect('runtime from another provider', 1, base,
           _base_log(extra=[prow[0], _line('host_service', 1, fnv('core.runtime'), fnv('layout'))], packages=[(pkg, 1)], callers=[pkg]), moves=moves)
    expect('package row while off', 1, base, _base_log(extra=prow, packages=[(pkg, 2)]), moves=moves, off=[pkg])
    # a bundle package (s54, SAN14F_perf): one package_load, one core.module entry per moved module (owner = module id), one core.runtime
    bundle = {'moves': {'rank-fast': 'SAN14F_perf', 'appear-batch': 'SAN14F_perf'}}
    pp = 'SAN14F_perf.dll'
    brow = [_line('host_extension', 1, fnv('core.module'), fnv('rank-fast')), _line('host_extension', 1, fnv('core.module'), fnv('appear-batch')),
            _line('host_service', 1, fnv('core.runtime'), fnv('convenience'))]
    expect('bundle: a row per moved module', 0, base, _base_log(extra=brow, packages=[(pp, 1)], callers=[pp]), moves=bundle)
    expect('bundle: one module row missing', 1, base, _base_log(extra=brow[1:], packages=[(pp, 1)], callers=[pp]), moves=bundle)
    expect('bundle: rows under the package id', 1, base,
           _base_log(extra=[_line('host_extension', 1, fnv('core.module'), fnv('perf'))] * 2 + brow[2:], packages=[(pp, 1)], callers=[pp]), moves=bundle)
    expect('bundle: loaded twice', 1, base, _base_log(extra=brow, packages=[(pp, 1), (pp, 1)], callers=[pp]), moves=bundle)
    # s60a: a moved feature with list entries only (no table row), next to one with a row; without its entries it is missing
    info = {'moves': {'damage-preview': 'SAN14F_info', 'army-label': 'SAN14F_info'}}
    ip = 'SAN14F_info.dll'
    irow = [_line('host_extension', 1, fnv('core.module'), fnv('damage-preview')), _line('host_service', 1, fnv('core.runtime'), fnv('convenience')),
            _line('host_extension', 1, fnv('core.map_tick'), fnv('army_label')), _line('svc_ext', 1, 0, 0)]
    expect('list entries only', 0, base, _base_log(extra=irow, packages=[(ip, 1)], callers=[ip]), moves=info)
    expect('list entries only: none there', 1, base, _base_log(extra=irow[:2], packages=[(ip, 1)], callers=[ip]), moves=info)
    # s57: features prepared and published by the convenience module itself (core.stage), one of them with a table row as well
    staged = {'moves': {'modpack-v16': 'SAN14F_modpack', 'traits9-captive': 'SAN14F_modpack'}}
    sp = 'SAN14F_modpack.dll'
    srow = [_line('host_extension', 1, fnv('core.stage'), fnv('modpack-v16')), _line('host_extension', 1, fnv('core.stage'), fnv('traits9-captive')),
            _line('host_extension', 1, fnv('core.module'), fnv('traits9-captive')), _line('host_service', 1, fnv('core.runtime'), fnv('convenience'))]
    expect('stage rows and a module row', 0, base, _base_log(extra=srow, packages=[(sp, 1)], callers=[sp]), moves=staged)
    expect('stage rows: one feature has none', 1, base, _base_log(extra=srow[1:], packages=[(sp, 1)], callers=[sp]), moves=staged)
    expect('stage row twice', 1, base, _base_log(extra=srow + srow[:1], packages=[(sp, 1)], callers=[sp]), moves=staged)
    expect('stage row from a feature that did not move', 1, base,
           _base_log(extra=srow + [_line('host_extension', 1, fnv('core.stage'), fnv('trait-hover'))], packages=[(sp, 1)], callers=[sp]), moves=staged)
    # s62b: one core.stage entry for several moved features (SAN14F_personnel)
    shared = {'moves': {'personnel': 'SAN14F_personnel', 'injury': 'SAN14F_personnel', 'recruitment': 'SAN14F_personnel'},
              'stage_of': {'injury': 'personnel', 'recruitment': 'personnel'}}
    hp = 'SAN14F_personnel.dll'
    hrow = [_line('host_extension', 1, fnv('core.stage'), fnv('personnel')), _line('host_service', 1, fnv('core.runtime'), fnv('convenience')),
            _line('host_extension', 1, fnv('core.domestic_tick'), fnv('injury')), _line('svc_ext', 1, 0, 0)]
    expect('one stage for several features', 0, base, _base_log(extra=hrow, packages=[(hp, 1)], callers=[hp]), moves=shared)
    expect('one stage for several features: not declared', 1, base, _base_log(extra=hrow, packages=[(hp, 1)], callers=[hp]), moves={'moves': shared['moves']})
    expect('one stage for several features: the stage row twice', 1, base, _base_log(extra=hrow + hrow[:1], packages=[(hp, 1)], callers=[hp]), moves=shared)
    other = {'moves': dict(shared['moves'], awards='SAN14F_personnel'), 'stage_of': dict(shared['stage_of'], awards='domestic')}
    expect('one stage for several features: its owner did not move', 1, base, _base_log(extra=hrow, packages=[(hp, 1)], callers=[hp]), moves=other)
    # s55: a feature joins a package the base already has, and a new package stands first in load_list.ini (Apply's order)
    grown = {'moves': dict(bundle['moves'], **{'path-fast': 'SAN14F_perf', 'domestic-shortcut': 'SAN14F_advisor'})}
    had = _base_log(extra=brow, packages=[(pp, 1)], callers=[pp])
    adv = 'SAN14F_advisor.dll'
    more = [_line('host_extension', 1, fnv('core.module'), fnv('path-fast')), _line('host_extension', 1, fnv('core.module'), fnv('domestic-shortcut'))]
    apply_order = load_order("$x=1\n$taskPackageModules=@('SAN14F_advisor.dll','SAN14F_perf.dll')\n")
    s55 = _base_log(extra=brow + more, packages=[(adv, 1), (pp, 1)], callers=[pp, adv])
    expect('grown: new package first in the load list', 0, had, s55, moves=grown, order=apply_order)
    expect('grown: load list out of Apply order', 1, had, _base_log(extra=brow + more, packages=[(pp, 1), (adv, 1)], callers=[pp, adv]),
           moves=grown, order=apply_order)
    expect('grown: the joining feature has no row', 1, had, _base_log(extra=brow + more[1:], packages=[(adv, 1), (pp, 1)], callers=[pp, adv]),
           moves=grown, order=apply_order)
    expect('grown: a base row is gone', 1, had, _base_log(extra=brow[1:] + more, packages=[(adv, 1), (pp, 1)], callers=[pp, adv]),
           moves=grown, order=apply_order)
    # off comparison: the package is listed off (or absent) and adds nothing
    expect('off: listed as off', 0, base, _base_log(packages=[(pkg, 2)]), moves=moves, off=[pkg])
    expect('off: not listed', 0, base, base, moves=moves, off=[pkg])
    expect('off: started anyway', 1, base, moved, moves=moves, off=[pkg])
    expect('off: left a caller slot', 1, base, _base_log(packages=[(pkg, 2)], callers=[pkg]), moves=moves, off=[pkg])
    # allow: with a reason it passes, without one it fails
    changed = _base_log(svc={1: (13, 111), 4: (8, 222), 5: (9, 333)})
    rep = expect('allowed with reason', 0, base, changed, allow={'allow': ['svc_install:1'], 'reason': {'svc_install:1': 'test'}})
    if not any('allowed svc_install:1' in n for n in rep['notes']):
        bad.append({'case': 'allowed difference is reported as a note'})
    expect('allow without reason', 1, base, changed, allow={'allow': ['svc_install:1']})
    rep = expect('unused allow is a note', 0, base, base, allow={'allow': ['svc_install:9'], 'reason': {'svc_install:9': 'x'}})
    if not any('unused allow' in n for n in rep['notes']):
        bad.append({'case': 'unused allow entry noted'})
    cases += 1
    try:
        extract_text(['no log lines here'])
        bad.append({'case': 'empty log refused'})
    except ValueError:
        pass
    cases += 1
    if fnv('a') != 0xE40C292C or fnv('') != 2166136261 or fnv('AbC', lower=True) != fnv('abc'):
        bad.append({'case': 'fnv-1a as Layout and path_fast hash'})
    print(json.dumps({'status': 'selftest_failed' if bad else 'selftest_passed', 'cases': cases, 'bad': bad}, ensure_ascii=False))
    return 1 if bad else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    e = sub.add_parser('extract')
    e.add_argument('--log', action='append', help='convenience log files, oldest first (default: the game folder logs)')
    e.add_argument('--session', type=int, default=-1)
    e.add_argument('--out', required=True)
    c = sub.add_parser('compare')
    c.add_argument('base')
    c.add_argument('new')
    c.add_argument('--moves', default=str(PROJECT / 'development/package_moves.json'))
    c.add_argument('--off', action='append', default=[])
    c.add_argument('--allow')
    sub.add_parser('selftest')
    a = ap.parse_args(argv)
    if a.cmd == 'selftest':
        return selftest()
    try:
        if a.cmd == 'extract':
            table = extract_text(read_logs(a.log or default_logs()), a.session)
            Path(a.out).write_text(json.dumps(table, indent=1) + '\n', encoding='utf-8')
            print(json.dumps({'status': 'runtime_table_written', 'out': a.out, 'layout': len(table['layout']), 'host': len(table['host']),
                              'svc_install': len(table['svc_install']), 'packages': len(table['packages'])}))
            return 0
        base = json.loads(Path(a.base).read_text(encoding='utf-8'))
        new = json.loads(Path(a.new).read_text(encoding='utf-8'))
        moves = json.loads(Path(a.moves).read_text(encoding='utf-8')) if a.moves and Path(a.moves).exists() else {}
        allow = json.loads(Path(a.allow).read_text(encoding='utf-8')) if a.allow else None
        order = load_order(APPLY.read_text(encoding='utf-8-sig'))
    except (OSError, ValueError, IndexError) as x:
        print(json.dumps({'status': 'runtime_table_unreadable', 'error': str(x)}))
        return 2
    code, rep = compare(base, new, moves, a.off, allow, order)
    print(json.dumps(rep, ensure_ascii=False))
    return code


if __name__ == '__main__':
    sys.exit(main())
