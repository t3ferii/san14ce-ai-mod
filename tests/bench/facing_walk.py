"""진형 방향 전투, the walk (formrules1228-11): 2B2390 asks 2C9330 for every troop whether it walks on today (the CALL at 2B23F6). A troop that goes for an enemy troop stands still where it
can attack him by turning alone and goes on where it cannot; a march, a retreat, a halted troop and a formation nobody said anything about stay with the original's answer. In front of a city, a
gate or a building a formation that attacks farther than the original's reach stops at the first cell it attacks them from, and walks up to walls that have 1 left (formrules1228-19); any
other stays where the original stops, unless none of its cells reaches them from there. 안행 attacks three cells straight ahead and never two, 봉시 two cells ahead, 어린 only what is beside it."""
import importlib.util, os, struct


def beside(name):
    s = importlib.util.spec_from_file_location('walk_' + name, os.path.join(os.path.dirname(__file__), name + '.py'))
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


F = beside('facing')
WORLD, SWITCH, KINDS, BASE = 's05', ['scenario_editor.enabled'], ('diag',), F.BASE
CALL, CODE, NONE = 0x2B23F6, 0x1B5C90 + 16, 48400
HITS = {1: {0}, 2: {0, 6}, 3: {0, 18}, 5: 'shares', 7: None}                                                # the cells said to be attacked; None: nothing is said
SAID, BASES, PART = [], [], ['troops']                                                     # facing_walk_base.py asks the other half, so that the two run side by side


def edits(): return [f'formface {f} {2 + i} {4 if i in hits else 1}' for f, hits in HITS.items() if isinstance(hits, set) for i in range(36)] + ['formface 5 0 150', 'formface 5 1 80']


def can(form, p):
    """Whether it attacks the place p when it turns to it as well as it can (two ways are equal at a corner of the second ring)."""
    least = min(F.off(F.angle(p), m * 600) for m in range(6))
    return any(F.off(F.angle(p), m * 600) == least and F.seen(p, m) in HITS[form] for m in range(6))


def steps(b):
    F.told(b, edits())
    w = b.world
    SAID.clear()
    BASES.clear()
    b.stub(0x2CC630, 1, 'everybody is an enemy')
    b.stub(0x1B5C90, 0, 'what is shown when a troop meets another')
    b.put(BASE + CODE, b'\x4C\x8D\x1D' + struct.pack('<i', CALL + 5 - CODE - 7) + b'\x49\x63\x43\xFC\x4C\x01\xD8\xFF\xE0')   # lea r11,[behind the CALL]; movsxd rax,[r11-4]; add rax,r11; jmp rax: whoever stands there
    b.get('call_walk', BASE + CALL, 5)
    armies = w.armies()
    home = {n: w.w(a + 0x2A) for n, a in armies}
    towns = [x.rax for x in b.ask([(0x32E3B0, w.root, k) for k in range(1, 47)])]
    middle = [x.eax for x in b.ask([(0x22F190, t) for t in towns])]
    gates = [x.eax for x in b.ask([(0x22F190, g.rax) for g in b.ask([(0x32E3B0, w.root, k) for k in range(52, 62)])])]

    def one(name, a, form, at, order, kind, target, way=NONE, hunt=None, halted=0):
        b.put(a + 0x1B, bytes([form] * 2))
        b.put16(a + 0x2A, at)
        b.put16(a + 0x2C, way)
        b.put(a + 0x37, struct.pack('<BBBH', order, kind, 0, target))
        b.put(a + 0x3C, struct.pack('<BBH', 0x1B if hunt else 0xFF, 0, hunt or 0))
        b.put(a + 0x24, bytes([halted, 0]))
        b.ready()
        b.call(name, CODE, a)

    n_ = 0
    for i, (n, a) in enumerate(armies[:24]):
        m = next(m for m, x in armies[(i * 5 + 3) % len(armies):] + armies if m != n)
        one(f'gate_{i}', a, 7, F.ring(home[m], 3)[0] or home[m], 7, 0x1B, m)                      # nobody spoke of 추행: 1 = nothing but the distance decides about this troop
        for j in range(8 if PART[0] == 'troops' else 0):
            form, k = (3, 2, 1, 7)[(i + j) % 4], 1 + (i + j // 2) % 3
            at = F.ring(home[m], k)[(i * 7 + j * 5) % (6 * k)]
            if at is None:
                continue
            p, far = F.spot(at, home[m]), F.ring(home[m], 3)[(i + 9) % 18] or at
            for what, args in (('attack', (7, 0x1B, m)), ('hunt', (1, 9, far, NONE, m)), ('way', (7, 0x1B, m, far)), ('march', (1, 9, far)), ('halted', (7, 0x1B, m, NONE, None, 3)), ('back', (0xB, 5, 1, NONE, m))):
                name = f'{what}_{i}_{j}'
                SAID.append((name, what, i, form, p))
                one(name, a, form, at, *args)
        t = i % len(towns)
        for kind, id_, order in ((5, t + 1, 4), (6, i % 10 + 1, 5)) if PART[0] == 'walls' else ():
            mid = middle[t] if kind == 5 else gates[i % 10]
            wall = w.q(w.root + 0x6DA98 + 8 * w.w(w.cell(mid) + 0x1A))
            for k in (1, 2, 3, 4):
                for form in (1, 2, 3, 5, 7):
                    if kind == 5 and k == 1:
                        continue
                    at = F.ring(mid, k)[(i * 7 + form) % (6 * k)]
                    if at is None or w.w(w.cell(at) + 0x1A):
                        continue
                    for left in (900, 1):
                        name = f'base{kind}_{i}_{k}_{form}_{left}'
                        BASES.append((name, i, kind, k, form, left, at, mid))
                        b.put16(wall + 0x14, left)
                        one(name, a, form, at, order, kind, id_)
    near = F.ring(home[armies[1][0]], 3)[0]
    one('nobody', armies[0][1], 3, near, 7, 0x1B, 0)                                             # its target is gone


STATE = {}


def judge(w, original, ours):
    if F.refused(ours):
        yield F.refused(ours)
        return
    if ours['call_walk'].bytes == original['call_walk'].bytes:
        yield 'the hook is not in: nothing is tried'
    count = {}
    for name, what, i, form, p in SAID:
        was, now = original[name], ours[name]
        if now.fault or was.fault:
            yield f'{name}: {now} / the original {was}'
            continue
        first, free = was.eax & 0xFF, original[f'gate_{i}'].eax & 0xFF
        want = first
        if what in ('attack', 'hunt') and isinstance(HITS[form], set):
            want = 0 if can(form, p) else int(free)
        count[what, first, want] = count.get((what, first, want), 0) + 1
        if bool(now.eax) != bool(want):
            yield f'{name}: formation {form}, the enemy at {p}: ours {now.eax}, must be {want}, the original {first}'
    for name, i, kind, k, form, left, at, mid in BASES:
        was, now = original[name], ours[name]
        if now.fault or was.fault:
            yield f'{name}: {now} / the original {was}'
            continue
        first, free, hits, own = was.eax & 0xFF, original[f'gate_{i}'].eax & 0xFF, HITS[form], 2 if form == 3 else 1
        want = first
        if isinstance(hits, set):
            reach = max(F.ring_of(x) for x in hits)
            far = reach if reach > own else 3
            id_ = w.w(w.cell(mid) + 0x1A)
            tiles = [F.spot(at, c) for d in range(1, far + 1) for c in F.ring(at, d) if c is not None and w.w(w.cell(c) + 0x1A) == id_ and (kind == 5 or k <= far)]
            if tiles:
                on = int(bool(first or free))
                if reach <= own:
                    want = first if any(p[0] <= own and can(form, p) for p in tiles) else on
                elif left == 1:
                    want = 0 if k == (2 if kind == 5 else 1) else on
                else:
                    want = 0 if any(can(form, p) for p in tiles) else on
        key = ('city' if kind == 5 else 'gate') + ('' if left > 1 else ' at 1'), first, want
        count[key] = count.get(key, 0) + 1
        if bool(now.eax) != bool(want):
            yield f'{name}: formation {form} at {at}, {k} from the middle {mid}: ours {now.eax}, must be {want}, the original {first}'
    if bool(ours['nobody'].eax) != bool(original['nobody'].eax & 0xFF):
        yield f"without a target: {ours['nobody']} / the original {original['nobody']}"
    STATE['note'] = {f'{k[0]} {k[1]}->{k[2]}': v for k, v in sorted(count.items())}
    for k in (('attack', 1, 0), ('attack', 0, 1), ('attack', 1, 1), ('attack', 0, 0), ('hunt', 1, 0), ('hunt', 0, 1), ('way', 1, 1), ('march', 1, 1), ('halted', 0, 0), ('back', 1, 1), ('city', 1, 0), ('city', 0, 0), ('city', 1, 1), ('city at 1', 1, 1), ('city at 1', 0, 0), ('gate', 1, 0), ('gate', 0, 1), ('gate', 0, 0), ('gate at 1', 0, 0)):
        if (k[0][:4] in ('city', 'gate')) == (PART[0] == 'walls') and not count.get(k):
            yield f"too little is tried: no {k[0]} {k[1]}->{k[2]} in {STATE['note']}"


def note(w, original, ours): return STATE.get('note')
