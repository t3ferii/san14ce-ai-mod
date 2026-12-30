"""Tactics 256..1255 (traits1227-6), our real package DLL. tools/extra_tactic_bench.py has the relays against the original, answer by answer; here is what the DLL does by
itself: a record as a copy of one of the original's (every one of the 200), what it refuses, ten slots of an officer, the numbers the original's lists of three take, a troop
made with ours, the calls that need the original's number, and a save and a load: a file may hold no number above 200."""
import struct
WORLD, SWITCH = 's05', ['scenario_editor.enabled']
FIRST, LAST, SIZE, TABLE, FORMS = 256, 1255, 0x90, 0x774D0, 0x77428
OBJECTS, ROWS, TROOPS, BASES, READY, CLEAR, MAKE = ('*s+' + x for x in ('20', '28', '30', '38', '40', '48', '50'))
REFUSED = [(0, 1), (200, 1), (201, 1), (255, 1), (1256, 1), (65535, 1), (0xFFFFFFFF, 1), (256, 201), (256, 255), (256, 256), (256, 0xFFFFFFFF)]
NUMBERS = [1255, 256, 700, 300, 1254, 257, 512, 511, 999, 455]                                # ten in the slots of one officer, not in order
WHO = {}


def record(n, at=0): return f'{OBJECTS}+{(n - FIRST) * SIZE + at:X}'


def steps(b):
    w = b.world
    rec = lambda n: w.q(w.root + TABLE + 8 * n)
    leads = {w.w(x + 0x12) for _, x in w.armies()}
    n, p = next((n, p) for n in range(1, 3000) for p in [w.person(n)] if p and w.w(p + 0x10) == n and n not in leads and any(w.read(p + 0x130, 10)))
    WHO.update(number=n, person=p)
    b.stub(0xB6F90, 0, 'no plans of the computer here'); b.stub(0xD41C0, 0, 'no plans'); b.stub(0xD42B0, 0, 'no plans')
    out, plan, archive, page = w.spare(0x40), w.spare(0x80), w.spare(0x100), w.spare(0x2000)
    b.put(plan, struct.pack('<26i', n, 100, 3000, 1, 1, 256, 700, 1255, *([0] * 18)))
    b.put(p + 0x130, bytes([6] * 10))
    b.ready()
    b.service('tactics.extra')
    b.call_ours('ready', READY)
    b.call_ours('clear', CLEAR)
    for i, (number, base) in enumerate(REFUSED):
        b.call_ours(f'refused_{i}', MAKE, number, base)
    for t in range(1, 201):                                                                   # all 200, at both ends of ours
        b.call_ours(f'copy_{t}', MAKE, FIRST + t - 1 if t % 2 else LAST - t, t)
        b.get(f'copied_{t}', record(FIRST + t - 1 if t % 2 else LAST - t), SIZE)
    b.call_ours('clear_again', CLEAR)
    b.get('cleared', record(FIRST), SIZE)
    for number in NUMBERS:
        b.call_ours(f'make_{number}', MAKE, number, 6)
        b.put_ours(record(number, 0x68), bytes([number % 97 + 1]))
    b.put_ours(f'{ROWS}+{64 * n:X}', b''.join(struct.pack('<2H', 6, v) for v in NUMBERS))
    for k in range(10):
        b.call(f'slot_{k}', 0x22BD60, p, k)
    for v in NUMBERS + [6, 258, 1256]:
        b.call(f'holds_{v}', 0x93770, p, v)
    for f in range(1, 15):
        b.call(f'three_{f}', 0xD3C70, p, w.q(w.root + FORMS + 8 * f), out, stays=True)
        b.get(f'chosen_{f}', out + 0x14, 12)
    b.call('troop', 0x2D4C80, plan, stays=True)
    where = next(i for i in range(1, 501) for x in [w.army(i)] if x and not w.w(x + 0x12) and not w.w(x + 0x16))      # the first empty place: 2D4C80 takes it
    x = w.army(where); WHO.update(place=where)
    b.get('troop_bytes', x + 0x1D, 3)
    b.get('troop_cells', f'{TROOPS}+{16 * where:X}', 12)
    b.put32(archive + 0x88, 0x66); b.put32(archive + 0x20, 2); b.put64(archive + 0x30, page); b.put64(archive + 0x38, page + 0x2000)
    b.call('save', 0x237520, x, archive, stays=True)
    b.get('file', page, 0x2000)
    b.put32(archive + 0x20, 1); b.put64(archive + 0x30, page)
    b.call('load', 0x237520, x, archive, stays=True)
    b.get('read_back', x + 0x1D, 3)
    b.get('cells_after', f'{TROOPS}+{16 * where:X}', 12)
    b.call_ours('clear_last', CLEAR)
    for k in range(10):
        b.call(f'gone_{k}', 0x22BD60, p, k)


def judge(w, original, ours):
    if ours['ready'].eax != 1:
        yield f"the package is not ready: {ours['ready']}"
        return
    for i, (number, base) in enumerate(REFUSED):
        if ours[f'refused_{i}'].eax:
            yield f'number {number} after {base} is taken'
    for t in range(1, 201):
        want = bytearray(w.read(w.q(w.root + TABLE + 8 * t), SIZE)); want[:0x10] = w.read(w.q(w.root + TABLE + 8), 0x10); want[0x70:0x88] = bytes(0x18)
        if ours[f'copy_{t}'].eax != 1 or ours[f'copied_{t}'].bytes != bytes(want):
            yield f"copy of {t}: {ours[f'copied_{t}'].bytes[0x40:].hex()} / {bytes(want)[0x40:].hex()}"
    if any(ours['cleared'].bytes[0x10:]):
        yield 'a record is left after clear'
    have = [ours[f'slot_{k}'].eax for k in range(10)]
    if have != NUMBERS:
        yield f'the slots of the officer are {have}'
    for v in NUMBERS + [6, 258, 1256]:
        if bool(ours[f'holds_{v}'].eax) != (v in NUMBERS):
            yield f"has he {v}: {ours[f'holds_{v}'].eax}"
    fits = 0
    for f in range(1, 15):
        was, now = struct.unpack('<3I', original[f'chosen_{f}'].bytes), struct.unpack('<3I', ours[f'chosen_{f}'].bytes)
        fits += bool(was[0])
        if now != (tuple(sorted(NUMBERS)[:3]) if was[0] else was):
            yield f'formation {f}: the three are {now}, the original with its own tactic {was}'
    if not fits:
        yield 'the tactic fits no formation: nothing is tried'
    if ours['troop'].fault or ours['troop_bytes'].bytes != b'\6\6\6' or struct.unpack('<6H', ours['troop_cells'].bytes) != (6, 256, 6, 700, 6, 1255):
        yield f"the troop: {ours['troop']} bytes {ours['troop_bytes'].bytes.hex()} cells {ours['troop_cells'].bytes.hex()}"
    if ours['save'].fault or ours['load'].fault or ours['read_back'].bytes != b'\6\6\6' or ours['cells_after'].bytes != ours['troop_cells'].bytes:
        yield f"after the save and the load: {ours['read_back'].bytes.hex()} {ours['cells_after'].bytes.hex()}"
    if ours['file'].bytes.count(b'\6\6\6') < 1:
        yield 'the file does not hold the number of the original'
    if [ours[f'gone_{k}'].eax for k in range(10)] != [6] * 10:
        yield 'after clear the officer has not the tactics of the original'


def note(w, original, ours): return {'copies': 200, 'officer': WHO.get('number'), 'troop': WHO.get('place')}
