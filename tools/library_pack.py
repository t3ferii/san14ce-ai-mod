"""자료실에 올릴 그림 묶음을 만든다(ships1226-30, docs/LIBRARY.md). 푸는 쪽은 설치 관리자 installer/Library.cs다.

묶음 = "S14L" + u32 판(1) + u32 종류 + u32 푼 길이 + Windows LZMS(cabinet.dll, 블록 64 MB). 푼 것:
종류 1 (조조전 부대 그림 ccz_units.bin·ccz_catalog.bin): u32 {프레임 수 n, 부대 수 a, 목록 수 b} · 부대 머리 1040 · a×4 {칸, 0} · 목록 머리 2064 · b×4 {칸, 출처}
      · u16 프레임 번호 28×(a+b)(이동 11, 공격 12, 특수 5) · u16 미리보기 번호 b · u8 n(1이면 64×64, 0이면 48×48) · 프레임 n개.
      두 파일에는 같은 프레임이 되풀이된다(48,244개 가운데 서로 다른 것 14,840개). 푼 뒤 원래 RLE로 다시 눌러 두 파일을 바이트까지 같게 만든다.
종류 2 (의용병 무리 초상화 band_portraits.bin): 28종마다 BC3 1024×1024 다음 512×512, 블록 16바이트를 네 갈래(알파 끝값 2, 알파 번호 6, 색 끝값 4, 색 번호 4)로
      나눠 갈래끼리 이어 붙임. 크기 9(2048×1024)는 1024×1024의 양옆에 빈 블록을 붙인 것이라 담지 않는다."""
import ctypes
import struct
import zlib
from ctypes import wintypes

MAGIC = b'S14L'
FRAMES = [2304] * 11 + [4096] * 12 + [2304] * 5
RAW = sum(FRAMES)
CHUNK = 262144


def _api():
    dll = ctypes.WinDLL('cabinet.dll', use_last_error=True)
    for name in ('CreateCompressor', 'CreateDecompressor'):
        getattr(dll, name).argtypes = [wintypes.DWORD, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
    dll.SetCompressorInformation.argtypes = [ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p, ctypes.c_size_t]
    for name in ('Compress', 'Decompress'):
        getattr(dll, name).argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
    for name in ('CloseCompressor', 'CloseDecompressor'):
        getattr(dll, name).argtypes = [ctypes.c_void_p]
    return dll


def lzms(raw):
    dll, h, size = _api(), ctypes.c_void_p(), ctypes.c_size_t()
    if not dll.CreateCompressor(5, None, ctypes.byref(h)):
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        block = wintypes.DWORD(64 << 20)
        if not dll.SetCompressorInformation(h, 1, ctypes.byref(block), 4):
            raise ctypes.WinError(ctypes.get_last_error())
        out = ctypes.create_string_buffer(len(raw) + (1 << 20))
        if not dll.Compress(h, raw, len(raw), out, len(out), ctypes.byref(size)):
            raise ctypes.WinError(ctypes.get_last_error())
        return out.raw[:size.value]
    finally:
        dll.CloseCompressor(h)


def wrap(kind, raw):
    return MAGIC + struct.pack('<III', 1, kind, len(raw)) + lzms(raw)


def unrle(data):
    out, p = bytearray(), 0
    while p < len(data):
        b = data[p]
        p += 1
        if b < 0x80:
            out += data[p:p + b + 1]
            p += b + 1
        else:
            out += bytes(b - 0x7F)
    assert len(out) == RAW
    return bytes(out)


def sprites(units, catalog):
    assert units[:4] == b'CCZU' and catalog[:4] == b'CCZC'
    a, ta = struct.unpack_from('<II', units, 8)
    b, tb = struct.unpack_from('<II', catalog, 8)
    assert (ta, tb) == (1040, 2064)
    pool, order, numbers, previews, heads = {}, [], [], [], [b'', b'']

    def number(frame):
        at = pool.get(frame)
        if at is None:
            at = pool[frame] = len(order)
            order.append(frame)
        return at

    def entry(data):
        raw, at = unrle(data), 0
        for size in FRAMES:
            numbers.append(number(raw[at:at + size]))
            at += size

    end = ta + 16 * a
    for k in range(a):
        cell, zero, at, packed, size = struct.unpack_from('<HHIII', units, ta + 16 * k)
        assert zero == 0 and at == end and size == RAW
        heads[0] += struct.pack('<HH', cell, zero)
        entry(units[at:at + packed])
        end = at + packed
    assert end == len(units)
    end = tb + 24 * b
    for k in range(b):
        cell, source, at, packed, size, look, length = struct.unpack_from('<HHIIIII', catalog, tb + 24 * k)
        assert at == end and size == RAW and look == at + packed and length == 2304
        heads[1] += struct.pack('<HH', cell, source)
        entry(catalog[at:at + packed])
        previews.append(number(catalog[look:look + length]))
        end = look + length
    assert end == len(catalog) and len(order) < 65536
    raw = struct.pack('<III', len(order), a, b) + units[:ta] + heads[0] + catalog[:tb] + heads[1]
    raw += struct.pack('<%dH' % len(numbers), *numbers) + struct.pack('<%dH' % b, *previews)
    raw += bytes(1 if len(f) == 4096 else 0 for f in order) + b''.join(order)
    return wrap(1, raw)


def unzp1(data):   # the original's 30AB30: a chunk before the last whose size entry is a whole chunk is stored as it is
    size, chunk, count = struct.unpack_from('<III', data, 4)
    assert data[:4] == b'zp1\0' and chunk == CHUNK
    out, at = bytearray(), 2048
    for i in range(count):
        n = struct.unpack_from('<I', data, 16 + 4 * i)[0]
        if i + 1 < count and n >= chunk:
            out += data[at:at + n]
        else:
            out += zlib.decompress(data[at + 4:at + 4 + struct.unpack_from('<I', data, at)[0]])
        at = (at + n + 127) & ~127
    assert len(out) == size
    return bytes(out)


def textures(portraits):   # {(kind, face): texture} in the order of the file
    count, table = struct.unpack_from('<II', portraits, 8)
    assert portraits[:4] == b'BPOR' and (count, table) == (84, 16)
    out = {}
    for i in range(count):
        kind, face, at, length = struct.unpack_from('<IIII', portraits, table + 16 * i)
        out[kind, face] = unzp1(portraits[at:at + length])
    assert list(out) == [(k, f) for k in range(1, 29) for f in (9, 10, 11)]
    return out


def portraits(data):   # (pack, SHA-256 of the 84 textures one after another: the check of what was unpacked)
    import hashlib
    import numpy as np
    all_, blocks = textures(data), []
    for k in range(1, 29):
        wide, small, big = (np.frombuffer(all_[k, f], np.uint8)[56:] for f in (9, 10, 11))
        wide = wide.reshape(256, 512, 16)
        assert (wide[:, 128:384] == big.reshape(256, 256, 16)).all() and not wide[:, :128].any() and not wide[:, 384:].any()
        blocks += [big.reshape(-1, 16), small.reshape(-1, 16)]
    b = np.concatenate(blocks)
    raw = b[:, :2].tobytes() + b[:, 2:8].tobytes() + b[:, 8:12].tobytes() + b[:, 12:].tobytes()
    return wrap(2, raw), hashlib.sha256(b''.join(all_.values())).hexdigest()
