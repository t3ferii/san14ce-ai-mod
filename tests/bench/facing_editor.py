"""앞·옆·뒤 of the editor (facing1228): the whole test of facing.py once more, with a scenario that says other cells and shares. Edited formations, two of the player's own that stand
in the places of 어린 and 안행 for every force; a cell three away; a reach made shorter; a formation that attacks behind itself alone; and formations about which nothing is said: the original's."""
import copy, importlib.util, os

S = importlib.util.spec_from_file_location('facing_for_editor', os.path.join(os.path.dirname(__file__), 'facing.py'))
F = importlib.util.module_from_spec(S)
S.loader.exec_module(F)
WORLD, SWITCH, KINDS = 's05', ['scenario_editor.enabled'], ('diag',)
FIRST = copy.deepcopy(F.PLAN)
for k, r in FIRST.items():                                                                  # nothing said: every cell the formation reaches, no side and no rear; the zones are those of the table
    r['atk'], r['hs'], r['hr'] = ''.join('01'[F.ring_of(i) <= F.OWN.get(int(k), 1)] for i in range(36)), 100, 100
F.PLAN.clear(); F.PLAN.update(copy.deepcopy(FIRST))
OPS, FORCES = [], 51


def say(form, base, cells=(), side=0, rear=0):
    """Edits of a formation, and the rule that must hold for it: the original's reach of `base` with them. cells: {place: (attacked, zone)}."""
    r = copy.deepcopy(FIRST[str(base)])
    atk, zone = list(r['atk']), list(r['zone'])
    for i, (hit, z) in dict(cells).items():
        atk[i], zone[i] = '01'[hit], z
        OPS.append(f'formface {form} {2 + i} {1 + "fsr".index(z) + 3 * hit}')
    for k, v in enumerate((side, rear)):
        if v:
            r['hs' if k == 0 else 'hr'] = v
            OPS.append(f'formface {form} {k} {v}')
    atk[0] = '1'                                                                               # told or not: the cell straight ahead is always attacked (formrules1228-9)
    r['atk'], r['zone'] = ''.join(atk), ''.join(zone)
    return r


NEW = {
    1: say(21, 1, {3: (1, 'f'), 6: (1, 's'), 0: (0, 'f')}, 0, 250),                            # our own from 어린, in the place of 어린: what is said about 어린 itself must not count
    4: say(4, 4, {i: (int(i == 3), 'r' if i == 0 else 's') for i in range(6)}, 400, 1),        # attacks behind itself, and straight ahead as always
    6: say(6, 6, {18: (1, 'f'), 19: (1, 's')}, 50, 0),                                         # three cells
    3: dict(copy.deepcopy(FIRST['1']), atk='1' * 18 + '0' * 18, hr=175),                       # in the place of 안행: our own from 어린 with a reach of two cells, and only the rear said
    11: say(11, 11, {0: (0, 'r')}, 200, 300),
    13: say(13, 13, {i: (0, 'f') for i in range(6, 18)}, 0, 130),                              # 누선 with one cell
}
SUPPLY = {100 + k: r for k, r in ((1, say(1, 1, {i: (1, 'r') for i in range(36)}, 399, 399)), (3, say(3, 3, {i: (0, 's') for i in range(18)}, 1, 1)))}  # a 수송 부대 is never read as another formation
F.PLAN.update({str(k): v for k, v in (NEW | SUPPLY).items()})
F.RULED = lambda w, a, form: form + 100 if w.b(a + 0x10) == 2 and form in (1, 3) else form
F.OWN[103] = 2
F.reaches = lambda form: (F.OWN.get(form, 1), max(F.OWN.get(form, 1), 3 if '1' in F.PLAN[str(form)]['atk'][18:] else 2 if '1' in F.PLAN[str(form)]['atk'][6:] else 1))
OPS = ['formbase 21 0 1', 'formbase 22 0 1', 'shipdef 22 0 1', 'formface 22 1 175'] + [f'forceform {force} {place} {form}' for force in range(1, FORCES + 1) for place, form in ((1, 21), (3, 22))] + OPS


def steps(b):
    row = b.world.q(b.world.root + 0x77428 + 8 * 3)                                            # as strong as 안행, so that a blow comes to the original's
    OPS.extend(f'formation 22 {k} {b.world.b(row + at)}' for k, at in enumerate((0x7F, 0x83, 0x84, 0x85, 0x86)))
    F.told(b, OPS)
    F.fight(b)


def judge(w, original, ours):
    yield from F.judge(w, original, ours)
    if F.STATE.get('note') and not F.STATE['note']['looks and attacks nobody']:
        yield 'nobody looks at an enemy its cells do not meet: too little is tried'


def note(w, original, ours): return F.STATE.get('note')
