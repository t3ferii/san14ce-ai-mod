#!/usr/bin/env python
"""Compares the hooks a real game run installed (SAN14_AITactics.log) with the hooks the source declares (manifest1223-1).

  python -X utf8 tools/hook_log_check.py [--log FILE]
  python -X utf8 tools/hook_log_check.py --selftest

tools/hook_map.py reads the source; this is the only check from the other side: SAN14_Layout.dll writes one layout_installed /
layout_chained line per hook with the address and the hash of its owner. A pair (owner, address) that the hook map does not hold is a
hook the manifests miss (or the installed DLLs are not this source).
Exit: 0 every logged hook is declared, 1 undeclared hooks, 3 SKIPPED (no log, or a log without these lines: a release build, or the
game did not run) - a skipped comparison says nothing.
Limits, printed with the result: hooks that a DLL writes itself have no such line, and Layout drops lines when its start buffer is
full (layout_log_lost). Reads the log only. Standard library only.
"""
import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
IMAGE_SIZE = 0x4000000          # an address behind the game image belongs to another DLL's memory
LINE = re.compile(r' (layout_installed|layout_chained|layout_log_lost) army=(-?\d+) value=(-?\d+)(?: hex=(-?\d+))?')


def owner_hash(name):
    """native_layout_core.inl owner_hash: FNV-1a, 32 bit"""
    h = 2166136261
    for c in name.encode():
        h = ((h ^ c) * 16777619) & 0xFFFFFFFF
    return h


def read_log(lines):
    """({(owner hash, address)}, lost lines)"""
    seen, lost = set(), 0
    for line in lines:
        m = LINE.search(line)
        if not m:
            continue
        if m.group(1) == 'layout_log_lost':
            lost = max(lost, int(m.group(2)))
        elif m.group(4) is not None:
            seen.add((int(m.group(4)) & 0xFFFFFFFF, int(m.group(2)) & 0xFFFFFFFF))
    return seen, lost


def compare(seen, sites, build):
    """(undeclared [(owner or hash, address, declared owners there)], outside the image [(owner, address)])"""
    names, declared, dynamic = {}, set(), set()
    for s in sites:
        if s['dll'] == 'unreached':
            continue
        h = owner_hash(s['owner'])
        names[h] = s['owner']
        if s.get('dynamic'):
            dynamic.add(h)
        r = (s.get('rva') or {}).get(build)
        if r is not None:
            declared.add((h, r))
    bad, outside = [], []
    for h, r in sorted(seen, key=lambda x: x[1]):
        if (h, r) in declared:
            continue
        name = names.get(h, 'unknown owner %08X' % h)
        if r >= IMAGE_SIZE or h in dynamic:
            outside.append((name, r))           # hook_sites.json dynamic_sites / COM table: no fixed address to compare
        else:
            bad.append((name, r, sorted({names[x] for x, y in declared if y == r})))
    return bad, outside


def selftest():
    ok = True

    def check(c, msg):
        nonlocal ok
        ok = ok and bool(c)
        print('%s %s' % ('PASS' if c else 'FAIL', msg))
    sites = [{'owner': 'a', 'dll': 'layout', 'rva': {'b': 100}}, {'owner': 'd', 'dll': 'layout', 'rva': {'b': None}, 'dynamic': 'x'},
             {'owner': 'gone', 'dll': 'unreached', 'rva': {'b': 300}}]
    row = lambda ev, o, r: '2026-12-23 day=-1 thread=1 %s army=%d value=0 hex=%d' % (ev, r, owner_hash(o))
    seen, lost = read_log([row('layout_installed', 'a', 100), row('layout_chained', 'a', 200), row('layout_installed', 'b', 100),
                           row('layout_installed', 'd', 7), row('layout_installed', 'gone', 300), 'x layout_log_lost army=5 value=256', 'other line'])
    bad, outside = compare(seen, sites, 'b')
    check(lost == 5 and len(seen) == 5, 'lines are read (%d hooks, %d lost)' % (len(seen), lost))
    check({(b[1]) for b in bad} == {100, 200, 300}, 'another address, another owner at a declared address and unreached code are undeclared')
    check(outside == [('d', 7)], 'an owner with a declared run-time site is listed apart')
    check(not compare({(owner_hash('a'), 100)}, sites, 'b')[0], 'a declared hook passes')
    check(owner_hash('scenario_editor') == 1215729641, 'the hash is the one of the log')
    print('hook_log_check self test %s' % ('passed' if ok else 'FAILED'))
    return 0 if ok else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description='hooks of a real game run against the declared hooks')
    ap.add_argument('--log')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args(argv)
    if a.selftest:
        return selftest()
    path = a.log
    if not path:
        import san14_paths
        path = os.path.join(str(san14_paths.GAME), 'SAN14_AITactics.log')
    if not os.path.isfile(path):
        print('SKIPPED: no log at %s; nothing was compared' % path)
        return 3
    with open(path, encoding='utf-8', errors='replace') as f:
        seen, lost = read_log(f)
    if not seen:
        print('SKIPPED: the log has no layout_installed line (release build, or the game did not start); nothing was compared')
        return 3
    import hook_map as H
    mp = H.analyse(ROOT, nexe=True)['mp']
    bad, outside = compare(seen, mp.sites, mp.ga.builds[-1])
    for name, r, there in bad[:80]:
        print('UNDECLARED %-32s %X%s' % (name, r, '  (declared there: %s)' % ', '.join(there) if there else ''))
    for name, r in outside[:20]:
        print('run-time address %-26s %X' % (name, r))
    direct = sum(1 for s in mp.sites if s['via'] == 'direct' and s['dll'] != 'unreached')
    print('hooks in the log: %d, declared: %d, undeclared: %d, run-time addresses: %d' % (len(seen), len(seen) - len(bad) - len(outside), len(bad), len(outside)))
    print('not covered: %d lines lost before the log opened%s; %d hooks that a DLL writes itself have no line' %
          (lost, ' (the real number of hooks is higher)' if lost else '', direct))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
