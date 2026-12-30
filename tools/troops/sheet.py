"""여섯 방향 원화를 방향마다 잘라 바탕을 지우고, 윤곽 밖을 안쪽 색으로 넓힌다(무늬가 바탕색을 물지 않게).
  uv run --no-project --with numpy --with pillow --with scipy python -X utf8 tools/troops/sheet.py <원화> <나갈 폴더> <이름>"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage as nd

VIEWS = ('front', 'side', 'back', 'quarter', 'top', 'high')


def cut(path, star=(.93, .88), white=False, dark=False):
    """{방향: (RGB, 가림)}. 오른쪽 아래의 별표 자리는 비운다. white = 흰 말처럼 바탕과 비슷한 몸: 테두리 선 안쪽을 모두 몸으로 본다"""
    a = np.asarray(Image.open(path).convert('RGB')).astype(np.int32)
    h, w = a.shape[:2]
    bg = np.stack([nd.median_filter(np.median(a[:, :40], 1)[:, c], 41) for c in range(3)], -1)[:, None]
    d = np.abs(a - bg).max(2)
    m = d > 26
    sat = a.max(2) - a.min(2)
    m &= ~((sat < 10) & (a.min(2) > 205))                       # 옅은 회색 그림자
    if dark:                                                    # 털 사이로 비친 바탕도 지운다
        m &= ~((sat < 18) & (a.min(2) > 140))
    if white:
        m = nd.binary_fill_holes(nd.binary_closing(m, iterations=4))
    lab, n = nd.label(nd.binary_closing(m, iterations=2))
    size = nd.sum(m, lab, range(1, n + 1))
    box = nd.find_objects(lab)
    out = {}
    for i, v in enumerate(VIEWS):
        r, c = divmod(i, 3)
        keep = np.zeros_like(m)
        for k, b in enumerate(box):
            cy, cx = (b[0].start + b[0].stop) / 2, (b[1].start + b[1].stop) / 2
            if size[k] < 60 or (cx > star[0] * w and cy > star[1] * h and size[k] < 6000):
                continue
            if int(cy * 2 // h) == r and int(cx * 3 // w) == c:
                keep |= lab == k + 1
        keep = nd.binary_fill_holes(keep & (m | nd.binary_closing(m, iterations=2))) if v in ('top',) else keep & m
        ys, xs = np.where(keep)
        s = np.s_[max(ys.min() - 12, 0):ys.max() + 13, max(xs.min() - 12, 0):xs.max() + 13]
        k = keep[s]
        inner = nd.binary_erosion(k, iterations=2)
        idx = nd.distance_transform_edt(~inner, return_distances=False, return_indices=True)
        out[v] = (a[s].astype(np.uint8)[idx[0], idx[1]], k)
    return out


if __name__ == '__main__':
    src, dst, name = sys.argv[1:4]
    for v, (rgb, k) in cut(src, white='white' in sys.argv[4:], dark='dark' in sys.argv[4:]).items():
        Image.fromarray(np.dstack([rgb, k.astype(np.uint8) * 255])).save(Path(dst) / f'{name}_{v}.png')
        ys, xs = np.where(k)
        print(name, v, rgb.shape[1], rgb.shape[0], '몸', xs.max() - xs.min(), ys.max() - ys.min())
