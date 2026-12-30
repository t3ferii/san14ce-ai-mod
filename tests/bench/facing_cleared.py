"""진형 방향 전투 after a scenario with values: its hooks stay in the game, and a scenario without a word about them (or 「모두 원작과 같게」) has to fight and to look as the original does
(edui1228-11, 12). The values are told, a day is fought, they are taken back, then every fight of facing.py and every painting of the map is the original's; told again, they hold again."""
import importlib.util, os, struct


def beside(name):
    s = importlib.util.spec_from_file_location('cleared_' + name, os.path.join(os.path.dirname(__file__), name + '.py'))
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


F = beside('facing')
WORLD, SWITCH, KINDS, BASE = 's05', ['scenario_editor.enabled'], ('diag',), F.BASE
SLOTS, CODE, MOUSE, SEEN = {'again0': 0x1398650, 'paint0': 0x1398658, 'again8': 0x13986C0, 'paint8': 0x13986C8}, 0x1B5C90 + 16, 0x1B65300 + 0x110, []
HEAP, LONG = [0], sum(len(x) + 1 for x in F.edits()) + 0x80


def day(b, name): b.call(name, 0x171160, F.CTX + BASE)


def steps(b):
    F.told(b, F.edits())
    for a in (0x171359, 0x171901, 0x172196, 0x16B925):
        b.get(f'call_{a:X}', BASE + a, 5)
    F.told(b, [], 'empty')
    w = b.world
    HEAP[0] = w.used + 0x100
    F.fight(b)
    SEEN.clear()
    game, armies = w.q(BASE + 0x1BB6D50), w.armies()
    b.put(game + 0x2F920, struct.pack('<I', 0x3C) * 0x80)
    b.put(BASE + 0x18E70, b'\x48\xB8' + struct.pack('<Q', BASE + 0x1B65300) + b'\xC3')
    b.stub(0x189DD0, 0, 'the picture of the colours on the graphics card')
    for i, (k, slot) in enumerate(SLOTS.items()):                                              # jmp [slot], behind the answer facing.py puts there
        b.put(BASE + CODE + 8 * i, b'\xFF\x25' + struct.pack('<i', slot - CODE - 8 * i - 6))
    w.used = HEAP[0]                                                               # 64 KB in all: what the fights of facing.py were made with is done with, its heap stands before that
    mode, state = w.spare(0x80), game + 0x2F488
    text = w.used
    w.used += LONG
    out = w.spare(0xBD40)
    assert w.used <= 0x10000, w.used
    b.put(mode + 0x54, struct.pack('<I', 9))
    for i, (n, a) in enumerate(armies[:14]):
        h = w.w(a + 0x2A)
        b.put64(BASE + MOUSE, a)
        for m in (0, 8):
            b.put(state, struct.pack('<IIIII', h, h if m == 0 else n, 0, 1, 1))
            b.ready()
            for what, args in (('paint', (mode, state, out, 0)), ('again', (mode, state, h, h)))[:1 if m else 2]:   # mode 8 asks more of the game than stands here
                SEEN.append(f'{what}{m}_{i}')
                b.call(SEEN[-1], CODE + 8 * (list(SLOTS).index(f'{what}{m}')), *args)
    day(b, 'day_empty')
    w.used = text
    F.told(b, F.edits(), 'again')
    assert w.used <= text + LONG
    day(b, 'day_told')


def the_same(w, original, ours, name):
    """A list of a day has bytes nobody writes (171160 copies its records with what the stack held between their fields): those are compared as the game reads them."""
    if not name.startswith('day_'):
        return ours[name].same(original[name])
    game = lambda run: [c for c in run[name].changes if c[0] >> 40 != 0x61]
    return not ours[name].fault and ours[name].eax == original[name].eax and game(ours) == game(original) and F.of_day(w, ours, name) == F.of_day(w, original, name) != {}


def judge(w, original, ours):
    for n in ('edit', 'again'):
        if ours[n].fault or ours[n].eax & 0x80000000 or not ours[n].eax:
            yield f'the edits are refused: {ours[n]}'
            return
    if ours['empty'].fault or ours['empty'].eax:
        yield f"the empty scenario: {ours['empty']}"
    if any(ours[n].bytes == original[n].bytes for n in original if n.startswith('call_')):
        yield 'the hooks are not in: nothing is tried'
    for name in [n for n in original if n.startswith(('blow_', 'day_', 'all_', 'city_')) and n != 'day_told'] + SEEN:
        if not the_same(w, original, ours, name):
            yield f'{name}: {ours[name]} / the original {original[name]}'
    if ours['day_told'].fault or the_same(w, original, ours, 'day_told'):
        yield f"told again, the day is the original's: {ours['day_told']}"


def note(w, original, ours): return {'the same as the original': sum(n.startswith(('blow_', 'day_', 'all_', 'city_')) for n in original) - 1 + len(SEEN)}
