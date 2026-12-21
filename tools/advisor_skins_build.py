"""군사 보고 창 배경(스킨) 묶음 assets/advisor/skins.bin 만들기 (docs/ADVISOR_BRIEFING.md 「스킨」 절).
쓰는 법: python tools/advisor_skins_build.py --source <PNG 폴더> [--out assets/advisor]   (PIL 필요)
묶음 = "ASKN", u32 판 1, u32 개수, 개수 x {u32 번호, u32 시작, u32 길이, u32 폭, u32 높이}, JPEG들.
번호 1..11 = src/advisor_skins.h kSkins 순서(기능설정.ini [advisor_briefing] skin 값이므로 바꾸지 않는다), 0 = 작은 그림 11장을 세로로 이은 것.
"""
import argparse, hashlib, io, json, struct
from pathlib import Path
from PIL import Image

P = Path(__file__).resolve().parents[1]
# 이름, 잘라 낼 안쪽 여백 비율(가장자리 흰 모서리 같은 것을 뺀다)
SKINS = [('silk_light', 0), ('map', 0), ('bamboo', 0), ('shanhai', 0), ('jiange', 0), ('silk_dark', 0), ('lacquer', 0.03),
         ('rubbing', 0), ('river', 0), ('redcliff', 0), ('palace', 0)]
SIZE, THUMB = (1450, 1250), (242, 158)


def crop(im, size, inset=0.0, low=0.5):   # low = 세로로 잘라 낼 몫 가운데 위쪽의 비율
    w, h = im.size
    dx, dy = w * inset, h * inset
    w2, h2 = w - 2 * dx, h - 2 * dy
    want = size[0] / size[1]
    if w2 / h2 > want:
        cut = (w2 - h2 * want) / 2
        dx += cut
    else:
        cut = h2 - w2 / want
        return im.resize(size, Image.LANCZOS, box=(dx, dy + cut * low, w - dx, h - dy - cut * (1 - low)))
    return im.resize(size, Image.LANCZOS, box=(dx, dy, w - dx, h - dy))


def jpeg(im, quality):
    out = io.BytesIO()
    im.save(out, 'JPEG', quality=quality, optimize=True, subsampling=0)   # 기본 방식(비점진) JPEG
    return out.getvalue()


def main():
    a = argparse.ArgumentParser()
    a.add_argument('--source', required=True)
    a.add_argument('--out', default=str(P / 'assets/advisor'))
    a = a.parse_args()
    strip = Image.new('RGB', (THUMB[0], THUMB[1] * len(SKINS)))
    entries = []
    for i, (name, inset) in enumerate(SKINS):
        im = Image.open(Path(a.source) / (name + '.png')).convert('RGB')
        full = crop(im, SIZE, inset)
        entries.append((i + 1, jpeg(full, 88), *SIZE))
        strip.paste(crop(full, THUMB, low=0.95), (0, i * THUMB[1]))
    entries.insert(0, (0, jpeg(strip, 90), *strip.size))
    at = 12 + 20 * len(entries)
    table, data = b'', b''
    for number, blob, w, h in entries:
        table += struct.pack('<5I', number, at + len(data), len(blob), w, h)
        data += blob
    whole = b'ASKN' + struct.pack('<2I', 1, len(entries)) + table + data
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    (out / 'skins.bin').write_bytes(whole)
    meta = {'format': 'ASKN v1', 'sha256': hashlib.sha256(whole).hexdigest(), 'bytes': len(whole), 'skins': [n for n, _ in SKINS],
            'origin': '사용자가 이미지 생성 모델(Gemini)로 만든 그림, 2026-12-18'}
    (out / 'skins.json').write_text(json.dumps(meta, ensure_ascii=False, indent=1) + '\n', encoding='utf-8')
    print(json.dumps({'status': 'advisor_skins_built', 'bytes': len(whole), 'sizes': [len(b) for _, b, _, _ in entries]}))


if __name__ == '__main__':
    main()
