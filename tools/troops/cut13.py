"""삼국 지역 원화 13종을 방향마다 자른다(별표가 있는 오른쪽 아래 그림은 쓰지 않는다): cut13.py [번호...]"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

from carve import ROOT
from sheet import cut

NAME = {1: 'daegeuk', 2: 'hamjin', 3: 'gangjok', 4: 'wonyung', 5: 'baegi', 6: 'mudang', 7: 'haebeon', 8: 'deunggap', 9: 'maengsu', 10: 'hwanggeon', 11: 'byeokryeok', 12: 'mogu', 13: 'ohwan'}
WHITE = (5, 9, 13)                                                           # 흰 깃털
WIDE = 1700                                                             # 원화를 이 폭으로 줄여서 자른다(한 사람 키 약 480픽셀)
for n in map(int, sys.argv[1:] or NAME):
    src = next((ROOT / '원화_삼국지역').glob(f'{n:02d}_*'))
    im = Image.open(src).convert('RGB'); w, h = im.size
    tmp = ROOT / '자름' / f'_{NAME[n]}.png'; im.resize((WIDE, h * WIDE // w), Image.LANCZOS).save(tmp)
    for v, (rgb, k) in cut(tmp, white=n in WHITE).items():
        if v in ('quarter', 'high'): continue
        Image.fromarray(np.dstack([rgb, k.astype(np.uint8) * 255])).save(ROOT / '자름' / f'{NAME[n]}_{v}.png')
        print(NAME[n], v, k.shape[::-1], end=' | ')
    tmp.unlink(); print(w, h)
