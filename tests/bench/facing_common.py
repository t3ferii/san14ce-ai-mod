"""진형 규칙 of the start menu (formrules1228): the whole test of facing.py once more, with the recommended sides told by the player for the scenarios of the original (editor.lab common)
and not by a scenario. The same troops, the same original code, so the same pairs and the same blows; 추행, 투석 and the ships are told nothing and fight as in the original."""
import importlib.util, os
S = importlib.util.spec_from_file_location('facing_for_common', os.path.join(os.path.dirname(__file__), 'facing.py'))
F = importlib.util.module_from_spec(S)
S.loader.exec_module(F)
WORLD, SWITCH, KINDS = F.WORLD, F.SWITCH, F.KINDS


def told(b, lines, name='edit'):
    """The lines a scenario would have, as the text of [form_rules]."""
    said = [x.split() for x in lines]
    assert all(x[0] == 'formface' for x in said)
    text = '\n' + ''.join(f'{f}.{part}={v};' for _, f, part, v in said) + '\n'
    at = b.world.spare(len(text) + 16)
    b.put(at, text.encode() + b'\0')
    b.service('editor.lab')
    b.call_ours(name, '*s+10', at, stays=True)


F.told = told
steps, judge = F.steps, F.judge


def note(w, original, ours): return F.STATE.get("note")      # nothing was judged when the runs already differ: say why instead of falling here
