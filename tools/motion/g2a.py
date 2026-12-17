"""KTGL G2A animation (RTK14 0002/RRPreview.rdb type 6fa91671): read, evaluate, write.

Own implementation. Layout learned from public format descriptions (NupExplorer, MIT; contentreform docs)
and checked against all 266 G2A files of RTK14 by byte-identical round trip.

Header (little endian)
  0x00 b'_A2G'   0x04 version b'0300'|b'0400'|b'0500'   0x08 u32 file size   0x0C f32 frame rate
  0x10 u32 packed: bits 0..15 length in frames, bits 16..17 flags (bit 16 set in 18 RTK14 0300 files,
        meaning unknown, kept), bits 18..31 bone-table size in bytes (= bones*4)
  0x14 u32 timing-section size   0x18 u32 key-block count   0x1C u32 extra (0400/0500 only; header 0x20)
Bone table (u32 per bone): bits 0..3 track count, then bone id and the byte offset of its tracks:
  0300: id bits 4..15 (12 bits), offset/4 bits 16..31
  0400: id bits 4..13 (wraps at 1024), offset bits 14..31
  0500: id bits 4..11 (wraps at 256),  offset bits 12..31
  (A smaller id than the previous one means the id wrapped; ids are kept raw and resolved.)
Track: u16 channel (0 rotation, 1 translation, 2 scale), u16 key count n, i32 first key-block,
  u16[n] key frames, zero padding to 4 bytes.
Key block (32 bytes = 4 x u64 rows c0..c3): exponent bits 60..63, x bits 40..59, y 20..39, z 0..19
  (signed 20-bit), value = field * 2**(exp-15). Segment k runs from key[k] to key[k+1] (the last one
  to the clip length); with u in [0,1): v(u) = c0 + c1*u + c2*u^2 + c3*u^3 per component.
Rotation values are a rotation vector (axis * angle, radians); translation is in centimetres.
"""
from __future__ import annotations

import math
import struct
from dataclasses import dataclass, field

MAGIC = b'_A2G'
CHANNELS = {0: 'rot', 1: 'pos', 2: 'scl'}
CH_ID = {v: k for k, v in CHANNELS.items()}
_BONE = {  # version -> (id_bits, offset_shift, offset_unit)
    b'0300': (12, 16, 4),
    b'0400': (10, 14, 1),
    b'0500': (8, 12, 1),
}
FIELD_MAX = (1 << 19) - 1


class G2AError(Exception):
    pass


# ---------------------------------------------------------------- key rows
def _s20(v: int) -> int:
    return v - (1 << 20) if v & (1 << 19) else v


def unpack_row(raw: int) -> tuple[float, float, float]:
    e = (raw >> 60) & 0xF
    s = 2.0 ** (e - 15)
    return (_s20((raw >> 40) & 0xFFFFF) * s, _s20((raw >> 20) & 0xFFFFF) * s, _s20(raw & 0xFFFFF) * s)


def pack_row(x: float, y: float, z: float) -> int:
    m = max(abs(x), abs(y), abs(z))
    e = 0
    while e < 15 and m / 2.0 ** (e - 15) > FIELD_MAX:
        e += 1
    s = 2.0 ** (e - 15)
    f = []
    for v in (x, y, z):
        q = int(round(v / s))
        q = max(-FIELD_MAX - 1, min(FIELD_MAX, q))
        f.append(q & 0xFFFFF)
    return (e << 60) | (f[0] << 40) | (f[1] << 20) | f[2]


@dataclass
class Track:
    channel: int                 # 0 rot, 1 pos, 2 scl
    keys: list[int]              # key frames (u16)
    rows: list[tuple[int, int, int, int]]  # raw u64 rows per key block
    first: int = -1              # original first key-block index (round trip check only)

    def coeffs(self, k: int):
        return [unpack_row(r) for r in self.rows[k]]

    def set_coeffs(self, k: int, c):
        self.rows[k] = tuple(pack_row(*v) for v in c)


@dataclass
class Bone:
    bone_id: int
    raw_id: int
    tracks: list[Track]

    def track(self, ch) -> Track | None:
        ch = CH_ID.get(ch, ch)
        return next((t for t in self.tracks if t.channel == ch), None)


@dataclass
class Anim:
    version: bytes
    fps: float
    frames: int
    bones: list[Bone]
    extra: int = 0
    flags: int = 0
    _raw_header: bytes = b''

    def bone(self, bone_id: int) -> Bone | None:
        return next((b for b in self.bones if b.bone_id == bone_id), None)

    @property
    def header_size(self) -> int:
        return 0x1C if self.version == b'0300' else 0x20


# ---------------------------------------------------------------- parse / build
def parse(data: bytes) -> Anim:
    if data[:4] != MAGIC:
        raise G2AError('not a G2A file (magic %r)' % data[:4])
    ver = bytes(data[4:8])
    if ver not in _BONE:
        raise G2AError('unsupported G2A version %r' % ver)
    size, fps, packed, tsize, nblocks = struct.unpack_from('<IfIII', data, 8)
    if size != len(data):
        raise G2AError('size field %d != file %d' % (size, len(data)))
    hs = 0x1C if ver == b'0300' else 0x20
    extra = struct.unpack_from('<I', data, 0x1C)[0] if hs == 0x20 else 0
    frames = packed & 0xFFFF
    flags = (packed >> 16) & 3
    btsize = packed >> 18
    if btsize % 4 or hs + btsize + tsize + nblocks * 32 != size:
        raise G2AError('section sizes do not add up')
    idbits, oshift, ounit = _BONE[ver]
    tbase = hs + btsize
    dbase = tbase + tsize
    bones = []
    wrap = 0
    prev = -1
    for i in range(btsize // 4):
        v = struct.unpack_from('<I', data, hs + i * 4)[0]
        n = v & 0xF
        raw_id = (v >> 4) & ((1 << idbits) - 1)
        off = (v >> oshift) * ounit
        if raw_id + wrap < prev:
            wrap += 1 << idbits
        bid = raw_id + wrap
        prev = bid
        p = tbase + off
        tracks = []
        for _ in range(n):
            ch, nk, first = struct.unpack_from('<HHi', data, p)
            keys = list(struct.unpack_from('<%dH' % nk, data, p + 8))
            p += 8 + 2 * nk
            p += (-p) % 4
            if first < 0 or first + nk > nblocks:
                raise G2AError('bone %d: key blocks out of range' % bid)
            rows = [struct.unpack_from('<4Q', data, dbase + (first + k) * 32) for k in range(nk)]
            tracks.append(Track(ch, keys, rows, first))
        bones.append(Bone(bid, raw_id, tracks))
    return Anim(ver, fps, frames, bones, extra, flags, bytes(data[:hs]))


def build(a: Anim) -> bytes:
    if a.version not in _BONE:
        raise G2AError('unsupported version %r' % a.version)
    idbits, oshift, ounit = _BONE[a.version]
    hs = a.header_size
    bt = bytearray()
    tm = bytearray()
    dt = bytearray()
    nb = 0
    prev = -1
    for b in a.bones:
        if len(b.tracks) > 15:
            raise G2AError('bone %d has more than 15 tracks' % b.bone_id)
        if b.bone_id <= prev:
            raise G2AError('bones must be in increasing id order')
        prev = b.bone_id
        off = len(tm)
        if off % ounit or (off // ounit) >= 1 << (32 - oshift):
            raise G2AError('timing section too large for version %r' % a.version)
        raw_id = b.bone_id & ((1 << idbits) - 1)
        bt += struct.pack('<I', len(b.tracks) | (raw_id << 4) | ((off // ounit) << oshift))
        for t in b.tracks:
            nk = len(t.keys)
            if nk == 0 or nk != len(t.rows):
                raise G2AError('bone %d: %d keys, %d blocks' % (b.bone_id, nk, len(t.rows)))
            if any(t.keys[i] >= t.keys[i + 1] for i in range(nk - 1)) or t.keys[0] != 0:
                raise G2AError('bone %d channel %d: keys must start at 0 and increase' % (b.bone_id, t.channel))
            if t.keys[-1] >= max(a.frames, 1) and nk > 1:
                raise G2AError('bone %d channel %d: key past clip end' % (b.bone_id, t.channel))
            tm += struct.pack('<HHi', t.channel, nk, nb) + struct.pack('<%dH' % nk, *t.keys)
            tm += bytes((-len(tm)) % 4)
            for r in t.rows:
                dt += struct.pack('<4Q', *r)
            nb += nk
    if a.frames > 0xFFFF:
        raise G2AError('clip too long')
    size = hs + len(bt) + len(tm) + len(dt)
    head = struct.pack('<4s4sIfIII', MAGIC, a.version, size, a.fps,
                       a.frames | ((a.flags & 3) << 16) | (len(bt) << 18), len(tm), nb)
    if hs == 0x20:
        head += struct.pack('<I', a.extra)
    return head + bytes(bt) + bytes(tm) + bytes(dt)


# ---------------------------------------------------------------- evaluation
def _seg(t: Track, frames: int, f: float):
    """(segment index, u in [0,1], segment length in frames) for frame position f."""
    k = 0
    n = len(t.keys)
    while k + 1 < n and t.keys[k + 1] <= f:
        k += 1
    end = t.keys[k + 1] if k + 1 < n else max(frames, t.keys[k] + 1)
    L = end - t.keys[k]
    u = (f - t.keys[k]) / L
    return k, min(max(u, 0.0), 1.0), L


def eval_track(t: Track, frames: int, f: float, deriv: bool = False):
    """Value (or d/dframe) of a track at frame position f (float)."""
    k, u, L = _seg(t, frames, f)
    c = t.coeffs(k)
    if deriv:
        return tuple((c[1][i] + 2 * c[2][i] * u + 3 * c[3][i] * u * u) / L for i in range(3))
    return tuple(c[0][i] + c[1][i] * u + c[2][i] * u * u + c[3][i] * u ** 3 for i in range(3))


def hermite(p0, p1, m0, m1, L):
    """Power-basis coefficients for one segment of L frames; m0/m1 are d/dframe."""
    out = [[], [], [], []]
    for i in range(3):
        a, b, d0, d1 = p0[i], p1[i], m0[i] * L, m1[i] * L
        out[0].append(a)
        out[1].append(d0)
        out[2].append(-3 * a + 3 * b - 2 * d0 - d1)
        out[3].append(2 * a - 2 * b + d0 + d1)
    return [tuple(r) for r in out]


def rotvec_to_quat(v):
    ang = math.sqrt(v[0] ** 2 + v[1] ** 2 + v[2] ** 2)
    if ang < 1e-12:
        return (0.0, 0.0, 0.0, 1.0)
    s = math.sin(ang / 2) / ang
    return (v[0] * s, v[1] * s, v[2] * s, math.cos(ang / 2))
