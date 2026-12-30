"""묶은 자료(build/duel_motion)를 게임이 읽는 길대로 되짚어 본다: 동작 묶음 -> 물체 -> 모형 묶음 -> 모형·조각 수·질감, 동작 넷 -> 동작 자료(troops1227).

  uv run --no-project --with numpy --with pillow python -X utf8 tools/troops/check_bind.py [--bind build/duel_motion]
원작 색인은 읽기만 한다. 우리 항목은 묶음의 json에서 읽어 메모리에서 겹친다.
"""
import argparse
import base64
import glob
import hashlib
import json
import pickle
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
for p in (HERE, HERE.parents[0] / 'ships', HERE.parents[0] / 'motion', HERE.parents[0]):
    sys.path.insert(0, str(p))
import duelbind as D  # noqa: E402
import g2a  # noqa: E402
import rdbpatch  # noqa: E402
import shipbind as S  # noqa: E402
import troopbind as T  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument('--bind', default='build/duel_motion')
ap.add_argument('--cache', default='build/troop_cache')
a = ap.parse_args()
bind, game = Path(a.bind), D.game_dir()
j = json.loads((bind / 'duel_motion.json').read_text(encoding='utf-8'))
data = {}
for g in j['indexes']:
    b = (bind / g['file']).read_bytes()
    assert hashlib.sha256(b).hexdigest() == g['bank_sha256']
    for r in g['records']:
        e = base64.b64decode(r['patched_entry'])
        n = struct.unpack_from('<Q', e, 0x10)[0]
        where = e[len(e) - n:].split(b'\0')[0].decode()          # 게임이 읽는 자리: offset@size#bank
        off, rest = where.split('@')
        size, bank = rest.split('#')
        assert int(bank, 16) == g['bank'] and struct.unpack_from('<I', e, 0x24)[0] == r['ktid'] and (g['index'], r['ktid']) not in data
        data[g['index'], r['ktid']] = rdbpatch.decompress(b[int(off, 16):int(off, 16) + int(size, 16)])
known = (bind / 'duel_motion.json', game / 'AI_TacticsMod' / 'build' / 'input_package' / 'duel_motion.json')
orig = {n: D.original_index(game / '0002' / (n + '.rdb'), known) for n in ('CharacterEditor', 'MaterialEditor')}
get = lambda ix, k: data[ix, k] if (ix, k) in data else rdbpatch.decompress(orig[ix].raw(k))
sd, ds, main = (data['KIDSSystemResource', k] for k in (S.SET_FILE, S.DS_FILE, D.NODE_KTID))
so, do, mo = ({o[3]: o for o in D.objects(x)} for x in (sd, ds, main))
one = lambda d, o, h: struct.unpack('<I', S.value(d, o, h))[0]
other = data['KIDSSystemResource', D.NODE_FILES[2]]
oo = {o[3]: o for o in D.objects(other)}
bad = 0
for note in j['troops']:
    unit, st = note['unit'], int(note['set'], 16)
    g1m, clips, g1t, _ = pickle.loads(Path(glob.glob('%s/%s_*.pickle' % (a.cache, unit))[0]).read_bytes())
    d = one(sd, so[one(sd, so[st], S.P_MODEL)], S.P_DS)
    nodes = struct.unpack('<4I', S.value(sd, so[st], D.P_NODES))
    acts = {}
    for n in nodes:
        k = one(main, mo[n], D.P_ID)
        assert k == one(main, mo[n], D.P_ID2)
        e = one(main, mo[n], D.P_ENTRY)
        acts[k] = data['RRPreview', one(main, mo[e], D.P_CLIP)]
        assert one(other, oo[e], D.P_CLIP) == one(main, mo[e], D.P_CLIP)
    rows = struct.unpack('<24I', get('CharacterEditor', one(ds, do[one(ds, do[d], S.P_KTIDOBJ)], S.P_KTID)))
    tex = [get('MaterialEditor', one(ds, do[rows[2 * i + 1]], S.P_G1T)) for i in range(12)]
    parts = struct.unpack('<8I', get('CharacterEditor', one(ds, do[d], T.P_PARTS)))
    ms = dict(T.G.chunks(g1m)[1])['G1MS']
    nb = struct.unpack_from('<H', ms, 20)[0]
    ok = [struct.unpack_from('<H', ms, 28 + 2 * nb)[0] == nb - 1,                                          # 게임이 지도 위로 옮기는 마지막 뼈(D89DE0)
          get('CharacterEditor', one(ds, do[d], S.P_G1M)) == g1m == get('CharacterEditor', int(note['g1m'], 16)), acts == clips, sorted(acts) == [0, 1, 2, 3],
          all(tex[i] == g1t for i in (0, 4, 8)), len({tex[i] for i in (1, 5, 9)}) == 1 and len(tex[1]) < 400, parts[2] == parts[5] == 3,
          S.value(sd, so[st], T.P_ZEROS) == bytes(16), all(g2a.parse(c).frames > 30 for c in acts.values())]
    if not all(ok):
        bad += 1
        print(unit, ok)
print('부대 %d종, 길이 어긋난 것 %d' % (len(j['troops']), bad))
sys.exit(1 if bad else 0)
