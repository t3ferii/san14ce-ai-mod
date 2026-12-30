# -*- coding: utf-8 -*-
"""포위점령 예외가 어디에 켜졌는지 그린다. 빨강 = 예외, 노랑 = 전장이 exit에 적은 예외, 초록·파랑 = 넘어갈 수 있는 땅·바다, 검정 = 영역 없음
  uv run --no-project --with pillow --with numpy python -X utf8 tools/map_mock/encircle_view.py <encircle_check.js의 그림용.json> <결과.png>"""
import json, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
J = json.load(open(sys.argv[1], encoding='utf-8')); A, T = np.array(J['A']), np.array(J['T']); c = 6
edge, opened = np.array(J['edge'] + [0], bool), np.array(J['open'] + [0], bool); sea = np.isin(T, (12, 13, 14, 21, 24))
rgb = np.where(sea[:, None], (90, 130, 190), (150, 190, 130)); rgb[edge[A]] = (200, 70, 60); rgb[opened[A]] = (235, 190, 60)
rgb = (rgb * np.where(sea, .75, 1)[:, None]).astype(np.uint8); rgb[A < 0] = (35, 35, 40)
im = Image.fromarray(rgb.reshape(220, 220, 3)).resize((220 * c, 220 * c), 0); d = ImageDraw.Draw(im); f = ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf', 15)
for n, p, k in zip(J['n'], J['c'], J['k']):
    if k in (16, 17): d.text((p % 220 * c, p // 220 * c), n, font=f, fill='white', stroke_width=2, stroke_fill='black', anchor='mm')
im.save(sys.argv[2])
