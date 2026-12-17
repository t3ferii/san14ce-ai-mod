#!/usr/bin/env python
"""Gallery mod sites x our hook sites (compat1210, 2026-12-10).

    python -I -X utf8 tools/compat/gallery_sites.py [--research DIR] [--md OUT.md]

Reads the current versions of the four gallery mods from the research copy (default
<game>/AI_TacticsMod/research/compat_gallery_20261210, extracted from reference_mod/gallery_mods_20261210, never executed):
  ip      integrated patch R43.57: its own site tables (교훈_점검/자료/우리자리.tsv + 우리자리_추가.tsv, game-log based)
  ic      SAN14_IntegratedConvenience.dll 47a62d84: the ranges it compares once at start (tools/compat/ic_regions.py tables)
  cond    condition mod: the integrated patch's 다른모드자리.tsv rows (game-log based, SAN14_Condition.dll)
  season  season map v26k58: 소스안내.md section 2 + pathfind_v26.inc, mapped to build 6ad06f53 with its own RV_N5/GVER tables
  sam14   sam14 3.4 DLLs: original-byte runs they keep (build/development/sam14_expect.json from foreign_expect_scan.py), if present
and crosses them with the active sites of build/development/hook_map.json (run tools/hook_map.py first).
Standard library only; reads only, writes only the --md file.
"""
import argparse, collections, json, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.dirname(os.path.dirname(HERE))
GAME = os.path.dirname(TREE)
BUILD = '1a4a447d'
IC_SHA = '47a62d84a81a66b741d9fc94ef25fe45d59180d828b9b66d8c32dec379b5b892'

# season map v26k58 on build 6ad06f53 (RV_N5 / GVER[2] of 1_규칙DLL/season_rules_v26.c, pathfind_v26.inc)
SEASON = [
    ('season.T', 0x44E7D0, 5, 'T 날짜 진행 CALL(33EB20); 막히면 T2 = 33EB20 입구'),
    ('season.T2', 0x33EB20, 7, 'T2 날짜 함수 입구(대체 자리)'),
    ('season.S', 0x2B2550, 7, 'S 부대 이동 속도 함수 입구; 다른 모드 jmp가 있으면 그 앞에 끼움(S2)'),
    ('season.F', 0x269BC0, 7, 'F 화계 성공률 함수 입구'),
    ('season.R', 0x187880, 10, 'R 한 걸음 비용 함수 입구; 막히면 R2'),
    ('season.R2', 0x18788F, 8, 'R2 한 걸음 비용 중간(대체 자리)'),
    ('season.G1', 0x9CB1C, 5, 'G 빈 경로 목록 읽기 1'),
    ('season.G2', 0x9CB5E, 5, 'G 빈 경로 목록 읽기 2'),
    ('season.G3', 0x9CBA3, 5, 'G 빈 경로 목록 읽기 3'),
    ('season.PF.entry', 0x184D60, 7, '길찾기 빠르게 A* 입구'),
    ('season.PF.pop', 0x185041, 6, '길찾기 빠르게 꺼내기'),
    ('season.PF.rm', 0x185528, 5, '길찾기 빠르게 빼기 CALL(18C1F0)'),
    ('season.PF.i1', 0x185558, 5, '길찾기 빠르게 넣기 1'),
    ('season.PF.i2', 0x1855C8, 5, '길찾기 빠르게 넣기 2'),
]


def read_tsv(path):
    rows = []
    with open(path, encoding='utf-8') as f:
        head = None
        for line in f:
            line = line.rstrip('\r\n')
            if not line or line.startswith('#'):
                continue
            cols = line.split('\t')
            if head is None:
                head = cols
                continue
            rows.append(dict(zip(head, cols)))
    return rows


def ip_sites(res):
    base = os.path.join(res, 'ip_r43_57', 'src', '교훈_점검', '자료')
    out = []
    for name in ('우리자리.tsv', '우리자리_추가.tsv'):
        for r in read_tsv(os.path.join(base, name)):
            out.append(('ip', int(r['게임RVA'], 16), int(r['길이']), '%s #%s %s' % (r['DLL'], r.get('설치기번호', ''), r['기록이름'])))
    cond = [('cond', int(r['게임RVA'], 16), int(r['길이']), '%s %s' % (r['DLL'], r['기록이름']))
            for r in read_tsv(os.path.join(base, '다른모드자리.tsv'))]
    return out, cond


def ic_ranges(res):
    sys.path.insert(0, HERE)
    import hashlib
    dll = os.path.join(res, 'ip_r43_57', 'pkg', 'support', 'payload', 'base', 'SAN14_IntegratedConvenience.dll')
    d = open(dll, 'rb').read()
    if hashlib.sha256(d).hexdigest() != IC_SHA:
        raise SystemExit('IC DLL changed: re-check the table offsets before trusting this')
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    secs = []
    for k in range(nsec):
        o = pe + 24 + opt + 40 * k
        vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8)
        secs.append((va, max(vs, rs), ro))

    def off(rva):
        for va, sz, ro in secs:
            if va <= rva < va + sz:
                return ro + rva - va
        raise ValueError(hex(rva))
    out = []
    r, i = 0xdd240, 0
    while r < 0xde800:
        a, l, _, _ = struct.unpack_from('<QQQQ', d, off(r)); out.append(('ic', a, l, 'IC 전역 확인 %d번' % i)); r += 32; i += 1
    r = 0xde800
    while r < 0xdedd0:
        a, _ = struct.unpack_from('<QQ', d, off(r)); out.append(('ic', a, 8, 'IC 포인터 확인')); r += 16
    for k in range(51):
        a, _, _, l, _ = struct.unpack_from('<5Q', d, off(0xdedd0 + 0x28 * k)); out.append(('ic', a, 8 if l == 8 else 5, 'IC 자체 후크 %d번' % k))
    for k in range(28):
        a, l, _, _ = struct.unpack_from('<QQQQ', d, off(0xa3150 + 32 * k))
        if 0 < a < 0x2a02000 and 0 < l < 0x10000:
            out.append(('ic', a, l, 'IC 6번 진행 배속 준비 %d번' % k))
    r = 0xa34d0
    while True:
        a, b = struct.unpack_from('<QQ', d, off(r))
        if not (0x1000 < a < 0x2a02000 and 0x1000 < b < 0x2a02000):
            break
        out.append(('ic', a, 8, 'IC 6번 진행 배속 포인터')); r += 16
    t = off(0xb7310)
    for k in range(0x92a):
        a, l, _ = struct.unpack_from('<QII', d, t + 16 * k); out.append(('ic', a, l, 'IC 원본 확인(1~7번)'))
    # refactor1214-61: 2번 자동 인사 (prepare 53A90 / check 6E700 / install 3E490). The check compares these once more right before the
    # install writes its 8 CALLs (table 0x106830), and leaves the whole part out when one byte differs.
    for start, end, step, slot in ((0xadde0, 0xae0e0, 32, False), (0xae0e0, 0xae160, 16, True), (0xb52e0, 0xb5680, 32, False),
                                   (0xb5680, 0xb5710, 16, True), (0xaee90, 0xaef80, 24, False), (0xaef80, 0xaefb0, 16, True)):
        for k, r in enumerate(range(start, end, step)):
            a, l = struct.unpack_from('<QQ', d, off(r))
            if 0x1000 < a < 0x2a02000:
                out.append(('ic', a, 8 if slot else l, 'IC 2번 자동 인사 확인 %X #%d' % (start, k)))
    for k in range(8):
        a, _, _ = struct.unpack_from('<QQQ', d, off(0x106830 + 24 * k)); out.append(('ic', a, 5, 'IC 2번 자동 인사 자체 후크 %d번' % k))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--research', default=os.path.join(GAME, 'AI_TacticsMod', 'research', 'compat_gallery_20261210'))
    ap.add_argument('--md')
    ap.add_argument('--json')
    a = ap.parse_args()
    hm = json.load(open(os.path.join(TREE, 'build', 'development', 'hook_map.json'), encoding='utf-8'))
    ours = [s for s in hm['sites'] if s.get('variant') != 'unreached' and s.get('rva', {}).get(BUILD) is not None]
    ip, cond = ip_sites(a.research)
    foreign = ip + cond + [('season',) + t[1:3] + (t[0] + ' ' + t[3],) for t in SEASON] + ic_ranges(a.research)
    sam = os.path.join(TREE, 'build', 'development', 'sam14_expect.json')     # tools/compat/foreign_expect_scan.py --json
    if os.path.exists(sam):
        for dll, rep in json.load(open(sam, encoding='utf-8')).items():
            for r in rep['expect_runs']:
                foreign.append(('sam14', int(r['rva'], 16), r['len'], '%s 원본 바이트 사본(dll+%s)' % (dll, r['dll_off'])))
    groups = collections.OrderedDict()
    for s in ours:
        ra = s['rva'][BUILD]
        rl = max(int(s.get('len') or 1), 1)
        for mod, fa, fl, what in foreign:
            if ra < fa + max(fl, 1) and fa < ra + rl:
                key = (s['owner'], mod)
                groups.setdefault(key, []).append((ra, rl, s['kind'], s['via'], ','.join(s.get('flags') or []), fa, fl, what))
    lines = ['| 우리 owner | 상대 | 우리 자리 | 상대 자리 |', '|---|---|---|---|']
    js = []
    for (owner, mod), hits in sorted(groups.items(), key=lambda kv: (kv[0][1], kv[0][0])):
        seen = set()
        for ra, rl, kind, via, flags, fa, fl, what in hits:
            if (ra, fa) in seen:
                continue
            seen.add((ra, fa))
            lines.append('| %s | %s | %X+%d %s/%s %s | %X+%X %s |' % (owner, mod, ra, rl, kind, via, flags, fa, fl, what))
            js.append({'owner': owner, 'mod': mod, 'ours': '%X' % ra, 'len': rl, 'kind': kind, 'via': via, 'flags': flags,
                       'foreign': '%X' % fa, 'flen': fl, 'what': what})
    print('our active sites %d, foreign rows %d, overlaps %d' % (len(ours), len(foreign), len(js)))
    print(collections.Counter(j['mod'] for j in js))
    text = '\n'.join(lines) + '\n'
    if a.md:
        open(a.md, 'w', encoding='utf-8', newline='\n').write(text)
    else:
        sys.stdout.write(text)
    if a.json:
        json.dump(js, open(a.json, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)


if __name__ == '__main__':
    main()
