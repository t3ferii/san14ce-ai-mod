#!/usr/bin/env python
"""The calls of the original whose target is only known while it runs, read from the machine code (user 2026-12-27 audit1226-32; docs/ORIGINAL_EVIDENCE.md 2-1).

  python -X utf8 tools/original_virtual.py --build      reads the whole code once (about a minute; the original does not change) -> build/development/virtual_calls.tsv
  python -X utf8 tools/original_virtual.py --check      the calls seen in real runs (San14Library/materials/cycle_functions.tsv) against the candidates
  python -X utf8 tools/original_virtual.py --selftest   the reader on small pieces of code

`call [rax+60h]` = place 12 of the table of an object. The place is what the instruction says. Which table is not in the instruction: the value is followed back
to where the object comes from (this, a member, a global, what a function returned), and the class of that comes from the tables the constructors write and the
inheritance in the RTTI. So a list of candidates is a narrowed list, never a proof; the lift tells which one it was. Used by tools/orig.py card."""
import argparse, array, bisect, collections, csv, functools, json, os, re, sqlite3, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAIN = os.path.join(os.path.dirname(ROOT), 'AI_TacticsMod')
LIB = os.path.join(os.path.dirname(ROOT), 'San14Library')
OUT = os.path.join(ROOT, 'build', 'development', 'virtual_calls.tsv')
THERE = os.path.join(MAIN, 'build', 'development', 'virtual_calls.tsv')         # a worktree reads the one of the main folder
VERSION = '1'
MOST = 60          # a longer list of candidates is only counted
REGS = {n: i for i, n in enumerate('rax rcx rdx rbx rsp rbp rsi rdi r8 r9 r10 r11 r12 r13 r14 r15'.split())}
VOLATILE = (0, 1, 2, 8, 9, 10, 11)
ARGS = (1, 2, 8, 9)


def image_path():
    for r in (ROOT, MAIN):
        p = os.path.join(r, 'build', 'ui_native_analysis', 'editor83_b25953386', 'game.exe.unpacked.exe')
        if os.path.exists(p):
            return p
    raise SystemExit('no unpacked original (build/ui_native_analysis/editor83_b25953386)')


class Exe:
    def __init__(self):
        self.d = open(image_path(), 'rb').read()
        e, = struct.unpack_from('<I', self.d, 0x3C)
        n, so = struct.unpack_from('<H', self.d, e + 6)[0], struct.unpack_from('<H', self.d, e + 20)[0]
        self.base, = struct.unpack_from('<Q', self.d, e + 48)
        self.parts = [(struct.unpack_from('<8sIIII', self.d, e + 24 + so + 40 * i)) for i in range(n)]
        self.unwind = struct.unpack_from('<II', self.d, e + 24 + 112 + 8 * 3)
        self.text = next((va, va + size) for name, size, va, _, _ in self.parts if name.startswith(b'.text'))

    def at(self, a):
        for _, size, va, rs, raw in self.parts:
            if va <= a < va + min(size, rs):
                return raw + a - va
        return None

    def pieces(self):
        """every function of .pdata without the later pieces of one"""
        o = self.at(self.unwind[0])
        for i in range(0, self.unwind[1], 12):
            a, end, info = struct.unpack_from('<III', self.d, o + i)
            u = self.at(info)
            if a and u is not None and not self.d[u] >> 3 & 4:
                yield a, end

    def u32(self, a):
        o = self.at(a)
        return struct.unpack_from('<I', self.d, o)[0] if o is not None else 0

    def q(self, a):
        o = self.at(a)
        return struct.unpack_from('<Q', self.d, o)[0] - self.base if o is not None else 0


def database():
    import ghidra_full
    r = ghidra_full.select_roots(None)
    p = (r[0] if isinstance(r, (list, tuple)) else r).path
    return sqlite3.connect('file:%s?mode=ro' % str(os.path.join(p, 'index.sqlite')).replace('\\', '/').replace('#', '%23'), uri=True)


# ---------------------------------------------------------------- the tables and who inherits them
PURE = bytes.fromhex('40534883ec2033d233c0f0480fb115')                         # _purecall, 101C1B8


def unnamed(exe, db, named):
    """The tables of functions without RTTI: runs of code addresses in the data, cut where the code takes an address."""
    taken = {vt + 8 * i for vt, s in named.items() for i in range(len(s))}
    heads = {a for a, in db.execute('select distinct to_rva from datarefs')}
    out = {}
    for name, size, va, rs, raw in exe.parts:
        if name.rstrip(b'\0') not in (b'.rdata', b'.data', b'_RDATA'):
            continue
        a = array.array('Q')
        a.frombytes(exe.d[raw:raw + (min(size, rs) & ~7)])
        now = None
        for i, q in enumerate(a):
            at, f = va + 8 * i, q - exe.base
            if not exe.text[0] <= f < exe.text[1] or at in taken:
                now = None
                continue
            if now is None or at in heads:
                now = out[at] = []
            now.append(f)
    return {at: s for at, s in out.items() if at in heads}


class Tables:
    """vtable -> class, offset in the object, places; and for a table every table an object seen through it may have"""
    def __init__(self, exe, db):
        self.name, self.slots, self.offset, self.bases, self.holds = {}, {}, {}, {}, collections.defaultdict(list)
        self.kind, below = {}, collections.defaultdict(list)
        for vt, col, name, mangled in db.execute('select vtable,col,class,mangled from rtti_vtable'):
            self.name[vt], self.kind[vt], self.offset[vt] = name, mangled, exe.u32(col + 4)
            chd = exe.u32(col + 16)
            for i in range(min(exe.u32(chd + 8), 200)):                       # BaseClassDescriptor: whose, mdisp
                bcd = exe.u32(exe.u32(chd + 12) + 4 * i)
                o = exe.at(exe.u32(bcd) + 16)
                if o is not None:
                    below[exe.d[o:exe.d.index(b'\0', o)].decode('latin1'), exe.u32(bcd + 8)].append(vt)
        for vt, slot, f in db.execute('select vtable,slot,func_rva from ui_vtable_slots order by vtable,slot'):
            self.slots.setdefault(vt, []).append(f)
            self.holds[f].append((vt, slot))
        self.kept = lambda a: any(va <= a < va + size and name.startswith(b'.data') for name, size, va, _, _ in exe.parts)
        self.below, self.more = below, collections.defaultdict(set)
        for vt, s in unnamed(exe, db, self.slots).items():
            self.name[vt], self.kind[vt], self.offset[vt], self.slots[vt] = '', ('', vt), 0, s
            for i, f in enumerate(s):
                self.holds[f].append((vt, i))
        self.pure = {f for f in self.holds if exe.at(f) and exe.d[exe.at(f):exe.at(f) + len(PURE)] == PURE}

    def inherit(self, base, derived):
        """a class without RTTI: its constructor calls the one of its base on the same object"""
        if base != derived and not (self.name[base] and self.name[derived]) and len(self.slots[base]) <= len(self.slots[derived]):
            self.more[base].add(derived)

    @functools.lru_cache(None)
    def family(self, vt):
        """The table itself and those of the classes derived from its class, at the place that class has in them."""
        out, todo = {vt}, [vt]
        while todo and vt in self.more:
            new = self.more.get(todo.pop(), set()) - out
            out |= new
            todo += new
        for t in self.below.get((self.kind[vt], 0 if not self.offset[vt] else -1), ()):
            if not self.offset[t]:
                out.add(t)
        if self.offset[vt]:                                                    # a second table: the same offset in the derived class
            for (k, disp), v in self.below.items():
                if k == self.kind[vt]:
                    out.update(t for t in v if self.offset[t] == disp + self.offset[vt])
        else:
            for (k, disp), v in self.deeper().get(self.kind[vt], ()):
                out.update(t for t in v if self.offset[t] == disp)
        return frozenset(out)

    @functools.lru_cache(None)
    def deeper(self):
        out = collections.defaultdict(list)
        for (k, disp), v in self.below.items():
            if disp:
                out[k].append(((k, disp), v))
        return out

    def targets(self, tables, slot):
        out = set()
        for vt in tables:
            for t in self.family(vt):
                s = self.slots.get(t, ())
                if slot < len(s):
                    out.add(s[slot])
        return out - self.pure

    @functools.lru_cache(None)
    def anywhere(self, slot):
        return frozenset(s[slot] for s in self.slots.values() if slot < len(s)) - self.pure


# ---------------------------------------------------------------- one function
# A value: ('a', n) argument n · ('k', n) a constant or an address of the image · ('sp', n) an address of the stack · ('+', v, n) v + n · ('m', v, n) the qword at v + n
# · ('r', f) what f returned · ('rv', site) what a call through a table returned · ('v', f) the table that f, called on a place of the stack, wrote there · ('u', values) one of them · ('x', v, n) an element of the list at v + n
# · ('o', f, n) what f wrote at the place its argument n names · None unknown
def deep(v):
    n = 0
    while isinstance(v, tuple) and v[0] in 'm+x':
        v, n = v[1], n + 1
    return n


def plus(v, n):
    if v is None or not n:
        return v
    if v[0] in ('k', 'sp'):
        return v[0], v[1] + n
    if v[0] == '+':
        return ('+', v[1], v[2] + n) if v[2] + n else v[1]
    return '+', v, n


def either(v, w):
    """two ways meet: the same, that or nothing, one of up to four"""
    if v == w:
        return v
    if v is None or w is None:
        return None
    if v == ('k', 0) or w == ('k', 0):                                         # none, or that object
        return w if v == ('k', 0) else v
    if v[0] in ('sp', 'k') or w[0] in ('sp', 'k') or split(v)[0] == split(w)[0]:  # a counter, not another object
        return None
    all_ = frozenset(x for y in (v, w) for x in (y[1] if y[0] == 'u' else (y,)))
    return ('u', all_) if len(all_) <= 4 else None


def split(v):
    return (v[1], v[2]) if v and v[0] == '+' else (v, 0)


class Reader:
    def __init__(self, exe, tables):
        import capstone
        self.exe, self.tables = exe, tables                                    # tables: the addresses that are a table
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.cs.detail = True

    def op(self, i):
        """An instruction as a short tuple: what it does to the values."""
        m, o = i.mnemonic, i.operands
        g = lambda x: REGS.get(i.reg_name(x), None)
        def mem(x):
            r = x.mem
            if r.segment:
                return None, 0, True
            if i.reg_name(r.base) == 'rip' if r.base else False:
                return 'rip', i.address + i.size + r.disp, bool(r.index)
            return g(r.base) if r.base else None, r.disp, bool(r.index)
        big = lambda x: x.type == 1 and i.reg_name(x.reg) in REGS
        whole = lambda x: full(i.reg_name(x.reg))
        if m == 'call' or m == 'jmp':
            x = o[0]
            if x.type == 2:
                return m, x.imm
            return (m + 'r', g(x.reg)) if x.type == 1 else (m + 'm', *mem(x))
        if m[0] == 'j':
            return 'jcc', o[0].imm
        if m in ('ret', 'int3', 'ud2', 'retf'):
            return ('ret',)
        if m in ('mov', 'movabs') and len(o) == 2:
            a, b = o
            if big(a):
                if big(b):
                    return 'mov', g(a.reg), g(b.reg)
                if b.type == 3:
                    return ('load', g(a.reg), *mem(b))
                return 'const', g(a.reg), b.imm
            if a.type == 3:
                if b.type == 1 and i.reg_name(b.reg) in REGS:
                    return ('store', g(b.reg), *mem(a))
                if b.type == 2 and a.size == 8:
                    return ('zero', b.imm, *mem(a))
                return ('spoil', a.size, *mem(a))
            if a.type == 1 and b.type == 2:
                return 'const', whole(a), b.imm & 0xFFFFFFFF
        if m == 'lea' and big(o[0]):
            return ('lea', g(o[0].reg), *mem(o[1]))
        if m in ('xor', 'sub') and o[0].type == 1 and o[1].type == 1 and o[0].reg == o[1].reg:
            return 'const', whole(o[0]), 0
        if m in ('add', 'sub', 'inc', 'dec') and big(o[0]) and (len(o) < 2 or o[1].type == 2):
            n = o[1].imm if len(o) > 1 else 1
            return 'plus', g(o[0].reg), n if m in ('add', 'inc') else -n
        if m == 'and' and o[0].type == 1 and i.reg_name(o[0].reg) == 'rsp':
            return ('nop',)
        if m == 'push':
            return 'push', g(o[0].reg) if big(o[0]) else None
        if m == 'pop':
            return 'pop', g(o[0].reg)
        if m.startswith('cmov') and big(o[0]):
            return 'either', g(o[0].reg), g(o[1].reg) if big(o[1]) else None
        if m in ('cmp', 'test', 'nop') or m.startswith(('ucomis', 'comis', 'vucomis', 'vcomis', 'prefetch')):
            return ('nop',)
        lost = {full(i.reg_name(x.reg)) for x in o[:2 if m.startswith('xchg') else 1] if x.type == 1}
        lost |= {full(i.reg_name(r)) for r in i.regs_write}
        lost = tuple(r for r in lost if r is not None and r != 4)
        if o and o[0].type == 3 and m not in ('mul', 'imul', 'div', 'idiv'):
            return ('spoil', o[0].size, *mem(o[0]), lost)
        return ('lose', lost) if lost else ('nop',)

    def read(self, start, end, jumps, seeds=()):
        """[(site, kind, value called, value of rcx)], stores of tables and of values, what it returns"""
        exe, tables = self.exe, self.tables
        code, blocks, heads, todo = {}, {}, {start}, [start]
        off = exe.at(start)
        if off is None:
            return None
        body = exe.d[off:off + end - start]
        todo += [s for s in seeds]
        seen = set()
        while todo:                                                            # the instructions that are reached
            a = todo.pop()
            while start <= a < end and a not in code:
                i = next(self.cs.disasm(body[a - start:a - start + 16], a, 1), None)
                if i is None:
                    break
                t = self.op(i)
                code[a] = (a + i.size, t)
                n = a + i.size
                if t[0] in ('jmp', 'jcc') and start <= t[1] < end:
                    heads.add(t[1])
                    todo.append(t[1])
                if t[0] in ('jmpr', 'jmpm'):
                    for x in jumps.get(a, ()):
                        if start <= x < end:
                            heads.add(x)
                            todo.append(x)
                if t[0] == 'jcc':
                    heads.add(n)
                if t[0] in ('jmp', 'jmpr', 'jmpm', 'ret'):
                    break
                a = n
        first = {r: None for r in range(16)}
        state = {4: ('sp', 0), 'e': 1 << 40}
        for n, r in enumerate(ARGS):
            state[r] = ('a', n)
        into = {start: state}
        for s in seeds:
            if s not in heads and s in code:
                heads.add(s)
        work, out, puts, back, passes = [start], {}, {}, {}, collections.Counter()
        left = [s for s in seeds]
        while work or left:
            if not work:                                                       # a place nothing known leads to (a jump whose table was not found): from nothing
                s = left.pop()
                if s in into or s not in code:
                    continue
                into[s] = {'e': 0}
                work = [s]
            h = work.pop()
            passes[h] += 1
            if passes[h] > 60:
                continue
            st = dict(into[h])
            a = h
            while a in code:
                n, t = code[a]
                k = t[0]
                go = self.step(a, t, st, out, puts)
                if k == 'ret':
                    back[a] = st.get(0)
                    break
                if k in ('jmp', 'jcc'):
                    if start <= t[1] < end:
                        self.join(into, work, t[1], st)
                    elif k == 'jmp':
                        out[a] = ('tail', ('k', t[1]), tuple(st.get(r) for r in ARGS))
                        back[a] = ('r', t[1])
                    if k == 'jmp':
                        break
                if k in ('jmpr', 'jmpm'):
                    for x in jumps.get(a, ()):
                        if start <= x < end:
                            self.join(into, work, x, st)
                    if k == 'jmpm' or go:
                        back[a] = None
                    break
                a = n
                if a in heads:
                    self.join(into, work, a, st)
                    break
        r = ('k', 0)
        for v in back.values():
            r = either(r, v)
        return out, puts, r if r != ('k', 0) else None

    @staticmethod
    def join(into, work, a, st):
        was = into.get(a)
        if was is None:
            into[a] = dict(st)
            work.append(a)
            return
        new = {}
        for k, v in was.items():
            if k == 'e':
                new[k] = min(v, st.get(k, 0))
                continue
            w = st.get(k)
            v = v if v == w else None if isinstance(k, tuple) and k[0] != 's' else either(v, w)
            if v is not None:
                new[k] = v
        if new != was:
            into[a] = new
            if a not in work:
                work.append(a)

    def address(self, st, base, disp, index):
        if index:
            v = st.get(base) if isinstance(base, int) else None
            return ('x', v, disp) if v and v[0] not in ('sp', 'k', 'x') and deep(v) < 5 else None
        if base == 'rip':
            return 'k', disp
        return plus(st.get(base), disp) if base is not None else None

    def fetch(self, st, p):
        if p is None:
            return None
        if p[0] == 'sp':
            v = st.get(('s', p[1]))
            if v is None and p[1] >= 0x28 and ('w', p[1]) not in st:
                return 'a', (p[1] - 0x28) // 8 + 4
            return v
        b, d = split(p)
        v = st.get(('h', b, d))
        if v is not None:
            return v
        return ('m', b, d) if deep(b) < 6 else None

    def put(self, a, st, p, v, puts):
        if p is None:
            return
        if p[0] == 'sp':
            st[('w', p[1])] = ('k', 1)
            if v is None:
                st.pop(('s', p[1]), None)
            else:
                st[('s', p[1])] = v
            return
        b, d = split(p)
        if v and v[0] == 'k' and v[1] in self.tables:
            st[('h', b, d)] = v
            puts[a] = (b, d, v)
        else:
            st.pop(('h', b, d), None)
            if v is not None and v[0] != 'sp' and v != ('k', 0) and (b[0] == 'k' or b[0] == 'a'):
                puts[a] = (b, d, v)
            else:
                puts.pop(a, None)

    def call(self, a, st, kind, target, out):
        given = tuple(st.get(r) for r in ARGS)
        out[a] = (kind, target, given)
        here, e = st.get(4), st.get('e', 0)
        for v in given:
            if v and v[0] == 'sp':
                e = min(e, v[1])
        st['e'] = e
        low = here[1] if here else None
        for k in [k for k, v in st.items() if isinstance(k, tuple) and k[0] == 's' and (k[1] >= e and not (v[0] == 'k' and v[1] in self.tables) or low is not None and low <= k[1] < low + 32)]:
            del st[k]
        for n, v in enumerate(given) if kind == 'call' else ():
            if n and v and v[0] == 'sp' and ('s', v[1]) not in st:
                st[('s', v[1])] = ('o', target[1], n)
        if given[0] and given[0][0] == 'sp' and kind == 'call' and not (st.get(('s', given[0][1])) or ('',))[0] == 'k':
            st[('s', given[0][1])] = ('v', target[1])
        for r in VOLATILE:
            st.pop(r, None)
        st[0] = ('r', target[1]) if kind == 'call' else ('rv', a)

    def step(self, a, t, st, out, puts):
        k = t[0]
        if k == 'mov':
            v = st.get(t[2])
        elif k == 'load':
            v = self.fetch(st, self.address(st, *t[2:]))
        elif k == 'const':
            v = ('k', 0) if t[2] == 0 else None
        elif k == 'lea':
            v = self.address(st, *t[2:])
        elif k == 'plus':
            v = plus(st.get(t[1]), t[2])
        elif k == 'either':
            v = either(st.get(t[1]), st.get(t[2]) if t[2] is not None else None)
        elif k == 'store':
            return self.put(a, st, self.address(st, *t[2:]), st.get(t[1]), puts)
        elif k == 'zero':
            return self.put(a, st, self.address(st, *t[2:]), ('k', 0) if t[1] == 0 else None, puts)
        elif k == 'spoil':
            p = self.address(st, *t[2:5])
            if p and p[0] == 'sp':
                for x in range(p[1] & ~7, p[1] + max(t[1], 1), 8):
                    st.pop(('s', x), None)
                    st[('w', x)] = ('k', 1)
            elif p:
                b, d = split(p)
                for x in range(d & ~7, d + max(t[1], 1), 8):
                    st.pop(('h', b, x), None)
            for r in t[5] if len(t) > 5 else ():
                st.pop(r, None)
            return
        elif k == 'push':
            p = plus(st.get(4), -8)
            if p is None:
                return
            st[4] = p
            return self.put(a, st, p, st.get(t[1]) if t[1] is not None else None, puts)
        elif k == 'pop':
            v, p = self.fetch(st, st.get(4)), plus(st.get(4), 8)
            st[4] = p
        elif k == 'lose':
            for r in t[1]:
                st.pop(r, None)
            return
        elif k == 'call':
            return self.call(a, st, 'call', ('k', t[1]), out)
        elif k in ('callr', 'callm', 'jmpr', 'jmpm'):
            if k[-1] == 'r':
                v = st.get(t[1]) if t[1] is not None else None
            elif t[3]:                                                         # call [base + reg*8 + table]
                b = st.get(t[1]) if t[1] not in (None, 'rip') else None
                v = ('t', b[1] + t[2]) if b and b[0] == 'k' else None
            else:
                v = self.fetch(st, self.address(st, *t[1:])) or ('?', t[2])      # the object is not known, the place is
            if k[0] == 'c':
                return self.call(a, st, 'through', v, out) if v is None or v[0] != 'k' else self.call(a, st, 'call', v, out)
            if k == 'jmpm' or v and v[0] == 'm':
                out[a] = ('through', v, tuple(st.get(r) for r in ARGS))
                return True
            return
        else:
            return
        if t[1] is None:
            return
        if v is None:
            st.pop(t[1], None)
        else:
            st[t[1]] = v


@functools.lru_cache(None)
def full(name):
    """register name -> the number of the whole register"""
    if name in REGS:
        return REGS[name]
    m = re.fullmatch(r'(r\d+)[dwb]', name)
    if m:
        return REGS[m[1]]
    m = re.fullmatch(r'e?(ax|bx|cx|dx|si|di|bp|sp)|(?:([abcd])[lh])|(?:(si|di|bp|sp)l)', name)
    return REGS['r' + (m[1] or m[3] or m[2] + 'x')] if m else None


# ---------------------------------------------------------------- the whole code
def read_all(args):
    part, of = args
    import capstone
    exe, db = Exe(), database()
    tables = set(Tables(exe, db).slots)
    jumps, places = collections.defaultdict(list), collections.defaultdict(list)
    for site, to in db.execute("select callsite_rva,callee_rva from calls where kind='jump' and callee_rva is not null"):
        jumps[site].append(to)
    for f, site in db.execute("select caller_func_rva,callsite_rva from calls where kind='indirect'"):
        places[f].append(site)
    rd, out = Reader(exe, tables), {}
    known = db.execute('select rva,end from functions order by rva').fetchall()
    starts = [f for f, _ in known]
    for f, end in exe.pieces():                                                # the ones the decompiler did not make a function of
        i = bisect.bisect_right(starts, f) - 1
        if i < 0 or f > known[i][1]:
            known.append((f, end - 1))
    for f, end in known[part::of]:
        if exe.text[0] <= f < exe.text[1]:
            r = rd.read(f, end + 1, jumps, places.get(f, ()))
            if r and (r[0] or r[1] or r[2]):
                out[f] = r
    return out


class Types:
    """Which tables an object may have, from the constructors, the globals, the members, the arguments and the inheritance."""
    def __init__(self, tables, code):
        self.t, self.code = tables, code
        self.written = collections.defaultdict(list)                           # (function, argument) -> what it writes there
        self.write = {}                                                        # function -> {offset in this: tables it writes there}
        self.global_object, self.global_pointer = collections.defaultdict(set), collections.defaultdict(list)
        self.member_object, self.member_pointer = collections.defaultdict(set), collections.defaultdict(list)
        self.calls_of = collections.defaultdict(list)
        for f, (out, puts, back) in code.items():
            for b, d, v in puts.values():
                if b[0] == 'a' and not d and v[0] != 'k':
                    self.written[f, b[1]].append((f, v))
                if v[0] == 'k' and v[1] in tables.name:
                    if b == ('a', 0):
                        self.write.setdefault(f, {}).setdefault(d, set()).add(v[1])
                    elif b[0] == 'k':
                        self.global_object[b[1] + d].add(v[1])
            for site, (kind, target, given) in out.items():
                if kind != 'through':
                    self.calls_of[target[1]].append((f, given))
        for f, (out, _, _) in code.items():
            own = self.write.get(f, {}).get(0)
            for kind, target, given in out.values() if own else ():
                if kind != 'through' and given[0] == ('a', 0):
                    for base in self.write.get(target[1], {}).get(0, set()) - own:
                        for t in own:
                            tables.inherit(base, t)
        self.write = {f: {d: self.lowest(v) for d, v in w.items()} for f, w in self.write.items()}
        self.this, self.args = {}, {}
        for f in code:
            held = [vt for vt, _ in tables.holds.get(f, ())]
            if held:
                self.this[f] = frozenset(self.highest(held)), False
            elif 0 in self.write.get(f, {}):
                self.this[f] = frozenset(self.write[f][0]), False
        for _ in range(4):
            self.round()

    def lowest(self, v):                                                       # the most derived: a constructor writes the table of its base first, a destructor last
        out = {t for t in v if not any(u != t and u in self.t.family(t) for u in v)}
        return out or set(v)

    def highest(self, v):
        v = set(v)
        out = {t for t in v if not any(u != t and t in self.t.family(u) for u in v)} if len(v) < 400 else v
        return out or v

    def round(self):
        self.memo = {}
        self.member_object.clear(), self.member_pointer.clear(), self.global_pointer.clear()
        for f, (out, puts, back) in self.code.items():
            this = self.this.get(f)
            for b, d, v in puts.values():
                if v[0] == 'k' and v[1] in self.t.name:
                    if b == ('a', 0) and d and this:
                        for t in this[0]:
                            self.member_object[t, d].add(v[1])
                    continue
                if b[0] == 'k':
                    self.global_pointer[b[1] + d].append((f, v))
                elif this and b == ('a', 0):
                    for t in this[0]:
                        self.member_pointer[t, d].append((f, v))
            for site, (kind, target, given) in out.items():
                w = self.write.get(target[1], {}).get(0) if kind != 'through' else None
                g = given[0]
                if w and g:
                    if g[0] == '+' and g[1] == ('a', 0) and this:
                        for t in this[0]:
                            self.member_object[t, g[2]] |= w
                    elif g[0] == 'k':
                        self.global_object[g[1]] |= w
        args = {}
        for f, rows in self.calls_of.items():
            if f not in self.code:
                continue
            for n in range(4):
                got, unknown = set(), bool(self.t.holds.get(f)) or f not in self.code
                for g, given in rows:
                    r = self.of(g, given[n], 0)
                    got |= r[0]
                    unknown |= r[1] or not r[0] and given[n] != ('k', 0)
                if got and len(got) <= 40:
                    args[f, n] = frozenset(self.highest(got)), unknown
        self.args = args
        for f in self.code:
            if f not in self.this or self.this[f][1]:
                if (f, 0) in args:
                    self.this[f] = args[f, 0]
        self.memo = {}

    NONE = frozenset(), True

    def of(self, f, v, depth=0):
        """(tables, more may be missing) of the object at the address v in f"""
        if v is None or depth > 6:
            return self.NONE
        key = f if self.local(v) else 0, v
        if key in self.memo:
            return self.memo[key]
        self.memo[key] = self.NONE
        r = self.memo[key] = self.look(f, v, depth + 1)
        return r

    def local(self, v):
        while v[0] in 'm+x':
            v = v[1]
        return v[0] in ('a', 'rv', '?') or v[0] == 'u' and any(self.local(x) for x in v[1])

    def many(self, rows, depth):
        got, unknown = set(), False
        for f, v in rows:
            r = self.of(f, v, depth)
            got |= r[0]
            unknown |= r[1]
        return (frozenset(self.highest(got)), unknown) if got and len(got) <= 40 else self.NONE

    def above(self, t):
        """the tables of the classes t is derived from, at its beginning"""
        if not hasattr(self, 'up'):
            self.up = collections.defaultdict(set)
            for u in self.t.name:
                for d in self.t.family(u):
                    self.up[d].add(u)
        return self.up[t] | {t}

    def look(self, f, v, depth):
        k = v[0]
        if k == 'a':
            return self.this.get(f, self.NONE) if v[1] == 0 else self.args.get((f, v[1]), self.NONE)
        if k == 'k':
            g = self.global_object.get(v[1])
            return (frozenset(self.lowest(g)), False) if g else self.NONE
        if k == 'u':
            return self.many([(f, x) for x in v[1]], depth)
        if k == 'r':
            c = self.code.get(v[1])
            if not c:
                return self.NONE
            if c[2] == ('a', 0) and 0 in self.write.get(v[1], {}):
                return frozenset(self.write[v[1]][0]), False
            return self.of(v[1], c[2], depth) if c[2] else self.NONE
        if k == 'o':
            return self.many(self.written.get((v[1], v[2]), ()), depth)
        if k == 'rv':
            c = self.code[f][0].get(v[1])
            if not c or c[0] != 'through' or c[1] is None:
                return self.NONE
            tables, slot, _, _ = self.place(f, c[1], depth)
            to = self.t.targets(tables, slot) if tables and slot is not None else ()
            return self.many([(g, self.code[g][2]) for g in to if g in self.code], depth) if 0 < len(to) <= 12 else self.NONE
        if k == '+':
            base = self.of(f, v[1], depth)
            got = set()
            for t in base[0]:
                for u in self.above(t):
                    got |= self.member_object.get((u, v[2]), set())
            return (frozenset(self.lowest(got)), base[1]) if got else self.NONE
        if k == 'm':
            if v[1][0] == 'k':
                return self.many(self.global_pointer.get(v[1][1] + v[2], ()), depth)
            base = self.of(f, v[1], depth)
            rows = [r for t in base[0] for u in self.above(t) for r in self.member_pointer.get((u, v[2]), ())]
            r = self.many(rows, depth)
            return r[0], r[1] or base[1]
        return self.NONE

    def place(self, f, c, depth=0):
        """what is called -> (tables, place, the words for it, more may be missing); a place of None = no table of a class"""
        k = c[0]
        if k == '?':
            return frozenset(), c[1] // 8 if c[1] % 8 == 0 and 0 <= c[1] < 4096 else None, '?', True
        if k == 'a':
            return frozenset(), None, words(c), True
        if k != 'm':
            return frozenset(), None, words(c), True
        x, d = c[1], c[2]
        if x[0] == 'k':                                                        # the qword at a fixed place: a place of a table, or a pointer to a function
            i = self.inside(x[1] + d)
            if i and not self.t.name[i[0]] and self.t.kept(x[1] + d):             # a variable that holds a function: what it holds at the start
                return frozenset([i[0]]), i[1], f'변수 {x[1] + d:X}', True
            return (frozenset([i[0]]), i[1], 'table', False) if i else (frozenset(), None, words(c), True)
        if d % 8 or not 0 <= d < 4096:
            return frozenset(), None, words(c), True
        if x[0] == 'v':
            w = self.write.get(x[1], {}).get(0)
            return (frozenset(w), d // 8, 'stack', False) if w else (frozenset(), d // 8, 'stack', True)
        if x[0] == 'm':
            o = plus(x[1], x[2])
            r = self.of(f, o, depth)
            return r[0], d // 8, words(o), r[1]
        return frozenset(), None, words(c), True

    def inside(self, a):
        if not hasattr(self, 'order'):
            self.order = sorted(self.t.slots)
        i = bisect.bisect_right(self.order, a) - 1
        if i >= 0 and (a - self.order[i]) % 8 == 0 and (a - self.order[i]) // 8 < len(self.t.slots[self.order[i]]):
            return self.order[i], (a - self.order[i]) // 8
        return None


def words(v):
    """A value for a reader: this+1A8, [27D4140], 2C5FA0()"""
    if v is None:
        return '?'
    k = v[0]
    if k == 'a':
        return 'this' if v[1] == 0 else f'arg{v[1] + 1}'
    if k == 'k':
        return f'{v[1]:X}'
    if k == 'r':
        return f'{v[1]:X}()'
    if k == 'o':
        return f'{v[1]:X}(인수{v[2] + 1}에 적음)'
    if k == 'x':
        return '[' + words(v[1]) + (f'+{v[2]:X}' if v[2] > 0 else '') + ' + 번호]'
    if k == 'rv':
        return f'{v[1]:X}:()'
    if k == '+':
        return words(v[1]) + (f'+{v[2]:X}' if v[2] >= 0 else f'-{-v[2]:X}')
    if k == 'm':
        return '[' + words(v[1]) + (f'+{v[2]:X}' if v[2] > 0 else f'-{-v[2]:X}' if v[2] < 0 else '') + ']'
    if k == 'u':
        return '(' + ' | '.join(sorted(words(x) for x in v[1])) + ')'
    if k == 't':
        return f'table {v[1]:X}'
    return 'stack' if k in ('sp', 'v') else '?'


def build(jobs):
    import multiprocessing, time
    t0 = time.time()
    with multiprocessing.Pool(jobs) as pool:
        code = {}
        for r in pool.imap_unordered(read_all, [(i, jobs * 4) for i in range(jobs * 4)]):
            code.update(r)
    t1 = time.time()
    count = write(code)
    print(json.dumps({'status': 'virtual_calls_built', 'functions': len(code), **count, 'seconds': [round(t1 - t0), round(time.time() - t1)]}, ensure_ascii=False))


def write(code):
    tables = Tables(Exe(), database())
    types = Types(tables, code)
    rows, count = [], collections.Counter()
    for f in sorted(code):
        for site, (kind, c, _) in sorted(code[f][0].items()):
            if kind != 'through':
                continue
            if c is None:
                rows.append((f, site, '', '?', '', ''))
                count['nothing known'] += 1
                continue
            if c[0] == 'm' and c[1][0] == 'k' and c[1][1] + c[2] in IMPORTS():
                continue
            if c[0] == 't' and c[1] in tables.slots:                           # one of a list, by a number
                to = sorted(set(tables.slots[c[1]]))
                count['one of a list'] += 1
                rows.append((f, site, '', words(c), '', ','.join(f'{x:X}' for x in to) if len(to) <= MOST else f'#{len(to)}'))
                continue
            tb, slot, w, more = types.place(f, c)
            to = tables.targets(tb, slot) if tb and slot is not None else None
            if slot is None:
                count['a pointer to a function'] += 1
                rows.append((f, site, '', w, '', ''))
            elif not to:
                count['the place only'] += 1
                rows.append((f, site, slot, w, '', ''))
            else:
                count['candidates' + (' (more may be missing)' if more else '')] += 1
                rows.append((f, site, slot, w, ','.join(f'{t:X}' for t in sorted(tb)[:8]) + (',..' if len(tb) > 8 else ''),
                             ('~' if more else '') + (','.join(f'{x:X}' for x in sorted(to)) if len(to) <= MOST else f'#{len(to)}')))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT + '.new', 'w', encoding='utf-8', newline='\n') as g:
        g.write(f'# {VERSION}\nfunction\tsite\tplace\tobject\ttables\tcandidates\n')
        g.writelines('\t'.join(f'{x:X}' if i < 2 else str(x) for i, x in enumerate(r)) + '\n' for r in rows)
    os.replace(OUT + '.new', OUT)
    return {'calls': len(rows), **count}


@functools.lru_cache(None)
def IMPORTS():
    return {r[0] for r in database().execute('select iat_rva from imports')}


def text_line(path):
    with open(path, encoding='utf-8') as f:
        return f.readline().strip()


@functools.lru_cache(None)
def load():
    """function -> [(site, place or None, object, tables, candidates or None, how many, more may be missing)]"""
    path = next((p for p in (OUT, THERE) if os.path.exists(p) and text_line(p) == f'# {VERSION}'), None)
    if not path:
        return None
    out = collections.defaultdict(list)
    with open(path, encoding='utf-8') as f:
        next(f), next(f)
        for l in f:
            fn, site, slot, obj, tables, cand = l.rstrip('\n').split('\t')
            more, cand = cand.startswith('~'), cand.lstrip('~')
            some = [int(x, 16) for x in cand.split(',')] if cand and cand[0] != '#' else None
            out[int(fn, 16)].append((int(site, 16), int(slot) if slot else None, obj, tables, some, len(some) if some else int(cand[1:]) if cand else 0, more))
    return out


@functools.lru_cache(None)
def world():
    return Tables(Exe(), database())


@functools.lru_cache(None)
def through():
    """function -> [(calling function, site, how many candidates)], only the calls whose class is known"""
    out = collections.defaultdict(list)
    for f, rows in (load() or {}).items():
        for site, _, _, _, some, n, _ in rows:
            for x in some or ():
                out[x].append((f, site, n))
    return out


def label(t, vt):
    n = t.name.get(vt) or ''
    if not n:
        return f'이름 없는 표 {vt:X}'
    if n.startswith('?$_Func_impl'):
        return 'std::function 람다'
    m = re.match(r'\?\$(\w+)@(?:PEA|PEB)?[VUW]?4?(\w*)', n)                      # ?$ptr_list@PEAVCArmyUnitData@@@tlib@@
    return f'{m[1]}<{m[2]}>' if m else n


def owner(t, f):
    """the class a function belongs to: the highest whose table holds it; one that many classes share belongs to none"""
    held = {vt for vt, _ in t.holds.get(f, ())}
    if not held or len(held) >= 1000:
        return '여러 클래스가 함께 씀' if held else ''
    names = {label(t, vt) for vt in held if t.name[vt] and not any(u != vt and vt in t.family(u) for u in held)}
    return names.pop() if len(names) == 1 else '여러 클래스가 함께 씀' if names else ''


def sheet(a, name):
    """The lines of tools/orig.py card. name(x): the word for a function, '' without one."""
    def called(x):
        n = name(x)[:26] or owner(world(), x)
        return f'{x:X}' + (f'({n})' if n else '')

    if load() is None:
        return ['가상 함수와 실행 중 주소: 색인이 없음. python -X utf8 tools/original_virtual.py --build (한 번, 약 2분)']
    t, out, seen = world(), [], seen_calls()
    held = t.holds.get(a, ())
    if held:
        slots = collections.defaultdict(list)
        for vt, slot in held:
            slots[slot].append(vt)
        out.append(f'가상 함수표: 표 {len(held)}개에 들어 있음')
        for slot, v in sorted(slots.items())[:4]:
            top = sorted((vt for vt in v if not any(u != vt and vt in t.family(u) for u in v)), key=lambda vt: (not t.name[vt], label(t, vt))) if len(v) < 1000 else v
            out.append(f"  칸 {slot}(+0x{slot * 8:X}): " + ', '.join(f'{label(t, vt)}' + (f' {vt:X}' if t.name[vt] else '') + (f' (객체 안 +0x{t.offset[vt]:X})' if t.offset[vt] else '') for vt in top[:5]) +
                       (f' ..{len(top)}개' if len(top) > 5 else '') + (f' · 물려받은 클래스 {len(v) - len(top)}개' if len(v) > len(top) else ''))
            if len(v) < 1000:
                others = sorted(set().union(*({t.slots[u][slot] for u in t.family(vt) if slot < len(t.slots[u])} for vt in top)) - {a} - t.pure)
                if others:
                    out.append('    같은 칸을 다르게 채운 함수: ' + ', '.join(called(x) for x in others[:5]) + (f' ..{len(others)}개' if len(others) > 5 else ''))
        if len(slots) > 4:
            out.append(f'  .. 칸 {len(slots)}가지')
        ran = {f: n for f, n in seen.get(a, {}).items() if any(r[1] in slots or r[1] is None for r in load().get(f, ()))}
        if ran:
            out.append('  돌려서 본 부르는 곳: ' + ', '.join(f'{called(f)} {n}번' for f, n in sorted(ran.items(), key=lambda x: -x[1])[:6]))
        by = sorted(through().get(a, ()), key=lambda r: (r[2], r[1]))
        blind = sum(1 for rows in load().values() for r in rows if r[1] in slots and not r[5])
        out.append(f'  이 함수가 후보인 부름: {len(by)}곳' + (': ' + ', '.join(f'{f:X}@{s:X}(후보 {n}개)' for f, s, n in by[:6]) if by else '') + (' ..' if len(by) > 6 else '') +
                   f' · 칸은 같고 클래스를 모르는 부름 {blind}곳')
    rows = load().get(a, ())
    if rows:
        out.append(f'실행 중에 정해지는 부름: {len(rows)}곳 (칸은 기계어 그대로, 대상은 후보)')
        group = collections.OrderedDict()
        for site, slot, obj, tables, some, n, more in rows:
            group.setdefault((slot, obj, tables, tuple(some or ()), n, more), []).append(site)
        for (slot, obj, tables, some, n, more), sites in list(group.items())[:14]:
            where = f'{sites[0]:X}' + (f' 외 {len(sites) - 1}곳' if len(sites) > 1 else '')
            kind = ', '.join(label(t, int(x, 16)) for x in tables.split(',')[:3] if x and x != '..')
            what = '모르는 객체' if obj == '?' else '정해진 표' if obj == 'table' else obj
            if obj.startswith('변수 '):
                line, more = f'  {where}: 함수를 담은 {obj}, 처음 값', True
            elif slot is None:
                line = f"  {where}: {'목록 ' + obj[6:] + '에서 번호로 고름' if obj.startswith('table ') else '함수 주소를 바로 부름 · ' + what}"
            else:
                line = f'  {where}: 칸 {slot}(+0x{slot * 8:X}) · {what}' + (f' = {kind}' if kind else '')
            if some:
                line += ' → ' + ', '.join(called(x) for x in some[:5]) + (f' ..{n}개' if n > 5 else '') + (' (더 있을 수 있음)' if more else '')
            elif n:
                line += f' → 후보 {n}개'
            elif slot is not None:
                line += f' → 클래스를 모름, 이 칸을 채운 함수 {len(t.anywhere(slot))}개'
            out.append(line)
        if len(group) > 14:
            out.append(f'  .. {len(group)}가지')
        ran = sorted(((n[a], g) for g, n in seen.items() if a in n and g not in direct(a)), reverse=True)
        if ran:
            out.append('  돌려서 본 대상: ' + ', '.join(f'{called(g)} {n}번' for n, g in ran[:8]) + (f' ..{len(ran)}개' if len(ran) > 8 else ''))
    return out


def direct(f):
    return {r[0] for r in database().execute("select callee_rva from calls where caller_func_rva=? and kind!='indirect'", (f,))}


@functools.lru_cache(None)
def seen_calls():
    """called function -> {caller: how often} in the real runs of the lift, only the ones no call instruction names"""
    p = os.path.join(LIB, 'materials', 'cycle_functions.tsv')
    out = {}
    if os.path.exists(p):
        with open(p, encoding='utf-8', newline='') as f:
            for r in csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE):
                out[int(r['rva'], 16)] = {int(m[1], 16): int(m[2]) for m in re.finditer(r'([0-9A-F]+):(\d+)', r['top_callers'])}
    return out


def check():
    got, direct = load(), collections.defaultdict(set)
    if got is None:
        raise SystemExit('run --build first')
    for a, c in database().execute("select caller_func_rva,callee_rva from calls where kind!='indirect'"):
        direct[c].add(a)
    tables = world()
    n, bad = collections.Counter(), []
    for g, who in seen_calls().items():
        for f in who:
            if f in direct[g]:
                continue
            rows = got.get(f, ())
            slots = {s for _, s in tables.holds.get(g, ())}
            if any(r[4] and g in r[4] for r in rows):
                n['in the candidates'] += 1
            elif any(r[5] and not r[4] for r in rows):
                n['in a list that is only counted'] += 1
            elif any(r[1] in slots and not r[5] for r in rows):
                n['the place is right, the class not known'] += 1
            elif any(r[1] in slots and r[6] for r in rows):
                n['not in a list that says more may be missing'] += 1
            elif any(r[1] is None for r in rows):
                n['a pointer to a function'] += 1
            else:
                n['WRONG' if any(r[1] in slots for r in rows) else 'no such call found'] += 1
                bad.append(f'{f:X}>{g:X}')
    print(json.dumps({'status': 'virtual_calls_checked', 'seen': sum(n.values()), **n, 'bad': bad[:12]}, ensure_ascii=False))
    return 1 if n['WRONG'] else 0


PIECES = [   # code, what is called: (kind, value), what it returns
    ('this', '488b01 ff5060 c3', [('through', ('m', ('m', ('a', 0), 0), 0x60))], ('rv', 0x1003)),
    ('a member of the second argument, kept over a call', '53 4883ec20 488bda e8f3010000 488b4b28 488b01 ff5008 4883c420 5b c3',
     [('call', ('k', 0x1200)), ('through', ('m', ('m', ('m', ('a', 1), 0x28), 0), 8))], ('rv', 0x1014)),
    ('none or this', '33c0 4885c9 7403 488bc1 c3', [], ('a', 0)),
    ('a local the called function may have written', '4883ec38 48c744242000000000 488d542420 e8e9010000 488b4c2420 488b01 ff5010 4883c438 c3',
     [('call', ('k', 0x1200)), ('through', ('m', ('m', ('o', 0x1200, 1), 0), 0x10))], ('rv', 0x101F)),
    ('an element of a list, and a number nothing is known of', '488b4118 488b0cd0 488b01 ff5008 498b04c8 ff5010 c3',
     [('through', ('m', ('m', ('m', ('x', ('m', ('a', 0), 0x18), 0), 0), 0), 8)), ('through', ('?', 0x10))], ('rv', 0x1012)),
    ('a global, by a jump', '488b0df90f0000 488b01 ff6018', [('through', ('m', ('m', ('m', ('k', 0x2000), 0), 0), 0x18))], None),
    ('a constructor', '488d05f90f0000 488901 488bc1 c3', [], ('a', 0)),
    ('one of two', '4885c9 7405 488b02 eb03 498b00 ff5020 c3', [('through', ('m', ('u', frozenset([('m', ('a', 1), 0), ('m', ('a', 2), 0)])), 0x20))], ('rv', 0x100D)),
]


def selftest():
    class Fake:
        text = 0x1000, 0x2000

        def at(self, a):
            return a - 0x1000 if 0x1000 <= a < 0x2000 else None
    bad = []
    for name, code, want, back in PIECES:
        x = Fake()
        b = bytes.fromhex(code)
        x.d = b + b'\xcc' * 4096
        out, puts, r = Reader(x, {0x2000}).read(0x1000, 0x1000 + len(b), {})
        got = [v[:2] for _, v in sorted(out.items())]
        if got != want or r != back or name == 'a constructor' and list(puts.values()) != [(('a', 0), 0, ('k', 0x2000))]:
            bad.append([name, str(got), str(r)])
    print(json.dumps({'status': 'original_virtual_selftest_' + ('failed' if bad else 'passed'), 'cases': len(PIECES), 'bad': bad}, ensure_ascii=False))
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', action='store_true')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--jobs', type=int, default=3)
    a = ap.parse_args()
    if a.build or a.selftest:
        try:
            import capstone                                                    # noqa: F401
        except ImportError:                                                    # as tools/check_hook_shapes.py: once more with a disassembler
            return subprocess.run(['uv', 'run', '--no-project', '--with', 'capstone', 'python', '-B', '-X', 'utf8', os.path.abspath(__file__), *sys.argv[1:]], stdin=subprocess.DEVNULL).returncode
    if a.selftest:
        return selftest()
    if a.build:
        build(a.jobs)
    if a.check:
        return check()
    return 0


if __name__ == '__main__':
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    sys.exit(main())
