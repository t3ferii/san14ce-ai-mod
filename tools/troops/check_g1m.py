"""육지 부대의 게임 파일 검사: 쓴 G1M과 G2A를 되읽어 모든 장에서 점을 움직이고, 만들 때 뜻한 자리와 견준다.

  uv run --no-project --with numpy --with pillow python -X utf8 tools/troops/check_g1m.py [부대...]
"""
import sys
import time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import g1m_troop as T  # noqa: E402
from g1m_troop import G, g2a, motion  # noqa: E402

DATA = Path('C:/SAN14Dev/육지부대_모델/모델2')
SHOT = ('arrow', 'rocket')                         # 쏜 것은 제자리로 한 장 만에 돌아간다(일부러)
LIMIT = 2.0                                       # cm. 부대의 키는 사람 셋이 300~400


def same_roundtrip(nu):
    head, ch = G.chunks(nu)
    gh, secs = G.sections(dict(ch)['G1MG'])
    assert G.join(head, [(n, G.join_sections(gh, secs) if n == 'G1MG' else c) for n, c in ch]) == nu
    # 뼈·역행렬·묶음까지 우리 순서로 다시 써도 같은가
    import struct
    ms = dict(ch)['G1MS']
    n = struct.unpack_from('<H', ms, 20)[0]
    assert last_bone(nu) == (n, n - 1)
    assert struct.unpack_from('<I', ms, 12)[0] == (28 + 2 * n + 4) & ~3 and len(ms) == ((28 + 2 * n + 4) & ~3) + 48 * n


def last_bone(b):
    """게임이 지도 위로 옮기는 마지막 뼈(D89DE0): G1MS 번호 표 바로 뒤의 칸"""
    import struct
    ms = dict(G.chunks(b)[1])['G1MS']
    n, m, levels = struct.unpack_from('<3H', ms, 20)
    return n, struct.unpack_from('<H', ms, 28 + 2 * m)[0] if levels == 1 else -1


def one(job):
    nu, u = job
    t0 = time.time()
    b, clips, w = T.build(nu, u, DATA / f'{u}.npz')
    sk, inv = G.skeleton(b), G.inverse_binds(b)
    ms, pal = G.read_mesh(b)
    nb, out, bad = w['bones'], [], []
    n, last = last_bone(b)
    if last != n - 1: bad.append('지도 위로 옮기는 뼈가 %d까지(뼈 %d)' % (last, n))
    bind = G.world(sk)
    for p in pal:
        for i, _, k in p:
            if np.abs(bind[k] @ inv[i] - np.eye(4)).max() > 1e-3:
                bad.append('역행렬 %d' % k)
    bone = np.concatenate([np.array([pal[s[2]][q][2] for q in v['bone'][:, 0] // 3]) for s, v, _ in ms])
    pos = np.concatenate([v['pos'].astype(float) for _, v, _ in ms])
    nrm = np.concatenate([v['nrm'] for _, v, _ in ms])
    # 면의 앞뒤와 법선이 같은 쪽인가
    flip = tot = 0
    for s, v, i in ms:
        t = i.reshape(-1, 3).astype(int)
        assert t.max() < len(v)
        q = v['pos'].astype(float)[t]
        fn = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
        flip += ((fn * v['nrm'][t].sum(1)).sum(1) < 0).sum(); tot += len(t)
    if flip > tot * .01: bad.append('뒤집힌 면 %d/%d' % (flip, tot))
    if not np.isfinite(pos).all() or np.abs(np.linalg.norm(nrm, axis=1) - 1).max() > .01: bad.append('법선')
    f0 = (bone - 3) // nb, (bone - 3) % nb
    joint = np.array([j[1] for j in w['joints']])
    local = pos - joint[bone]
    shot = SHOT + (('lance',) if motion.UNITS[u] is motion.archer else ())
    body = np.array([w['names'][k] not in shot for k in f0[1]])
    for m, data in clips.items():
        a = g2a.parse(data)
        assert g2a.build(a) == data
        R, X = w['want'][m]
        keys = sum(len(t.keys) for x in a.bones for t in x.tracks)
        worst = (0, 0)
        half = 0
        for k in range(a.frames + 1):
            W = np.array(G.world(sk, a, k))
            M = W[bone]
            got = np.einsum('nij,nj->ni', M[:, :3, :3], local) + M[:, :3, 3]
            want = np.einsum('nij,nj->ni', R[k][f0], local) + X[k][f0]
            e = np.linalg.norm(got - want, axis=1).max()
            worst = max(worst, (e, k))
            if k < a.frames:                      # 장 사이: 두 장의 가운데에서 크게 벗어나면 돌림이 튄 것
                W2 = np.array(G.world(sk, a, k + .5))[bone]
                mid = np.einsum('nij,nj->ni', W2[:, :3, :3], local) + W2[:, :3, 3]
                nxt = np.einsum('nij,nj->ni', R[k + 1][f0], local) + X[k + 1][f0]
                over = np.linalg.norm(mid - (want + nxt) / 2, axis=1) - .5 * np.linalg.norm(nxt - want, axis=1)
                half = max(half, over[body].max())
        out.append('%s %d장 키 %d %.0fKB 벗어남 %.2f@%d 사이 %.1f' % (motion.NAMES[m], a.frames, keys, len(data) / 1024, *worst, half))
        if worst[0] > LIMIT: bad.append('%d 벗어남 %.2f@%d' % (m, *worst))
        if half > 8: bad.append('%d 장 사이 %.1f' % (m, half))
    return '%-11s 뼈 %d x %d = %d 점 %d 면 %d G1M %.0fKB 동작 %.0fKB %.0f초 | %s%s' % (
        u, nb, len(w['figs']), nb * len(w['figs']) + 3, len(pos), w['triangles'], len(b) / 1024, sum(map(len, clips.values())) / 1024, time.time() - t0, ' | '.join(out), '  <<< ' + '; '.join(bad) if bad else ''), bool(bad)


if __name__ == '__main__':
    import shipbind
    nu = shipbind.sources()['g1m']
    same_roundtrip(nu)
    print('누선 왕복 같음')
    jobs = [(nu, u) for u in sys.argv[1:] or sorted(motion.UNITS)]
    n = 0
    with ProcessPoolExecutor(min(4, len(jobs))) as ex:
        for line, b in ex.map(one, jobs):
            print(line, flush=True); n += b
    print('흠 있는 부대', n)
    sys.exit(n > 0)
