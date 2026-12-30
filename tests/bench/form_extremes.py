"""진형 상성 at its limits (traits1227-6), our real editor DLL in the original's own exchange of blows (16AC00). Every limit of the three values against every other one, troops of
1 and of 65,535 soldiers on both sides, and a table where all formations say something of all others. The damage is read where the original keeps it (the 16 bits the record of a fight
adds up, 175950: node +20h -> +8), so a blow larger than the troop is seen too. Whoever is hit loses one soldier at least and never more than he has."""
import struct

WORLD, SWITCH, KINDS = 's05', ['scenario_editor.enabled'], ('diag',)
FORMS, TROOPS, SUPPLY = 0x77428, 0x16, (17, 18, 19, 20)          # a supply troop and its ships (수송, 수선): no formation a player can name, never a rule
SETS = [(s, m, l) for s in (0, 1, 99, 100, 101, 400) for m, l in ((0, 0), (1, 0), (0, 1), (999, 0), (0, 999), (999, 999), (998, 999), (999, 998))]
MEN = [(5000, 1), (5000, 2), (5000, 999), (5000, 1000), (5000, 9999), (5000, 10000), (5000, 65535), (1, 1), (1, 65535), (65535, 1), (65535, 65535)]
PLACES = [*range(1, 11), 14, 11, 12, 13, *range(15, 19), *range(21, 33), 63, 64, 65, 85, 119, 120]
ROUNDS, HAVE = 16, (20000, 65535, 3)                              # blows one after the other on one troop, in one exchange
PAIRS, CASES, FULL, MANY = [], [], [], []


def expected(damage, rule, soldiers):
    share, more, less = rule
    return damage if damage <= 0 or rule == (100, 0, 0) else max(1, min(soldiers, 9999, damage * share // 100 + more - less))


def full(a, d): return (a * 31 + d * 17) % 401


def steps(b):
    w = b.world
    armies = w.armies()
    rows = {w.q(w.root + FORMS + 8 * n): n for n in range(1, 21)}
    said = b.ask([(0x22E690, x) for _, x in armies] + [(0x22CAD0, x) for _, x in armies])
    force, form = [a.eax for a in said[:len(armies)]], [rows.get(a.rax, 0) for a in said[len(armies):]]
    PAIRS.clear(); CASES.clear(); FULL.clear(); MANY.clear()
    seen = set()
    every = [(i, j) for i in range(len(armies)) for j in range(len(armies)) if force[i] and force[j] and force[i] != force[j] and form[i] and form[j] and form[i] not in SUPPLY and form[j] not in SUPPLY]
    for i, j in every:
        if (form[i], form[j]) not in seen:
            seen.add((form[i], form[j]))
            PAIRS.append((armies[i], form[i], armies[j], form[j]))
    b.service('editor.lab')

    def edits(name, lines):
        text = b'san14-scenario-edit 2\n' + '\n'.join(lines).encode() + b'\n\0'
        b.put(at, text)
        b.call_ours(name, '*s+8', at, stays=True)
        b.ready()

    def blow(name, one, two):
        p = w.spare(0x180)
        rec, node, fight = p + 0xA8, p + 0xC8, p + 0x100
        b.put(p + 0xA0, struct.pack('<Q', node))
        b.put(rec, struct.pack('<HHI', one, 0, 0x1B) + bytes(0x18))
        b.put(node, struct.pack('<QHHI', rec, two, 0, 0x1B) + bytes(0x10) + struct.pack('<Q', fight) + bytes(0x10))
        return p, fight

    at = w.spare(0x8000)
    first = PAIRS[:1] + PAIRS[-1:]
    nodes = {(k, m): blow(None, one[0], two[0]) for k, (one, _, two, _) in enumerate(first) for m in (0,)}
    for r, rule in enumerate(SETS):
        said = [f'formmatch {a} {d + 256 * k} {v}' for _, a, _, d in first for k, v in enumerate(rule) if v != (100, 0, 0)[k]]
        edits(f'edit_{r}', dict.fromkeys(said))
        for m, (his, mine) in enumerate(MEN):
            for k, ((_, x), _, (_, y), _) in enumerate(first):
                b.put16(x + TROOPS, his), b.put16(y + TROOPS, mine), b.ready()
                p, fight = nodes[k, 0]
                b.call(f'blow_{r}_{m}_{k}', 0x16AC00, p)
                CASES.append((f'blow_{r}_{m}_{k}', rule, mine, y, fight))
    # every formation there can be against every other one: some 1,000 lines at once (32 KB of the 64 the bench has)
    own = [f'formbase {n} 0 {1 + n % 10}' for n in range(21, 121)]
    edits('edit_full', own + [f'formmatch {a} {d} {full(a, d)}' for a in PLACES for d in PLACES if full(a, d) != 100])
    for k, ((n, x), a, (m, y), d) in enumerate(PAIRS[:60]):
        b.put16(x + TROOPS, 7000), b.put16(y + TROOPS, 7000), b.ready()
        p, fight = blow(None, n, m)
        b.ready()
        b.call(f'full_{k}', 0x16AC00, p)
        FULL.append((f'full_{k}', (full(a, d), 0, 0), 7000, y, fight))
    # many against one: each takes its soldiers at once, and the original adds the blows up in 16 bits
    chosen, used = [], set()                                                                       # a troop without soldiers is gone from the exchange: each time two others
    for one, a, two, d in PAIRS:
        if len(chosen) < len(HAVE) and not {one[0], two[0]} & used:
            used |= {one[0], two[0]}
            chosen.append((one, a, two, d))
    edits('edit_many', dict.fromkeys(f'formmatch {a} {d + 256 * k} {v}' for _, a, _, d in chosen for k, v in ((0, 400), (1, 999))))
    for have, ((n, x), _, (m, y), _) in zip(HAVE, chosen):
        p, fight = blow(None, n, m)
        b.put16(x + TROOPS, 65535), b.put16(y + TROOPS, have), b.ready()
        for i in range(ROUNDS):
            b.call(f'many_{have}_{i}', 0x16AC00, p, stays=True)
            b.get(f'left_{have}_{i}', y + TROOPS, 2), b.get(f'sum_{have}_{i}', fight + 8, 2)
        MANY.append(have)


def word(answers, name): return struct.unpack('<H', answers[name].bytes[:2])[0]


def dealt(answer, fight):
    v = next((v for a, _, v in answer.changes if a == fight + 8), 0)
    return v & 0xFFFF


def judge(w, original, ours):
    for name in [f'edit_{r}' for r in range(len(SETS))] + ['edit_many', 'edit_full']:
        if ours[name].fault or ours[name].eax & 0x80000000:
            yield f'{name}: the edits are refused: {ours[name]}'
    hits = 0
    for name, rule, have, y, fight in CASES + FULL:
        was, now = original[name], ours[name]
        if now.fault or was.fault:
            yield f'{name} {rule}: {now} / {was}'
            continue
        before, after = dealt(was, fight), dealt(now, fight)
        hits += before > 0
        if after != expected(before, rule, have):
            yield f'{name} {rule}, {have} soldiers: the original deals {before}, ours {after}, the rule says {expected(before, rule, have)}'
        left = next((v >> 8 * ((y + TROOPS) & 7) & 0xFFFF for a, _, v in now.changes if a == (y + TROOPS) & ~7), have)
        if left != have - min(have, after):
            yield f'{name} {rule}: {have} soldiers, {after} dealt, {left} left'
    if len(MANY) != len(HAVE):
        yield f'only {len(MANY)} victims'
    for have in MANY:
        men, total = have, 0
        for i in range(ROUNDS):
            now, left = word(ours, f'sum_{have}_{i}') - total, word(ours, f'left_{have}_{i}')
            if ours[f'many_{have}_{i}'].fault or left != men - now or men and now < 1:
                yield f'blow {i} on {have}: {men} soldiers, {now} dealt, {left} left'
                break
            men, total = left, total + now
    if hits < len(CASES + FULL) * 0.9:
        yield f'only {hits} of {len(CASES + FULL)} blows hit'


def note(w, original, ours):
    d = [(dealt(original[n], f), dealt(ours[n], f)) for n, _, _, _, f in CASES + FULL]
    return {'blows': len(d), 'many against one (had, dealt, by the original)': [(h, word(ours, f'sum_{h}_{ROUNDS - 1}'), word(original, f'sum_{h}_{ROUNDS - 1}')) for h in MANY], 'rules': len(SETS), 'formation pairs': len(FULL), 'lines at once': ours['edit_full'].eax, 'original': f'{min(x for x, _ in d)}..{max(x for x, _ in d)}', 'ours': f'{min(x for _, x in d)}..{max(x for _, x in d)}'}
