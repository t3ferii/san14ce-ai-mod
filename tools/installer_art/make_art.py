"""설치기 그림 자료 만들기: 받은 원본 그림(webp·png) → installer/art/*.jpg, app.ico (inst1219-3).
  <san14-media venv>/python make_art.py <installed> <not_installed> <desk> <icon> [확인용 그림]
낙양 두 장은 같은 자리를 자른다(설치 상태가 바뀔 때 겹쳐 바꾸므로 어긋나면 안 된다)."""
import io, pathlib, struct, sys
import numpy as np
from PIL import Image, ImageFilter

OUT = pathlib.Path(__file__).resolve().parents[2] / 'installer/art'
city_on, city_off, desk, icon = (Image.open(p).convert('RGB') for p in sys.argv[1:5])
assert city_on.size == city_off.size
w, h = city_on.size
band = (0, round(h * 0.275), w, round(h * 0.852))
for name, im in (('city_on', city_on), ('city_off', city_off)):
    im.crop(band).save(OUT / (name + '.jpg'), quality=90, subsampling=0)
w, h = desk.size
top, bottom = round(h * 0.16), round(h * 0.925)
desk.crop((0, top, w, bottom)).resize((1000, round(1000 * (bottom - top) / w)), Image.LANCZOS).save(OUT / 'desk.jpg', quality=88)

# 아이콘: 자홍 배경에서 기와 원을 찾아 투명막을 씌운다.
a = np.asarray(icon).astype(int)
pink = (a[..., 0] - a[..., 1] > 90) & (a[..., 2] - a[..., 1] > 90)
rows, cols = np.where((~pink).mean(1) > 0.02)[0], np.where((~pink).mean(0) > 0.02)[0]
x0, x1, y0, y1 = cols[0], cols[-1], rows[0], rows[-1]
cx, cy, rx, ry = (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2 + 4, (y1 - y0) / 2 + 4
yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]]
inside = np.sqrt(((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2) < 1   # 별 표시처럼 원 밖에 있는 것은 뺀다
keep = Image.fromarray(((inside & ~pink) * 255).astype('uint8')).filter(ImageFilter.MinFilter(7)).filter(ImageFilter.GaussianBlur(1.5))
im = Image.fromarray(np.dstack([a, np.asarray(keep)]).astype('uint8'), 'RGBA').crop((int(cx - rx), int(cy - ry), int(cx + rx), int(cy + ry)))

sizes, blobs = (16, 20, 24, 32, 40, 48, 64, 256), []
for s in sizes:
    f = im.resize((s, s), Image.LANCZOS)
    if s < 64:
        f = f.filter(ImageFilter.UnsharpMask(0.8, 90, 0))
    if s == 256:
        b = io.BytesIO(); f.save(b, 'PNG'); blob = b.getvalue()
    else:   # 작은 크기는 BMP 형식
        p = np.asarray(f)[::-1, :, [2, 1, 0, 3]].tobytes()
        blob = struct.pack('<IiiHHIIiiII', 40, s, s * 2, 1, 32, 0, len(p), 0, 0, 0, 0) + p + b'\0' * (((s + 31) // 32) * 4 * s)
    blobs.append(blob)
head, at = struct.pack('<HHH', 0, 1, len(sizes)), 6 + 16 * len(sizes)
for s, b in zip(sizes, blobs):
    head += struct.pack('<BBBBHHII', s % 256, s % 256, 0, 0, 1, 32, len(b), at)
    at += len(b)
(OUT / 'app.ico').write_bytes(head + b''.join(blobs))
for f in sorted(OUT.iterdir()):
    print(f.name, f.stat().st_size)
if len(sys.argv) > 5:
    sheet, x = Image.new('RGB', (520, 300), (120, 160, 120)), 8
    for s in (256, 64, 48, 32, 24, 16):
        f = im.resize((s, s), Image.LANCZOS); sheet.paste(f, (x, 20), f); x += s + 12
    sheet.save(sys.argv[5])
