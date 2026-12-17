"""Runs of the diagnostic convenience log, split at game starts (runtime_smoke.py, runtime_table.py, off_equivalence.py).

The log (SAN14_AITactics.log) is appended by every game start and has no header line. A run starts where a day=-1 line follows
a game day. A start that never loads a save (title screen only, then the game is closed and started again) logs no game day, so
its start-up block and the next start's block used to read as one run: every start-up count doubled (refactor-ingame-result-7,
2026-12-15: package_load and every layout_* row twice). So a run is also cut inside its leading day=-1 block where an event that
a game start logs once repeats (ONCE below, package_load only for line 1 of load_list.ini). The cut goes back from that line over
the lines just before it whose thread also writes at or after it: the new start's threads; the old start's threads are gone.
Nothing is logged for this; old logs split the same way.
"""
from __future__ import annotations

ONCE = ('layout_initialized', 'addr_build', 'feature_order')   # addr_resolve: Layout and Convenience both log it


def marker(event, army):
    """The once-per-start key of a line, or None."""
    if event in ONCE:
        return event
    if event == 'package_load' and str(army) == '1':
        return 'package_load:1'
    return None


def split(records, day, event, army, thread):
    """records in file order; day/event/army/thread read one record. Returns the runs (lists of records)."""
    runs, prev = [], None
    for r in records:
        if day(r) == -1 and prev != -1:
            runs.append([])
        if runs:
            runs[-1].append(r)
        prev = day(r)
    out = []
    for run in runs:
        out.extend(_split_starts(run, day, event, army, thread))
    return out


def _split_starts(run, day, event, army, thread):
    n = 0
    while n < len(run) and day(run[n]) == -1:
        n += 1
    starts, seen, i = [0], set(), 0
    while i < n:
        m = marker(event(run[i]), army(run[i]))
        if m is not None and m in seen:
            later = {thread(r) for r in run[i:]}
            b = i
            while b - 1 > starts[-1] and thread(run[b - 1]) in later:
                b -= 1
            starts.append(b)
            seen = {k for k in (marker(event(r), army(r)) for r in run[b:i + 1]) if k is not None}
        elif m is not None:
            seen.add(m)
        i += 1
    return [run[s:e] for s, e in zip(starts, starts[1:] + [len(run)])]


def selftest():
    """Cases: (day, event, army, thread) tuples -> expected run lengths."""
    acc = (lambda r: r[0], lambda r: r[1], lambda r: r[2], lambda r: r[3])
    cases = {
        'one start': ([(-1, 'package_load', 1, 5), (-1, 'feature_order', 0, 5), (3, 'x', 0, 6)], [3]),
        'day boundary': ([(-1, 'package_load', 1, 5), (3, 'x', 0, 5), (-1, 'package_load', 1, 7), (4, 'x', 0, 7)], [2, 2]),
        'title only, then a new start': ([(-1, 'a', 0, 5), (-1, 'package_load', 1, 5), (-1, 'layout_installed', 9, 6),
                                          (-1, 'b', 0, 8), (-1, 'package_load', 1, 8), (-1, 'layout_installed', 9, 9),
                                          (2, 'x', 0, 9)], [3, 4]),
        'three starts': ([(-1, 'feature_order', 0, 1), (-1, 'feature_order', 0, 2), (-1, 'feature_order', 0, 3), (1, 'x', 0, 3)],
                         [1, 1, 2]),
        'package_load line 2 is not a start': ([(-1, 'package_load', 1, 5), (-1, 'package_load', 2, 5), (-1, 'package_load', 3, 5)],
                                               [3]),
        'addr_resolve twice is one start': ([(-1, 'addr_resolve', 0, 5), (-1, 'addr_resolve', 0, 5), (-1, 'feature_order', 0, 5)], [3]),
    }
    bad = []
    for name, (recs, want) in cases.items():
        got = [len(r) for r in split(recs, *acc)]
        if got != want:
            bad.append((name, got, want))
    return len(cases), bad


if __name__ == '__main__':
    import json
    import sys
    n, bad = selftest()
    print(json.dumps({'status': 'selftest_failed' if bad else 'selftest_passed', 'cases': n, 'failures': bad}, ensure_ascii=False))
    sys.exit(1 if bad else 0)
