#!/usr/bin/env python
"""Find the game places a closed-source mod DLL patches, from the original bytes it keeps (compat1210, 2026-12-10).

    python -I -X utf8 tools/compat/foreign_expect_scan.py <unpacked game exe> <mod.dll> [<mod.dll> ...] [--min 10] [--json OUT]

Mods that check "the bytes are still the original ones" before writing (sam14 loader modules, ModCore S14_Hook.expected)
carry copies of those original bytes in their data sections. This scans the DLL's non-code sections for runs of at
least --min bytes that occur in the game's executable sections, and also lists 32-bit values in the DLL data that
are RVAs into the game's code (tables of sites). Static reading only: the DLLs are never loaded or run.
Output: one line per candidate place (RVA, length, how many times the run occurs in the game, DLL offset).
"""
import argparse, json, os, struct, sys


def sections(d):
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    n = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    out = []
    for k in range(n):
        o = pe + 24 + opt + 40 * k
        name = d[o:o + 8].rstrip(b'\0').decode('latin1')
        vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8)
        ch = struct.unpack_from('<I', d, o + 36)[0]
        out.append((name, va, vs, ro, rs, ch))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('exe')
    ap.add_argument('dlls', nargs='+')
    ap.add_argument('--min', type=int, default=10)
    ap.add_argument('--json')
    a = ap.parse_args()
    exe = open(a.exe, 'rb').read()
    code = [(va, vs, ro, rs) for name, va, vs, ro, rs, ch in sections(exe) if ch & 0x20000000]
    K = a.min
    report = {}
    for path in a.dlls:
        d = open(path, 'rb').read()
        data = [(name, ro, rs) for name, va, vs, ro, rs, ch in sections(d) if not (ch & 0x20000000) and name not in ('.reloc', '.rsrc', '.pdata')]
        keys = {}
        for name, ro, rs in data:
            blob = d[ro:ro + rs]
            for i in range(0, len(blob) - K + 1):
                w = blob[i:i + K]
                if w.count(0) > K // 2 or w.count(0xCC) > K // 2 or len(set(w)) < 4:
                    continue
                keys.setdefault(w, []).append(ro + i)
        hits = {}
        for va, vs, ro, rs in code:
            blob = exe[ro:ro + min(vs, rs)]
            for i in range(0, len(blob) - K + 1):
                w = blob[i:i + K]
                if w in keys:
                    hits.setdefault(w, []).append(va + i)
        cands = []
        for w, rvas in hits.items():
            if len(rvas) > 3:
                continue
            for off in keys[w]:
                cands.append((rvas[0], off, len(rvas)))
        cands.sort(key=lambda c: (c[0] - c[1], c[0]))      # one run = one (game RVA - DLL offset) delta, consecutive RVAs
        merged = []
        for rva, off, cnt in cands:
            m = merged[-1] if merged else None
            if m and m[0] - m[2] == rva - off and rva <= m[0] + m[1]:
                m[1] = max(m[1], rva - m[0] + K)
                m[3] = max(m[3], cnt)
            else:
                merged.append([rva, K, off, cnt])
        best = {}
        for r in merged:                                   # the same game run kept twice in the DLL: list it once
            if r[0] not in best or r[1] > best[r[0]][1]:
                best[r[0]] = r
        merged = sorted(best.values())
        lo = min(va for va, vs, ro, rs in code)
        hi = max(va + vs for va, vs, ro, rs in code)
        rvas = set()
        for name, ro, rs in data:
            blob = d[ro:ro + rs]
            for i in range(0, len(blob) - 3, 4):
                v = struct.unpack_from('<I', blob, i)[0]
                if lo <= v < hi and v & 0xF and v > 0x10000:
                    rvas.add(v)
        name = os.path.basename(path)
        report[name] = {'expect_runs': [{'rva': '%X' % r, 'len': l, 'dll_off': '%X' % o, 'game_copies': c} for r, l, o, c in merged],
                        'rva_values': len(rvas)}
        print('== %s: %d original-byte runs, %d code-RVA-looking values' % (name, len(merged), len(rvas)))
        for r, l, o, c in merged:
            print('  %08X +%-3d dll+%X copies=%d' % (r, l, o, c))
    if a.json:
        json.dump(report, open(a.json, 'w', encoding='utf-8'), indent=1)


if __name__ == '__main__':
    main()
