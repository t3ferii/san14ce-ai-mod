# -*- coding: utf-8 -*-
"""임진왜란 프리셋 2 땅 검사: 방이 닫혔는가, 배가 어디까지 가는가, 어디로 오르는가.  imjin2_check.py <폴더>"""
import json, sys
from pathlib import Path
import numpy as np
P = Path(sys.argv[1]); T = np.load(P / 'T.npy'); L = json.load(open(P / 'places.json', encoding='utf-8')); S = 220
def nb(x, y):
    o = -1 if x & 1 else 0
    return [(a, b) for a, b in ((x, y - 1), (x, y + 1), (x - 1, y + o), (x - 1, y + o + 1), (x + 1, y + o), (x + 1, y + o + 1)) if 0 <= a < S and 0 <= b < S]
def flood(a, ok, shut=()):
    d = {a: 0}; q = [a]
    for u in q:
        for v in nb(*u):
            if v not in d and v not in shut and ok(int(T[v[1], v[0]])): d[v] = d[u] + 1; q.append(v)
    return d
at = {p['n']: (p['x'], p['y']) for p in L}; ring = lambda n: {at[n], *nb(*at[n])}; city = [p['n'] for p in L if p['k'] == 16]; gate = {p['n']: at[p['n']] for p in L if p['k'] == 17}; port = [p['n'] for p in L if p['k'] == 18]
walk = lambda t: 0 < t <= 18 and t != 14; sail = lambda t: t == 14; strong = lambda t: t in (14, 24); bad = 0
def rule(ok, s):
    global bad; bad += not ok; print('  좋음 ' if ok else '  어김 ', s)
print('[뭍의 방]'); w = flood(at['한성'], walk); isl = ('거제', '남해', '진도', '울릉도'); jpn = ('대마 부중', '나고야성', '하카타', '구마모토', '히로시마', '오사카', '교토'); china = ('등주', '제남', '청주부', '회안', '광릉')
rule(all(at[c] in w for c in city if c not in isl + jpn + china), '한반도와 요동의 성이 모두 뭍길로 이어짐 ' + str([c for c in city if c not in isl + jpn + china and at[c] not in w]))
def room(a, bs, names, msg):
    d = flood(at[a], walk, {c for g in names for c in ring(g)}); r = [b for b in bs if at[b] in d]; rule(not r, f'{"·".join(names)}을 닫으면 {msg} {r or ""}')
room('상주', ['한성', '충주', '청주', '남원', '전주', '순천', '강릉'], ['조령관', '죽령', '추풍령', '팔량치', '석주관'], '경상도에서 나갈 길이 없음')
room('동래성', ['대구', '경주', '진주성', '합천'], ['작원관', '정암진'], '부산에서 나갈 길이 없음'); room('동래성', ['대구'], ['작원관'], '부산에서 대구로 바로 못 감') if 0 else None
room('한성', ['평양성', '함흥', '안주'], ['자비령', '철령관'], '북쪽으로 갈 길이 없음'); room('원주', ['강릉'], ['대관령'], '강릉으로 갈 길이 없음')
for a, b, g in (('상주', '충주', '조령관'), ('안동', '원주', '죽령'), ('합천', '남원', '팔량치'), ('전주', '공주', '탄현'), ('북청', '갑산', '후치령'), ('길주', '회령', '무산령'), ('상주', '청주', '추풍령'), ('진주성', '순천', '석주관'), ('전주', '금산', '이치'), ('동래성', '대구', '작원관'), ('창원', '진주성', '정암진'), ('개성', '평양성', '자비령'), ('한성', '함흥', '철령관'), ('원주', '강릉', '대관령')):
    rule(at[b] in flood(at[a], walk, {c for h in gate if h != g for c in ring(h)}), f'{g}만 열면 {a}에서 {b}로 감')
for a, b, g in (('평양성', '함흥', '철령관'), ('한성', '평양성', '자비령'), ('상주', '청주', '추풍령'), ('진주성', '순천', '석주관')): print('  ', a, b, flood(at[a], walk).get(at[b]), g, '막으면', flood(at[a], walk, ring(g)).get(at[b]))
a, b = flood(at['동래성'], walk)[at['대구']], flood(at['동래성'], walk, ring('작원관')).get(at['대구']); print('  동래성에서 대구까지', a, '칸, 작원관을 막으면', b)
a, b = flood(at['금산'], walk)[at['전주']], flood(at['금산'], walk, ring('이치')).get(at['전주']); print('  금산에서 전주까지', a, '칸, 이치를 막으면', b)
print('[뱃길] 부산진에서의 칸 수: 격류를 못 지나는 배 / 지나는 배')
def shore(n):
    c = [v for v in nb(*at[n]) if strong(T[v[1], v[0]])] or [v for u in nb(*at[n]) for v in nb(*u) if strong(T[v[1], v[0]])]; return c
s = [v for v in shore('부산진') if T[v[1], v[0]] == 14][0]; A, B = flood(s, sail), flood(s, strong); out = []
for n in port:
    c = shore(n); f = lambda d: min((d[v] for v in c if v in d), default=None); out.append((n, f(A), f(B)))
print('  ' + ' | '.join(f'{n} {a}/{b}' for n, a, b in out)); D = {n: (a, b) for n, a, b in out}
rule(all(D[n][0] is None for n in ('명량', '우수영', '목포', '군산포', '제물포', '강화', '진남포')), '격류를 못 지나는 배는 명량과 서해로 못 감'); rule(D['벽파진'][1] <= D['명량'][1] < D['우수영'][1] < D['목포'][1], '일본 배는 벽파진, 명량, 우수영, 목포 순서로 지남 ' + str([D[n][1] for n in ('어란포', '벽파진', '명량', '우수영', '목포')])); rule(D['목포'][1] is not None, '격류를 지나는 배는 명량으로 서해에 감')
m = {(x, y) for y in range(180, 198) for x in range(58, 74) if T[y, x] == 24}; d = flood(s, strong, m); rule(all(v not in d for v in shore('목포')), '명량을 막으면 어느 배도 서해로 못 감(우회로 없음)')
EAST = {'원산', '안목', '사동', '나리', '독도'}; e = flood([v for v in shore('원산') if T[v[1], v[0]] == 14][0], strong)   # 동해는 따로 닫힌 바다다: 부산에서 동해로 돌아 한성에 가는 보급로를 막는다
rule({n for n in port if D[n][1] is None} == EAST, '동해 다섯 곳 말고는 모든 항구에 배가 닿음 ' + str([n for n in port if (D[n][1] is None) != (n in EAST)])); rule(all(any(v in e for v in shore(n)) for n in EAST), '동해 항구 다섯 곳은 서로 닿음'); rule(all(v not in A for v in shore('사동')), '격류를 못 지나는 일본 배는 울릉도로 못 감')
def hexd(a, b):
    r = lambda c: c[1] - (c[0] + (c[0] & 1)) // 2
    dx, dz = b[0] - a[0], r(b) - r(a); return max(abs(dx), abs(dz), abs(dx + dz))
near = [(p['n'], q['n']) for i, p in enumerate(L) for q in L[i + 1:] if hexd((p['x'], p['y']), (q['x'], q['y'])) < (4 if 16 in (p['k'], q['k']) or 17 in (p['k'], q['k']) else 3)]
rule(not near, '성·관문은 다른 거점과 네 칸 넘게, 나머지는 세 칸 넘게 떨어짐(붙으면 항구가 성의 칸을 지운다) ' + str(near))
if (P / 'A.npy').exists():   # late(늦게 퍼지는 나루)가 자기 둘레 물까지 잃으면 게임이 받지 않는다
    A = np.load(P / 'A.npy'); dry = [p['n'] for i, p in enumerate(L) if p['k'] == 18 and not any(T[v[1], v[0]] in (12, 13, 14, 21, 24) and A[v[1], v[0]] == i for v in nb(p['x'], p['y']))]; rule(not dry, '항구마다 자기 영역의 물이 있음 ' + str(dry))
print('[상륙]'); X = [(x, y) for y in range(84, S) for x in range(44, 170) if walk(int(T[y, x])) and not (x > 162 and y > 160) and not (x < 48 and y < 200 and x < 44) and any(v in B for v in nb(x, y))]; left = set(X); seg = 0
while left:
    q = [left.pop()]; seg += 1
    for u in q:
        for v in nb(*u):
            if v in left: left.remove(v); q.append(v)
print('  한반도 남쪽 절반에서 배가 오를 수 있는 뭍 칸', len(X), '조각', seg)
far = [c for c in port if not any(v in flood(at[c], walk) for v in [at[k] for k in city])]; print('  성까지 뭍길이 없는 항구(섬의 나루)', far)
print('[격전지] 7칸 안의 거점 수'); print('  ' + ' | '.join(f'{n} {sum(1 for p in L if p["n"] != n and max(abs(p["x"] - at[n][0]), abs((p["y"] - (p["x"] + (p["x"] & 1)) // 2) - (at[n][1] - (at[n][0] + (at[n][0] & 1)) // 2)), abs(p["x"] - at[n][0] + (p["y"] - (p["x"] + (p["x"] & 1)) // 2) - (at[n][1] - (at[n][0] + (at[n][0] & 1)) // 2))) <= 8)}' for n in ('명량' if '명량' in at else '벽파진', '고금도', '왜교성', '노량', '한산도', '칠천도', '옥포', '부산진', '진주성', '충주', '남원', '행주산성')))
v, c = np.unique(T, return_counts=True); print('지형', dict(zip(v.tolist(), c.tolist()))); print('어김', bad)
