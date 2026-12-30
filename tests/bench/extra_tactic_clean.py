"""226DB0, what the original does to every officer at a new game, a load and a turn (traits1227-9): ten slots with a tactic nobody may use all become number 1. The slots of
our tactics hold the original they were made after, so that one has to be open (the editor opens it, sedit::locked_given), or stand in a book (136..139). Asked of the machine
code itself: the 49 that are shut from the start as they are and opened, those of the books, and an open one."""
import struct
WORLD, SWITCH = 's05', ['scenario_editor.enabled']
TABLE, FIRST = 0x774D0, 256
OBJECTS, ROWS, READY, MAKE = '*s+20', '*s+28', '*s+40', '*s+50'
SHUT, BOOKS, OPEN = [*range(101, 136), *range(170, 184)], [136, 137, 138, 139], [6, 40, 169]
WHO = {}


def bases(): return SHUT + BOOKS + OPEN
def known_off(w): return {w.person(WHO['number']) + 0x1E8: 'the caps of the abilities (+1EC, +1ED) are 200 wherever the editor stands (local400)'}


def steps(b):
    w = b.world
    n, p = next((n, p) for n in range(1, 3000) for p in [w.person(n)] if p and w.w(p + 0x10) == n and any(w.read(p + 0x130, 10)))
    WHO.update(number=n, flags={t: w.b(w.q(w.root + TABLE + 8 * t) + 0x44) for t in bases()})
    b.ready()
    b.service('tactics.extra')
    b.call_ours('ready', READY)
    for i, t in enumerate(bases()):
        rec = w.q(w.root + TABLE + 8 * t); flag = rec + 0x44
        b.call_ours(f'make_{t}', MAKE, FIRST + i, t)
        b.put_ours(f'{OBJECTS}+{i * 0x90 + 0x44:X}', bytes([WHO['flags'][t] | 2]))                  # one of ours can always be used (sync_extra_tactics): the getter asks our record, 226DB0 the base
        for way in ('as_it_is', 'opened'):
            if way == 'opened':
                b.put64(rec + 0x78, w.q(rec + 0x70)); b.put8(flag, WHO['flags'][t] | 2)        # the coded copy is what 226DB0 reads while there is one: without it, the plain byte (the editor writes both, tactics::write)
            b.put(p + 0x130, bytes([6, 6, 6, t, 6, 6, 6, 6, 6, t]))
            b.put_ours(f'{ROWS}+{64 * n:X}', bytes(12) + struct.pack('<2H', t, FIRST + i) + bytes(20) + struct.pack('<2H', t, 1255 - i))
            b.call(f'clean_{t}_{way}', 0x226DB0, p, stays=True)
            b.get(f'slots_{t}_{way}', p + 0x130, 10)
            b.call(f'fourth_{t}_{way}', 0x22BD60, p, 3)
        b.put8(flag, WHO['flags'][t]); b.put64(rec + 0x78, w.q(rec + 0x78))


def judge(w, original, ours):
    if ours['ready'].eax != 1:
        yield f"the package is not ready: {ours['ready']}"
        return
    for i, t in enumerate(bases()):
        if bool(WHO['flags'][t] & 2) == (t in SHUT or t in BOOKS):
            yield f'tactic {t} has the switch {WHO["flags"][t]:X}'
        for way in ('as_it_is', 'opened'):
            taken = way == 'as_it_is' and t in SHUT
            for name, side in (('the original', original), ('ours', ours)):
                want = bytes([1] * 10) if taken else bytes([6, 6, 6, t, 6, 6, 6, 6, 6, t])
                if side[f'slots_{t}_{way}'].bytes != want:
                    yield f"{name}, base {t} {way}: {side[f'slots_{t}_{way}'].bytes.hex()}"
            if ours[f'fourth_{t}_{way}'].eax != (1 if taken else FIRST + i):
                yield f"base {t} {way}: the game reads {ours[f'fourth_{t}_{way}'].eax}"


def note(w, original, ours): return {'bases': len(bases()), 'officer': WHO['number']}
