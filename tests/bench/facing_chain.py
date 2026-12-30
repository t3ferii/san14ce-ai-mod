"""진형 방향 전투, one day in front of walls from end to end (formrules1228-19): a troop is told to attack a city, a gate or a building. The walk (2B23F6) says whether it stops, 171160 makes the
list of that day and turns the troop, and with the front that is kept from there - the troop's own says the opposite - the walls (175BA6) are hit. Where it stops because of its cells it must
fight that very target and hurt its walls, and the service editor.strikes must say the same. A formation nobody spoke of and one whose shares alone changed: the original's list, and -1.
2A0750 itself: walls that have 1 left fall to a troop 2 from the middle of a city, 1 from the middle of a gate."""
import importlib.util, os, struct


def beside(name):
    s = importlib.util.spec_from_file_location('chain_' + name, os.path.join(os.path.dirname(__file__), name + '.py'))
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


F, K = beside('facing'), beside('facing_walk')
WORLD, SWITCH, KINDS, BASE = 's05', ['scenario_editor.enabled'], ('diag',), F.BASE
WALK, WALL, CODE = 0x2B23F6, 0x175BA6, 0x1B5C90 + 16
SAID, FALL, STATE, ROUNDS = [], [], {}, 4


def steps(b):
    F.told(b, K.edits())
    w = b.world
    SAID.clear()
    FALL.clear()
    b.stub(0x2CC630, 1, 'everybody is an enemy')
    b.stub(0x1B5C90, 0, 'what is shown when a troop meets another')
    b.stub(0x1B5DB0, 0, 'the same for a city')
    b.stub(0x2EE750, 0, 'the model of a troop turns: the troops of the bench have none')
    for i, at in enumerate((WALK, WALL)):                                                          # whoever stands behind the CALL, as in facing_walk.py
        code = CODE + 32 * i
        b.put(BASE + code, b'\x4C\x8D\x1D' + struct.pack('<i', at + 5 - code - 7) + b'\x49\x63\x43\xFC\x4C\x01\xD8\xFF\xE0')
    armies = w.armies()
    idle = b.ask([(f, a) for _, a in armies for f in (0x2CB050, 0x2CB6C0, 0x234DE0)])
    armies = [x for i, x in enumerate(armies) if not any(y.eax for y in idle[3 * i:3 * i + 3])]
    bases = [x.rax for x in b.ask([(0x32E3B0, w.root, k) for k in [*range(1, 47), *range(52, 62)]])]
    middle = [x.eax for x in b.ask([(0x22F190, t) for t in bases])]
    targets = [(5, i + 1, h) for i, h in enumerate(middle[:46])] + [(6, i + 1, h) for i, h in enumerate(middle[46:])]
    works = [(i, w.q(w.root + 0x6DA98 + 8 * i)) for i in range(62, 3000)]
    targets += [(0xB, i, w.w(o + 0x10)) for i, o in works if o and w.b(o + 0x12) and w.w(o + 0x10) < 48400 and w.w(o + 0x14)]
    by = {k: [t for t in targets if t[0] == k] for k in (5, 6, 0xB)}
    code = 0x140000000 + 0xFFAA38 + 16                                                             # as in facing.py: the game's heap asks the bench's memory
    b.put(code, b'\x48\x8B\xCA\xE9' + struct.pack('<i', 0x1403F90E0 - code - 8))
    heap = w.spare(0x80)
    b.put(heap, struct.pack('<Q', heap + 8) + bytes(0x28) + struct.pack('<Q', code))
    b.call('list', 0x16E890, stays=True)
    b.call('nodes', 0x16FDE0, F.CTX + BASE, heap, stays=True)
    b.service('editor.strikes')
    full = {w.w(a + 0x2A) for _, a in armies}
    for r in range(ROUNDS):
        here, used = [], set()
        for i, (n, a) in enumerate(armies):
            kind = (5, 6, 0xB)[(i + r) % 3]
            _, id_, mid = by[kind][(i // 3 * 7 + r * 5) % len(by[kind])]
            form, k = (3, 2, 3, 2, 3, 5, 7)[(i // 3 + r) % 7], ((2, 3, 4) if kind == 5 else (1, 2, 3))[(i // 7 + r) % 3]
            at = next((c for c in F.ring(mid, k)[(i * 5 + r) % (6 * k):] + F.ring(mid, k) if c is not None and c not in full and c not in used and not w.w(w.cell(c) + 0x1A)), None)
            if at is None:
                continue
            used.add(at)
            b.put(a + 0x1B, bytes([form] * 2))
            b.put16(a + 0x16, 3000)
            b.put16(a + 0x2A, at)
            b.put16(a + 0x2C, 48400)
            b.put(a + 0x37, struct.pack('<BBBH', {5: 4, 6: 5, 0xB: 6}[kind], kind, 0, id_))
            b.put(a + 0x3C, struct.pack('<BBH', 0xFF, 0, 0))
            b.put(a + 0x23, bytes(3))
            b.put16(w.cell(at) + 0x1C, n)
            here.append((f'{r}_{i}', n, a, kind, id_, mid, form, k, at))
        b.ready()
        for name, n, a, kind, id_, mid, form, k, at in here:
            b.call(f'walk_{name}', CODE, a)
            b.call_ours(f'strikes_{name}', '*s+8', a, at, mid)
        b.call(f'day_{r}', 0x171160, F.CTX + BASE)
        for name, n, a, kind, id_, mid, form, k, at in here:
            near = min(range(6), key=lambda m: F.off(F.angle(F.spot(at, mid)), m * 600)) if F.spot(at, mid) else (int(name.split('_')[1]) % 6)
            b.put8(a + 0x36, next(v for v, f in F.MOVED.items() if f == (near + 3) % 6))           # the troop's own front looks away: only what the day has kept can answer
        for x in here:
            b.call(f'wall_{x[0]}', CODE + 32, x[8], x[5])
        for x in here:
            b.put16(w.cell(x[8]) + 0x1C, 0)
        SAID.append(here)
    a = armies[0][1]
    for i, (what, slot, reach) in enumerate((('city', 0, 2), ('gate', 46, 1), ('facility', None, 1))):
        building, mid = (w.q(w.root + 0x6DA98 + 8 * w.w(bases[slot] + 0x4E)), middle[slot]) if slot is not None else (w.q(w.root + 0x6DA98 + 8 * by[0xB][0][1]), by[0xB][0][2])
        b.put16(building + 0x14, 500)
        for k in (1, 2, 3):
            at = next(c for c in F.ring(mid, k) if c is not None)
            b.put16(a + 0x2A, at)
            b.ready()
            FALL.append((f'fall_{what}_{k}', building, k <= reach if what != 'city' else k == 2, k))
            b.call(FALL[-1][0], 0x2A0750, building, 900, a)


def answered(w, run, name):
    """{(kind, id of a city or a gate): the troops it attacks that day}, of the same list as F.of_day."""
    kept, now, out = {a: v for a, _, v in run['nodes'].changes}, {a: v for a, _, v in run[name].changes}, {}
    get = lambda a: now[a] if a in now else kept[a] if a in kept else w.q(a)
    node, seen = get(F.CTX + BASE + 0x90 + 0x10), 0
    while node and seen < 5000:
        who = get(get(node))
        if who >> 32 in (5, 6) and get(node + 8) >> 32 == 0x1B:
            out.setdefault((who >> 32, who & 0xFFFF), set()).add(get(node + 8) & 0xFFFF)
        node, seen = get(node + 0x30), seen + 1
    return out


def judge(w, original, ours):
    if F.refused(ours):
        yield F.refused(ours)
        return
    count, back = {}, {}
    for r, here in enumerate(SAID):
        was, now = F.of_day(w, original, f'day_{r}'), F.of_day(w, ours, f'day_{r}')
        hits = answered(w, ours, f'day_{r}')
        for name, n, a, kind, id_, mid, form, k, at in here:
            if kind != 0xB and any(x[:2] == (kind, id_) for x in now.get(n, [])):
                t = back.setdefault(f"{'city' if kind == 5 else 'gate'} attacked from {k}: it hits back", [0, 0])
                t[0] += n in hits.get((kind, id_), ())
                t[1] += 1
            walk, strikes, wall = ours[f'walk_{name}'], ours[f'strikes_{name}'], ours[f'wall_{name}']
            if walk.fault or strikes.fault or wall.fault:
                yield f'{name}: {walk} {strikes} {wall}'
                continue
            says, fights = struct.unpack('<i', struct.pack('<I', strikes.eax & 0xFFFFFFFF))[0], any(x[:2] == (kind, id_) for x in now.get(n, []))
            where = f'{name}: formation {form} at {at}, {k} from the middle {mid} of {kind}/{id_}'
            what = {5: 'city', 6: 'gate', 0xB: 'facility'}[kind]
            if form in (5, 7):
                if says != -1 or sorted(x[:2] for x in now.get(n, [])) != sorted(x[:2] for x in was.get(n, [])) or bool(wall.eax) != bool(original[f'wall_{name}'].eax) or bool(walk.eax & 0xFF) != bool(original[f'walk_{name}'].eax & 0xFF):
                    yield f"{where}: strikes {says}, {now.get(n)} / the original {was.get(n)}, walls {wall.eax} / {original[f'wall_{name}'].eax}, walk {walk.eax} / {original[f'walk_{name}'].eax}"
                count[what, 'as the original'] = count.get((what, 'as the original'), 0) + 1
                continue
            stops = not walk.eax & 0xFF
            key = what, 'attacks' + (' beyond' if not original[f'wall_{name}'].eax else '') if says == 1 else 'does not'
            count[key] = count.get(key, 0) + 1
            if says == 1 and not (stops and fights and wall.eax):
                yield f'{where}: strikes 1, but stops {stops}, fights {now.get(n)}, walls {wall.eax}'
            if says != 1 and (fights or says != 0):
                yield f'{where}: strikes {says}, but it fights {now.get(n)}'
            if says != 1 and stops and original[f'walk_{name}'].eax & 0xFF:
                yield f'{where}: it stops and attacks nothing'
    for name, building, falls, k in FALL:
        for side, x in (('the original', original[name]), ('ours', ours[name])):
            v = next((v for at, _, v in x.changes if at == (building + 0x14) & ~7), None)
            left = None if v is None else v >> 8 * ((building + 0x14) & 7) & 0xFFFF
            count[name] = left if not x.fault else str(x)
            if (left == 1) == falls:
                yield f'{name}: {side} leaves {left} {x if x.fault else ""}'
    STATE['note'] = {' '.join(k) if isinstance(k, tuple) else k: v for k, v in sorted(count.items(), key=str)}
    STATE['note'].update(sorted(back.items()))
    for what in ('city', 'gate', 'facility'):
        for k in ('attacks beyond', 'does not', 'as the original'):
            if count.get((what, k), 0) < 3:
                yield f'too little is tried: {what} {k}'


def note(w, original, ours): return STATE.get('note')
