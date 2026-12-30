"""진형 방향 전투, the walk in front of cities and gates (formrules1228-19): the second half of facing_walk.py, on its own so that the two run side by side."""
import importlib.util, os
s = importlib.util.spec_from_file_location('walk_base', os.path.join(os.path.dirname(__file__), 'facing_walk.py'))
W = importlib.util.module_from_spec(s)
s.loader.exec_module(W)
W.PART[0] = 'walls'
WORLD, SWITCH, KINDS, BASE = W.WORLD, W.SWITCH, W.KINDS, W.BASE
steps, judge, note = W.steps, W.judge, W.note
