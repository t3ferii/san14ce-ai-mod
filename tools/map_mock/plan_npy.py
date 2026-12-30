# -*- coding: utf-8 -*-
"""preset_plan.js의 결과를 땅 검사·그림 도구가 읽는 폴더(T.npy·A.npy·places.json)로 바꾼다. 새로 만든 땅의 전장(algo.js의 made)에 쓴다
  uv run --no-project --with numpy python -X utf8 tools/map_mock/plan_npy.py <plan.json> <결과 폴더>"""
import json, sys
from pathlib import Path
import numpy as np
J = json.load(open(sys.argv[1], encoding='utf-8')); O = Path(sys.argv[2]); O.mkdir(parents=True, exist_ok=True)
np.save(O / 'T.npy', np.array(J['T'], np.uint8).reshape(220, 220)); np.save(O / 'A.npy', np.array(J['A'], np.int32).reshape(220, 220))
json.dump([dict(n=p['n'], x=p['c'] % 220, y=p['c'] // 220, k=p['k'], f=p['f']) for p in J['places']], open(O / 'places.json', 'w', encoding='utf-8'), ensure_ascii=False)
