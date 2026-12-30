"""시나리오의 `around` 줄로 둘레 그림의 밑그림(그림 모델에 넣을 매끈한 배치도)을 만든다(map1223-83). preset.py가 부른다.
  uv run --no-project --with pillow --with numpy --with scipy python -X utf8 tools/map_mock/backdrop_sheet.py <시나리오.s14scn> <결과.png>"""
import re, sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter as blur, label

W, H = 2048, 1536
line = next(l for l in open(sys.argv[1], encoding='utf-8') if l.startswith('around ')).split()
wide, high = int(line[1]), int(line[2])
g = np.concatenate([np.full(int(n or 1), ord(c) - 97, np.uint8) for c, n in re.findall(r'([a-p])(\d*)', line[3])]).reshape(high, wide)
up = lambda a: np.asarray(Image.fromarray(a.astype(np.float32)).resize((W, H), Image.BICUBIC))
sea = up(blur((g == 1).astype(np.float32), .8)) > .5
t, n = label(sea)
sea &= np.bincount(t.ravel())[t] >= 3000             # 끊어진 물줄기와 작은 못은 얼룩으로 그려진다
hill = np.clip(up(blur(np.where(g > 1, g - 2., 0) / 13, 1.3)) * 1.5, 0, 1)[..., None]
land = np.array([188, 158, 104.]) * (1 - hill) + np.array([112, 82, 50.]) * hill
dry = (~sea).astype(np.float32)
flat = np.stack([blur(land[..., i] * dry, 22) / np.maximum(blur(dry, 22), 1e-3) for i in range(3)], -1)
flat = flat.mean((0, 1)) * .35 + flat * .65
s = blur(sea.astype(np.float32), .8)[..., None]
Image.fromarray(np.clip(flat * (1 - s) + np.array([38, 44, 60.]) * s, 0, 255).astype(np.uint8)).save(sys.argv[2])
