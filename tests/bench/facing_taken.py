"""진형 방향 전투 when another mod has been at one of its places first (edui1228-16). The CALL at 171901 goes to a jump of somebody else (which leads to the original's function, so
the fights are the original's), then a scenario tells its values. None of the other three CALLs and none of the four places of the map's table may be ours, the CALL of the other mod
stays, every fight is the original's, and what 예상 피해량 is told is the plain damage. The values are taken all the same: they stay in the scenario."""
import importlib.util, os, struct


def beside(name):
    s = importlib.util.spec_from_file_location('taken_' + name, os.path.join(os.path.dirname(__file__), name + '.py'))
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


F = beside('facing')
WORLD, SWITCH, KINDS, BASE = 's05', ['scenario_editor.enabled'], ('diag',), F.BASE
CALLS, SLOTS, TAKEN, THEIRS = (0x171359, 0x171901, 0x172196, 0x16B925), (0x1398650, 0x1398658, 0x13986C0, 0x13986C8), 0x171901, 0x1B5DB0 + 16    # behind the answer facing.py puts there
SAID = []


def steps(b):
    b.stub(0x1B5DB0, 0, 'the same for a city')
    b.put(BASE + THEIRS, b'\xE9' + struct.pack('<i', 0x2A9A80 - THEIRS - 5))
    b.put(BASE + TAKEN, b'\xE8' + struct.pack('<i', THEIRS - TAKEN - 5))
    F.told(b, F.edits())
    for a in CALLS:
        b.get(f'call_{a:X}', BASE + a, 5)
    for a in SLOTS:
        b.get(f'slot_{a:X}', BASE + a, 8)
    F.fight(b)
    b.service('editor.matchup')
    SAID.clear()
    armies = b.world.armies()
    for i in range(20):
        b.call_ours(f'said_{i}', '*s+8', armies[i][1], armies[i + 1][1], 100)
        SAID.append(f'said_{i}')
    for a in CALLS:
        b.get(f'after_{a:X}', BASE + a, 5)


def judge(w, original, ours):
    why = F.refused(ours)
    if why:
        yield why
        return
    for name in [f'{k}_{a:X}' for k, v in (('call', CALLS), ('slot', SLOTS), ('after', CALLS)) for a in v]:
        if ours[name].bytes != original[name].bytes:
            yield f'{name}: ours put {ours[name].bytes.hex()} there, it was {original[name].bytes.hex()}'
    if original[f'call_{TAKEN:X}'].bytes == b'\xE8' + struct.pack('<i', 0x2A9A80 - TAKEN - 5):
        yield 'nobody took the place: nothing is tried'
    for name in original:
        if name.startswith(('blow_', 'day_', 'all_', 'city_')) and not ours[name].same(original[name]):
            yield f'{name}: {ours[name]} / the original {original[name]}'
    for name in SAID:
        if ours[name].fault or ours[name].eax != 100:
            yield f'{name}: {ours[name]}, must be 100'


def note(w, original, ours): return {'fights the same': sum(n.startswith(('blow_', 'day_', 'all_', 'city_')) for n in original)}
