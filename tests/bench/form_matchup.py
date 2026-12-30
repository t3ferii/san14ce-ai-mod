"""진형 상성 (traits1227-2), our real editor DLL in the original's own exchange of blows. 16AC00 works a list of exchanges out whole (the damage 16B730, the tactics 170D80,
the loss 175950): every pair of a real game's troops whose formations the edits speak of loses what the rule says, all others what the original takes. Beside it 9162F0, the
gauge of ten days, which asks 16B180 itself: what is shown is what comes. One force has a formation of the player's (120, a copy of 1) in the place of 1: the rule
of 120 counts for it. Supply troops (19) have no formation the player can name. The edits come through the diagnostic service editor.lab."""
import struct
WORLD, SWITCH, KINDS = 's05', ['scenario_editor.enabled'], ('diag',)
FORMS, TROOPS, SUPPLY, OWN = 0x77428, 0x16, 19, 120
PAIRS, RULES, OUT = [], {}, [0]


def rule(a, d):
    """What the edits say of a against d: share in percent, soldiers more, soldiers less. A third of all pairs says nothing."""
    k = (a * 7 + d * 3) % 9
    return {0: (150, 0, 0), 1: (40, 0, 0), 2: (100, 35, 0), 3: (100, 0, 12), 4: (0, 0, 0), 5: (230, 20, 45)}.get(k)


def expected(damage, a, d, soldiers):
    if damage <= 0 or (a, d) not in RULES:
        return damage
    share, more, less = RULES[a, d]
    return max(1, min(soldiers or 9999, 9999, damage * share // 100 + more - less))


def steps(b):
    w = b.world
    armies = w.armies()
    rows = {w.q(w.root + FORMS + 8 * n): n for n in range(1, 21)}
    said = b.ask([(0x22E690, x) for _, x in armies] + [(0x22CAD0, x) for _, x in armies])
    force, form = ([a.eax for a in said[:len(armies)]], [rows.get(a.rax, 0) for a in said[len(armies):]])
    PAIRS.clear(); RULES.clear()
    count = {}
    for f, k in zip(force, form):
        if f and k == 1:
            count[f] = count.get(f, 0) + 1
    swapped = max(count, key=count.get)                                                       # the force with most troops in formation 1
    stands = [OWN if f == swapped and k == 1 else k for f, k in zip(force, form)]
    for i, (n, x) in enumerate(armies):
        for j, (m, y) in enumerate(armies):
            if force[i] and force[j] and force[i] != force[j] and form[i] and form[j] and w.w(x + TROOPS) and w.w(y + TROOPS) and (i * 5 + j) % (70 if SUPPLY in (form[i], form[j]) else 3) == 0:
                PAIRS.append((n, x, stands[i], m, y, stands[j]))
    RULES.update({(a, d): rule(a, d) for a in [*range(1, 15), OWN] for d in [*range(1, 15), OWN] if rule(a, d)})
    text = f'san14-scenario-edit 2\nformbase {OWN} 0 1\nforceform {swapped} 1 {OWN}\n' + ''.join(f'formmatch {a} {d + 256 * k} {v}\n' for (a, d), r in RULES.items() for k, v in enumerate(r) if v != (100, 0, 0)[k])
    at = w.spare(len(text) + 16)
    b.put(at, text.encode() + b'\0')
    lists = []
    for n, x, _, m, y, _ in PAIRS:                                                            # +A0h the first exchange: the attacker's record, the one that is hit in place, the next at +30h
        p = w.spare(0x100)
        lists.append(p)
        rec, node = p + 0xA8, p + 0xC8
        b.put(p + 0xA0, struct.pack('<Q', node))
        b.put(rec, struct.pack('<HHI', n, 0, 0x1B) + bytes(0x18))
        b.put(node, struct.pack('<QHHI', rec, m, 0, 0x1B) + bytes(0x28))
    b.put(plain := w.spare(64), b'san14-scenario-edit 2\n\0')                                  # the next game, which has no such line: nothing of the last one may stay
    b.service('editor.lab')
    b.call_ours('edit', '*s+8', at, stays=True)
    b.ready()
    for i, p in enumerate(lists):
        b.call(f'blow_{i}', 0x16AC00, p)
    out = OUT[0] = w.spare(16)
    for i, (n, x, _, m, y, _) in enumerate(PAIRS):
        b.call(f'gauge_{i}', 0x9162F0, y, x, out, out + 4, out + 8)
    b.call_ours('plain', '*s+8', plain, stays=True)
    for i, p in enumerate(lists):
        b.call(f'after_{i}', 0x16AC00, p)



def troops(w, answer, army):
    """The soldiers of a troop after the call (the changes are eight bytes at a time)."""
    at = army + TROOPS
    now = next((v for a, _, v in answer.changes if a == at & ~7), None)
    return w.w(at) if now is None else now >> 8 * (at & 7) & 0xFFFF


def gauge(answer):
    """The first two numbers 9162F0 writes, in the memory of this test."""
    v = next((v for a, _, v in answer.changes if a == OUT[0]), 0)
    return struct.unpack('<2f', struct.pack('<Q', v))


def judge(w, original, ours):
    if ours['edit'].eax & 0x80000000 or not ours['edit'].eax:
        yield f"the edits are refused: {ours['edit']}"
        return
    seen = {}
    for i, (n, x, a, m, y, d) in enumerate(PAIRS):
        was, now, have = original[f'blow_{i}'], ours[f'blow_{i}'], w.w(y + TROOPS)
        if now.fault:
            yield f'troop {n} against {m}: {now}'
            continue
        lost, loses = have - troops(w, was, y), have - troops(w, now, y)
        want = expected(lost, a, d, have)
        seen.setdefault(RULES.get((a, d)), []).append((lost, loses))
        if loses != want:
            yield f'troop {n} (formation {a}) against {m} ({d}), {have} soldiers: the original takes {lost}, ours {loses}, the rule {RULES.get((a, d))} says {want}'
        if (a, d) not in RULES and not now.same(was):
            yield f'troop {n} against {m}: nothing is said of {a} against {d}, yet something differs'
    for i, (n, x, a, m, y, d) in enumerate(PAIRS):
        if not ours[f'after_{i}'].same(original[f'after_{i}']):
            yield f'troop {n} (formation {a}) against {m} ({d}): the rule is still there in a game without it'
    if len(seen) < 6 or None not in seen or not any(lost for v in seen.values() for lost, _ in v):
        yield f'too little is tried: {({k: len(v) for k, v in seen.items()})}'
    if not any(OWN in (a, d) and (a, d) in RULES for _, _, a, _, _, d in PAIRS):
        yield 'the formation of the player is in no pair'
    read = 0
    for i, (n, x, a, m, y, d) in enumerate(PAIRS):                                            # what is left and what goes in ten days, as parts of the same whole
        was, now, have = original[f'gauge_{i}'], ours[f'gauge_{i}'], w.w(y + TROOPS)
        whole, goes = sum(gauge(was)), gauge(now)[1]
        a_day = round(gauge(was)[1] / whole * have / 10) if whole else 0                      # the original's guess for a day: not always what a blow takes, the state of a fight is not in it
        if now.fault or not whole:
            yield f'the gauge of {n} against {m}: {now} / {was}'
        elif gauge(was)[0] > 0:                                                               # not empty: the guess can be read from it
            read += 1
            if abs(goes - whole * min(have, 10 * expected(a_day, a, d, have)) / have) > 2e-3 * max(1, whole):
                yield f'the gauge of {n} against {m}: {gauge(now)}, the original {gauge(was)}: {a_day} of {have} a day, the rule {RULES.get((a, d))}'
        elif (a, d) not in RULES and gauge(now) != gauge(was):
            yield f'the gauge of {n} against {m} differs and nothing is said of {a} against {d}'
    if read < 40:
        yield f'only {read} gauges can be read'


def note(w, original, ours):
    lost = [w.w(y + TROOPS) - troops(w, original[f'blow_{i}'], y) for i, (_, _, _, _, y, _) in enumerate(PAIRS)]
    return {'pairs': len(PAIRS), 'edits': ours['edit'].eax, 'formations': sorted({p[2] for p in PAIRS}), 'the original takes': f'{min(lost)}..{max(lost)}', 'pairs with a rule': sum((p[2], p[5]) in RULES for p in PAIRS), 'gauges changed': sum(gauge(ours[f'gauge_{i}']) != gauge(original[f'gauge_{i}']) for i in range(len(PAIRS)))}
