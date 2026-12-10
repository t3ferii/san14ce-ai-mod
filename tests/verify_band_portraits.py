"""의용병 무리 초상화 자산 검사 (assets/ccz/band_portraits.bin, tools/band_portraits_build.ps1, docs/NEUTRAL_BANDITS.md 25절).

원작 30AB30과 같은 규칙으로 푸는 origlib.bin0005.unpack_zp1로 84항목(종류 1~28 x 얼굴 종류 9/10/11)을 전부 풀고,
GT1G0600 머리(크기·BC3 91·log2 크기 바이트)가 ccz_portrait::header와 같은지 본다. 자산이 없으면 실패(배포에 꼭 들어가야 함).
"""
import hashlib, json, struct, sys
from pathlib import Path

P = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(P.parent / 'San14Library'))
from origlib.bin0005 import unpack_zp1  # noqa: E402

asset = P / 'assets/ccz/band_portraits.bin'
fails = []
def check(ok, what):
    if not ok: fails.append(what)

data = asset.read_bytes() if asset.exists() else b''
check(len(data) > 16 and data[:4] == b'BPOR', 'asset present with BPOR magic')
if data[:4] == b'BPOR':
    ver, count, table = struct.unpack_from('<III', data, 4)
    check(ver == 1 and count == 84 and table == 16, 'version 1, 84 entries, table at 16')
    seen = set(); end = table + 16 * count
    for i in range(count):
        kind, face_kind, off, length = struct.unpack_from('<IIII', data, table + 16 * i)
        seen.add((kind, face_kind))
        check(off >= end and off + length <= len(data), f'entry {i} inside the file')
        try:
            tex = unpack_zp1(data[off:off + length])
        except Exception as e:  # noqa: BLE001
            check(False, f'entry {i} ({kind},{face_kind}) unpacks: {e}'); continue
        w, h = (2048, 1024) if face_kind == 9 else (1024, 1024) if face_kind == 11 else (512, 512)
        check(tex[:8] == b'GT1G0600' and struct.unpack_from('<I', tex, 8)[0] == len(tex) == 56 + w * h, f'entry {i} GT1G size')
        check(tex[36] == 16 and tex[37] == 91 and tex[38] == ((w.bit_length() - 1) | ((h.bit_length() - 1) << 4)) and tex[55] == 1,
              f'entry {i} BC3 head as the original faces')
        n = struct.unpack_from('<I', data, off + 12)[0]
        sizes = struct.unpack_from('<%dI' % n, data, off + 16)
        check(all(s <= 262144 for s in sizes[:-1]), f'entry {i} chunks before the last are raw or smaller zlib')
    check(seen == {(k, f) for k in range(1, 29) for f in (9, 10, 11)}, 'every kind has faces 9, 10, 11')
    meta = P / 'assets/ccz/band_portraits.json'
    check(meta.exists() and json.loads(meta.read_text(encoding='utf-8-sig'))['sha256'] == hashlib.sha256(data).hexdigest(),
          'json sha256 matches the asset')

print(json.dumps({'status': 'band_portraits_failed' if fails else 'band_portraits_passed', 'failed': fails[:10],
                  'bytes': len(data), 'gameplay_verified': False}, ensure_ascii=False))
sys.exit(1 if fails else 0)
