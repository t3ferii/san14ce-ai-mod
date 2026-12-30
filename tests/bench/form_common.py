"""진형 규칙 of the start menu (formrules1228): the whole test of form_matchup.py once more, with the pairs told by the player for the scenarios of the original (editor.lab common) and
no formation of the player's own. What is shown beforehand (9162F0) is what comes; the next game, which is told nothing, fights as the original."""
import importlib.util, os
S = importlib.util.spec_from_file_location('matchup_for_common', os.path.join(os.path.dirname(__file__), 'form_matchup.py'))
F = importlib.util.module_from_spec(S)
S.loader.exec_module(F)
WORLD, SWITCH, KINDS = F.WORLD, F.SWITCH, F.KINDS
F.OWN = 1


class Told:
    """The bench, with the edits of a scenario said as the text of [form_rules]."""
    def __init__(self, b): self.b = b
    def __getattr__(self, name): return getattr(self.b, name)

    def put(self, at, data):
        if data.startswith(b'san14-scenario-edit') and b'formmatch' in data:
            said = [x.split() for x in data.rstrip(b'\0').decode().splitlines() if x.startswith('formmatch')]
            data = ('\n\n' + ''.join(f'{a}.{int(d) & 255}.{int(d) >> 8}={v};' for _, a, d, v in said) + '\n').encode() + b'\0'
        self.b.put(at, data)

    def call_ours(self, name, where, *a, **k): self.b.call_ours(name, '*s+10' if name == 'edit' else where, *a, **k)


def steps(b): F.steps(Told(b))


judge = F.judge
if hasattr(F, 'note'):
    note = F.note
