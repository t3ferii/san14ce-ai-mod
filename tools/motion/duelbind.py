"""Duel motion bind (2026-12-17, user 「비슷한 행동이면 우리가정한걸로 묶으면 안돼?」, 「자료 고쳐서 묶고」, 「모드 해제할때 정상으로
되돌아가기만하면 되지뭐」).

The person motion sets of the original duel are 25 lists in KIDSSystemResource.rdb object 2082ad97 (object type d186ceeb, property
7245dd82 = the set's motion nodes, property 9a025f22 = as many zeros). 12 of them hold only the 21 ids the original duel asks for, so a
fighter of such a set (장비) plays nothing when the relay duel asks for 단타 12 / 14, 막기 31 / 33, 회피 34 / 36 ... (local616).
This tool appends the nodes of WANT that a set lacks, taken from the one set that has every id (57 ids), to all 25 lists. Nothing else of
the object changes; the nodes themselves (other KIDS files) are not touched.

Output (--out, default build/duel_motion): duel_motion.bin = the rebuilt object as one IDRK record (the new bank file's bytes),
duel_motion.json = the index entry before and after (distribution/SplitManage.ps1 Get-MotionBindPlan installs it: bank file
0002/KIDSSystemResource.rdb.bin30 + that one index entry; removal puts the original entry bytes back and deletes the bank file).
The game folder is only read.

2026-12-26 (ships1226): the same bind also carries the four new ships of the scenario editor (tools/ships/shipbind.py: new objects and
files, no original one changes). They share KIDSSystemResource file 2082ad97 with the duel sets, so there is one bind: its records in
CharacterEditor.rdb (models) and MaterialEditor.rdb (textures) are optional groups - an index another mod changed skips only the ships.
2026-12-27 (troops1227): and the 32 land units (tools/troops/troopbind.py). Their models and textures are groups of their own, in bank 31 of
the same two indexes ("part": "troops"), so a package without those two files still binds everything else.
Needs numpy and pillow: uv run --no-project --with numpy --with pillow python -X utf8 tools/motion/duelbind.py

  python -X utf8 tools/motion/duelbind.py [--out build/duel_motion] [--check]
"""
from __future__ import annotations

import argparse
import base64
import hashlib
import json
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'ships'))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'troops'))
import rdbpatch  # noqa: E402
import shipbind  # noqa: E402
import troopbind  # noqa: E402

SET_KTID, NODE_KTID = 0x2082AD97, 0x285CB0C3
NODE_FILES = (0xF589E402, 0x285CB0C3, 0xD14D76EF)   # the same 867 nodes in three files; the motion entries are in the last two
SET_TYPE, NODE_TYPE, ENTRY_TYPE = 0xD186CEEB, 0x11A85121, 0x34F2EC8B
P_NODES, P_ZEROS, P_ID, P_ID2, P_ENTRY, P_FX, P_CLIP = 0x7245DD82, 0x9A025F22, 0x05D92ACC, 0x7FB88531, 0x9E1E3953, 0xE1773A02, 0x1927F731
P_FX_TIME, P_FX_SELF = 0xBD84E645, 0x71DD9B9A   # an effect object's event frames (floats, 60 a second) and, in type a99dfa37, its own id
BANK = 30
# from the set that has every id: 단타 12 / 14, 막기 31 / 33, 회피 34 / 36 (src/duel_manual_script.h act_pose)
WANT = (12, 14, 31, 33, 34, 36)
# new nodes (ids no set uses). local619: 강한 공격 16 / 17 = 27 / 29 with the wind-up shortened, 회피반격 40 = 26 with the wait
# and the dodge shortened, 기세 44 / 45. local620 (game run): the effects of a retimed node follow its clip (their event frames go
# through the same warp); 회피반격 of the right-hand rider 41 = its own dodge 36 then its single strike 14 (26 is the left rider's
# clip alone); 기세 44 / 45 = 손을 위로 48 with the gathering effects of 21 from frame FOCUS_FX[0] to FOCUS_FX[1]
NEW = (16, 17, 40, 41, 44, 45)
HEAVY_PREP, HEAVY_SWING = 20, 24   # 27 / 29 (a clip a weapon series): the wind-up takes 20 frames, the strike comes 24 after -> frame 44
# local623 (game run: one play a clip cut the long series 8 frames after the strike): every retimed 27 / 29 is HEAVY_LEN frames. The
# 120-frame series gives 96; the 80-frame series (55 after the retime) goes on into its own riding stance 9 / 11 (HEAVY_BLEND frames
# of cross-fade), so the DLL ends every one of them at the same frame.
HEAVY_LEN, HEAVY_BLEND = 96, 6
FOCUS_FX = (4.0, 112.0)
COUNTER1 = (30, 8)   # 41: frames of the dodge kept, frames blended into the strike -> strike at 30 - 8 + 27 = 49
COUNTER_WARP = ((0, 0), (66, 14), (90, 38), (102, 44), (150, 92))  # 26: dodge 80 -> 28, counter 108 -> 50, through by 74


def game_dir() -> Path:
    try:
        import san14_paths
        return Path(san14_paths.game_root())
    except Exception:
        return Path((Path(__file__).resolve().parents[3] / 'game_root.txt').read_text(encoding='utf-8').strip())


def objects(d: bytes):
    """(offset, end with padding, size, oid, type, properties [(type, count, hash, value offset, value bytes)])."""
    p = struct.unpack_from('<I', d, 8)[0]
    out = []
    while p < len(d):
        assert d[p:p + 8] == b'IDOK0000', hex(p)
        size, oid, typ, n = struct.unpack_from('<IIII', d, p + 8)
        end = (p + size + 3) & ~3
        out.append((p, min(end, len(d)), size, oid, typ, n))
        p = end
    return out


def props(d: bytes, o):
    p, _, size, _, _, n = o
    q = p + 0x18 + 12 * n
    out = []
    for k in range(n):
        t, c, h = struct.unpack_from('<III', d, p + 0x18 + 12 * k)
        ln = c if t == 1 else 4 * c
        out.append((t, c, h, d[q:q + ln]))
        q += ln
    assert q == p + size, 'property sizes do not fill the object %08x' % o[3]
    return out


def build_object(oid: int, typ: int, pr) -> bytes:
    body = b''.join(struct.pack('<III', t, c, h) for t, c, h, _ in pr) + b''.join(v for _, _, _, v in pr)
    return b'IDOK0000' + struct.pack('<IIII', 0x18 + len(body), oid, typ, len(pr)) + body


def node_ids(idx) -> dict:
    d = rdbpatch.decompress(idx.raw(NODE_KTID))
    out = {}
    for o in objects(d):
        if o[4] != NODE_TYPE:
            continue
        p, _, size, oid, _, n = o
        q = p + 0x18 + 12 * n   # every node property is 4 bytes a value
        for k in range(n):
            t, c, h = struct.unpack_from('<III', d, p + 0x18 + 12 * k)
            if h == P_ID:
                out[oid] = struct.unpack_from('<I', d, q)[0]
            q += 4 * c
    return out


def person_sets(d: bytes, ids: dict):
    """The 25 duel sets: {set oid: {person id: node oid}} in file order."""
    out = {}
    for o in objects(d):
        if o[4] != SET_TYPE:
            continue
        pr = {h: (c, v) for t, c, h, v in props(d, o)}
        c, v = pr[P_NODES]
        nodes = struct.unpack('<%dI' % c, v)
        m = {ids[x]: x for x in nodes if x in ids}
        if len(m) >= 21:
            assert len(m) == c, 'a set with unknown nodes'
            out[o[3]] = m
    return out


def rebuild(d: bytes, ids: dict):
    sets = person_sets(d, ids)
    assert len(sets) == 25, 'expected 25 person duel sets, found %d' % len(sets)
    donor = max(sets.values(), key=len)
    assert all(i in donor for i in WANT), 'no set holds every wanted id'
    out = bytearray(d[:struct.unpack_from('<I', d, 8)[0]])
    added = {}
    for o in objects(d):
        p, end, size, oid, typ, n = o
        if oid not in sets:
            out += d[p:end]
            continue
        add = [donor[i] for i in WANT if i not in sets[oid]]
        added[oid] = [i for i in WANT if i not in sets[oid]]
        pr = []
        for t, c, h, v in props(d, o):
            if h == P_NODES:
                v, c = v + struct.pack('<%dI' % len(add), *add), c + len(add)
            elif h == P_ZEROS:
                assert c == len(sets[oid]) and not any(v), 'the zero array is not what was read'
                v, c = v + bytes(4 * len(add)), c + len(add)
            pr.append((t, c, h, v))
        b = build_object(oid, typ, pr)
        out += b + bytes((-len(b)) % 4)
    struct.pack_into('<I', out, 0x18, len(out))
    assert struct.unpack_from('<I', d, 0x18)[0] == len(d), 'blob size field'
    return bytes(out), added


def strike_frame(g2a, anim) -> int:
    """The frame where the bones turn fastest (rotation speed summed over the bones, 5-frame mean)."""
    import math
    sp = []
    for f in range(anim.frames):
        e = 0.0
        for b in anim.bones:
            t = b.track(0)
            if t:
                e += math.sqrt(sum(x * x for x in g2a.eval_track(t, anim.frames, f + 0.5, True)))
        sp.append(e)
    sm = [sum(sp[max(0, i - 2):i + 3]) for i in range(len(sp))]
    return sm.index(max(sm))


def tag_id(tag: str, used: set) -> int:
    import zlib
    v = zlib.crc32(('san14mod:duel:' + tag).encode()) & 0xFFFFFFFF
    while v in used or v in (0, 0xFFFFFFFF):
        v = (v + 1) & 0xFFFFFFFF
    used.add(v)
    return v


def with_props(d: bytes, o, oid: int, change: dict) -> bytes:
    pr = []
    for t, c, h, v in props(d, o):
        if h in change:
            v = change[h]
            c = len(v) // 4
        pr.append((t, c, h, v))
    assert all(h in {x[2] for x in pr} for h in change)
    return build_object(oid, o[4], pr)


def add_objects(d: bytes, new: dict) -> bytes:
    """The file with the objects of new {oid: bytes} put in by oid (the files are sorted by oid)."""
    head = struct.unpack_from('<I', d, 8)[0]
    objs = {o[3]: d[o[0]:o[0] + o[2]] for o in objects(d)}
    assert list(objs) == sorted(objs) and not (set(objs) & set(new))
    objs.update(new)
    out = bytearray(d[:head])
    for oid in sorted(objs):
        out += objs[oid] + bytes((-len(objs[oid])) % 4)
    struct.pack_into('<I', out, 0x10, len(objs))
    struct.pack_into('<I', out, 0x18, len(out))
    assert struct.unpack_from('<I', d, 0x10)[0] == len(objs) - len(new) and struct.unpack_from('<I', d, 0x18)[0] == len(d)
    return bytes(out)


def original_index(path: Path, known):
    """The index with our entries put back / taken out by the bind files in known (an installed bind), and what was undone."""
    idx = rdbpatch.Index(path)
    ours = {}
    for f in known:
        if not Path(f).is_file():
            continue
        j = json.loads(Path(f).read_text(encoding='utf-8'))
        groups = j['indexes'] if j.get('format') == 2 else [dict(index=j['index'], records=j['records'])]
        for g in groups:
            if g['index'] == idx.name:
                for r in g['records']:
                    ours[base64.b64decode(r['patched_entry'])] = base64.b64decode(r['original_entry']) if r.get('original_entry') else None
    keep = []
    for e in idx.entries:
        if e in ours:
            if ours[e] is not None:
                keep.append(ours[e])
        else:
            keep.append(e)
    idx.entries = keep
    idx.by_ktid = {}
    for i, e in enumerate(idx.entries):
        idx.by_ktid.setdefault(struct.unpack_from('<I', e, 0x24)[0], []).append(i)
    assert not {BANK, troopbind.BANK} & set(idx.used_banks()), '%s: bank %d or %d is in use (bound by an unknown build, or another mod)' % (idx.name, BANK, troopbind.BANK)
    return idx


def make(game: Path, known=(), cache='build/troop_cache'):
    import g2a
    import ops
    kidx = original_index(game / '0002' / 'KIDSSystemResource.rdb', known)
    ridx = original_index(game / '0002' / 'RRPreview.rdb', known)
    cidx, midx = (original_index(game / '0002' / (n + '.rdb'), known) for n in ('CharacterEditor', 'MaterialEditor'))
    files = {kt: rdbpatch.decompress(kidx.raw(kt)) for kt in NODE_FILES}
    sets_raw = kidx.raw(SET_KTID)
    sd = rdbpatch.decompress(sets_raw)
    main = files[NODE_KTID]
    obj = {o[3]: o for o in objects(main)}
    used = set(obj) | {o[3] for o in objects(sd)} | {struct.unpack_from('<I', e, 0x24)[0] for e in ridx.entries}
    for kt in NODE_FILES:
        assert all(main[obj[o[3]][0]:obj[o[3]][0] + o[2]] == files[kt][o[0]:o[0] + o[2]] for o in objects(files[kt]) if o[4] in (NODE_TYPE, ENTRY_TYPE)), \
            'the node files do not agree'
    def prop(o, h):
        return next(v for t, c, hh, v in props(main, o) if hh == h)
    ids = {oid: struct.unpack('<I', prop(o, P_ID))[0] for oid, o in obj.items() if o[4] == NODE_TYPE}
    sets = person_sets(sd, ids)
    assert len(sets) == 25, 'expected 25 person duel sets, found %d' % len(sets)
    donor = max(sets.values(), key=len)
    assert all(i in donor for i in WANT + (21, 26)) and not any(i in m for m in sets.values() for i in NEW)
    entry_of = lambda node: struct.unpack('<I', prop(obj[node], P_ENTRY))[0]
    clip_of = lambda entry: struct.unpack('<I', prop(obj[entry], P_CLIP))[0]
    fx = prop(obj[donor[21]], P_FX)
    new_nodes, new_entries, clips, node_for = {}, {}, [], {}
    bank = bytearray()
    rr_records = []

    fx_files = [kt for kt in NODE_FILES if any(o[4] == ENTRY_TYPE for o in objects(files[kt]))]
    new_fx = {}

    def new_clip(entry: int, anim, tag: str, note: dict) -> int:
        """A new motion entry (a copy of entry) for the clip anim; the clip goes to the RRPreview bank."""
        src = clip_of(entry)
        raw = ridx.raw(src)
        out = g2a.build(anim)
        assert g2a.parse(out).frames == anim.frames
        ktid = tag_id('clip:' + tag, used)
        rec = rdbpatch.idrk_entry(raw, out)
        e = bytearray(ridx.entries[ridx.entry_index(src)])
        struct.pack_into('<I', e, 0x24, ktid)
        patched = rdbpatch.repoint(bytes(e), len(bank), len(rec), BANK, len(out))
        rr_records.append(dict(ktid=ktid, offset=len(bank), size=len(rec), data_size=len(out), source='%08x' % src,
                               original_entry=None, patched_entry=base64.b64encode(patched).decode()))
        bank.extend(rec)
        oid = tag_id('entry:' + tag, used)
        new_entries[oid] = with_props(main, obj[entry], oid, {P_CLIP: struct.pack('<I', ktid)})
        clips.append(dict(tag=tag, source='%08x' % src, ktid='%08x' % ktid, frames=anim.frames, **note))
        return oid

    warps = {}
    def retimed(entry: int, warp, tag: str, tail: int = 0) -> int:
        anim = g2a.parse(rdbpatch.decompress(ridx.raw(clip_of(entry))))
        peak = None
        if warp is None:   # 강한 공격: the wind-up before the strike (the frame the bones turn fastest) takes HEAVY_PREP frames
            peak = strike_frame(g2a, anim)
            lead = peak - HEAVY_SWING
            assert lead > HEAVY_PREP and peak + 8 < anim.frames, 'clip: strike at %d of %d' % (peak, anim.frames)
            warp = ((0, 0), (lead, HEAVY_PREP), (anim.frames, anim.frames - lead + HEAVY_PREP))
        assert anim.frames == warp[-1][0], 'clip has %d frames' % anim.frames
        out = ops.warp_anim(anim, list(warp), warp[-1][1])
        if tail and out.frames < HEAVY_LEN:   # the short series: on into the riding stance of its own set
            stance = g2a.parse(rdbpatch.decompress(ridx.raw(clip_of(tail))))
            out = ops.concat(out, ops.trim(stance, 0, HEAVY_LEN - out.frames + HEAVY_BLEND), blend=HEAVY_BLEND, missing='hold')
        assert not tail or out.frames == HEAVY_LEN, 'heavy clip has %d frames' % out.frames
        oid = new_clip(entry, out, tag, dict(source_frames=warp[-1][0], source_strike=peak))
        warps[oid] = ops.Warp(list(warp))
        return oid

    def fx_copies(fx_bytes: bytes, tag: str, time_of) -> bytes:
        """Copies of the effect objects named in a node's effect list with every event frame through time_of."""
        out = []
        for x in struct.unpack('<%dI' % (len(fx_bytes) // 4), fx_bytes):
            o = obj[x]
            key = (x, tag)
            if key not in new_fx:
                oid = tag_id('fx:%s:%08x' % (tag, x), used)
                pr = []
                for t, c, h, v in props(main, o):
                    if h == P_FX_TIME:
                        v = struct.pack('<%df' % c, *[float(time_of(f, i, c)) for i, f in enumerate(struct.unpack('<%df' % c, v))])
                    elif h == P_FX_SELF and c == 1 and struct.unpack('<I', v)[0] == x:
                        v = struct.pack('<I', oid)
                    pr.append((t, c, h, v))
                new_fx[key] = (oid, build_object(oid, o[4], pr))
            out.append(new_fx[key][0])
        return struct.pack('<%dI' % len(out), *out)

    def node(src_node: int, pid: int, tag: str, change: dict) -> int:
        if tag not in node_for:
            oid = tag_id('node:' + tag, used)
            change = dict(change)
            change[P_ID] = change[P_ID2] = struct.pack('<I', pid)
            new_nodes[oid] = with_props(main, obj[src_node], oid, change)
            node_for[tag] = oid
        return node_for[tag]

    entry_new = {}
    entry_tail = {}
    def entry_for(entry: int, warp, kind: str, tail: int = 0) -> int:
        if (entry, kind) not in entry_new:
            entry_new[(entry, kind)] = retimed(entry, warp, '%s:%08x' % (kind, entry), tail)
            entry_tail[(entry, kind)] = tail
        assert entry_tail[(entry, kind)] == tail, 'sets with one 27 / 29 clip have different riding stances'
        return entry_new[(entry, kind)]

    fx21 = struct.unpack('<%dI' % (len(fx) // 4), fx)
    aura = [x for x in fx21 if len(next(v for t, c, h, v in props(main, obj[x]) if h == P_FX_TIME)) == 8]   # start + stop events: the gathering
    assert len(aura) == 2, 'expected two gathering effects on 21'
    aura_fx = struct.pack('<%dI' % len(aura), *aura)
    # 41: the right-hand rider's dodge 36, then its single strike 14
    e36, e14 = entry_of(donor[36]), entry_of(donor[14])
    a36 = g2a.parse(rdbpatch.decompress(ridx.raw(clip_of(e36))))
    a14 = g2a.parse(rdbpatch.decompress(ridx.raw(clip_of(e14))))
    counter1 = new_clip(e36, ops.concat(ops.trim(a36, 0, COUNTER1[0]), a14, blend=COUNTER1[1]), 'counter1', dict(parts='36+14'))
    shift14 = COUNTER1[0] - COUNTER1[1]
    add = {}
    for set_oid, m in sets.items():
        lst = [donor[i] for i in WANT if i not in m]
        for pid, src, stance in ((16, 27, 9), (17, 29, 11)):
            e = entry_of(m[src])
            ne = entry_for(e, None, 'heavy', entry_of(m[stance]))
            w = warps[ne]
            lst.append(node(m[src], pid, 'heavy%d:%08x' % (pid, e),
                            {P_ENTRY: struct.pack('<I', ne), P_FX: fx_copies(prop(obj[m[src]], P_FX), 'heavy:%08x' % e, lambda f, i, c, w=w: round(w.new(f), 3))}))
        e = entry_of(donor[26])
        ne = entry_for(e, COUNTER_WARP, 'counter')
        w = warps[ne]
        lst.append(node(donor[26], 40, 'counter', {P_ENTRY: struct.pack('<I', ne), P_FX: fx_copies(prop(obj[donor[26]], P_FX), 'counter', lambda f, i, c, w=w: round(w.new(f), 3))}))
        lst.append(node(donor[14], 41, 'counter1', {P_ENTRY: struct.pack('<I', counter1), P_FX: fx_copies(prop(obj[donor[14]], P_FX), 'counter1', lambda f, i, c: f + shift14)}))
        for pid in (44, 45):
            lst.append(node(donor[48], pid, 'focus%d' % pid, {P_FX: fx_copies(aura_fx, 'focus', lambda f, i, c: FOCUS_FX[i % 2])}))
        add[set_oid] = lst
    ship = shipbind.make({SET_KTID: sd, NODE_KTID: main}, rdbpatch.decompress(kidx.raw(shipbind.DS_FILE)), cidx, midx, ridx, objects, tag_id, used,
                         NODE_KTID, (P_NODES, P_ENTRY, P_CLIP))
    troop = troopbind.make({SET_KTID: sd, NODE_KTID: main}, rdbpatch.decompress(kidx.raw(shipbind.DS_FILE)), cidx, midx, objects, tag_id, used,
                           NODE_KTID, (P_NODES, P_ENTRY, P_CLIP), cache)

    def new_file(idx, src: int, ktid: int, body: bytes, blob: bytearray, records: list, to=BANK):
        """A new index entry ktid (a copy of the entry src) whose data goes to our bank."""
        rec = rdbpatch.idrk_entry(idx.raw(src), body)
        e = bytearray(idx.entries[idx.entry_index(src)])
        struct.pack_into('<I', e, 0x24, ktid)
        patched = rdbpatch.repoint(bytes(e), len(blob), len(rec), to, len(body))
        records.append(dict(ktid=ktid, offset=len(blob), size=len(rec), data_size=len(body), source='%08x' % src,
                            original_entry=None, patched_entry=base64.b64encode(patched).decode()))
        blob.extend(rec)

    for src, ktid, body in ship['clips'] + troop['clips']:
        new_file(ridx, src, ktid, body, bank, rr_records)
    cbank, mbank, c_records, m_records = bytearray(), bytearray(), [], []
    for src, ktid, body in ship['models']:
        new_file(cidx, src, ktid, body, cbank, c_records)
    for src, ktid, body in ship['textures']:
        new_file(midx, src, ktid, body, mbank, m_records)
    tcbank, tmbank, tc_records, tm_records = bytearray(), bytearray(), [], []
    for src, ktid, body in troop['models']:
        new_file(cidx, src, ktid, body, tcbank, tc_records, troopbind.BANK)
    for src, ktid, body in troop['textures']:
        new_file(midx, src, ktid, body, tmbank, tm_records, troopbind.BANK)
    # the set lists
    out = bytearray(sd[:struct.unpack_from('<I', sd, 8)[0]])
    for o in objects(sd):
        p, end, size, oid, typ, n = o
        if oid not in sets:
            out += sd[p:end]
            continue
        pr = []
        for t, c, h, v in props(sd, o):
            if h == P_NODES:
                v, c = v + struct.pack('<%dI' % len(add[oid]), *add[oid]), c + len(add[oid])
            elif h == P_ZEROS:
                assert c == len(sets[oid]) and not any(v), 'the zero array is not what was read'
                v, c = v + bytes(4 * len(add[oid])), c + len(add[oid])
            pr.append((t, c, h, v))
        b = build_object(oid, typ, pr)
        out += b + bytes((-len(b)) % 4)
    struct.pack_into('<I', out, 0x18, len(out))
    bodies = {SET_KTID: add_objects(bytes(out), {**ship['sets'], **troop['sets']})}
    for kt in NODE_FILES:
        new = dict(new_nodes)
        new.update(ship['nodes'])
        new.update(troop['nodes'])
        if kt in fx_files:
            new.update(new_entries)
            new.update(ship['entries'])
            new.update(troop['entries'])
            new.update({oid: b for oid, b in new_fx.values()})
        bodies[kt] = add_objects(files[kt], new)
    bodies[shipbind.DS_FILE] = add_objects(rdbpatch.decompress(kidx.raw(shipbind.DS_FILE)), {**ship['ds'], **troop['ds']})
    kbank = bytearray()
    k_records = []
    for kt, body in bodies.items():
        raw = sets_raw if kt == SET_KTID else kidx.raw(kt)
        rec = rdbpatch.idrk_entry(raw, body)
        entry = kidx.entries[kidx.entry_index(kt)]
        patched = rdbpatch.repoint(entry, len(kbank), len(rec), BANK, len(body))
        k_records.append(dict(ktid=kt, offset=len(kbank), size=len(rec), data_size=len(body),
                              original_entry=base64.b64encode(entry).decode(), patched_entry=base64.b64encode(patched).decode()))
        kbank.extend(rec)
    # checks: every set has every id the duel asks for, old nodes and other objects untouched
    after_objs = {o[3]: o for o in objects(bodies[NODE_KTID])}
    ids2 = {oid: struct.unpack('<I', next(v for t, c, hh, v in props(bodies[NODE_KTID], o) if hh == P_ID))[0]
            for oid, o in after_objs.items() if o[4] == NODE_TYPE}
    after = person_sets(bodies[SET_KTID], ids2)
    assert list(after) == list(sets) and all(set(WANT + NEW) <= set(m) for m in after.values())
    assert all(all(sets[k][i] == after[k][i] for i in sets[k]) for k in sets), 'an existing node changed'
    for kt in NODE_FILES:
        old = {o[3]: files[kt][o[0]:o[0] + o[2]] for o in objects(files[kt])}
        now = {o[3]: bodies[kt][o[0]:o[0] + o[2]] for o in objects(bodies[kt])}
        assert all(now[k] == v for k, v in old.items()) and len(now) > len(old), 'an original object changed'
    info = dict(format=2, bank=BANK, want=list(WANT), new=list(NEW), sets=len(after), nodes_added=len(new_nodes),
                entries_added=len(new_entries), effects_added=len(new_fx), clips=clips, set_record=k_records[0]['size'],
                ships=ship['notes'], troops=troop['notes'],
                indexes=[dict(index='KIDSSystemResource', file='duel_motion.bin', bank=BANK,
                              bank_sha256=hashlib.sha256(kbank).hexdigest(), records=k_records),
                         dict(index='RRPreview', file='duel_motion_rr.bin', bank=BANK,
                              bank_sha256=hashlib.sha256(bank).hexdigest(), records=rr_records),
                         dict(index='CharacterEditor', file='ship_models.bin', bank=BANK, optional=True, part='ships',
                              bank_sha256=hashlib.sha256(cbank).hexdigest(), records=c_records),
                         dict(index='MaterialEditor', file='ship_textures.bin', bank=BANK, optional=True, part='ships',
                              bank_sha256=hashlib.sha256(mbank).hexdigest(), records=m_records),
                         dict(index='CharacterEditor', file='troop_models.bin', bank=troopbind.BANK, optional=True, part='troops',
                              bank_sha256=hashlib.sha256(tcbank).hexdigest(), records=tc_records),
                         dict(index='MaterialEditor', file='troop_textures.bin', bank=troopbind.BANK, optional=True, part='troops',
                              bank_sha256=hashlib.sha256(tmbank).hexdigest(), records=tm_records)])
    return {'duel_motion.bin': bytes(kbank), 'duel_motion_rr.bin': bytes(bank), 'ship_models.bin': bytes(cbank), 'ship_textures.bin': bytes(mbank),
            'troop_models.bin': bytes(tcbank), 'troop_textures.bin': bytes(tmbank)}, info


def header_same(info) -> bool:
    """src/duel_manual_script.h names the same ids, key, bank and record size (native_duel_manual motion_bound() reads the index by them)."""
    import re
    h = (Path(__file__).resolve().parents[2] / 'src' / 'duel_manual_script.h').read_text(encoding='utf-8')
    ids = re.search(r'kBindIds\[\]=\{([0-9, ]+)\}', h)
    num = re.search(r'kBindKtid=0x([0-9A-Fa-f]+)u,kBindBank=(\d+),kBindRecord=(\d+);', h)
    return bool(ids and num and tuple(int(x) for x in ids[1].split(',')) == WANT + NEW and int(num[1], 16) == SET_KTID
                and int(num[2]) == BANK and int(num[3]) == info['set_record'])


def troops_differ(info) -> str:
    """src/scenario_troop_rules.h and src/scenario_ship_rules.h name the same record size, bank, sets and models; '' = the same, else what they should say."""
    import re
    src = Path(__file__).resolve().parents[2] / 'src'
    ship = re.search(r'ShipSetsRecord=(\d+)', (src / 'scenario_ship_rules.h').read_text(encoding='utf-8'))
    f = src / 'scenario_troop_rules.h'
    t = f.read_text(encoding='utf-8') if f.is_file() else ''
    num = r'(0x[0-9A-F]+|\d+)u'                      # some are written in decimal (check_addresses reads small hex numbers as addresses)
    rows = [(int(a, 0), int(b, 0)) for a, b in re.findall(r'\{L"[^"]*",L"[^"]*",[01],' + num + ',' + num, re.sub(r'\s*/\*.*?\*/', '', t))]
    want = [(int(x['set'], 16), int(x['g1m'], 16)) for x in info['troops']]
    bank = re.search(r'TroopBank=(\d+)', t)
    if ship and int(ship[1]) == info['set_record'] and rows == want and bank and int(bank[1]) == troopbind.BANK:
        return ''
    return 'ShipSetsRecord=%d TroopBank=%d rows: %s' % (info['set_record'], troopbind.BANK, ' '.join('%s 0x%08Xu,0x%08Xu' % (x['unit'], a, b) for x, (a, b) in zip(info['troops'], want)))


def lengths_differ(game: Path, known) -> list:
    """sc::pose_len (src/duel_manual_script.h: when the DLL ends a clip after one play) against the game's own clips: every id of the 25 sets
    it names ends with the shortest series, and no id of a round or special scene is missing (local624: 19 was, so it played again)."""
    import re
    import g2a
    kidx = original_index(game / '0002' / 'KIDSSystemResource.rdb', known)
    ridx = original_index(game / '0002' / 'RRPreview.rdb', known)
    d = rdbpatch.decompress(kidx.raw(NODE_KTID))
    obj = {o[3]: o for o in objects(d)}
    def prop(o, h):
        return struct.unpack('<I', next(v for t, c, hh, v in props(d, o) if hh == h)[:4])[0]
    ids = {oid: prop(o, P_ID) for oid, o in obj.items() if o[4] == NODE_TYPE}
    short, seen = {}, {}
    for m in person_sets(rdbpatch.decompress(kidx.raw(SET_KTID)), ids).values():
        for i, n in m.items():
            e = prop(obj[n], P_ENTRY)
            if e not in seen:
                seen[e] = g2a.parse(rdbpatch.decompress(ridx.raw(prop(obj[e], P_CLIP)))).frames
            short[i] = min(short.get(i, 1 << 30), seen[e])
    h = (Path(__file__).resolve().parents[2] / 'src' / 'duel_manual_script.h').read_text(encoding='utf-8')
    names = {k: int(v) for k, v in re.findall(r'(kPose\w+)=(\d+)', h)}
    body = re.search(r'inline int pose_len\(int id\) \{(.*?)default:', h, re.S)[1]
    table = {}
    for cases, n in re.findall(r'((?:case \w+:)+)return (\d+);', body):
        for c in re.findall(r'case (\w+):', cases):
            table[int(c) if c.isdigit() else names[c]] = int(n)
    want = [i for i in short if 12 <= i <= 43 and i not in NEW]
    return ['%d: clip %d, pose_len %d' % (i, short[i], table.get(i, 0)) for i in sorted(set(want) | (set(table) & set(short)) - set(NEW))
            if table.get(i, 0) != short[i]]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default='build/duel_motion')
    ap.add_argument('--check', action='store_true', help='compare with the files already in --out, write nothing')
    ap.add_argument('--force', action='store_true', help='write the files even when the source header still names the older record')
    ap.add_argument('--previous', default='', help='an older bind json whose entries and bank hashes the installer may replace')
    a = ap.parse_args()
    out = Path(a.out)
    game = game_dir()
    staged = game / 'AI_TacticsMod' / 'build' / 'input_package' / 'duel_motion.json'
    banks, info = make(game, (out / 'duel_motion.json', staged))
    # an installed older bind is replaced, not skipped: its patched entries and bank hashes are named as ours
    for f in ([Path(a.previous)] if a.previous else [staged, out / 'duel_motion.json']):
        if not f.is_file():
            continue
        j = json.loads(f.read_text(encoding='utf-8'))
        groups = j['indexes'] if j.get('format') == 2 else [dict(index=j['index'], bank_sha256=j['bank_sha256'], records=j['records'])]
        for g in groups:
            mine = next(x for x in info['indexes'] if (x['index'], x['bank']) == (g['index'], g.get('bank', BANK)))
            acc = set(mine.setdefault('accept_bank_sha256', [])) | set(g.get('accept_bank_sha256', [])) | {g['bank_sha256']}
            mine['accept_bank_sha256'] = sorted(acc - {mine['bank_sha256']})
            for r in g['records']:
                rec = next((x for x in mine['records'] if x['ktid'] == r['ktid']), None)
                if rec is None:
                    continue
                acc = set(rec.get('accept_entries', [])) | set(r.get('accept_entries', [])) | {r['patched_entry']}
                rec['accept_entries'] = sorted(acc - {rec['patched_entry']})
    text = json.dumps(info, ensure_ascii=False, indent=1) + '\n'
    if not header_same(info):
        print(json.dumps(dict(status='duel_motion_header_differs', file='src/duel_manual_script.h',
                              ids=list(WANT + NEW), ktid='%08X' % SET_KTID, bank=BANK, record=info['set_record'], ships=info['ships'])))
        if not a.force:
            sys.exit(1)
    if troops_differ(info):
        print(json.dumps(dict(status='troop_header_differs', want=troops_differ(info))))
        if not a.force:
            sys.exit(1)
    bad = lengths_differ(game, (out / 'duel_motion.json', staged))
    if bad:
        print(json.dumps(dict(status='duel_motion_lengths_differ', file='src/duel_manual_script.h pose_len', ids=bad)))
        sys.exit(1)
    if a.check:
        j = json.loads((out / 'duel_motion.json').read_text(encoding='utf-8'))
        ok = all((out / n).read_bytes() == b for n, b in banks.items()) and \
            [(g['bank_sha256'], [r['patched_entry'] for r in g['records']]) for g in j['indexes']] == \
            [(g['bank_sha256'], [r['patched_entry'] for r in g['records']]) for g in info['indexes']]
        print(json.dumps(dict(status='duel_motion_same' if ok else 'duel_motion_differs')))
        sys.exit(0 if ok else 1)
    out.mkdir(parents=True, exist_ok=True)
    for n, b in banks.items():
        (out / n).write_bytes(b)
    (out / 'duel_motion.json').write_text(text, encoding='utf-8', newline='\n')
    print(json.dumps(dict(status='duel_motion_built', sets=info['sets'], nodes_added=info['nodes_added'], clips=len(info['clips']),
                          set_record=info['set_record'], sizes={n: len(b) for n, b in banks.items()})))


if __name__ == '__main__':
    main()
