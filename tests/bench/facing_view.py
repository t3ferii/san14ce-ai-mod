"""진형 방향 전투, shown (edui1227-56): the original's two painters of map layer 4 (mode 0, one cell: 182270; mode 8, the reach of the leader's trait: 182440) and their question whether
to paint anew, called through the table the game calls them by, for troops of all fourteen formations. With ours every byte is the original's but those of the troop's cells, which are
the ones the values of the scenario say (the recommended ones, facing.py), worked out here once more; the map's colours 7D..7F alone are written. A formation that fights as in the
original (edui1228-12: 추행, 투석 and the ships have no values) shows what the original shows."""
import importlib.util, os, struct

S = importlib.util.spec_from_file_location('facing_for_view', os.path.join(os.path.dirname(__file__), 'facing.py'))
F = importlib.util.module_from_spec(S)
S.loader.exec_module(F)
WORLD, SWITCH, KINDS = 's05', ['scenario_editor.enabled'], ('diag',)
BASE, SLOTS, CODE = F.BASE, {'again0': 0x1398650, 'paint0': 0x1398658, 'again8': 0x13986C0, 'paint8': 0x13986C8}, 0xFFAA38 + 16
MOUSE = BASE + 0x1B65300 + 0x110
CASES, AT = [], {}


PLAIN = {n for n in range(1, 15) if not F.recommended(n, F.PLAN[str(n)])}


def steps(b):
    F.told(b, F.edits())
    w = b.world
    CASES.clear()
    for i, (k, slot) in enumerate(SLOTS.items()):                                              # jmp [slot]
        AT[k] = CODE + 8 * i
        b.put(BASE + AT[k], b'\xFF\x25' + struct.pack('<i', slot - AT[k] - 6))
    game = w.q(BASE + 0x1BB6D50)
    b.put(game + 0x2F920, struct.pack('<I', 0x3C) * 0x80)                                       # 18B000: no colour is taken
    b.stub(0x18E70, 0, 'the map object, made at its first use')
    b.put(BASE + 0x18E70, b'\x48\xB8' + struct.pack('<Q', BASE + 0x1B65300) + b'\xC3')
    b.stub(0x189DD0, 0, 'the picture of the colours on the graphics card')
    mode, state, out = w.spare(0x80), game + 0x2F488, w.spare(48400)                             # the state of layer 4; layer 5's comes 14h later
    AT['out'], AT['map'] = out, game
    corners = [0, 1, 219, 220, 48180, 48399, 219 * 220 + 100, 1]
    for i, (n, a) in enumerate(w.armies()[:42]):
        form, moved = i % 14 + 1, (i // 14 + i) % 7
        b.put(a + 0x1B, bytes([form] * 2))
        b.put8(a + 0x36, moved)
        if i >= 34:
            b.put16(a + 0x2A, corners[i - 34])
        h = w.w(a + 0x2A)
        b.put64(MOUSE, a)
        for m in (0, 8):
            b.put(state, struct.pack('<IIIII', h, h if m == 0 else n, 0, 1, 1))
            b.put(mode + 0x54, struct.pack('<I', 9))
            b.ready()
            CASES.append((f'paint{m}_{i}', n, a, form, moved, h, m))
            b.call(f'paint{m}_{i}', AT[f'paint{m}'], mode, state, out, 0)
            b.call(f'none{m}_{i}', AT[f'paint{m}'], mode, state, 0, 0)
    b.put64(MOUSE, 0)                                                                          # nothing under the mouse
    b.ready()
    b.put64(MOUSE, w.armies()[0][1])
    b.put(state + 0x14, struct.pack('<IIIII', 5, 5, 0, 1, 1))
    b.ready()
    b.call('upper', AT['paint0'], mode, state + 0x14, out, 0)
    b.call('upper_still', AT['again0'], mode, state + 0x14, 5, 5)
    b.put64(MOUSE, 0)
    b.ready()
    b.call('empty', AT['paint0'], mode, state, out, 0)
    b.put64(MOUSE, w.armies()[0][1])
    b.put(state, struct.pack('<IIIII', 5, 5, 0, 1, 1))
    b.ready()
    b.call('still', AT['again0'], mode, state, 5, 5)                                           # the same cell: the original says no, a troop that is not painted yet asks for it
    b.call('moved', AT['again0'], mode, state, 6, 6)


def cells(w, run, name):
    """{cell: byte} of the painted bytes (they were zero)."""
    out = {}
    for a, _, v in run[name].changes:
        d = a - AT['out']
        if 0 <= d < 48400:
            out.update((d + j, v >> 8 * j & 255) for j in range(8) if v >> 8 * j & 255 and d + j < 48400)
    return out


NOTE = {}


def judge(w, original, ours):
    if F.refused(ours):
        yield F.refused(ours)
        return
    seen, faced, plain = [0, 0, 0], 0, 0
    for name, n, a, form, moved, h, m in CASES:
        was, now = cells(w, original, name), cells(w, ours, name)
        if ours[name].fault or ours[name].eax != original[name].eax:
            yield f'{name}: {ours[name]} / {original[name]}'
            continue
        plan, face = F.PLAN[str(form)], F.MOVED[moved]
        own, far = F.reaches(form)
        far = own if face is None else far
        want = dict(was)
        plain += form in PLAIN
        for k in () if form in PLAIN else (1, 2, 3):
            for i, c in enumerate(F.ring(h, k)):
                if c is None:
                    continue
                at = F.seen((k, i), face) if face is not None else None
                if k <= far and (face is None or plan['atk'][at] == '1'):
                    want[c] = 0x7D
                elif face is not None and k < 3 and plan['zone'][at] != 'f' and plan['h' + plan['zone'][at]] != 100:
                    want[c] = 0x7E + (plan['zone'][at] == 'r')
        for v in now.values():
            if v >= 0x7D:
                seen[v - 0x7D] += 1
        faced += face is not None
        if now != want:
            yield f'{name}: formation {form}, front {face}, at {h}: too much {sorted(set(now.items()) - set(want.items()))[:6]}, missing {sorted(set(want.items()) - set(now.items()))[:6]}'
        if ours[f'none{m}_{name.split("_")[1]}'].eax:
            yield f'{name}: painted without bytes'
        stray = [hex(x[0] - AT['map']) for x in ours[name].changes if x not in original[name].changes and AT['map'] <= x[0] < AT['map'] + 0x40000
                 and not 0x2FB20 + 0x7D * 16 <= x[0] - AT['map'] < 0x2FB20 + 0x80 * 16 and not 0x2F000 < x[0] - AT['map'] < 0x31000]
        if stray:
            yield f'{name}: writes elsewhere in the map: {stray[:4]}'
    if cells(w, ours, 'upper') != cells(w, original, 'upper') or ours['upper_still'].eax:
        yield 'layer 5 is not the original\'s'
    if cells(w, ours, 'empty') != cells(w, original, 'empty'):
        yield 'cells without a troop under the mouse'
    if original['still'].eax or not ours['still'].eax or not original['moved'].eax or not ours['moved'].eax:
        yield f"painting anew: {[(k, original[k].eax, ours[k].eax) for k in ('still', 'moved')]}"
    if min(seen) < 40 or faced < 40 or plain < 20:
        yield f'too little is seen here: {seen}, {faced}, {plain}'
    NOTE.update(red=seen[0], yellow=seen[1], blue=seen[2], painted=len(CASES), plain=plain)


def note(w, original, ours): return NOTE
