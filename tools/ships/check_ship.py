"""새 배 모형 검사: 누선 왕복이 바이트까지 같은가, 새 배를 되읽어 세 동작으로 움직였을 때 노 뿌리가 뱃전에 붙어 있는가.

  uv run --no-project --with numpy --with pillow python -X utf8 tools/ships/check_ship.py [--out 폴더]   # --out: 되읽은 모양을 npz로 남긴다
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import g1m_ship as G  # noqa: E402
import shipbind as B  # noqa: E402

out = Path(sys.argv[sys.argv.index('--out') + 1]) if '--out' in sys.argv else None
src = B.sources()
nu, clips = src['g1m'], {k: G.g2a.parse(v) for k, v in src['clips'].items()}


def same_roundtrip():
    head, ch = G.chunks(nu)
    gh, secs = G.sections(dict(ch)['G1MG'])
    assert G.join(head, [(n, G.join_sections(gh, secs) if n == 'G1MG' else c) for n, c in ch]) == nu, '왕복 바이트가 다름'
    ms, _ = G.read_mesh(nu)
    return len(ms)


def pose(b, clip, f):
    """되읽은 모형을 동작의 f 프레임으로: (자리, 법선, UV, 삼각형)"""
    sk, inv = G.skeleton(b), G.inverse_binds(b)
    ms, pal = G.read_mesh(b)
    w = G.world(sk, clip, f)
    P, N, U, T, K = [], [], [], [], []
    base = 0
    for s, v, ix in ms:
        slots = v['bone'][:, 0] // 3
        assert (v['bone'][:, 0] % 3 == 0).all() and slots.max() < len(pal[s[2]]) and ix.max() < len(v) and len(ix) == s[13] and len(v) == s[11]
        M = np.stack([w[pal[s[2]][k][2]] @ inv[pal[s[2]][k][0]] for k in range(len(pal[s[2]]))])[slots]
        P.append(np.einsum('nij,nj->ni', M[:, :3, :3], v['pos'].astype(float)) + M[:, :3, 3])
        N.append(np.einsum('nij,nj->ni', M[:, :3, :3], v['nrm'].astype(float)))
        U.append(v['uv']); T.append(ix.reshape(-1, 3).astype(int) + base); K.append(np.full(len(ix) // 3, s[6])); base += len(v)
    return np.concatenate(P), np.concatenate(N), np.concatenate(U), np.concatenate(T), np.concatenate(K)


print('누선 왕복 같음, 조각', same_roundtrip())
bad = 0
for name in B.SHIPS:
    d = B.load(name)
    b = G.build(nu, clips['idle'], d)
    sk = G.skeleton(b)
    plan = G.oar_plan(d['oar'])
    mine = {k: G.make_clip(c, sk, plan) for k, c in clips.items()}
    mine = {k: G.g2a.parse(G.g2a.build(c)) for k, c in mine.items()}
    # 쉬는 동작 첫 프레임 = 만든 모양(배 전체 뼈의 움직임만 다름)
    p, n, uv, t, _ = pose(b, mine['idle'], 0)
    body = G.world(sk, mine['idle'], 0)[2]
    q = (p - body[:3, 3]) @ body[:3, :3]
    want = d['pos'][d['tri'].astype(int)].reshape(-1, 3)
    got = q[t].reshape(-1, 3)
    A = np.sort(np.round(want.reshape(-1, 9).sum(1), 1)); C = np.sort(np.round(got.reshape(-1, 9).sum(1), 1))
    err = float(np.abs(A - C).max())
    fn = np.cross(p[t[:, 1]] - p[t[:, 0]], p[t[:, 2]] - p[t[:, 0]])
    wind = float(((fn * n[t].mean(1)).sum(1) > 0).mean())
    # 노 뿌리(뱃전에 닿는 곳)가 동작 내내 얼마나 미끄러지나
    drift = {}
    for k, c in mine.items():
        if k == 'sink':
            continue
        far = 0.
        for f in range(0, c.frames, 5):
            w, r = G.world(sk, c, f), G.world(sk, mine['idle'], 0)
            for bone, (root, ks) in plan.items():
                rel = np.linalg.inv(w[2]) @ w[bone] @ np.linalg.inv(np.linalg.inv(r[2]) @ r[bone])
                for i in ks:
                    x = np.append(d['oar'][i - 1][:3], 1.0)
                    far = max(far, float(np.linalg.norm((rel @ x - x)[:3])))
        drift[k] = round(far, 1)
    tex = {}
    for kind in ('c', 'n'):
        im = np.asarray(Image.open(HERE / 'data' / f'{name}_{kind}.png').convert('RGB'))
        g = G.g1t(src['g1t_' + kind], im, kind == 'n')
        a = B.read_g1t(g)
        tex[kind] = (len(g), round(float(np.sqrt(((a.astype(float) - im) ** 2).mean())), 2))
    ok = err < 1.5 and wind > .985 and max(drift.values()) < 12 and tex['c'][1] < 9 and tex['n'][1] < 9
    bad += not ok
    print(name, 'OK' if ok else 'BAD', '바이트', len(b), '삼각형', len(t), '모양 차이', round(err, 2), '바깥 면', round(wind, 3), '노 뿌리 미끄러짐', drift, '그림(크기, 오차)', tex)
    if out:
        out.mkdir(parents=True, exist_ok=True)
        for k, f in (('idle', 0), ('move', 8), ('move', 23), ('sink', 200)):
            p, n, uv, t, _ = pose(b, mine[k], f)
            np.savez(out / f'{name}_{k}{f}.npz', p=p, n=n, uv=uv, t=t)


def follow(folder: Path):
    """묶기 파일을 색인에 넣은 것처럼 읽어, 동작 묶음 번호에서 모형·질감·동작까지 따라간다."""
    import base64, json, struct
    import duelbind as D
    import rdbpatch as R
    j = json.loads((folder / 'duel_motion.json').read_text(encoding='utf-8'))
    ix, bank = {}, {}
    game = D.game_dir() / '0002'
    known = [game.parent / 'AI_TacticsMod' / 'build' / 'input_package' / 'duel_motion.json', folder / 'duel_motion.json']
    for g in j['indexes']:
        i = ix.get(g['index']) or D.original_index(game / (g['index'] + '.rdb'), known)   # 배(30)와 부대(31)가 같은 색인을 쓴다
        for r in g['records']:
            e = base64.b64decode(r['patched_entry'])
            if r['original_entry']:
                k = i.entry_index(r['ktid'])
                assert i.entries[k] == base64.b64decode(r['original_entry'])
                i.entries[k] = e
            else:
                assert r['ktid'] not in i.by_ktid
                i.by_ktid[r['ktid']] = [len(i.entries)]
                i.entries.append(e)
        ix[g['index']], bank[g['index'], g['bank']] = i, (folder / g['file']).read_bytes()

    def read(name, ktid):
        e = ix[name].entries[ix[name].entry_index(ktid)]
        off, size, b, _ = R.Index.locator(e)
        raw = bank[name, b][off:off + size] if (name, b) in bank else ix[name].raw(ktid)
        body = R.decompress(raw)
        assert struct.unpack_from('<Q', e, 0x18)[0] == len(body)
        return body
    K = 'KIDSSystemResource'
    sd, dsf = read(K, B.SET_FILE), read(K, B.DS_FILE)
    nodes = {k: read(K, k) for k in D.NODE_FILES}
    obj = lambda d: {o[3]: o for o in D.objects(d)}
    so, do, no = obj(sd), obj(dsf), {k: obj(v) for k, v in nodes.items()}
    one = lambda d, o, h: struct.unpack_from('<I', B.value(d, o, h))[0]
    for x in j['ships']:
        st = int(x['set'], 16)
        ds = one(sd, so[one(sd, so[st], B.P_MODEL)], B.P_DS)
        d = B.load(x['ship'])
        g = read('CharacterEditor', one(dsf, do[ds], B.P_G1M))
        assert g == G.build(nu, clips['idle'], d)
        rows = struct.unpack('<24I', read('CharacterEditor', one(dsf, do[one(dsf, do[ds], B.P_KTIDOBJ)], B.P_KTID)))
        size = []
        for t in rows[1::2]:
            k = one(dsf, do[t], B.P_G1T)
            size.append(len(read('MaterialEditor', k)))
        assert size.count(max(size)) == 6
        for a in struct.unpack('<3I', B.value(sd, so[st], D.P_NODES)):
            ent = {one(nodes[k], no[k][a], D.P_ENTRY) for k in D.NODE_FILES}
            assert len(ent) == 1
            c = {one(nodes[k], no[k][ent.copy().pop()], D.P_CLIP) for k in D.NODE_FILES if next(iter(ent)) in no[k]}
            assert len(c) == 1
            G.g2a.parse(read('RRPreview', c.pop()))
        print('묶기 따라가기', x['ship'], x['set'], 'OK 질감 줄', size)


if '--bind' in sys.argv:
    follow(Path(sys.argv[sys.argv.index('--bind') + 1]))
if out:
    for k, f in (('idle', 0), ('move', 8)):
        p, n, uv, t, m = pose(nu, clips[k], f)
        np.savez(out / f'nusen_{k}{f}.npz', p=p, n=n, uv=uv, t=t, m=m)
sys.exit(bad)
