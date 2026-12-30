"""Traits 356..1355 (traits1227-6), our real package DLL. tools/extra_trait_bench.py has the relays against the original, answer by answer; here is what the DLL
does by itself: the record of a new trait worked out as the original does it (206860), a copy of one of the original's, and a save and a load of an army that
holds two of them, through the original's own writer and reader (237520). The save may hold no number above 355."""
import random, struct
WORLD, SWITCH = 's05', ['scenario_editor.enabled']
FIRST, SIZE, TABLE, ROUNDS, COPIES = 356, 0xE8, 0x7DD18, 4, 24
OBJECTS, ROWS, BASES, READY, CLEAR, MAKE, SETTLE, LOADED = ('*s+' + x for x in ('18', '20', '28', '30', '38', '40', '48', '50'))
ARMY = {}


def record(n, at=0): return f'{OBJECTS}+{(n - FIRST) * SIZE + at:X}'


def cases():
    """Condition, value, first effect, second effect, flags as they stood: every condition, every effect, the special ones often."""
    r = random.Random(1227)
    out = [(when, r.choice((0, 3, 50)), 1 + (i * 7) % 126, r.choice((0, 0, 1 + r.randrange(126))), r.choice((0, 0xFF, r.randrange(256)))) for i, when in enumerate(list(range(0x40)) * 2)]
    out += [(r.choice((0, 0, 0x1E, 0x27, 0x28, r.randrange(0x40))), 1, e, r.choice((0, 1 + r.randrange(126))), r.choice((0, 0xFF))) for e in list(range(1, 127)) * 2]
    out += [(r.randrange(0x40), 2, 1 + r.randrange(126), 1 + r.randrange(126), r.randrange(256)) for _ in range(ROUNDS * 100)]
    return out[:ROUNDS * 100 - 4] + [(0x1E, 0, 0, 5, 0xFF)] * 4                                # no first effect: the original leaves it alone


def steps(b):
    w = b.world
    tr = lambda n: w.q(w.root + TABLE + 8 * n)
    b.service('traits.extra')
    b.call_ours('ready', READY)
    b.call_ours('clear', CLEAR)
    rows = [bytes([when]) + bytes(3) + struct.pack('<i', much) + bytes(8) + b'\x11\x22' + bytes([one, 0]) + b'\x05\x00' + bytes([two, 0]) + b'\x06\x00' + bytes([3, flags]) for when, much, one, two, flags in cases()]
    for i, body in enumerate(rows):
        assert len(body) == 0x1C
        b.call_ours(f'make_{i}', MAKE, FIRST + i, 0)
        b.put_ours(record(FIRST + i, 0xA4), body)
        b.call_ours(f'settle_{i}', SETTLE, FIRST + i)
        b.get(f'ours_{i}', record(FIRST + i), SIZE)
    for turn in range(ROUNDS):                                                                # the original has a hundred free numbers: a hundred at a time
        for k in range(100):
            b.put(tr(256 + k) + 0xA4, rows[100 * turn + k])
        b.call(f'original_{turn}', 0x206860, stays=True)
        for k in range(100):
            b.get(f'theirs_{100 * turn + k}', tr(256 + k), SIZE)
    originals = [t for t in range(1, 256) if w.b(tr(t) + 0xB6)]
    for i, t in enumerate(originals[::max(1, len(originals) // COPIES)][:COPIES]):
        b.call_ours(f'copy_{t}', MAKE, 1000 + i, t)
        b.get(f'copied_{t}', record(1000 + i), SIZE)
        for bit in range(8):
            b.call(f'flag_{t}_{bit}', 0x1707A0, tr(t), bit)
    # an army that others give traits to (+64h the trait, +ACh who gives it): the first becomes a copy of itself (356), the second a new one (357) and its officer's slot empty
    def gifts(x):
        out = []
        for k in range(36):
            t, n = w.w(x + 0x64 + 2 * k), w.w(x + 0xAC + 2 * k)
            slot = next((i for i in range(5) if 0 < t < 256 and n and w.w(w.person(n) + 0x118 + 2 * i) == t), None)
            if slot is not None and (n, slot) not in [g[:2] for g in out]:
                out.append((n, slot, t))
        return out
    x = max((x for _, x in w.armies()), key=lambda x: len(gifts(x)))
    (n1, k1, one), (n2, k2, two) = gifts(x)[:2]
    ARMY.update(base=one, givers=(n1, n2))
    b.put(w.person(n2) + 0x118 + 2 * k2, b'\0\0')
    for _, y in w.armies():                                                                   # what these two gave before is taken back everywhere: it would stand beside ours
        for k in range(36):
            if (w.w(y + 0x64 + 2 * k), w.w(y + 0xAC + 2 * k)) in ((one, n1), (two, n2)):
                for column in (0x64, 0xAC, 0xF4):
                    b.put(y + column + 2 * k, b'\0\0')
    b.ready()
    b.call_ours('make_a', MAKE, 356, one)
    b.call_ours('make_b', MAKE, 357, 0)
    b.put_ours(record(357, 0xA4), w.read(tr(two) + 0xA4, 0x1C))
    b.call_ours('settle_b', SETTLE, 357)
    b.put_ours(f'{ROWS}+{64 * n1 + 4 * k1:X}', struct.pack('<2H', one, 356))
    b.put_ours(f'{ROWS}+{64 * n2 + 4 * k2:X}', struct.pack('<2H', 0, 357))
    b.call('around', 0x2FF450, stays=True)                                                    # the original gives every army its traits anew
    b.put(x + 0xF4, struct.pack('<36H', *range(10, 46)))                                     # days left of each: this state of a game has none, and the times are what is asked below
    b.get('live', x + 0x64, 0xD8)
    archive, page = w.spare(0x100), w.spare(0x2000)
    b.put32(archive + 0x88, 0x66)                                                             # the version of the files of this build: above 57h the traits are 16 bits
    b.put32(archive + 0x20, 2); b.put64(archive + 0x30, page); b.put64(archive + 0x38, page + 0x2000)
    b.call('save', 0x237520, x, archive, stays=True)
    b.get('file', page, 0x2000)
    b.get('after_save', x + 0x64, 0xD8)
    b.put32(archive + 0x20, 1); b.put64(archive + 0x30, page)
    b.put(x + 0xF4, bytes(72))                                                                # review1228: the very army that was saved last, its times come from the file and nowhere else
    b.call('load', 0x237520, x, archive, stays=True)
    b.get('read_back', x + 0x64, 0xD8)
    b.call_ours('loaded', LOADED, 0, stays=True)
    b.get('live_again', x + 0x64, 0xD8)
    b.call_ours('loaded_twice', LOADED, 0, stays=True)
    b.get('live_twice', x + 0x64, 0xD8)


def judge(w, original, ours):
    if ours['ready'].eax != 1:
        yield f"the package is not ready: {ours['ready']}"
        return
    given = set(range(0xA4, 0xC0))                                                           # what the test wrote; the rest of the original's record is its name and an empty vector
    wrong = {i: [at for at in given if ours[f'ours_{i}'].bytes[at] != ours[f'theirs_{i}'].bytes[at]] for i in range(len(cases()))}
    wrong = {i: v for i, v in wrong.items() if v}
    for i in list(wrong)[:3]:
        yield f"new trait {[hex(v) for v in cases()[i]]} at {[hex(v) for v in wrong[i]]}: ours {ours[f'ours_{i}'].bytes[0xA4:0xC0].hex()} the original {ours[f'theirs_{i}'].bytes[0xA4:0xC0].hex()}"
    if wrong:
        yield f'{len(wrong)} new traits are not worked out as the original does it'
    rest = {at for i in range(100) for at in range(0xC8) if at not in given and ours[f'ours_{i}'].bytes[at] != ours[f'theirs_{i}'].bytes[at]}
    if rest:
        yield f'the rest of the record differs at {[hex(v) for v in sorted(rest)]}: ours {ours["ours_0"].bytes[:0x20].hex()} .. the original {ours["theirs_0"].bytes[:0x20].hex()}'
    for name in [k for k in ours if k.startswith('copied_')]:
        t = int(name[7:]); have, want = ours[name].bytes, bytearray(w.read(w.q(w.root + TABLE + 8 * t), SIZE))
        want[0xBF] = sum(((ours[f'flag_{t}_{b}'].eax & 0xFF) != 0) << b for b in range(8)); want[0xC8:0xE0] = bytes(0x18)
        if ours[f'copy_{t}'].eax != 1 or have != bytes(want):
            yield f'copy of {t}: {have[0xA4:0xE8].hex()} / {bytes(want)[0xA4:0xE8].hex()}'
    words = lambda name: struct.unpack('<108H', ours[name].bytes)
    live, base = words('live'), {356: ARMY['base'], 357: 0}
    mine = {(v, g) for v, g in zip(live[:36], live[36:72]) if v > 355}
    if mine != set(zip((356, 357), ARMY['givers'])):
        yield f'the army holds {mine} of {live[:36]}'
    in_file = struct.pack('<36H', *(base.get(v, v) for v in live[:36]))
    if in_file not in ours['file'].bytes or struct.pack('<36H', *live[:36]) in ours['file'].bytes:
        yield 'the save does not hold the numbers of the original'
    if words('after_save') != live:
        yield f"saving changed the army in the field: {words('after_save')[:36]}; {ours['save']}; the original alone {struct.unpack('<36H', original['after_save'].bytes[:72])} file {ours['file'].bytes[:0x40].hex()}"
    if ours['read_back'].bytes[:72] != in_file:
        yield f"the original reads back {words('read_back')[:36]}"
    if not any(live[72:]):
        yield 'no time is left in the army, the check of the times is empty'
    if words('live_again') != live or not ours['loaded'].eax:
        yield f"after the load: {words('live_again')[:72]} was {live[:72]}"
    if words('live_twice') != live or ours['loaded_twice'].eax:
        yield f"a second time changes {ours['loaded_twice'].eax}"
    if any(v > 355 for v in struct.unpack('<36H', original['live'].bytes[:72])):
        yield 'the original alone holds a number of ours'


def note(w, original, ours): return {'new traits': len(cases()), 'copies': COPIES, 'givers': ARMY['givers']}
