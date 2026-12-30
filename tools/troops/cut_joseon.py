"""조선 기마 세 장(2026-12-28)을 방향마다 자른다. 이 원화의 위 그림은 말 머리가 위쪽이라 왼쪽으로 눕힌다(깎는 틀은 왼쪽이 앞이다)."""
import numpy as np
from PIL import Image
from scipy import ndimage as nd

from carve import ROOT
from sheet import cut

# 몸 사이에 갇힌 흰 바탕: (위, 아래, 왼쪽, 오른쪽, 밝기 문턱). 그 안의 밝은 회백색을 가까운 몸 색으로 메운다
GAP = {('janggun', 'front'): ((225, 302, 168, 228, 170), (362, 396, 30, 74, 170), (362, 396, 188, 230, 170), (128, 170, 84, 100, 170), (128, 170, 168, 200, 170)), ('janggun', 'side'): ((236, 264, 194, 224, 190), (236, 268, 298, 314, 190), (84, 118, 284, 300, 170), (150, 164, 294, 304, 170)),
       ('hongui', 'front'): ((196, 274, 222, 284, 170), (328, 368, 84, 132, 170), (328, 368, 232, 286, 170), (60, 102, 156, 172, 170), (60, 102, 196, 210, 170)), ('hongui', 'side'): ((196, 216, 204, 252, 190), (148, 156, 246, 254, 170)),
       ('gungsu', 'front'): ((385, 458, 60, 160, 90),), ('gungsu', 'back'): ((370, 458, 135, 235, 90),), ('gungsu', 'side'): ((250, 458, 418, 470, 120), (376, 392, 190, 245, 110))}


def heal(rgb, rects):
    a = rgb.astype(int); bad = np.zeros(a.shape[:2], bool)
    for y0, y1, x0, x1, low in rects:
        q = a[y0:y1, x0:x1]; bad[y0:y1, x0:x1] |= (q.min(2) > low) & (np.ptp(q, 2) < 26)
    bad = nd.binary_dilation(bad, iterations=2)
    i = nd.distance_transform_edt(bad, return_distances=False, return_indices=True)
    return rgb[i[0], i[1]]


for name, src, white in (('janggun', '조선장군', True), ('hongui', '홍의장군', True), ('gungsu', '조선기마궁수', False)):
    for v, (rgb, k) in cut(ROOT / '그림' / f'원화3_{src}_받은그대로.webp', white=white).items():
        rgb = heal(rgb, GAP.get((name, v), ()))
        im = Image.fromarray(np.dstack([rgb, k.astype(np.uint8) * 255]))
        if v == 'top':
            im = im.transpose(Image.ROTATE_90)
        if v not in ('quarter', 'high'):
            im.save(ROOT / '자름' / f'{name}_{v}.png'); print(name, v, im.size, end=' | ')
print()
