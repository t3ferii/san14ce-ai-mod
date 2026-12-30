"""육지 부대의 모형(G1M)과 네 동작(G2A)을 원작 누선 자료를 본으로 만든다(2026-12-27, troops1227).

- 한 부대(사람 셋·조총 일곱·병기 하나)를 모형 하나에 담는다. 원작도 같다: 병사 0번 모형은 1번 모형 다섯을 합친 것이다(점 2720 = 544 x 5, 뼈 묶음 100 = 20 x 5).
  자리·배율(lay.py)과 시차는 점과 동작에 넣는다. 게임은 부대 자리에 모형 하나만 놓는다.
- 배(g1m_ship.py)와 다른 점은 뼈다. 뼈 수가 바뀌면 함께 바뀌는 칸: G1MF [1]·[31] 뼈, [3] 역행렬, [10..12]·[15..17]·[19]·[20] 조각, [13] 뼈 묶음, [14] 뼈 묶음의 칸 합,
  G1MS의 뼈 수와 번호 표와 그 뒤의 마지막 뼈 번호, G1MM의 역행렬, 0x10005·0x10006, 0x10009의 조각 수와 역행렬 수. 원작 모형 일곱으로 셌다.
- 조각은 셋(재질 0·1·2에 하나씩). 조각 수를 적은 파일(PartsModelGroupBindTable, 누선 A0523CB1)을 새로 만든다.
- 좌표: 우리 모형은 앞 -Y, 위 +Z, m. 게임은 앞 +Z, 위 +Y, cm. (x, y, z) -> (x, z, -y) x 100
"""
from __future__ import annotations

import math
import struct
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
for p in (HERE, HERE.parents[0] / 'ships', HERE.parents[0] / 'motion', HERE.parents[0]):
    if str(p) not in sys.path:
        sys.path.insert(0, str(p))
import g1m_ship as G  # noqa: E402
import g2a  # noqa: E402
import motion  # noqa: E402
from lay import LAY, SLOT  # noqa: E402

ROOT_BONES = 3                                   # 누선처럼 0 뿌리 -> 1 -> 2 몸. 움직이지 않는다
PIECES = 3
MAX_PALETTE = 85                                 # 정점의 뼈 칸은 1바이트이고 칸 x 3을 적는다
AXES = np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0]], float)
POS_TOL, SKIN_TOL = .4, .6                       # 줄인 동작이 벗어나도 되는 거리(cm): 뼈 자리, 그 뼈에 붙은 가장 먼 점


def figures(unit):
    """(배율, [(자리 x, y, 시차 장수)])"""
    size, at = LAY.get(unit, (1, SLOT))
    lag = 0 if len(at) < 2 else min(9, 30 // (len(at) - 1))
    return size, [(x, y, i * lag) for i, (x, y) in enumerate(at)]


def order(parent):
    """어미가 먼저 오는 순서"""
    out = []
    while len(out) < len(parent):
        out += [i for i, p in enumerate(parent) if i not in out and (p < 0 or p in out)]
    return out


# ---------------------------------------------------------------- 점
def corners(d):
    """면의 모서리마다 (자리, 법선, UV, 접선 칸, 부호, 뼈), 같은 것은 묶는다. 법선은 show.py와 같은 규칙(같은 자리·같은 뼈의 점을 묶고 52도에서 날)"""
    pos, tri, bone, uv = d['pos'].astype(float), d['tri'].astype(int), d['bone'].astype(int), d['uv'].astype(float)
    _, weld = np.unique(np.concatenate([np.round(pos, 4), bone[:, None]], 1), axis=0, return_inverse=True)
    weld = weld.reshape(-1)
    w = weld[tri]
    keep = (w[:, 0] != w[:, 1]) & (w[:, 1] != w[:, 2]) & (w[:, 0] != w[:, 2])
    p = pos[tri]
    fn = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])
    keep &= np.linalg.norm(fn, axis=1) > 1e-10
    tri, w, p, fn, soft = tri[keep], w[keep], p[keep], fn[keep], d['smooth'].astype(bool)[keep]
    unit = fn / np.linalg.norm(fn, axis=1, keepdims=True)
    n = np.repeat(unit[:, None], 3, 1)
    at = {}
    for f, c in np.ndindex(len(w), 3):
        at.setdefault(w[f, c], []).append((f, c))
    lim = math.cos(math.radians(52))
    ang = np.empty((len(w), 3))
    for c in range(3):
        a, b = p[:, (c + 1) % 3] - p[:, c], p[:, (c + 2) % 3] - p[:, c]
        ang[:, c] = np.arccos(np.clip((a * b).sum(1) / np.maximum(np.linalg.norm(a, axis=1) * np.linalg.norm(b, axis=1), 1e-12), -1, 1))
    for group in at.values():
        f, c = np.array(group).T
        ok = (unit[f] @ unit[f].T > lim) & soft[f][None] & soft[f][:, None]
        np.fill_diagonal(ok, True)
        v = (ok * ang[f, c][None]) @ unit[f]
        ln = np.linalg.norm(v, axis=1, keepdims=True)
        n[f, c] = np.where(ln > 1e-6, v / np.maximum(ln, 1e-9), unit[f])
    t = uv[tri]
    e1, e2, d1, d2 = p[:, 1] - p[:, 0], p[:, 2] - p[:, 0], t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]
    det = d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]
    ok = np.abs(det) > 1e-12
    q = np.where(ok, det, 1)[:, None]
    du, dv = (e1 * d2[:, 1:] - e2 * d1[:, 1:]) / q, (e2 * d1[:, :1] - e1 * d2[:, :1]) / q      # v는 위로 자란다: dv = 그림 위쪽
    du[~ok], dv[~ok] = 0, 0
    up = np.repeat(dv[:, None], 3, 1)
    up = up - (up * n).sum(-1, keepdims=True) * n
    ln = np.linalg.norm(up, axis=-1, keepdims=True)
    other = np.cross(n, np.where(np.abs(n[..., :1]) < .9, [1., 0, 0], [0, 1., 0]))
    up = np.where(ln > 1e-9, up / np.maximum(ln, 1e-12), other / np.linalg.norm(other, axis=-1, keepdims=True))
    sgn = np.where((np.cross(n, up) * du[:, None]).sum(-1) > 0, -1.0, 1.0)
    row = np.concatenate([p, n, t, up, sgn[..., None], np.repeat(bone[tri][..., None], 1, -1)], -1).reshape(-1, 13)
    uq, inv = np.unique(np.round(row, 4), axis=0, return_inverse=True)
    return uq, inv.reshape(-1, 3)


# ---------------------------------------------------------------- 동작
def sample(unit, play, names, m, figs, size):
    """동작 m의 장마다 뼈의 세계 돌림과 자리(게임 좌표, cm): R [장, 사람, 뼈, 3, 3], T [장, 사람, 뼈, 3]. 뒷사람은 시차만큼 늦게 따라 한다"""
    N = motion.FRAMES[m]
    last = max(f[2] for f in figs)
    total = N if m < 2 else N + last                  # 서 있기·달리기는 고리, 공격·무너짐은 늦은 만큼 길어진다
    once = {}
    for k in range(N + 1):
        W = play(m, k / N)[1]
        R = np.array([W[x][0] for x in names])
        P = np.array([play.sk[x][1] for x in names])
        once[k] = AXES @ R @ AXES.T, (np.einsum('nij,nj->ni', R, P) + np.array([W[x][1] for x in names])) @ AXES.T
    R, T = np.empty((total + 1, len(figs), len(names), 3, 3)), np.empty((total + 1, len(figs), len(names), 3))
    for i, (x, y, lag) in enumerate(figs):
        off = AXES @ np.array([x, y, 0.])
        for k in range(total + 1):
            r, t = once[(k - lag) % N if m < 2 else min(max(k - lag, 0), N)]
            R[k, i], T[k, i] = r, (t * size + off) * 100
    return R, T


def rotvecs(R):
    """돌림 행렬의 줄 -> 이어지는 돌림 벡터(앞 장에 가장 가까운 것을 고른다)"""
    out = np.empty((len(R), 3))
    prev = np.zeros(3)
    for k, m in enumerate(R):
        c = max(-1., min(1., (np.trace(m) - 1) / 2))
        a = math.acos(c)
        s = np.array([m[2, 1] - m[1, 2], m[0, 2] - m[2, 0], m[1, 0] - m[0, 1]])
        if a < 1e-6:
            ln = np.linalg.norm(prev)
            v = prev / ln * 2 * math.pi * round(ln / (2 * math.pi)) if ln > math.pi else np.zeros(3)
        else:
            if math.pi - a < 1e-3:
                ax = np.linalg.eigh((m + m.T) / 2)[1][:, -1]
                ax = ax if ax @ s >= 0 else -ax
            else:
                ax = s / (2 * math.sin(a))
            ax /= np.linalg.norm(ax)
            n = round((prev @ ax - a) / (2 * math.pi))
            v = min((ax * (a + 2 * math.pi * j) for j in (n - 1, n, n + 1)), key=lambda q: np.linalg.norm(q - prev))
        out[k] = prev = v
    return out


def fit(v, tol):
    """장마다의 값(N + 1개)을 세제곱 조각으로 줄인다: [(첫 장, 네 줄)]. 조각의 두 끝은 정확히 지난다"""
    n = len(v) - 1
    if np.abs(v - v[0]).max() <= tol / 4:
        return [(0, [tuple(v[0])] + [(0., 0., 0.)] * 3)]

    def piece(a, b):
        u = np.arange(b - a + 1)[:, None] / (b - a)
        p, q = v[a], v[b] - v[a]
        rest = v[a:b + 1] - p - q * u
        base = np.concatenate([u * u - u, u ** 3 - u], 1)          # 두 끝에서 0
        c = np.linalg.lstsq(base, rest, rcond=None)[0] if b - a > 2 else np.zeros((2, 3))
        if b - a == 2:
            c[0] = rest[1] / base[1, 0]
        return np.linalg.norm(rest - base @ c, axis=1).max(), [tuple(p), tuple(q - c[0] - c[1]), tuple(c[0]), tuple(c[1])]
    out, a = [], 0
    while a < n:
        lo, hi, best = a + 1, a + 2, piece(a, a + 1)[1]
        while hi <= n and (r := piece(a, hi))[0] <= tol:           # 두 배씩 늘리고
            lo, best, hi = hi, r[1], a + (hi - a) * 2
        hi = min(hi, n + 1)
        while hi - lo > 1:                                          # 사이를 좁힌다
            mid = (lo + hi) // 2
            r = piece(a, mid)
            if r[0] <= tol:
                lo, best = mid, r[1]
            else:
                hi = mid
        out.append((a, best))
        a = lo
    return out


def clip(parent, R, T, spread):
    """parent = 한 사람의 뼈 어미(순서대로), R·T = sample의 답, spread = 뼈마다 붙은 점까지의 거리(cm) -> G2A"""
    frames, figs, bones = R.shape[:3]
    out = [g2a.Bone(i, i, [g2a.Track(0, [0], [(0,) * 4]), g2a.Track(1, [0], [(0,) * 4])]) for i in range(1, ROOT_BONES)]
    for i in range(figs):
        lr, lt = [], []
        for b in range(bones):
            par, r, t = parent[b], R[:, i, b], T[:, i, b]
            if par >= 0:
                q = R[:, i, par].transpose(0, 2, 1)
                r, t = q @ r, np.einsum('nij,nj->ni', q, t - T[:, i, par])
            lr.append(r), lt.append(t)
        reach = list(spread)                      # 아래 뼈에 붙은 점까지(날아가는 화살처럼 멀어지는 것도 넣는다)
        for b in reversed(range(bones)):
            if parent[b] >= 0:
                reach[parent[b]] = max(reach[parent[b]], np.linalg.norm(lt[b], axis=1).max() + reach[b])
        for b in range(bones):
            tr = []
            for ch, v, tol in ((0, rotvecs(lr[b]), SKIN_TOL / max(reach[b], 10)), (1, lt[b], POS_TOL)):
                seg = fit(v, tol)
                k = g2a.Track(ch, [s[0] for s in seg], [None] * len(seg))
                for j, s in enumerate(seg):
                    k.set_coeffs(j, s[1])
                tr.append(k)
            n = ROOT_BONES + i * bones + b
            out.append(g2a.Bone(n, n, tr))
    return g2a.Anim(b'0500', 60.0, frames - 1, out)


# ---------------------------------------------------------------- G1M
def write(nu: bytes, joints, pieces, palettes) -> bytes:
    """joints = [(어미, 세계 자리)](0..2번 포함), pieces = [(점, 번호, 뼈 묶음)] 셋, palettes = [[뼈 번호]]"""
    head, ch = G.chunks(nu)
    d = dict(ch)
    nb, ni = len(joints), len(joints) - 2             # 역행렬: 2번 몸부터 모든 뼈
    row = lambda v: struct.pack('<%dI' % len(v), *v)
    f = bytearray(d['G1MF'])
    total = sum(len(p) for p in palettes)
    for k, v in {1: nb, 3: ni, 10: PIECES, 11: PIECES, 12: PIECES, 13: len(palettes), 14: total, 15: PIECES, 16: PIECES, 17: PIECES, 19: PIECES, 20: PIECES, 31: nb}.items():
        struct.pack_into('<I', f, 12 + 4 * k, v)
    ms = bytearray(d['G1MS'][:28])
    at = (28 + 2 * nb + 4) & ~3
    struct.pack_into('<I', ms, 12, at)
    struct.pack_into('<2H', ms, 20, nb, nb)
    ms += struct.pack('<%dH' % (nb + 1), *range(nb), nb - 1)      # 번호 표 뒤의 한 칸 = 마지막 뼈. 게임(D89DE0)은 이 번호까지만 지도 위로 옮긴다(0이면 첫 뼈뿐, 2026-12-28)
    ms += bytes(at - len(ms))
    for par, pos in joints:
        rel = np.array(pos) - (np.array(joints[par][1]) if par >= 0 else 0)
        ms += struct.pack('<3fi4f4f', 1, 1, 1, par, 0, 0, 0, 1, *rel, 1)
    struct.pack_into('<I', ms, 8, len(ms))
    mm = bytearray(d['G1MM'][:16])
    struct.pack_into('<I', mm, 12, ni)
    for _, pos in joints[2:]:
        m = np.eye(4)
        m[:3, 3] = -np.array(pos)
        mm += m.T.astype('<f4').tobytes()
    struct.pack_into('<I', mm, 8, len(mm))
    gh, secs = G.sections(d['G1MG'])
    old = {t: x for t, _, x in secs}
    one = len(old[0x10005]) // 21
    subs0 = [struct.unpack_from('<14I', old[0x10008], 56 * i) for i in range(21)]
    vb = ib = sb = b''
    for k, (v, i, pal) in enumerate(pieces):
        assert len(v) < 65536 and len(v) and len(i) and i.max() < len(v)
        vb += struct.pack('<4I', 0, 56, len(v), 0) + v.tobytes()
        ib += struct.pack('<3I', len(i), 16, 0) + i.astype('<u2').tobytes() + bytes(-2 * len(i) % 4)
        s = list(next(x for x in subs0 if x[6] == k))              # 재질 k를 쓰는 누선 조각
        s[1] = s[7] = k
        s[2] = pal
        s[10:14] = [0, len(v), 0, len(i)]
        sb += row(s)
    x9 = bytearray(old[0x10009][:36])
    struct.pack_into('<I', x9, 12, PIECES)
    struct.pack_into('<I', x9, 24, ni)
    assert len(old[0x10009]) == 36 + 32 * 21
    x9 += old[0x10009][36:36 + 32 * PIECES]
    pal = b''.join(row([len(p)]) + b''.join(row([b - 2, 0, b]) for b in p) for p in palettes)
    new = {0x10004: (PIECES, vb), 0x10005: (PIECES, old[0x10005][:one * PIECES]), 0x10006: (len(palettes), pal), 0x10007: (PIECES, ib), 0x10008: (PIECES, sb), 0x10009: (1, bytes(x9))}
    secs = [(t, *new.get(t, (c, x))) for t, c, x in secs]
    gh = bytearray(gh)
    P = np.concatenate([v['pos'] for v, _, _ in pieces])
    struct.pack_into('<6f', gh, 20, *P.min(0), *P.max(0))
    put = {'G1MF': bytes(f), 'G1MS': bytes(ms), 'G1MM': bytes(mm), 'G1MG': G.join_sections(bytes(gh), secs)}
    return G.join(head, [(n, put.get(n, c)) for n, c in ch])


def build(nu: bytes, unit: str, path):
    """(G1M, {동작 번호: G2A}, 검사에 쓸 것)"""
    d = np.load(path)
    names, parent = [str(x) for x in d['names']], [int(x) for x in d['parent']]
    od = order(parent)
    new = {b: i for i, b in enumerate(od)}
    names, par = [names[b] for b in od], [new[parent[b]] if parent[b] >= 0 else -1 for b in od]
    size, figs = figures(unit)
    nb = len(names)
    piv = d['pivot'].astype(float)[od]
    vert, tri = corners(d)
    bone = np.array([new[int(b)] for b in vert[:, 12]])
    joints = [(-1, (0., 0, 0)), (0, (0., 0, 0)), (1, (0., 0, 0))]
    parts, palettes = [], []
    per = min(len(figs), MAX_PALETTE // nb)            # 뼈 묶음 하나에 담는 사람
    groups = [list(range(len(figs)))[k:k + per] for k in range(0, len(figs), per)]
    if len(groups) > PIECES:
        raise ValueError('%s: 뼈 %d x %d명은 뼈 묶음 %d개에 못 담는다' % (unit, nb, len(figs), PIECES))
    for i, (x, y, _) in enumerate(figs):
        off = np.array([x, y, 0.])
        for b in range(nb):
            joints.append((ROOT_BONES + i * nb + par[b] if par[b] >= 0 else 2, tuple(AXES @ (piv[b] * size + off) * 100)))
    for g in groups:
        vs, ts = [], []
        for j, i in enumerate(g):
            v = np.zeros(len(vert), G.VERT)
            v['pos'] = (vert[:, :3] * size + [figs[i][0], figs[i][1], 0]) @ AXES.T * 100
            v['w'], v['nrm'], v['uv'], v['tan'], v['sgn'] = 1, vert[:, 3:6] @ AXES.T, np.stack([vert[:, 6], 1 - vert[:, 7]], 1), vert[:, 8:11] @ AXES.T, vert[:, 11]
            v['bone'][:, 0] = (j * nb + bone) * 3
            vs.append(v)
            ts.append(tri + j * len(vert))
        parts.append((np.concatenate(vs), np.concatenate(ts)))
        palettes.append([ROOT_BONES + i * nb + b for i in g for b in range(nb)])
    pieces = []
    share = [PIECES // len(groups) + (k < PIECES % len(groups)) for k in range(len(groups))]
    for k, (v, t) in enumerate(parts):
        for s in np.array_split(t, share[k]):
            ids, inv = np.unique(s, return_inverse=True)
            pieces.append((v[ids], inv.reshape(-1), k))
    g1m = write(nu, joints, pieces, palettes)
    pts = [vert[bone == b][:, :3] for b in range(nb)]
    spread = [np.linalg.norm(pts[b] - piv[b], axis=1).max() * 100 * size if len(pts[b]) else 0. for b in range(nb)]
    play = motion.Player(unit, path)
    want, clips = {}, {}
    for m in motion.FRAMES:
        R, T = sample(unit, play, names, m, figs, size)
        want[m] = R, T
        clips[m] = g2a.build(clip(par, R, T, spread))
    return g1m, clips, dict(want=want, joints=joints, figs=figs, bones=nb, names=names, triangles=len(tri) * len(figs))
