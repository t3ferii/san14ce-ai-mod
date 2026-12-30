"""move1229-1, the user's own case: a land formation of 90 and a ship of the original's. The first cell ashore is walked with the ship's mobility and the first
cell on the water with the formation's, because the game counts with the formation of the cell the troop stands on; the outline says so too."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import outline_count as c
WORLD, SWITCH, KINDS = 's05', ['scenario_editor.enabled', 'officer_ui.move_estimate'], ('diag',)
OURS = True
G, CASES = [], []


def steps(b):
    g = c.Ground(b)
    G[:], CASES[:] = [g], []
    b.call('made', 0x9930, c.BASE + c.WORK, stays=True)
    places = {'ashore': g.shore(b, c.WATER, c.LAND, 175), 'aboard': g.shore(b, c.LAND, c.WATER, 175), 'held': g.shore(b, c.WATER, c.LAND, 200)}
    entered = {n: g.open_cells(b, h) for n, h in places.items()}
    b.service('editor.lab')
    at, place = g.w.spare(0x400), g.w.b(g.x + 0x1B)
    b.put(at, f'san14-scenario-edit 2\nformbase 21 0 {place}\nformation 21 0 90\nforceform {g.force} {place} 21\n\0'.encode())
    b.call_ours('edit', '*s+8', at, stays=True)
    for name, h in places.items():
        g.ask_points(b, 'points_' + name, h)
        for points in (0, 73) if name == 'ashore' else (0,):
            g.flood(b, f'{name}{points}', h, points)
            CASES.append((name, h, points, entered[name]))


def judge(w, original, ours):
    g = G[0]
    for name, h, points, entered in CASES:
        said = c.compare(g, ours, f'{name}{points}', 'points_' + name, h, points, entered)
        if said:
            yield said
        side = [ours[f'points_{name}_{m}'].eax for wet in (False, True) for m in [next(m for m in c.ball(h, 6) if (g.terrain[m] in g.water) == wet and ours[f'points_{name}_{m}'].eax)]]
        if side[0] < 3 * side[1]:
            yield f'{name}: the formation of 90 is not in the game ({side})'


def note(w, original, ours): return {f'{n}{p}': c.told(G[0], original, ours, f'{n}{p}', h) for n, h, p, _ in CASES}
