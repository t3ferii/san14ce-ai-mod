"""Edits on G2A clips: time warp (retime / speed part / trim), concatenation with optional blend,
bone replacement. Values stay in the file's own spaces (rotation vector, cm, scale)."""
from __future__ import annotations

import copy

from g2a import Anim, Bone, Track, G2AError, eval_track, hermite, pack_row

EPS = 1e-7
#: refit tolerance per channel (rotation rad, translation cm, scale)
TOL = {0: 0.002, 1: 0.02, 2: 0.001}


class Warp:
    """Piecewise-linear map new_frame -> old_frame through points [(old, new), ...] (both increasing)."""

    def __init__(self, points):
        pts = sorted(points)
        if len(pts) < 2:
            raise G2AError('need at least two warp points')
        for (o0, n0), (o1, n1) in zip(pts, pts[1:]):
            if not (o1 > o0 and n1 > n0):
                raise G2AError('warp points must increase in both old and new frames')
        self.pts = pts

    def old(self, n: float) -> float:
        p = self.pts
        if n <= p[0][1]:
            i = 0
        elif n >= p[-1][1]:
            i = len(p) - 2
        else:
            i = next(i for i in range(len(p) - 1) if p[i][1] <= n <= p[i + 1][1])
        (o0, n0), (o1, n1) = p[i], p[i + 1]
        return o0 + (n - n0) * (o1 - o0) / (n1 - n0)

    def new(self, o: float) -> float:
        p = self.pts
        if o <= p[0][0]:
            i = 0
        elif o >= p[-1][0]:
            i = len(p) - 2
        else:
            i = next(i for i in range(len(p) - 1) if p[i][0] <= o <= p[i + 1][0])
        (o0, n0), (o1, n1) = p[i], p[i + 1]
        return n0 + (o - o0) * (n1 - n0) / (o1 - o0)

    def slope(self, n: float, side: int) -> float:
        h = 1e-4
        return (self.old(n + h * side) - self.old(n)) / (h * side) if side else 1.0


def _refit(t: Track, frames_old: int, frames_new: int, warp: Warp, extra_new=()) -> Track:
    """Rebuild one track on the new timeline. Keys = old keys and warp breakpoints mapped to new frames."""
    if len(t.keys) == 1 and t.coeffs(0)[1:] == [(0.0, 0.0, 0.0)] * 3:
        return copy.deepcopy(t)              # constant track
    cand = {0}
    for k in t.keys:
        cand.add(round(warp.new(k)))
    for _, n in warp.pts:
        cand.add(round(n))
    cand.update(round(x) for x in extra_new)
    keys = sorted(x for x in cand if 0 <= x < frames_new)
    if not keys:
        keys = [0]
    def fit(k0, k1):
        L = max(k1 - k0, 1)
        o0, o1 = warp.old(k0), warp.old(k1)
        p0 = eval_track(t, frames_old, o0 + EPS)
        p1 = eval_track(t, frames_old, o1 - EPS) if o1 > o0 else p0
        m0 = tuple(v * warp.slope(k0, +1) for v in eval_track(t, frames_old, o0 + EPS, True))
        m1 = tuple(v * warp.slope(k1, -1) for v in eval_track(t, frames_old, o1 - EPS, True))
        c = hermite(p0, p1, m0, m1, L)
        err = 0.0
        for j in range(1, 8):
            u = j / 8
            want = eval_track(t, frames_old, warp.old(k0 + u * L))
            got = [c[0][i] + c[1][i] * u + c[2][i] * u * u + c[3][i] * u ** 3 for i in range(3)]
            err = max(err, max(abs(want[i] - got[i]) for i in range(3)))
        return c, err

    tol = TOL[t.channel]
    out_k, rows = [], []
    bounds = keys + [frames_new]
    for i in range(len(keys)):
        stack = [(bounds[i], bounds[i + 1])]
        while stack:
            k0, k1 = stack.pop()
            c, err = fit(k0, k1)
            if err > tol and k1 - k0 >= 2:
                mid = (k0 + k1) // 2
                stack.append((mid, k1))
                stack.append((k0, mid))
                continue
            out_k.append(k0)
            rows.append(tuple(pack_row(*r) for r in c))
    keys = out_k
    return Track(t.channel, keys, rows)


def warp_anim(a: Anim, points, frames_new: int | None = None) -> Anim:
    """Time warp. points = [(old_frame, new_frame), ...]; must include both ends of the clip."""
    w = Warp(points)
    fn = frames_new if frames_new is not None else round(w.new(a.frames))
    out = copy.deepcopy(a)
    out.frames = fn
    for b in out.bones:
        b.tracks = [_refit(t, a.frames, fn, w) for t in b.tracks]
    return out


def retime(a: Anim, frames_new: int) -> Anim:
    """Whole clip to a new length (frames). Shape kept; speed changes uniformly."""
    return warp_anim(a, [(0, 0), (a.frames, frames_new)], frames_new)


def speed_range(a: Anim, start: int, end: int, new_len: int) -> Anim:
    """Make frames start..end take new_len frames; the rest keeps its speed (clip length changes)."""
    if not (0 <= start < end <= a.frames) or new_len < 1:
        raise G2AError('bad range')
    pts = [(0, 0)] if start > 0 else []
    pts += [(start, start), (end, start + new_len)]
    if end < a.frames:
        pts.append((a.frames, start + new_len + a.frames - end))
    if pts[0] != (0, 0):
        pts.insert(0, (0, 0))
    return warp_anim(a, pts)


def trim(a: Anim, start: int, end: int) -> Anim:
    """Keep frames start..end (end exclusive length end-start)."""
    if not (0 <= start < end <= a.frames):
        raise G2AError('bad range')
    return warp_anim(a, [(start, 0), (end, end - start)], end - start)


def _channels(a: Anim):
    return {(b.bone_id, t.channel) for b in a.bones for t in b.tracks}


def concat(a: Anim, b: Anim, blend: int = 0, missing: str = 'error') -> Anim:
    """a then b. blend > 0 cross-fades the last `blend` frames of a into the first of b (length shrinks by blend).
    missing: what to do when a bone channel exists in only one clip: 'error' or 'hold' (use the other clip's
    boundary value for the clip that lacks it — an approximation of the rest pose)."""
    ca, cb = _channels(a), _channels(b)
    if ca != cb and missing == 'error':
        only_a = sorted(ca - cb)[:8]
        only_b = sorted(cb - ca)[:8]
        raise G2AError('bone channels differ (only in first: %s, only in second: %s); use missing=hold'
                       % (only_a, only_b))
    if blend < 0 or blend > min(a.frames, b.frames) - 1:
        raise G2AError('bad blend length')
    off = a.frames - blend
    total = off + b.frames
    out = copy.deepcopy(a)
    out.frames = total
    ids = sorted({x for x, _ in ca | cb})
    bones = []
    for bid in ids:
        ba, bb = a.bone(bid), b.bone(bid)
        tracks = []
        for ch in (0, 1, 2):
            ta = ba.track(ch) if ba else None
            tb = bb.track(ch) if bb else None
            if ta is None and tb is None:
                continue
            if ta is None:
                v = eval_track(tb, b.frames, 0)
                ta = Track(ch, [0], [tuple(pack_row(*r) for r in [v, (0, 0, 0), (0, 0, 0), (0, 0, 0)])])
            if tb is None:
                v = eval_track(ta, a.frames, a.frames - EPS)
                tb = Track(ch, [0], [tuple(pack_row(*r) for r in [v, (0, 0, 0), (0, 0, 0), (0, 0, 0)])])
            tracks.append(_join(ta, a.frames, tb, b.frames, blend))
        raw = bb.raw_id if (ba is None) else ba.raw_id
        bones.append(Bone(bid, raw, tracks))
    out.bones = bones
    return out


def _join(ta: Track, fa: int, tb: Track, fb: int, blend: int) -> Track:
    if blend == 0:
        keys = list(ta.keys) + [k + fa for k in tb.keys]
        return Track(ta.channel, keys, list(ta.rows) + list(tb.rows))
    off = fa - blend
    keys, rows = [], []
    if off > 0:   # a up to the blend window: same keys, cut at `off`
        head = _refit(ta, fa, off, Warp([(0, 0), (off, off)]))
        keys, rows = list(head.keys), list(head.rows)
    for f in range(off, off + blend):   # blend window: one key per frame
        def val(x, d=False):
            w = (x - off) / blend
            va = eval_track(ta, fa, min(x, fa - EPS), d)
            vb = eval_track(tb, fb, x - off + EPS, d)
            r = tuple(va[i] * (1 - w) + vb[i] * w for i in range(3))
            if d:  # derivative of the blend includes d(w)/dx
                pa = eval_track(ta, fa, min(x, fa - EPS))
                pb = eval_track(tb, fb, x - off + EPS)
                r = tuple(r[i] + (pb[i] - pa[i]) / blend for i in range(3))
            return r
        keys.append(f)
        rows.append(tuple(pack_row(*r) for r in hermite(val(f + EPS), val(f + 1 - EPS),
                                                        val(f + EPS, True), val(f + 1 - EPS, True), 1)))
    # rest of b after the blend window, re-cut at frame `blend` of b
    rest = _refit(tb, fb, fb - blend, Warp([(blend, 0), (fb, fb - blend)])) if fb - blend > 0 else None
    if rest:
        keys += [k + off + blend for k in rest.keys]
        rows += rest.rows
    # drop duplicates that can appear when s == off etc.
    ded_k, ded_r = [], []
    for k, r in zip(keys, rows):
        if ded_k and k <= ded_k[-1]:
            continue
        ded_k.append(k)
        ded_r.append(r)
    return Track(ta.channel, ded_k, ded_r)


def replace_bones(a: Anim, b: Anim, bone_ids, channels=(0, 1, 2)) -> Anim:
    """Copy the given bones' tracks from b into a. b is retimed to a's length first if needed."""
    if b.frames != a.frames:
        b = retime(b, a.frames)
    out = copy.deepcopy(a)
    want = set(bone_ids)
    for bid in want:
        src = b.bone(bid)
        dst = out.bone(bid)
        if src is None:
            raise G2AError('bone %d not in source clip' % bid)
        if dst is None:
            dst = Bone(bid, src.raw_id, [])
            out.bones.append(dst)
            out.bones.sort(key=lambda x: x.bone_id)
        keep = [t for t in dst.tracks if t.channel not in channels]
        dst.tracks = sorted(keep + [copy.deepcopy(t) for t in src.tracks if t.channel in channels],
                            key=lambda t: t.channel)
    return out


def max_error(a: Anim, b: Anim, warp: Warp | None = None, step: float = 0.25):
    """Largest difference per channel between a (old) and b (new) sampled on b's timeline."""
    err = {0: 0.0, 1: 0.0, 2: 0.0}
    for bb in b.bones:
        ba = a.bone(bb.bone_id)
        for tb in bb.tracks:
            ta = ba.track(tb.channel) if ba else None
            if ta is None:
                continue
            f = 0.0
            while f < b.frames:
                o = warp.old(f) if warp else f
                if o < a.frames:
                    va = eval_track(ta, a.frames, o)
                    vb = eval_track(tb, b.frames, f)
                    err[tb.channel] = max(err[tb.channel], max(abs(va[i] - vb[i]) for i in range(3)))
                f += step
    return err
