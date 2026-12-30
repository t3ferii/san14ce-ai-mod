"""육지 부대의 질감(512, 이어 붙음)을 새로 그린다. 원작 그림은 쓰지 않는다. 나무·쇠·금 질감은 배의 make_textures.py가 만든 것을 함께 쓴다.
  uv run --no-project --with numpy --with pillow python -X utf8 tools/troops/model/textures.py <질감 폴더>"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
OUT = Path(sys.argv[1]); N = 512
Y, X = np.mgrid[0:N, 0:N].astype(float)

def noise(fx, fy, seed):
    r = np.random.default_rng(seed).standard_normal((N, N)); u, v = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N)
    o = np.fft.ifft2(np.fft.fft2(r) * np.exp(-(u / fx) ** 2 - (v / fy) ** 2)).real; return (o - o.mean()) / o.std()
def save(name, c, h=None, k=2.0):
    Image.fromarray(np.clip(c, 0, 255).astype('uint8')).save(OUT / f'{name}.png')
    if h is not None:
        n = np.dstack([-(np.roll(h, -1, 1) - np.roll(h, 1, 1)) * k, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * k, np.ones_like(h)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
        Image.fromarray(((n * .5 + .5) * 255).astype('uint8')).save(OUT / f'{name}_n.png')
flat = lambda c: np.ones((N, N, 3)) * np.array(c, float)

def lamellar(name, plate, lace, seed, cols=8, rows=6, shine=.35):
    """찰갑: 아래가 둥근 미늘을 줄마다 겹치고, 줄 사이에 엮은 끈이 보인다"""
    w, h = N / cols, N / rows; r = np.floor(Y / h).astype(int); x = X + (r % 2) * w / 2; c = np.floor(x / w).astype(int) % cols
    u, v = (x % w) / w - .5, (Y % h) / h
    tone = 1 + np.random.default_rng(seed).uniform(-.11, .11, (rows, cols))[r % rows, c]
    low = .74 + .16 * np.sqrt(np.clip(1 - (u / .5) ** 2, 0, 1)); inside = v < low
    k = tone * (.72 + shine * (1 - v) + .22 * np.exp(-((u + .14) / .13) ** 2)); k *= np.where(np.abs(u) > .455, .5, 1); k *= 1 + .05 * noise(30, 30, seed)
    c1 = np.where(inside[..., None], np.array(plate) * k[..., None], np.array(lace) * (.62 + .3 * (np.floor(X / 9) % 2))[..., None])
    knot = (v > .10) & (v < .24) & (np.abs(np.abs(u) - .2) < .05); c1[knot] = np.array(lace) * .95
    save(name, c1, np.where(inside, 5 - 5 * u * u * 4 - 3 * v, 0.), .9)
lamellar('lam_iron', (112, 118, 128), (150, 36, 28), 11)          # 고구려: 쇠 미늘과 붉은 끈
lamellar('lam_gold', (226, 172, 62), (58, 30, 22), 21)            # 백제: 황칠
lamellar('lam_black', (50, 46, 50), (206, 158, 66), 31)           # 백제 말갑옷: 검은 옻칠과 금빛 끈
lamellar('lam_silla', (150, 146, 132), (36, 116, 104), 41)        # 신라: 밝은 쇠와 청록 끈

def hide(name, base, seed, streak=.06):
    k = 1 + streak * noise(8, 60, seed) + .07 * noise(5, 4, seed + 1); save(name, flat(base) * k[..., None], noise(8, 60, seed) * .3)
hide('horse_brown', (112, 68, 42), 51); hide('horse_black', (54, 46, 44), 53); hide('horse_white', (198, 188, 172), 55); hide('mane', (34, 28, 27), 57, .16)
save('skin', flat((198, 146, 108)) * (1 + .03 * noise(10, 10, 61))[..., None])
save('skin_dark', flat((140, 90, 60)) * (1 + .04 * noise(10, 10, 63))[..., None])
k = 1 + .10 * noise(7, 40, 71) + .08 * noise(50, 9, 72) + .06 * noise(5, 5, 73); save('elephant', flat((124, 116, 112)) * k[..., None], noise(9, 50, 71) + .7 * noise(50, 9, 72))
save('ivory', flat((232, 222, 194)) * (1 + .03 * noise(4, 30, 75))[..., None])

save('silver', flat((196, 200, 206)) * (1 + .05 * noise(30, 30, 77))[..., None], noise(30, 30, 77) * .2)
def cloth(base, seed): return flat(base) * (1 + .05 * noise(7, 2, seed) + .03 * noise(120, 120, seed + 1))[..., None]
for n, c, s in (('cloth_red', (170, 34, 26), 81), ('cloth_teal', (24, 116, 108), 83), ('cloth_blue', (40, 62, 126), 85), ('cloth_white', (218, 210, 194), 87), ('cloth_brown', (116, 78, 48), 89), ('plume_red', (196, 32, 24), 91), ('plume_white', (232, 226, 212), 93), ('plume_green', (40, 134, 66), 95)):
    save(n, cloth(c, s), noise(7, 2, s) * .4)
def bordered(name, base, edge, line, seed, motif=None):
    c = cloth(base, seed); e = np.minimum(np.minimum(X, N - 1 - X), N - 1 - Y); c[e < 64] = np.array(edge) * (c[e < 64] / np.array(base)); c[(e >= 64) & (e < 82)] = line
    if motif: motif(c)
    save(name, c, noise(7, 2, seed) * .4)
def zig(c):      # 남만: 톱니 무늬
    m = (np.abs(Y - 230) < 74) & (np.abs((X % 96) - 48) < (Y - 156) * .33); c[m] = (232, 196, 86); m = (np.abs(Y - 390) < 16); c[m] = (24, 104, 92)
bordered('drape_nan', (164, 36, 26), (24, 104, 92), (232, 182, 70), 101, zig)
# 호랑이 가죽
t = np.sin(X / 22 + 2.2 * np.sin(Y / 60) + 1.5 * noise(5, 5, 111)); c = flat((214, 142, 62)) * (1 + .05 * noise(20, 20, 112))[..., None]; c[t > .62] = (36, 26, 22); save('tiger', c)
# 짚 지붕
k = 1 + .17 * noise(90, 4, 121) + .1 * noise(150, 10, 122); k *= 1 - .4 * np.clip(1 - (Y % 102) / 14, 0, 1); save('thatch', flat((176, 142, 82)) * k[..., None], noise(90, 4, 121))

def flag(name, base, border, text, col, size=340):
    im = Image.fromarray(np.clip(cloth(base, 130 + len(name)), 0, 255).astype('uint8')); d = ImageDraw.Draw(im); d.rectangle([0, 0, N - 1, N - 1], outline=border, width=44)
    f = ImageFont.truetype(r'C:\Windows\Fonts\batang.ttc', size); b = d.textbbox((0, 0), text, font=f); d.text(((N - b[2] - b[0]) / 2, (N - b[3] - b[1]) / 2), text, font=f, fill=col, stroke_width=10, stroke_fill=col)
    im.filter(ImageFilter.GaussianBlur(.8)).save(OUT / f'{name}.png')
flag('flag_gogu', (172, 32, 24), (30, 26, 26), '高', (240, 206, 110)); flag('flag_baek', (34, 48, 104), (226, 172, 62), '百', (240, 206, 110))
flag('flag_silla', (20, 112, 102), (226, 172, 62), '新', (244, 232, 200)); flag('flag_nan', (228, 170, 60), (150, 34, 24), '蠻', (96, 24, 18))
print(len(list(OUT.glob('*.png'))))
