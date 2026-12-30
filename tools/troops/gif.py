"""play.py의 그림을 움직이는 그림과 장면표로: gif.py <폴더> <나갈 gif> <장면표 png>"""
import glob
import sys

from PIL import Image, ImageDraw, ImageFont

src, out, sheet = sys.argv[1:]
ft = ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf', 26)
F = []
for f in sorted(glob.glob(src + '/*.png')):
    im = Image.open(f).convert('RGB'); d = ImageDraw.Draw(im); W, H = im.size
    for i, t in enumerate(('서 있기', '달리기', '공격', '무너짐')):
        d.text((24 + i % 2 * W // 2, 16 + i // 2 * H // 2), t, fill=(255, 255, 255), font=ft)
    F.append(im)
P = [f.quantize(128, dither=0) for f in F]
P[0].save(out, save_all=True, append_images=P[1:], duration=50, loop=0)
w, h = F[0].size
S = Image.new('RGB', (w // 2 * 4, h // 4 * 6))
q = (w // 4 * 2, h // 2)
for m, pick in enumerate(((0, 4, 8, 12), (0, 3, 6, 9), (6, 9, 13, 17), (3, 9, 15, 30))):
    for i, k in enumerate(pick):
        c = F[k].crop((m % 2 * w // 2, m // 2 * h // 2, (m % 2 + 1) * w // 2, (m // 2 + 1) * h // 2)).resize((w // 2, h // 2))
        S.paste(c.resize((w // 2, h // 2)).crop((0, 60, w // 2, 60 + h * 3 // 8)), (i * w // 2, m * h * 3 // 8))
S.save(sheet)
