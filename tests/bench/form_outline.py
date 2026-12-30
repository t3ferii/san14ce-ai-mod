"""The white outline of a turn (edui1228-24): the original's worker B7D0 floods the cells a troop reaches in ten days. A troop whose formation is one of the player's own gets the
mobility of that formation there and goes farther the faster it is, from 1 to 200. Since move1229-1 the numbers are the ticks of the daily move (0 to 120), not costs; that they
are the right ones is outline_walk.py and outline_shore.py. The last place is the troop of the user's picture (value 90, the game shows 96) at (121,72)."""
import struct
WORLD, SWITCH, KINDS = 's05', ['scenario_editor.enabled', 'officer_ui.move_estimate'], ('diag',)
OURS = True
BASE, CELLS, WORK, NONE = 0x140000000, 48400, 0x1B658F0, 0xFFFFFFFF
VALUES_, SPOT = (0, 1, 26, 90, 96, 120, 200), 72 * 220 + 121
CASES, FAR = [], {}


def steps(b):
    w = b.world
    CASES.clear()
    armies = w.armies()
    said = b.ask([(0x22E690, x) for _, x in armies])
    pick = [(n, x, f.eax) for (n, x), f in zip(armies, said) if w.b(x + 0x10) == 1 and f.eax and w.b(x + 0x1B) in range(1, 15) and w.w(x + 0x2A) < CELLS][:2]
    b.service('editor.lab')
    at = w.spare(0x400)
    b.call('made', 0x9930, BASE + WORK, stays=True)                                             # the worker's object, made at its first use
    places = [(n, x, f, w.w(x + 0x2A), VALUES_) for n, x, f in pick] + [(*pick[0], SPOT, (0, 90))]
    for i, (n, x, f, h, values) in enumerate(places):
        place = w.b(x + 0x1B)
        row = w.q(w.root + 0x77428 + 8 * place)
        for v in values:
            lines = [f'formbase 21 0 {place}', f'formation 21 0 {v}', f'forceform {f} {place} 21'] if v else []
            k = f'{i}_{v}'
            b.put(at, ('san14-scenario-edit 2\n' + '\n'.join(lines) + '\n\0').encode())
            b.call_ours(f'edit_{k}', '*s+8', at, stays=True)
            o = BASE + WORK
            b.put(o + 4 * 0xBD12, struct.pack('<QIi', x, h, 0))
            b.put(o + 4 * 0xBD32, struct.pack('<I', 0))
            b.ready()
            b.call(f'screen_{k}', 0x2B2550, x, row, 0, 0, 0)
            b.call(f'day_{k}', 0x2B2550, x, row, 1, 0, 0)
            b.call(f'flood_{k}', 0xB7D0, o, stays=True)
            b.get(f'cost_{k}', o + 4, 4 * CELLS)
            CASES.append((i, n, place, h, v))


def cells(run, k): return {i: c for i, c in enumerate(struct.unpack(f'<{CELLS}I', run[f'cost_{k}'].bytes)) if c != NONE}


def apart(a, b):                                                                                # cells between two places: every other column stands half a cell lower
    ax, ay, bx, by = a % 220, a // 220, b % 220, b // 220
    az, bz = ay - (ax - (ax & 1)) // 2, by - (bx - (bx & 1)) // 2
    return max(abs(ax - bx), abs(az - bz), abs(ax - bx + az - bz))


def judge(w, original, ours):
    FAR.clear()
    for place in sorted({c[0] for c in CASES}):
        rows = [c for c in CASES if c[0] == place]
        first = true = last = None
        for i, n, form, h, v in rows:
            k = f'{i}_{v}'
            for who, run in (('the original', original), ('ours', ours)):
                if run[f'flood_{k}'].fault or run[f'screen_{k}'].fault:
                    yield f'troop {n}, value {v}: {who} faults'
                    return
            plain, now, goes = cells(original, k), cells(ours, k), ours[f'day_{k}'].float
            if first is None:
                true, first, base = plain, now, goes
                if len(plain) < 2:
                    yield f'troop {n}: the original reaches nothing'
                last = None
                continue
            if plain != true:
                yield f'troop {n}, value {v}: the original is not the same twice'
            if goes == base:
                yield f'troop {n}, value {v}: the mobility did not change ({goes})'
            if now.get(h) != 0 or max(now.values()) > 120:
                yield f'troop {n}, value {v}: the walk is longer than the 120 ticks of the turn'
            if last is not None and (not set(last) <= set(now) or (len(now) <= len(last))):
                yield f'troop {n}, value {v}: {len(now)} cells, fewer than with a slower formation ({len(last)})'
            last = now
            FAR[f'{i} ({h % 220},{h // 220}) value {v}'] = f'mobility {goes:.1f}, {len(now)} cells, up to {max(apart(h, c) for c in now)} away; the original {len(first)}, {max(apart(h, c) for c in first)}'


def note(w, original, ours): return FAR
