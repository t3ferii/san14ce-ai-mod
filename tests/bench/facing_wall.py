"""진형 방향 전투, the walls (formrules1228-19): 175B70 asks 2CC790(cell of the troop, middle of the one that is hit) whether a troop reaches a city, a gate or a building (the CALL at 175BA6). A
formation that attacks farther than the original's reach hits them from every cell of theirs it attacks as it looks now. A formation nobody spoke of, one whose shares alone were changed, one
that reaches no farther, a confused troop and one without soldiers keep the original's answer. 안행 attacks beside itself and three cells ahead, 봉시 one and two ahead, 어린 one."""
import importlib.util, os, struct


def beside(name):
    s = importlib.util.spec_from_file_location('wall_' + name, os.path.join(os.path.dirname(__file__), name + '.py'))
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


F, K = beside('facing'), beside('facing_walk')
WORLD, SWITCH, KINDS, BASE = 's05', ['scenario_editor.enabled'], ('diag',), F.BASE
CALL, CODE = 0x175BA6, 0x1B5C90 + 16
MOVE = {face: move for move, face in F.MOVED.items() if face is not None}
SAID, STATE = [], {}


def steps(b):
    F.told(b, K.edits())
    w = b.world
    SAID.clear()
    b.stub(0x2CC630, 1, 'everybody is an enemy')
    b.stub(0x1B5C90, 0, 'what is shown when a troop meets another')
    b.put(BASE + CODE, b'\x4C\x8D\x1D' + struct.pack('<i', CALL + 5 - CODE - 7) + b'\x49\x63\x43\xFC\x4C\x01\xD8\xFF\xE0')   # as facing_walk.py: whoever stands behind the CALL
    b.get('call_wall', BASE + CALL, 5)
    towns = [x.rax for x in b.ask([(0x32E3B0, w.root, k) for k in [*range(1, 47), *range(52, 62)]])]
    middle = [x.eax for x in b.ask([(0x22F190, t) for t in towns])]
    armies = w.armies()
    for i in range(30):
        n, a = armies[i % len(armies)]
        t = (i * 3) % 46 if i % 3 else 46 + i // 3 % 10
        for k in (1, 2, 3, 4):
            for form in (1, 2, 3, 5, 7):
                at, face = F.ring(middle[t], k)[(i * 5 + form) % (6 * k)], (i + k + form) % 6
                if at is None or w.w(w.cell(at) + 0x1A) or w.w(w.cell(at) + 0x1C):
                    continue
                if (i + form) % 4:                                                             # most of them look at the walls
                    p = F.spot(at, middle[t]) or next((F.spot(at, c) for d in (1, 2, 3) for c in F.ring(at, d) if c is not None and w.w(w.cell(c) + 0x1A) == w.w(w.cell(middle[t]) + 0x1A)), None)
                    face = min(range(6), key=lambda m: F.off(F.angle(p), m * 600)) if p else face
                for what in ('', 'confused', 'nobody') if form == 3 else ('',):
                    name = f'{what or "wall"}_{i}_{k}_{form}'
                    SAID.append((name, what, t >= 46, k, form, at, middle[t], face))
                    b.put(a + 0x1B, bytes([form] * 2))
                    b.put16(a + 0x2A, at)
                    b.put8(a + 0x36, MOVE[face])
                    b.put8(a + 0x23, what == 'confused')
                    b.put8(a + 0x25, 0)
                    b.put16(a + 0x16, 0 if what == 'nobody' else 2000)
                    b.put16(w.cell(at) + 0x1C, n)
                    b.ready()
                    b.call(name, CODE, at, middle[t])
                    b.put16(w.cell(at) + 0x1C, 0)
    m = next(x for x in armies if x[0] != armies[0][0])[1]
    b.ready()
    b.call('troop', CODE, w.w(armies[0][1] + 0x2A), w.w(m + 0x2A))                              # another troop is none of our business


def judge(w, original, ours):
    if F.refused(ours):
        yield F.refused(ours)
        return
    if ours['call_wall'].bytes == original['call_wall'].bytes:
        yield 'the hook is not in: nothing is tried'
    count = {}
    for name, what, gate, k, form, at, mid, face in SAID:
        was, now = original[name], ours[name]
        if now.fault or was.fault:
            yield f'{name}: {now} / the original {was}'
            continue
        first, hits, own = bool(was.eax), K.HITS[form], 2 if form == 3 else 1
        want = first
        if isinstance(hits, set) and not what:
            far = max(F.ring_of(x) for x in hits)
            id_ = w.w(w.cell(mid) + 0x1A)
            if far > own and not (gate and k > far):
                want = first or any(F.seen(F.spot(at, c), face) in hits for d in range(1, far + 1) for c in F.ring(at, d) if c is not None and w.w(w.cell(c) + 0x1A) == id_)
        key = what or ('gate' if gate else 'city'), form, first, want
        count[key] = count.get(key, 0) + 1
        if bool(now.eax) != want:
            yield f'{name}: formation {form} at {at}, {k} from the middle {mid}, front {face}: ours {now.eax}, must be {want}, the original {was.eax}'
    if bool(ours['troop'].eax) != bool(original['troop'].eax):
        yield f"another troop: {ours['troop']} / the original {original['troop']}"
    STATE['note'] = {f'{k[0]} {k[1]}: {int(k[2])}->{int(k[3])}': v for k, v in sorted(count.items())}
    for k in (('city', 3, False, True), ('city', 2, False, True), ('gate', 3, False, True), ('city', 3, False, False), ('city', 7, False, False), ('city', 7, True, True), ('city', 5, False, False), ('confused', 3, False, False), ('nobody', 3, False, False)):
        if not count.get(k):
            yield f"too little is tried: no {k} in {STATE['note']}"


def note(w, original, ours): return STATE.get('note')
