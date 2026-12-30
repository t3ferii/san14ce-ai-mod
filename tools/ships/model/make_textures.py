"""공용 질감(이어 붙는 512 그림 + 법선 그림)을 새로 그린다. 원작 그림은 쓰지 않는다."""
import sys, numpy as np
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter
OUT = Path(sys.argv[1]); N = 512
rng = np.random.default_rng(1592)

def noise(fx, fy, seed):                      # 주기 잡음(가장자리가 이어짐)
    r = np.random.default_rng(seed).standard_normal((N, N))
    u, v = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N)
    f = np.exp(-(u / fx) ** 2 - (v / fy) ** 2)
    o = np.fft.ifft2(np.fft.fft2(r) * f).real
    return (o - o.mean()) / o.std()

def save(name, col, h=None, strength=2.0):
    Image.fromarray(np.clip(col, 0, 255).astype('uint8')).save(OUT / f'{name}.png')
    if h is not None:
        dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * strength; dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * strength
        n = np.dstack([-dx, dy, np.ones_like(h)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
        Image.fromarray(((n * .5 + .5) * 255).astype('uint8')).save(OUT / f'{name}_n.png')

def planks(base, boards=8, seed=1, var=.13, wear=.10, vertical=False, nails=True):
    y, x = np.mgrid[0:N, 0:N]; bh = N // boards
    b = y * boards // N; bh = N / boards; f = y - b * bh; e = np.minimum(f, bh - 1 - f)
    r = np.random.default_rng(seed); tone = 1 + r.uniform(-var, var, boards); joint = r.integers(0, N, boards)
    grain = noise(5, 90, seed + 1); blot = noise(5, 6, seed + 2); fine = noise(14, 200, seed + 3)
    seam = np.clip(1 - e / 3.2, 0, 1); d = np.abs((x - joint[b] + N // 2) % N - N // 2); jt = np.clip(1 - d / 2.5, 0, 1)
    k = tone[b] * (1 + .085 * grain + .05 * fine + wear * .55 * blot)
    k *= 1 - .62 * np.maximum(seam, jt * .9); k *= 1 + .16 * np.clip(1 - np.abs(e - 5) / 2.5, 0, 1)
    if nails:
        for i in range(boards):
            for s in (-14, 14):
                nx = (joint[i] + s) % N; ny = int(i * bh + bh / 2)
                m = ((x - nx) ** 2 + (y - ny) ** 2) < 9; k[m] *= .45
    c = np.array(base)[None, None] * k[..., None]
    g = (k.mean() - k)[..., None] * 18; c = c + g * np.array([-.2, .1, .5])
    h = -2.2 * np.maximum(seam, jt) + .12 * grain
    if vertical: c = c.transpose(1, 0, 2); h = h.T
    return c, h

def cloth(base, seed, folds=.08):
    w = noise(120, 120, seed) * .03 + noise(7, 2, seed + 1) * folds + noise(5, 5, seed + 2) * .05
    return np.array(base)[None, None] * (1 + w)[..., None], noise(7, 2, seed + 1) * .5

for n, a in {'wood_hull': ((104, 74, 50), 8, 11), 'wood_deck': ((156, 124, 86), 10, 21), 'wood_trim': ((78, 52, 36), 4, 31),
             'wood_black': ((52, 45, 42), 8, 41), 'paint_red': ((112, 48, 38), 4, 51), 'paint_green': ((62, 86, 74), 4, 61),
             'wood_pale': ((172, 142, 100), 8, 71)}.items():
    c, h = planks(a[0], a[1], a[2]); save(n, c, h)

# 기와: 세로 골 + 가로 단
def tiles(base, seed, cols=10, rows=8):
    y, x = np.mgrid[0:N, 0:N]; cw = N / cols; rh = N / rows
    u = (x % cw) / cw; v = (y % rh) / rh
    ridge = np.clip(np.sin(u * np.pi * 2) * .5 + .5, 0, 1) ** .8
    r = np.random.default_rng(seed); t = 1 + r.uniform(-.1, .1, (rows, cols + 1))
    k = (.55 + .6 * ridge) * t[(y // rh).astype(int) % rows, (x // cw).astype(int) % cols]
    k *= 1 - .45 * np.clip(1 - (1 - v) / .12, 0, 1); k *= 1 + .06 * noise(40, 40, seed) + .06 * noise(5, 5, seed + 1)
    return np.array(base)[None, None] * k[..., None], ridge * 7 + (1 - v) * -2
c, h = tiles((92, 97, 104), 81); save('roof_tile', c, h, 1.2)

# 거북 등판: 판자 위에 귀갑문
c, h = planks((88, 82, 60), 8, 91); y, x = np.mgrid[0:N, 0:N].astype(float)
nx, ny = 5, 6; W, R = N / nx, N / ny; best = np.full((N, N), 1e9); second = best.copy()
for j in range(-1, ny + 2):
    for i in range(-1, nx + 2):
        cx = (i + (j % 2) * .5) * W; cy = j * R
        d = np.hypot((x - cx) / W, (y - cy) / R * .866)
        m = d < best; second = np.where(m, best, np.minimum(second, d)); best = np.where(m, d, best)
edge = second - best; line = np.clip(1 - edge / .045, 0, 1); inner = np.clip(1 - np.abs(edge - .17) / .022, 0, 1)
k = 1 - .62 * line - .28 * inner + .22 * np.clip(.32 - best, 0, 1)
c = c * k[..., None] + np.array([18, 26, 10]) * (best < .2)[..., None] * .8; save('turtle', c, h * .5 - 3 * line)

m = 1 + .07 * noise(60, 60, 101) + .1 * noise(6, 6, 102); save('iron', np.array((66, 66, 70))[None, None] * m[..., None], noise(60, 60, 101) * .25)
m = 1 + .05 * noise(8, 8, 111) + .03 * noise(70, 70, 112); save('plaster', np.array((206, 198, 180))[None, None] * m[..., None], noise(70, 70, 112) * .1)
m = 1 + .08 * noise(20, 20, 121); save('gold', np.array((178, 134, 58))[None, None] * m[..., None], noise(20, 20, 121) * .2)
save('dark', np.ones((N, N, 3)) * np.array((20, 17, 15)) * (1 + .05 * noise(20, 20, 5))[..., None])

# 돛: 한선(황포 + 활죽), 일본(흰 천 + 세로 이음)
c, h = cloth((184, 150, 100), 131); y, x = np.mgrid[0:N, 0:N]
b = np.clip(1 - np.abs((y % 64) - 32) / 4, 0, 1); c = c * (1 - .55 * b[..., None]); save('sail_k', c, h + b * 3)
c, h = cloth((214, 206, 186), 141); s = np.clip(1 - np.abs((x % 64) - 32) / 2, 0, 1); c = c * (1 - .35 * s[..., None])
st = ((x // 64) % 8 == 2) | ((x // 64) % 8 == 5); st = st | False
c = np.where(st[..., None], c * np.array((.24, .25, .34)), c); save('sail_j', c, h)
# 진막(세로 줄) — 특정 가문 문장은 넣지 않음
c, h = cloth((212, 204, 186), 151); st = (x // 64) % 2 == 0; c = np.where(st[..., None], c * np.array((.42, .16, .17)), c)
c *= (1 - .45 * np.clip((40 - y) / 40, 0, 1))[..., None]; save('curtain_j', c, h)

def flag(name, base, border, text=None, tcol=(30, 24, 20), size=330):
    c, h = cloth(base, 160 + len(name)); im = Image.fromarray(np.clip(c, 0, 255).astype('uint8')); d = ImageDraw.Draw(im)
    if border: d.rectangle([0, 0, N - 1, N - 1], outline=border, width=36)
    if text:
        f = ImageFont.truetype(r'C:\Windows\Fonts\batang.ttc', size); bb = d.textbbox((0, 0), text, font=f)
        d.text(((N - bb[2] - bb[0]) / 2, (N - bb[3] - bb[1]) / 2), text, font=f, fill=tcol, stroke_width=9, stroke_fill=tcol)
    im.filter(ImageFilter.GaussianBlur(.8)).save(OUT / f'{name}.png')
flag('flag_su', (196, 156, 66), (120, 44, 34), '帥'); flag('flag_red', (148, 46, 36), (196, 156, 66)); flag('flag_blue', (52, 78, 104), (196, 156, 66))
c, h = cloth((212, 206, 190), 171); c[60:200, 120:392] = c[60:200, 120:392] * np.array((.2, .2, .24)); c[430:, :] *= np.array((.42, .16, .17)); save('nobori', c)

# 방패판: 한 칸 = 그림 한 장
def framed(c, frame, fw=26):
    m = np.zeros((N, N), bool); m[:fw] = m[-fw:] = True; m[:, :fw // 2] = m[:, -fw // 2:] = True
    g = 1 + .06 * noise(5, 80, 7); c = np.where(m[..., None], np.array(frame)[None, None] * g[..., None], c)
    c[fw:fw + 10] *= .6; return c
def hole(c, x0, y0, x1, y1, rim=(60, 42, 30)):
    c[y0 - 14:y1 + 14, x0 - 14:x1 + 14] = np.array(rim); c[y0:y1, x0:x1] = (16, 13, 12)
c, h = planks((132, 98, 64), 8, 181, vertical=True); c = framed(c, (112, 46, 36)); hole(c, 176, 170, 336, 330); save('panel_k', c, h)
c, h = planks((140, 104, 68), 8, 191, vertical=True); c = framed(c, (62, 98, 82)); save('panel_k_plain', c, h)
c, h = planks((66, 56, 50), 10, 201, vertical=True); c = framed(c, (40, 33, 30), 20); hole(c, 96, 150, 150, 300, (92, 76, 60))
yy, xx = np.mgrid[0:N, 0:N]; tri = (yy > 170) & (yy < 290) & (np.abs(xx - 380) < (yy - 170) * .5); tr2 = (yy > 146) & (yy < 304) & (np.abs(xx - 380) < (yy - 140) * .5 + 6)
c[tr2] = (92, 76, 60); c[tri] = (16, 13, 12); save('panel_j', c, h)
c, h = planks((158, 126, 86), 10, 211, vertical=True); c = framed(c, (70, 52, 38), 20); hole(c, 214, 170, 298, 300, (84, 62, 44)); save('panel_j_pale', c, h)
# 성루 벽: 아래 검은 판자, 위 흰 회벽과 창
m = 1 + .05 * noise(8, 8, 221); c = np.array((208, 200, 184))[None, None] * m[..., None]; p, h = planks((50, 43, 40), 10, 222, vertical=True); c[290:] = p[290:]
c[278:296] = (36, 30, 28); c[:22] = (52, 42, 36); c[:, :12] = c[:, -12:] = (52, 42, 36); c[90:230, 170:342] = (52, 42, 36)
for i in range(5): c[102:218, 184 + i * 30:184 + i * 30 + 16] = (20, 17, 16)
save('wall_tower', c)
# 세키부네(2026-12-27): 붉은 옻칠 방패판, 남색 진막, 큰 세 소용돌이 문장의 돛, 붉은 노보리. 특정 가문의 문장이 아닌 흔한 무늬만 쓴다
def tomoe(c, cx, cy, R, col):
    S = 4; im = Image.new('L', (N * S, N * S)); d = ImageDraw.Draw(im); dot = lambda x, y, r, f: d.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=f)
    dot(cx, cy, R, 255); dot(cx, cy, R * .86, 0)
    for k in range(3):
        for i in range(60):
            q = i / 59; a = 2 * np.pi * k / 3 + q * 2.5; r = R * (.36 + .36 * min(1, q * 1.5)); dot(cx + r * np.cos(a), cy + r * np.sin(a), R * .235 * (1 - q) ** .8 + 1, 255)
    m = np.asarray(im.resize((N, N), Image.LANCZOS))[..., None] / 255.; return c * (1 - m) + np.array(col) * m
RED, NAVY = (158, 42, 30), (34, 44, 82)
c, h = planks(RED, 10, 231, var=.08, wear=.05, vertical=True); c = framed(c, (34, 29, 28), 34); hole(c, 214, 180, 298, 310, (178, 134, 58)); save('panel_seki', c, h)
c, h = planks(RED, 4, 241, var=.06, wear=.05); save('lacquer_red', c, h)
c, h = cloth((224, 218, 202), 251); x = np.mgrid[0:N, 0:N][1]; c = np.where(((x < 84) | (x >= N - 84))[..., None], np.array(NAVY) * (c / 214), c); save('sail_seki', tomoe(c, 256, 230, 150, NAVY), h)
c, h = cloth((220, 214, 198), 261); st = (x // 128) % 2 == 0; c = np.where(st[..., None], np.array(NAVY) * (c / 214), c); save('curtain_seki', c, h)
c, h = cloth((172, 40, 30), 271); c[:70] = np.array((222, 216, 200)); c[400:] = np.array((222, 216, 200)); save('nobori_seki', tomoe(c, 256, 235, 120, (226, 220, 204)))
print(len(list(OUT.glob('*.png'))))
ims = sorted(p for p in OUT.glob('*.png') if not p.stem.endswith('_n')); S = 170
sh = Image.new('RGB', (S * 7, (S + 16) * ((len(ims) + 6) // 7)))
for i, p in enumerate(ims):
    sh.paste(Image.open(p).resize((S, S)), (i % 7 * S, i // 7 * (S + 16))); ImageDraw.Draw(sh).text((i % 7 * S + 3, i // 7 * (S + 16) + S + 2), p.stem)
sh.save(sys.argv[2])
