"""배율맵 배치 그림(preset.py가 부른다): 땅, 영역 경계(빨강 = 다른 성의 영역), 성·마을·나루 이름."""
import json, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont

D = json.load(open(sys.argv[1], encoding='utf-8'))
K, S = 9, 220
T, A, base = D['T'], D['A'], D['base']
COLOUR = {1: (196, 190, 130), 2: (150, 110, 60), 3: (180, 186, 120), 4: (120, 150, 110), 5: (95, 140, 80), 6: (210, 190, 140), 7: (190, 170, 120), 8: (170, 150, 100),
          9: (145, 120, 85), 10: (120, 98, 75), 11: (150, 110, 60), 12: (130, 180, 210), 13: (110, 160, 200), 14: (70, 115, 165), 21: (60, 90, 140), 24: (50, 90, 150)}
img = Image.new('RGB', (S * K, S * K + K))
d = ImageDraw.Draw(img)
fonts = {s: ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf', s) for s in (11, 19)}


def at(h):
    x, y = h % S, h // S
    return x * K, y * K + (0 if x & 1 else K // 2)


for h in range(S * S):
    x, y = at(h)
    d.rectangle([x, y, x + K, y + K], fill=COLOUR.get(T[h], (75, 65, 60) if T[h] >= 19 else (190, 185, 130)))
for h in range(S * S):
    if A[h] < 0:
        continue
    x, y = at(h)
    for right, q in ((True, h + 1 if h % S < S - 1 else -1), (False, h + S)):
        if 0 <= q < S * S and A[q] >= 0 and A[q] != A[h]:
            far = base[A[h]] != base[A[q]]
            d.line([x + K, y, x + K, y + K] if right else [x, y + K, x + K, y + K], fill=(150, 20, 20) if far else (70, 60, 40), width=2 if far else 1)
for p in D['places']:
    x, y = at(p['c'])
    x, y = x + K // 2, y + K // 2
    if p['k'] == 16:
        d.rectangle([x - 9, y - 9, x + 9, y + 9], fill=(lambda f: D['side'].get(f, '#e08a2e' if f else '#f0f0f0'))(D['own'].get(p['n'], p['f'])), outline=(0, 0, 0), width=2)
        d.text((x, y - 20), p['n'], font=fonts[19], fill=(255, 255, 255), anchor='mm', stroke_width=3, stroke_fill=(0, 0, 0))
    else:
        d.ellipse([x - 4, y - 4, x + 4, y + 4], fill={18: (255, 220, 80), 17: (255, 120, 255)}.get(p['k'], (255, 255, 255)), outline=(0, 0, 0))
        d.text((x, y + 11), p['n'], font=fonts[11], fill=(200, 200, 200) if p['dir'] else (255, 255, 255), anchor='mm', stroke_width=2, stroke_fill=(0, 0, 0))
img.save(sys.argv[2])
