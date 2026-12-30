"""새 배의 모형(G1M)·질감(G1T)·동작(G2A)을 원작 누선 자료에서 만든다(2026-12-26, ships1226).

누선 G1M 9962AB33에서 읽은 것(판 1a4a447d, 게임에서 돌려 보기 전의 자료 분석):
- 덩어리: G1MF(개수 요약), G1MS(뼈 23), G1MM(묶을 때의 역행렬 20), G1MG(그림), EXTR. 새 배는 G1MG의 정점·번호·조각 수·경계 상자만 바꾸고
  나머지 바이트는 그대로 둔다. 그래서 누선의 조각 묶음(56EFE45C)과 재질 이름(B340861A) 파일을 같이 쓴다. 조각 21개·재질 3개도 그대로다.
- 정점 56바이트: 자리 f3, 무게 f1, 뼈 ub4(= 뼈 묶음의 칸 x 3), 법선 f3, UV f2(아래로 +), 접선 칸 f3 + 부호 f1.
  접선 칸에는 그림의 위쪽(-dP/dv)이 들어 있고, 부호 x 외적(법선, 접선 칸) = -dP/du다. 노멀맵의 녹색은 위쪽이다. 면은 반시계 방향이 바깥이다.
- 조각(56바이트)의 재질은 [6], 재질마다 [3]·[5]가 정해져 있다(0 -> 2, 1 -> 1, 2 -> 0). 뼈 묶음은 [2]: 0 = 선체, 1 = 선체 + 오른쪽 노 묶음, 2 = 선체 + 노 18개.
- 노 뼈 4..12(오른쪽, 이물에서 고물로)와 14..22(왼쪽). 4번과 12번은 묶을 때 돌아가 있는데 동작은 돌림을 0으로 되돌린다. 그래서 노의 정점은
  v = 묶을 때의 자리 · (쉬는 동작 첫 프레임의 자리)^-1 · (원하는 자리)로 적는다.
- 동작 셋(쉬기 67C5534F, 나아가기 7174311C, 가라앉기 D2A7807C)이 뼈의 자리까지 정한다. 새 배는 노의 뿌리가 다르므로 자리 줄만 옮긴 동작을 따로 갖는다.
"""
from __future__ import annotations

import struct
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[0] / 'motion'))
import g2a  # noqa: E402

G1M_NU = 0x9962AB33
CLIPS = dict(idle=0x67C5534F, move=0x7174311C, sink=0xD2A7807C)
BODY, RIGHT, LEFT = 2, 3, 13                     # 뼈: 배 전체, 오른쪽 노 묶음, 왼쪽 노 묶음
OARS = {1: list(range(4, 13)), -1: list(range(14, 23))}
MAT_COLS = {0: 2, 1: 1, 2: 0}
VERT = np.dtype([('pos', '<f4', 3), ('w', '<f4'), ('bone', 'u1', 4), ('nrm', '<f4', 3), ('uv', '<f4', 2), ('tan', '<f4', 3), ('sgn', '<f4')])
assert VERT.itemsize == 56


# ---------------------------------------------------------------- G1M
def chunks(b: bytes):
    off, n = struct.unpack_from('<I', b, 12)[0], struct.unpack_from('<I', b, 20)[0]
    out = []
    for _ in range(n):
        size = struct.unpack_from('<I', b, off + 8)[0]
        out.append((b[off:off + 4][::-1].decode(), b[off:off + size]))
        off += size
    assert off == len(b)
    return b[:struct.unpack_from('<I', b, 12)[0]], out


def sections(g: bytes):
    q, out = 48, []
    for _ in range(struct.unpack_from('<I', g, 44)[0]):
        t, s, c = struct.unpack_from('<3I', g, q)
        out.append((t, c, g[q + 12:q + s]))
        q += s
    assert q == len(g)
    return g[:48], out


def join(head: bytes, ch) -> bytes:
    body = b''.join(c for _, c in ch)
    out = bytearray(head + body)
    struct.pack_into('<I', out, 8, len(out))
    return bytes(out)


def join_sections(head: bytes, secs) -> bytes:
    out = bytearray(head)
    for t, c, b in secs:
        out += struct.pack('<3I', t, len(b) + 12, c) + b
    struct.pack_into('<I', out, 8, len(out))
    return bytes(out)


def read_mesh(b: bytes):
    """[(조각 14칸, 정점, 번호)], 뼈 묶음"""
    secs = {t: (c, d) for t, c, d in sections(dict(chunks(b)[1])['G1MG'])[1]}
    vb, p = [], 0
    for _ in range(secs[0x10004][0]):
        _, st, n, _ = struct.unpack_from('<4I', secs[0x10004][1], p)
        vb.append((st, secs[0x10004][1][p + 16:p + 16 + st * n]))
        p += 16 + st * n
    ib, p = [], 0
    for _ in range(secs[0x10007][0]):
        n, bits, _ = struct.unpack_from('<3I', secs[0x10007][1], p)
        assert bits == 16
        ib.append(np.frombuffer(secs[0x10007][1], '<u2', n, p + 12))
        p += 12 + ((2 * n + 3) & ~3)
    pal, p = [], 0
    for _ in range(secs[0x10006][0]):
        n = struct.unpack_from('<I', secs[0x10006][1], p)[0]
        pal.append([struct.unpack_from('<3I', secs[0x10006][1], p + 4 + 12 * k) for k in range(n)])
        p += 4 + 12 * n
    subs = [struct.unpack_from('<14I', secs[0x10008][1], 56 * i) for i in range(secs[0x10008][0])]
    return [(s, np.frombuffer(vb[s[1]][1], VERT) if vb[s[1]][0] == 56 else None, ib[s[7]]) for s in subs], pal


def skeleton(b: bytes):
    """뼈마다 (어미, 돌림 xyzw, 자리)와 묶을 때의 세계 행렬"""
    ms = dict(chunks(b)[1])['G1MS']
    p, n = struct.unpack_from('<I', ms, 12)[0], struct.unpack_from('<H', ms, 20)[0]
    out = []
    for i in range(n):
        q = p + 48 * i
        out.append((struct.unpack_from('<i', ms, q + 12)[0], struct.unpack_from('<4f', ms, q + 16), struct.unpack_from('<3f', ms, q + 32)))
    return out


def mat(q, t):
    x, y, z, w = q
    m = np.eye(4)
    m[:3, :3] = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                 [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    m[:3, 3] = t
    return m


def world(sk, clip=None, f=0.0):
    """뼈마다 세계 행렬(열 벡터). clip이 있으면 그 프레임의 자세"""
    out = []
    for i, (par, q, t) in enumerate(sk):
        if clip is not None and (b := clip.bone(i)) is not None:
            if tr := b.track('rot'):
                q = g2a.rotvec_to_quat(g2a.eval_track(tr, clip.frames, f))
            if tr := b.track('pos'):
                t = g2a.eval_track(tr, clip.frames, f)
        m = mat(q, t)
        out.append(out[par] @ m if par >= 0 else m)
    return out


def inverse_binds(b: bytes):
    mm = dict(chunks(b)[1])['G1MM']
    n = struct.unpack_from('<I', mm, 12)[0]
    return [np.frombuffer(mm, '<f4', 16, 16 + 64 * i).reshape(4, 4).T.astype(float) for i in range(n)]


# ---------------------------------------------------------------- 노를 뼈에 나누기와 동작
def oar_plan(oars):
    """노(뿌리 x y z, 쪽)를 한쪽 9개의 뼈에 앞에서부터 나눈다. {뼈: (뿌리 가운데, [노 번호 1..])}. 노가 더 많으면 이웃한 둘이 한 뼈를 쓴다."""
    out = {}
    for sd, bones in OARS.items():
        idx = sorted((k for k in range(len(oars)) if oars[k][3] == sd), key=lambda k: -oars[k][2])
        n, m = len(idx), min(len(idx), len(bones))
        cut = [n * i // m for i in range(m + 1)]
        for i in range(m):
            grp = idx[cut[i]:cut[i + 1]]
            out[bones[i]] = (np.mean([oars[k][:3] for k in grp], 0), [k + 1 for k in grp])
    return out


def make_clip(src: g2a.Anim, sk, plan) -> g2a.Anim:
    """자리 줄만 옮긴 동작: 노 뼈의 첫 프레임 자리가 새 배의 노 뿌리에 온다. 흔들림과 돌림은 그대로다."""
    a = g2a.parse(g2a.build(src))
    for bone, (root, _) in plan.items():
        par = RIGHT if bone < LEFT else LEFT
        want = root - np.array(sk[par][2])       # 어미 뼈의 묶을 때 자리에서 잰 자리(배 전체 뼈는 원점)
        t = a.bone(bone).track('pos')
        d = want - np.array(sk[bone][2])
        for k in range(len(t.keys)):
            c = t.coeffs(k)
            t.set_coeffs(k, [tuple(np.array(c[0]) + d)] + list(c[1:]))
    return a


# ---------------------------------------------------------------- 새 G1M
def build(nu: bytes, idle: g2a.Anim, data) -> bytes:
    """data = bake.py의 npz. 선체는 조각 0..19에 나눠 담고 노는 뼈 묶음 2를 쓰는 조각 20에 담는다."""
    sk, inv = skeleton(nu), inverse_binds(nu)
    plan = oar_plan(data['oar'])
    slot = {2: 0, **{b: i + 1 for i, b in enumerate(OARS[1] + OARS[-1])}}       # 뼈 묶음 2의 칸
    meshes, pal = read_mesh(nu)
    assert [t[2] for t in pal[2]] == [2] + OARS[1] + OARS[-1] and [t[2] for t in pal[0]] == [2]
    of = {k: b for b, (_, ks) in plan.items() for k in ks}
    n = len(data['pos'])
    v = np.zeros(n, VERT)
    v['pos'], v['w'], v['nrm'], v['uv'] = data['pos'], 1.0, data['nrm'], data['uv']
    # 블렌더: 접선 T = dP/du, B = 부호 x 외적(N, T) = 그림 위쪽. 게임 칸: 접선 칸 = 그림 위쪽, 부호 x 외적(N, 칸) = -dP/du
    up = np.cross(data['nrm'], data['tan']) * data['sgn'][:, None]
    v['tan'] = up / np.maximum(np.linalg.norm(up, axis=1, keepdims=True), 1e-9)
    side = np.cross(v['nrm'], v['tan'])
    v['sgn'] = np.where((side * data['tan']).sum(1) > 0, -1.0, 1.0)
    rest = world(sk, make_clip(idle, sk, plan))
    for bone, (_, ks) in plan.items():
        m = np.isin(data['part'], ks)
        fix = np.linalg.inv(inv[pal[2][slot[bone]][0]]) @ np.linalg.inv(rest[bone])   # 뼈 묶음의 첫 칸 = 역행렬 번호
        # 쉬는 동작 첫 프레임에서 배 전체가 조금 내려앉아 있다(뼈 2). 노도 선체와 같은 틀에서 재야 하므로 그 자리를 되돌린다.
        fix = fix @ rest[BODY]
        v['pos'][m] = v['pos'][m] @ fix[:3, :3].T + fix[:3, 3]
        for f in ('nrm', 'tan'):
            v[f][m] = v[f][m] @ fix[:3, :3].T
        v['bone'][m, 0] = slot[bone] * 3
    tri = data['tri'].astype(np.int64)
    oar_tri = data['part'][tri[:, 0]] > 0
    hull = tri[~oar_tri]
    out = []
    order = np.argsort(data['pos'][hull].mean(1)[:, 2], kind='stable')
    hull = hull[order]                           # 이물에서 고물 순서로 나눈다
    # 조각마다 한 개 이상의 삼각형. 재질이 달라도 그림은 같다.
    parts = np.array_split(hull, 20) + [tri[oar_tri]]
    for t in parts:
        ids, inv_ = np.unique(t, return_inverse=True)
        out.append((v[ids], inv_.reshape(-1).astype('<u2')))
    return write(nu, out)


def write(nu: bytes, parts) -> bytes:
    head, ch = chunks(nu)
    g = dict(ch)['G1MG']
    ghead, secs = sections(g)
    subs0 = [list(struct.unpack_from('<14I', next(d for t, c, d in secs if t == 0x10008), 56 * i)) for i in range(21)]
    assert len(parts) == 21
    vb = b''.join(struct.pack('<4I', 0, 56, len(v), 0) + v.tobytes() for v, _ in parts)
    ib = b''.join(struct.pack('<3I', len(i), 16, 0) + i.tobytes() + bytes(-2 * len(i) % 4) for _, i in parts)
    sb = b''
    for k, (v, i) in enumerate(parts):
        s = subs0[k]
        assert s[1] == s[7] == k and s[8:10] == [1, 3] and s[3] == s[5] == MAT_COLS[s[6]]
        s[2] = 2 if k == 20 else 0
        s[10:14] = [0, len(v), 0, len(i)]
        sb += struct.pack('<14I', *s)
    new = {0x10004: vb, 0x10007: ib, 0x10008: sb}
    secs = [(t, c, new.get(t, d)) for t, c, d in secs]
    ghead = bytearray(ghead)
    lo = np.min([v['pos'].min(0) for v, _ in parts], 0)
    hi = np.max([v['pos'].max(0) for v, _ in parts], 0)
    struct.pack_into('<6f', ghead, 20, *lo, *hi)
    return join(head, [(n, join_sections(bytes(ghead), secs) if n == 'G1MG' else c) for n, c in ch])


# ---------------------------------------------------------------- G1T(BC1, 밉)
def bc1(img: np.ndarray) -> bytes:
    """h x w x 3(0..255) -> BC1. 색 축은 주성분, 끝점은 두 번 다듬는다."""
    h, w = img.shape[:2]
    p = img.reshape(h // 4, 4, w // 4, 4, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 3).astype(np.float32)
    mean = p.mean(1, keepdims=True)
    d = p - mean
    cov = np.einsum('nki,nkj->nij', d, d)
    ax = np.ones((len(p), 3), np.float32)
    for _ in range(8):
        ax = np.einsum('nij,nj->ni', cov, ax)
        ax /= np.maximum(np.abs(ax).max(1, keepdims=True), 1e-6)
    ax /= np.maximum(np.linalg.norm(ax, axis=1, keepdims=True), 1e-6)
    s = np.einsum('nki,ni->nk', d, ax)
    e0 = mean[:, 0] + ax * s.max(1)[:, None]
    e1 = mean[:, 0] + ax * s.min(1)[:, None]
    M = np.array([31, 63, 31], np.float32)

    def quant(e):
        q = np.rint(np.clip(e, 0, 255) * M / 255).astype(np.int32)
        return q, np.stack([q[:, 0] * 255 / 31, q[:, 1] * 255 / 63, q[:, 2] * 255 / 31], 1).astype(np.float32)
    W = np.array([0, 1, 1 / 3, 2 / 3], np.float32)       # 표에서 끝점 1의 몫

    def pick(c0, c1):
        pal = c0[:, None] * (1 - W[None, :, None]) + c1[:, None] * W[None, :, None]
        e = ((p[:, :, None] - pal[:, None]) ** 2).sum(-1)
        ix = e.argmin(-1)
        return ix, np.take_along_axis(e, ix[..., None], -1)[..., 0].sum(1)
    best = None
    for it in range(3):
        q0, c0 = quant(e0)
        q1, c1 = quant(e1)
        ix, err = pick(c0, c1)
        if best is None:
            best = [q0, q1, ix, err]
        else:
            better = err < best[3]
            for b, x in zip(best, (q0, q1, ix, err)):
                b[better] = x[better]
        t = W[ix]
        a, b_, c = ((1 - t) ** 2).sum(1), (t * (1 - t)).sum(1), (t ** 2).sum(1)
        det = a * c - b_ * b_
        ok = det > 1e-4
        x0, x1 = np.einsum('nk,nki->ni', 1 - t, p), np.einsum('nk,nki->ni', t, p)
        dd = np.where(ok, det, 1)[:, None]
        e0 = np.where(ok[:, None], (x0 * c[:, None] - x1 * b_[:, None]) / dd, e0)
        e1 = np.where(ok[:, None], (x1 * a[:, None] - x0 * b_[:, None]) / dd, e1)
    q0, q1, ix, _ = best
    pack = lambda q: (q[:, 0] << 11 | q[:, 1] << 5 | q[:, 2]).astype(np.uint32)
    a, b = pack(q0), pack(q1)
    swap = a < b
    a, b = np.where(swap, b, a), np.where(swap, a, b)
    ix = np.where(swap[:, None], np.array([1, 0, 3, 2])[ix], ix)
    ix = np.where((a == b)[:, None], 0, ix)              # 두 끝이 같으면 투명 칸을 쓰지 않는다
    bits = (ix.astype(np.uint32) << (2 * np.arange(16, dtype=np.uint32))[None]).sum(1).astype(np.uint32)
    out = np.empty((len(p), 2), '<u4')
    out[:, 0], out[:, 1] = a | b << 16, bits
    return out.tobytes()


def g1t(template: bytes, img: np.ndarray, normal: bool) -> bytes:
    """template = 같은 쓰임의 누선 G1T(머리만 쓴다: 색 0x1C 칸 = 0, 노멀 = 3). img는 정사각 2의 거듭제곱."""
    n = img.shape[0]
    assert img.shape == (n, n, 3) and n & (n - 1) == 0 and template[:8] == b'GT1G0600' and template[37] == 0x59
    levels = []
    a = img.astype(np.float32)
    while a.shape[0] >= 4:
        levels.append(bc1(a))
        if a.shape[0] == 4:
            break
        k = a.shape[0] // 2
        a = a.reshape(k, 2, k, 2, 3).mean((1, 3))
        if normal:
            v = a / 127.5 - 1
            a = (v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-6) + 1) * 127.5
    head = bytearray(template[:56])
    lg = n.bit_length() - 1
    head[36] = len(levels) << 4
    head[38] = lg | lg << 4
    out = bytes(head) + b''.join(levels)
    out = bytearray(out)
    struct.pack_into('<I', out, 8, len(out))
    return bytes(out)
