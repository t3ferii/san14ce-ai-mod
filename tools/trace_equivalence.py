#!/usr/bin/env python
"""Same-save game equivalence: compare the AI trace of two runs from the same save, day by day
(docs/REFACTOR_EQUIVALENCE.md section 5, layer 5). Read-only; no game access.
    python -B -X utf8 tools/trace_equivalence.py compare BASE.csv NEW.csv --days N [--noise BASE2.csv] [--ignore col,col] [--raw-ids]
    python -B -X utf8 tools/trace_equivalence.py selftest
Input: trace_*.csv of src/native_ai_trace.inl (seq,day,thread,cause,node,next,result,conc,kind,id,commander,force,hex,troops,
field,old,new), runs with ai_trace=1 from the same twin save with the same 기능설정.ini.
Rules:
  window    --days N is required: the first N game days of BASE (from its first day >= 0). Every run must reach the last day.
            BASE (or the noise run) short of it = undecidable; NEW short of it = differs.
  days      a day's rows are compared as a multiset without seq, thread and conc (the order and thread of a write are not game
            results). A day that one run has and the other lacks is a difference.
  ids       force numbers (column force) and army numbers (column id of kind=army) are renumbered in order of first appearance
            per run, so a run whose numbers are all shifted by one still matches; two armies that share a number in one run and
            not in the other still differ. --raw-ids turns this off.
  meta      every run must carry the row meta,mode=mod (ai_trace_original=1 runs the original AI without our hooks and proves
            nothing); the meta rows (mode, chained_mod_hook per node) of NEW must equal BASE's. A run stopped by disk_low_stop
            did not finish: BASE or noise = undecidable, NEW = differs.
  noise     with --noise (a second run of the BASE build from the same save): the game's free-running global random state can
            make two runs of one build part (development/SIMULATOR_DESIGN.md 1.0). NEW must equal BASE on every day before the
            first day BASE2 parts from BASE; later days are not judged (reported as unjudged). If BASE2 parts on the first day,
            the layer cannot decide.
Exit 0 = equivalent, 1 = differs (first differing day and rows listed), 2 = undecidable (the baselines are not good enough).
"""
import argparse
import csv
import io
import json
import sys
from collections import Counter

VOLATILE = ('seq', 'thread', 'conc')
SENTINEL = ('', '0', '4294967295')
STOP = 'disk_low_stop'


class Run:
    def __init__(self):
        self.days, self.meta, self.mode, self.stopped, self.cols = {}, Counter(), None, False, []

    @property
    def last_day(self):
        return max(self.days) if self.days else None


def parse(f, ignore=(), renumber=True):
    run = Run()
    rd = csv.DictReader(f)
    names = list(rd.fieldnames or [])
    run.cols = [c for c in names if c not in ignore and c not in VOLATILE and c != 'day']
    rows = []
    for r in rd:
        vals = [v for v in r.values() if isinstance(v, str)]
        if any(STOP in v for v in vals):
            run.stopped = True
            continue
        if r.get('cause') == 'meta':
            if r.get('kind') == 'mode':
                run.mode = r.get('field')
            run.meta[(r.get('node', ''), r.get('kind', ''), r.get('field', ''))] += 1
            continue
        d = (r.get('day') or '').strip()
        if not d.lstrip('-').isdigit() or int(d) < 0:
            continue
        rows.append((int(d), r))
    if renumber:
        rows = renumbered(rows, run.cols)
    for d, r in rows:
        run.days.setdefault(d, Counter())[tuple(r.get(c, '') for c in run.cols)] += 1
    return run


def renumbered(rows, cols):
    """Force and army numbers -> F1, F2 ... / A1, A2 ... in order of first appearance (day, then row content without them)."""
    def masked(r):
        return tuple('' if c == 'force' or (c == 'id' and r.get('kind') == 'army') else r.get(c, '') for c in cols)
    order = sorted(rows, key=lambda x: (x[0], masked(x[1]), tuple(x[1].get(c, '') for c in cols)))
    forces, armies = {}, {}
    out = []
    for d, r in order:
        r = dict(r)
        f = r.get('force', '')
        if f not in SENTINEL:
            r['force'] = forces.setdefault(f, 'F%d' % (len(forces) + 1))
        if r.get('kind') == 'army' and r.get('id', '') not in SENTINEL:
            r['id'] = armies.setdefault(r['id'], 'A%d' % (len(armies) + 1))
        out.append((d, r))
    return out


def load(path, ignore=(), renumber=True):
    with open(path, newline='', encoding='utf-8', errors='replace') as f:
        return parse(f, ignore, renumber)


def day_rows(run, d):
    return run.days.get(d, Counter())


def window_diff(a, b, window):
    """Per day of the window: number of differing rows (a day one run lacks counts as all its rows)."""
    out = {}
    for d in window:
        x, y = day_rows(a, d), day_rows(b, d)
        out[d] = sum((x - y).values()) + sum((y - x).values())
    return out


def judge(base, new, noise=None, days=None):
    """(code, report): 0 equal, 1 differs, 2 undecidable."""
    if not isinstance(days, int) or days < 1:
        raise ValueError('--days N (N >= 1) is required')
    undecidable, differs = [], []
    runs = [('base', base)] + ([('noise', noise)] if noise is not None else [])
    for name, r in runs:
        if r.mode != 'mod':
            undecidable.append('%s run is not a mod-mode trace (meta mode=%s)' % (name, r.mode))
        if r.stopped:
            undecidable.append('%s run stopped early (%s)' % (name, STOP))
    if new.mode != 'mod':
        differs.append('new run is not a mod-mode trace (meta mode=%s)' % new.mode)
    if new.stopped:
        differs.append('new run stopped early (%s)' % STOP)
    if not base.days:
        undecidable.append('base run has no game day')
        return 2, {'status': 'trace_undecidable', 'undecidable': undecidable, 'differs': differs}
    first = min(base.days)
    last = first + days - 1
    rep = {'window': [first, last]}
    for name, r in runs:
        if r.last_day is None or r.last_day < last:
            undecidable.append('%s run ends at day %s, before the last day %d' % (name, r.last_day, last))
    if new.last_day is None or new.last_day < last:
        differs.append('new run ends at day %s, before the last day %d' % (new.last_day, last))
    if new.meta != base.meta:
        differs.append('meta rows differ: base only %s, new only %s' % (sorted((base.meta - new.meta).elements()), sorted((new.meta - base.meta).elements())))
    if noise is not None and noise.meta != base.meta:
        undecidable.append('noise run meta rows differ from base')
    window = list(range(first, last + 1))
    bn = window_diff(base, new, window)
    judged = window
    if noise is not None:
        bb = window_diff(base, noise, window)
        first_bb = next((d for d in window if bb[d]), None)
        rep['noise_first_differing_day'] = first_bb
        if first_bb == first:
            undecidable.append('the two baseline runs differ from the first day %d' % first)
        if first_bb is not None:
            judged = [d for d in window if d < first_bb]
            rep['unjudged_days'] = len(window) - len(judged)
            rep['differs_after_noise'] = [d for d in window if d >= first_bb and bn[d]][:20]
    rep['days_judged'] = len(judged)
    rep['proven_through'] = judged[-1] if judged else None
    bad = [d for d in judged if bn[d]]
    rep['first_differing_day'] = bad[0] if bad else None
    rep['days_differing'] = len(bad)
    if bad:
        differs.append('rows differ on %d judged day(s), first day %d' % (len(bad), bad[0]))
    code = 2 if undecidable else (1 if differs else 0)
    rep.update(status=('trace_equal', 'trace_differs', 'trace_undecidable')[code], undecidable=undecidable, differs=differs)
    return code, rep


def show(base, new, day, cols, n=20):
    x, y = day_rows(base, day) - day_rows(new, day), day_rows(new, day) - day_rows(base, day)
    lines = []
    for tag, c in (('base only', x), ('new only', y)):
        for row, k in list(c.items())[:n]:
            lines.append('%s x%d: %s' % (tag, k, dict(zip(cols, row))))
    return lines


def compare(a):
    ignore = set(filter(None, (a.ignore or '').split(',')))
    renumber = not a.raw_ids
    base = load(a.base, ignore, renumber)
    new = load(a.new, ignore, renumber)
    noise = load(a.noise, ignore, renumber) if a.noise else None
    code, rep = judge(base, new, noise, a.days)
    d = rep.get('first_differing_day')
    if code == 1 and d is not None:
        for line in show(base, new, d, base.cols):
            print('diff day %d %s' % (d, line))
    print(json.dumps(rep, ensure_ascii=False))
    return code


# ---- selftest: real trace CSV text through the parser ----

HEADER = 'seq,day,thread,cause,node,next,result,conc,kind,id,commander,force,hex,troops,field,old,new'


def _csv(rows, mode='mod', chained=('turn',), stop=False):
    out = [HEADER, '1,-1,7,meta,start,,,0,mode,0,0,0,0,0,%s,0,0' % mode] if mode else [HEADER]
    out += ['2,-1,7,meta,%s,,,0,node,0,0,0,0,0,chained_mod_hook,0,1' % n for n in chained]
    for i, (day, army, force, field, old, new) in enumerate(rows):
        out.append('%d,%d,%d,field,start,,,0,army,%d,11,%d,0x10,100,%s,%s,%s' % (10 + i, day, 7 + i % 3, army, force, field, old, new))
    if stop:
        out.append('0,-1,0,meta,start,,,0,meta,0,0,0,0,0,disk_low_stop,0,0,')
    return '\n'.join(out) + '\n'


A_ROWS = [(1, 5, 3, 'hp', 1, 2), (1, 6, 3, 'hp', 4, 3), (2, 5, 3, 'pos', 7, 8), (2, 6, 4, 'pos', 1, 1), (3, 5, 3, 'hp', 2, 1)]


def _rows(**edit):
    rows = list(A_ROWS)
    for i, row in edit.items():
        rows[int(i[1:])] = row
    return rows


def _run(text, renumber=True):
    return parse(io.StringIO(text), (), renumber)


def selftest(_a=None):
    A = _csv(A_ROWS)
    shuffled = _csv([A_ROWS[1], A_ROWS[0], A_ROWS[3], A_ROWS[2], A_ROWS[4]])
    shifted = _csv([(d, a + 1, f + 1, fl, o, n) for d, a, f, fl, o, n in A_ROWS])
    noise_day2 = _csv(_rows(r2=(2, 5, 3, 'pos', 7, 9)))
    noise_day1 = _csv(_rows(r0=(1, 5, 3, 'hp', 1, 9)))
    cases = [
        # (name, base, new, noise, days, expected exit code)
        ('identical passes', A, A, None, 3, 0),
        ('order of rows in a day ignored', A, shuffled, None, 3, 0),
        ('changed value fails', A, _csv(_rows(r1=(1, 6, 3, 'hp', 4, 9))), None, 3, 1),
        ('missing row fails', A, _csv(A_ROWS[1:]), None, 3, 1),
        ('new build stops early fails', A, _csv(A_ROWS[:4]), None, 3, 1),
        ('missing day in the middle fails', A, _csv(A_ROWS[:2] + A_ROWS[4:]), None, 3, 1),
        ('base shorter than the window is undecidable', _csv(A_ROWS[:4]), A, None, 3, 2),
        ('--days limits the window', A, _csv(_rows(r4=(3, 5, 3, 'hp', 2, 9))), None, 2, 0),
        ('original-mode new run fails', A, _csv(A_ROWS, mode='original'), None, 3, 1),
        ('original-mode base run is undecidable', _csv(A_ROWS, mode='original'), A, None, 3, 2),
        ('new run without a mode row fails', A, _csv(A_ROWS, mode=None), None, 3, 1),
        ('chained_mod_hook rows differ fails', A, _csv(A_ROWS, chained=('turn', 'march')), None, 3, 1),
        ('new run stopped by disk_low_stop fails', A, _csv(A_ROWS, stop=True), None, 3, 1),
        ('force and army numbers shifted by one pass', A, shifted, None, 3, 0),
        ('two armies sharing one number fail', A, _csv(_rows(r1=(1, 5, 3, 'hp', 4, 3))), None, 3, 1),
        ('part before noise parts fails', A, _csv(_rows(r0=(1, 5, 3, 'hp', 1, 7))), noise_day2, 3, 1),
        ('part after noise parts is not judged', A, _csv(_rows(r4=(3, 5, 3, 'hp', 2, 7))), noise_day2, 3, 0),
        ('baselines differ on the first day is undecidable', A, A, noise_day1, 3, 2),
        ('noise run shorter than the window is undecidable', A, A, _csv(A_ROWS[:2]), 3, 2),
    ]
    bad = []
    for name, b, n, z, days, want in cases:
        got, rep = judge(_run(b), _run(n), _run(z) if z else None, days)
        if got != want:
            bad.append('%s: expected %d, got %d %s' % (name, want, got, rep))
    got, rep = judge(_run(A, False), _run(shifted, False), None, 3)   # --raw-ids
    if got != 1:
        bad.append('--raw-ids: shifted numbers should differ, got %d' % got)
    print(json.dumps({'status': 'selftest_passed' if not bad else 'selftest_failed', 'cases': len(cases) + 1, 'bad': bad}, ensure_ascii=False))
    return 0 if not bad else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    c = sub.add_parser('compare')
    c.add_argument('base')
    c.add_argument('new')
    c.add_argument('--days', type=int, required=True)
    c.add_argument('--noise')
    c.add_argument('--ignore')
    c.add_argument('--raw-ids', action='store_true')
    sub.add_parser('selftest')
    a = ap.parse_args(argv)
    return {'compare': compare, 'selftest': selftest}[a.cmd](a)


if __name__ == '__main__':
    sys.exit(main())
