"""만든 전장 파일의 땅을 원작의 자로 잰다(mapfix1230). 배치 그림과 shape_check.js는 지형 번호만 본다. 여기서는 게임이 그릴 높이와 바닥을 본다.

  uv run --no-project --with pillow --with numpy python -X utf8 tools/map_mock/ground_check.py <전장 id> […] [--draw 거점,산길,큰길 그림.png]

읽는 것: preset.py가 만든 build/development/presets/<id>/<id>_done.s14scn의 terraincell·terrainpaint 줄(편집기가 읽는 그 줄)과 <id>.sheet의 지형.
사용자 2026-12-30 「산길인데 직관적이지가 안잖아」, 「성은 들어서면 평평하게 기능 써야되는거아니야? 지형에 파묻히면 대충만든티가 나잖아」. 하나라도 어기면 끝값 1.
--draw = 높이로 음영을 넣은 그림. battle_ground.exe로 땅을 다시 그려서(원본 파일은 건드리지 않는다) 거점마다 한 장씩 붙인다."""
import base64, json, shutil, subprocess, sys, tempfile
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
REPO, DEV = HERE.parents[1], Path('C:/SAN14Dev')
S = 220
N = S * S
WATER, HILL, ROAD = {12, 13, 14, 18, 21, 24}, {8, 9, 10, 19}, {2, 11}
# 원작에서 잰 값(가운데 / 열에 아홉 / 최대): 성 안 0/0/56, 둘째 고리 4/56/98, 셋째 고리 66/134/585, 이어진 산길 17, 산길 옆 산 70/452, 절벽은 옆의 걷는 칸보다 -109/-17
LAW = dict(inside=60, yard=100, third=(200, 600), step=30, beside=250, cliff=60, gate=20)


def near(h):
    r, c = divmod(h, S)
    d = -1 if c % 2 else 0
    return [y * S + x for x, y in ((c, r - 1), (c, r + 1), (c - 1, r + d), (c - 1, r + d + 1), (c + 1, r + d), (c + 1, r + d + 1)) if 0 <= x < S and 0 <= y < S]


NEAR = [near(h) for h in range(N)]


def unpack(line):
    text = line.split(' ')[3].strip()
    last, out, v, s, k = [0, 0, 0], [], 0, 0, 0
    for x in base64.b64decode(text + '=' * (-len(text) % 4)):
        v |= (x & 127) << s
        if x & 128:
            s += 7
            continue
        last[k] = (last[k] + ((v >> 1) ^ -(v & 1))) & 0xFFFFFFFF
        v = s = 0
        k += 1
        if k == 3:
            k = 0
            out.append(tuple(last))
    return out


def read(path, sheet):
    """칸마다 지형 번호, 가운데 높이, 바닥 무늬. 성·관문·마을의 자리는 파일의 terrain 줄에 없으니 지형은 만들 때의 칸 표(.sheet)에서 읽는다"""
    raw, z, soil = sheet.read_bytes(), [None] * N, {}
    for line in path.read_text(encoding='utf-8').splitlines():
        w = line.split(' ')
        if line.startswith(('pack terraincell ', 'pack terrainpaint ')):
            for a, b, c in unpack(line):
                if w[1] == 'terraincell':
                    z[a] = (c >> 16) & 0x1FFF
                else:
                    soil[a] = c
        elif w[0] == 'terrainpaint':
            soil[int(w[1])] = int(w[-1])
        elif w[0] == 'terraincell':
            z[int(w[1])] = (int(w[-1]) >> 16) & 0x1FFF
    return [raw[h * 9] for h in range(N)], z, soil


def ring(h, far):
    got, last, out = {h}, [h], []
    for _ in range(far):
        last = [y for x in last for y in NEAR[x] if y not in got and not got.add(y)]
        out.append(last)
    return out


def spread(v):
    return [int(np.percentile(v, p)) for p in (50, 90, 100)] if len(v) else [0, 0, 0]


def check(name, path, sheet):
    t, z, soil = read(path, sheet)
    if None in z:
        print(f'■ {name}: 땅의 높이가 없는 파일({sum(x is None for x in z)}칸)')
        return 1
    inside, yard, third, step, beside, cliff, gate = [], [], [], [], [], [], []
    for h in range(N):
        n = NEAR[h]
        if t[h] == 16 and len(n) == 6 and all(t[x] == 16 for x in n):
            a, b, c = ring(h, 3)
            inside.append(max(z[x] for x in a + [h]) - min(z[x] for x in a + [h]))
            yard.append(max([z[x] - z[h] for x in b if t[x] not in WATER] or [0]))
            third.append(max([z[x] - z[h] for x in c if t[x] not in WATER] or [0]))
        elif t[h] == 11:
            step += [abs(z[x] - z[h]) for x in n if t[x] in ROAD]
            beside += [z[x] - z[h] for x in n if t[x] in HILL]
        elif t[h] == 20:
            cliff += [z[h] - z[x] for x in n if t[x] in (1, 2, 3, 5, 11, 15, 16, 17)]
        elif t[h] == 17:
            gate += [abs(z[x] - z[h]) for x in n if t[x] == 17]
    trail = [h for h in range(N) if t[h] == 11]
    bare = sum(h not in soil for h in trail)
    rows = [(max(inside or [0]) <= LAW['inside'] and max(yard or [0]) <= LAW['yard'], '성터', f'성 {len(inside)}곳, 성 안의 높이 차 {spread(inside)}, 둘레 12칸이 성보다 높은 정도 {spread(yard)} (원작 4·56·98)'),
            (spread(third)[1] <= LAW['third'][0] and spread(third)[2] <= LAW['third'][1], '성 바깥', f'셋째 고리 {spread(third)} (원작 66·134·585)'),
            (not trail or bare == 0, '산길 바닥', f'산길 {len(trail)}칸 가운데 길 색이 아닌 칸 {bare}'),
            (spread(step)[0] <= LAW['step'] and spread(beside)[1] <= LAW['beside'], '산길 높이', f'이어진 칸의 차 {spread(step)} (원작 가운데 17), 옆 산 {spread(beside)} (원작 70·452)'),
            (max(cliff or [0]) <= LAW['cliff'] * 2 and spread(cliff)[1] <= LAW['cliff'], '절벽', f'옆의 걷는 칸보다 {spread(cliff)} (원작 -109·-17)'),
            (max(gate or [0]) <= LAW['gate'], '관문', f'관문 칸끼리의 차 {spread(gate)}')]
    print(f'■ {name}')
    for ok, what, said in rows:
        print(f'  {"✓" if ok else "✗"} {what}: {said}')
    return int(not all(r[0] for r in rows))


def draw(ident, path, want, target):
    from PIL import Image, ImageDraw, ImageFont
    out, game = REPO / 'build/development/presets' / ident, Path((DEV / 'game_root.txt').read_text(encoding='utf-8-sig').strip()) / 'AI_TacticsMod/data/performance'
    with tempfile.TemporaryDirectory() as d:
        copy = Path(d) / 'copy.s14scn'
        shutil.copyfile(path, copy)
        subprocess.run([str(out / 'battle_ground.exe'), str(game / 'terrain_ctrl.bin'), str(game / 'terrain_height.bin'), str(out / 'base.bin'), str(out / f'{ident}.sheet'), str(copy), str(Path(d) / 'g')], check=True, capture_output=True)
        side = 2049
        high, floor = np.fromfile(Path(d) / 'g_height.bin', '<f4').reshape(side, side), (np.fromfile(Path(d) / 'g_ctrl.bin', '<u4').reshape(side, side) >> 16) & 255
    t = [(out / f'{ident}.sheet').read_bytes()[h * 9] for h in range(N)]
    at = {p['n']: p['c'] for p in json.loads((out / 'plan.json').read_text(encoding='utf-8'))['places']}
    inner = [h for h in range(N) if 20 < h % S < 200 and 20 < h // S < 200]
    step, w, k = 810.6, 80, 6
    spot = lambda h: ((37594 + (h % S) * 702) / 100, (13335.3 + (h // S) * step + (step / 2 if h % S % 2 == 0 else 0)) / 100)
    paint = {3: (206, 160, 92)}   # 산길 흙
    pics, font = [], ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf', 16)
    for name in want:
        if name in ('산길', '큰길'):
            kind = 11 if name == '산길' else 2
            c = max((h for h in inner if t[h] == kind), key=lambda h: sum((t[x] == kind) + .3 * (t[x] in HILL) - 9 * (t[x] in (16, 17)) for r in ring(h, 5) for x in r))
        else:
            c = at[name]
        x, y = spot(c)
        x0, y0, h = int(x - w / 2), int(y - w * .36), int(w * .72)
        a = np.asarray(Image.fromarray(np.clip(high[y0:y0 + h, x0:x0 + w], 430, None)).resize((w * k, h * k), Image.BICUBIC))
        gx, gy = np.gradient(a, axis=1) * k / 100, np.gradient(a, axis=0) * k / 100
        light = np.clip((gx * .62 + gy * .42 + .66) / np.sqrt(gx * gx + gy * gy + 1), 0, 1.15)
        f = np.asarray(Image.fromarray(floor[y0:y0 + h, x0:x0 + w].astype('u1')).resize((w * k, h * k), Image.NEAREST))
        color = np.full((*a.shape, 3), (126, 124, 96), float)
        for v, rgb in paint.items():
            color[f == v] = rgb
        color[a < 452] = (70, 110, 160)
        im = Image.fromarray(np.clip(color * (.30 + .95 * light[..., None]), 0, 255).astype('u1'))
        g = ImageDraw.Draw(im, 'RGBA')
        for q in range(N):
            if t[q] not in (2, 11, 16, 17):
                continue
            px, py = spot(q)
            px, py = (px - x0) * k, (py - y0) * k
            if -20 < px < w * k + 20 and -20 < py < h * k + 20:
                g.polygon([(px + 4.68 * k * u, py + step / 200 * k * v) for u, v in ((1, 0), (.5, 1), (-.5, 1), (-1, 0), (-.5, -1), (.5, -1))], outline={11: (255, 140, 0, 235), 2: (255, 235, 150, 120), 16: (230, 40, 40, 235), 17: (200, 30, 200, 235)}[t[q]])
        g.rectangle((0, 0, w * k, 28), fill=(15, 15, 15, 230))
        g.text((8, 3), f'{ident} {name}', font=font, fill=(255, 255, 255))
        pics.append(im)
    pw, ph = pics[0].size
    sheet = Image.new('RGB', ((pw + 6) * min(3, len(pics)) - 6, (ph + 6) * ((len(pics) + 2) // 3) - 6), (255, 255, 255))
    for i, im in enumerate(pics):
        sheet.paste(im, (i % 3 * (pw + 6), i // 3 * (ph + 6)))
    sheet.save(target)
    print('그림', target, sheet.size)


def main(a):
    want = target = None
    if '--draw' in a:
        i = a.index('--draw')
        want, target, a = a[i + 1].split(','), a[i + 2], a[:i] + a[i + 3:]
    bad = 0
    for x in a:
        out = REPO / 'build/development/presets' / x
        p = out / f'{x}_done.s14scn'
        bad |= check(x, p, out / f'{x}.sheet')
        if want:
            draw(x, p, want, target)
    return bad


if __name__ == '__main__':
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    raise SystemExit(main(sys.argv[1:]))
