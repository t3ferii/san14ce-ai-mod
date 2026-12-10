"""Summarise AI_TacticsMod\\data\\performance\\cost_ledger_<pid>.csv (shared cost ledger, 2026-11-24).

Every scope's self time is in exactly one bucket (src/native_cost_profile.h, namespace ledger):
  mod         the mod's own code                         (COST_SCOPE)
  orig_alone  original work no mod scope covers           (COST_PROBE self minus wait)
  orig_pass   hooked original called through by the mod   (COST_ORIG; would run without the mod)
  orig_extra  original work the mod adds                  (COST_EXTRA and everything below it)
  wait        probe wall time not on this thread's CPU
  overhead    calls x pair_ns (profiler cost, from the header row; not inside the buckets' meaning)
Classes: logic = the thread that runs the day frame (speed_frame), ai = every other thread (AI workers, UI).

Usage: python -X utf8 tools/cost_ledger_report.py [csv] [--top N] [--from-day D] [--to-day D]
Without a csv the newest cost_ledger_*.csv of the game folder's AI_TacticsMod\\data\\performance is used. Standard library only."""
import csv, glob, os, sys, argparse
from collections import defaultdict

BUCKETS = ('mod_ms', 'orig_alone_ms', 'orig_pass_ms', 'orig_extra_ms', 'wait_ms')
LABEL = {'mod_ms': '모드 자체', 'orig_alone_ms': '원작 단독', 'orig_pass_ms': '모드 경유 원작(원래 돌 것)',
         'orig_extra_ms': '모드가 추가한 원작', 'wait_ms': '대기'}
KIND = {0: 'mod', 1: 'orig', 2: 'extra', 3: 'probe'}
MODAL = ('message_call:original', 'narration_call:original', 'person_call:original')


def newest():
    here = os.path.dirname(os.path.abspath(__file__))
    for root in (os.path.join(here, '..', '..', 'AI_TacticsMod', 'data', 'performance'), os.path.join(here, '..', 'data', 'performance')):
        files = sorted(glob.glob(os.path.join(root, 'cost_ledger_*.csv')), key=os.path.getmtime)
        if files:
            return files[-1]
    return None


def load(path):
    pair_ns, rows = 0.0, []
    with open(path, encoding='utf-8', errors='replace') as f:
        for line in f:
            if line.startswith('#'):
                for part in line.split():
                    if part.startswith('pair_ns='):
                        pair_ns = max(pair_ns, float(part[8:]))
                continue
            if line.startswith('tick,'):
                continue
            r = next(csv.reader([line]))
            if len(r) < 13:
                continue
            rows.append({'tick': int(r[0]), 'day': int(r[1]), 'class': r[2], 'name': r[3], 'kind': int(r[4]), 'calls': int(r[5]),
                         'total_ms': float(r[6]), 'mod_ms': float(r[7]), 'orig_alone_ms': float(r[8]), 'orig_pass_ms': float(r[9]),
                         'orig_extra_ms': float(r[10]), 'wait_ms': float(r[11]), 'max_ms': float(r[12])})
    return pair_ns, rows


def days_elapsed(rows):
    """Game days advanced: sum of positive day steps between consecutive flushes (steps > 40 = a load, ignored)."""
    by_tick = {}
    for r in rows:
        by_tick[r['tick']] = r['day']
    days, last = 0, None
    for t in sorted(by_tick):
        d = by_tick[t]
        if last is not None and 0 < d - last <= 40:
            days += d - last
        last = d
    return max(days, 1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('csv', nargs='?')
    ap.add_argument('--top', type=int, default=20)
    ap.add_argument('--from-day', type=int)
    ap.add_argument('--to-day', type=int)
    a = ap.parse_args()
    path = a.csv or newest()
    if not path:
        sys.exit('cost_ledger_*.csv not found')
    pair_ns, rows = load(path)
    cal = [r for r in rows if r['name'] == 'cost:calibration' and r['calls']]
    if not pair_ns and cal:   # header written before calibration finished (local321): outer total / inner calls
        outer = [r for r in rows if r['name'] == 'cost:calibration_outer']
        if outer:
            pair_ns = max(o['total_ms'] for o in outer) * 1e6 / max(c['calls'] for c in cal)
    rows = [r for r in rows if not r['name'].startswith('cost:calibration')]
    if a.from_day is not None:
        rows = [r for r in rows if r['day'] >= a.from_day]
    if a.to_day is not None:
        rows = [r for r in rows if r['day'] <= a.to_day]
    if not rows:
        sys.exit('no rows')
    days = days_elapsed(rows)
    print(f'file {os.path.basename(path)}  rows {len(rows)}  game days advanced {days}  pair_ns {pair_ns:.1f}')

    # 1. buckets per class, ms per game day
    print('\n== 칸별 합계 (ms/일) ==')
    print(f"{'class':6} " + ' '.join(f'{LABEL[b]:>14}' for b in BUCKETS) + f" {'측정비용':>10} {'합계':>10}")
    for cls in ('logic', 'ai'):
        sel = [r for r in rows if r['class'] == cls]
        sums = {b: sum(r[b] for r in sel) / days for b in BUCKETS}
        over = sum(r['calls'] for r in sel) * pair_ns / 1e6 / days
        print(f'{cls:6} ' + ' '.join(f'{sums[b]:14.2f}' for b in BUCKETS) + f' {over:10.2f} {sum(sums.values()):10.2f}')
    frame = [r for r in rows if r['name'] == 'speed_frame' and r['class'] == 'logic']
    native = [r for r in rows if r['name'] == 'speed_frame:native' and r['class'] == 'logic']
    if frame:
        print(f"logic day frame wall: speed_frame {sum(r['total_ms'] for r in frame)/days:.2f} ms/일, "
              f"speed_frame:native {sum(r['total_ms'] for r in native)/days:.2f} ms/일")
    roots = [r for r in rows if r['name'] == 'native_ai_root']
    if roots:
        print(f"AI root (native_ai_root) wall {sum(r['total_ms'] for r in roots)/days:.2f} ms/일, calls {sum(r['calls'] for r in roots)}")
    modal = [r for r in rows if r['name'] in MODAL]
    if modal:   # the original message windows wait for the player: inside orig_pass, but not lag
        print(f"원작 메시지 창(플레이어 대기, 모드 경유 원작에 포함) {sum(r['orig_pass_ms'] for r in modal)/days:.2f} ms/일")

    # 2. per key
    keys = defaultdict(lambda: defaultdict(float))
    for r in rows:
        k = keys[(r['class'], r['name'])]
        k['kind'] = r['kind']
        for f in ('calls', 'total_ms') + BUCKETS:
            k[f] += r[f]
        k['max_ms'] = max(k['max_ms'], r['max_ms'])
    for b in BUCKETS:
        ranked = sorted(keys.items(), key=lambda kv: -kv[1][b])[:a.top]
        ranked = [kv for kv in ranked if kv[1][b] > 0]
        if not ranked:
            continue
        print(f'\n== {LABEL[b]} 상위 {a.top} (ms/일) ==')
        for (cls, name), v in ranked:
            over = v['calls'] * pair_ns / 1e6 / days
            print(f"{v[b]/days:9.3f}  {cls:5} {KIND.get(int(v['kind']), '?'):5} {name:48} calls/일 {v['calls']/days:10.0f}  "
                  f"max {v['max_ms']:8.2f}  측정비용 {over:7.3f}")

    askers(rows, days, max(a.top, 30))

    # 3. worst flush windows of the logic day frame
    if native:
        print('\n== 하루 처리 최악 구간 (1초 창, speed_frame:native) ==')
        for r in sorted(native, key=lambda r: -r['max_ms'])[:10]:
            print(f"day {r['day']}  calls {r['calls']}  total {r['total_ms']:.1f} ms  max {r['max_ms']:.1f} ms  "
                  f"alone {r['orig_alone_ms']:.1f}  wait {r['wait_ms']:.1f}")

    # 4. worst AI windows (전략중): the 1 s flush window of each slowest native_ai_root, its ai-class rows by self time
    if roots:
        print('\n== AI 최악 구간 (1초 창, native_ai_root) — 같은 창의 ai 칸 self 상위 ==')
        for root in sorted(roots, key=lambda r: -r['max_ms'])[:5]:
            print(f"tick {root['tick']} day {root['day']}  root max {root['max_ms']:.1f} ms")
            same = [r for r in rows if r['tick'] == root['tick'] and r['class'] == 'ai']
            for r in sorted(same, key=lambda r: -sum(r[b] for b in BUCKETS))[:10]:
                parts = ' '.join(f"{LABEL[b]} {r[b]:.1f}" for b in BUCKETS if r[b] >= 0.05)
                print(f"    {r['name']:44} calls {r['calls']:6}  {parts}")


def askers(rows, days, top):
    """local323: path_fast askers pc:<u|c>:<x|w|m>:<site> and the mod's re-path calls (mod_repath:<file>), by total time."""
    tot = defaultdict(lambda: [0, 0.0, 0.0])
    for r in rows:
        if r['name'].startswith(('pc:', 'mod_repath:')):
            t = tot[(r['class'], r['name'])]
            t[0] += r['calls']; t[1] += r['total_ms']; t[2] = max(t[2], r['max_ms'])
    if not tot:
        return
    print()
    print('== 길찾기 호출자·모드 경로 재계산 (합계 ms/일, u=부대 탐색 c=칸 비용 조회, x=원작 자리 w=모드가 감싼 원작 자리 m=모드 코드) ==')
    for (cls, name), (calls, total, mx) in sorted(tot.items(), key=lambda kv: -kv[1][1])[:top]:
        print(f'{total/days:9.3f}  {cls:5} {name:40} calls/일 {calls/days:8.1f}  회당 {total/max(calls,1):7.3f} ms  max {mx:8.2f}')


if __name__ == '__main__':
    main()
