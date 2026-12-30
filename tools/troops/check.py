"""모든 부대의 네 동작을 60분의 1초마다 재서 흠을 찾는다: check.py [부대...]. 흠이 있으면 1로 끝난다.
땅속 = 가장 깊이 묻힌 깊이(m), 튐 = 한 장 사이에 한 점이 움직인 가장 먼 거리(m, 쏜 것은 빼고), 이음 = 처음과 끝의 차이, 뜸 = 무너진 끝에 땅에 닿지 않은 뼈"""
import sys

import numpy as np

import motion
from carve import ROOT

SHOT = ('arrow', 'rocket')
bad = 0
for u in sys.argv[1:] or sorted(motion.UNITS):
    f = ROOT / '모델2' / f'{u}.npz'; d = np.load(f); n = [str(x) for x in d['names']]; P, B = d['pos'].astype(float), d['bone']
    play = motion.Player(u, f); shot = SHOT + (('lance',) if motion.UNITS[u] is motion.archer else ())
    keep = np.array([n[b] not in shot for b in B]); turn = np.array([not n[b].startswith('wheel') for b in B[keep]]); out, msg = [], []
    for m, N in motion.FRAMES.items():
        A = []
        for k in range(N + 1):
            W = play(m, k / N)[1]
            R = np.array([W[x][0] for x in n]); T = np.array([W[x][1] for x in n])
            A.append(np.einsum('nij,nj->ni', R[B], P) + T[B])
        A = np.array(A)[:, keep]; low = A[..., 2].min(); k0 = int(A[..., 2].min(1).argmin()); jump = np.linalg.norm(np.diff(A, axis=0), axis=2).max(); loop = np.linalg.norm(A[0] - A[-1], axis=1)[turn].max()   # 바퀴는 살 간격만큼 돌아 그림이 이어진다
        out.append(f'{motion.NAMES[m]} 땅속 {-low:.2f}@{k0} 튐 {jump:.2f} 이음 {loop:.2f}')
        if low < -(.50 if m < 3 else 1.3): msg.append(f'{m} 묻힘 {-low:.2f}@{k0}/{n[B[keep][A[k0][:, 2].argmin()]]}')
        if jump > (2.0 if m > 1 else .75): msg.append(f'{m} 튐 {jump:.2f}')
        if m < 3 and loop > .02: msg.append(f'{m} 이음 {loop:.2f}')
        if m == 3 and A[-1][:, 2].max() > .72 * P[:, 2].max(): msg.append(f'덜 무너짐 {A[-1][:, 2].max():.1f}/{P[:, 2].max():.1f}')
    im = f.with_suffix('.png').stat().st_size
    print(f'{u:12s} 면 {len(d["tri"])} 점 {len(P)} 뼈 {len(n)} 높이 {P[:, 2].max():.1f} | ' + ' | '.join(out) + (f'  <<< {"; ".join(msg)}' if msg else ''))
    bad += bool(msg)
print('흠 있는 부대', bad); sys.exit(bad > 0)
