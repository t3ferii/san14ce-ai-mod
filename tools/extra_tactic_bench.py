"""The original's own code with tactics above 200 in it (traits1227-5..7, src/extra_tactics.h; docs/TRAIT_TACTIC_FORMATION_RESEARCH.md 2).

    python -X utf8 tools/extra_tactic_bench.py [--world s05]          tools/build_extra_traits_fixture.ps1 first: its exe writes the relays

The measure is the original itself. Every tactic of every officer and troop is there twice: once as one of its own numbers, in the untouched game, once as a number of
ours, in the game with our relays: the slot holds the number it was made after, the cell beside it ours. Every answer and every byte written has to be the same, our number
and our record standing where theirs stand. Where the original stores a tactic in a byte there has to be the original's number, and ours in the cell beside it.
 none   our relays and nobody with a tactic of ours: the original to the byte
 same   ours are copies: 256..455, so the low byte is another tactic's number (256 -> 0, 300 -> 44); the original's records stay encoded, ours are plain
 edge   what the original cannot have, against the rule: ten slots with ten tactics made after one, the first and the last number, a cell whose slot holds something else now, numbers
        around the ends in a troop's plan (the original's own answer for those that are not ours), a troop three times with the same base, officers outside the table
 other  the contents are changed (in the original: in the record itself, in ours: in our record, the original's stays as it was): 1056..1255, the last one there is
What is asked: records, officers, troops, choosing the tactics of a troop, making a troop, learning, blows with the tactics that go off in them (16AC00 -> 170D80 -> 173DD0
-> 1798B0) and the player's own order (174F40)."""
import argparse, collections, concurrent.futures, os, struct, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import original_bench as ob
P, B = struct.pack, ob.BASE
CAVE, DATA, CAVE_END = 0xC89AC0, 0xC90000, 0xC9A858      # one big function of a library: its room takes the relays and what they read (bench only)
POOL, POOL_END = 0x27D4100, 0x27D41B8                  # handles and nodes of the lists (San14Library functions.md)
OBJECTS, ROWS, ARMIES = 0x610000800000, 0x610000A00000, 0x610000C00000
FIRST, LAST, SIZE, TABLE, FORMS, HEXES = 256, 1255, 0x90, 0x774D0, 0x77428, 0xE270


def relays(data):
    exe = os.path.join(ob.ROOT, 'build', 'development', 'extra_tactics_fixture.exe')
    r = subprocess.run([exe, 'emit', f'{B:X}', f'{B + CAVE:X}', f'{data:X}'], capture_output=True, text=True)
    assert r.returncode == 0, 'the relays do not reach'
    out = [(int(a, 16), bytes.fromhex(b)) for a, b in (l.split() for l in r.stdout.split('\n') if l)]
    assert B + CAVE + len(out[-1][1]) <= data and not any(CAVE <= a - B < CAVE_END for a, _ in out[:-2])
    return out


BASE_OF, BASE_AT, DATA_SIZE = 56, 56 + 2 * (LAST + 1), 56 + 2 * (LAST + 1) + 36 * (LAST - FIRST + 1)      # struct Data, src/extra_tactics.h


def edge(a, w, lab, code, data, rec, plain, idle, out):
    """Ours alone against the rule (extra_tactics.h slot_number, next_held), the original where it has an answer."""
    made = [256, 1255, 257, 1254, 511, 512, 700, 455, 456, 1000]                           # ten after one tactic, not in order
    some = idle[3::41][:24]; bases = [6, 17, 31, 99, 1, 183]
    forms = [w.q(w.root + FORMS + 8 * f) for f in range(1, 15)]
    odd = [-1, 0, 1, 199, 200, 201, 255, 256, 257, 1254, 1255, 1256, 32767, 65535, 65536 + 256, 0x7FFFFFFF]
    plans = [w.spare(0x80) for _ in odd] + [w.spare(0x80)]

    def run(mod):
        b = ob.Bench(w, lab); d = bytearray(DATA_SIZE); want = {}
        struct.pack_into('<6Q', d, 0, OBJECTS - FIRST * SIZE, OBJECTS, OBJECTS + (LAST - FIRST + 1) * SIZE, ROWS, ARMIES, data + BASE_AT)
        for i, n in enumerate(made): struct.pack_into('<H', d, BASE_OF + 2 * n, 6); struct.pack_into('<9I', d, BASE_AT + 36 * (n - FIRST), *[6 * SIZE] * 9)
        if mod:
            b.put(data, bytes(d))
            for at, x in code: b.put(at, x)
            for n in made: b.put(OBJECTS + (n - FIRST) * SIZE, plain[6][:0x70] + bytes(0x18) + plain[6][0x88:])
        for i, (n, p) in enumerate(some):
            t = bases[i % 6] if i % 4 == 3 else 6                                         # every fourth: the slots were given another tactic since: the cells do not count
            b.put(p + 0x130, bytes([t] * 10)); want[n] = [t if t != 6 else m for m in made]
            if mod: b.put(ROWS + 64 * n, b''.join(P('<HH', 6, m) for m in made))
        for q, v in zip(plans, odd): b.put(q, P('<26i', idle[0][0], 100, 3000, 1, 1, v if v < 2 ** 31 else v - 2 ** 32, 0, 0, *([0] * 18)))
        b.put(plans[-1], P('<26i', idle[0][0], 100, 3000, 1, 1, 256, 1255, 256, *([0] * 18)))
        b.put(B + 0x1B94E10, bytes(8)); [b.stub(x, 0, 'no plans') for x in (0xB6F90, 0xD41C0, 0xD42B0)]
        b.ready(); w.new.clear()
        q = [('slot', 0x22BD60, p, k) for _, p in some for k in range(10)] + [('holds', 0x93770, p, v) for _, p in some for v in made + [6, 255, 258, 1256, 0, 65792]]
        q += [('choice', f, p, z, out) for _, p in some for z in forms for f in (0xD1120, 0xD3C70)] + [('plan', 0x2D4C80, x) for x in plans]
        return q, b.ask([x[1:] for x in q]), want
    q, ro, want = run(False); _, rm, _ = run(True); bad = seen = 0
    who = {p: n for n, p in some}; chosen = {}
    for x, o, m in zip(q, ro, rm):
        why = None; mem = lambda r, at, n: bytes(next((c[2] >> 8 * ((at + j) & 7) & 255 for c in r.changes if c[0] == (at + j) & ~7), None) if any(c[0] == (at + j) & ~7 for c in r.changes) else w.read(at + j, 1)[0] for j in range(n))
        if m.fault: why = f'{m!r}'
        elif x[0] in ('slot', 'holds') and want[who[x[2]]][0] < FIRST: why = None if m.eax == o.eax else f'answer {m.eax}, the original {o.eax}'      # 183 is no officer's: 0
        elif x[0] == 'slot': why = None if m.eax == want[who[x[2]]][x[3]] else f'answer {m.eax}, the rule {want[who[x[2]]][x[3]]}'
        elif x[0] == 'holds': why = None if bool(m.eax) == (x[3] in want[who[x[2]]]) else f'answer {m.eax}'
        elif x[0] == 'choice':
            have, (fits, *_) = struct.unpack('<3I', mem(m, out + 0x14, 12)), struct.unpack('<3I', mem(o, out + 0x14, 12))
            row = want[who[x[2]]]; rule = tuple((sorted(set(row)) + [0, 0, 0])[:3]) if fits and row[0] >= FIRST else struct.unpack('<3I', mem(o, out + 0x14, 12))
            if row[0] >= FIRST and fits: seen += 1; why = None if have[0] == rule[0] and set(have) - {0} <= set(row) and (x[1] != 0xD3C70 or have == rule) else f'chosen {have}, the rule {rule}'
            elif have != rule: why = f'chosen {have}, the original {rule}'
        else:
            army = m.rax; k = plans.index(x[2]); n = next(i for i in range(1, 501) if w.army(i) == army); three = mem(m, army + 0x1D, 3); cells = struct.unpack('<6H', mem(m, ARMIES + 16 * n, 12))
            if x[2] == plans[-1]: ok = three == b'\6\6\6' and cells == (6, 256, 6, 1255, 6, 256)
            elif odd[k] in made: ok = three[0] == 6 and cells[:2] == (6, odd[k])
            else: ok = three == mem(o, o.rax + 0x1D, 3) and not cells[1] or (FIRST <= odd[k] <= LAST and not three[0] and not cells[1])      # nobody made that one: no base
            why = None if ok else f'plan {odd[k] if k < len(odd) else "three"}: bytes {list(three)} cells {cells}, the original {list(mem(o, o.rax + 0x1D, 3))}'
        if why:
            bad += 1
            if bad <= 8: print('    edge', x[0], [f'{v & 0xFFFFFFFFFFFF:X}' for v in x[2:]], why)
    print(f'edge  right {len(q) - bad} of {len(q)}  choices among ten after one tactic {seen}')
    return bad


def bases(a, w, lab, code, data, rec, plain, idle):
    """22BD60 for ours after each of the 200, as they are and with the bit that says nobody has it (+44h, 2) the other way: ours where the original answers a number, 0 where it answers 0."""
    some = [p for _, p in idle[:200]]; ids = {n: p for n, p in idle}; back = {p: n for n, p in ids.items()}
    turned = lambda t: plain[t][:0x44] + bytes([plain[t][0x44] ^ 2]) + plain[t][0x45:0x70] + bytes(0x18) + plain[t][0x88:]

    def run(mod, flip, empty=False):                                                          # empty: the slot holds 0, as it does while the original one is switched off (226DB0 would make all ten 1)
        b = ob.Bench(w, lab); d = bytearray(DATA_SIZE)
        struct.pack_into('<6Q', d, 0, OBJECTS - FIRST * SIZE, OBJECTS, OBJECTS + (LAST - FIRST + 1) * SIZE, ROWS, ARMIES, data + BASE_AT)
        for t in range(1, 201):
            p, n = some[t - 1], FIRST + 5 * t - 5 if t % 2 else LAST - 5 * t + 5
            b.put(p + 0x130, bytes([0 if empty else t] * 10))
            if flip and not mod: b.put(rec(t) + 0x44, turned(t)[0x44:0x88])
            if mod:
                struct.pack_into('<H', d, BASE_OF + 2 * n, t); struct.pack_into('<9I', d, BASE_AT + 36 * (n - FIRST), *[t * SIZE] * 9)
                b.put(OBJECTS + (n - FIRST) * SIZE, turned(t) if flip else plain[t][:0x70] + bytes(0x18) + plain[t][0x88:]); b.put(ROWS + 64 * back[p], P('<HH', 0 if empty else t, n) * 10)
        if mod:
            b.put(data, bytes(d))
            for at, x in code: b.put(at, x)
        b.ready()
        return b.ask([(0x22BD60, p, k) for p in some for k in (0, 9)])
    bad = none = 0
    for flip, empty in ((False, False), (True, False), (False, True), (True, True)):
        for i, (o, m) in enumerate(zip(run(False, flip), run(True, flip, empty))):
            t = i // 2 + 1; want = (FIRST + 5 * t - 5 if t % 2 else LAST - 5 * t + 5) if o.eax else 0; none += not o.eax
            if m.fault or o.fault or m.eax != want:
                bad += 1
                if bad <= 8: print('    base', t, 'turned' if flip else 'as it is', 'slot 0' if empty else '', f'answer {m!r}, wanted {want}')
    print(f'bases  right {1600 - bad} of 1600  of them 0 in the original {none}')
    return bad if none and none < 1600 else bad + 1


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--world', default='s05'); ap.add_argument('--show', type=int, default=5); ap.add_argument('--kinds', default='none,same,other,edge,bases'); ap.add_argument('--only', default='', help='questions with this in their name'); ap.add_argument('--without', default='', help='leave these places of ours out (hex, comma): the run has to fail')
    a = ap.parse_args()
    if not os.path.isdir(os.path.join(ob.ROOT, 'build', 'development', ob.host.DLLS['diag'])):      # nothing built here: the runner only wants files to lay aside, none of them is loaded
        ob.host.DLLS['diag'] = os.path.join(os.path.dirname(ob.ROOT), 'AI_TacticsMod', 'build', 'development', ob.host.DLLS['diag'])
    w, lab = ob.World(a.world), ob.Lab('diag', 3)
    rec = lambda n: w.q(w.root + TABLE + 8 * n)
    plain = {n: w.read(rec(n), SIZE) for n in range(201)}
    every = list(range(1, 201))
    armies = w.armies()
    people = [(n, p) for n in range(1, 6000) for p in [w.person(n)] if p and w.w(p + 0x10) == n]
    slots = {n: w.read(p + 0x130, 10) for n, p in people}
    carried = {n: w.read(x + 0x1D, 3) for n, x in armies}
    leads = {w.w(x + 0x12) for _, x in armies}
    data = B + DATA; code = relays(data); gone = [B + int(x, 16) for x in a.without.split(',') if x]
    assert all(any(at == g for at, _ in code) for g in gone); code = [c for c in code if c[0] not in gone]
    assert DATA + DATA_SIZE <= CAVE_END
    out = w.spare(0x40)                                                                   # D1120, D3C70: three numbers at +14h
    first = ob.Bench(w, lab).ask([(0x16E9E0,)] + [(0x22E690, x) for _, x in armies])
    battle, force = first[0].rax, {n: r.eax for (n, _), r in zip(armies, first[1:])}
    pairs = [(n, x, m, y) for i, (n, x) in enumerate(armies) for j, (m, y) in enumerate(armies) if force[n] and force[m] and force[n] != force[m] and any(carried[n]) and (i * 7 + j) % 11 == 0][:240]
    blows = [w.spare(0x100) for _ in pairs]
    idle = [(n, p) for n, p in people if n not in leads and any(slots[n])]
    plans = [w.spare(0x80) for _ in idle[::7][:60]]
    learner = [(n, p) for n, p in idle if len(set(slots[n]) - {0}) >= 2][::11][:40]
    sheets, book = [w.spare(0x20) for _ in learner], w.q(w.root + 0x79118) + 0x58          # the first of the thirty books, +52h the tactic it teaches
    house = w.force(max(force.values(), key=list(force.values()).count))
    casts = [(n, x, k, y) for (n, x, m, y) in pairs for k in range(3) if carried[n][k]][::2]

    def setup(kind, mod):
        b, shift = ob.Bench(w, lab), 1055 if kind == 'other' else 255
        number = (lambda t: t + shift if t else 0) if mod and kind != 'none' else (lambda t: t)
        body = {}
        for t in every:
            o = bytearray(plain[1][:0x10] + plain[t][0x10:]); o[0x70:0x88] = bytes(0x18)   # no vector: the plain bytes count (2,800 answers of the getters are the same with it)
            if kind == 'other':
                for at in range(0x66, 0x6A): o[at] = min(255, o[at] * 3 // 2 + 1) if o[at] else 0
            body[t] = bytes(o)
        if kind != 'none':
            for t in every:
                if mod: b.put(OBJECTS + (number(t) - FIRST) * SIZE, body[t])
                elif kind == 'other': b.put(rec(t) + 0x10, body[t][0x10:])
        if mod:
            d = bytearray(DATA_SIZE)
            struct.pack_into('<6Q', d, 0, OBJECTS - FIRST * SIZE, OBJECTS, OBJECTS + (LAST - FIRST + 1) * SIZE, ROWS, ARMIES, data + BASE_AT)
            for t in every if kind != 'none' else ():
                struct.pack_into('<H', d, BASE_OF + 2 * number(t), t); struct.pack_into('<9I', d, BASE_AT + 36 * (number(t) - FIRST), *[t * SIZE] * 9)
            b.put(data, bytes(d))
            for at, x in code: b.put(at, x)
            for n, p in people if kind != 'none' else ():
                if any(slots[n]): b.put(ROWS + 64 * n, b''.join(P('<HH', t, number(t)) for t in slots[n]))
            for n, x in armies if kind != 'none' else ():
                if any(carried[n]): b.put(ARMIES + 16 * n, b''.join(P('<HH', t, number(t)) for t in carried[n]))
        for p, (n, x, m, y) in zip(blows, pairs):                                         # as tests/bench/form_matchup.py lays an exchange out
            r, node = p + 0xA8, p + 0xC8
            b.put(p + 0xA0, P('<Q', node)); b.put(r, P('<HHI', n, 0, 0x1B) + bytes(0x18)); b.put(node, P('<QHHI', r, m, 0, 0x1B) + bytes(0x28))
        for n, x in armies: b.put(x + 0x20, bytes(6)); b.put(x + 0x37, b'\0'); b.put(x + 0x3C, b'\xFF')      # every gauge run down, nothing in the way: the tactics go off
        for p, (n, _) in zip(plans, idle[::7]):                                           # a troop on its way out: officer, gold, soldiers, formation, weapon, three tactics
            t = [number(v) for v in slots[n] if v][:3]
            b.put(p, P('<26i', n, 100, 3000, 1, 1, *(t + [0] * (3 - len(t))), *([0] * 18)))
        b.put(book + 0x52, b'\x05')
        for i, (q, (n, p)) in enumerate(zip(sheets, learner)):                            # 742 3B0 -> 1F18E0: officer, book, the tactic that goes (none: the first), force
            t = [v for v in slots[n] if v][i % 2]
            b.put(q, P('<4Q', p, book, OBJECTS + (number(t) - FIRST) * SIZE if mod and kind != 'none' else rec(t), house))
        b.put(B + 0x1B94E10, bytes(8)); b.stub(0x169B60, 0, 'the scene that shows a tactic: no screen here'); b.stub(0x1B5C90, 0, 'the sign over a troop: no screen here'); [b.stub(x, 0, 'the plans of the computer hear of a new troop: there are none here') for x in (0xB6F90, 0xD41C0, 0xD42B0)]
        b.ready(); w.new.clear()
        return b, number

    def questions(kind, mod, number):
        obj = (lambda t: OBJECTS + (number(t) - FIRST) * SIZE) if mod and kind != 'none' else rec
        q = []
        for t in every:
            q += [('number 22FB30', 0x22FB30, obj(t)), ('alive 331780', 0x331780, obj(t)), ('officers may 235090', 0x235090, obj(t)), ('own shape 235010', 0x235010, obj(t)), ('icon 16F5E0', 0x16F5E0, obj(t)), ('kind of 22DEE0', 0x22DEE0, obj(t))]
            q += [(f'field {f:X}', f, obj(t), k) for f in (0x16E4C0, 0x16E550, 0x16E5E0, 0x16E670) for k in (0, 1)]
        for n, p in people[:: max(1, len(people) // 400)]:
            q += [('slot 22BD60', 0x22BD60, p, k) for k in range(10)] + [('holds 93770', 0x93770, p, number(t)) for t in {*slots[n]} - {0}] + [('holds 93770', 0x93770, p, 201 + n % 50)]
            q += [('choice D1120', 0xD1120, p, w.q(w.root + FORMS + 8 * f), out) for f in (1, 2 + n % 13)] + [('choice D3C70', 0xD3C70, p, w.q(w.root + FORMS + 8 * f), out) for f in (1, 2 + n % 13)]
        for n, x in armies: q += [('troop 2AFEE0', 0x2AFEE0, x, k) for k in range(4)]
        q += [('troop made 2D4C80', 0x2D4C80, p) for p in plans]
        q += [('learns 1F18E0', 0x1F18E0, s) for s in sheets]
        q += [('blow 16AC00', 0x16AC00, p) for p in blows]
        q += [('order 174F40', 0x174F40, battle, x, obj(carried[n][k]), w.cell(w.w(y + 0x2A))) for n, x, k, y in casts]
        return [x for x in q if a.only in x[0]]

    failed, runs, made = 0, {}, {}
    pool = concurrent.futures.ThreadPoolExecutor(3)
    kinds = [k for k in ('none', 'same', 'other') if k in a.kinds.split(',')]
    for kind in kinds:
        for mod in (False, True):
            b, number = setup(kind, mod); q = questions(kind, mod, number); made[kind, mod] = (number, q)
            runs[kind, mod] = pool.submit(b.ask, [x[1:] for x in q])
    slot_at = {p + 0x130 + k: (n, k) for n, p in people for k in range(10)}
    troop_at = {x + 0x1D + k: (n, k) for n in range(1, 501) for x in [w.army(n)] if x for k in range(3)}
    pool_room = range(w.q(B + 0x27D4150) - 0x18 * 4000, w.q(B + 0x27D4150) + 0x18 * 4000)      # its nodes
    print(f'world {a.world}: officers {len(people)}, troops {len(armies)}, exchanges {len(pairs)}, orders {len(casts)}, troops made {len(plans)}, learners {len(learner)}, relays {len(code) - 2}')
    for kind in kinds:
        (_, q), (number, _) = made[kind, False], made[kind, True]
        ro, rm = runs[kind, False].result(), runs[kind, True].result()
        ours = {number(t): t for t in every} if kind != 'none' else {}
        ptr = {rec(t): OBJECTS + (number(t) - FIRST) * SIZE for t in every} if kind != 'none' else {}
        good, bad, seen, faults = collections.Counter(), collections.Counter(), collections.Counter(), 0
        for x, o, m in zip(q, ro, rm):
            name, why = x[0], None; learnt = name[:6] == 'learns'
            if o.fault or m.fault:
                faults += 1; seen[f'{name}: {o!r}'[:110]] += 1; why = None if str(o.fault) == str(m.fault) else f'fault {o!r} / {m!r}'
            else:
                want = o.rax
                if name in ('number 22FB30', 'slot 22BD60') and kind != 'none': want = number(want & 0xFFFFFFFF)
                if want in ptr: want = ptr[want]; seen['record answered'] += 1
                if name[:6] == 'choice': pass                                              # D1120, D3C70 answer nothing
                elif (m.eax != want & 0xFFFFFFFF) if want == o.rax or name in ('number 22FB30', 'slot 22BD60') else (m.rax != want): why = f'answer {o.rax:X} / {m.rax:X}'
                co, cm = {c[0]: (c[1], c[2]) for c in o.changes}, {c[0]: (c[1], c[2]) for c in m.changes}
                cells = {at: cm.pop(at) for at in list(cm) if ROWS <= at < ARMIES + 0x10000}
                bytes_now = {}
                for at in sorted(co.keys() | cm.keys()):
                    was = (co.get(at) or cm.get(at))[0]
                    vo, vm = co[at][1] if at in co else was, cm[at][1] if at in cm else was
                    for j in range(8):
                        if at + j in slot_at or at + j in troop_at: bytes_now[at + j] = vm >> 8 * j & 255
                    if ptr.get(vo) == vm: seen['record stored'] += vo != vm; continue
                    if out + 0x10 <= at < out + 0x20 and kind != 'none':
                        no, nm = struct.unpack('<2I', P('<Q', vo)), struct.unpack('<2I', P('<Q', vm))
                        if tuple(number(v) for v in no) == nm: seen['number chosen'] += sum(v in ours for v in nm); continue
                    if learnt and (POOL <= at - B < POOL_END or any(at + j in slot_at for j in range(8)) or at in pool_room): continue      # compared below
                    if vo != vm: why = f'{why or "memory"} {at:X}: {vo:X} / {vm:X}'
                # the cells: for every slot of a byte that was written, base = the byte and ours = the number that stands for it; nothing else is touched
                now = dict(cells)
                for at, v in bytes_now.items():
                    n, k = slot_at.get(at) or troop_at[at]; c = (ROWS + 64 * n if at in slot_at else ARMIES + 16 * n) + 4 * k
                    have = (now[c & ~7][1] >> 8 * (c & 4)) & 0xFFFFFFFF if c & ~7 in now else None
                    if have is None: have = 0 if kind == 'none' else (lambda t: t | number(t) << 16 if t else 0)(slots[n][k] if at in slot_at else carried.get(n, bytes(3))[k])
                    base, extra = have & 0xFFFF, have >> 16
                    if kind == 'none':
                        if extra: why = why or f'cell {c:X} says {extra} and nobody has one of ours'
                        continue
                    if learnt and v == 5 and not (extra and base == 5): seen['learned from the book'] += 1; continue      # the book teaches one of the original's
                    if v and (base != v or extra != number(v)): why = why or f'cell {c:X}: byte {v}, cell {base} / {extra}'
                    if not v and extra and base == 0: why = why or f'cell {c:X}: an empty slot names {extra}'
                    seen['cell beside a byte'] += bool(v)
            if learnt and not o.fault and not m.fault and not why:                          # the ten slots after it: the same tactics, each of ours still ours
                n = learner[sheets.index(x[2])][0]; p = w.person(n)
                def ten(r, mark):
                    got = {c[0] + j: c[2] >> 8 * j & 255 for c in r.changes for j in range(8)}
                    rows = [got.get(ROWS + 64 * n + 4 * k + j) for k in range(10) for j in range(4)]
                    v = [got.get(p + 0x130 + k, slots[n][k]) for k in range(10)]
                    if not mark: return sorted(v)
                    was = b''.join(P('<HH', t, number(t)) for t in slots[n])
                    cell = [struct.unpack('<HH', bytes(was[4 * k + j] if rows[4 * k + j] is None else rows[4 * k + j] for j in range(4))) for k in range(10)]
                    return sorted(v), sorted((b_, e) for b_, e in ((c if c[1] and c[0] == y else (y, 0)) for c, y in zip(cell, v)))
                va, (vb, held) = ten(o, False), ten(m, True)
                if va != vb: why = f'slots {va} / {vb}'
                elif kind != 'none' and any(e != number(t) for t, e in held if t and t != 5) or sum(t == 5 and not e for t, e in held) != 1 and kind != 'none': why = f'after learning {held}'
                seen['tactics kept while learning'] += sum(bool(e) for _, e in held)
            if name == 'blow 16AC00' and not o.fault: seen['blow with a tactic'] += len(o.changes) > 12
            (bad if why else good)[name] += 1
            if why and bad[name] <= a.show: print('   ', kind, name, [f'{v:X}' for v in x[2:]], why)
        failed += sum(bad.values())
        print(f'{kind:5} same {sum(good.values())} of {len(q)}  written words {sum(len(o.changes) for o in ro if not o.fault)}  met {dict(seen)}  faults in both {faults}  different {dict(bad)}')
    if 'edge' in a.kinds.split(',') and not a.only: failed += edge(a, w, lab, code, data, rec, plain, idle, out)
    if 'bases' in a.kinds.split(',') and not a.only: failed += bases(a, w, lab, code, data, rec, plain, idle)
    print('passed' if not failed else f'failed {failed}')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
