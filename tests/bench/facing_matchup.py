"""진형 방향 전투 with 진형 상성 of the editor (facing1228): both in one blow. The original's damage, times the side or the rear, then the rule of the editor; and nothing of 조조전 on."""
import importlib.util, os, struct


def beside(name):
    s = importlib.util.spec_from_file_location('beside_' + name, os.path.join(os.path.dirname(__file__), name + '.py'))
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


F, M = beside('facing'), beside('form_matchup')
WORLD, SWITCH, KINDS = 's05', ['scenario_editor.enabled'], ('diag',)
BLOWS, SEEN = [], {}
ASKED, TOLD = [], {}


def steps(b):
    w = b.world
    ASKED.clear(); BLOWS.clear()
    armies = w.armies()
    for i, (n, a) in enumerate(armies):
        b.put(a + 0x1B, bytes([i % 14 + 1] * 2))
        b.put8(a + 0x36, 1 + i % 6)
    lines = F.edits() + [f'formmatch {a} {d + 256 * k} {v}' for a in range(1, 15) for d in range(1, 15) if M.rule(a, d) for k, v in enumerate(M.rule(a, d)) if v != (100, 0, 0)[k]]
    lists = []
    for i, (n, a) in enumerate(armies):
        for j in range(2):
            m, x = armies[(i * 11 + j * 5 + 1) % len(armies)]
            k = 1 + (i + j) % 2
            s = (i * 5 + j * 3) % (6 * k)
            c = F.ring(w.w(a + 0x2A), k)[s]
            if m == n or c is None:
                continue
            p = w.spare(0x100)
            rec, node = p + 0xA8, p + 0xC8
            b.put(p + 0xA0, struct.pack('<Q', node))
            b.put(rec, struct.pack('<HHIII', m, 0, 0x1B, 0, c) + bytes(0x10))
            b.put(node, struct.pack('<QHHIII', rec, n, 0, 0x1B, 0, w.w(a + 0x2A)) + bytes(0x20))
            lists.append(p)
            ASKED.append((a, x, c))
            BLOWS.append((a, w.b(a + 0x1B), w.b(x + 0x1B), F.MOVED[w.b(a + 0x36)], (k, s)))
    F.told(b, lines)
    b.ready()
    for i, p in enumerate(lists):
        b.call(f'blow_{i}', 0x16AC00, p)
    b.service('editor.matchup')                                                                # what 예상 피해량 is told, both rules: nobody here fights yet, so whoever sees the attacker near enough looks at him
    for i, (a, x, c) in enumerate(ASKED):
        was = w.w(x + 0x2A)
        b.put16(x + 0x2A, c)
        b.ready()
        b.call_ours(f'said_{i}', '*s+8', x, a, 100)
        b.put16(x + 0x2A, was)


def judge(w, original, ours):
    SEEN.clear(); TOLD.clear()
    if ours['edit'].eax & 0x80000000 or not ours['edit'].eax:
        yield f"the edits are refused: {ours['edit']}"
        return
    for i, (a, form, other, face, p) in enumerate(BLOWS):
        was, now, have = original[f'blow_{i}'], ours[f'blow_{i}'], w.w(a + 0x16)
        if now.fault:
            yield f'blow {i}: {now}'
            continue
        lost, loses = have - F.soldiers(w, was, a), have - F.soldiers(w, now, a)
        z = F.PLAN[str(form)]['zone'][F.seen(p, face)]
        part = {'f': 100, 's': F.PLAN[str(form)]['hs'], 'r': F.PLAN[str(form)]['hr']}[z]
        turned = lost if lost <= 0 or part == 100 else max(1, min(have, 9999, lost * part // 100))
        r = M.rule(other, form)
        want = turned if turned <= 0 or not r else max(1, min(have or 9999, 9999, turned * r[0] // 100 + r[1] - r[2]))
        SEEN[part != 100, bool(r)] = SEEN.get((part != 100, bool(r)), 0) + (lost > 0)
        if loses != want:
            yield f'blow {i}: {other} against {form} ({z}), {have} soldiers: the original takes {lost}, ours {loses}, both rules {want}'
        said = ours[f'said_{i}']
        reached = p[0] <= F.reaches(form)[1]                                                   # so near it looks at the attacker, whether it can attack him or not (formrules1228-6)
        z = F.PLAN[str(form)]['zone'][F.seen(p, F.pick(form, face, [(0, 0, 0, p)], [])[1])] if reached else z
        tell = max(1, min(have, 9999, {'f': 100, 's': F.PLAN[str(form)]['hs'], 'r': F.PLAN[str(form)]['hr']}[z]))
        if r:
            tell = max(1, min(have or 9999, 9999, tell * r[0] // 100 + r[1] - r[2]))
        TOLD[reached, part != 100] = TOLD.get((reached, part != 100), 0) + 1
        if said.fault or said.eax != tell:
            yield f'said {i}: {form} hit from {z} at {p}, reached {reached}: ours {said.eax}, must be {tell}'
    if min(TOLD.get((x, True), 0) for x in (False, True)) < 2:
        yield f'too little is asked: {TOLD}'
    if min(SEEN.get((x, y), 0) for x in (0, 1) for y in (0, 1)) < 3:
        yield f'too little is tried: {SEEN}'


def note(w, original, ours): return {'asked (reached, side or rear)': {str(k): v for k, v in TOLD.items()}, 'side or rear, 상성': {str(k): v for k, v in SEEN.items()}}
