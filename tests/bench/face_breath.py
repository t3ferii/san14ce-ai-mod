"""새 얼굴 숨쉬기 (breath1229), our real DLL in the original's own code: 842C50 (the window of an officer shows a face), 932DD0 (a face on a node), 8744D0 and 8A8FA0 (the picture is counted, and
loaded there and then when nobody has it), 8AA920 (which picture the node gets), 8AA060 and 8AECF0 (the last one gives it back). What these ask of the UI library, the disk and the graphics card is
written down instead of done, so the test sees which face and which picture every node gets and whether the movement plays.
A face the scenario says nothing about, one that is switched off, one whose page cannot be made and a face of the game's: as in the original. One with a curve: the number the game loads by stays the
true one, the three nodes get part 1, 2 and 3 of one picture of ours, and it plays. That picture is made once, again after the curve changed, and goes with the game's own, each once.
The next scenario says nothing about the face: it stands still again."""
import ctypes, importlib.util, os, shutil, struct
WORLD, SWITCH, KINDS = 's05', ['scenario_editor.enabled'], ('diag',)
spec = importlib.util.spec_from_file_location('bench_facing_told', os.path.join(os.path.dirname(__file__), 'facing.py'))
facing = importlib.util.module_from_spec(spec)
spec.loader.exec_module(facing)
BASE, ROOM = 0x140000000, 0x8ACF20          # the body of 8ACF20 (the disk), 1190 bytes that nobody runs here: the code of the recorder
STOP, PLAY, FACE, PIECE, MAKE, GIVE, DROP, LOAD = range(1, 9)
CURVE = {1: (0, 430), 2: (318, 500), 3: (636, 430), 9: (0, 780), 10: (318, 840), 11: (636, 780)}
SHOWN, AT = [], {}


def u64(v): return struct.pack('<Q', v)


def free_number():
    """The highest number without a picture of the player's own on this PC: the one the editor gives the first face it makes."""
    path = ctypes.create_unicode_buffer(260)
    ctypes.windll.shell32.SHGetFolderPathW(None, 5, None, 0, path)
    own = os.path.join(path.value, 'KoeiTecmo', 'SAN14', 'ADD_FACE')
    return next(n for n in range(7999, 6999, -1) if not any(os.path.exists(os.path.join(own, f'EDIT_KAO_{k}', f'EDIT_KAO_{k}_{n - 7000}.s14.zp')) for k in 'LMS'))


def written(cursor, tag, answer=None):
    """tag, rcx, rdx, r8, then the fifth argument of PIECE, the first eight bytes of what rdx points to of MAKE, else 0. rax, r10 and r11 are used."""
    c = b'\x48\xB8' + u64(cursor) + b'\x4C\x8B\x10' + b'\x49\xC7\x02' + struct.pack('<I', tag) + b'\x49\x89\x4A\x08' + b'\x49\x89\x52\x10' + b'\x4D\x89\x42\x18'
    c += (b'\x4C\x8B\x1A' if tag == MAKE else b'\x44\x8B\x5C\x24\x28' if tag == PIECE else b'\x45\x31\xDB') + b'\x4D\x89\x5A\x20' + b'\x49\x83\xC2\x28' + b'\x4C\x89\x10'
    return c + (b'\x48\xB8' + u64(answer) + b'\xC3' if answer is not None else b'')


def steps(b):
    w, face = b.world, free_number()
    for i in b.lab.runner.free:
        for n in ('made', 'faces'):
            shutil.rmtree(os.path.join(b.lab.runner.folder(i), 'AI_TacticsMod', 'data', 'scenario_editor', n), ignore_errors=True)
    log = w.spare(0x6000)
    cursor, items, manager, listed, games, counts, count, window, table, card, nodes, node_table = (w.spare(n) for n in (16, 0x200, 0x200, 0x20, 0xC0, 0x40, 0x10, 0x300, 0x200, 0x40, 0x600, 0x100))
    game, other, ours = games + 0x40, games + 0x80, items + 0x40
    AT.update(face=face, game=game, other=other, ours=ours, log=log)
    b.put64(cursor, log)
    b.put64(items, ours)
    at = [BASE + ROOM]

    def code(data):
        here = at[0]
        assert here + len(data) < BASE + ROOM + 1190, 'the recorder is longer than the function it lies in'
        b.put(here, data)
        at[0] += len(data)
        return here

    def jump(rva, to): b.put(BASE + rva, b'\xE9' + struct.pack('<i', to - (BASE + rva + 5)))
    # 8ACF20(manager, place): the picture of that place is loaded
    code(written(cursor, LOAD) + b'\x48\x63\xC2' + b'\x49\x89\xC3' + b'\x49\xC1\xE3\x06' + b'\x49\xBA' + u64(games) + b'\x4D\x01\xD3' + b'\x4C\x8B\x91\x78\x01\x00\x00' + b'\x4D\x89\x1C\xC2' + b'\xB8\x01\0\0\0\xC3')
    for rva, tag, answer in ((0x875A50, STOP, 0), (0x874890, PLAY, 0), (0x8AAD30, PIECE, 1), (0x8ADFB0, GIVE, 0), (0x3F9170, DROP, 0)):
        jump(rva, code(written(cursor, tag, answer)))
    make = code(written(cursor, MAKE) + b'\x48\xB8' + u64(items) + b'\x4C\x8B\x10' + b'\x4C\x8B\x99\x78\x01\x00\x00' + b'\x4D\x89\x13' + b'\x41\xC7\x02\x09\x00\x00\x00' + b'\x49\x83\xC2\x40' + b'\x4C\x89\x10'
                + b'\xB8\x01\x00\x00\x00\xC3')
    jump(0x8AA560, code(written(cursor, FACE) + b'\x31\xC0' + b'\x41\x81\xF8' + struct.pack('<I', face) + b'\x0F\x95\xC0' + b'\xFF\xC0\xC3'))    # the place of a face: 1 ours, 2 any other
    jump(0xAD4540, code(b'\x0F\xB6\x42\x19' + b'\x2C\x61' + b'\xC1\xE0\x09' + b'\x49\xBA' + u64(nodes) + b'\x4C\x01\xD0\xC3'))                     # the node by the last letter of its name
    jump(0xE0FD70, code(b'\x4C\x89\x02\xC3'))                                                                                                      # the name of a node: here its number
    for rva, value in ((0x931E20, 0), (0x85FDB0, 0), (0x871190, 0), (0xAD4610, 0), (0x8792B0, 0), (0x370FB0, 0), (0x217820, 1), (0x8ACC10, 1), (0x8ACC40, 1), (0x8AA890, 1), (0x8AAFC0, 1), (0xACC350, 0)):
        b.put(BASE + rva, b'\xB8' + struct.pack('<I', value) + b'\xC3')
    say, itself = code(b'\x48\xB8' + u64(nodes) + b'\xC3'), code(b'\x48\x89\xC8\xC3')
    for slot in (0x108, 0x128):
        b.put64(table + slot, say)
    b.put64(table + 0xC8, say)
    b.put64(window, table)
    b.put64(window + 0x2F * 8, card)
    b.put64(window + 0x20, nodes)
    b.put64(window + 0x12 * 8, window)
    b.put64(card, table)
    for slot in (0, 0x70):
        b.put64(node_table + slot, itself)
    for i in range(3):
        b.put64(nodes + 0x200 * i, node_table)
        b.put16(nodes + 0x200 * i + 0x18, i + 1)
        b.put8(nodes + 0x200 * i + 0x112, 1)
    b.put64(BASE + 0x27D73E0, manager)
    b.put64(manager + 0x178, listed)
    b.put64(manager + 0x180, counts)
    b.put32(counts + 0xC, 4)
    b.put64(counts + 0x10, count)
    for g, pages in ((game, 1), (other, 3)):
        b.put32(g, 9)
        b.put32(g + 0x38, pages)

    def show(name, number, play=1):
        b.call(name, 0x842C50, window, number, play, stays=True)
        b.get('end_' + name, cursor, 8)
        SHOWN.append(name)

    def curve(name, on, bend=0):
        cells = {0: on, **{k: x << 16 | (y + (bend if k == 2 else 0)) for k, (x, y) in CURVE.items()}}
        facing.told(b, [f'facebreath {face} {k} {v}' for k, v in cells.items()], name)
    SHOWN.clear()
    b.ready()
    b.service('editor.lab')
    b.call_ours('face', '*s+18', stays=True)
    show('nothing_said', face)
    curve('edit_unmade', 1)
    b.put(BASE + 0x8AD530, b'\x33\xC0\xC3')
    show('unmade', face)
    jump(0x8AD530, make)
    curve('edit_on', 1, 20)
    show('breathes', face)
    show('again', face)
    curve('edit_off', 0, 20)
    show('off', face)
    curve('edit_on_again', 1, 20)
    show('on_again', face)
    curve('edit_moved', 1, 40)
    show('moved', face)
    show('other', 7000 if face != 7000 else 7001)
    show('of_the_game', 13)
    show('anew', face)
    show('still', face, 0)
    facing.told(b, [f'facebreath {face - 1} 0 0'], 'edit_next')
    show('next_scenario', face)
    show('of_the_game_again', 13)
    b.get('log', log, 0x6000)


def told(run):
    out, at = {}, AT['log']
    for name in SHOWN:
        end = struct.unpack('<Q', run['end_' + name].bytes)[0]
        r = [struct.unpack_from('<5Q', run['log'].bytes, o - AT['log']) for o in range(at, end, 40)]
        at = end
        out[name] = {'faces': sorted({x[3] & 0xFFFFFFFF for x in r if x[0] == FACE}), 'pieces': [(x[1], x[4] & 0xFFFFFFFF) for x in r if x[0] == PIECE], 'plays': any(x[0] == PLAY for x in r),
                     'made': [x[4] >> 32 for x in r if x[0] == MAKE], 'loaded': sum(x[0] == LOAD for x in r), 'given': [x[1] for x in r if x[0] == GIVE], 'dropped': [x[1] for x in r if x[0] == DROP and x[2] == 0x40]}
    return out


def judge(w, original, ours):
    if ours['face'].eax != AT['face']:
        yield f"face: the editor made number {ours['face'].eax}, not {AT['face']}"
        return
    for n in ('edit_unmade', 'edit_on', 'edit_off', 'edit_on_again', 'edit_moved', 'edit_next'):
        a = ours[n]
        if a.fault or a.eax & 0x80000000 or not a.eax:
            yield f'{n}: the edits are refused: {a}'
    o, n, piece = told(original), told(ours), lambda i: AT['ours'] + 0x40 * i
    if [(o[k]['plays'], o[k]['loaded'], len(o[k]['given'])) for k in ('nothing_said', 'other', 'of_the_game', 'anew')] != [(False, 1, 0), (False, 1, 1), (True, 0, 0), (False, 1, 1)] or o['breathes']['pieces'] != [(AT['game'], p) for p in (1, 2, 3)]:
        yield f'the original does not do here what the test takes for granted: {o}'
    gone = {'other': [0, 1], 'of_the_game_again': [2]}
    for k in ('nothing_said', 'unmade', 'off', 'other', 'of_the_game', 'next_scenario', 'of_the_game_again'):
        want = dict(o[k])
        for part in ('given', 'dropped'):
            want[part] = sorted(want[part] + [piece(i) for i in gone.get(k, [])])
            n[k][part] = sorted(n[k][part])
        if n[k] != want:
            yield f'{k}: {n[k]} is not the original {want}'
    for k, item, made in (('breathes', 0, 1), ('again', 0, 0), ('on_again', 0, 0), ('moved', 1, 1), ('anew', 2, 1), ('still', 2, 0)):
        want = {**o[k], 'faces': [AT['face']], 'pieces': [(piece(item), p) for p in (1, 2, 3)], 'plays': k != 'still', 'made': [2048 * 1024 + 52] * made}
        if n[k] != want:
            yield f'{k}: {n[k]}, not {want}'


def note(w, original, ours): return {'face': AT['face'], 'shown': len(SHOWN)}
