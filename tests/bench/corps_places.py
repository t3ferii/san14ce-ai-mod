"""군단 자리 검사 (report1226-2). The original offers 군단신설 while any of 51 places is free, though a new corps can only take 1..45 (2D9A50): with the
45 taken and a tribe's place empty, the original says yes and the game ends. With our editor: no, with the original's own reason (0x5909)."""
WORLD, SWITCH = 's05', ['scenario_editor.enabled']


def steps(b):
    w = b.world
    force = 11
    corps = [w.q(w.root + 0xE0D0 + 8 * n) for n in range(52)]
    model = next(c for c in corps[1:46] if w.b(c + 0x10) not in (0, force) and w.w(c + 0x12))
    text = w.spare()          # where the original writes the number of its reason
    for name, left in (('two', 2), ('one', 1), ('none', 0)):
        taken = [n for n in range(1, 46) if not w.b(corps[n] + 0x10)]
        for n in taken[:max(0, len(taken) - left)]:
            b.put(corps[n] + 0x10, w.read(model + 0x10, 4))
        for n in range(46, 51):
            b.put(corps[n] + 0x10, bytes(4))
        b.ready()
        b.call(f'open_{name}', 0x70F5E0, w.force(force), 0)
        b.call(f'reason_{name}', 0x70C830, w.force(force), text)


def judge(w, original, ours):
    # 70F5E0 asks for two places, 70C830 for one; five tribes' places are empty, so the original says yes to everything
    room = {'open_two': 1, 'open_one': 0, 'open_none': 0, 'reason_two': 1, 'reason_one': 1, 'reason_none': 0}
    for k, yes in room.items():
        if original[k].eax != 1:
            yield f'{k}: the original no longer says yes: {original[k]}'
        elif ours[k].eax != yes:
            yield f'{k}: ours says {ours[k].eax}, expected {yes}'
        elif yes and not ours[k].same(original[k]):
            yield f'{k}: with room left something else changed: {ours[k]} / {original[k]}'
    reason = [now & 0xFFFFFFFF for _, _, now in ours['reason_none'].changes]
    if reason != [0x5909]:
        yield f'reason_none: the reason is not the original one for a full list: {[hex(x) for x in reason]}'
