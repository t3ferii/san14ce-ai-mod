"""The outline of a turn is where the troop really gets in ten days (move1229-1), with the original's formations: from the water ashore, from the shore into a
ship, with points left over, under an enemy's hold, between other troops, at the rapids. Off = the original's numbers to the byte. A count that is stopped gives its work back."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import outline_count as c
WORLD, SWITCH, BESIDE = 's05', ['officer_ui.move_estimate'], ['officer_ui.route_display']      # with 경로 표시 on the hook stands and only the switch is off
KIND = 'fault'                                                                                  # B7D0 answers nothing: what is left in rax and xmm0 is not compared, every byte it writes is
G, CASES = [], []


def known_off(w): return {0x70000100EBF8: 'a freed slot of the list pool keeps an address on the stack, and the stack is one call deeper through our entry'}


def steps(b):
    g = c.Ground(b)
    G[:], CASES[:] = [g], []
    b.call('made', 0x9930, c.BASE + c.WORK, stays=True)
    places = {'ashore': g.shore(b, c.WATER, c.LAND, 0), 'aboard': g.shore(b, c.LAND, c.WATER, 0), 'held': g.shore(b, c.WATER, c.LAND, 100), 'crowd': g.beside(), 'rapids': g.rapids()}
    for name, h in places.items():
        if h is None:
            CASES.append((name, None, 0, None))
            continue
        entered = g.open_cells(b, h)
        g.ask_points(b, 'points_' + name, h)
        for points in (0, 73) if name in ('ashore', 'aboard') else (0,):
            g.flood(b, f'{name}{points}', h, points)
            CASES.append((name, h, points, entered))
    h = places['ashore']
    g.flood(b, 'stopped', h, 0, 1)
    g.flood(b, 'again', h)


def judge(w, original, ours):
    g = G[0]
    for name, h, points, entered in CASES:
        if h is None:
            yield f'{name}: no such place on this map'
            continue
        said = c.compare(g, ours, f'{name}{points}', 'points_' + name, h, points, entered)
        if said:
            yield said
    if c.cells(ours['stopped_cells'].bytes) != c.cells(original['stopped_cells'].bytes) or ours['stopped_stop'].bytes != bytes(4) or ours['stopped_flags'].bytes != bytes(4):
        yield 'a count that is stopped does not end as the original does'
    if ours['again_cells'].bytes != ours['ashore0_cells'].bytes:
        yield 'the count after a stopped one is another one'


def note(w, original, ours): return {f'{n}{p}': c.told(G[0], original, ours, f'{n}{p}', h) for n, h, p, _ in CASES if h is not None}
