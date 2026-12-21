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
  python -B -X utf8 tools/log_summary.py --bases             # new castles / gates / areas over a whole demo game
  python -B -X utf8 tools/log_summary.py --audit             # an edited scenario: who points at whom, at the start and every 순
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


BAD_KINDS = {1: "a new base is gone", 2: "lookup by number fails", 3: "no 3D model", 4: "no name label", 5: "owner of the building and of the corps differ",
             6: "no cell carries its number", 7: "a new city has no area", 8: "its own number changed", 9: "durability", 10: "troops out of range",
             11: "its corps is gone", 12: "its centre cell lost the number"}


def bases(lines) -> list[str]:
    """baseid-52: the daily watch of the scenario editor (native_base_create.inl, namespace watch), one launch, any iterable of lines."""
    def day_now(m):
        return int(m.group(2))
    changes, lands, goals, stands, still, months, state = [], [], collections.Counter(), collections.Counter(), [], [], {}
    bad: dict[tuple[int, int], list] = {}
    other: collections.Counter = collections.Counter()
    for l in lines:
        if " scenario_editor_" not in l and " exception_" not in l:
            continue
        m = LINE.match(l)
        if not m:
            continue
        e, a, v = m.group(4), int(m.group(5) or 0) & 0xFFFFFFFF, int(m.group(6) or 0) & 0xFFFFFFFF
        if e.startswith("exception_") and e != "exception_diagnostic_ready":
            other[e] += 1
        if e in ("scenario_editor_late_write", "scenario_editor_effect_broken", "scenario_editor_far_label", "scenario_editor_model_none", "scenario_editor_base_wide_failed",
                 "scenario_editor_watch_off"):
            other[e] += 1
        if not e.startswith("scenario_editor_watch_"):
            continue
        k = e[22:]
        if k == "owner":
            changes.append((day_now(m), a & 255, a >> 8 & 255, a >> 16 & 255, v))
        elif k == "land":
            lands.append((day_now(m), a & 0xFFFF, a >> 16 & 255, a >> 24, v))
        elif k == "goal":
            goals[a & 255, a >> 16] += 1
        elif k == "at":
            stands[a & 255, a >> 8 & 255 == a >> 16 & 255] += 1
        elif k == "still":
            still.append((day_now(m), a & 255, a >> 8 & 255, a >> 16, v & 0xFFFF, v >> 16))
        elif k == "base":
            state[a & 255] = (day_now(m), a >> 8 & 255, a >> 16 & 255, (a >> 24) * 100, v)
        elif k == "month":
            months.append((day_now(m), a & 255, a >> 8 & 0xFFF, a >> 20, v & 255, v >> 8))
        elif k == "bad":
            bad.setdefault((a & 255, a >> 8 & 255), []).append((day_now(m), a >> 16, v))
    if not months:
        return ["  (no scenario_editor_watch lines: local667 or later, diagnostic build, a game whose days passed)"]
    out = [f"  {day_text(months[0][0])} -> {day_text(months[-1][0])}, {len(months)} months; new bases {months[-1][4]}, new areas {months[-1][5]}"]
    out.append("  forces / troops / troops still 40 days, by year: " + ", ".join(f"{day_text(d)[:-2]} {f}/{t}/{s}" for d, f, t, s, _, _ in months[::12][:40]))
    out.append("  WRONG: " + ("none" if not bad and not other else ""))
    for (kind, n), rows in sorted(bad.items()):
        out.append(f"    base {n}: {BAD_KINDS.get(kind, kind)} x{len(rows)}, first {day_text(rows[0][0])} detail {rows[0][1]:#x} value {rows[0][2]}")
    for e, c in other.most_common():
        out.append(f"    {e} x{c}")
    start = {n for _, n, old, _, _ in changes if old == 255}
    moved = [c for c in changes if c[2] != 255]
    out.append(f"  bases at the start {len(start)}; changes of owner {len(moved)}, of them new bases {sum(c[1] > 61 for c in moved)}")
    out += [f"    {day_text(d)} base {n}: force {o} -> {f}, troops {t}" for d, n, o, f, t in moved if n > 61][:60]
    for n, (d, f, people, wall, troops) in sorted(state.items()):
        out.append(f"  base {n} ({day_text(d)}): force {f}, troops {troops}, officers {people}, durability {wall}; marches to it {goals[n, 0]}, own troops at it {stands[n, True]}, others {stands[n, False]}")
    late = [x for x in lands if x[2] != 255]
    out.append(f"  new areas: changes of city or owner {len(late)}; marches to one {sum(c for (n, a), c in goals.items() if a)}")
    out.append(f"  troops stuck on the way to a new place: {len(still)}")
    out += [f"    {day_text(d)} troop {t} of force {f} to base {n}: {days} days at cell {cell}" for d, n, f, days, t, cell in still[:20]]
    return out


AUDIT_HEADER = ROOT / "src" / "scenario_editor_audit.h"
# What the original does by itself: 군웅할거 without an edit, one year in the headless engine (2026-12-19). rule -> (new, still there after 30 days) of that year.
AUDIT_NORMAL = {0: (13, 11), 1: (1, 0), 5: (4, 5), 12: (21, 0), 19: (1, 0), 28: (3, 1), 30: (8, 3), 33: (1, 1)}
AUDIT_TRIBES = range(46, 51)  # 46-50 and the bandits stand still for months in the original too


def audit_names() -> list[str]:
    m = re.search(r"\*n\[Rules\]=\{(.*?)\};", AUDIT_HEADER.read_text(encoding="utf-8"), re.S) if AUDIT_HEADER.exists() else None
    return re.findall(r'"([^"]*)"', m.group(1)) if m else []


def audit(lines) -> list[str]:
    """baseid-96: sedit::audit::Follow's lines (scenario_editor_audit.h) of one launch; a game runs from one scenario_editor_audit_start to the next."""
    games: list[dict] = []
    other: collections.Counter = collections.Counter()
    for l in lines:
        m = LINE.match(l)
        if not m:
            continue
        d, e, a, v = int(m.group(2)), m.group(4), int(m.group(5) or 0) & 0xFFFFFFFF, int(m.group(6) or 0) & 0xFFFFFFFF
        if (e.startswith("exception_") and e != "exception_diagnostic_ready") or e in ("scenario_editor_late_write", "scenario_editor_watch_off", "scenario_editor_watch_bad"):
            other[e] += 1
        if not e.startswith("scenario_editor_audit_"):
            continue
        k = e[22:]
        if not games or k == "start":
            games.append({"ms": None, "hits": [], "months": [], "force": {}, "idle": [], "start": (a, v) if k == "start" else None, "last": d, "first": d, "people": [], "goods": [], "food": []})
        g = games[-1]
        g["last"] = d
        if k == "hit":
            g["hits"].append((d, a & 63, a >> 6 & 3, a >> 8, v))
        elif k == "ms":
            g["ms"] = a
        elif k == "month":
            g["months"].append((d, a & 255, a >> 8 & 255, a >> 16, v & 0xFFFF, v >> 16))
        elif k == "people":
            g["people"].append((a & 0xFFFF, a >> 16, v))
        elif k == "goods":
            g["goods"].append((a, v))
        elif k == "food":
            g["food"].append(a * 100)
        elif k == "force":
            g["force"].setdefault(a & 255, []).append((d, a >> 8 & 255, a >> 16, v & 0xFFFF, v >> 16))
        elif k == "idle":
            g["idle"].append((d, a & 255, a >> 8, v))
    if not games:
        return ["  (no scenario_editor_audit lines: local678 or later, diagnostic build, an edited scenario whose days passed)"]
    names = audit_names()
    out = []
    for g in games:
        days = g["last"] - g["first"]
        out.append(f"  {day_text(g['first'])} -> {day_text(g['last'])} ({days // 30} months), scenario {g['start'][1] if g['start'] else '?'}, edits {g['start'][0] if g['start'] else '?'}, first look {g['ms']} ms")
        wrong, usual = [], []
        for r in sorted({h[1] for h in g["hits"]}):
            rows = [h for h in g["hits"] if h[1] == r]
            n = [sum(h[2] == p for h in rows) for p in range(3)]
            rate = max(days, 90) / 360
            fine = r in AUDIT_NORMAL and not n[0] and n[1] <= 3 * max(1, AUDIT_NORMAL[r][0] * rate) and n[2] <= 3 * max(1, AUDIT_NORMAL[r][1] * rate)
            label = names[r] if r < len(names) else "?"
            first = ", ".join(f"{day_text(d)} #{i}:{v:#x}{'*' if p == 2 else ''}" for d, _, p, i, v in rows[:8])
            (usual if fine else wrong).append(f"    rule {r} {label}: at start {n[0]}, new {n[1]}, still after 30 days {n[2]} | {first}")
        idle = [x for x in g["idle"] if x[1] not in AUDIT_TRIBES]
        out.append("  WRONG: " + ("none" if not wrong and not idle else f"{len(wrong)} rules, {len(idle)} idle forces"))
        out += wrong + [f"    force {f} did nothing for {n} months at {day_text(d)} (officers {p})" for d, f, n, p in idle]
        out.append("  as in the original: " + ("none" if not usual else ""))
        out += usual
        if g["months"]:
            a, b = g["months"][0], g["months"][-1]
            p, q = (g["people"] or [(0, 0, 0)])[0], (g["people"] or [(0, 0, 0)])[-1]
            s, e = (g["goods"] or [(0, 0)])[0], (g["goods"] or [(0, 0)])[-1]
            out.append(f"  world: forces {a[1]}->{b[1]}, bases {a[2]}->{b[2]}, troops on the map {a[3]}->{b[3]}, serving {a[4]}->{b[4]}, free {a[5]}->{b[5]}, captive {p[0]}->{q[0]}, dead {p[1]}->{q[1]}")
            out.append(f"         soldiers {s[0]}->{e[0]}, gold {s[1]}->{e[1]}, food {(g['food'] or [0])[0]}->{(g['food'] or [0])[-1]}")
        quiet = [f for f, rows in sorted(g["force"].items()) if f not in AUDIT_TRIBES and len(rows) >= 4 and not any(r[2] for r in rows)]
        out.append("  forces without a unit on the map at any month's start (3 months or more): " + (", ".join(map(str, quiet)) or "none"))
    if other:
        out.append("  other: " + ", ".join(f"{e} x{c}" for e, c in other.most_common()))
    return out


def last_launch(path: Path) -> list[str]:
    """Only the editor's and exception lines since the last launch: a whole demo game writes a log of hundreds of MB."""
    keep: list[str] = []
    with path.open(encoding="utf-8", errors="replace") as f:
        for l in f:
            if any(f" {e} " in l for e in START_EVENTS):
                keep = []
            elif " scenario_editor_" in l or " exception_" in l:
                keep.append(l)
    return keep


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
    w = "2026-12-18 20:00:00 day=%d thread=1 scenario_editor_watch_%s army=%d value=%d hex=0"
    t = "\n".join(bases([w % (68400, "owner", 62 | 255 << 8 | 3 << 16, 3000), w % (68400, "month", 20 | 35 << 8 | 2 << 20, 6 | 9 << 8), w % (68400, "base", 62 | 3 << 8 | 1 << 16 | 50 << 24, 3000),
                         w % (68500, "goal", 62 | 4 << 8, 17), w % (68510, "owner", 62 | 3 << 8 | 4 << 16, 900), w % (68520, "bad", 4 | 62 << 8, 0), w % (68540, "still", 62 | 4 << 8 | 41 << 16, 17 | 300 << 16)]))
    assert "new bases 6, new areas 9" in t and "190.4.21 base 62: force 3 -> 4, troops 900" in t and "base 62: no name label x1" in t, t
    assert "durability 5000; marches to it 1" in t and "troop 17 of force 4 to base 62: 41 days at cell 300" in t, t
    w = "2026-12-19 20:00:00 day=%d thread=1 scenario_editor_audit_%s army=%d value=%d hex=0"
    t = "\n".join(audit([w % (69990, "start", 12, 3), w % (69990, "hit", 26 | 7 << 8, 9), w % (69990, "month", 25 | 43 << 8, 600 | 30 << 16), w % (69990, "people", 2 | 100 << 16, 600), w % (69990, "ms", 4, 0),
                         w % (70020, "hit", 5 | 1 << 6 | 52 << 8, 3), w % (70050, "hit", 8 | 1 << 6 | 77 << 8, 1), w % (70080, "hit", 8 | 2 << 6 | 77 << 8, 1), w % (70080, "idle", 3 | 2 << 8, 9),
                         w % (70080, "idle", 46 | 2 << 8, 9), w % (70080, "month", 24 | 44 << 8 | 5 << 16, 601)]))
    assert "WRONG: 2 rules, 1 idle forces" in t and "rule 8 " in t and "still after 30 days 1" in t and "force 3 did nothing for 2 months" in t and "force 46" not in t, t
    assert "forces 25->24, bases 43->44" in t and t.index("rule 5 ") > t.index("as in the original"), t
    assert len(audit_names()) == 35, audit_names()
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
    ap.add_argument("--bases", action="store_true", help="new castles, gates, towns and ports over the last launch (baseid-52, tactics log)")
    ap.add_argument("--audit", action="store_true", help="edited scenario: wrong references and idle forces over the last launch (baseid-96, tactics log)")
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args(argv)
    if a.selftest:
        return selftest()
    base = a.dir or game_dir()
    if a.bases:
        path = base / (LOGS["tactics"].replace(".log", ".old.log") if a.old else LOGS["tactics"])
        print(f"## {path.name}: new bases and areas, last launch")
        print("\n".join(bases(last_launch(path))))
        return 0
    if a.audit:
        path = base / (LOGS["tactics"].replace(".log", ".old.log") if a.old else LOGS["tactics"])
        print(f"## {path.name}: audit of the edited scenario, last launch")
        print("\n".join(audit(last_launch(path))))
        return 0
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
