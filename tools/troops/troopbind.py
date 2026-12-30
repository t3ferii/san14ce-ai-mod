"""육지 부대 32종을 게임 자료에 더하는 묶기(2026-12-27, troops1227). tools/motion/duelbind.py가 불러 일기토 동작·새 배와 한 묶음으로 만든다.

길은 배와 같다(tools/ships/shipbind.py 머리글). 다른 점:
- 동작이 넷이다: 0 서 있기, 1 달리기, 2 공격, 3 무너짐. 1CB1A0이 표시물 +0x60에 적는 0·1·2와 원작 병사 묶음(0FB39095)의 번호를 그대로 쓴다.
- 조각이 셋이라 조각 수 파일(PartsModelGroupBindTable)을 함께 만든다.
- 노멀 그림은 평평한 것 하나를 모두가 함께 쓴다.
모형과 색 그림은 크다(약 28 MB). 색인은 배와 같아도 뱅크 번호를 따로 써서(BANK) 파일을 따로 둔다: 받지 않은 PC에는 그 색인 항목도 없다.
"""
from __future__ import annotations

import hashlib
import pickle
import struct
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
for p in (HERE, HERE.parents[0] / 'ships', HERE.parents[0] / 'motion', HERE.parents[0]):
    if str(p) not in sys.path:
        sys.path.insert(0, str(p))
import g1m_ship as G  # noqa: E402
import rdbpatch  # noqa: E402
import shipbind as S  # noqa: E402

# 번호는 시나리오 파일에 적힌다(1부터). 뒤에만 더하고 순서를 바꾸지 않는다. src/scenario_troop_rules.h와 같다(duelbind --check)
UNITS = ('gogu', 'baek', 'silla', 'nan', 'geomcha', 'mongol', 'hwacha', 'wangu', 'paengbae', 'seungbyeong', 'uibyeong', 'jochong', 'horo', 'jeolgang',
         'hopyo', 'baekma', 'daegeuk', 'hamjin', 'gangjok', 'wonyung', 'baegi', 'mudang', 'haebeon', 'deunggap', 'maengsu', 'hwanggeon', 'byeokryeok', 'mogu', 'ohwan',
         'janggun', 'gungsu', 'hongui')
BANK = 31
P_PARTS, PARTS_NU = 0x3BBFD9A5, 0xA0523CB1       # 조각 수 파일
P_ZEROS = 0x9A025F22                             # 동작 묶음: 동작 수만큼 0
P_IDS = (0x05D92ACC, 0x7FB88531)                 # 동작 항목의 번호
DATA = HERE / 'data'


def resized(d: bytes, o, oid: int, change: dict) -> bytes:
    """물체 o의 복사본. change의 속성은 길이가 달라도 된다(칸 수를 다시 적는다)."""
    p, _, _, _, typ, n = o
    q, head, body, left = p + 0x18 + 12 * n, b'', b'', dict(change)
    for k in range(n):
        t, c, h = struct.unpack_from('<III', d, p + 0x18 + 12 * k)
        w = c * S.WIDTH[t]
        v = left.pop(h, d[q:q + w])
        assert len(v) % S.WIDTH[t] == 0
        head += struct.pack('<III', t, len(v) // S.WIDTH[t], h)
        body += v
        q += w
    assert not left
    return b'IDOK0000' + struct.pack('<IIII', 0x18 + len(head) + len(body), oid, typ, n) + head + body


def _one(a):
    """(부대, 누선 G1M, 색 그림 머리, 캐시 폴더) -> (G1M, {번호: G2A}, G1T, 면 수)"""
    unit, nu, head, cache = a
    from PIL import Image
    h = hashlib.sha256(nu + head)
    for f in [DATA / (unit + '.npz'), DATA / (unit + '.png'), HERE / ('unit_%s.py' % unit)] + [HERE / n for n in ('g1m_troop.py', 'lay.py', 'motion.py', 'foot.py', 'horse.py', 'engine.py', 'man.py', 'beast.py', 'troopbind.py')] + \
            [HERE.parents[0] / 'ships' / 'g1m_ship.py', HERE.parents[0] / 'motion' / 'g2a.py']:
        if f.is_file():
            h.update(f.name.encode() + f.read_bytes())
    at = Path(cache) / ('%s_%s.pickle' % (unit, h.hexdigest()[:20]))
    if at.is_file():
        return pickle.loads(at.read_bytes())
    import g1m_troop
    g1m, clips, info = g1m_troop.build(nu, unit, DATA / (unit + '.npz'))
    img = np.asarray(Image.open(DATA / (unit + '.png')).convert('RGB'))
    out = g1m, clips, G.g1t(head, img, False), int(info['triangles'])
    at.parent.mkdir(parents=True, exist_ok=True)
    for old in at.parent.glob(unit + '_*.pickle'):
        old.unlink()
    at.write_bytes(pickle.dumps(out))
    return out


def make(files, dsfile: bytes, cidx, midx, objects, tag_id, used, node_file, entry_types, cache):
    """shipbind.make와 같은 꼴. clips의 본은 누선의 서 있기 동작, models·textures의 본은 누선의 것."""
    u4 = lambda *v: struct.pack('<%dI' % len(v), *v)
    P_NODES, P_ENTRY, P_CLIP = entry_types
    sd, main = files[S.SET_FILE], files[node_file]
    so, mo, do = ({o[3]: o for o in objects(x)} for x in (sd, main, dsfile))
    used |= set(do) | {struct.unpack_from('<I', e, 0x24)[0] for ix in (cidx, midx) for e in ix.entries}
    body = lambda ix, k: rdbpatch.decompress(ix.raw(k))
    one = lambda d, o, h: struct.unpack('<I', S.value(d, o, h))[0]
    acts = {one(main, mo[a], P_IDS[0]): a for a in struct.unpack('<3I', S.value(sd, so[S.SET_NU], P_NODES))}
    assert set(acts) == {0, 2, 3} and all(one(main, mo[a], P_IDS[1]) == n for n, a in acts.items())
    parts = list(struct.unpack('<8I', body(cidx, PARTS_NU)))
    assert one(dsfile, do[S.DS_NU], P_PARTS) == PARTS_NU and parts[2] == parts[5] == 21
    parts[2] = parts[5] = 3
    rows = struct.unpack('<24I', body(cidx, S.KTID_NU))
    tex_of = lambda i: one(dsfile, do[rows[2 * i + 1]], S.P_G1T)
    tc, tn = rows[2 * next(i for i in (0, 4, 8) if tex_of(i) == S.TEX_C) + 1], rows[2 * next(i for i in (1, 5, 9) if tex_of(i) == S.TEX_N) + 1]
    nu, head_c, head_n = body(cidx, G.G1M_NU), body(midx, S.TEX_C), body(midx, S.TEX_N)
    with ProcessPoolExecutor(4) as pool:
        built = list(pool.map(_one, [(u, nu, head_c, str(cache)) for u in UNITS]))
    out = dict(sets={}, nodes={}, entries={}, ds={}, clips=[], models=[], textures=[], ids={}, g1m={}, notes=[])
    new = lambda *what: tag_id('troop:' + ':'.join(what), used)
    flat, on, pn = new('g1t:n'), new('tex:n'), new('parts')
    out['textures'].append((S.TEX_N, flat, G.g1t(head_n, np.full((16, 16, 3), (128, 128, 255), np.uint8), True)))
    out['ds'][on] = S.patched(dsfile, do[tn], on, {S.P_G1T: u4(flat)})
    out['models'].append((PARTS_NU, pn, u4(*parts)))
    for unit, (g1m, clips, g1t, faces) in zip(UNITS, built):
        order = []
        for n in range(4):
            a = acts[n if n in acts else 0]
            e = one(main, mo[a], P_ENTRY)
            c, en, no = new(unit, 'clip', str(n)), new(unit, 'entry', str(n)), new(unit, 'node', str(n))
            out['clips'].append((G.CLIPS['idle'], c, clips[n]))
            out['entries'][en] = S.patched(main, mo[e], en, {P_CLIP: u4(c)})
            out['nodes'][no] = S.patched(main, mo[a], no, {P_ENTRY: u4(en), P_IDS[0]: u4(n), P_IDS[1]: u4(n)})
            order.append(no)
        gm, kt, ti, oc, ko, ds, ob, st = (new(unit, x) for x in ('g1m', 'ktid', 'g1t:c', 'tex:c', 'ktidobj', 'ds', 'obj', 'set'))
        out['textures'].append((S.TEX_C, ti, g1t))
        r = list(rows)
        for i in (0, 4, 8):
            r[2 * i + 1], r[2 * i + 3] = oc, on
        out['models'] += [(G.G1M_NU, gm, g1m), (S.KTID_NU, kt, u4(*r))]
        out['ds'][oc] = S.patched(dsfile, do[tc], oc, {S.P_G1T: u4(ti)})
        out['ds'][ko] = S.patched(dsfile, do[S.KTID_OBJ_NU], ko, {S.P_KTID: u4(kt)})
        out['ds'][ds] = S.patched(dsfile, do[S.DS_NU], ds, {S.P_G1M: u4(gm), S.P_KTIDOBJ: u4(ko), P_PARTS: u4(pn)})
        out['sets'][ob] = S.patched(sd, so[S.OBJ_NU], ob, {S.P_DS: u4(ds)})
        out['sets'][st] = resized(sd, so[S.SET_NU], st, {S.P_MODEL: u4(ob), P_NODES: u4(*order), P_ZEROS: bytes(16)})
        out['ids'][unit], out['g1m'][unit] = st, gm
        out['notes'].append(dict(unit=unit, set='%08x' % st, g1m='%08x' % gm, bytes=len(g1m), triangles=faces))
    return out
