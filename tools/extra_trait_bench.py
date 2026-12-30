"""The original's own code with traits above 355 in it (traits1227-5, src/extra_traits.h; docs/TRAIT_TACTIC_FORMATION_RESEARCH.md 1.6).

    python -X utf8 tools/extra_trait_bench.py [--world s05]          tools/build_extra_traits_fixture.ps1 first: its exe writes the relays

The measure is the original itself. The same trait is given to the same officers twice: once as one of its own numbers, in the untouched game, once
as a number of ours, in the game with our relays. Every answer and every byte written has to be the same, our number standing where its number stands.
 new    a trait of new contents: 256..355 in the original, 356.. with the slot of the officer empty (base 0) in ours
 copy   a trait made after one of the original's: that one in the original, ours with the same number in the slot
 none   our relays and nobody with a trait of ours: the original to the byte
 left   a save with traits of ours, opened without the mod (both sides are the untouched original): the slots of new traits are empty, yet the armies still
        name their givers and the officers' marks of a trait at work (+184h) are set. Against the same game that never had them
"""
import argparse, collections, concurrent.futures, os, struct, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import original_bench as ob
P, B = struct.pack, ob.BASE
CAVE, CAVE_END = 0x8E94B0, 0x8EBE38                 # a function of a screen: its room takes the relays (bench only)
OBJECTS, ROWS = 0x610000800000, 0x610000A00000      # far behind what operator new gives out here
FIRST, LAST, SIZE = 356, 1355, 0xE8
TABLE = 0x7DD18
POOL, POOL_END = 0x27D4100, 0x27D41B8            # handles and nodes of the lists (San14Library functions.md)


class State:
    """What stands where before the calls: the world file and what the test wrote."""
    def __init__(self, w): self.w, self.new = w, {}
    def put(self, a, d): self.new.update((a + i, x) for i, x in enumerate(d))
    def read(self, a, n):
        o = self.w.at.get(a >> 12)
        if o is None or (a & 4095) + n > 4096: return bytes(self.new[a + i] if a + i in self.new else self.w.read(a + i, 1)[0] for i in range(n))
        out = self.w.d[o + (a & 4095):o + (a & 4095) + n]
        for d in (self.w.new, self.new):
            if d and any(a + i in d for i in range(n)): out = bytes(d.get(a + i, out[i]) for i in range(n))
        return out


def relays(data):
    exe = os.path.join(ob.ROOT, 'build', 'development', 'extra_traits_fixture.exe')
    r = subprocess.run([exe, 'emit', f'{B:X}', f'{B + CAVE:X}', f'{data:X}'], capture_output=True, text=True)
    assert r.returncode == 0, 'the relays do not reach'
    out = [(int(a, 16), bytes.fromhex(b)) for a, b in (l.split() for l in r.stdout.split('\n') if l)]
    assert B + CAVE + len(out[-1][1]) <= data and not any(CAVE <= a - B < CAVE_END for a, _ in out[:-1])
    return out


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--world', default='s05'); ap.add_argument('--most', type=int, default=100); ap.add_argument('--show', type=int, default=6); ap.add_argument('--kinds', default='none,new,copy,left')
    a = ap.parse_args()
    if not os.path.isdir(os.path.join(ob.ROOT, 'build', 'development', ob.host.DLLS['diag'])):      # nothing built here: the runner only wants files to lay aside, none of them is loaded
        ob.host.DLLS['diag'] = os.path.join(os.path.dirname(ob.ROOT), 'AI_TacticsMod', 'build', 'development', ob.host.DLLS['diag'])
    w, lab = ob.World(a.world), ob.Lab('diag', 3)
    tr = lambda n: w.q(w.root + TABLE + 8 * n)
    bytes_of = {n: w.read(tr(n), SIZE) for n in range(356)}
    armies = w.armies(); out, spare_list = w.spare(0x200), w.spare(0x40)
    people = [(n, p) for n in range(1, 1200) for p in [w.person(n)] if p and w.w(p + 0x10) == n]
    slots = {n: [w.w(p + 0x118 + 2 * k) for k in range(5)] for n, p in people}
    leaders = [w.w(x + 0x12) for _, x in armies]
    aboard = collections.Counter(t for n in leaders for t in slots.get(n, ()) if 0 < t < 256)
    count = collections.Counter(t for v in slots.values() for t in v if 0 < t < 256)
    # the traits of the officers in the field first, one of every condition and effect, then the common ones
    kinds, chosen = set(), []
    for t, _ in aboard.most_common() + count.most_common():
        o = bytes_of[t]; k = (o[0xA4], o[0xAC], o[0xB6])
        if t not in chosen and (k not in kinds or aboard[t]): kinds.add(k); chosen.append(t)
    chosen = chosen[:a.most]; at_of = {t: i for i, t in enumerate(chosen)}
    free = all(not any(bytes_of[n][0xA4:0xC0]) for n in range(256, 256 + len(chosen)))
    print(f'world {a.world}: officers {len(people)}, armies {len(armies)}, traits {len(chosen)} (conditions {len({k[0] for k in kinds})}, effects {len({k[2] for k in kinds})}), the numbers 256.. are free: {free}')
    data = B + CAVE + 0x1A00
    code = relays(data)
    plain = [bytearray(x) for x in (bytes_of[t] for t in chosen)]
    # the flags in plain bytes, as the package writes them: asked of the original, bit by bit
    r = ob.Bench(w, lab).ask([(0x1707A0, tr(t), b) for t in chosen for b in range(8)])
    for i, t in enumerate(chosen):
        plain[i][0xBF] = sum(((r[8 * i + b].eax & 0xFF) != 0) << b for b in range(8)); plain[i][0xC8:0xE0] = bytes(0x18)
    changed = []
    for i, x in enumerate(plain):
        y = bytearray(x); v, = struct.unpack_from('<h', y, 0xB8); struct.pack_into('<h', y, 0xB8, v * 2 + (1 if v > 0 else 0)); changed.append(y)
    slot_at = {x + 0x64 + 2 * k for _, x in armies for k in range(36)}

    def setup(kind, mod):
        b, s = ob.Bench(w, lab), State(w)
        def put(at, d): b.put(at, d); s.put(at, d)
        # numbers: what stands in the slot of the officer, what the live number of trait i is, which object it is
        number = (lambda i: FIRST + i) if mod else (lambda i: 256 + i) if kind == 'new' else (lambda i: chosen[i])
        body = changed if kind == 'new' else plain
        if kind != 'none':
            for i, t in enumerate(chosen):
                if mod: put(OBJECTS + i * SIZE, bytes_of[256][:0x10] + bytes(body[i][0x10:]))
                elif kind == 'new': put(tr(256 + i) + 0x10, bytes(body[i][0x10:]))
                else: put(tr(t) + 0x10, bytes(body[i][0x10:]))
        if mod:
            for at, d in code: put(at, d)
            base = bytearray(2 * (LAST + 1))
            if kind == 'copy':
                for i, t in enumerate(chosen): struct.pack_into('<H', base, 2 * (FIRST + i), t)
            put(data, P('<QQQQ', OBJECTS - FIRST * SIZE, OBJECTS, OBJECTS + (LAST - FIRST + 1) * SIZE, ROWS) + bytes(base))
        given = 0
        if kind != 'none':
            for n, p in people:
                for k, t in enumerate(slots[n]):
                    if t not in at_of: continue
                    i = at_of[t]; given += 1
                    if kind == 'new': put(p + 0x118 + 2 * k, P('<H', 0 if mod else 256 + i))
                    if mod: put(ROWS + 64 * n + 4 * k, P('<HH', 0 if kind == 'new' else t, FIRST + i))
            for _, x in armies:                                                    # what the neighbours hold already, by the same rule
                for k in range(36):
                    t = w.w(x + 0x64 + 2 * k)
                    if t in at_of and t in slots.get(w.w(x + 0xAC + 2 * k), ()): put(x + 0x64 + 2 * k, P('<H', number(at_of[t])))
        b.ready(); w.new.clear()
        return b, s, number, given

    def questions(kind, mod, number):
        N = len(chosen) if kind != 'none' else 0
        obj = (lambda i: OBJECTS + i * SIZE) if mod else (lambda i: tr(number(i)))
        q = [('all armies 2FF450', 0x2FF450)]
        for _, x in armies:
            q += [('sums 26BBE0', 0x26BBE0, x, 1, out, s, c) for s in (0, 1) for c in (0, 1)]
            q += [('on 2A40A0', 0x2A40A0, x, k) for k in range(5)] + [('off 2A42A0', 0x2A42A0, x, k, r) for k in range(6) for r in (0, 1)]
        for n, p in people[:: max(1, len(people) // 250)]:
            q += [('slot 232030', 0x232030, p, k) for k in range(5)] + [('troops 2B4CA0', 0x2B4CA0, p)]
            q += [('effect 2B5120', 0x2B5120, p, 1 + (n * 7 + j) % 126) for j in range(3)]
            q += [('holds 2346A0', 0x2346A0, p, t) for t in (slots[n][0], 0x9D, 0xA3, 0xCC)] if kind != 'new' else [('holds 2346A0', 0x2346A0, p, t) for t in (0x9D, 0xA3, 0xCC, 1, 255)]
        for i in range(N):
            q += [('number 22F980', 0x22F980, obj(i)), ('alive 235C10', 0x235C10, obj(i)), ('radius 22DDF0', 0x22DDF0, obj(i)), ('text 30E1B0', 0x30E1B0, number(i))]
            q += [('value 22E070', 0x22E070, obj(i), e, 0) for e in (plain[i][0xB6], plain[i][0xBA], 0x62)]
            q += [('holds ours 2346A0', 0x2346A0, p, number(i)) for n, p in people if chosen[i] in slots[n]][:4]
            q += [('flag 1707A0', 0x1707A0, obj(i), b) for b in range(8)]
        return q

    # gate (b): `gone` = never there; else as a save of ours leaves it
    mark_at = {p + 0x184 for _, p in people} | {p + 0x186 + 2 * k for _, p in people for k in range(10)}
    side_at = {x + o + 2 * k for _, x in armies for o in (0xAC, 0xF4) for k in range(36)}

    def free_nodes(now, state):
        """The words of the first free nodes of the pool (186D0, 18AC0: the head at +20h of 27D4130, the next one at +8 of each, 18h bytes)."""
        read = lambda at: now[at] if at in now else struct.unpack('<Q', state.read(at, 8))[0]
        out, node = set(), read(B + 0x27D4150)
        while node and len(out) < 1500: out |= {node, node + 8, node + 16}; node = read(node + 8)
        return out

    def ended_lists():
        """The nodes of the lists of who gets a trait (army +160h + 10h a slot) whose slot the test emptied. The original takes such a list back when it ends the trait
        (2A40A0 -> 228020); in the game that never had the trait it would not be there, the world file still has it."""
        out, heads = set(), set()
        for _, x in armies:
            for k, t in enumerate(slots.get(w.w(x + 0x12), ())):
                cell = w.q(x + 0x160 + 0x10 * k)
                if t in at_of and at_of[t] % 2 and cell:
                    head = w.q(B + 0x27D4140) + 8 * w.u(cell); heads |= {w.q(B + o) + 8 * w.u(cell) for o in (0x27D4140, 0x27D4148, 0x27D4158)}; node = w.q(head)
                    while node: out |= {node, node + 8, node + 16}; node = w.q(node + 8)
        return out, heads

    def left(gone):
        b, s, cut = ob.Bench(w, lab), State(w), 0
        def put(at, d): b.put(at, d); s.put(at, d)
        for n, p in people:
            bits = w.w(p + 0x184)
            for k, t in enumerate(slots[n]):
                if t in at_of and at_of[t] % 2:
                    cut += 1; put(p + 0x118 + 2 * k, P('<H', 0)); bits = bits & ~(1 << k) if gone else bits | 1 << k
            put(p + 0x184, P('<H', bits))
        for _, x in armies:
            for k in range(36):
                t = w.w(x + 0x64 + 2 * k)
                if t in at_of and at_of[t] % 2:
                    cut += 1; put(x + 0x64 + 2 * k, P('<H', 0))
                    if gone: put(x + 0xAC + 2 * k, P('<H', 0)); put(x + 0xF4 + 2 * k, P('<H', 0))
                    else: put(x + 0xF4 + 2 * k, P('<H', w.w(x + 0xF4 + 2 * k) & 1023 | (1 + cut % 9) << 10))      # which slot of the giver it was (extra_traits.h to_file)
        b.ready(); w.new.clear()
        q = [('all armies 2FF450', 0x2FF450)]
        for _, x in armies: q += [('sums 26BBE0', 0x26BBE0, x, 1, out, i, c) for i in (0, 1) for c in (0, 1)] + [('on 2A40A0', 0x2A40A0, x, k) for k in range(5)]
        for n, p in people[:: max(1, len(people) // 250)]: q += [('slot 232030', 0x232030, p, k) for k in range(5)] + [('troops 2B4CA0', 0x2B4CA0, p)] + [('effect 2B5120', 0x2B5120, p, 1 + (n * 7 + j) % 126) for j in range(3)]
        return b, s, cut, q

    failed, made, runs = 0, {}, {}
    kinds_asked = [k for k in ('none', 'new', 'copy') if k in a.kinds.split(',')]
    pool = concurrent.futures.ThreadPoolExecutor(3)
    for kind in kinds_asked:
        for mod in (False, True):
            b, s, number, given = setup(kind, mod); q = questions(kind, mod, number); made[kind, mod] = (b, s, number, given, q)
            runs[kind, mod] = pool.submit(b.ask, [x[1:] for x in q])
    for kind in kinds_asked:
        (_, so, no, given, qo), (_, sm, nm, _, qm) = made[kind, False], made[kind, True]
        ro, rm = runs[kind, False].result(), runs[kind, True].result()
        N = len(chosen); num = {no(i): nm(i) for i in range(N)} if kind != 'none' else {}
        ptr = {tr(no(i)): OBJECTS + i * SIZE for i in range(N)} if kind != 'none' else {}
        good, bad, moved, faults = collections.Counter(), collections.Counter(), collections.Counter(), 0
        for x, o, m in zip(qo, ro, rm):
            name, why = x[0], None
            if o.fault or m.fault:
                faults += 1; why = f'fault {o!r} / {m!r}' if bool(o.fault) != bool(m.fault) else None
            else:
                want = o.rax & 0xFFFFFFFF
                if name in ('slot 232030', 'number 22F980'): want = num.get(want, want) if kind == 'new' or name[0] == 'n' else want
                if name == 'text 30E1B0': want = (ptr.get(o.rax - 0x10, o.rax - 0x10) + 0x10) & 0xFFFFFFFF
                if m.eax != want and not (kind == 'copy' and name == 'slot 232030' and num.get(want) == m.eax): why = f'answer {o.eax:X} / {m.eax:X}'
                co, cm = {c[0]: c[2] for c in o.changes}, {c[0]: c[2] for c in m.changes}
                for at in sorted(co.keys() | cm.keys()):
                    vo = co[at] if at in co else struct.unpack('<Q', so.read(at, 8))[0]
                    vm = cm[at] if at in cm else struct.unpack('<Q', sm.read(at, 8))[0]
                    if vo in ptr and ptr[vo] == vm: moved['pointer'] += 1; continue
                    ho, hm = struct.unpack('<4H', P('<Q', vo)), struct.unpack('<4H', P('<Q', vm))
                    for j in range(4):
                        if at + 2 * j in slot_at:
                            if hm[j] in num.values(): moved['army slot'] += 1
                            if hm[j] != ho[j] and num.get(ho[j]) != hm[j]: why = why or f'army slot {at + 2 * j:X}: {ho[j]} / {hm[j]}'
                        elif ho[j] != hm[j]: why = why or f'memory {at + 2 * j:X}: {ho[j]:X} / {hm[j]:X}'
            (bad if why else good)[name] += 1
            if why and bad[name] <= a.show: print('   ', kind, name, [f'{v:X}' for v in x[2:]], why)
        failed += sum(bad.values())
        wrote = sum(len(o.changes) for o in ro if not o.fault)
        print(f'{kind:5} given {given if kind != "none" else 0:4}  same {sum(good.values())} of {len(qo)}  written words {wrote}  ours among them {dict(moved)}  faults in both {faults}  different {dict(bad)}')
    if 'left' in a.kinds.split(','):
        ended, ended_heads = ended_lists()
        (ba, sa, cut, q), (bb, sb, _, _) = left(True), left(False)
        ra, rb = pool.submit(ba.ask, [x[1:] for x in q]), pool.submit(bb.ask, [x[1:] for x in q])
        good, bad, beside, nodes = 0, collections.Counter(), 0, 0
        for x, o, m in zip(q, ra.result(), rb.result()):
            why = None
            if o.fault or m.fault: why = f'fault {o!r} / {m!r}'
            elif o.eax != m.eax: why = f'answer {o.eax:X} / {m.eax:X}'
            else:
                co, cm = {c[0]: c[2] for c in o.changes}, {c[0]: c[2] for c in m.changes}
                frees = []                                                             # walked only when something differs
                for at in sorted(co.keys() | cm.keys()):
                    vo = co[at] if at in co else struct.unpack('<Q', sa.read(at, 8))[0]; vm = cm[at] if at in cm else struct.unpack('<Q', sb.read(at, 8))[0]
                    for j, (ho, hm) in enumerate(zip(struct.unpack('<4H', P('<Q', vo)), struct.unpack('<4H', P('<Q', vm)))):
                        if ho == hm: continue
                        if at + 2 * j in side_at or at + 2 * j in mark_at: beside += 1
                        elif POOL <= at - B < POOL_END or at in ended_heads and not vm: nodes += 1      # the original's list pool: which free node comes next; a list it took back
                        elif at in (frees or frees.extend((free_nodes(co, sa), free_nodes(cm, sb))) or frees)[1] and (at in frees[0] or at in ended): nodes += 1      # what a freed node still says
                        else: why = why or f'memory {at + 2 * j:X}: {ho:X} / {hm:X}'
            if why:
                bad[x[0]] += 1
                if bad[x[0]] <= a.show: print('    left', x[0], [f'{v:X}' for v in x[2:]], why)
            else: good += 1
        failed += sum(bad.values())
        print(f'left  emptied {cut}  same {good} of {len(q)}  givers and marks that differ {beside}, places in the list pool {nodes}  different {dict(bad)}')
    print('passed' if not failed else f'failed {failed}')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
