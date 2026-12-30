# -*- coding: utf-8 -*-
"""원작 지형을 키운 옛 판에서 성 둘레의 땅 성격을 떠 둔다(imjin1226-43).  real_mood.py <옛 판 폴더: <id>.json = preset_plan.js의 결과> <작업 폴더>"""
import json, sys
from pathlib import Path
OLD, OUT = Path(sys.argv[1]), Path(sys.argv[2]); rows = json.loads((Path(__file__).parent / 'real_places.json').read_text(encoding='utf-8')); M = {}
for i, L in rows.items():
    if not (OLD / f'{i}.json').exists(): continue
    D = json.loads((OLD / f'{i}.json').read_text(encoding='utf-8')); T = D['T']; at = {p['n']: p['c'] for p in D['places']}; M[i] = {}
    for r in L:
        if r[1] != 16 or not r[2] or r[0] not in at: continue   # 원작에 있던 거점만
        x0, y0 = at[r[0]] % 220, at[r[0]] // 220; px, py = x0 * .866, y0 + (.5 if x0 % 2 == 0 else 0); G = []
        for b in range(-12, 13):
            row = []
            for a in range(-12, 13):
                x = round((px + a) / .866); y = round(py + b - (.5 if x % 2 == 0 else 0)); row.append(T[y * 220 + x] if 0 <= x < 220 and 0 <= y < 220 else 0)
            G.append(row)
        M[i][r[0]] = G
(OUT / 'mood.json').write_text(json.dumps(M, ensure_ascii=False, separators=(',', ':')), encoding='utf-8'); print({k: len(v) for k, v in M.items()})
