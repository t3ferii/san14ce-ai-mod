"""격전지 확대 그림(map1225-25): 성 둘레의 땅, 지역 경계(검정), 다른 성의 땅과 맞닿은 경계(빨강), 거점 이름.
uv run --no-project --with pillow python -X utf8 tools/map_mock/field_view.py <plan.json> <결과.png> 성[:dx,dy] ...
넓게 볼 때는 성 대신 @x0,y0,x1,y1[:칸 크기]. 배치 규칙을 어겨 배치판이 나오지 않을 때도 그린다."""
import json, sys
from PIL import Image, ImageDraw, ImageFont

D, S, R = json.load(open(sys.argv[1], encoding='utf-8')), 220, 14
T, A, base, P = D['T'], D['A'], D['base'], D['places']
COLOUR = {1: (205, 200, 140), 2: (190, 140, 70), 3: (225, 215, 160), 4: (110, 165, 140), 5: (85, 135, 70), 6: (50, 105, 60), 7: (125, 90, 150), 8: (180, 155, 105), 9: (145, 115, 80), 10: (110, 85, 65), 11: (190, 120, 50),
          12: (150, 205, 225), 13: (100, 160, 210), 14: (55, 105, 165), 19: (50, 45, 45), 20: (120, 40, 40), 21: (40, 80, 150), 22: (25, 25, 30), 23: (25, 25, 30), 24: (30, 60, 130)}


def draw(x0, y0, x1, y1, K):
    small, big = (ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf', s) for s in ((13, 17) if K > 12 else (10, 14)))
    W, H = (x1 - x0 + 1) * K, (y1 - y0 + 1) * K
    im = Image.new('RGB', (W, H), (20, 20, 20))
    d = ImageDraw.Draw(im)
    at = lambda x, y: ((x - x0) * K, (y - y0) * K + (0 if x & 1 else K // 2))
    cells = [(x, y) for y in range(y0 - 1, y1 + 2) for x in range(x0, x1 + 1) if 0 <= x < S and 0 <= y < S]
    for x, y in cells:
        a, b = at(x, y)
        d.rectangle([a, b, a + K, b + K], fill=COLOUR.get(T[y * S + x], (205, 200, 140)))
    for x, y in cells:
        h, (a, b) = y * S + x, at(x, y)
        for u, w, line in ((x, y + 1, [a, b + K, a + K, b + K]), (x + 1, y + (0 if x & 1 else 1) - 1, [a + K, b, a + K, b + K // 2]), (x + 1, y + (0 if x & 1 else 1), [a + K, b + K // 2, a + K, b + K])):
            if u < S and 0 <= w < S and A[h] != A[w * S + u] and A[h] >= 0 and A[w * S + u] >= 0:
                far = base[A[h]] != base[A[w * S + u]]
                d.line(line, fill=(200, 0, 0) if far else (0, 0, 0), width=3 if K > 12 else 2 if far else 1)
    r = K * 3 // 8
    for p in P:
        x, y = p['c'] % S, p['c'] // S
        if x0 <= x <= x1 and y0 <= y <= y1:
            a, b = at(x, y)
            a, b = a + K // 2, b + K // 2
            fill = (240, 90, 60) if p['k'] == 16 else {17: (255, 120, 255), 18: (255, 220, 80)}.get(p['k'], (255, 255, 255))
            d.rectangle([a - r, b - r, a + r, b + r], fill=fill, outline=(0, 0, 0), width=2) if p['k'] == 16 else d.ellipse([a - r, b - r, a + r, b + r], fill=fill, outline=(0, 0, 0))
            d.text((a, b - r - 8), p['n'], font=big if p['k'] == 16 else small, fill=(255, 255, 255), anchor='mm', stroke_width=3 if K > 12 else 2, stroke_fill=(0, 0, 0))
    return im


views = sys.argv[3:]
if views[0][0] == '@':
    box, _, size = views[0][1:].partition(':')
    draw(*(int(v) for v in box.split(',')), int(size or 10)).save(sys.argv[2])
    sys.exit()
cols, W = min(3, len(views)), (2 * R + 1) * 18
sheet = Image.new('RGB', (cols * (W + 8), ((len(views) + cols - 1) // cols) * (W + 8)), (255, 255, 255))
for v, name in enumerate(views):
    name, _, move = name.partition(':')
    c = next((p['c'] for p in P if p['n'] == name), None)
    if c is None:
        raise SystemExit('없는 거점 ' + name)
    dx, dy = (int(x) for x in move.split(',')) if move else (0, 0)
    cx, cy = c % S + dx, c // S + dy
    sheet.paste(draw(cx - R, cy - R, cx + R, cy + R, 18), ((v % cols) * (W + 8), (v // cols) * (W + 8)))
sheet.save(sys.argv[2])
