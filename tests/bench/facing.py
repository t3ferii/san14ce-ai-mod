"""진형 방향 전투 (facing1228), our real DLL in the original's own fight. The scenario takes the recommended values of the editor for every formation but 추행 (7), 투석 (10) and the ships, about
which it says nothing: they fight as in the original (edui1228-11). 171820 (who a troop fights) through 171160, the list of a day, for troops of all fourteen formations among those
of a real game: the pairs it makes are those of the original's own list for the longer reach that the table lets it attack from the front it turns to, worked out here once more on its own.
16AC00 (blows): every pair takes the original's damage times the side or the rear of the one that is hit. 171160 (the whole list of the day) twice: the same. A 정란 two cells from a
city takes soldiers and the walls too (formrules1228-19). In the first three rounds every other troop counts as an enemy (2CC630), in the last two every troop of another force."""
import json, os, struct
WORLD, SWITCH, KINDS = 's05', ['scenario_editor.enabled'], ('diag',)
BASE, W, CTX = 0x140000000, 220, 0x1BB6660
PLAN = json.load(open(os.path.join(os.path.dirname(__file__), '..', '..', 'development', 'facing_design_20261228.json'), encoding='utf-8'))['d']
MOVED = {0: None, 1: 5, 2: 0, 3: 1, 4: 4, 5: 3, 6: 2}
OWN = {3: 2, 13: 2}
DAYS, BLOWS, CITY, REC, WALLS, FIRST, IDLE, ROUNDS, TURNS = [], [], [], [0], {}, {}, set(), 5, [0]


def ring_of(i): return 1 if i < 6 else 2 if i < 18 else 3


def recommended(form, r):
    """The edits 「추천값」 writes for a formation (facing_rules.h recommend): what differs from the original's for its reach."""
    own, out = OWN.get(form, 1), []
    for k, v in enumerate((r['hs'], r['hr'])):
        if v != 100:
            out.append(f'formface {form} {k} {v}')
    for i in range(36):
        hit = r['atk'][i] == '1'
        if hit != (ring_of(i) <= own) or (form == 3 and i >= 18):
            out.append(f'formface {form} {2 + i} {1 + "fsr".index(r["zone"][i]) + 3 * hit}')
    return out


def edits(): return [line for k, r in PLAN.items() for line in recommended(int(k), r)]


def told(b, lines, name='edit'):
    """The edits of a scenario in the game's memory, before anything is asked."""
    text = 'san14-scenario-edit 2\n' + '\n'.join(lines) + '\n'
    at = b.world.spare(len(text) + 16)
    b.put(at, text.encode() + b'\0')
    b.service('editor.lab')
    b.call_ours(name, '*s+8', at, stays=True)


def refused(ours):
    a = ours['edit']
    return f'the edits are refused: {a}' if a.fault or a.eax & 0x80000000 or not a.eax else ''


def RULED(w, a, form): return form                                                           # whose table holds for this troop; facing_editor.py answers otherwise


def cube(h):
    x = h % W
    return x, h // W + x // 2


def cell(q, r):
    y = r - q // 2
    return y * W + q if 0 <= q < W and 0 <= y < W else None


D = [(0, -1), (1, 0), (1, 1), (0, 1), (-1, 0), (-1, -1)]                                     # N, then clockwise


def ring(h, k):
    """The cells k steps away, from north and clockwise: k steps out one way, the rest along the way two sixths on."""
    q, r = cube(h)
    return [cell(q + D[m][0] * k + D[(m + 2) % 6][0] * j, r + D[m][1] * k + D[(m + 2) % 6][1] * j) for m in range(6) for j in range(k)]


def spot(frm, to):
    return next(((k, i) for k in (1, 2, 3) for i, c in enumerate(ring(frm, k)) if c == to), None)


def seen(p, face): return 3 * p[0] * (p[0] - 1) + (p[1] - face * p[0]) % (6 * p[0])


def angle(p):
    q, r = D[p[1] // p[0]], D[(p[1] // p[0] + 2) % 6]
    j = p[1] % p[0]
    import math
    x, y = q[0] * p[0] + r[0] * j, q[1] * p[0] + r[1] * j
    return round(math.degrees(math.atan2(x * math.sqrt(3) / 2, -(y - x / 2))) * 10) % 3600


def off(a, b): return min((a - b) % 3600, (b - a) % 3600)


def pick(form, now, foes, first, seen_to=None):
    """foes: {(kind, id): ..} as [(kind, id, cell, place)]. The enemy it looks at and its front: always the way to him, those it can attack from there first (formrules1228-6).
    Among those that are equal in everything (as far away, as much of a turn) the order of the cells decides in the game: seen_to = the cell its model was turned to tells which it was."""
    atk = PLAN[str(form)]['atk']
    front = lambda f: min(range(6), key=lambda m: (off(angle(f[3]), m * 600), atk[seen(f[3], m)] != '1', now is not None and off(m * 600, now * 600)))
    ok = [f for f in foes if atk[seen(f[3], front(f))] == '1'] or foes
    for w in first:
        if any(f[:2] == w for f in ok):
            ok = [f for f in ok if f[:2] == w]
            break
    key = lambda f: (front(f) != now, now is not None and off(angle(f[3]), now * 600), f[3][0])
    least = min(map(key, ok))
    equal = [f for f in ok if key(f) == least]
    best = next((f for f in equal if f[2] == seen_to), equal[0])
    return best, front(best)


def steps(b):
    told(b, edits())
    fight(b)


def fight(b):
    w = b.world
    DAYS.clear(); BLOWS.clear(); CITY.clear()
    b.stub(0x2CC630, 1, 'everybody is an enemy')
    b.stub(0x1B5C90, 0, 'what is shown when a troop meets another: its thread was never started here')
    b.stub(0x1B5DB0, 0, 'the same for a city')
    TURNS[0] = w.spare(16 * 1200)                                                              # who is turned to which cell: 2EE750(troop, cells) writes it down (the troops of the bench have no model)
    b.put(TURNS[0], bytes(16 * 1200))
    b.stub(0x2EE750, 0, 'the model of a troop turns: written down')
    b.put(BASE + 0x2EE750, b'\x49\xB8' + struct.pack('<Q', TURNS[0]) + b'\x45\x8B\x08\x41\xFF\x00\x49\xC1\xE1\x04\x4B\x89\x4C\x08\x10\x48\x8B\x42\x08\x8B\x00\x48\xBA'
          + struct.pack('<Q', BASE + 0x1B5F9F0) + b'\x48\x8B\x12\x48\x8B\x04\xC2\x48\x85\xC0\x74\x07\x8B\x00\x43\x89\x44\x08\x18\xC3')
    armies = w.armies()
    first = {n: w.w(a + 0x2A) for n, a in armies}
    taken = set(first.values())
    crowd = sorted(taken, key=lambda h: -sum(c in taken for k in (1, 2, 3) for c in ring(h, k)))
    for i, (n, a) in enumerate(armies):
        b.put(a + 0x1B, bytes([i % 14 + 1] * 2))
        b.put8(a + 0x36, i % 13 % 7)
        b.put8(a + 0x25, 0)
        b.put8(a + 0x3C, 0xFF)
        if i % 3:
            b.put8(a + 0x38, 9)
        else:                                                                                  # told to attack one of those it will stand among
            b.put8(a + 0x38, 0x1B)
            b.put16(a + 0x3A, next(m for m, x in armies if w.w(x + 0x2A) == crowd[i % 24]))
    code = 0x140000000 + 0xFFAA38 + 16                                                         # behind the answer of a lock the bench has taken out: the game's heap asks the bench's memory
    b.put(code, b'\x48\x8B\xCA\xE9' + struct.pack('<i', 0x1403F90E0 - code - 8))
    heap = w.spare(0x80)
    b.put(heap, struct.pack('<Q', heap + 8) + bytes(0x28) + struct.pack('<Q', code))
    b.call('list', 0x16E890, stays=True)
    b.call('nodes', 0x16FDE0, CTX + 0x140000000, heap, stays=True)
    b.ready()
    for i, (n, a) in enumerate(armies):                                                        # before anybody fought: the front is the way it moved
        form = w.b(a + 0x1B)
        for j in range(2):
            k = 1 + (i + j) % 3
            c = ring(w.w(a + 0x2A), k)[(i * 5 + j * 7) % (6 * k)]
            m, x = armies[(i * 11 + j * 3 + 1) % len(armies)]
            if c is None or m == n:
                continue
            p = w.spare(0x100)
            rec, node = p + 0xA8, p + 0xC8
            b.put(p + 0xA0, struct.pack('<Q', node))
            b.put(rec, struct.pack('<HHIII', m, 0, 0x1B, 0, c) + bytes(0x10))
            b.put(node, struct.pack('<QHHIII', rec, n, 0, 0x1B, 0, w.w(a + 0x2A)) + bytes(0x20))
            BLOWS.append((f'blow_{i}_{j}', a, n, RULED(w, a, form), w.b(a + 0x36), (k, (i * 5 + j * 7) % (6 * k))))
            b.call(BLOWS[-1][0], 0x16AC00, p)
    rec = w.spare(0x40)
    listed, node = set(), w.q(w.q(BASE + 0x27D4140) + 8 * w.u(w.q(w.root + 0x60)))          # the troops of the world, as 171160 goes through them
    while node:
        listed.add(w.q(node))
        node = w.q(node + 8)
    for r in range(ROUNDS):                                                                    # the list of a whole day; the hook is in it. Every round other formations, places, fronts and orders
        here = {}
        for i, (n, a) in enumerate(armies):
            form, h = (i * 3 + r * 5) % 14 + 1, crowd[(i + r * 7) % 40]
            h = next((c for c in ring(h, 1 + (i + r) % 2)[(i + r) % 6:] if c is not None and c not in taken), w.w(a + 0x2A))
            b.put(a + 0x1B, bytes([form] * 2))
            b.put16(a + 0x2A, h)
            b.put8(a + 0x36, (i + r) % 7)
            b.put(a + 0x38, struct.pack('<BBH', *((9, 0, 0) if i % 3 else (0x1B, 0, next((m for m, x in armies if x != a and first[m] == crowd[(i + r) % 40]), armies[0][0])))))
            hunts = (0x1B, 0, next((m for m, x in armies if x != a and first[m] == crowd[(i + r + 9) % 40]), armies[0][0])) if i % 4 == 1 else (0xFF, 0, 0)
            b.put(a + 0x3C, struct.pack('<BBH', *hunts))
            here[n] = (RULED(w, a, form), h, (i + r) % 7, w.w(a + 0x3A) if w.b(a + 0x38) == 0x1B else None, hunts[2] if hunts[0] == 0x1B else None)
        if r >= 3:                                                                             # the last rounds: another force is an enemy, troops of the same force stand among them
            b.put(BASE + 0x2CC630, b'\x31\xC0\x39\xD1\x0F\x95\xC0\xC3')
        b.ready()
        DAYS.append(here)
        b.call(f'day_{r}', 0x171160, CTX + 0x140000000)
        b.call(f'day_again_{r}', 0x171160, CTX + 0x140000000)
        said = b.ask([(f, a) for _, a in armies for f in (0x2CB050, 0x2CB6C0, 0x234DE0)])
        IDLE.update((r, n) for i, (n, a) in enumerate(armies) if any(x.eax for x in said[3 * i:3 * i + 3]) or w.b(a + 0x23) or a not in listed)   # 171160 leaves it out
        for n, a in armies:                                                                    # the original's own answer for the longer reach, asked past our hook
            form, h = here[n][:2]
            own, far = reaches(form)
            b.put(rec, struct.pack('<HHIII', n, 0, 0x1B, w.w(a + 0x16) << 16, h) + bytes(0x10))
            b.call(f'all_{r}_{n}', 0x171820, CTX + 0x140000000, rec, h, far)
    REC[0] = rec
    FIRST.update(first)                                                                          # a pair names a troop's own cell, which this test has changed: it is met where it is entered on the map
    near = sorted({c for here in DAYS for f in here.values() for k in (1, 2) for c in ring(f[1], k) if c is not None})
    out = w.spare(16)
    WALLS.clear()
    for c, x in zip(near, b.ask([(0x16FA40, out, out + 4, w.cell(c)) for c in near])):        # a city or a gate has many cells, its pair names one
        v = next((v for at, _, v in x.changes if at == out), 0)
        if v & 0xFFFFFFFF in (5, 6):
            WALLS.setdefault((v & 0xFFFFFFFF, v >> 32), []).append(c)
    towns = b.ask([(0x32E3B0, w.root, k) for k in range(1, 47)])                                # a 정란 that really stands beside a city, and one a cell farther: the walls ask who stands there
    middle = [x.eax for x in b.ask([(0x22F190, x.rax) for x in towns])]
    for k in (2, 3):
        n, a, i = next((n, a, i) for n, a in armies for i, h in enumerate(middle) if (spot(h, first[n]) or (9,))[0] == k)
        b.put(a + 0x1B, bytes([8, 8]))
        b.put16(a + 0x2A, first[n])
        b.put16(w.cell(first[n]) + 0x1C, n)
        wall = next(c for c in ring(middle[i], 1) if (spot(c, first[n]) or (9,))[0] == k - 1)
        look = min(range(6), key=lambda m: off(angle(spot(first[n], wall)), m * 600))                # it looks at the walls, as the fight of that day would have turned it
        b.put8(a + 0x36, next(v for v, f in MOVED.items() if f == look))
        b.put(a + 0x23, bytes(3))
        p = w.spare(0x100)
        at, node = p + 0xA8, p + 0xC8
        b.put(p + 0xA0, struct.pack('<Q', node))
        b.put(at, struct.pack('<HHIII', n, 0, 0x1B, 0, first[n]) + bytes(0x10))
        b.put(node, struct.pack('<QHHIII', at, i + 1, 0, 5, 0, wall) + bytes(0x20))
        b.ready()
        CITY.append((f'city_{k}', towns[i].rax))
        b.call(f'city_{k}', 0x16AC00, p)


def reaches(form): return OWN.get(form, 1), max(OWN.get(form, 1), 2 if '1' in PLAN[str(form)]['atk'][6:] else 1)


def of_day(w, run, name):
    """{troop: [(kind, id, cell)]} of the list 171160 made."""
    kept = {a: v for a, _, v in run['nodes'].changes}                                          # the empty lists as they were laid out: only what differs from them is told later
    now = {a: v for a, _, v in run[name].changes}
    get = lambda a: now[a] if a in now else kept[a] if a in kept else w.q(a)
    out, node, seen_ = {}, get(CTX + 0x140000000 + 0x90 + 0x10), 0
    while node and seen_ < 5000:
        who = get(get(node))
        if who >> 32 == 0x1B:
            out.setdefault(who & 0xFFFF, []).append((get(node + 8) >> 32, get(node + 8) & 0xFFFF, get(node + 16) >> 32))
        node, seen_ = get(node + 0x30), seen_ + 1
    return {k: sorted(v) for k, v in out.items()}


def turns(run, name):
    """{the address of a troop: the cell its model is turned to}"""
    now = {a: v for a, _, v in run[name].changes if TURNS[0] <= a < TURNS[0] + 16 * 1200}
    return {now[a]: now.get(a + 8, 0) & 0xFFFFFFFF for a in sorted(now) if a > TURNS[0] and not (a - TURNS[0]) % 16}


def pairs(w, run, name, rec):
    kept = {a: v for a, _, v in run['nodes'].changes}                                          # the empty lists as they were laid out: only what differs from them is told later
    now = {a: v for a, _, v in run[name].changes}
    get = lambda a: now[a] if a in now else kept[a] if a in kept else w.q(a)
    return sorted((get(a + 8) >> 32, get(a + 8) & 0xFFFF, get(a + 16) >> 32) for a, v in now.items() if v == rec and a >> 40 != rec >> 40)


def soldiers(w, answer, a):
    at = a + 0x16
    now = next((v for x, _, v in answer.changes if x == at & ~7), None)
    return w.w(at) if now is None else now >> 8 * (at & 7) & 0xFFFF


STATE = {}


def judge(w, original, ours):
    if refused(ours):
        yield refused(ours)
        return
    zones, STATE['note'] = {}, {}
    for name, a, n, form, moved, p in BLOWS:
        was, now, have = original[name], ours[name], w.w(a + 0x16)
        if now.fault:
            yield f'{name}: {now}'
            continue
        lost, loses, face = have - soldiers(w, was, a), have - soldiers(w, now, a), MOVED[moved]
        z = 'f' if face is None else PLAN[str(form)]['zone'][seen(p, face)]
        part = {'f': 100, 's': PLAN[str(form)]['hs'], 'r': PLAN[str(form)]['hr']}[z]
        want = lost if lost <= 0 or part == 100 else max(1, min(have, 9999, lost * part // 100))
        zones[z] = zones.get(z, 0) + (lost > 0)
        if loses != want and not lost == loses == 1:                                           # 175950 makes one of no loss at all, after our hook
            yield f'{name}: formation {form}, hit from {z}, {have} soldiers: the original takes {lost}, ours {loses}, the table says {want}'
    left = lone = fewer = more = named = turned = fights = looks = 0
    at = dict(w.armies())
    fronts, short = {}, lambda l: sorted({x[:2] for x in l})   # one pair for a city or a gate, whichever of its cells the original takes
    for r, here in enumerate(DAYS):
        bad = next((f'{c}_{r}: {ours[f"{c}_{r}"]}' for c in ('day', 'day_again') if ours[f'{c}_{r}'].fault), None)
        if bad:
            yield bad
            continue
        was, now, again = of_day(w, original, f'day_{r}'), of_day(w, ours, f'day_{r}'), of_day(w, ours, f'day_again_{r}')
        models = turns(ours, f'day_{r}')
        if now != again:
            yield f'day {r}: the list made twice is not the same'
        for n, (form, h, moved, told, hunts) in here.items():
            if (r, n) in IDLE:
                left += 1
                continue
            own, far = reaches(form)
            full = pairs(w, original, f'all_{r}_{n}', REC[0])
            if len(full) != original[f'all_{r}_{n}'].eax:
                yield f"day {r}, troop {n}: the test reads {len(full)} pairs of the original's {original[f'all_{r}_{n}'].eax}"
                continue
            full = [x for x in full if (spot(h, FIRST[x[1]] if x[0] == 0x1B else x[2]) or (9,))[0] > own or x[:2] in short(was.get(n, []))]   # what 171160 itself takes out again
            before = fronts.get(n)
            face, foe = before[1:] if before and before[0] == h else (MOVED[moved], None)
            foes = [(k, i, x, spot(h, x)) for k, i, c in full for x in (WALLS.get((k, i), []) if k in (5, 6) else [FIRST[i]] if k == 0x1B else [c]) if (spot(h, x) or (9,))[0] <= far]
            said = pick(form, face, foes, [(0x1B, told), (0x1B, hunts), foe], models.get(at[n])) if foes else None
            if face is None and not foes:
                want = was.get(n, [])
            elif not foes:
                want, fronts[n] = [], (h, face, None)
            else:
                (k, i, c, p), front = said
                turned += front != face
                named += i in (told, hunts) and k == 0x1B
                fronts[n] = h, front, (k, i)
                want = sorted((k, i, c) for k, i, c, p in foes if PLAN[str(form)]['atk'][seen(p, front)] == '1')
                looks += not want
                to = models.get(at[n])                                                         # it is seen to look at him, whether it attacks or not
                rule = PLAN[str(form)]                                                         # a formation that is the original's goes through its code: any of those it fights
                plain = rule['hs'] == rule['hr'] == 100 and all((rule['atk'][x] == '1') == (ring_of(x) <= own) for x in range(36))
                if not plain and to not in [x[2] for x in foes if x[:2] == (k, i)] + [ring(h, d)[front * d] for d in (1, 2)]:
                    yield f'day {r}, troop {n}: formation {form} at {h} looks at {c}, its model is turned to {to}'
            have = now.get(n, [])
            lone += n in now and n not in was
            fights += bool(have)
            if short(have) != short(want):
                yield f'day {r}, troop {n}: formation {form} at {h}, front {face}: ours {have}, the table {want}, the original {was.get(n)}'
            fewer += len(have) < len(was.get(n, []))
            more += any(x[:2] not in short(was.get(n, [])) for x in have)
    def town(run, k):                                                                          # soldiers (+3Ch) the city loses, and what changes in its walls (a building of its own, city +4Eh)
        at, now = CITY[k - 2][1], {a: v for a, _, v in run[f'city_{k}'].changes}
        walls = w.q(w.root + 0x6DA98 + 8 * w.w(at + 0x4E))
        return (w.q(at + 0x38) >> 32) - (now.get(at + 0x38, w.q(at + 0x38)) >> 32), [(a - walls, was, v) for a, was, v in run[f'city_{k}'].changes if 0 <= a - walls < 0x40]
    beside_, farther = town(ours, 2), town(ours, 3)
    own, far = reaches(8)                                                                      # facing_editor says nothing about 정란: there it reaches as in the original, and a cell farther it does what the original does
    if far > own:
        wrong = farther[0] <= 0 or [x[0] for x in farther[1]] != [0x10] or not farther[1][0][2] < farther[1][0][1]   # another troop, so another number: +14h, what the walls have left, goes down
    else:
        wrong = farther[0] <= 0 or farther[1] or farther != town(original, 3)
    if beside_ != town(original, 2) or not beside_[1] or wrong:
        yield f'a 정란 beside a city takes {beside_} (soldiers, walls), the original {town(original, 2)}; one cell farther {farther}, the original {town(original, 3)}'
    STATE['note'] = {'hits by zone': zones, 'fights': fights, 'left out': left, 'fewer than the original': fewer, 'reaches farther': more, 'only because of the reach': lone, 'named': named, 'turned': turned, 'looks and attacks nobody': looks,
                     'city beside, farther (soldiers, walls)': [beside_, farther]}
    if min(zones.get(z, 0) for z in 'fsr') < 5 or not fewer or not more or not named or not turned:
        yield f"too little is tried: {STATE['note']}"


def note(w, original, ours): return STATE['note']
