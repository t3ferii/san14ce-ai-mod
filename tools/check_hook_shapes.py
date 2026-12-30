#!/usr/bin/env python
"""훅 호출 모양 검사 (audit1226-3, 3차 점검 줄기 A).

실제 진단판 DLL을 원작 이미지 사본에 올린 뒤(tools/switch_image_test.py의 실행 틀), 자리마다 우리 함수가 어느 것인지 읽고 두 쪽의 모양을 맞댄다.
원작 쪽은 기계어에서 센다: 함수가 쓰기 전에 읽는 인자 자리(레지스터·스택·실수)와, 부른 뒤에 쓰는 답. 우리 쪽은 .map의 이름에 든 형이다.

  S1  원작이 읽는 인자가 우리 함수에 없다: 원작을 이어 부를 때 그 자리에 쓰레기가 들어간다.
  S2  원작이 64비트로 읽는 인자를 우리는 32비트로 받는다: 포인터의 윗자리가 잘린다.
  S3  실수와 정수가 바뀌었다.
  S4  부른 쪽이 답을 쓰는데 우리 함수는 답이 없다(void).
  S5  부른 쪽이 답을 64비트로 쓰는데 우리 답은 32비트다.

    python -X utf8 tools/check_hook_shapes.py [--list] [--only 7E5B22,...] [--again] [--selftest]     (capstone이 없으면 uv로 스스로 다시 켠다)

늦게 거는 훅은 소스의 표에서, 우리가 부르는 원작 함수는 fn<형>(GA(GA_X))에서 읽는다. 보지 못하는 것: 조각 코드(hook_block·hook_span)로 들어가는 자리,
자리와 함수가 따로 적힌 훅 약 50곳(2026-12-27에 손으로 맞댐), 간접 호출로만 넘기는 인자. 뜻한 어긋남은 development/hook_shapes.json에 까닭과 함께 적는다.
"""
import argparse
import bisect
import ctypes
import json
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import switch_image_test as host                                                    # noqa: E402

KNOWN = os.path.join(ROOT, 'development', 'hook_shapes.json')
INT = ('rcx', 'rdx', 'r8', 'r9')
VOLATILE = {'rax', 'rcx', 'rdx', 'r8', 'r9', 'r10', 'r11'} | {f'xmm{i}' for i in range(6)}


def full(name):
    """The whole register of a part: ('rcx', bytes read)."""
    m = re.fullmatch(r'r(\d+)([dwb]?)', name)
    if m:
        return 'r' + m[1], {'': 8, 'd': 4, 'w': 2, 'b': 1}[m[2]]
    if name in ('rax', 'rbx', 'rcx', 'rdx', 'rsi', 'rdi', 'rbp', 'rsp'):
        return name, 8
    if re.fullmatch(r'e(ax|bx|cx|dx|si|di|bp|sp)', name):
        return 'r' + name[1:], 4
    if re.fullmatch(r'(ax|bx|cx|dx|si|di|bp|sp)', name):
        return 'r' + name, 2
    if re.fullmatch(r'[abcd][lh]', name):
        return f'r{name[0]}x', 1
    if re.fullmatch(r'(si|di|bp|sp)l', name):
        return 'r' + name[:2], 1
    m = re.fullmatch(r'[xyz]mm(\d+)', name)
    return ('xmm' + m[1], 16) if m else (name, 0)


class Image:
    """The unpacked original: its code, the functions of .pdata and what each of them reads."""
    def __init__(self):
        import capstone
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.cs.detail = True
        self.X = capstone.x86
        self.d = open(host.IMAGE, 'rb').read()
        e, = struct.unpack_from('<I', self.d, 0x3C)
        n, = struct.unpack_from('<H', self.d, e + 6)
        so, = struct.unpack_from('<H', self.d, e + 20)
        self.base, = struct.unpack_from('<Q', self.d, e + 24 + 24)
        self.parts = []
        for i in range(n):
            o = e + 24 + so + 40 * i
            name = self.d[o:o + 8].rstrip(b'\0').decode()
            size, rva, raw_size, raw = struct.unpack_from('<IIII', self.d, o + 8)
            self.parts.append((name, rva, min(size, raw_size) if raw_size else 0, raw))
        self.text = next(p for p in self.parts if p[0] == '.text')
        rva, size = struct.unpack_from('<II', self.d, e + 24 + 112 + 8 * 3)
        at = self.at(rva)
        self.spans = sorted(struct.unpack_from('<III', self.d, at + i) for i in range(0, size, 12))
        self.spans = [s for s in self.spans if s[0]]
        self.starts = [s[0] for s in self.spans]
        self.head = {}                                                         # a later piece of a function -> where the function begins
        for start, _, info in self.spans:
            for _ in range(32):
                u = self.at(info)
                if u is None or not self.d[u] >> 3 & 4:
                    break
                start0, _, info = struct.unpack_from('<III', self.d, u + 4 + 2 * (self.d[u + 2] + 1 & ~1))
                self.head[start] = start0
        self.reads, self.busy, self.code = {}, set(), {}

    def at(self, rva):
        for _, r, size, raw in self.parts:
            if r <= rva < r + size:
                return raw + rva - r
        return None

    def q(self, rva):
        a = self.at(rva)
        return struct.unpack_from('<Q', self.d, a)[0] if a is not None else 0

    def ins(self, rva):
        if rva not in self.code:
            a = self.at(rva)
            self.code[rva] = next(self.cs.disasm(self.d[a:a + 16], rva, 1), None) if a is not None and self.text[1] <= rva < self.text[1] + self.text[2] else None
        return self.code[rva]

    def callers(self, target):
        """Every E8 whose displacement leads to target (by bytes: a few may be no instruction)."""
        import array
        out, (_, rva, size, raw) = [], self.text
        blob = self.d[raw:raw + size]
        for m in re.finditer(b'\xE8', blob):
            i = m.start()
            if i + 5 <= size and rva + i + 5 + struct.unpack_from('<i', blob, i + 1)[0] == target:
                out.append(rva + i)
        return out

    def _index(self):
        if not hasattr(self, 'calls'):
            self.calls = {}
            _, rva, size, raw = self.text
            blob = self.d[raw:raw + size]
            for m in re.finditer(b'\xE8', blob):
                i = m.start()
                if i + 5 <= size:
                    t = rva + i + 5 + struct.unpack_from('<i', blob, i + 1)[0]
                    if rva <= t < rva + size:
                        self.calls.setdefault(t, []).append(rva + i)
        return self.calls

    # ---- what a function reads of its caller: {'rcx': bytes, 'xmm1': 16, 's4': bytes (the fifth argument), ..}
    def args(self, start, depth=0):
        if start in self.reads:
            return self.reads[start]
        if start in self.busy or depth > 12:
            return {}
        self.busy.add(start)
        out, seen, work = {}, {}, [(start, frozenset(INT) | {f'xmm{i}' for i in range(4)}, (('rsp', 0),), frozenset())]
        steps = 0
        while work and steps < 60000:
            at, fresh, frame, killed = work.pop()
            while True:
                steps += 1
                key = (at, frame)
                old = seen.get(key)
                if old is not None and fresh <= old[0] and killed >= old[1]:
                    break
                seen[key] = (fresh | old[0], killed & old[1]) if old else (fresh, killed)
                i = self.ins(at)
                if i is None:
                    break
                fresh, frame, killed, go = self.step(i, fresh, dict(frame), killed, out, depth)
                frame = tuple(sorted(frame.items(), key=str))
                if not go:
                    break
                for extra in go[1:]:
                    work.append((extra, fresh, frame, killed))
                at = go[0]
        self.busy.discard(start)
        self.reads[start] = out
        return out

    def step(self, i, fresh, frame, killed, out, depth):
        X = self.X
        name, ops = i.mnemonic, i.operands

        def note(reg, size):
            if reg in fresh:
                out[reg] = max(out.get(reg, 0), size)

        def spot(m):   # the offset from the entry's rsp of a plain stack operand
            b = i.reg_name(m.mem.base) if m.mem.base else None
            return frame[b] + m.mem.disp if isinstance(frame.get(b), int) and not m.mem.index else None

        def deref(reg):   # an argument is used as a pointer or compared as 64 bits: it is one
            if isinstance(frame.get(reg), str):
                out[frame[reg]] = 8
            elif reg in fresh and reg in INT:
                out[reg] = 8
        clears = name in ('xor', 'xorps', 'pxor', 'xorpd', 'sub', 'sbb') and len(ops) == 2 and ops[0].type == ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg or \
            name == 'or' and ops[1].type == X.X86_OP_IMM and ops[1].imm in (-1, 0xFFFFFFFF, 0xFFFFFFFFFFFFFFFF)
        given = None                                                           # the argument that the first operand holds from now on
        call = name == 'call'
        if name.startswith('nop'):
            return fresh, frame, killed, [i.address + i.size]
        # reads
        for n, o in enumerate(ops):
            if o.type == X.X86_OP_MEM:
                for r in (o.mem.base, o.mem.index):
                    if r:
                        note(full(i.reg_name(r))[0], 4)
                        if name != 'lea':
                            deref(full(i.reg_name(r))[0])
                s = spot(o)
                if s is not None and s >= 0x28 and s not in killed and name != 'lea' and not (n == 0 and name.startswith('mov')):
                    k = 's%d' % (s // 8 - 1)
                    out[k] = max(out.get(k, 0), o.size if o.size == 16 else min(o.size, 4))
                    if name == 'mov' and o.size == 8:
                        given = k
            elif o.type == X.X86_OP_REG and not clears and not call:
                r, size = full(i.reg_name(o.reg))
                writes_only = n == 0 and (name.startswith(('mov', 'lea', 'set', 'cvt', 'pop', 'sqrt', 'rcp', 'rsqrt', 'round')) or name == 'imul' and len(ops) == 3)
                if not writes_only:
                    note(r, size if r.startswith('xmm') else min(size, 4))
                    if size == 8 and name in ('cmp', 'test') and not r.startswith('xmm'):
                        deref(r)
                    if size == 8 and name == 'mov' and ops[0].type == X.X86_OP_REG:
                        given = frame[r] if isinstance(frame.get(r), str) else r if r in fresh and r in INT else None
        # control
        if call or name == 'jmp':
            if ops and ops[0].type == X.X86_OP_IMM:
                t = ops[0].imm
                here = self.root(i.address)
                if call or not frame.get('rsp') and (here is None or self.root(t) != here):   # a way out has given its stack back
                    inner = self.args(t, depth + 1) if self.ins(t) is not None else {}
                    for r, size in inner.items():
                        if r[0] != 's':
                            note(r, size)
                            if size == 8 and r in INT:
                                deref(r)
                        elif not call:
                            out[r] = max(out.get(r, 0), size)
                    if not call:
                        return fresh, frame, killed, None
                else:
                    return fresh, frame, killed, [t]
            elif not call:
                return fresh, frame, killed, None                              # a table or an indirect way out
            return fresh - VOLATILE, {r: v for r, v in frame.items() if r not in VOLATILE}, killed, [i.address + i.size]
        if name.startswith('ret') or name in ('int3', 'ud2', 'hlt'):
            return fresh, frame, killed, None
        go = [i.address + i.size]
        if name.startswith('j') and ops and ops[0].type == X.X86_OP_IMM:
            go.append(ops[0].imm)
            return fresh, frame, killed, go
        # writes
        if name == 'push':
            frame['rsp'] = frame.get('rsp', 0) - 8
        elif name == 'pop' and 'rsp' in frame:
            frame['rsp'] += 8
        if ops and ops[0].type == X.X86_OP_MEM and name.startswith('mov'):
            s = spot(ops[0])
            if s is not None and s >= 0x28:
                killed = killed | {s}
        _, wrote = i.regs_access()
        for r in wrote:
            w, size = full(i.reg_name(r))
            if w == 'rsp':
                if name in ('sub', 'add') and ops[1].type == X.X86_OP_IMM and 'rsp' in frame:
                    frame['rsp'] += -ops[1].imm if name == 'sub' else ops[1].imm
                elif name == 'mov' and ops[1].type == X.X86_OP_REG and isinstance(frame.get(i.reg_name(ops[1].reg)), int):
                    frame['rsp'] = frame[i.reg_name(ops[1].reg)]
                elif name == 'lea' and isinstance(frame.get(i.reg_name(ops[1].mem.base)), int):
                    frame['rsp'] = frame[i.reg_name(ops[1].mem.base)] + ops[1].mem.disp
                elif name not in ('push', 'pop'):
                    frame.pop('rsp', None)
                continue
            fresh = fresh - {w}                                                # a byte written: the later reads are of that byte
            frame.pop(w, None)
            if given and full(i.reg_name(ops[0].reg))[0] == w:
                frame[w] = given
            elif name == 'mov' and ops[1].type == X.X86_OP_REG and i.reg_name(ops[1].reg) in ('rsp',) and 'rsp' in frame:
                frame[w] = frame['rsp']
            elif name == 'lea' and ops[1].mem.base and not ops[1].mem.index and isinstance(frame.get(i.reg_name(ops[1].mem.base)), int):
                frame[w] = frame[i.reg_name(ops[1].mem.base)] + ops[1].mem.disp
        return fresh, frame, killed, go

    def starts_set(self):
        if not hasattr(self, '_starts'):
            self._starts = set(self.starts)
        return self._starts

    def root(self, rva):
        k = bisect.bisect_right(self.starts, rva) - 1
        return self.head.get(self.starts[k], self.starts[k]) if k >= 0 and rva < self.spans[k][1] else None

    # ---- what the code after a call does with the answer: 0 nothing, else the bytes read of rax, 'x' = of xmm0, 'r' = it is this function's own answer
    def answer(self, after):
        X, seen, work, best = self.X, set(), [(after, frozenset(('rax',)), True)], set()
        while work and len(seen) < 600:
            at, held, xmm = work.pop()                                         # held: the registers the answer is in
            while (at, held, xmm) not in seen and (held or xmm) and len(seen) < 600:
                seen.add((at, held, xmm))
                i = self.ins(at)
                if i is None:
                    break
                name, ops = i.mnemonic, i.operands
                if name.startswith('nop'):
                    at += i.size
                    continue
                clears = name in ('xor', 'xorps', 'pxor') and len(ops) == 2 and ops[0].type == ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg
                if name.startswith('ret'):
                    if 'rax' in held or xmm:
                        best.add('r')
                    break
                copy = name == 'mov' and ops[0].type == ops[1].type == X.X86_OP_REG
                for n, o in enumerate(ops):
                    if clears:
                        break
                    if o.type == X.X86_OP_MEM:
                        if any(r and full(i.reg_name(r))[0] in held for r in (o.mem.base, o.mem.index)):
                            best.add(4 if name == 'lea' else 8)
                    elif o.type == X.X86_OP_REG and not (n == 0 and name.startswith(('mov', 'lea', 'set', 'cvt', 'pop'))):
                        w, size = full(i.reg_name(o.reg))
                        if w in held:
                            best.add(4 if copy or name in ('mov', 'push', 'and') else size)
                        if w == 'xmm0' and xmm:
                            best.add('x')
                if name in ('cdqe', 'cdq', 'cqo') and 'rax' in held:
                    best.add(8 if name == 'cqo' else 4)
                    held = held - {'rax'}
                if name == 'call':
                    held, xmm, at = held - VOLATILE, False, at + i.size
                    continue
                if name == 'jmp':
                    if ops[0].type != X.X86_OP_IMM or self.root(at) is None or self.root(at) != self.root(ops[0].imm):
                        break
                    at = ops[0].imm
                    continue
                if name.startswith('j') and ops[0].type == X.X86_OP_IMM:
                    work.append((ops[0].imm, held, xmm))
                given = copy and full(i.reg_name(ops[1].reg))[0] in held and full(i.reg_name(ops[0].reg))[1] == 8
                _, wrote = i.regs_access()
                for r in wrote:
                    w, size = full(i.reg_name(r))
                    if size >= 4:
                        held = held - {w}
                    if w == 'xmm0':
                        xmm = False
                if given:
                    held = held | {full(i.reg_name(ops[0].reg))[0]}
                at += i.size
        return best


# ---------------------------------------------------------------- our side: the names of the .map
def undecorate(name):
    if not hasattr(undecorate, 'f'):
        undecorate.f = ctypes.windll.LoadLibrary('dbghelp.dll').UnDecorateSymbolName
    b = ctypes.create_string_buffer(4096)
    return b.value.decode('mbcs', 'replace') if undecorate.f(name.encode(), b, 4096, 0) else name


class Names:
    def __init__(self, folder):
        self.folder, self.maps = folder, {}

    def of(self, dll, rva):
        if dll not in self.maps:
            m, p = {}, os.path.join(self.folder, dll[:-4] + '.map')
            if os.path.exists(p):
                base = 0x180000000
                for line in open(p, encoding='mbcs', errors='replace'):
                    if 'Preferred load address' in line:
                        base = int(line.split()[-1], 16)
                    q = re.match(r'\s[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{16})', line)
                    if q:
                        m.setdefault(int(q[2], 16) - base, []).append(q[1])
            self.maps[dll] = m
        return self.maps[dll].get(rva, [])


def split_args(text):
    out, deep, cur = [], 0, ''
    for c in text:
        if c in '(<':
            deep += 1
        elif c in ')>':
            deep -= 1
        if c == ',' and not deep:
            out.append(cur)
            cur = ''
        else:
            cur += c
    return out + [cur] if cur and cur != 'void' else out


def kind(t):
    t = t.strip()
    if '*' in t or '&' in t:
        return 'p'
    if re.search(r'\b(float|double)\b', t):
        return 'f'
    if '__int64' in t or 'long long' in t or t in ('unsigned __int64', '__int64'):
        return 'p'
    if t in ('void', ''):
        return 'v'
    if re.search(r'\b(struct|class|union)\b', t):
        return 's'
    return 'i'


def signature(name):
    s = undecorate(name)
    m = re.match(r'(?:static |public: |private: |protected: )*(.*?)\s*(?:__cdecl|__fastcall)\s+(.*?)\((.*)\)(?:\s*noexcept)?\s*$', s)
    return (kind(m[1]), [kind(a) for a in split_args(m[3])], m[2], m[1].strip()) if m else None


def against(reads, ours):
    """What the original reads of its caller against the arguments that we have."""
    out = []
    for r, size in sorted(reads.items()):
        n = INT.index(r) if r in INT else int(r[3:]) if r.startswith('xmm') else int(r[1:])
        if r[0] == 's' and n < 4:
            continue
        if n >= len(ours):
            out.append(('S1', f'원작이 {n + 1}번째 인자({r})를 읽는데 우리 쪽 인자는 {len(ours)}개'))
        elif r.startswith('xmm') and ours[n] != 'f':
            out.append(('S3', f'{n + 1}번째 인자를 원작은 실수로 읽는다'))
        elif r in INT and ours[n] == 'f':
            out.append(('S3', f'{n + 1}번째 인자를 원작은 정수로 읽는다'))
        elif size == 8 and ours[n] == 'i' and not r.startswith('xmm'):
            out.append(('S2', f'{n + 1}번째 인자를 원작은 포인터(64비트)로 쓰는데 우리는 32비트'))
    return out


# ---------------------------------------------------------------- the original's functions that our source calls: fn<R(__fastcall *)(A,B)>(GA(GA_X))
FAST = r'([\w:*&<> ]+?)\s*\(\s*__fastcall\s*\*\s*(?:const\s*)?\w*\s*\)\s*\(([^()]*)\)'
FLOATS, WIDE = ('float', 'double'), ('uint64_t', 'int64_t', 'size_t', 'uintptr_t', 'intptr_t', 'Obj', 'unsigned long long', 'long long', 'HWND', 'HANDLE')


def our_kind(t):
    t = re.sub(r'\bstd::|\bconst\b|\bstruct\b', '', t).strip()
    if '*' in t or '&' in t:
        return 'p'
    t = re.sub(r'\s+\w+$', '', t) if re.match(r'(\w+)\s+\w+$', t) and t.split()[0] not in ('unsigned', 'long', 'signed') else t
    return 'v' if t in ('void', '') else 'f' if t in FLOATS else 'p' if t in WIDE else 'i'


def our_calls(root):
    """(rva, answer, arguments, 'file:line') of every written call or cast of an original function's address."""
    src = os.path.join(root, 'src')
    for name in sorted(os.listdir(src)):
        if not name.endswith(('.inl', '.h', '.cpp')) or name.startswith('game_addresses'):
            continue
        text = open(os.path.join(src, name), encoding='utf-8').read()
        named = {m[1]: (m[2], m[3]) for m in re.finditer(r'using\s+(\w+)\s*=\s*' + FAST + r'\s*;', text)}
        for m in re.finditer(r'\b\w+<\s*' + FAST + r'\s*>\s*\((?:\w+,)?\s*(?:GA\()?GA_([0-9A-F]+)\)?\s*\)', text):
            yield int(m[3], 16), m[1], m[2], f'{name}:{text.count(chr(10), 0, m.start()) + 1}'
        for m in re.finditer(r'\b\w+<\s*(\w+)\s*>\s*\((?:\w+,)?\s*(?:GA\()?GA_([0-9A-F]+)\)?\s*\)', text):
            if m[1] in named:
                yield int(m[2], 16), *named[m[1]], f'{name}:{text.count(chr(10), 0, m.start()) + 1}'


def check_calls(image, known, list_all):
    seen, bad, said = 0, 0, set()
    for rva, answer, args, where in our_calls(ROOT):
        if image.ins(rva) is None:
            continue
        ours = [our_kind(a) for a in args.split(',')] if args.strip() and args.strip() != 'void' else []
        seen += 1
        for code, what in against(image.args(rva), ours):
            key = f'{where.split(":")[0]} {rva:X} {code}'
            said.add(key)
            bad += key not in known
            if key not in known or list_all:
                print(f'{code} {where} {rva:X} {answer.strip()}({args}): {what}' + (f' [{known[key]}]' if key in known else ''))
    return seen, bad, said


DEFINED = re.compile(r'__fastcall\s+((?:\w+::)*\w+)\s*\(([^;{}]*)\)\s*(?:noexcept\s*)?\{')
PLACED = re.compile(r'&((?:\w+::)*\w+)(?:<[^<>()&;{}]*>)?\s*\)?\s*[,)}]')
PLACE = re.compile(r'(?:(?:\bGA\()?\bGA_([0-9A-F]+)\)?|\b(k[A-Z]\w*)\b)\s*(?:\+\s*(0x[0-9A-Fa-f]+|\d+)u?\b)?')


def our_places(root):
    """(rva, the replacement's signatures, 'file:line') of every written hook: the place followed by our function."""
    src, texts, every = os.path.join(root, 'src'), {}, {}
    for name in sorted(os.listdir(src)):
        if not name.endswith(('.inl', '.h', '.cpp')) or name.startswith('game_addresses'):
            continue
        text = re.sub(r'//[^\n]*', '', open(os.path.join(src, name), encoding='utf-8').read())
        sigs = {}
        for m in DEFINED.finditer(text):
            before = re.split(r'[;{}\n]', text[max(0, m.start() - 200):m.start()])[-1]
            answer = re.sub(r'\b(static|inline)\b|\[\[[^\]]*\]\]|template\s*<[^>]*>', '', before).strip()
            args = [x.split('=')[0] for x in split_args(m[2])] if m[2].strip() not in ('', 'void') else []
            for where in (sigs, every):
                where.setdefault(m[1].split('::')[-1], []).append((our_kind(answer), [our_kind(x) for x in args], m[1], answer))
        texts[name] = text, sigs
    for name, (text, sigs) in texts.items():
        fixed = {m[1]: int(m[2], 16) for m in re.finditer(r'\b(k[A-Z]\w*)\s*=\s*GA\(GA_([0-9A-F]+)\)', text)}
        for m in PLACED.finditer(text):
            found = sigs.get(m[1].split('::')[-1]) or '_' in m[1] and every.get(m[1].split('::')[-1])
            if not found:
                continue
            line = re.split(r'[;{}]|&&|\|\||:', text[max(0, m.start() - 220):m.start()].replace('::', '.'))   # the row or the call that names our function
            line = line[-1] if len(line) < 3 or re.search(r'\w', line[-1].split('(')[0].replace('to', '').replace('reinterpret_cast', '')) else ''.join(line[-3:])
            for p in PLACE.finditer(line):
                rva = int(p[1], 16) if p[1] else fixed.get(p[2])
                if rva is not None:
                    yield rva + (int(p[3], 0) if p[3] else 0), found, f'{name}:{text.count(chr(10), 0, m.start()) + 1}'
                    break


def compare(image, rva, slot, sig):
    """What differs, and what the two sides are."""
    answer, ours, _, _ = sig
    i = None if slot else image.ins(rva)
    if slot:
        target, sites = image.q(rva) - image.base, []
    elif i is not None and i.mnemonic in ('call', 'jmp') and i.operands[0].type == image.X.X86_OP_IMM:
        target, sites = i.operands[0].imm, [rva] if i.mnemonic == 'call' else []
    elif rva in image.starts_set():
        target, sites = rva, image._index().get(rva, [])[:40]
    elif i is not None and i.mnemonic == 'call':
        return None                                                            # an indirect call: nothing to hold it against
    else:
        return None
    if image.ins(target) is None:
        return None
    reads = image.args(target)
    out = against(reads, ours)
    used = set()
    for s in sites:
        used |= image.answer(s + 5)
    wide = {u for u in used if isinstance(u, int)}
    if answer == 'v' and (wide or 'x' in used):
        out.append(('S4', '부른 쪽이 답을 읽는데 우리 함수는 답이 없다' + ('' if wide else ' (실수)')))
    if answer == 'i' and 8 in wide:
        out.append(('S5', '부른 쪽이 답을 64비트로 읽는데 우리 답은 32비트'))
    if answer in 'ip' and 'x' in used and not wide:
        out.append(('S3', '부른 쪽은 실수 답을 읽는다'))
    return target, reads, used, out


def selftest(image):
    """Shapes that were wrong once, and wrong ones made here: every one must be told."""
    five = ['p'] * 5
    cases = [('S1', against(image.args(0xCC160), five), 'the region attack without its last two arguments (audit1226-3)'),
             ('S1', against(image.args(0xD4350), ['p', 'i', 'i', 'i']), 'the officer order without two of its formations'),
             ('S2', against(image.args(0x22D810), ['i']), 'a pointer taken as 32 bits'),
             ('S3', against(image.args(0x189A40), ['p', 'f', 'p']), 'a number taken as a fraction'),
             ('S4', compare(image, 0x5383B, False, ('v', ['p'], '', ''))[3], 'an answer that is read and not given'),
             ('S5', compare(image, 0x5383B, False, ('i', ['p'], '', ''))[3], 'a pointer answer cut to 32 bits'),
             ('S3', compare(image, 0x16CBD7, False, ('i', ['p', 'i', 'p'], '', ''))[3], 'a fraction answered as a number')]
    good = [against(image.args(0xCC160), five + ['i', 'i']), against(image.args(0x271E70), ['p', 'i', 'p', 'i', 'i']), compare(image, 0x5383B, False, ('p', ['p'], '', ''))[3]]
    missed = [why for code, out, why in cases if code not in [c for c, _ in out]]
    print(json.dumps({'status': 'hook_shapes_selftest_failed' if missed or any(good) else 'hook_shapes_selftest_passed', 'cases': len(cases) + len(good), 'missed': missed, 'false_alarms': [g for g in good if g]}, ensure_ascii=False))
    return 1 if missed or any(good) else 0


def main():
    try:
        import capstone                                                        # noqa: F401
    except ImportError:                                                        # the checks' own Python has no disassembler: once more with it
        return subprocess.run(['uv', 'run', '--no-project', '--with', 'capstone', 'python', '-B', '-X', 'utf8', os.path.abspath(__file__), *sys.argv[1:]], stdin=subprocess.DEVNULL).returncode
    ap = argparse.ArgumentParser()
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--only', default='')
    ap.add_argument('--again', action='store_true', help='the places of the last run')
    a = ap.parse_args()
    if a.selftest:
        return selftest(Image())
    kept = os.path.join(host.WORK, 'diag', 'shapes.json')
    if a.again:
        r = json.load(open(kept, encoding='utf-8'))
        lands, sites = ({int(k): v for k, v in r[k2].items()} for k2 in ('lands', 'sites'))
    else:
        dll = os.path.join(host.WORK, 'switch_image_host.dll')
        if not os.path.exists(dll) or os.path.getmtime(dll) < os.path.getmtime(os.path.join(ROOT, 'tests', 'switch_image_host.cpp')):
            host.build()
        sw, run = host.Switches(), host.Runner('diag', 1)
        r = run.run(sw.ini(set(sw.all)))
        if r['status'] != 'ok':
            print(json.dumps({'status': 'hook_shapes_failed', 'why': r['status']}))
            return 1
        lands, sites = r['lands'], r['sites']
        json.dump({'lands': lands, 'sites': sites}, open(kept, 'w', encoding='utf-8'))
    image, names = Image(), Names(os.path.join(ROOT, 'build', 'development', host.DLLS['diag']))
    tables = next(p for p in image.parts if p[0] == '.rdata')
    known = json.load(open(KNOWN, encoding='utf-8'))['known'] if os.path.exists(KNOWN) else {}
    only = {int(x, 16) for x in a.only.split(',') if x}
    seen = bad = unnamed = pieces = 0
    said = set()
    for rva in sorted(lands):
        if only and rva not in only:
            continue
        slot = tables[1] <= rva < tables[1] + tables[2]
        found = names.of(sites[rva], lands[rva])
        sigs = [s for s in map(signature, found) if s]
        if not sigs:
            unnamed += 1
            if a.list:
                print(f'{rva:X} {sites[rva]}+{lands[rva]:X} 이름 없음 {found[:2]}')
            continue
        got = [compare(image, rva, slot, s) for s in sigs]
        if got[0] is None:
            pieces += 1
            continue
        seen += 1
        best = min(range(len(got)), key=lambda n: len(got[n][3]))              # one body of several names (/OPT:ICF): the name that fits
        target, reads, used, out = got[best]
        if a.list:
            print(f'{rva:X} -> {target:X} {sigs[best][2]} 우리 {sigs[best][0]}({"".join(sigs[best][1])}) 원작 읽음 {reads} 답 {sorted(map(str, used))}')
        for code, what in out:
            key = f'{rva:X} {code}'
            said.add(key)
            if key in known and not a.list:
                continue
            bad += key not in known
            print(f'{code} {rva:X} -> {target:X} {sites[rva]} {sigs[best][2]}: {what}' + (f' [{known[key]}]' if key in known else ''))
    called = written = 0
    for rva, sigs, where in our_places(ROOT):                                  # the hooks that are set later in a game stand only in the source
        if rva in lands or only and rva not in only:
            continue
        got = [compare(image, rva, image.ins(rva) is None, x) for x in sigs]
        if got[0] is None:
            continue
        written += 1
        best = min(range(len(got)), key=lambda n: len(got[n][3]))
        if a.list:
            print(f'{rva:X} -> {got[best][0]:X} {where} {sigs[best][2]} 우리 {sigs[best][0]}({"".join(sigs[best][1])}) 원작 읽음 {got[best][1]}')
        for code, what in got[best][3]:
            key = f'{rva:X} {code}'
            said.add(key)
            bad += key not in known
            if key not in known or a.list:
                print(f'{code} {where} {rva:X} -> {got[best][0]:X} {sigs[best][2]}: {what}' + (f' [{known[key]}]' if key in known else ''))
    if not only:
        called, more, others = check_calls(image, known, a.list)
        bad += more
        said |= others
    gone = [] if only else sorted(set(known) - said)
    for k in gone:
        print(f'{k}: 이제 없는 항목입니다. development/hook_shapes.json에서 지우세요')
    print(json.dumps({'status': 'hook_shapes_failed' if bad or gone else 'hook_shapes_passed', 'places': len(lands), 'compared': seen, 'pieces': pieces, 'unnamed': unnamed, 'written': written, 'calls': called, 'bad': bad, 'known': len(known)}))
    return 1 if bad or gone else 0


if __name__ == '__main__':
    sys.exit(main())
