"""Off comparison for feature packages (docs/REFACTOR_EQUIVALENCE.md 5, 리팩토링 2단계 2026-12-14).

Rule: a run of the moved build with the package taken out of AI_TacticsMod\\load_list.ini (=0 or no line) must match a run of the
build before the move with that feature's switch off. Both runs are diagnostic builds played the same way (docs/RUNTIME_SMOKE.md),
ideally from the same twin save. This tool reads the two runs' convenience logs (and, if given, their AI trace CSVs) and checks:

  1. runtime table (layer 6, tools/runtime_table.py) in off mode: equal, the package never started and added nothing;
  2. start-up events (layer 4): every `*_installed`-style start event (runtime_smoke's START_EVENTS, timing counters skipped) occurs
     the same number of times with the same first number in both runs;
  3. failure signals: no failure-looking event (runtime_smoke's FAIL) that is new or more than twice as frequent in the moved run;
  4. activity: an event logged at least 3 times in the first N game days of one run occurs in the other run's first N days;
  5. same-save AI trace (layer 5, tools/trace_equivalence.py judge) when --base-trace / --new-trace are given.

    python -X utf8 tools/off_equivalence.py compare --package SAN14F_x.dll --base-log OLD.log [--base-log ...] --new-log NEW.log [...]
        [--base-session -1] [--new-session -1] [--days 30] [--base-trace A.csv --new-trace B.csv [--noise C.csv] --trace-days N]
        [--allow FILE]
    python -X utf8 tools/off_equivalence.py selftest

--allow takes {"allow": [key], "reason": {key: why}} with the runtime table's keys and start:<event>, fail:<event>, activity:<event>.
Exit 0 equal, 1 differs, 2 undecidable (trace) or unreadable input.
"""
from __future__ import annotations

import argparse
import json
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import runtime_table as rt  # noqa: E402
from runtime_smoke import FAIL, PROFILE, START_EVENTS, MIN_ACTIVITY  # noqa: E402

LOADER_ROWS = ('package_load', 'path_caller_dll', 'svc_ext')   # judged by the runtime table, not as start events


def run_of(lines, session=-1):
    rs = rt.runs(list(rt.parse_lines(lines)))
    if not rs:
        raise ValueError('no start-up block (day=-1) in the log')
    return rs[session]


def start_events(run):
    c = Counter()
    for r in run:
        e = r['event']
        if r['day'] == -1 and START_EVENTS.search(e) and not PROFILE.search(e) and e not in LOADER_ROWS:
            c[(e, r['a'])] += 1
    return c


def failures(run):
    return Counter(r['event'] for r in run if FAIL.search(r['event']) and not PROFILE.search(r['event']))


def activity(run, days):
    first = min((r['day'] for r in run if r['day'] >= 0), default=None)
    if first is None:
        return Counter()
    return Counter(r['event'] for r in run if first <= r['day'] < first + days and not PROFILE.search(r['event']))


def compare_runs(base_run, new_run, packages, days=30, allow=None, trace=None):
    allow = allow or {}
    allowed, reasons = set(allow.get('allow', [])), allow.get('reason', {})
    own = ('start', 'fail', 'activity')
    table_allow = {'allow': [k for k in allowed if k.split(':')[0] not in own], 'reason': reasons}
    code, table = rt.compare(rt.build(base_run), rt.build(new_run), {'moves': {p: p for p in packages}}, packages, table_allow)
    problems, notes, used = list(table['problems']), list(table['notes']), set()

    def problem(key, text):
        if key in allowed:
            used.add(key)
            notes.append('allowed %s: %s (%s)' % (key, text, reasons.get(key, '')))
        else:
            problems.append({'key': key, 'what': text})

    for key in sorted(allowed):
        if key.split(':')[0] in own and not reasons.get(key):
            problems.append({'key': key, 'what': 'allow entry without a reason'})
    bs, ns = start_events(base_run), start_events(new_run)
    for k in sorted(set(bs) | set(ns)):
        if bs[k] != ns[k]:
            problem('start:%s' % k[0], '%s army=%d: base %d, new %d' % (k[0], k[1], bs[k], ns[k]))
    bf, nf = failures(base_run), failures(new_run)
    for e in sorted(nf):
        if nf[e] > 2 * bf[e] and (bf[e] == 0 or nf[e] - bf[e] >= MIN_ACTIVITY):
            problem('fail:%s' % e, '%s: base %d, new %d' % (e, bf[e], nf[e]))
    ba, na = activity(base_run, days), activity(new_run, days)
    for e in sorted(set(ba) | set(na)):
        if (ba[e] >= MIN_ACTIVITY and not na[e]) or (na[e] >= MIN_ACTIVITY and not ba[e]):
            problem('activity:%s' % e, '%s in the first %d days: base %d, new %d' % (e, days, ba[e], na[e]))
    rep = {'packages': packages, 'days': days, 'runtime_table': table['status']}
    undecidable = False
    if trace is not None:
        tcode, trep = trace
        rep['trace'] = trep
        if tcode == 1:
            problems.append({'key': 'trace', 'what': '; '.join(trep.get('differs', []))})
        elif tcode == 2:
            undecidable = True
    for key in sorted(allowed - used):
        if key.split(':')[0] in own:
            notes.append('unused allow entry %s' % key)
    out = 1 if problems else (2 if undecidable else 0)
    rep.update(status=('off_equal', 'off_differs', 'off_undecidable')[out], problems=problems, notes=notes)
    return out, rep


# ---- selftest ----

def _log(start=(), days=None, packages=()):
    lines = [rt._line('host_initialized', 1, 1, rt.fnv('host')), rt._line('merit_installed', 3, 77), rt._line('layout_installed', 0x1148, 0, rt.fnv('quick')),
             rt._line('terrain_wall_x', 1, 9)]
    for i, (name, status) in enumerate(packages, 1):
        lines.append(rt._line('package_load', i, status & 0xFFFFFFFF, rt.fnv(name)))
    lines += [rt._line(e, a, 0) for e, a in start]
    lines.append(rt._line('svc_install', 1, 12, 111))
    for d, events in (days or {0: ['ai_turn'] * 4, 1: ['ai_turn'] * 4}).items():
        lines += [rt._line(e, 0, 0, 0, day=d) for e in events]
    return lines


def selftest(_a=None):
    cases, bad = 0, []
    pkg = 'SAN14F_caravan_stay.dll'

    def expect(name, code, b, n, **kw):
        nonlocal cases
        cases += 1
        got, rep = compare_runs(run_of(b), run_of(n), [pkg], **kw)
        if got != code:
            bad.append({'case': name, 'want': code, 'got': got, 'report': rep})
        return rep

    base = _log()
    expect('switch off vs package off', 0, base, _log(packages=[(pkg, 2)]))
    expect('switch off vs package not listed', 0, base, base)
    expect('package started anyway', 1, base, _log(packages=[(pkg, 1)]))
    expect('a start event lost', 1, base, [l for l in base if 'merit_installed' not in l])
    expect('a start event added (feature still installs)', 1, base, _log(start=[('caravan_stay_installed', 1)], packages=[(pkg, 2)]))
    expect('start event first number changed', 1, base, [l.replace('merit_installed army=3', 'merit_installed army=4') for l in base])
    expect('timing counters ignored', 0, base, [l.replace('terrain_wall_x army=1', 'terrain_wall_x army=5') for l in base])
    expect('new failure signal', 1, base, _log(days={0: ['ai_turn'] * 4 + ['sortie_fail'], 1: ['ai_turn'] * 4}))
    expect('activity lost', 1, base, _log(days={0: ['ai_turn'], 1: ['other'] * 4}))
    expect('activity gained', 1, base, _log(days={0: ['ai_turn'] * 4 + ['caravan_stay_tick'] * 3, 1: ['ai_turn'] * 4}))
    expect('activity after the window ignored', 0, base, _log(days={0: ['ai_turn'] * 4, 1: ['ai_turn'] * 4, 40: ['late'] * 5}))
    expect('allowed start difference', 0, base, [l for l in base if 'merit_installed' not in l],
           allow={'allow': ['start:merit_installed'], 'reason': {'start:merit_installed': 'test'}})
    rep = expect('allowed start difference leaves no unused note', 0, base, [l for l in base if 'merit_installed' not in l],
                 allow={'allow': ['start:merit_installed'], 'reason': {'start:merit_installed': 'test'}})
    if any('unused' in n for n in rep['notes']):
        bad.append({'case': 'a used start allow is not reported unused', 'notes': rep['notes']})
    expect('allow without reason fails', 1, base, base, allow={'allow': ['start:x']})
    expect('trace differs', 1, base, base, trace=(1, {'differs': ['rows differ']}))
    expect('trace undecidable', 2, base, base, trace=(2, {'undecidable': ['noise']}))
    expect('trace equal', 0, base, base, trace=(0, {}))
    print(json.dumps({'status': 'selftest_failed' if bad else 'selftest_passed', 'cases': cases, 'bad': bad}, ensure_ascii=False))
    return 1 if bad else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    c = sub.add_parser('compare')
    c.add_argument('--package', action='append', required=True)
    c.add_argument('--base-log', action='append', required=True)
    c.add_argument('--new-log', action='append', required=True)
    c.add_argument('--base-session', type=int, default=-1)
    c.add_argument('--new-session', type=int, default=-1)
    c.add_argument('--days', type=int, default=30)
    c.add_argument('--base-trace')
    c.add_argument('--new-trace')
    c.add_argument('--noise')
    c.add_argument('--trace-days', type=int)
    c.add_argument('--allow')
    sub.add_parser('selftest')
    a = ap.parse_args(argv)
    if a.cmd == 'selftest':
        return selftest()
    try:
        base = run_of(rt.read_logs(a.base_log), a.base_session)
        new = run_of(rt.read_logs(a.new_log), a.new_session)
        allow = json.loads(Path(a.allow).read_text(encoding='utf-8')) if a.allow else None
        trace = None
        if a.base_trace or a.new_trace:
            if not (a.base_trace and a.new_trace and a.trace_days):
                raise ValueError('--base-trace, --new-trace and --trace-days go together')
            import trace_equivalence as te
            trace = te.judge(te.load(a.base_trace), te.load(a.new_trace), te.load(a.noise) if a.noise else None, a.trace_days)
    except (OSError, ValueError, IndexError) as x:
        print(json.dumps({'status': 'off_unreadable', 'error': str(x)}))
        return 2
    code, rep = compare_runs(base, new, [rt.package_name(p) for p in a.package], a.days, allow, trace)
    print(json.dumps(rep, ensure_ascii=False))
    return code


if __name__ == '__main__':
    sys.exit(main())
