"""An ability of 200 in a save, asked without 능력치 200 (audit1226-13): the original's own answer (231770) stops at its cap of 120, the most an officer with
treasure and posts can have there, so a save of the mod opens as an ordinary one. With the switch on the same officer has all of it. The cap is two coded bytes of the officer
(+0x1EC, +0x1ED charm) that every load writes anew (22AE40, 22ADD0): the save does not carry it."""
WORLD, SWITCH = 's05', ['scenario_editor.enabled']
ABILITY, CAP, SEALS = 0x231770, 120, (0x22AE40, 0x22ADD0)


def steps(b):
    w = b.world
    people = [w.person(n) for n in range(1, 1000) if w.person(n) and w.b(w.person(n) + 0xE6) in (1, 2, 3, 4)][:6]
    for i, p in enumerate(people):
        for k in range(5):
            b.put8(p + 0xEC + k, 200)
    b.ready()
    for i, p in enumerate(people):
        for seal in SEALS:                                               # the end of the load of one officer
            b.call(f'load_{i}_{seal:X}', seal, p, stays=True)
    for i, p in enumerate(people):
        for k in range(5):
            b.call(f'{i}_{k}', ABILITY, p, k, 0)


def judge(w, original, ours):
    original, ours = ({k: a for k, a in r.items() if not k.startswith('load')} for r in (original, ours))
    if len(original) != 30:
        yield f'{len(original)} answers: no officers in this state'
    for k, o in original.items():
        if not 0 < o.eax <= CAP:
            yield f'{k}: the original answers {o.eax}'
    if not all(a.eax == 200 for a in ours.values()):
        yield f'the switch is on: {sorted({a.eax for a in ours.values()})}'


def note(w, original, ours):
    top = lambda r: max(a.eax for k, a in r.items() if not k.startswith('load'))
    return {'original': top(original), 'ours': top(ours)}
