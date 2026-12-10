"""First-run capture ledger (local343, [diagnostics] ai_trace_capture=1; files from native_ai_trace.inl fn::cap).

    python -B -X utf8 tools/capture_ledger.py <cap_<time> folder> [--known <tsv>] [--list N]
    python -B -X utf8 tools/capture_ledger.py --selftest

Joins sites.csv (every INT3 site), hits.csv (first run of a site) and caps.csv (one row per turn clone) into:
  seen / not seen, and for seen sites: stored (its turn clone was written), no clone (cap 0: no clone open at that
  moment), failed (clone or write failed), pending (no caps.csv row: still being written or the game ended first).
  The success criterion of the pilot / 20-year run: failed + no clone = 0 for turn-thread and computer-decision hits.
--known: a TSV whose first column is an RVA (hex), e.g. San14Library/materials/cycle_functions.tsv: how many of
  those functions are sites, seen, unseen.
"""
import argparse
import csv
import os
import sys
import tempfile
from collections import Counter

FLAG_NAMES = ((1, "turn window"), (2, "computer decision"), (4, "turn thread"), (8, "no caller"))


def read_csv(path):
    if not os.path.exists(path):
        return []
    with open(path, encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def read_meta(path):
    meta = {}
    if os.path.exists(path):
        for line in open(path, encoding="utf-8"):
            k, _, v = line.strip().partition("=")
            if k:
                meta[k] = v
    return meta


def ledger(folder, known=None):
    sites = {int(r["rva"], 16): int(r["kind"]) for r in read_csv(os.path.join(folder, "sites.csv"))}
    hits = {}
    for r in read_csv(os.path.join(folder, "hits.csv")):
        rva = int(r["rva"], 16)
        hits.setdefault(rva, {k: int(r[k], 16) if k == "caller" else int(r[k]) for k in ("kind", "day", "cap", "tid", "caller", "flags")})
    caps = {int(r["id"]): r for r in read_csv(os.path.join(folder, "caps.csv"))}
    out = {"meta": read_meta(os.path.join(folder, "capture.txt")), "sites": len(sites),
           "kinds": Counter(sites.values()), "seen": len(hits), "unseen": len(sites) - len(hits)}
    cls = Counter()
    scope = Counter()
    per_cap = Counter()
    bad = []
    for rva, h in hits.items():
        c = h["cap"]
        if c == 0:
            k = "no_clone"
        elif c not in caps:
            k = "pending"
        elif caps[c]["status"] == "written":
            k = "stored"
        else:
            k = "failed:" + caps[c]["status"]
        cls[k] += 1
        per_cap[c] += 1
        in_scope = h["flags"] & 6
        scope[("scope" if in_scope else "other") + ":" + k] += 1
        if k != "stored":
            bad.append((rva, k, h))
    out["class"] = cls
    out["scope"] = scope
    out["bad"] = sorted(bad, key=lambda b: (not (b[2]["flags"] & 6), b[2]["day"], b[0]))
    status = Counter(r["status"] for r in caps.values())
    written = [r for r in caps.values() if r["status"] == "written"]

    def num(rows, key):
        return [int(r[key]) for r in rows if r.get(key, "").isdigit()]
    out["caps"] = {"rows": len(caps), "status": status,
                   "clone_ms": num(caps.values(), "clone_ms"), "wait_ms": num(caps.values(), "wait_ms"),
                   "write_ms": num(written, "write_ms"), "new_mib": [n * 4096 >> 20 for n in num(written, "new")],
                   "store_mib": max(num(caps.values(), "store_mib") or [0]), "hits_per_cap": per_cap}
    if known:
        rvas = set()
        with open(known, encoding="utf-8") as f:
            for line in f:
                first = line.split("\t", 1)[0].strip()
                try:
                    rvas.add(int(first, 16))
                except ValueError:
                    pass
        out["known"] = {"listed": len(rvas), "sites": len(rvas & set(sites)), "seen": len(rvas & set(hits)),
                        "unseen_sites": sorted((rvas & set(sites)) - set(hits)), "not_sites": sorted(rvas - set(sites))}
    return out


def stat(values):
    if not values:
        return "-"
    return f"n {len(values)} avg {sum(values) / len(values):.0f} max {max(values)}"


def report(r, list_n):
    m = r["meta"]
    print(f"capture.txt: stamp {m.get('exe_stamp', '?')} armed {m.get('armed', '?')} trace_mode {m.get('trace_mode', '?')} "
          f"ccz_bands {m.get('ccz_bands', '?')} setting148 {m.get('setting148_e58', '?')}/{m.get('setting148_404', '?')}/{m.get('setting148_10c', '?')}")
    k = r["kinds"]
    print(f"sites {r['sites']} (pdata {k.get(0, 0)}, chained {k.get(1, 0)}, extra {k.get(2, 0)}); seen {r['seen']}, not seen {r['unseen']}")
    print("seen by result: " + ", ".join(f"{a} {b}" for a, b in sorted(r["class"].items())))
    print("  turn thread / computer decision: " + ", ".join(f"{a[6:]} {b}" for a, b in sorted(r["scope"].items()) if a.startswith("scope:")))
    print("  other threads: " + ", ".join(f"{a[6:]} {b}" for a, b in sorted(r["scope"].items()) if a.startswith("other:")))
    c = r["caps"]
    print(f"clones {c['rows']}: " + ", ".join(f"{a} {b}" for a, b in sorted(c["status"].items())))
    print(f"  clone_ms {stat(c['clone_ms'])}; wait_ms {stat(c['wait_ms'])}; write_ms {stat(c['write_ms'])}; new MiB per stored turn {stat(c['new_mib'])}; store {c['store_mib']} MiB")
    if "known" in r:
        kn = r["known"]
        print(f"known list: {kn['listed']} functions, {kn['sites']} are sites, {kn['seen']} seen, {len(kn['unseen_sites'])} unseen sites, {len(kn['not_sites'])} not sites")
    in_scope_bad = sum(1 for b in r["bad"] if b[2]["flags"] & 6)
    print(f"success criterion (turn thread / computer decision hits without a stored turn): {in_scope_bad}" + (" OK" if not in_scope_bad else ""))
    for rva, kind, h in r["bad"][:list_n]:
        flags = "+".join(n for bit, n in FLAG_NAMES if h["flags"] & bit) or "-"
        print(f"  {rva:X} {kind} day {h['day']} cap {h['cap']} tid {h['tid']} caller {h['caller']:X} {flags}")


def selftest():
    with tempfile.TemporaryDirectory() as d:
        def w(name, text):
            with open(os.path.join(d, name), "w", encoding="utf-8", newline="") as f:
                f.write(text)
        w("capture.txt", "exe_stamp=6AD06F53\narmed=4\n")
        w("sites.csv", "rva,kind\n1000,0\n1010,1\n1020,2\n1030,0\n")
        w("hits.csv", "rva,kind,day,cap,tid,caller,flags\n1000,0,10,1,5,2000,4\n1010,1,10,0,5,0,12\n1020,2,11,2,7,3000,0\n")
        w("caps.csv", "id,day,status,clone_ms,wait_ms,write_ms,pages,zero,new,reused,unreadable,runs,store_mib,hits_total,err\n"
                      "1,10,written,120,0,9000,100,10,90,0,0,5,1,1,0\n2,11,disk_low,100,0,0,0,0,0,0,0,0,1,3,0\n")
        known = os.path.join(d, "known.tsv")
        w("known.tsv", "rva\tname\n1000\ta\n1030\tb\n9999\tc\n")
        r = ledger(d, known)
        assert r["sites"] == 4 and r["seen"] == 3 and r["unseen"] == 1, r
        assert r["class"] == Counter({"stored": 1, "no_clone": 1, "failed:disk_low": 1}), r["class"]
        assert r["scope"]["scope:stored"] == 1 and r["scope"]["scope:no_clone"] == 1 and r["scope"]["other:failed:disk_low"] == 1, r["scope"]
        assert r["known"]["sites"] == 2 and r["known"]["seen"] == 1 and r["known"]["unseen_sites"] == [0x1030] and r["known"]["not_sites"] == [0x9999]
        assert [b[0] for b in r["bad"]] == [0x1010, 0x1020], r["bad"]
    print('{"status": "capture_ledger_selftest_ok"}')
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("folder", nargs="?")
    ap.add_argument("--known")
    ap.add_argument("--list", type=int, default=30)
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not a.folder:
        ap.error("folder required")
    report(ledger(a.folder, a.known), a.list)
    return 0


if __name__ == "__main__":
    sys.exit(main())
