"""시작 전 화면의 둘레 그림을 시나리오 파일에 담는다(map1223-79, 82).
그림(4:3, 밑그림과 같은 자리)의 큰 밝기와 색을 원작 배경에 맞추고, 네모 지도와 만나는 자리는 산·물·노이즈를 따라 고르지 않게 덮는다. 성 표식 둘레는 연다.
  uv run --no-project --with pillow --with numpy --with scipy python -X utf8 tools/map_mock/backdrop_picture.py <시나리오.s14scn> <그림> <원작 배경.png> [미리보기.png]
결과는 `picture <JPEG base64> <PNG base64>` 한 줄이다. 원작 배경 그림과 만든 시나리오는 저장소에 넣지 않는다."""
import base64, io, sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

W, H = 2000, 1500                                   # native_start_backdrop.inl: 4000x3000의 절반
MASK = (1000, 750)
LEFT, TOP, RIGHT, BOTTOM = 817, 481, 1244.5, 981    # MapLeft … MapBottom의 절반
OPEN = 748, 464, 1256, 981                          # 원작 그림이 뚫어 둔 자리(OpenLeft …의 절반): 가장자리 성의 깃발은 칸 밖까지 나온다
SEEN = 0.872                                        # 이 그림 한 점이 화면에서 차지하는 점(사진으로 잼)
smooth = lambda v: np.clip(v, 0, 1) ** 2 * (3 - 2 * np.clip(v, 0, 1))
blur = lambda a, r: gaussian_filter(a, (r, r, 0) if a.ndim == 3 else r)


def cities(lines):
    centre, found = {}, set()
    for line in lines:
        p = line.split(' ')
        if p[0] == 'areamove':
            centre[int(p[1])] = int(p[2])
        elif p[0] == 'basefound':
            found.add(int(p[3]) & 0xFFFF)
    lost = found - centre.keys()
    if lost:
        raise SystemExit(f'중심을 모르는 성의 지역: {sorted(lost)}')
    out = []
    for a in found:
        x, z = centre[a] % 220, centre[a] // 220
        z -= (x & 1) / 2
        # 깃발 가운데는 성 자리보다 위에 있다(비스듬한 화면: 왼쪽 위일수록 멀다, local713 사진으로 잼)
        out.append((LEFT + x * (RIGHT - LEFT) / 219 - 9 * (1 - x / 219) / SEEN, TOP + z * (BOTTOM - TOP) / 219 - (19 - 8 * z / 219) / SEEN))
    return out


def bake(picture, shipped, flags):
    pic = np.asarray(picture.convert('RGB').resize((W, H), Image.LANCZOS), np.float32)
    ship = np.asarray(shipped.convert('RGB').resize((W, H), Image.LANCZOS), np.float32)
    c = pic * (blur(ship, 90) / np.maximum(blur(pic, 90), 4)) ** .75 * 1.12
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    d = np.minimum(np.minimum(x - LEFT, RIGHT - x), np.minimum(y - TOP, BOTTOM - y)) * SEEN
    o = np.minimum(np.minimum(x - OPEN[0], OPEN[2] - x), np.minimum(y - OPEN[1], OPEN[3] - y)) * SEEN
    m = np.full_like(d, 1e9)
    for fx, fy in flags:
        m = np.minimum(m, np.hypot(x - fx, y - fy) * SEEN)
    rng = np.random.default_rng(11)
    noise = sum(np.asarray(Image.fromarray(rng.normal(size=(int(H / s) + 2, int(W / s) + 2)).astype(np.float32)).resize((W, H), Image.BICUBIC)) * k
                for s, k in ((53, 1), (23, .6), (10, .4), (5, .25)))
    grey = c.mean(2)
    dark = np.clip((blur(grey, 7) - grey) / 14, -1, 1)             # 산줄기와 물가가 안으로 더 들어온다
    reach = np.clip(11 + noise * 7 + dark * 9, 2, 34)
    keep = smooth((17 - m) / 9)
    clear = np.maximum(smooth((d - reach) / 11), keep * smooth(o / 4))
    inner = smooth((d - reach) / 14)
    shade = np.where(d < reach, 1 - .38 * np.exp(-((d - reach) / 13) ** 2), .62 - .3 * inner)
    veil = .24 * (1 - smooth((d - reach) / 30)) * (1 - keep)       # 이음매 안쪽에 옅은 그늘
    alpha = np.maximum(1 - clear, np.where(d > 0, veil, 0))
    return np.clip(c * shade[..., None], 0, 255).astype(np.uint8), np.clip(alpha * 255 + .5, 0, 255).astype(np.uint8)


def main():
    scenario, picture, shipped = sys.argv[1:4]
    text = open(scenario, encoding='utf-8', newline='').read()
    lines = text.split('\n')
    colour, alpha = bake(Image.open(picture), Image.open(shipped), cities([l.rstrip('\r') for l in lines]))
    j, p = io.BytesIO(), io.BytesIO()
    Image.fromarray(colour).save(j, 'JPEG', quality=88, subsampling=0)
    Image.fromarray(alpha).resize(MASK, Image.BOX).save(p, 'PNG', optimize=True)
    lines = [l for l in lines if not l.startswith('picture ')]
    at = next(i for i, l in enumerate(lines) if l.startswith('base ')) + 1
    lines.insert(at, 'picture ' + base64.b64encode(j.getvalue()).decode() + ' ' + base64.b64encode(p.getvalue()).decode())
    open(scenario, 'w', encoding='utf-8', newline='').write('\n'.join(lines))
    print(f'JPEG {len(j.getvalue())} PNG {len(p.getvalue())} 바이트')
    if len(sys.argv) > 4:
        Image.merge('RGBA', (*Image.fromarray(colour).split(), Image.fromarray(alpha))).save(sys.argv[4])


if __name__ == '__main__':
    main()
