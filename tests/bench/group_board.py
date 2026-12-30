"""여러 부대 이동 (groupmove1224): seven calls of the original's 부대 목표 창 lead through our code. While the window is not held by our board (another
window of the same kind, the board refused), every one of them has to do what the original does, to the byte: orders to three units (7E9900 with its last
call 7EE690) and the buttons (7EE690). What the board itself does is the panel harness's and the player's to see."""
WORLD, SWITCH = 's05', ['officer_ui.group_board']
ORDER, BUTTON, UNDO, RIGHT = 0x7E9900, 0x7EE690, 0x7C76F0, 0x7CC260


def window(b, mode):
    """The part of the window's object these functions read: its records (+0x540), no lines (+0x560, +0x578), its mode (+0x538)."""
    w = b.world
    state, table = w.spare(0x800), w.spare(0x40)
    for i, (n, a) in enumerate(w.armies()[:3]):
        r = w.spare(0xA0)
        b.put32(r, 1 if i == 2 else 0)
        b.put32(r + 4, w.w(a + 0x12))
        b.put32(r + 0x6C, 1)
        b.put64(table + 8 * i, r)
    b.put64(state + 0x540, table)
    b.put64(state + 0x548, table + 24)
    b.put32(state + 0x538, mode)
    b.put64(state + 0x558, w.spare(0x40))
    b.put64(state + 0x4C8, w.spare(0x200))
    return state


def steps(b):
    w = b.world
    b.stub(0x7E4DA0, 0, 'the window draws the name of the unit')
    b.stub(0x7C7ED0, 0, 'the window draws its buttons')
    b.stub(0x7FD340, 0, 'the unit window sets its buttons')
    states = {m: window(b, m) for m in (0, 1, 3)}
    tries = []
    for mode, state in states.items():
        for action in (2, 3, 4, 5, 9, 11, 12):
            order = w.spare(0x40)
            b.put32(order, action)
            b.put32(order + 4, 9)
            b.put32(order + 8, 7)
            tries.append((f'order_{mode}_{action}', ORDER, state, order))
        for button in range(0, 14):
            bar = w.spare(0x100)
            b.put32(bar + 0x80, button)
            tries.append((f'button_{mode}_{button}', BUTTON, state, bar))
        tries += [(f'undo_{mode}', UNDO, state), (f'right_{mode}', RIGHT, state)]
    good = [t for t, a in zip(tries, b.ask([t[1:] for t in tries])) if not a.fault]
    b.world.tries = (len(good), len(tries))
    b.ready()
    for name, *call in good:
        b.call(name, *call)


def judge(w, original, ours):
    for k, o in original.items():
        if not ours[k].same(o):
            yield f'{k}: our code is in a window that is not its own: {ours[k]} / {o}'
    if sum(bool(o.changes) for o in original.values()) < 12:
        yield f'the original does too little here: {[len(o.changes) for o in original.values()]}'


def note(w, original, ours):
    return {'runs on this window without its pictures': w.tries, 'calls that write': sum(bool(o.changes) for o in original.values())}
