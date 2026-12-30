"""새 배 네 척을 게임 자료에 더하는 묶기(2026-12-26, ships1226). tools/motion/duelbind.py가 불러 일기토 동작 묶기와 한 묶음으로 만든다.

배 하나가 게임에서 이어지는 길(판 1a4a447d):
  동작 묶음(형 D186CEEB, 파일 2082AD97) -> 물체(C4B9B28D, 2082AD97) -> 모형 묶음(D40B3C8F, B290631C) -> G1M, 질감 표(3059B9C3 -> KTID 파일 -> FF7DBFD4 -> G1T)
  동작 묶음 -> 동작 항목 셋(11A85121, 파일 셋) -> 동작 자료(34F2EC8B) -> G2A
배(모형 표 종류 1)를 만드는 1C4F70의 물체 번호는 동작 묶음 번호다(누선 6FF8B344). 원작 물체·파일은 하나도 바꾸지 않고 새 번호를 더하기만 한다.
"""
from __future__ import annotations

import struct
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
for p in (HERE, HERE.parents[0] / 'motion', HERE.parents[0]):
    if str(p) not in sys.path:
        sys.path.insert(0, str(p))
import g1m_ship as G  # noqa: E402
import rdbpatch  # noqa: E402

SHIPS = ('panok', 'turtle', 'atake', 'seki')
SET_NU, OBJ_NU, DS_NU, KTID_OBJ_NU, KTID_NU = 0x6FF8B344, 0x0D728B86, 0x2919B9C3, 0x348B2354, 0xE07D49A8
SET_FILE, DS_FILE = 0x2082AD97, 0xB290631C
P_MODEL, P_DS, P_G1M, P_KTIDOBJ, P_KTID, P_G1T = 0x68A6F779, 0x0B6E1578, 0x8AB68B3F, 0xF92C5190, 0x7A1E1EF8, 0x6C7321D2
TEX_C, TEX_N = 0xC056ECDC, 0x4140178E            # 누선의 큰 색·노멀(머리 본보기)


def load(name):
    with np.load(HERE / 'data' / f'{name}.npz') as z:
        return {k: z[k] for k in z.files}


def sources(game: Path | None = None):
    import duelbind
    g = (game or duelbind.game_dir()) / '0002'
    c, m, r = (rdbpatch.Index(g / (n + '.rdb')) for n in ('CharacterEditor', 'MaterialEditor', 'RRPreview'))
    body = lambda ix, k: rdbpatch.decompress(ix.raw(k))
    return dict(g1m=body(c, G.G1M_NU), g1t_c=body(m, TEX_C), g1t_n=body(m, TEX_N), clips={k: body(r, v) for k, v in G.CLIPS.items()})


def read_g1t(b: bytes) -> np.ndarray:
    """첫 단계(BC1)를 푼다."""
    n = 1 << (b[38] & 15)
    a = np.frombuffer(b, np.uint8, n * n // 2, 56).reshape(-1, 8)
    c, bits = a[:, :4].copy().view('<u2').astype(int), a[:, 4:].copy().view('<u4').ravel()
    f = lambda x: np.stack([(x >> 11 & 31) * 255 / 31, (x >> 5 & 63) * 255 / 63, (x & 31) * 255 / 31], -1)
    c0, c1 = f(c[:, 0]), f(c[:, 1])
    four = (c[:, 0] > c[:, 1])[:, None]
    P = np.stack([c0, c1, np.where(four, (2 * c0 + c1) / 3, (c0 + c1) / 2), np.where(four, (c0 + 2 * c1) / 3, 0)], 1)
    ix = np.stack([bits >> (2 * k) & 3 for k in range(16)], 1)
    px = np.take_along_axis(P, ix[:, :, None].repeat(3, 2), 1)
    return px.reshape(n // 4, n // 4, 4, 4, 3).transpose(0, 2, 1, 3, 4).reshape(n, n, 3)


# ---------------------------------------------------------------- 물체
WIDTH = {0: 1, 1: 1, 2: 2, 3: 2, 4: 4, 5: 4, 6: 8, 7: 8, 8: 4, 9: 8, 10: 16, 11: 8, 12: 12, 13: 16}


def patched(d: bytes, o, oid: int, change: dict) -> bytes:
    """물체 o의 복사본: 번호는 oid, change의 속성은 같은 길이의 새 값."""
    p, _, size, _, typ, n = o
    out = bytearray(d[p:p + size])
    q, left = 0x18 + 12 * n, dict(change)
    for k in range(n):
        t, c, h = struct.unpack_from('<III', out, 0x18 + 12 * k)
        w = c * WIDTH[t]
        if h in left:
            v = left.pop(h)
            assert len(v) == w, '%08x: 속성 %08x의 길이' % (oid, h)
            out[q:q + w] = v
        q += w
    assert q == size and not left, '%08x: 속성 자리가 맞지 않음' % o[3]
    struct.pack_into('<I', out, 0x0C, oid)
    return bytes(out)


def value(d: bytes, o, prop: int) -> bytes:
    p, _, size, _, _, n = o
    q = p + 0x18 + 12 * n
    for k in range(n):
        t, c, h = struct.unpack_from('<III', d, p + 0x18 + 12 * k)
        w = c * WIDTH[t]
        if h == prop:
            return d[q:q + w]
        q += w
    raise KeyError('%08x' % prop)


def make(files, dsfile: bytes, cidx, midx, ridx, objects, tag_id, used, node_file, entry_types):
    """새 배의 물체와 파일. files = {KIDS 파일 번호: 바이트}(원작), dsfile = B290631C.
    돌려주는 것: sets {번호: 물체}(2082AD97), nodes·entries(동작 항목 파일들), ds(B290631C), clips [(본, 번호, G2A)],
    models·textures [(본 번호, 새 번호, 바이트)], ids {배: 동작 묶음 번호}, notes"""
    from PIL import Image
    u4 = lambda *v: struct.pack('<%dI' % len(v), *v)
    P_NODES, P_ENTRY, P_CLIP = entry_types
    sd, main = files[SET_FILE], files[node_file]
    so, mo, do = ({o[3]: o for o in objects(x)} for x in (sd, main, dsfile))
    used |= set(do) | {struct.unpack_from('<I', e, 0x24)[0] for ix in (cidx, midx) for e in ix.entries}
    body = lambda ix, k: rdbpatch.decompress(ix.raw(k))
    one = lambda d, o, h: struct.unpack('<I', value(d, o, h))[0]
    # 누선의 길이 읽은 대로인가
    assert one(sd, so[SET_NU], P_MODEL) == OBJ_NU and one(sd, so[OBJ_NU], P_DS) == DS_NU
    assert one(dsfile, do[DS_NU], P_G1M) == G.G1M_NU and one(dsfile, do[DS_NU], P_KTIDOBJ) == KTID_OBJ_NU and one(dsfile, do[KTID_OBJ_NU], P_KTID) == KTID_NU
    acts = struct.unpack('<3I', value(sd, so[SET_NU], P_NODES))
    act = {}
    for a in acts:
        e = one(main, mo[a], P_ENTRY)
        act[one(main, mo[e], P_CLIP)] = (a, e)
    assert set(act) == set(G.CLIPS.values()), '누선 동작 셋이 아님'
    rows = struct.unpack('<24I', body(cidx, KTID_NU))
    tex_of = lambda i: one(dsfile, do[rows[2 * i + 1]], P_G1T)
    assert rows[::2] == tuple(range(12)) and tex_of(0) and {tex_of(0), tex_of(4), tex_of(8)} >= {TEX_C} and {tex_of(1), tex_of(5), tex_of(9)} >= {TEX_N}
    tc, tn = rows[2 * next(i for i in (0, 4, 8) if tex_of(i) == TEX_C) + 1], rows[2 * next(i for i in (1, 5, 9) if tex_of(i) == TEX_N) + 1]
    nu, clips = body(cidx, G.G1M_NU), {k: G.g2a.parse(body(ridx, v)) for k, v in G.CLIPS.items()}
    head_c, head_n = body(midx, TEX_C), body(midx, TEX_N)
    sk = G.skeleton(nu)
    out = dict(sets={}, nodes={}, entries={}, ds={}, clips=[], models=[], textures=[], ids={}, notes=[])
    for name in SHIPS:
        d = load(name)
        plan = G.oar_plan(d['oar'])
        new = lambda what: tag_id('ship:%s:%s' % (name, what), used)
        order = []
        for k, src in G.CLIPS.items():
            a, e = act[src]
            c = new('clip:' + k)
            clip = G.make_clip(clips[k], sk, plan)
            data = G.g2a.build(clip)
            assert G.g2a.parse(data).frames == clips[k].frames
            out['clips'].append((src, c, data))
            en, no = new('entry:' + k), new('node:' + k)
            out['entries'][en] = patched(main, mo[e], en, {P_CLIP: u4(c)})
            out['nodes'][no] = patched(main, mo[a], no, {P_ENTRY: u4(en)})
            order.append((a, no))
        order = [dict(order)[a] for a in acts]
        g1m, ktid, ti, tj = new('g1m'), new('ktid'), new('g1t:c'), new('g1t:n')
        img = {k: np.asarray(Image.open(HERE / 'data' / f'{name}_{k}.png').convert('RGB')) for k in 'cn'}
        out['textures'] += [(TEX_C, ti, G.g1t(head_c, img['c'], False)), (TEX_N, tj, G.g1t(head_n, img['n'], True))]
        oc, on = new('tex:c'), new('tex:n')
        out['ds'][oc] = patched(dsfile, do[tc], oc, {P_G1T: u4(ti)})
        out['ds'][on] = patched(dsfile, do[tn], on, {P_G1T: u4(tj)})
        r = list(rows)
        for i in (0, 4, 8):
            r[2 * i + 1], r[2 * i + 3] = oc, on
        model = G.build(nu, clips['idle'], d)
        out['models'] += [(G.G1M_NU, g1m, model), (KTID_NU, ktid, u4(*r))]
        ko, ds, ob, st = new('ktidobj'), new('ds'), new('obj'), new('set')
        out['ds'][ko] = patched(dsfile, do[KTID_OBJ_NU], ko, {P_KTID: u4(ktid)})
        out['ds'][ds] = patched(dsfile, do[DS_NU], ds, {P_G1M: u4(g1m), P_KTIDOBJ: u4(ko)})
        out['sets'][ob] = patched(sd, so[OBJ_NU], ob, {P_DS: u4(ds)})
        out['sets'][st] = patched(sd, so[SET_NU], st, {P_MODEL: u4(ob), P_NODES: u4(*order)})
        out['ids'][name] = st
        out['notes'].append(dict(ship=name, set='%08x' % st, g1m='%08x' % g1m, bytes=len(model), triangles=int(len(d['tri']))))
    return out
