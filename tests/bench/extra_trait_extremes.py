"""Traits 356..1355 at their limits (traits1227-6), our real package DLL and the original's own code. All thousand are made at once, every officer of a real game has his slots full of
them (five copies of one original, five without a base, mixtures), every army is given its traits anew, saved by the original's writer and read back. Then the numbers at every edge
(0, 355, 356, 1355, 1356, 16 bits full, negative) go to the functions that take one, and rows that hold nonsense. Nothing may fault, no save may hold a number above 355."""
import struct
WORLD, SWITCH = 's05', ['scenario_editor.enabled']
FIRST, LAST, SIZE, TABLE, SLOT = 356, 1355, 0xE8, 0x7DD18, 0x118
OBJECTS, ROWS, BASES, READY, CLEAR, MAKE, SETTLE, LOADED = ('*s+' + x for x in ('18', '20', '28', '30', '38', '40', '48', '50'))
NO = 0xFFFFFFFF
NOTICE = 0x1B94E10
MADE = [(355, 0), (1356, 0), (0, 0), (NO, 0), (0x80000000, 0), (0x10000 + 356, 0), (356, 256), (356, 355), (356, 356), (356, 0xFFFF), (356, NO)]
EDGES = [0, 1, 255, 256, 355, 356, 357, 1354, 1355, 1356, 0x7FFF, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, NO]
ROWS_OF = {}
ARMIES, LISTS, GIVER = [], {}, {}
WARM, STEPS = 8, 6                                          # the original takes one army of a list away in a step, and there are ten small steps in a day


def base_of(n):
    """The base of each number: a third have none, the others go round the originals 1..255 (355 and more numbers share one)."""
    return 0 if n % 3 == 0 else 1 + (n * 7) % 255


def steps(b):
    w = b.world
    ROWS_OF.clear(); ARMIES.clear()
    people = [(n, p) for n in range(1, 6001) for p in [w.person(n)] if p and w.w(p + 0x10) == n]
    works = {t for t in range(1, 256) if w.b(w.q(w.root + TABLE + 8 * t) + 0xBF) >> 4 & 1}          # the editor writes 0 for a base the original has switched off (232030 would read the slot as empty)
    b.service('traits.extra')
    b.call_ours('ready', READY)
    b.call_ours('clear', CLEAR)
    for i, (n, base) in enumerate(MADE):
        b.call_ours(f'edge_{i}', MAKE, n, base)
    for n in range(FIRST, LAST + 1):
        b.call_ours(f'make_{n}', MAKE, n, base_of(n))
        if not base_of(n):
            # what the player may choose, at the ends of the numbers: a third works by itself, the others give it to every ally near (condition 9, as 구심 21 does; every other one within 17 cells, the widest the original looks through without its heap, so that armies get more than their 36 slots hold)
            like = w.read(w.q(w.root + TABLE + 8 * 21) + 0xA4, 0x12)
            head = like[:4] + struct.pack('<i', 17) + like[8:] if n % 2 and n % 9 else like if n % 9 else bytes(4) + struct.pack('<i', 1 << 30 if n % 2 else -1 << 31) + bytes(10)
            b.put_ours(f'{OBJECTS}+{(n - FIRST) * SIZE + 0xA4:X}', head + bytes([1 + n % 126, 0]) + struct.pack('<h', 32767 if n % 2 else -32768) + bytes([n % 127, 0]) + b'\xFF\xFF\x03\xFF')
            b.call_ours(f'settle_{n}', SETTLE, n)
    # all five slots of everybody; the raw number is the base once, 0 for the next one of the same base (226DB0 empties who has a number twice)
    leaders = {w.w(x + 0x12): j for j, (_, x) in enumerate(w.armies())}
    wide = [n for n in range(FIRST, LAST + 1) if n % 6 == 3 and n % 9]                              # no base, within 17 cells
    for i, (n, p) in enumerate(people):
        same = [m for m in range(FIRST, LAST + 1) if base_of(m) == base_of(FIRST + 1 + i % 2 + 3 * (i % 85))]
        have = {0: [FIRST + (i * 5 + k) % 1000 for k in range(5)], 1: (same * 5)[:5], 2: [FIRST, LAST, FIRST + 3 * (i % 300), 0, LAST - 3 * (i % 300)]}[i % 3]
        if n in leaders and leaders[n] % 4:
            have = [wide[(leaders[n] * 5 + k) % len(wide)] for k in range(5)]
        have = list(dict.fromkeys(have)) + [0] * 5
        raw, cells = [], []
        for t in have[:5]:
            r = base_of(t) if t and base_of(t) in works and base_of(t) not in raw else 0
            raw.append(r); cells.append((r, t))
        ROWS_OF[n] = cells
        b.put(p + SLOT, struct.pack('<5H', *raw))
        b.put_ours(f'{ROWS}+{64 * n:X}', b''.join(struct.pack('<2H', *c) for c in cells) + bytes(44))
    b.put64(0x140000000 + NOTICE, 0)      # the banner "a trait works" (1A4F50) has no screen here; the original skips it without one
    b.ready()
    for n, p in people[::max(1, len(people) // 300)]:
        for k in range(5):
            b.call(f'ask_{n}_{k}', 0x232030, p, k)
        for k, (_, t) in enumerate(ROWS_OF[n]):
            if t:
                b.call(f'has_{n}_{t}', 0x2346A0, p, t)
    for i in range(WARM):
        b.call(f'around{i}', 0x2FF450, stays=True)                                                # until nothing changes any more
    b.call('around_again', 0x2FF450)
    archive = w.spare(0x100)
    page = w.spare(0x2000)
    for a, x in w.armies():
        ARMIES.append((a, x)); GIVER[w.w(x + 0x12)] = a
        b.get(f'live_{a}', x + 0x64, 0xD8)
        b.put32(archive + 0x88, 0x66); b.put32(archive + 0x20, 2); b.put64(archive + 0x30, page); b.put64(archive + 0x38, page + 0x2000)
        b.call(f'save_{a}', 0x237520, x, archive, stays=True)
        b.get(f'file_{a}', page, 0x2000)
        b.put32(archive + 0x20, 1); b.put64(archive + 0x30, page)
        b.call(f'load_{a}', 0x237520, x, archive, stays=True)
        b.get(f'read_{a}', x + 0x64, 0xD8)
    b.call_ours('loaded', LOADED, 0, stays=True)
    for a, x in ARMIES:
        b.get(f'again_{a}', x + 0x64, 0xD8)
    lists = {}
    for a, x in ARMIES:                                                                            # after a load nobody knows whom he gives what: the lists of every army's nine slots are empty
        for k in range(9):
            h = w.q(x + 0x160 + 16 * k)
            if h:
                lists[a, k] = w.d32(h) if hasattr(w, 'd32') else struct.unpack('<I', w.read(h, 4))[0]
                b.call(f'empty_{a}_{k}', 0x186D0, 0x140000000 + 0x27D4130, lists[a, k], stays=True)
    LISTS.clear(); LISTS.update(lists)
    b.call('relink', 0x3338F0, w.root, 0, stays=True)                                             # what the original does next after a load: who gives what to whom, from the armies' slots
    count = w.q(0x140000000 + 0x27D4158)
    for i in sorted({v >> 5 for v in lists.values()}):
        b.get(f'lists_{i}', count + 256 * i, 256)
    for i in range(STEPS):
        b.call(f'step{i}', 0x2FF450, stays=True)
    for a, x in ARMIES:
        b.get(f'step_{a}', x + 0x64, 0xD8)
    # the edges, and rows of nonsense: a number that is nobody's, a base that is not there, a row of FFh
    n, p = people[7]
    for v in EDGES:
        b.call(f'name_{v:X}', 0x30E1B0, v)
        b.call(f'held_{v:X}', 0x2346A0, p, v)
        b.call(f'slot_{v:X}', 0x232030, p, v) if v < 0x100 or v > 0xFFFF0000 else None
    for i, cell in enumerate([(0, 400), (0xFFFF, 0xFFFF), (0, 0xFFFF), (0, 1356), (0, 355), (0, 1), (1, 0)]):
        b.put_ours(f'{ROWS}+{64 * n:X}', struct.pack('<2H', *cell) * 16)
        b.put(p + SLOT, bytes(10)); b.ready()
        for k in (0, 4):
            b.call(f'bad_{i}_{k}', 0x232030, p, k)
        for v in (1, 355, 356, 1355, 1356, 0xFFFF):
            b.call(f'badhas_{i}_{v}', 0x2346A0, p, v)
        b.call(f'badaround_{i}', 0x2FF450)


def judge(w, original, ours):
    if ours['ready'].eax != 1:
        yield f"the package is not ready: {ours['ready']}"
        return
    faults = [k for k, v in ours.items() if getattr(v, 'fault', None)]
    if faults:
        yield f'{len(faults)} faults: ' + ', '.join(f'{k} {ours[k]}' for k in faults[:4])
    taken = [MADE[i] for i in range(len(MADE)) if ours[f'edge_{i}'].eax]
    if taken:
        yield f'numbers and bases that are none were taken: {taken}'
    refused = [n for n in range(FIRST, LAST + 1) if ours[f'make_{n}'].eax != 1]
    if refused:
        yield f'{len(refused)} of a thousand were not made: {refused[:8]}'
    wrong = [(n, k, ours[f'ask_{n}_{k}'].eax, t) for n, cells in ROWS_OF.items() if f'ask_{n}_0' in ours for k, (r, t) in enumerate(cells) if ours[f'ask_{n}_{k}'].eax != (t or r)]
    if wrong:
        yield f'{len(wrong)} slots answer another number (officer, slot, answer, his): {wrong[:4]}'
    lost = [k for k in ours if k.startswith('has_') and not ours[k].eax]
    if lost:
        yield f'{len(lost)} officers do not hold what they have: {lost[:4]}'
    words = lambda name: struct.unpack('<108H', ours[name].bytes)
    differ, lost = [], []
    for a, x in ARMIES:
        live, back, again, step = words(f'live_{a}'), words(f'read_{a}'), words(f'again_{a}'), words(f'step_{a}')
        if any(v > LAST for v in live[:36]) or any(v > 355 for v in back[:36]):
            yield f'army {a}: {max(live[:36])} live, {max(back[:36])} out of the file'
        if live != again:                                                                         # every slot as it was: number, giver, time left
            lost.append((a, [(i, live[i], again[i], live[36 + i], live[72 + i], again[72 + i]) for i in range(36) if (live[i], live[72 + i]) != (again[i], again[72 + i])][:4]))
        have = lambda v: sorted((t, g) for t, g in zip(v[:36], v[36:72]) if t)
        if have(live) != have(step):
            differ.append((a, [v for v in have(live) if v not in have(step)][:4], [v for v in have(step) if v not in have(live)][:4]))
    if lost:
        yield f'{len(lost)} of {len(ARMIES)} armies are not what they were after the load (slot, was, is, giver, time left, is): {lost[:3]}'
    # the lists after the load: one entry for each army that has the trait from this leader
    held = {}
    for a, x in ARMIES:
        v = words(f'again_{a}')
        for t, g in zip(v[:36], v[36:72]):
            if t and g in GIVER:
                k = next((k for k, (r, e) in enumerate(ROWS_OF.get(g, ())) if (e or r) == t), None)
                if k is not None:
                    held[GIVER[g], k] = held.get((GIVER[g], k), 0) + 1
    off = [(key, n, held.get(key, 0)) for key, i in LISTS.items() for n in [struct.unpack_from('<Q', ours[f'lists_{i >> 5}'].bytes, 8 * (i & 31))[0]] if n != held.get(key, 0)]
    if off:
        yield f'{len(off)} lists of who gives what to whom are not made again ((army, slot), in the list, in the armies): {off[:4]}'
    if differ:
        yield f'{len(differ)} of {len(ARMIES)} armies have other traits {STEPS} steps after the load (lost, new): {differ[:3]}'
    for v in EDGES:
        for f in ('name', 'held'):
            was, now = original[f'{f}_{v:X}'], ours[f'{f}_{v:X}']
            if not FIRST <= v <= LAST and f == 'name' and not now.same(was):
                yield f'{f} {v:X}: {now}, the original {was}'


def note(w, original, ours):
    live = [struct.unpack('<108H', ours[f'live_{a}'].bytes)[:36] for a, _ in ARMIES]
    return {'officers': len(ROWS_OF), 'armies': len(ARMIES), 'ours in armies': sum(v > 355 for r in live for v in r), 'different ones': len({v for r in live for v in r if v > 355}), 'fullest army': max(sum(v > 0 for v in r) for r in live)}
