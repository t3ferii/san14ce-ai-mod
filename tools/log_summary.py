"""Compact summary of the in-game mod logs (read-only, no game access).

The SAN14_*.log files are 10-25 MB; reading them in a chat costs far more than
this summary. Default: the last launch in SAN14_AITactics.log and
SAN14_CombatAI.log — wall time, game-date range, exit kind, exceptions, loads,
perf spikes, top events and events that are new or gone versus the previous
launch. Then narrow with --event / --grep.

  python -B -X utf8 tools/log_summary.py                      # last launch, both logs
  python -B -X utf8 tools/log_summary.py --event helm_turn --show 8
  python -B -X utf8 tools/log_summary.py --grep "army=54 " --log combat
  python -B -X utf8 tools/log_summary.py --session -2         # the launch before
  python -B -X utf8 tools/log_summary.py --shadow --log tactics  # local346 original-vs-mod cost, force gaps
  python -B -X utf8 tools/log_summary.py --selftest

Line format: "YYYY-MM-DD HH:MM:SS day=N thread=T event army=A value=V hex=H".
day = year*360 + (month-1)*30 + (day-1); -1 before a game is loaded. The day
column goes stale once the AI stops. The logs never print 멸망/통일 text.
"""
from __future__ import annotations
import sys as _s14sys;_s14sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools'));from san14_paths import GAME,RUNTIME  # layout-sep 2026-12-11

import argparse
import collections
import re
import statistics
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAME_CANDIDATES = (GAME, ROOT.parent, ROOT.parent.parent)  # layout-sep 2026-12-11
LOGS = {"tactics": "SAN14_AITactics.log", "combat": "SAN14_CombatAI.log"}
LINE = re.compile(r"^(\S+ \S+) day=(-?\d+) thread=(\d+) (\S+)(?: army=(-?\d+))?(?: value=(-?\d+))?(?: hex=(\S+))?")
START_EVENTS = {"exception_diagnostic_ready"}


def game_dir() -> Path:
    for p in GAME_CANDIDATES:
        if (p / LOGS["tactics"]).exists() or (p / LOGS["combat"]).exists():
            return p
    return ROOT.parent


def day_text(d: int) -> str:
    if d < 0:
        return "-"
    y, r = divmod(d, 360)
    m, dd = divmod(r, 30)
    return f"{y}.{m + 1}.{dd + 1}"


def sessions(lines: list[str], cut_times: list[str] | None = None) -> list[tuple[int, int]]:
    """Launch boundaries. The tactics log marks each launch; the combat log does
    not, so it is cut at the tactics log's launch timestamps (cut_times)."""
    if cut_times:
        starts, k = [], 0
        for i, l in enumerate(lines):
            if not (l[:4].isdigit() and l[4:5] == "-"):
                continue  # continuation/garbage lines would compare above any timestamp
            while k < len(cut_times) and l[:19] >= cut_times[k]:
                if not starts or starts[-1] != i:
                    starts.append(i)
                k += 1
    else:
        starts = [i for i, l in enumerate(lines) if any(f" {e} " in l for e in START_EVENTS)]
    if not starts or starts[0] != 0:
        starts = [0] + starts
    return [(s, (starts[k + 1] if k + 1 < len(starts) else len(lines))) for k, s in enumerate(starts)]


def parse(lines: list[str]):
    for l in lines:
        m = LINE.match(l)
        if m:
            yield m


def summarize(name: str, lines: list[str], prev: list[str] | None, top: int) -> list[str]:
    rows = list(parse(lines))
    if not rows:
        return [f"## {name}: no parsable lines"]
    days = [int(r.group(2)) for r in rows if int(r.group(2)) >= 0]
    ev = collections.Counter(r.group(4) for r in rows)
    out = [f"## {name}: {rows[0].group(1)} → {rows[-1].group(1)}, {len(rows)} lines"]
    if days:
        out.append(f"game date: {day_text(min(days))} → {day_text(max(days))} (day {min(days)}→{max(days)}, {max(days) - min(days)} days)")
    else:
        out.append("game date: no game loaded (title/menus only)")
    exc = [r for r in rows if r.group(4).startswith("exception_") and r.group(4) != "exception_diagnostic_ready"]
    last = rows[-1].group(4)
    if exc:
        kind = f"EXCEPTION x{len(exc)} (first: {exc[0].group(0)[:160]})"
    elif last == "foam_destroy" or ev.get("foam_destroy"):
        kind = "orderly exit (foam_destroy)"
    elif "Combat" in name:
        kind = "no exit marker in this log by design — use the AITactics log's exit line"
    else:
        kind = f"no exit marker — still running, killed, or log cut (last event {last})"
    out.append(f"exit: {kind}")
    loads = ev.get("load_host_phase", 0)
    title = sum(1 for r in rows if r.group(4) == "layout_p4_screen" and r.group(5) == "4" and r.group(6) == "39")
    out.append(f"loads(load_host_phase): {loads}  title-screen marks: {title}")
    spikes = [int(r.group(5) or 0) for r in rows if r.group(4) == "perf_spike"]
    if spikes:
        spikes.sort()
        out.append(f"perf_spike: {len(spikes)} (gap ms median {spikes[len(spikes) // 2]}, max {spikes[-1]}, ≥100ms {sum(s >= 100 for s in spikes)})")
    out.append(f"top events: " + ", ".join(f"{e} {c}" for e, c in ev.most_common(top)))
    if prev is not None:
        pev = collections.Counter(m.group(4) for m in parse(prev))
        new = sorted(set(ev) - set(pev), key=lambda e: -ev[e])
        gone = sorted(set(pev) - set(ev), key=lambda e: -pev[e])
        out.append("new vs previous launch: " + (", ".join(f"{e} {ev[e]}" for e in new[:top]) or "—"))
        out.append("gone vs previous launch: " + (", ".join(f"{e} {pev[e]}" for e in gone[:top]) or "—"))
    return out


def detail(lines: list[str], event: str | None, pattern: str | None, show: int) -> list[str]:
    rx = re.compile(pattern) if pattern else None
    hit = [l for l in lines if (event is None or f" {event} " in l + " ") and (rx is None or rx.search(l))]
    if not hit:
        return ["  (no matching lines)"]
    out = [f"  {len(hit)} lines"]
    rows = [m for m in parse(hit)]
    if event and rows:
        armies = collections.Counter(m.group(5) for m in rows)
        vals = [int(m.group(6)) for m in rows if m.group(6)]
        out.append("  army top: " + ", ".join(f"{a}×{c}" for a, c in armies.most_common(8)))
        if vals:
            out.append(f"  value min/max: {min(vals)}/{max(vals)}")
    picks = hit if len(hit) <= show * 2 else hit[:show] + ["  …"] + hit[-show:]
    out += ["  " + p[:200] for p in picks]
    return out


def shadow(lines: list[str]) -> list[str]:
    """local346 one-run cost measurement ([progress_native] profile=1): original vs mod time on sampled calls
    and the gaps between force-AI root calls, from the tactics log of one launch."""
    rows: dict[str, list[tuple[int, int, int, int]]] = collections.defaultdict(list)
    for m in parse(lines):
        try:
            rows[m.group(4)].append((int(m.group(2)), int(m.group(5) or 0), int(m.group(6) or 0), int(m.group(7) or 0)))
        except ValueError:
            continue  # torn line
    def total(event: str, k: int) -> int:
        return sum(r[k] for r in rows.get(event, []))
    out: list[str] = []
    overhead_us = 0
    # path_fast: mod time is measured on every search; the original's is scaled by the sampled ratio (whole run).
    n, orig, fast = total("path_fast_shadow_day", 1), total("path_fast_shadow_day", 2), total("path_fast_shadow_day", 3)
    if n:
        only_n, only_us = total("path_fast_time_day", 1), total("path_fast_time_day", 2)
        clear = total("path_fast_shadow_clear", 1)
        packed = rows.get("path_fast_shadow_clear", [])
        reused, first = sum(r[2] & 0xFFFF for r in packed), sum(r[2] >> 16 for r in packed)
        diff = total("path_fast_shadow_clear", 3)
        fail_n, fail_o, fail_f = (total("path_fast_shadow_fail", k) for k in (1, 2, 3))
        fo, ff = total("path_fast_shadow_order", 1), total("path_fast_shadow_order", 2)
        ratio = orig / fast if fast else 0.0
        est = only_us * ratio
        out.append(f"  path_fast: {only_n} searches, mod {only_us / 1e6:.2f} s; {n} samples original/fast = {ratio:.2f}x"
                   f" -> original ~{est / 1e6:.2f} s, saved ~{(est - only_us) / 1e6:.2f} s")
        # A day's totals are flushed on the next day's first search, so decision days (1st/11th/21st) are rows with
        # (day - 1) % 10 == 0. Only these force-AI days turn the saving into wall time; progress days wait on frames.
        dec = [r for r in rows.get("path_fast_time_day", []) if (r[0] - 1) % 10 == 0]
        if dec:
            dn, dus = sum(r[1] for r in dec), sum(r[2] for r in dec)
            out.append(f"    decision days: {len(dec)}, {dn} searches, mod {dus / 1e6:.2f} s"
                       f" -> saved ~{dus * (ratio - 1) / len(dec) / 1e6:.2f} s per decision day; other days mod"
                       f" {(only_us - dus) / 1e6:.2f} s")
        out.append(f"    skipped clear {clear / n:.0f} us per sampled segment (once per 185710 call in the original;"
                   f" x segments = upper bound {clear / n * only_n / 1e6:.2f} s); turn-reuse replays {reused}; found/cost differ {diff}")
        if fail_n:
            out.append(f"    no-route samples {fail_n}: original {fail_o / 1e3:.1f} ms, fast {fail_f / 1e3:.1f} ms"
                       f" (of all samples original {orig / 1e3:.1f} ms, fast {fast / 1e3:.1f} ms)")
        if first and n - first:
            out.append(f"    order: original first {first} -> {fo / max(ff, 1):.2f}x, fast first {n - first} ->"
                       f" {(orig - fo) / max(fast - ff, 1):.2f}x")
        overhead_us += clear + orig
    b_n, b_mis, b_all = (total("path_bound_day", k) for k in (1, 2, 3))
    if b_n:
        b_fast, b_orig = total("path_bound_time_day", 1), total("path_bound_time_day", 2)
        per = (b_orig - b_fast) / b_n
        out.append(f"  cost-limit queries: {b_all} fast, {b_n} samples original {b_orig / b_n:.0f} us vs fast {b_fast / b_n:.0f} us"
                   f" -> saved ~{per * b_all / 1e6:.2f} s; differ {b_mis}")
        overhead_us += b_orig
    s_n, s_diff, s_calls = (total("name_lookup_shadow_day", k) for k in (1, 2, 3))
    if s_n:
        ns = rows["name_lookup_shadow_ns"]
        o_ns = sum(r[1] * c[1] for r, c in zip(ns, rows["name_lookup_shadow_day"])) / s_n
        k_ns = sum(r[2] * c[1] for r, c in zip(ns, rows["name_lookup_shadow_day"])) / s_n
        out.append(f"  name_lookup: ~{s_calls} calls, original {o_ns:.0f} ns vs kernel {k_ns:.0f} ns per call"
                   f" -> saved ~{s_calls * (o_ns - k_ns) / 1e9:.3f} s; differ {s_diff}")
        overhead_us += total("name_lookup_shadow_ns", 3)
    d = rows.get("distance_shadow", [])
    if d:
        # Median of the daily batches: one preempted batch (11-30 run, day 75230: kernel 193 ns) swings a mean.
        o_med, k_med = statistics.median(r[1] for r in d) / 100, statistics.median(r[2] for r in d) / 100
        faster = sum(r[2] < r[1] for r in d)
        out.append(f"  distance: {len(d)} batches, median original {o_med:.2f} ns vs kernel {k_med:.2f} ns per call"
                   f" (kernel faster in {faster}/{len(d)}); differ {sum(r[3] for r in d)}"
                   " (calls per day: lift prof_edges 2ACB80)")
        overhead_us += total("distance_shadow_cost", 1)
    spans = sorted(rows.get("progress_ai_span_us", []), key=lambda r: r[1])
    if spans:
        per_day: dict[int, list[int]] = collections.defaultdict(lambda: [0, 0, 0])
        gaps: dict[int, list[int]] = collections.defaultdict(list)
        prev_end, prev_day = None, None
        for day, begin, dur, tail in spans:
            t = per_day[day]
            t[0] += 1; t[1] += dur; t[2] += tail
            if prev_day == day and prev_end is not None and begin >= prev_end:
                gaps[day].append(begin - prev_end)  # only between forces of the same strategy day
            prev_end, prev_day = begin + dur, day
        base = rows.get("progress_qpc_wall", [])
        out.append("  force AI by day (day: forces, AI s, gaps s, gap n/median/max ms, mod tail s)"
                   + (" — spans line up with WPR via progress_qpc_base/_wall" if base else ""))
        for day in sorted(per_day)[:40]:
            t, g = per_day[day], sorted(gaps.get(day, []))
            med = g[len(g) // 2] / 1e3 if g else 0.0
            mx = g[-1] / 1e3 if g else 0.0
            out.append(f"    {day_text(day)}: {t[0]}, {t[1] / 1e6:.2f}, {sum(g) / 1e6:.2f}, {len(g)}/{med:.1f}/{mx:.1f}, {t[2] / 1e6:.3f}")
    if overhead_us:
        out.append(f"  shadow overhead inside the run (subtract from wall/WPR): {overhead_us / 1e6:.2f} s")
    return out or ["  (no shadow lines: [progress_native] profile=1 on a diagnostic build?)"]


def selftest() -> int:
    fake = [
        "2026-11-19 23:20:51 day=-1 thread=1 exception_diagnostic_ready army=0 value=0 hex=0",
        "2026-11-19 23:20:52 day=-1 thread=1 old_only army=1 value=1 hex=0",
        "2026-11-19 23:21:00 day=-1 thread=1 exception_diagnostic_ready army=0 value=0 hex=0",
        "2026-11-19 23:21:05 day=75150 thread=2 helm_turn army=54 value=3 hex=0",
        "2026-11-19 23:21:06 day=75160 thread=2 perf_spike army=120 value=5 hex=0",
        "2026-11-19 23:21:09 day=75160 thread=2 foam_destroy army=10 value=3 hex=0",
    ]
    ss = sessions(fake)
    assert len(ss) == 2, ss
    a, b = ss[-1]
    text = "\n".join(summarize("t", fake[a:b], fake[ss[0][0]:ss[0][1]], 5))
    assert "208.10.1" in text and "orderly exit" in text and "helm_turn" in text, text
    assert "gone vs previous launch: old_only" in text, text
    assert day_text(75150) == "208.10.1"
    d = "\n".join(detail(fake, "helm_turn", None, 3))
    assert "1 lines" in d and "54×1" in d, d
    sh = [
        "2026-11-30 10:00:00 day=75150 thread=3 path_fast_time_day army=6400 value=1000000 hex=0",
        "2026-11-30 10:00:00 day=75150 thread=3 path_fast_shadow_day army=100 value=80000 hex=10000",
        "2026-11-30 10:00:00 day=75150 thread=3 path_fast_shadow_clear army=5000 value=196658 hex=0",
        "2026-11-30 10:00:00 day=75150 thread=3 path_fast_shadow_order army=40000 value=5000 hex=0",
        "2026-11-30 10:00:00 day=75150 thread=3 name_lookup_shadow_day army=10 value=0 hex=640",
        "2026-11-30 10:00:00 day=75150 thread=3 name_lookup_shadow_ns army=3000 value=500 hex=30",
        "2026-11-30 10:00:00 day=75161 thread=3 path_fast_time_day army=100 value=500000 hex=0",
        "2026-11-30 10:00:00 day=75150 thread=3 distance_shadow army=900 value=700 hex=0",
        "2026-11-30 10:00:00 day=75160 thread=3 distance_shadow army=800 value=600 hex=0",
        "2026-11-30 10:00:00 day=75170 thread=3 distance_shadow army=2500 value=19000 hex=0",
        "2026-11-30 10:00:01 day=75150 thread=4 progress_ai_span_us army=1000 value=500 hex=0",
        "2026-11-30 10:00:01 day=75150 thread=4 progress_ai_span_us army=2000 value=500 hex=40",
        "2026-11-30 10:00:09 day=75160 thread=4 progress_ai_span_us army=9000000 value=500 hex=40",
        "2026-11-30 10:00:09 day=75160 thread=4 progress_ai_span_us army=9001000 value=500 hex=x",
    ]
    t = "\n".join(shadow(sh))
    assert "8.00x" in t and "saved ~10.50 s" in t and "replays 50" in t, t
    assert "decision days: 1, 100 searches, mod 0.50 s -> saved ~3.50 s per decision day; other days mod 1.00 s" in t, t
    assert "median original 9.00 ns vs kernel 7.00 ns per call (kernel faster in 2/3)" in t, t
    assert "original 3000 ns vs kernel 500 ns" in t, t
    assert "208.10.1: 2, 0.00, 0.00, 1/0.5/0.5" in t and "208.10.11: 1, 0.00, 0.00, 0/0.0/0.0" in t, t
    print("log_summary selftest ok")
    return 0


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--log", choices=["tactics", "combat", "both"], default="both")
    ap.add_argument("--session", type=int, default=-1, help="-1 = last launch, -2 = the one before, 0 = whole file")
    ap.add_argument("--old", action="store_true", help="read the .old.log instead")
    ap.add_argument("--event", help="exact event name to detail")
    ap.add_argument("--grep", help="regex filter for detail lines")
    ap.add_argument("--show", type=int, default=5, help="detail lines from each end")
    ap.add_argument("--top", type=int, default=15)
    ap.add_argument("--dir", type=Path, help="folder holding the logs (default: game folder)")
    ap.add_argument("--shadow", action="store_true", help="local346 one-run cost report (tactics log)")
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args(argv)
    if a.selftest:
        return selftest()
    base = a.dir or game_dir()
    names = ["tactics", "combat"] if a.log == "both" else [a.log]
    cut_times: list[str] = []
    tpath = base / (LOGS["tactics"].replace(".log", ".old.log") if a.old else LOGS["tactics"])
    if tpath.exists():
        cut_times = [l[:19] for l in tpath.read_text(encoding="utf-8", errors="replace").splitlines()
                     if any(f" {e} " in l for e in START_EVENTS)]
    for n in names:
        fn = LOGS[n].replace(".log", ".old.log") if a.old else LOGS[n]
        path = base / fn
        if not path.exists():
            print(f"## {fn}: missing in {base}")
            continue
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        ss = sessions(lines, cut_times if n == "combat" else None)
        if a.session == 0:
            cur, prev = lines, None
        else:
            if -a.session > len(ss):
                print(f"## {fn}: only {len(ss)} launches")
                continue
            s, e = ss[a.session]
            cur = lines[s:e]
            prev = lines[ss[a.session - 1][0]:ss[a.session - 1][1]] if len(ss) >= -a.session + 1 else None
        print(f"[{fn}] launches in file: {len(ss)}, showing {a.session}")
        if a.shadow:
            if n == "tactics":
                print(f"## {fn} one-run cost (original vs mod, sampled)")
                print("\n".join(shadow(cur)))
        elif a.event or a.grep:
            print(f"## {fn} detail event={a.event or '*'} grep={a.grep or '-'}")
            print("\n".join(detail(cur, a.event, a.grep, a.show)))
        else:
            print("\n".join(summarize(fn, cur, prev, a.top)))
        print()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
