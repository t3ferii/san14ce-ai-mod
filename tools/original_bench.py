#!/usr/bin/env python
"""The bench: the original's own machine code, with our real DLLs in it and a real state of a game under it (audit1226-15; docs/ORIGINAL_EVIDENCE.md).

  python -X utf8 tools/original_bench.py                 every test of tests/bench/*.py
  python -X utf8 tools/original_bench.py corps_places    one of them
  python -X utf8 tools/original_bench.py --kind release  with the DLLs players get
  python -X utf8 tools/original_bench.py --call 22E690 army:1        one call by hand on a state (--world s05), the original alone

A test says: which switch, which functions with which arguments, what has to differ with the switch on, what has to stay. Three processes run it: the
original alone, our DLLs with the switch off, our DLLs with it on. Off has to be the original to the byte, answer and memory. What the original asks of
Windows and gets a made answer to is listed as `asked`; a function a test answers itself is listed as `stubs`. The world files are made by the restored
engine from a scenario or a save of this computer (research/ui_explorer/boot, never uploaded); without them the tests are skipped and say so."""
import argparse, concurrent.futures, functools, glob, importlib.util, json, os, struct, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import switch_image_test as host
WORLDS = os.path.join(ROOT, 'research', 'ui_explorer', 'boot')
BASE = 0x140000000
SPARE = 0x600000000000
LOCKS = (0xFFAA38, 0xFFACC4, 0x12F5590, 0xFFC1CC)      # mtx_do_lock, _Mtx_unlock, _Cnd_broadcast, atexit of the original's own C runtime: one thread here, and its start-up never ran


@functools.lru_cache(None)
def image():
    d = open(host.IMAGE, 'rb').read()
    e, = struct.unpack_from('<I', d, 0x3C)
    n, so = struct.unpack_from('<H', d, e + 6)[0], struct.unpack_from('<H', d, e + 20)[0]
    return d, [struct.unpack_from('<IIII', d, e + 24 + so + 40 * i + 8)[1:] for i in range(n)]


def image_byte(rva):
    """What the program itself has there (a page the world file leaves out is unchanged)."""
    d, parts = image()
    return next((d[raw + rva - va] for va, size, raw in parts if va <= rva < va + size), 0)


class World:
    """A state of a game: read here to find what a call needs, written through Bench.put."""
    def __init__(self, name):
        self.path = os.path.join(WORLDS, f'world{name}.bin')
        with open(self.path, 'rb') as f:
            self.d = f.read()
        self.at = {struct.unpack_from('<Q', self.d, o)[0]: o + 8 for o in range(0, len(self.d), 4104)}
        self.new, self.used = {}, 0
        self.root = self.q(BASE + 0x2780F60)
        self.game = self.q(self.root + 0x871E8)

    def read(self, a, n):
        out = bytearray()
        for i in range(n):
            x = a + i
            o = self.at.get(x >> 12)
            out.append(self.new[x] if x in self.new else self.d[o + (x & 4095)] if o is not None else image_byte(x - BASE))
        return bytes(out)

    def q(self, a): return struct.unpack('<Q', self.read(a, 8))[0]
    def u(self, a): return struct.unpack('<I', self.read(a, 4))[0]
    def w(self, a): return struct.unpack('<H', self.read(a, 2))[0]
    def b(self, a): return self.read(a, 1)[0]

    # the tables of the world (San14Library docs/orig/structs.md)
    def person(self, n): return self.q(self.root + 0x158 + 8 * n)
    def force(self, n): return self.q(self.root + 0xDF30 + 8 * n)
    def corps(self, n): return self.q(self.root + 0xE0D0 + 8 * n)
    def army(self, n): return self.q(self.root + 0x7E838 + 8 * n)
    def cell(self, n): return self.q(self.root + 0xE270 + 8 * n)
    def area(self, n): return self.q(self.root + 0x6CAF0 + 8 * n)

    def spare(self, n=0x100):
        """A piece of memory for the test's own objects (64 KB in all), zeros."""
        self.used, at = self.used + (n + 63 & ~63), self.used
        return SPARE + at

    def armies(self):
        out = [(n, a) for n in range(1, 501) for a in [self.army(n)] if a and self.w(a + 0x12) and self.w(a + 0x16)]
        self.men = {n: self.w(a + 0x16) for n, a in out}
        return out


class Bench:
    """The steps of one test. The same steps go to every process."""
    def __init__(self, world, lab=None):
        self.lab = lab
        self.world, self.lines, self.stubs, self.names, self.gets = world, [], [], [], []
        for rva in LOCKS:
            self.put(BASE + rva, b'\x33\xC0\xC3')
        self.lines += [f'new {BASE + 0x3F90E0:X}', f'delete {BASE + 0x3F9170:X}']

    def put(self, address, data):
        self.world.new.update((address + i, x) for i, x in enumerate(data))
        self.lines.append(f'put {address:X} {bytes(data).hex()}')

    def put8(self, address, v): self.put(address, struct.pack('<B', v))
    def put16(self, address, v): self.put(address, struct.pack('<H', v))
    def put32(self, address, v): self.put(address, struct.pack('<I', v & 0xFFFFFFFF))
    def put64(self, address, v): self.put(address, struct.pack('<Q', v))

    def stub(self, rva, value, why):
        """The original's function answers this value from now on: named in the result, so that nobody takes it for the original's."""
        self.stubs.append(f'{rva:X}={value} ({why})')
        self.put(BASE + rva, b'\xB8' + struct.pack('<I', value & 0xFFFFFFFF) + b'\xC3')

    def ready(self): self.lines.append('keep')

    def call(self, name, rva, *args, stays=False):
        """One call; the state is put back after it (stays=True: what it did is there for the next one)."""
        assert name not in self.names and ' ' not in name, name
        self.names.append(name)
        self.lines.append(f"{'go' if stays else 'call'} {name} {BASE + rva:X} " + ' '.join(f'{(struct.unpack("<I", struct.pack("<f", x))[0] if isinstance(x, float) else x) & (2 ** 64 - 1):X}' for x in args))


    # Our own service on the Host broker (traits1227). Without it (the original alone, the switch off) these lines do nothing and a call answers 0.
    # Its memory is ours and is not put back between the calls. where: 's+30' = 30h into the table, '*s+18+E8' = E8h into what stands at 18h.
    def service(self, name, version=1): self.lines.append(f'service {name} {version}')

    def put_ours(self, where, data): self.lines.append(f'put {where} {bytes(data).hex()}')

    def call_ours(self, name, where, *args, stays=False):
        assert name not in self.names and ' ' not in name, name
        self.names.append(name)
        self.lines.append(f"{'go' if stays else 'call'} {name} {where} " + ' '.join(f'{x:X}' for x in args))

    def get(self, name, where, n):
        """Bytes as they stand now; in judge() original[name].bytes (b'' where there is no service)."""
        self.gets.append(name)
        self.lines.append(f"get {name} {where if isinstance(where, str) else f'{where:X}'} {n:X}")

    def ask(self, questions):
        """What the original alone answers right now to [(rva, argument, ..), ..]: to find the objects a test needs."""
        b = Bench(self.world, self.lab)
        b.lines = self.lines + ['keep']
        for i, (rva, *args) in enumerate(questions):
            b.call(f'q{i}', rva, *args)
        r = self.lab.run(b, self.lab.ini((), False), False)
        if r.get('status') != 'ok':
            raise SystemExit(f'ask: {({k: v for k, v in r.items() if k != "sites"})}')
        return [Answer(x) for x in r['rows'] if x.get('call', '').startswith('q')]


class Answer:
    def __init__(self, row):
        self.row, self.fault = row, row.get('fault')
        self.rax, self.changes = int(row['rax'], 16), [(int(a, 16), int(b, 16), int(c, 16)) for a, b, c in row['changes']]
        self.float = struct.unpack('<f', struct.pack('<I', int(row['xmm0'], 16) & 0xFFFFFFFF))[0]
        self.eax = self.rax & 0xFFFFFFFF
        self.al = self.rax & 0xFF

    def same(self, other, kind='eax'):
        return not self.fault and not other.fault and getattr(self, kind) == getattr(other, kind) and self.changes == other.changes

    def __repr__(self):
        return f"fault {self.fault} at {self.row.get('in') or 'image'} {self.row.get('at')} ({self.row.get('data')})" if self.fault else f'rax {self.rax:X} float {self.float:g} changes {len(self.changes)}'


class Bytes:
    def __init__(self, row=None): self.bytes = bytes.fromhex(row['bytes']) if row else b''


def apart(a, b):
    """The first bytes two answers do not share: address, before, after of each. What a failure is about; without it one that comes once in a hundred runs says nothing."""
    x, y = ({c[0]: c[1:] for c in r.changes} if not r.fault else {} for r in (a, b))
    return ', '.join(f"{k:X}: {' -> '.join(f'{v:X}' for v in x[k]) if k in x else '-'} | {' -> '.join(f'{v:X}' for v in y[k]) if k in y else '-'}" for k in sorted({*x, *y}) if x.get(k) != y.get(k))[:600]


def imports(out):
    """The original's import table and its thread data, for the process that has neither (make_image takes them away)."""
    d = open(host.IMAGE, 'rb').read()
    e, = struct.unpack_from('<I', d, 0x3C)
    n, so = struct.unpack_from('<H', d, e + 6)[0], struct.unpack_from('<H', d, e + 20)[0]
    rows = [struct.unpack_from('<IIII', d, e + 24 + so + 40 * i + 8) for i in range(n)]

    def raw(rva):
        return next(p + rva - v for _, v, s, p in rows if v <= rva < v + s)

    def text(rva):
        o = raw(rva)
        return d[o:d.index(b'\0', o)].decode('latin1')
    lines, at = [], raw(struct.unpack_from('<I', d, e + 24 + 112 + 8)[0])
    tls, = struct.unpack_from('<I', d, e + 24 + 112 + 8 * 9)
    if tls:
        lines.append(f"{struct.unpack_from('<Q', d, raw(tls) + 16)[0] - BASE:x} tls")
    while True:
        names, _, _, dll, slots = struct.unpack_from('<IIIII', d, at)
        if not dll:
            break
        for k in range(100000):
            v, = struct.unpack_from('<Q', d, raw(names or slots) + 8 * k)
            if not v:
                break
            lines.append(f"{slots + 8 * k:x} {text(dll).lower()} " + (f'#{v & 0xFFFF}' if v >> 63 else text(v + 2)))
        at += 20
    with open(out, 'w', encoding='ascii', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')


class Lab:
    def __init__(self, kind, lanes=1):
        if not os.path.exists(os.path.join(host.WORK, 'SAN14.exe')) or os.path.getmtime(os.path.join(host.WORK, 'switch_image_host.dll')) < max(
                os.path.getmtime(os.path.join(ROOT, 'tests', n)) for n in ('switch_image_host.cpp', 'original_bench_part.h')):
            host.build()
        self.runner, self.switches = host.Runner(kind, lanes), host.Switches()
        for i in range(lanes):
            imports(os.path.join(self.runner.folder(i), 'imports.txt'))

    def ini(self, switch, on, beside=()):
        """The switch with its parents and nothing else: what another feature does is not laid at its door. beside: the features a test wants next to it."""
        w = self.switches
        live = {p for k in [*switch, *beside] for p in w.parents(k)} | set(beside)
        return w.ini(live | set(switch) if on else live - set(switch) - {c for k in switch for c in w.children(k)})

    def run(self, bench, ini, mod=True, value=None):
        text = bench.world.path.replace('\\', '/') + '\n' + '\n'.join(bench.lines) + '\n'
        for k, v in (value or {}).items():
            s, name = k.split('.', 1)
            ini = ini.replace(next(l for l in ini.split(f'[{s}]\r\n')[1].split('\r\n') if l.startswith(name + '=')) + '\r\n', f'{name}={v}\r\n', 1)
        return self.runner.run(ini, away=() if mod else tuple(self.runner.dlls), bench=text, wait=240)


def one(lab, name, module):
    try:
        world = World(getattr(module, 'WORLD', '57'))
    except OSError:
        return {'test': name, 'status': 'skipped', 'why': 'no world file (research/ui_explorer/boot)'}
    bench = Bench(world, lab)
    module.steps(bench)
    runs, bad, places = {}, [], {}
    beside = getattr(module, 'BESIDE', ())
    for run, ini, mod in (('original', lab.ini(module.SWITCH, False), False), ('off', lab.ini(module.SWITCH, False, beside), True), ('on', lab.ini(module.SWITCH, True, beside), True)):
        r = lab.run(bench, ini, mod, getattr(module, 'VALUES', None))
        if r.get('status') != 'ok':
            return {'test': name, 'status': 'failed', 'run': run, 'why': {k: v for k, v in r.items() if k != 'sites'}}
        runs[run] = {x['call']: Answer(x) for x in r['rows'] if 'call' in x}
        runs[run].update({n: Bytes() for n in bench.gets})
        runs[run].update({x['get']: Bytes(x) for x in r['rows'] if 'get' in x})
        asked, places[run] = r.get('asked', {}), set(r['sites'])
    kind, known = getattr(module, 'KIND', 'eax'), module.known_off(world) if hasattr(module, 'known_off') else {}    # address -> why: what a feature that stands beside the switch writes by decision. Named in the result
    for c in bench.names:
        o, f, n = (runs[k][c] for k in ('original', 'off', 'on'))
        if o.fault:
            bad.append(f'{c}: the original itself falls here: {o}')
        elif not f.same(o, kind) and not (known and not f.fault and getattr(f, kind) == getattr(o, kind) and {x for x in f.changes if x[0] not in known} == {x for x in o.changes if x[0] not in known}):
            bad.append(f'{c}: switch off is not the original: {f} / {o}')
    bad += [f"{n}: with the switch off these bytes are not the original" for n in bench.gets if runs["off"][n].bytes != runs["original"][n].bytes and not getattr(module, "OURS", False)]
    if places['original'] or not places['on'] - places['off']:
        bad.append(f"the switch puts nothing of ours into the game here: {len(places['off'])} places off, {len(places['on'])} on")
    if not bad:
        bad += [str(x) for x in module.judge(world, runs['original'], runs['on']) or ()]
    for i, line in enumerate(bad[:12]):
        c = line.split(':')[0]
        if c in bench.names and isinstance(runs['on'].get(c), Answer):
            now = runs['off' if 'switch off' in line else 'on'][c]
            bad[i] = line + (f' [{apart(now, runs["original"][c])}]' if now.changes != runs['original'][c].changes else '')
    return {'test': name, 'status': 'failed' if bad else 'passed', 'calls': len(bench.names), 'our places': len(places['on'] - places['off']), 'bad': bad[:12], 'stubs': bench.stubs, 'asked': asked, **({'known off': sorted(set(known.values()))} if known else {}),
            **({'note': module.note(world, runs['original'], runs['on'])} if hasattr(module, 'note') else {})}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('tests', nargs='*')
    ap.add_argument('--kind', choices=['diag', 'release', 'lab'], default='diag', help='lab: the release DLLs with editor.lab (tools/build_release_lab.ps1), before a public release')
    ap.add_argument('--call', nargs='+', help='<rva> <arguments: numbers, army:3, person:12, force:1, corps:2, cell:100, area:7, spare>')
    ap.add_argument('--world', default='s05')
    ap.add_argument('--jobs', type=int, default=6, help='tests side by side, each in a folder of its own (six use about four cores)')
    ap.add_argument('--times', type=int, default=1, help='each test so many times, side by side: for one that fails now and then')
    a = ap.parse_args()
    if a.call:
        w = World(a.world)
        lab = Lab(a.kind)
        r = Bench(w, lab).ask([(int(a.call[0], 16), *(w.spare() if x == 'spare' else getattr(w, x.split(':')[0])(int(x.split(':')[1], 0)) if ':' in x else int(x, 0) for x in a.call[1:]))])[0]
        print(r)
        for at, was, now in r.changes[:40]:
            print(f'  {at:X}: {was:X} -> {now:X}')
        return 0
    paths = [p for p in sorted(glob.glob(os.path.join(ROOT, 'tests', 'bench', '*.py'))) if not a.tests or os.path.splitext(os.path.basename(p))[0] in a.tests] * a.times
    paths.sort(key=lambda p: 'extremes' not in p)    # the long ones first
    lab, failed, ran = Lab(a.kind, max(1, min(a.jobs, len(paths)))), 0, 0

    def test(p):    # a module of its own each time: the tests keep what they asked in it
        name = os.path.splitext(os.path.basename(p))[0]
        spec = importlib.util.spec_from_file_location('bench_' + name, p)
        m = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(m)
        t = time.time()
        return {**one(lab, name, m), 'secs': round(time.time() - t, 1)} if a.kind == 'lab' or a.kind in getattr(m, 'KINDS', (a.kind,)) else {'test': name, 'status': 'skipped', 'why': 'only with the diagnostic DLLs'}
    with concurrent.futures.ThreadPoolExecutor(max(1, a.jobs)) as pool:
        for r in pool.map(test, paths):
            failed += r['status'] == 'failed'
            ran += r['status'] != 'skipped'
            print(json.dumps(r, ensure_ascii=False), flush=True)
    print(json.dumps({'status': 'original_bench_failed' if failed else 'original_bench_passed', 'kind': a.kind, 'run': ran, 'failed': failed, 'gameplay_verified': False}))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
