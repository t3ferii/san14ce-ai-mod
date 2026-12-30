"""인접 효과 충전 (adjramp1226), in the power of an army (2AAF30) of a real state of a game. An army that is in the field when the feature first looks has
the whole regional bonus; one that has just left its city has next to none of it, and the rest of its power is the original's; nothing else changes."""
WORLD, SWITCH, KIND = 's05', ['battle_rules.adjacency_ramp'], 'float'
POWER, TIMES, FORCE = 0x2AAF30, 0x2B2A90, 0x22E690


def steps(b):
    w = b.world
    armies = w.armies()
    for _, a in armies:                                                  # what the start of a turn writes (2EE5B0): where the army stands now
        b.put16(a + 0x152, w.w(a + 0x2A))
    forces = [a.eax for a in b.ask([(FORCE, a) for _, a in armies])]
    field = [(n, a, f) for (n, a), f in zip(armies, forces) if 1 <= f <= 45]
    times = [x.float for x in b.ask([(TIMES, w.cell(w.w(a + 0x152)), f, w.spare()) for _, a, f in field])]
    b.world.times = {n: t for (n, _, _), t in zip(field, times)}
    first = field[0][1]
    b.call('first', POWER, first, 0, 1, 1, stays=True)                   # the first question of the game: who is in the field now is full
    for n, a, f in field:
        b.call(f'field_{n}', POWER, a, 0, 1, 1)
    day = w.b(w.game + 0x37)
    left = [x for x in field if x[1] != first]
    for _, a, _ in left:                                                 # all but one go home for a day ..
        b.put16(a + 0x16, 0)
    b.put8(w.game + 0x37, day + 1)
    b.ready()
    b.call('home', POWER, first, 0, 1, 1, stays=True)
    b.put8(w.game + 0x37, day + 2)
    for n, a, _ in left:                                                 # .. and come out again
        b.put16(a + 0x16, w.men[n])
    b.ready()
    for n, a, _ in left:
        b.call(f'new_{n}', POWER, a, 0, 1, 1)


def judge(w, original, ours):
    lowered = 0
    for k, o in original.items():
        if not k.startswith('new_'):
            if not ours[k].same(o, 'float'):
                yield f'{k}: an army that is full: {ours[k]} / {o}'
            continue
        t = w.times[int(k[4:])]
        share = (ours[k].float / o.float * t - 1) / (t - 1) if o.float and t > 1.0001 else 0
        # a region that is only partly ours is full sooner: then the share of a small bonus is larger, never the bonus itself
        lowered += t > 1.0001 and ours[k].float < o.float
        if ours[k].changes != o.changes or not -0.001 <= share or share > 0.11 and share * (t - 1) > 0.02 or t <= 1.0001 and ours[k].float != o.float:
            yield f'{k}: two days out of thirty: {ours[k]} / {o}, multiplier {t:g}, share {share:.3f}'
    if lowered < 20:
        yield f'only {lowered} armies with a bonus: this state does not show the feature'


def note(w, original, ours):
    n = sorted((w.times[int(k[4:])], round(ours[k].float / original[k].float, 4)) for k in original if k.startswith('new_') and original[k].float)
    return {'multiplier, power now / before': n[-3:], 'armies': len(n)}
