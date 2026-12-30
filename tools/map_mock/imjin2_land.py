# -*- coding: utf-8 -*-
"""임진왜란 프리셋 2의 칸 지형: 산줄기·강·물목·상륙지(imjin1226). build_imjin2.py가 쓴 fine.npz를 읽는다.
  uv run --no-project --with basemap-data --with numpy --with scipy --with pillow python -X utf8 tools/map_mock/imjin2_land.py <폴더>"""
import heapq, json, sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage as nd
from scipy.spatial import cKDTree
import mpl_toolkits.basemap_data as bd
Image.MAX_IMAGE_PIXELS = None
OUT = Path(sys.argv[1]); D = Path(list(bd.__path__)[0]); S, F, N = 220, 6, 48400
Z = np.load(OUT / 'fine.npz')
FLAT, ROAD, SAND, MARSH, WOOD, LOW, MID, HIGH, PASS, FORD, RIVER, SEA = 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 14
CRAG, CLIFF, RAPID, TORRENT = 19, 20, 21, 24   # 험산 절벽 급류(막힘) 격류(몽충·누선만)
def pool(a, how=np.mean):
    out = np.zeros((S, S))
    for x in range(S):
        c = np.pad(a[:, x * F:(x + 1) * F].astype(float), ((0, F), (0, 0)), mode='edge'); o = F // 2 if x % 2 == 0 else 0
        out[:, x] = how(c[o:o + S * F].reshape(S, F * F), axis=1)
    return out
names = Z['names']; iso = pool(names > 0) >= .5; land = (pool(Z['land']) >= .5) | iso
iid = np.zeros((S, S), int)
for k in np.unique(names)[1:]: iid[(pool(names == k) > .3)] = k
lon, lat, jp = pool(Z['lon']), pool(Z['lat']), pool(Z['jp']) > .5
yy, xx = np.mgrid[0:S, 0:S]; half = np.where(xx % 2 == 0, .5, 0.)
rng = np.random.default_rng(1592); noise = lambda s: (lambda a: (a - a.mean()) / a.std())(nd.gaussian_filter(rng.standard_normal((S, S)), s)); N1, N3, N8 = noise(1), noise(2.2), noise(6)
def oval(x, y, rx, ry, e=.16): return ((xx - x) / rx) ** 2 + ((yy + half - y) / ry) ** 2 < 1 + N3 * e
# 땅 다듬기(칸 좌표): 거점이 설 섬과 곶은 넓히고, 배가 다닐 물길은 판다. 섬 번호를 주면 그 섬으로 친다
for x, y, rx, ry in ((201, 197, 5, 3), (190, 195, 8, 1.7), (199, 196, 4, 1.6), (211, 177, 5, 2.6), (76, 92, 5, 1.9), (62, 167, 2.4, 1.6), (63, 154, 2.6, 1.5), (60, 138, 2.2, 1.6), (161, 172, 2.4, 5)): land &= ~(oval(x, y, rx, ry) & ~iso)
for x, y, rx, ry in ((107, 179, 5.6, 7), (59, 160, 3.4, 4), (59, 146, 3, 3), (61, 131, 3.4, 3), (96, 183, 5.5, 5), (210, 170, 5, 4), (193, 214, 7, 7), (137, 170, 4, 5), (140.5, 173, 3.6, 4), (118, 162, 5, 3.4), (65.5, 185.5, 3.4, 2.4), (72, 187, 4, 3), (77, 87, 5, 3)): land |= oval(x, y, rx, ry)
for k, x, y, rx, ry in ((7, 153, 178, 5.6, 8), (5, 111.5, 194, 2.8, 2.6), (3, 87.5, 197, 3, 3), (24, 148.5, 168.5, 1.9, 1.7), (2, 78, 201, 3.6, 2.6), (25, 48, 183, 2, 2), (26, 50, 168, 1.8, 2.2), (4, 97, 196, 3.4, 2.4), (1, 55, 190.5, 5.6, 6.4), (1, 59, 189.5, 3.4, 2.4), (6, 121, 172, 3, 4.2), (6, 123, 181, 5, 7)): m = oval(x, y, rx, ry); iso |= m; iid[m] = k
land |= iso
def nb(x, y):
    o = -1 if x & 1 else 0
    return [(a, b) for a, b in ((x, y - 1), (x, y + 1), (x - 1, y + o), (x - 1, y + o + 1), (x + 1, y + o), (x + 1, y + o + 1)) if 0 <= a < S and 0 <= b < S]
def dist(a, b):
    r = lambda p: p[1] - ((p[0] + (p[0] & 1)) >> 1); p, q = a[0] - b[0], r(a) - r(b); return max(abs(p), abs(q), abs(p + q))
grid = {False: None, True: None}
for w in grid: grid[w] = (cKDTree(np.c_[lon[jp == w] * .8, lat[jp == w]]), np.argwhere(jp == w))
def cell(a, b, w=False):
    t, i = grid[w]; r = i[t.query([a * .8, b])[1]]; return int(r[1]), int(r[0])

# ── 땅의 갈래: 음영의 흩어짐(험한 정도) ──
sr = np.asarray(Image.open(D / 'shadedrelief.jpg').convert('L'), np.float32); h, w = sr.shape
r, c = ((90 - lat) / 180 * h).astype(int), ((lon + 180) / 360 * w).astype(int); y0, y1, x0, x1 = r.min() - 12, r.max() + 12, c.min() - 12, c.max() + 12; sr = sr[y0:y1, x0:x1]
mu = nd.uniform_filter(sr, 7); rug = np.sqrt(np.maximum(nd.uniform_filter(sr * sr, 7) - mu * mu, 0))[r - y0, c - x0]
T = np.full((S, S), SEA, np.uint8); T[land] = FLAT; rl = rug / np.quantile(rug[land], .9) + N3 * .1 + N1 * .05
for q, t in ((.50, LOW), (.66, MID), (.84, HIGH)): T[land & (rl > np.quantile(rl[land], q))] = t
flat = T == FLAT; T[flat & (N3 > .75)] = WOOD
def line(pts, wid, t, on=None, w=False, cells=False):   # 경위도 또는 칸으로 적은 줄을 폭만큼 칠한다
    P = [tuple(map(float, p.split())) for p in pts.split('/')]; P = [p if cells else cell(*p, w) for p in P]; hit = []
    for a, b in zip(P, P[1:]):
        for u in np.linspace(0, 1, 90):
            x, y = a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u; m = ((xx - x) * .866) ** 2 + (yy + half - .25 - y) ** 2 < (wid + N3 * .35) ** 2
            if on is not None: m = m & on
            T[m] = t; hit.append((x, y))
    return hit
ok = land & ~iso; walls = np.zeros((S, S), bool)
def path(P):   # 칸 좌표의 꺾은선을 끊김 없이 이어진 칸으로 바꾼다
    out = []
    for a, b in zip(P, P[1:]):
        for u in np.linspace(0, 1, max(2, dist(tuple(map(int, map(round, a))), tuple(map(int, map(round, b)))) * 4)):
            X, Y = a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u; X = int(round(X)); Y = int(round(Y - (.25 if X % 2 == 0 else -.25))); q = (min(max(X, 0), S - 1), min(max(Y, 0), S - 1))
            if out and out[-1] != q and q not in nb(*out[-1]): out.append(min(nb(*out[-1]), key=lambda c: dist(c, q)))
            if not out or out[-1] != q: out.append(q)
    return out
def xy(s): return [tuple(map(float, p.split())) for p in s.split('/')]
# 강을 먼저 새긴다
RIV = [l.split(',') for l in (Path(__file__).parent / 'places.txt').read_text(encoding='utf-8').splitlines() if l.startswith('kr,') and ',강,' in l]
OWN = {'한강': '126 91/117 92/110 91/105 86/100 84/94 85/88 88/83 89/79 91', '임진강': '101 69/92 73/84 77/77 80/72 81', '남강': '113 147/116 154/121 157/127 156/131 153/137 151/143 146/147 143'}
RIV += [['kr', '남강', '', '강']]
for v in RIV:
    P = xy(OWN[v[1]]) if v[1] in OWN else [cell(*map(float, p.split())) for p in ','.join(v[2:]).split(',,강')[0].split('/')]; Q = [P[0]]
    for k, (a, b) in enumerate(zip(P, P[1:])):   # 물굽이
        L = np.hypot(b[0] - a[0], b[1] - a[1]) or 1
        for u in (.33, .67, 1.): e = np.sin(u * np.pi) * (1.6 if (k + int(u * 3)) % 2 else -1.6) * min(1, L / 12); Q.append((a[0] + (b[0] - a[0]) * u - (b[1] - a[1]) / L * e, a[1] + (b[1] - a[1]) * u + (b[0] - a[0]) / L * e))
    for x, y in path(Q):
        if land[y, x]: T[y, x] = RIVER
# ── 산줄기 = 방의 벽 ── 이어진 험산이라 관문 말고는 넘지 못한다. 강과 만나면 급류 협곡이다. (칸 좌표)
RIDGE = {
 '낭림': '103 26/101 36/98 44/97 50/103 56/112 60', '태백': '112 60/119 66/126 73/133 80/139 87/143 94/148 100', '울진 벼랑': '148 100/154 104/161 108', '금강산': '119 66/123 65/128 63', '소백': '148 100/138 100/129 99/121 101/114 104/111 112/110 121/109 130/108 138/109 145/112 150',
 '백운산': '112 150/113 157/114 163/114 169', '멸악산': '36 69/46 67/56 65/66 65/78 66/90 64/100 62/112 60', '영남 알프스': '170 134/163 135/156 136/149 138/142 139/136 141/131 146/131 153/132 160/131 166',
 '노령': '109 128/103 130/97 129/93 126/90 121', '함경산맥': '112 24/122 25/131 24/139 22/147 18/153 15', '금남': '69 129/78 129/84 129/92 129/98 130', '장백산맥': '70 17/84 14/98 13/112 14/124 14', '천산': '16 41/22 35/30 29/38 24',
 '월출산': '59 180/63 178/67 174/71 171/76 171/82 170/87 168/90 167'}   # 해남반도를 닫는다: 배가 회령포에 내려 뭍으로 목포에 가면 명량을 건너뛴다
for n, s in RIDGE.items():
    P = path(xy(s)); w = {'영남 알프스': 1.9, '노령': 1.6, '멸악산': 1.8, '백운산': 1.7, '월출산': 1.3, '울진 벼랑': 1.6, '금강산': 1.8}.get(n, 2.7)
    for x, y in P: m = ((xx - x) * .866) ** 2 + (yy + half - y - (.5 if x % 2 == 0 else 0)) ** 2 < (w + N3 * .7) ** 2; T[m & ok & ~np.isin(T, (RIVER, CRAG))] = HIGH
    for x, y in P:
        m = ((xx - x) * .866) ** 2 + (yy + half - y - (.5 if x % 2 == 0 else 0)) ** 2 < (w * .32 + N1 * .45) ** 2; T[m & ok & (T == HIGH)] = CRAG
        if ok[y, x]: T[y, x] = RAPID if T[y, x] == RIVER else CRAG; walls[y, x] = True
for s in ('187 170/191 166/198 160/205 154/211 148', '198 208/203 209/206 212'): 
    for x, y in path(xy(s)): m = ((xx - x) * .866) ** 2 + (yy - y) ** 2 < (1.6 + N3 * .6) ** 2; T[m & land & (T != RIVER)] = HIGH
# 요하 하구의 늪
T[(((xx - 17) / 4) ** 2 + ((yy - 27) / 6) ** 2 < 1 + N3 * .3) & land] = MARSH

# ── 바다의 방 ── 급류와 바위섬이 벽, 격류가 문이다(몽충·누선만 지난다)
sea = lambda: T == SEA
def blot(x, y, rx, ry, t, on): T[(((xx - x) / rx) ** 2 + ((yy + half - y) / ry) ** 2 < 1) & on] = t
def reef(s, first=0):   # 이어진 급류 두 줄 + 띄엄띄엄 바위섬
    P = path(xy(s)); near = np.zeros((S, S), bool)
    for x, y in P:
        near[y, x] = True
        for a, b in nb(x, y): near[b, a] = near[b, a] or N1[b, a] > -.1
    T[near & sea()] = RAPID; d = first
    for x, y in P:
        d += 1
        if d > 3 + (x * 5 + y * 3) % 3: d = 0; j = (x * 7 + y * 13) % 4; blot(x + (j - 1.5) * .6, y + .3, 1.2 + (j % 2) * .9, 1.1 + (j // 2) * .7, CLIFF if j % 2 else CRAG, np.isin(T, (SEA, RAPID)))
reef('55 197/51 202/55 207/50 213/53 219')              # 조도군도·맹골수도. 진도 남쪽을 막아 명량이 서해의 하나뿐인 문이 된다
reef('171 118/179 124/188 119/198 125/208 118/219 122')  # 울릉도 바다와 일본 바다를 가른다
reef('159 102/166 107/173 114/181 123')                 # 영일만 북쪽: 동해로 돌아 원산·한성에 가는 뱃길을 막아 보급이 남해·명량·서해로 돈다(imjin1226-17)
STRAIT = {'명량': '68 184/58 189 2.4', '견내량': '140 173/152 178 2', '노량': '119 162/121 172 2.2', '장도 물목': '107 178/120 183 1.7', '녹도 물목': '94 186/97 195 1.7', '호미곶 물목': '167 117/172 118 1.8'}
def strait(s):   # 두 뭍 사이의 물을 띠처럼 격류로 채운다(배가 옆으로 새지 않는다)
    a, w = s.rsplit(' ', 1); near = [(x, y) for x, y in path(xy(a))]; w = float(w)
    for y in range(S):
        for x in range(S):
            if T[y, x] in (SEA, RAPID) and any(((x - i) * .866) ** 2 + (y - j + (.5 if x % 2 == 0 else 0) - (.5 if i % 2 == 0 else 0)) ** 2 < (w + N1[y, x] * .35) ** 2 for i, j in near): T[y, x] = TORRENT
for s in STRAIT.values(): strait(s)
for x, y, a, b in ((50, 165, 1.8, 1.5), (54, 171, 1.6, 2), (47, 174, 1.4, 1.2), (51, 180, 1.7, 1.3), (54, 159, 1.4, 1.6), (45, 184, 1.2, 1.2), (43, 193, 1.5, 1.2), (101, 210, 1.5, 1.2), (128, 208, 1.6, 1.2), (156, 212, 1.6, 1.3), (107, 215, 1, 1), (135, 213, 1.1, 1), (69, 203, 1.4, 1.1), (72, 210, 1.7, 1.3), (87, 207, 1.5, 1.1), (92, 213, 1.1, .9), (115, 204, 1.6, 1.2), (118, 212, 1.3, 1.1), (133, 192, 1.4, 1.1), (142, 199, 1.7, 1.2), (148, 208, 1.4, 1.1), (161, 170, 1.1, 1.1), (164, 205, 1.3, 1.1)): blot(x, y, a, b, CRAG, sea())
# 먼바다(gamecheck1227-7, 사용자 「남해안 거제아랫바다쪽 격류로 바꿔서 전장이 아닌곳 구분」): 섬에서 여섯 칸 넘게 남쪽은 급류로 닫는다. 급류는 어느 거점의 땅도 아니라서 부대가 되찾으러 가지 않는다.
# 격류로는 안 된다: 몽충부터 지나므로 두 나라의 배가 그대로 돌아다닌다. 앞바다의 뱃길(대마-거제-남해-여수-완도-명량)과 이키-요부코 물길은 남는다
FAR = np.array(xy('50 203/62 203/72 205/84 208/98 207/111 204/125 200/141 199/154 199/162 205/168 210/171 215/171 219')); far = np.interp(xx, FAR[:, 0], FAR[:, 1], right=S + 9)
shut = (xx > 52) & (xx <= 171) & (yy + half > far + N1 * .8); T[sea() & shut] = RAPID
for y in range(S):   # 경계에 외딴 물 한두 칸을 남기지 않는다
    for x in range(53, 172):
        if T[y, x] == SEA and yy[y, x] + half[y, x] > far[y, x] - 2 and sum(T[b, a] == SEA for a, b in nb(x, y)) < 2: T[y, x] = RAPID

# ── 거점 ── 종류 이름 가로 세로 세력(또는 딸린 성). 성 사이 17칸, 실제 지명, 격전지 둘레 5~8칸에 작은 거점 4~7곳
CITY = """
한성 97 83 일본|행주산성 80 81 조선|독산성 86 100 조선|개성 71 68 일본|해주 54 73 조선|원주 127 83 조선|강릉 145 85 조선|평양성 61 54 조선|안주 59 37 조선|의주 41 39 조선|함흥 111 44 조선|강계 85 28 조선|성천 79 47 조선|길주 143 29 조선|갑산 117 18 조선|북청 125 34 조선|회령 140 11 조선
공주 84 117 조선|청주 103 108 조선|충주 114 95 일본|금산 101 125 조선|홍주 66 107 조선|철원 107 66 조선
전주 85 134 조선|고부 69 144 조선|남원 104 142 조선|나주 75 163 조선|담양 87 150 조선|영광 58 158 조선|순천 105 160 조선|보성 88 173 조선|해남 71 181 조선|여수 107 180 조선|진도 55 191 조선|남해 124 181 조선
진주성 122 153 조선|고성 136 165 조선|거제 153 178 조선|창원 142 149 일본|동래성 159 146 일본|합천 125 135 조선|대구 142 127 일본|경주 158 114 조선|울산 164 131 조선|상주 125 116 의병|안동 140 105 조선
요양 32 19 명|수암 23 38 명|금주위 13 53 명|허투알라 62 13 여진|등주 26 97 명|제남 9 102 명|청주부 11 121 명|회안 11 160 명|광릉 13 183 명|울릉도 193 70 조선
대마 부중 171 191 대마|나고야성 184 211 일본|하카타 195 197 일본|구마모토 205 211 일본|히로시마 192 180 일본|오사카 210 170 일본|교토 209 151 도쿠가와
"""
GATE = '조령관 118 102 충주|죽령 133 99 원주|추풍령 110 118 청주|팔량치 108 140 남원|석주관 113 159 순천|이치 98 128 전주|작원관 149 138 동래성|정암진 131 150 진주성|자비령 68 65 평양성|철령관 116 63 함흥|대관령 137 84 강릉|탄현 84 129 전주|후치령 123 25 북청|무산령 144 19 길주'
# 항구와 상륙지. 여기 말고는 벼랑이나 물살이 막는다. * = 격전지의 거점
PORT = """
부산진 160 153 2 동래성|가덕도 155 160 1 창원|안골포 147 160 1 창원|독도 208 79 1 울릉도
옥포 159 176 1 거제|율포 151 187 1 거제|서생포 166 139 1 동래성|칠천도 149 168 1 거제|견내량 141 169 1 고성|한산도 143 187 1 고성|당포 137 176 1 고성
선진리 126 165 1 진주성|노량 122 169 1 남해|미조항 126 191 1 남해
왜교성 105 170 1 순천|방답진 111 197 1 여수|종포 109 185 1 여수|녹도진 93 189 1 보성|절이도 98 198 1 보성|회령포 87 183 1 보성
고금도 87 199 1 해남|어란포 73 192 1 해남|벽파진 61 191 1 진도|명량 64 186 1 해남|우수영 65 180 1 해남|목포 60 173 1 나주
군산포 66 124 1 공주|제물포 75 87 1 독산성|강화 67 84 1 개성|진남포 48 62 1 평양성|영일만 164 116 1 경주|안목 147 82 1 강릉|원산 113 57 1 함흥
여순구 6 60 1 금주위|봉래수성 19 88 1 등주|낭산 28 200 1 광릉|사동 189 74 1 울릉도|나리 199 62 1 울릉도
와니우라 172 181 1 대마 부중|쓰쓰 171 199 1 대마 부중|이키 178 201 1 나고야성|요부코 179 214 1 나고야성|하코자키 191 201 1 하카타|미호 190 157 1 교토|마쓰야마 206 194 1 히로시마|사카이 208 174 1 오사카|이쓰쿠시마 198 186 1 히로시마
"""
# 섬과 격전지의 마을: 이름 가로 세로 딸린 성
FIELD = """
장문포 155 171 거제|창선도 129 177 남해|관음포 118 179 남해|석보 108 173 여수|성생포 103 183 여수|고흥 95 178 보성
금갑진 56 196 진도|남도진 50 194 진도|용장성 57 187 진도
다대포 152 151 동래성|양산 153 141 동래성|비봉산 121 147 진주성|촉석루 127 153 진주성|현풍 135 132 대구|당항포 134 171 고성|사천 128 160 진주성
탄금대 109 93 충주|달천 111 100 충주|목계 117 88 충주|계명산 120 93 충주|구례 107 151 남원|운봉 104 135 남원|곡성 98 147 남원|교룡산 99 139 남원|웅치 92 131 전주|안덕원 90 138 전주|삼례 78 133 전주|광양 109 165 순천|낙안 98 164 순천|해룡 104 166 순천
선교 67 57 평양성|보통문 55 55 평양성|벽제관 87 77 행주산성|고양 79 74 행주산성|창릉 87 85 행주산성|교하 74 79 행주산성
칠곡 137 121 대구|청도 146 134 대구|팔공산 148 122 대구|함안 136 146 창원|김해 147 146 창원|달마산 77 180 해남|영원산 132 88 원주
춘천 111 76 철원|홍천 117 78 한성|양주 98 73 한성|양근 106 84 한성|광주 99 91 한성|수원 90 92 독산성|서산 58 97 홍주|남양 71 98 홍주|평택 75 107 독산성
송악산 79 69 개성|장단 85 69 개성|풍덕 71 74 개성|삭녕 98 66 철원|안성 97 97 독산성|연안 63 72 해주|장연 43 70 해주|재령 57 68 해주|신천 50 69 해주|영월 139 94 원주|제천 127 95 원주|문막 125 89 원주
삼척 149 97 강릉|옥계 153 90 강릉|울진 157 98 강릉|중화 61 63 평양성|양덕 88 52 성천|수안 79 58 성천
영변 66 29 안주|태천 54 27 안주|개천 76 41 안주|희천 79 33 강계|영원 94 35 강계|맹산 88 42 안주|선천 50 39 의주|봉황성 36 31 의주|삭주 46 32 의주|철산 47 46 의주
홍원 118 40 북청|황초령 105 38 함흥|정평 109 51 함흥|삼수 96 28 강계
연기 89 110 공주|부여 75 120 공주|연산 89 125 공주|문의 98 115 청주|목천 96 107 청주|보은 108 112 청주|괴산 110 106 청주|금구 79 141 전주|고창 71 153 고부|무장 59 148 고부|부안 68 134 고부|정읍 76 146 고부
장성 80 151 담양|함평 63 163 영광|무안 68 167 나주|화순 88 162 나주|영암 82 167 나주|동복 95 155 담양|언양 154 128 울산|영천 152 115 경주|흥해 157 107 경주
연산관 43 25 요양|심양위 36 6 요양|해성 24 27 요양|무순 42 17 요양|대고산 19 45 수암|위화도 32 37 수암|책문 28 43 수암|관전 30 32 수암|개주 16 38 금주위|복주 12 45 금주위|황골도 9 56 금주위
구러 67 6 허투알라|후이파 81 6 허투알라|환인 82 19 허투알라|통화 92 17 허투알라
내주 22 106 등주|황현 18 100 등주|문등 31 102 등주|태산 12 110 제남|덕주 12 94 제남|장구 16 105 제남|역하 6 108 제남|기수 8 129 청주부|거주 17 128 청주부|수광 21 117 청주부|임치 6 116 청주부
우이 7 170 회안|안동현 19 154 회안|염성 20 162 회안|청강포 12 153 회안|보응 22 170 광릉|태주 23 183 광릉|의진 10 191 광릉
통구미 192 76 울릉도|사스나 175 187 대마 부중|고모다 167 194 대마 부중
가라쓰 187 207 나고야성|사가 192 209 나고야성|이마리 188 212 나고야성|오무라 193 213 나고야성|다자이후 194 204 하카타|고쿠라 200 205 하카타|아키즈키 197 207 하카타|무나카타 196 201 하카타|기쿠치 205 204 구마모토|야쓰시로 200 210 구마모토|휴가 210 212 구마모토|우토 197 212 구마모토
도사 211 198 히로시마|스오 188 188 히로시마|다카쓰키 206 162 오사카|히메지 200 168 오사카|효고 202 173 오사카|오카야마 197 164 오사카|오미 213 158 교토|단바 202 157 교토|단고 203 148 교토
이와미 187 171 히로시마|이요 209 192 히로시마|사누키 212 185 히로시마
당진 65 100 홍주|보령 64 113 홍주|김화 113 68 철원|평강 104 72 철원|창평 87 156 담양|무등산 81 157 담양|법성포 64 156 영광|염산 57 164 영광|불갑산 67 159 영광
호계 162 125 울산|외동 157 122 울산|태화강 159 132 울산|안강 152 109 경주|만포 91 24 강계|은산 72 47 성천|강동 73 53 성천|가고시마 201 215 구마모토|나라 212 176 오사카
단천 134 35 길주|명천 151 23 길주|성진 146 32 길주|거창 117 131 합천|고령 131 127 합천|초계 131 134 합천|삼가 122 141 합천|예안 147 102 안동|의성 141 112 안동|예천 132 105 안동|청송 149 107 안동|옥천 101 118 금산|영동 107 121 금산|무주 106 127 금산|진산 95 122 금산
혜산 122 14 갑산|풍산 123 20 갑산|운총 110 20 갑산|진동 111 10 갑산|종성 133 7 회령|온성 147 8 회령|무산 131 13 회령|부령 147 13 회령|이원 129 38 북청|삼기 119 33 북청|거산 126 29 북청|경성 137 27 길주|소비포 133 161 고성|영흥 107 56 함흥
"""
def parse(s, k): return [(' '.join(q[:i]), int(q[i]), int(q[i + 1]), k, ' '.join(q[i + 2:])) for l in s.strip().splitlines() for p in l.split('|') for q in [p.split()] for i in [next(i for i, v in enumerate(q) if v.isdigit())]]
city, gates, field = parse(CITY, 16), parse(GATE, 17), parse(FIELD, 15); ports = [(n, x, y, 18, r.split(' ', 1)[1]) for n, x, y, _, r in parse(PORT, 18)]; wide = [int(r.split()[0]) for *_, r in parse(PORT, 18)]
bad = [(a[0], b[0], dist(a[1:3], b[1:3])) for i, a in enumerate(city) for b in city[i + 1:] if dist(a[1:3], b[1:3]) < 17]; print('성', len(city), '관문', len(gates), '항구', len(ports), '격전지 마을', len(field), '| 17칸보다 가까운 성', bad)

# 성 둘레의 들: 성에서 여섯 칸 안의 산을 들로 편다. 마을이 설 땅이다. 벽은 그대로 둔다
for n, x, y, k, f in city:
    r = 7.5 if f in ('조선', '의병') and y > 125 else 6
    m = (((xx - x) * .866) ** 2 + (yy + half - y) ** 2 < (r + N3 * 1.2) ** 2) & land & np.isin(T, (MID, HIGH)) & ~walls; T[m] = np.where(N3[m] > .7, WOOD, np.where(N3[m] > .2, LOW, FLAT))
    for b in range(y - 3, y + 4):
        for a in range(x - 3, x + 4):
            if 0 <= a < S and 0 <= b < S and dist((a, b), (x, y)) <= 1:
                if not land[b, a]: land[b, a] = True; T[b, a] = FLAT
                if T[b, a] not in (RIVER, FLAT) and not walls[b, a]: T[b, a] = FLAT
for n, x, y, k, f in field:   # 섬과 격전지의 마을 자리
    x, y = min(((a, b) for b in range(y - 5, y + 6) for a in range(x - 5, x + 6) if 0 <= a < S and 0 <= b < S and land[b, a] and not walls[b, a]), key=lambda q: dist(q, (x, y)), default=(x, y))
    if T[y, x] in (HIGH, CRAG, CLIFF): T[y, x] = LOW

# ── 해안 ──
wet = lambda t: t in (SEA, TORRENT)
seen = np.zeros((S, S), bool); st = [(120, 217), (103, 200), (40, 130), (180, 90), (30, 60), (203, 188), (2, 40), (218, 205)]; st = [q for q in st if not land[q[1], q[0]]]
for x, y in st: seen[y, x] = True
while st:
    x, y = st.pop()
    for a, b in nb(x, y):
        if not seen[b, a] and not land[b, a]: seen[b, a] = True; st.append((a, b))
T[~land & ~seen & (T == SEA)] = RIVER
lab = np.zeros((S, S), int); k = 0
for y0_ in range(S):
    for x0_ in range(S):
        if lab[y0_, x0_] or not np.isin(T[y0_, x0_], (SEA, TORRENT, RAPID)) or land[y0_, x0_]: continue
        k += 1; lab[y0_, x0_] = k; q = [(x0_, y0_)]
        for u in q:
            for a, b in nb(*u):
                if not lab[b, a] and not land[b, a]: lab[b, a] = k; q.append((a, b))
        if len(q) < 60:
            for a, b in q: land[b, a] = True; seen[b, a] = False; T[b, a] = LOW if len(q) < 14 else MARSH
for x, y in path(xy(RIDGE['월출산'])):   # 메운 어귀까지 산줄기가 이어져야 해남에서 목포로 새는 길이 없다
    if land[y, x] or T[y, x] == RIVER: T[y, x] = CRAG if T[y, x] != RIVER else RAPID; walls[y, x] = True
coast = [(x, y) for y in range(S) for x in range(S) if land[y, x] and any(seen[b, a] for a, b in nb(x, y))]
openc, where, taken = set(), {}, set()
for (n, x, y, k, _), r in zip(ports, wide):
    near = sorted((p for p in coast if p not in taken), key=lambda p: (dist(p, (x, y)), p))[0]; group = [near] + [q for q in nb(*near) if q in set(coast)][:(1 if r == 1 else 4)]; where[n] = near; openc |= set(group); taken |= set(group)
    if dist(near, (x, y)) > 4: print('상륙지가 해안에서 멂', n, (x, y), near)
west = lambda x, y: not jp[y, x] and (x < 74 and 84 < y < 172 or x < 34)
for x, y in coast:
    if (x, y) in openc: T[y, x] = RIVER if T[y, x] == RIVER else SAND
    elif not west(x, y): T[y, x] = CLIFF if N1[y, x] > -.2 else CRAG
for x, y in coast:   # 서해: 뭍은 갯벌, 앞바다는 얕은 급류
    if (x, y) in openc or not west(x, y): continue
    if T[y, x] != RIVER: T[y, x] = MARSH if N3[y, x] > -.6 else FLAT
    for a, b in nb(x, y):
        if T[b, a] == SEA and not any(p in openc for p in nb(a, b)): T[b, a] = RAPID
for x, y in coast:
    if (x, y) not in openc and T[y, x] < CRAG and any(wet(T[b, a]) for a, b in nb(x, y)): T[y, x] = CLIFF
for n, p in where.items():   # 상륙지에서 뭍으로 드는 골짜기
    q = p
    for _ in range(3):
        c = [v for v in nb(*q) if land[v[1], v[0]] and v not in openc]
        if not c: break
        q = min(c, key=lambda v: (0 if T[v[1], v[0]] < 10 else 1, sum(seen[b, a] for a, b in nb(*v))))
        if T[q[1], q[0]] < 10: break
        if not walls[q[1], q[0]] and not any(wet(T[b, a]) for a, b in nb(*q)): T[q[1], q[0]] = LOW

HOME = {n: r for n, *_, r in ports if n not in ('가덕도', '독도', '칠천도', '한산도', '방답진', '절이도', '고금도', '가리포', '강화', '이키', '마쓰야마')}   # 섬의 나루는 성까지 뭍길이 없다
def valley(a, b):   # 물가는 벼랑으로 둔 채 산을 조금만 깎아 잇는다
    dd = {a: 0}; pr = {}; q = [(0, a)]
    while q:
        c, u = heapq.heappop(q)
        if dist(u, b) <= 1: break
        if c > dd[u]: continue
        for v in nb(*u):
            t = T[v[1], v[0]]
            if not land[v[1], v[0]] or walls[v[1], v[0]] or v != a and v in openc: continue
            w = {FLAT: 1, ROAD: 1, SAND: 1, WOOD: 1.6, MARSH: 1.6, LOW: 1.5, MID: 2.4, HIGH: 4, RIVER: 2, FORD: 1}.get(int(t), 7) + (18 if v != a and any(wet(T[j, i]) for i, j in nb(*v)) else 0)
            if c + w < dd.get(v, 1e9): dd[v] = c + w; pr[v] = u; heapq.heappush(q, (c + w, v))
    else: return False
    while u != a:
        if T[u[1], u[0]] in (HIGH, CRAG, CLIFF, RAPID): T[u[1], u[0]] = LOW
        u = pr[u]
    return True
spot = {n: (x, y) for n, x, y, *_ in city}
for n, c in HOME.items():
    if not valley(where[n], spot[c]): print('성까지 골짜기를 못 냄', n, c)

# ── 관문과 길 ──
TH = {}
def carve(x, y):   # 벽에 폭 한 칸의 고개를 낸다
    near = [(a, b) for b in range(y - 6, y + 7) for a in range(x - 6, x + 7) if 0 <= a < S and 0 <= b < S and walls[b, a]]; g = min(near, key=lambda p: dist(p, (x, y)))
    c = sorted(((a, b) for b in range(g[1] - 7, g[1] + 8) for a in range(g[0] - 7, g[0] + 8) if 0 <= a < S and 0 <= b < S and 0 < T[b, a] <= 11), key=lambda p: dist(p, g)); a = c[0]
    v = np.array([a[0] - g[0], a[1] - g[1]], float); b = next((q for q in c if np.dot(v, [q[0] - g[0], q[1] - g[1]]) < -.5 * np.hypot(*v) * np.hypot(q[0] - g[0], q[1] - g[1])), None)
    for e in (a, b):
        if e is None: print('관문 뒤에 땅이 없음', x, y); continue
        for u in path([g, e]): T[u[1], u[0]] = PASS; walls[u[1], u[0]] = False
    T[g[1], g[0]] = PASS; e = b or g; n = np.degrees(np.arctan2((e[1] - (.5 if e[0] & 1 else 0)) - (a[1] - (.5 if a[0] & 1 else 0)), (e[0] - a[0]) * .866)) % 180; TH[g] = min((0, 30, 90, 150), key=lambda t: min(abs(t - n), 180 - abs(t - n))); return g
gates = [(n, *carve(x, y), k, f) for n, x, y, k, f in gates]
at = {n: (x, y) for n, x, y, *_ in city + gates}
COST = {FLAT: 2, ROAD: 1, SAND: 2.4, MARSH: 5, WOOD: 4, LOW: 4, MID: 7, HIGH: 12, PASS: 2, FORD: 3, RIVER: 6}
nogo = {(x, y) for _, x, y, *_ in gates}
def road(a, b):
    a, b = at[a], at[b]; dd = {a: 0}; pr = {}; q = [(0, a)]
    while q:
        c, u = heapq.heappop(q)
        if u == b: break
        if c > dd[u]: continue
        for v in nb(*u):
            w = COST.get(int(T[v[1], v[0]]))
            if w is None or v in nogo and v != b: continue
            if c + w < dd.get(v, 1e9): dd[v] = c + w; pr[v] = u; heapq.heappush(q, (c + w, v))
    if b not in pr: print('길이 없음', [k for k, v in at.items() if v in (a, b)]); return
    u = b
    while True:
        t = T[u[1], u[0]]; T[u[1], u[0]] = PASS if t in (MID, HIGH, LOW, PASS) else FORD if t in (RIVER, FORD) else ROAD
        if u == a: break
        u = pr[u]
for l in ('동래성 작원관 대구 상주 조령관 충주 한성 행주산성 개성 자비령 평양성 안주 의주 수암 요양', '경주 대구', '경주 울산', '한성 철원 철령관', '평양성 성천', '안주 강계', '공주 홍주 독산성', '전주 담양 나주', '담양 남원', '고부 영광 나주', '경주 안동 죽령 충주', '안동 상주 추풍령 청주 독산성 한성', '동래성 창원 정암진 진주성 석주관 순천 보성 해남', '정암진 합천 팔량치 남원 전주', '합천 대구', '남원 순천 여수', '창원 고성', '진주성 합천', '순천 나주 고부', '고부 전주 탄현 공주 독산성', '전주 이치 금산 청주', '개성 해주', '한성 원주 충주', '원주 대관령 강릉', '원주 철령관 함흥 북청 길주', '함흥 갑산 회령', '북청 후치령 갑산', '길주 무산령 회령', '금주위 수암', '요양 허투알라', '등주 제남 청주부 회안 광릉', '등주 청주부', '나고야성 하카타 구마모토', '히로시마 교토 오사카 히로시마'):
    v = l.split()
    for a, b in zip(v, v[1:]): road(a, b)
for n, side in (('행주산성', lambda a, b: b >= 0 or a < 0), ('진주성', lambda a, b: b < 0 and abs(a) <= 1), ('독산성', lambda a, b: a > 0 and b <= 0), ('금산', lambda a, b: a > 0)):
    x, y = spot[n]
    for b in range(y - 3, y + 4):
        for a in range(x - 3, x + 4):
            if dist((a, b), (x, y)) == 2 and side(a - x, b - y) and T[b, a] not in (ROAD, PASS, FORD, RIVER, SAND): T[b, a] = CLIFF if n != '진주성' else LOW
for n, x, y, *_ in gates: T[y, x] = PASS
places = [dict(n=n, x=int(x), y=int(y), k=k, f=f) for n, x, y, k, f in city] + [dict(n=n, x=int(x), y=int(y), k=k, f='', r=f, th=TH[x, y]) for n, x, y, k, f in gates] + [dict(n=n, x=int(where[n][0]), y=int(where[n][1]), k=18, f='', r=r) for n, *_, r in ports]
for n, x, y, k, f in field:
    q = min(((a, b) for b in range(y - 6, y + 7) for a in range(x - 6, x + 7) if 0 <= a < S and 0 <= b < S and 0 < T[b, a] <= 9), key=lambda c: dist(c, (x, y)), default=None)
    if q is None: print('마을 자리가 없음', n); continue
    places.append(dict(n=n, x=int(q[0]), y=int(q[1]), k=15, f='', r=f))
np.save(OUT / 'T.npy', T); json.dump(places, open(OUT / 'places.json', 'w', encoding='utf-8'), ensure_ascii=False); json.dump(dict(where=where), open(OUT / 'sites.json', 'w', encoding='utf-8'), ensure_ascii=False, default=int)
# 프리셋 도구(algo.js made)가 읽는 자료. world.json의 im2 자리에 넣는다
import base64
b64 = lambda a: base64.b64encode(np.ascontiguousarray(a).tobytes()).decode()
high = np.zeros((S, S), np.uint8); high[land] = np.select([T[land] == t for t in (LOW, MID, HIGH, CRAG, CLIFF)], [30, 60, 100, 130, 30], 8)
# 시작 전 화면의 둘레(battle_around.js와 같은 500x375칸, 1 물 2~15 땅): 지도 끝의 어긋남을 밖으로 갈수록 줄여 실제 땅으로 잇는다
def around():
    import gzip
    X, Z_ = np.meshgrid((np.arange(500) * 8 + 4 - 1634) * (S - 1) / 855, (np.arange(375) * 8 + 4 - 962) * (S - 1) / 1000)
    A = np.c_[xx.ravel(), (yy + half).ravel(), np.ones(N)]; fit = [np.linalg.lstsq(A, v.ravel(), rcond=None)[0] for v in (lon, lat)]
    cx, cy = np.clip(X, 0, S - 1), np.clip(Z_, 0, S - 1); keep = np.exp(-(np.hypot(X - cx, Z_ - cy) / 75) ** 2); g = []
    for v, f in zip((lon, lat), fit):
        off = nd.gaussian_filter(v - (A @ f).reshape(S, S), 3, mode='nearest'); g.append(f[0] * X + f[1] * Z_ + f[2] + keep * nd.map_coordinates(off, [cy, cx], order=1))
    mask = np.frombuffer(gzip.decompress((D / 'lsmask_5min_i.bin').read_bytes()), np.uint8).reshape(2160, 4320); r, c = np.clip(((g[1] + 90) * 12).astype(int), 0, 2159), ((g[0] + 180) * 12).astype(int) % 4320
    dry = mask[r, c] > 0; dry = nd.binary_opening(nd.binary_closing(np.pad(dry, 3, mode='edge'), iterations=1), iterations=1)[3:-3, 3:-3] | dry & (nd.uniform_filter(dry.astype(float), 3) > .5)
    sf = np.asarray(Image.open(D / 'shadedrelief.jpg').convert('L').resize((3600, 1800), Image.BILINEAR), np.float32); m = nd.uniform_filter(sf, 7); rough = nd.gaussian_filter(np.sqrt(np.maximum(nd.uniform_filter(sf * sf, 7) - m * m, 0)), 4)[np.clip(((90 - g[1]) * 10).astype(int), 0, 1799), ((g[0] + 180) * 10).astype(int) % 3600]
    out = np.where(dry, 2 + np.round(np.clip(rough / np.quantile(rough[dry], .97), 0, 1) * 8), 1).astype(np.uint8); inside = (X >= 0) & (X <= S - 1) & (Z_ >= 0) & (Z_ <= S - 1)
    u = np.clip(np.round(X).astype(int), 0, S - 1); v = np.clip(np.round(Z_ - half[0, u]).astype(int), 0, S - 1); t = T[v, u]; sea = np.isin(t, (FORD, RIVER, SEA, RAPID, TORRENT)); out[inside] = np.where(sea, 1, np.maximum(out, 2))[inside]; return out
J = dict(around=b64(around()), W=S, H=S, X0=0, Y0=0, t=b64(T), rim=b64(np.zeros(N, np.uint8)), e=b64(high), wall=b64(walls.astype(np.uint8)), jp=b64(np.packbits(jp.ravel(), bitorder='little')), area=[None] * 344, city={}, new=[], gaz={},
         hist=dict(imjin2=[dict(p, s=2, c=p['y'] * S + p['x']) for p in places], line=[]))
json.dump(J, open(OUT / 'imjin2.json', 'w', encoding='utf-8'), ensure_ascii=False, separators=(',', ':'))
if len(sys.argv) > 2:   # world.json에 바로 넣는다
    w = Path(sys.argv[2]); A = json.loads(w.read_text(encoding='utf-8')); A['im2'] = J; w.write_text(json.dumps(A, ensure_ascii=False, separators=(',', ':')), encoding='utf-8'); print('넣음', w)
