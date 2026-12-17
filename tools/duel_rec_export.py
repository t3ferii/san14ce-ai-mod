"""duel_rec (local466): turn the relay duel's recorded lines in SAN14_AITactics.log into JSON for the preview player.

Usage (from the mod folder):
    python -X utf8 tools/duel_rec_export.py [LOG] [--out DIR]
LOG defaults to ..\\SAN14_AITactics.log (the game folder), DIR to build\\duel_rec. One file per recorded scene,
duel_rec_<date>_<time>_<serial>.json. No paths or names of the machine go into the files.

Line format: src/native_duel_manual.inl rec_frame (diagnostic builds only, 10 records a second).
JSON: coordinates in game units relative to "origin" (the scene's first middle of the two duelists, ground height),
x / z on the ground, y up; a facing h moves along (sin h, cos h) (37D930). The game's world is left-handed.
"""
import argparse
import json
import math
import os
import re
import sys

LINE = re.compile(r'^(\S+) (\S+) .*? (duel_rec_\w+) army=(\d+) value=(\d+) hex=(\d+)')


def i16(v):
    return (v & 0xFFFF) - 32768


def scenes(lines):
    cur = None
    for raw in lines:
        m = LINE.search(raw)
        if not m:
            continue
        date, clock, name, army, value, hexv = m.group(1), m.group(2), m.group(3), int(m.group(4)), int(m.group(5)), int(m.group(6))
        if name == 'duel_rec_start':
            if cur and cur['frames']:
                yield cur
            cur = {'format': 'san14_duel_rec', 'version': 1, 'scene': army, 'started': f'{date} {clock}',
                   'origin': [value - 2**31, 0, hexv - 2**31], 'hz': 10,
                   'coords': 'game units relative to origin; x/z ground, y up (left-handed); facing h moves along (sin h, cos h)',
                   'frames': [], '_by': {}}
            continue
        if cur is None:
            continue
        if name == 'duel_rec_start2':
            cur['origin'][1] = value - 2**31
            cur['hz'] = hexv or 10
            continue
        n = army & 0xFFFF
        f = cur['_by'].get(n)
        if f is None:
            f = {'i': n, 'riders': []}
            cur['_by'][n] = f
            cur['frames'].append(f)
        if name == 'duel_rec_cam':
            f['state'] = (army >> 16) & 0xFF
            f['holding'] = bool(army >> 24 & 1)
            f['strike'] = bool(army >> 25 & 1)
            f['cam_right'] = bool(army >> 26 & 1)
            f['eye'] = [i16(value), i16(hexv), i16(value >> 16)]
            f['_aim_y'] = i16(hexv >> 16)
        elif name == 'duel_rec_aim':
            fov = army >> 16
            f['fovy'] = None if fov == 0xFFFF else fov / 100.0
            f['aim'] = [i16(value), f.pop('_aim_y', 0), i16(value >> 16)]
            f['round'] = hexv & 0xFF
            f['player_side'] = (hexv >> 8) & 0xF
            f['t'] = ((hexv >> 12) & 0xFFFFF) / 100.0
        elif name == 'duel_rec_seat':
            f['riders'].append({'kind': 'extra' if army >> 16 & 1 else 'duelist', 'side': army >> 17 & 1, 'rank': army >> 18 & 1,
                                'player': bool(army >> 19 & 1), 'pos': [i16(value), i16(hexv), i16(value >> 16)],
                                'h': round((hexv >> 16) / 65535.0 * 2.0 * math.pi, 4)})
    if cur and cur['frames']:
        yield cur


def selftest():
    o = 2**31
    lines = [f'2026-12-09 02:37:43 day=1 thread=2 duel_rec_start army=1 value={o + 1000} hex={o - 500}',
             f'2026-12-09 02:37:43 day=1 thread=2 duel_rec_start2 army=1 value={o + 50} hex=10',
             f'2026-12-09 02:37:43 day=1 thread=2 duel_rec_cam army={11 << 16 | 1 << 26} value={(32868) | (31968 << 16)} hex={33168 | (32888 << 16)}',
             f'2026-12-09 02:37:43 day=1 thread=2 duel_rec_aim army={3417 << 16} value={32768 | 32768 << 16} hex={1 | 1 << 8 | 5 << 12}',
             f'2026-12-09 02:37:43 day=1 thread=2 duel_rec_seat army={1 << 19} value={32800 | 32700 << 16} hex={32768 | 16384 << 16}']
    sc = list(scenes(lines))
    f = sc[0]['frames'][0] if sc else {}
    good = (len(sc) == 1 and sc[0]['origin'] == [1000, 50, -500] and f.get('state') == 11 and f.get('eye') == [100, 400, -800]
            and f.get('aim') == [0, 120, 0] and abs(f.get('fovy', 0) - 34.17) < 1e-6 and f['riders'][0]['player']
            and f['riders'][0]['pos'] == [32, 0, -68] and abs(f['riders'][0]['h'] - math.pi / 2) < 1e-3)
    print(json.dumps({'status': 'duel_rec_export_selftest_passed' if good else 'duel_rec_export_selftest_failed'}))
    return 0 if good else 1


def main():
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ap = argparse.ArgumentParser()
    ap.add_argument('log', nargs='*')
    ap.add_argument('--out', default=os.path.join(here, 'build', 'duel_rec'))
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    os.makedirs(a.out, exist_ok=True)
    logs = a.log or [p for p in (os.path.join(__import__('san14_paths').GAME, n) for n in ('SAN14_AITactics.old.log', 'SAN14_AITactics.log'))
                     if os.path.exists(p)]

    def lines():
        for path in logs:
            with open(path, encoding='utf-8', errors='replace') as fh:
                yield from fh

    found = 0
    if True:
        for sc in scenes(lines()):
            sc.pop('_by')
            for fr in sc['frames']:
                fr.pop('_aim_y', None)
            stamp = sc['started'].replace('-', '').replace(':', '').replace(' ', '_')
            name = f'duel_rec_{stamp}_{sc["scene"]}.json'
            with open(os.path.join(a.out, name), 'w', encoding='utf-8') as out:
                json.dump(sc, out, ensure_ascii=False, separators=(',', ':'))
            print(f'{name}: {len(sc["frames"])} frames')
            found += 1
    if not found:
        print('no duel_rec lines (diagnostic build, a relay duel with the combat camera on)')
    return 0


if __name__ == '__main__':
    sys.exit(main())
