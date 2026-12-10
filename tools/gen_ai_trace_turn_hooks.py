"""Entry-hook table for the original-only trace (user 2026-11-25 local339 "모르는 함수에 훅을 전체 다 걸어서 군단 장악 100%").
Read-only on the decoded reference image; writes src/ai_trace_turn_hooks.h only (default mode).

  python -X utf8 tools/gen_ai_trace_turn_hooks.py --check-targets          # the decoder must re-derive every fn_trace target row exactly
  python -X utf8 tools/gen_ai_trace_turn_hooks.py --show B28BB0 B6A40       # prologue rows for hand-listed fn_trace targets
  python -X utf8 tools/gen_ai_trace_turn_hooks.py [--tsv PATH] [--list-new] # generate the header from San14Library/materials/turn_functions.tsv

A function is hooked at its entry only when its first whole instructions (>= 5 bytes, <= 16) hold at most one position-dependent field
the trampoline can re-aim (rel32/RIP disp32 that ends its instruction, or one short jcc), contain no ret/int3/short jmp/loop and no call
(a call made from the stub would leave a return address without unwind info), no branch inside the function lands in (entry, entry+5),
no patch or guard range of the mod (build/development/hook_map.json code sites, source rows `GA(GA_x)[+off],size`) overlaps them, and
MSVC dumpbin's disassembly of the reference image has exactly the same instruction starts in the displaced bytes (--no-xcheck skips
that cross-check of the decoder). Library rows (Ghidra name not FUN_), node Execute functions, fn_trace targets and
the blackboard functions are left out. Every row's address is a table-only id (tools/gen_signatures.py addid --table-only): an unknown
build resolves it to 0 and the row is skipped; the runtime also compares the entry bytes before patching. Rows hold the bare id (GA(id)
is applied at install), so the table needs no dynamic initialisation."""
import argparse, csv, hashlib, json, os, re, struct, subprocess, sys
from pathlib import Path

P = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(P / 'tools'))
import pelib  # noqa: E402

SOURCE = P / 'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'
EXPECTED = '1a4a447d14e68c40ad2a5107c29c7341c10eee8fc297a7b35032900c341dbcaa'
FUNCS = P / 'research/ghidra_full/1a4a447d14e68c40/functions.tsv'
OUT = P / 'src/ai_trace_turn_hooks.h'
TSV = P.parent / 'San14Library/materials/turn_functions.tsv'
DUMPBIN = Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe')
HOOK_MAP = P / 'build/development/hook_map.json'
CODE_KINDS = {'call', 'jump', 'bytes', 'span', 'block'}
INL = P / 'src/native_ai_trace.inl'
NODES = P / 'src/ai_trace_nodes.h'
BOARD = {0xB28BB0, 0xB28D20, 0xB29250, 0xB29460, 0xB293C0, 0xB28C70, 0xB28DE0}


class Image:
    def __init__(self):
        self.pe = pelib.PE(str(SOURCE))
        data = open(SOURCE, 'rb').read()
        assert hashlib.sha256(data).hexdigest() == EXPECTED, 'decoded reference image changed'
        nt = struct.unpack_from('<I', data, 0x3C)[0]
        self.stamp = struct.unpack_from('<I', data, nt + 8)[0]
        self.base = struct.unpack_from('<Q', data, nt + 0x18 + 0x18)[0]
        self.text = self.pe.sec['.text']

    def read(self, rva, n):
        return self.pe.read(rva, n)


def insn(buf, i):
    """One instruction at buf[i]: dict(start, end, op, two, field, fend, jcc8, short, ret) or None (undecodable / VEX)."""
    n = len(buf)
    start = i
    opsz = False
    while i < n and buf[i] in pelib.PFX:
        opsz |= buf[i] == 0x66
        i += 1
    rex = 0
    if i < n and 0x40 <= buf[i] <= 0x4F:
        rex = buf[i]
        i += 1
    if i >= n:
        return None
    opat = i
    b = buf[i]
    i += 1
    two = None
    grp3 = False
    if b == 0x0F:
        if i >= n:
            return None
        two = buf[i]
        i += 1
        if two == 0x38:
            i += 1
            modrm, imm = 1, 0
        elif two == 0x3A:
            i += 1
            modrm, imm = 1, 1
        else:
            modrm, imm = pelib.M0[two], pelib.I0[two]
    elif b in (0xC4, 0xC5, 0x62) or b in pelib.BAD:
        return None
    else:
        modrm, imm = pelib.M[b], pelib.I[b]
        grp3 = b in (0xF6, 0xF7)
    field = -1
    call = two is None and b == 0xE8
    if modrm:
        if i >= n:
            return None
        mr = buf[i]
        i += 1
        call = call or (two is None and b == 0xFF and ((mr >> 3) & 7) in (2, 3))
        mod, rm = mr >> 6, mr & 7
        if mod != 3:
            sb = -1
            if rm == 4:
                if i >= n:
                    return None
                sb = buf[i] & 7
                i += 1
            if mod == 0:
                if rm == 5:
                    field = i
                    i += 4
                elif sb == 5:
                    i += 4
            elif mod == 1:
                i += 1
            else:
                i += 4
        if grp3 and ((mr >> 3) & 7) < 2:
            imm = 1 if b == 0xF6 else 2
    jcc8 = short = -1
    if imm == 1:
        i += 1
    elif imm == 2:
        i += 2 if opsz else 4
    elif imm == 3:
        i += 2
    elif imm == 4:
        if 0x70 <= b <= 0x7F and two is None and opat == start:
            jcc8 = opat
        else:
            short = opat
        i += 1
    elif imm == 5:
        field = i
        i += 4
    elif imm == 6:
        i += 8
    elif imm == 7:
        i += 8 if rex & 8 else (2 if opsz else 4)
    elif imm == 8:
        i += 3
    if i > n:
        return None
    return dict(start=start, end=i, op=b, two=two, field=field, jcc8=jcc8, short=short, call=call,
                ret=two is None and b in (0xC3, 0xC2, 0xCC, 0xCB, 0xCA))


def choose(buf):
    """(len, rel, jcc8) of the displaced prologue, or (None, reason)."""
    i = 0
    rel = jcc8 = -1
    while i < 5:
        d = insn(buf, i)
        if d is None:
            return None, 'undecodable'
        if d['ret']:
            return None, 'ret_in_prologue'
        if d['short'] >= 0:
            return None, 'short_branch'
        if d['call'] and d['end'] < 5:
            return None, 'call_in_patch'   # a thread inside that call at install time would return into the 5 patched bytes
        if d['field'] >= 0:
            if d['field'] + 4 != d['end']:
                return None, 'field_not_last'
            if rel >= 0 or jcc8 >= 0:
                return None, 'two_fields'
            rel = d['field']
        if d['jcc8'] >= 0:
            if rel >= 0 or jcc8 >= 0:
                return None, 'two_fields'
            jcc8 = d['jcc8']
        i = d['end']
    if i > 16:
        return None, 'too_long'
    return (i, rel, jcc8), None


def prologue_insns(buf, ln):
    """the decoded instructions of buf[0:ln] (choose() already accepted ln)."""
    out, i = [], 0
    while i < ln:
        d = insn(buf, i)
        out.append(d)
        i = d['end']
    return out


def mod_ranges():
    """[(lo, hi, where)] byte ranges the mod patches or guards in the reference build: hook_map code sites and source guard rows."""
    subprocess.run([sys.executable, '-X', 'utf8', str(P / 'tools/hook_map.py'), '--no-exe'], cwd=str(P), capture_output=True, check=False)
    out = []
    for st in json.load(open(HOOK_MAP, encoding='utf-8'))['sites']:
        if st.get('kind') in CODE_KINDS:
            v = (st.get('rva') or {}).get(EXPECTED[:8])
            if v:
                out.append((v, v + int(st.get('len') or 1), '%s %s' % (st.get('owner'), st.get('id'))))
    row = re.compile(r'GA\(GA_([0-9A-Fa-f]+)\)\s*(\+\s*0[xX][0-9A-Fa-f]+|\+\s*\d+)?\s*,\s*(0[xX][0-9A-Fa-f]+|\d+)\b')
    for fn in sorted(os.listdir(P / 'src')):
        if os.path.splitext(fn)[1] not in ('.h', '.inl', '.cpp') or fn.startswith('game_addresses') or fn == OUT.name:
            continue
        for ln, line in enumerate(open(P / 'src' / fn, encoding='utf-8', errors='replace'), 1):
            for m in row.finditer(line):
                v = int(m.group(1), 16) + (int(m.group(2).replace('+', '').strip(), 0) if m.group(2) else 0)
                out.append((v, v + int(m.group(3), 0), '%s:%d' % (fn, ln)))
    return out


def dumpbin_starts(img, windows):
    """{rva: [(offset, mnemonic)]} of dumpbin's instruction starts inside each window [rva, rva+n) (one pass over .text)."""
    _, va, vs, _, _ = img.text
    want = {}
    for rva, n in windows.items():
        for k in range(n):
            want[rva + k] = rva
    out = {rva: [] for rva in windows}
    cmd = [str(DUMPBIN), '/nologo', '/disasm:nobytes', '/range:0x%X,0x%X' % (img.base + va, img.base + va + vs), str(SOURCE)]
    pr = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, encoding='latin1', bufsize=1 << 20)
    for line in pr.stdout:
        if len(line) < 21 or line[18] != ':' or line[:2] != '  ':
            continue
        try:
            a = int(line[2:18], 16) - img.base
        except ValueError:
            continue
        r = want.get(a)
        if r is not None:
            words = line[20:].split()
            out[r].append((a - r, words[0] if words else ''))
    pr.wait()
    if pr.returncode != 0:
        raise SystemExit('dumpbin failed (%d)' % pr.returncode)
    return out


def branch_into(img, rva, size):
    """True when a decoded branch of the function body lands strictly inside its first 5 bytes."""
    buf = img.read(rva, max(size, 16))
    i = 0
    while i < len(buf):
        d = insn(buf, i)
        if d is None:
            break
        t = None
        if d['jcc8'] >= 0 or d['short'] >= 0:
            t = d['end'] + struct.unpack_from('<b', buf, d['end'] - 1)[0]
        elif d['field'] >= 0 and d['field'] + 4 == d['end'] and (d['op'] in (0xE8, 0xE9) or (d['two'] is not None and 0x80 <= d['two'] <= 0x8F)):
            t = d['end'] + struct.unpack_from('<i', buf, d['field'])[0]
        if t is not None and 0 < t < 5:
            return True
        i = d['end']
    return False


TARGET = re.compile(r'\{GA\(GA_([0-9A-F]+)\),(\d+),\{([^}]*)\},"([^"]+)","[^"]*",(?:true|false)(?:,k\w+)?(?:,(-?\d+))?(?:,(-?\d+))?')


def target_rows():
    text = INL.read_text(encoding='utf-8')
    body = text.split('static const Target targets[]={', 1)[1].split('};', 1)[0]
    for m in TARGET.finditer(body):
        rva, ln = int(m.group(1), 16), int(m.group(2))
        bs = bytes(int(x, 16) for x in m.group(3).split(','))
        yield rva, ln, bs, m.group(4), int(m.group(5) or -1), int(m.group(6) or -1)


def node_execs():
    text = NODES.read_text(encoding='utf-8')
    return {int(m.group(1), 16) for m in re.finditer(r'GA\(GA_[0-9A-F]+\),GA\(GA_([0-9A-F]+)\)', text)}


def functions():
    out = {}
    with open(FUNCS, encoding='utf-8', newline='') as f:
        for r in csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE):
            out[int(r['rva'], 16)] = int(r['size'])
    return out


def check_targets(img):
    bad = 0
    n = 0
    for rva, ln, bs, name, rel, jcc8 in target_rows():
        n += 1
        got, why = choose(img.read(rva, 32))
        if got != (ln, rel, jcc8) or img.read(rva, ln) != bs:
            bad += 1
            print('MISMATCH', name, 'row', (ln, rel, jcc8), 'decoder', got or why)
    print('{"status":"%s","targets":%d,"mismatch":%d}' % ('targets_rederived' if not bad else 'targets_mismatch', n, bad))
    return bad == 0


def row_text(img, rva):
    got, why = choose(img.read(rva, 32))
    if not got:
        return '%X: %s' % (rva, why)
    ln, rel, jcc8 = got
    bs = ','.join('0x%02X' % b for b in img.read(rva, ln))
    return '{GA(GA_%X),%d,{%s}  rel %d jcc8 %d' % (rva, ln, bs, rel, jcc8)


def generate(img, tsv, list_new, xcheck):
    funcs = functions()
    skip = node_execs() | {r[0] for r in target_rows()} | BOARD
    patched = mod_ranges()
    rows, reasons = [], {}
    seen = set()
    with open(tsv, encoding='utf-8', newline='') as f:
        for r in csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE):
            rva = int(r['rva'], 16)
            if rva in seen:
                continue
            seen.add(rva)
            why = None
            if not r['ghidra_name'].startswith('FUN_'):
                why = 'library'
            elif rva in skip:
                why = 'traced_elsewhere'
            elif rva not in funcs or funcs[rva] < 5:
                why = 'short_or_unknown'
            else:
                buf = img.read(rva, 32)
                got, why = choose(buf)
                if got and any(d['call'] for d in prologue_insns(buf, got[0])):
                    got, why = None, 'call_in_prologue'
                if got and branch_into(img, rva, funcs[rva]):
                    got, why = None, 'branch_into_prologue'
                if got and any(lo < rva + got[0] and hi > rva for lo, hi, _ in patched):
                    got, why = None, 'mod_patch_overlap'
                if got:
                    rows.append((rva,) + got)
            if why:
                reasons[why] = reasons.get(why, 0) + 1
    rows.sort()
    if xcheck:   # MSVC dumpbin must see the same instruction starts in the displaced bytes (and no call there)
        seen = dumpbin_starts(img, {r[0]: r[1] + 1 for r in rows})
        keep = []
        for r in rows:
            mine = [d['start'] for d in prologue_insns(img.read(r[0], 32), r[1])] + [r[1]]
            theirs = [o for o, _ in seen[r[0]]]
            if theirs != mine or any(mn == 'call' for o, mn in seen[r[0]] if o < r[1]):
                reasons['dumpbin_disagrees'] = reasons.get('dumpbin_disagrees', 0) + 1
                print('dumpbin disagrees %X: decoder %s dumpbin %s' % (r[0], mine, seen[r[0]]), file=sys.stderr)
            else:
                keep.append(r)
        rows = keep
    if list_new:
        have = set(int(m, 16) for m in re.findall(r'\bGA_([0-9A-F]+)=', (P / 'src/game_addresses_data.inl').read_text(encoding='utf-8')))
        print(' '.join('%X' % r[0] for r in rows if r[0] not in have))
        return 0
    out = ['// Generated by tools/gen_ai_trace_turn_hooks.py from San14Library/materials/turn_functions.tsv and the decoded reference image',
           '// (read-only). Original-only trace (ai_trace_original=1, diagnostic builds): entry hooks that record caller -> function edges.',
           '// Row: function address id (table-only; GA(id) at install), prologue length, rel / jcc8 field offset (-1 none), entry bytes.',
           '// Left out: %s.' % ', '.join('%s %d' % kv for kv in sorted(reasons.items())),
           '#include "game_addresses.h"',
           'struct TurnHook {unsigned id;unsigned char len;signed char rel,jcc8;unsigned char bytes[16];};',
           'constexpr unsigned kTurnHookStamp=0x%08Xu;   // EXE TimeDateStamp of the reference build the rows were read from' % img.stamp,
           'static const TurnHook turn_hooks[]={']
    for rva, ln, rel, jcc8 in rows:
        out.append('    {GA_%X,%d,%d,%d,{%s}},' % (rva, ln, rel, jcc8, ','.join('0x%02X' % b for b in img.read(rva, ln))))
    out.append('};')
    OUT.write_text('\n'.join(out) + '\n', encoding='utf-8', newline='\n')
    print('{"status":"turn_hooks_generated","rows":%d,"left_out":%d,%s}' % (len(rows), sum(reasons.values()),
          ','.join('"%s":%d' % kv for kv in sorted(reasons.items()))))
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--check-targets', action='store_true')
    ap.add_argument('--show', nargs='+')
    ap.add_argument('--tsv', default=str(TSV))
    ap.add_argument('--list-new', action='store_true', help='print the RVAs that still need table-only ids')
    ap.add_argument('--no-xcheck', action='store_true', help='skip the dumpbin cross-check of the displaced instructions')
    a = ap.parse_args()
    img = Image()
    if a.check_targets:
        return 0 if check_targets(img) else 1
    if a.show:
        for s in a.show:
            print(row_text(img, int(s, 16)))
        return 0
    return generate(img, a.tsv, a.list_new, not a.no_xcheck)


if __name__ == '__main__':
    sys.exit(main())
