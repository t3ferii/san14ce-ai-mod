#!/usr/bin/env python
"""audit1226-12: which places of the original every switch and every DLL of ours takes (design: development/audit_20261226/STRUCTURE.md 4; the first run
of 2026-12-23 is docs/SWITCH_RECON_TEST.md). Our real DLLs, in the order of the real loader, in a process made of a copy of the unpacked original image;
not one line of the original runs (tests/switch_image_host.cpp). The game folder, the settings and the saves of the player are never touched.

  python -X utf8 tools/switch_image_test.py --build                 the test DLL and the image (build/switch_image)
  python -X utf8 tools/switch_image_test.py --kind release --all    the same thrice, every switch off / alone, every DLL away
  python -X utf8 tools/switch_image_test.py --kind release --only officer_ui.group_board,personnel.merit
  python -X utf8 tools/switch_image_test.py --kind release --block all|<hex,hex>     places another mod took first
  --learn writes development/switch_test/expect.json, without it the run is held against that file

Sees: which places are taken or not. Does not see: switches that only change a value, hooks set later in the game, pictures."""
import argparse, concurrent.futures as cf, json, os, re, shutil, struct, subprocess, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORK = os.path.join(ROOT, 'build', 'switch_image')
EXPECT = os.path.join(ROOT, 'development', 'switch_test', 'expect.json')
IMAGE = os.path.join(ROOT, 'build', 'ui_native_analysis', 'editor83_b25953386', 'game.exe.unpacked.exe')
DLLS = {'release': 'loader_split', 'diag': 'loader_split_diagnostic', 'lab': 'loader_split_lab'}     # lab: the release DLLs with the editor's test service (tools/build_release_lab.ps1)
FIXED = ['dinput8.dll', 'SAN14_Layout.dll', 'SAN14_Host.dll', 'SAN14_CombatAI.dll', 'SAN14_Convenience.dll', 'SAN14_CCZ.dll', 'SAN14_ScenarioEditor.dll']
sys.path.insert(0, os.path.join(ROOT, 'tools'))


def load(path):
    with open(path, encoding='utf-8-sig') as f:
        return json.load(f)


# ---------------------------------------------------------------- the process
def make_image(out):
    """The unpacked image with one import of ours and an entry point that calls it. The TimeDateStamp and the size stay: the address table knows the build."""
    d = bytearray(open(IMAGE, 'rb').read())
    e = struct.unpack_from('<I', d, 0x3C)[0]
    n, = struct.unpack_from('<H', d, e + 6)
    so, = struct.unpack_from('<H', d, e + 20)
    row = e + 24 + so + 40 * (n - 1)                       # .bind: the shell of the shop, not needed here
    assert d[row:row + 5] == b'.bind'
    size, rva, raw_size, raw = struct.unpack_from('<IIII', d, row + 8)
    d[raw:raw + raw_size] = bytes(raw_size)

    def put(at, b):
        d[raw + at:raw + at + len(b)] = b
    put(0x000, struct.pack('<IIIII', rva + 0x100, 0, 0, rva + 0x200, rva + 0x120))   # one import row, then a row of zeros
    put(0x100, struct.pack('<QQ', rva + 0x180, 0))
    put(0x120, struct.pack('<QQ', rva + 0x180, 0))
    put(0x180, b'\0\0run\0')
    put(0x200, b'switch_image_host.dll\0')
    code = 0x300
    put(code, b'\x48\x83\xEC\x28\xFF\x15' + struct.pack('<i', 0x120 - (code + 10)) + b'\x31\xC0\x48\x83\xC4\x28\xC3')
    struct.pack_into('<I', d, row + 36, 0xE0000020)
    struct.pack_into('<I', d, e + 40, rva + code)
    chars, = struct.unpack_from('<H', d, e + 94)
    struct.pack_into('<H', d, e + 94, chars & ~0x0040)      # always at the same address
    dirs = e + 24 + 112
    for i in (4, 6, 9, 10, 12):
        struct.pack_into('<II', d, dirs + 8 * i, 0, 0)
    struct.pack_into('<II', d, dirs + 8, rva, 40)
    with open(out, 'wb') as f:
        f.write(d)


def build():
    os.makedirs(WORK, exist_ok=True)
    vc = r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
    sdk, ver = r'C:\Program Files (x86)\Windows Kits\10', '10.0.26100.0'
    env = dict(os.environ, PATH=vc + r'\bin\Hostx64\x64;' + os.environ['PATH'],
               INCLUDE=';'.join([vc + r'\include'] + [rf'{sdk}\Include\{ver}\{x}' for x in ('ucrt', 'shared', 'um')]),
               LIB=';'.join([vc + r'\lib\x64', rf'{sdk}\Lib\{ver}\ucrt\x64', rf'{sdk}\Lib\{ver}\um\x64']))
    r = subprocess.run(['cl.exe', '/nologo', '/W4', '/WX', '/utf-8', '/O2', '/MT', '/std:c++17', '/EHsc', '/LD',
                        os.path.join(ROOT, 'tests', 'switch_image_host.cpp'), '/Feswitch_image_host.dll', '/link', 'kernel32.lib'],
                       cwd=WORK, env=env, capture_output=True, shell=False, executable=vc + r'\bin\Hostx64\x64\cl.exe')
    if r.returncode:
        raise SystemExit(r.stdout.decode('mbcs', 'replace')[-1500:])
    make_image(os.path.join(WORK, 'SAN14.exe'))


# ---------------------------------------------------------------- the settings
class Switches:
    def __init__(self):
        rows = [x for x in load(os.path.join(ROOT, 'development', 'installer_map.json'))['items'] if not x['retired']]
        self.dev = {f"{x['section']}.{x['key']}" for x in rows if x['tab'].startswith('기타')}
        self.need = {f"{x['section']}.{x['key']}": [r for r in re.split(r'[,\s]+', x['requires']) if r] for x in rows}
        for x in rows:                                       # the master switch of the tab is a parent too
            if x['section'] != 'groups' and x['group'] and 'groups.' + x['group'] in self.need:
                self.need[f"{x['section']}.{x['key']}"].append('groups.' + x['group'])
        self.value = {f"{x['section']}.{x['key']}": x['default'] for x in rows}
        self.all = [k for k in self.need if k not in self.dev and str(self.value[k]) in '01']
        self.groups = [k for k in self.all if k.startswith('groups.')]

    def parents(self, k, seen=None):
        seen = set() if seen is None else seen
        for p in self.need.get(k, []):
            if p not in seen:
                seen.add(p)
                self.parents(p, seen)
        return seen

    def children(self, k):
        return {c for c in self.all if k in self.parents(c)}

    def ini(self, on):
        out = {}
        for k in self.need:
            v = (1 if k in on else 0) if k in self.all else self.value[k]
            out.setdefault(k.split('.')[0], []).append(f"{k.split('.', 1)[1]}={v}")
        return ''.join(f'[{s}]\r\n' + ''.join(l + '\r\n' for l in rows) + '\r\n' for s, rows in out.items())


TABLES = 0        # where .rdata begins (Runner)


def minus(a, b):
    """The places of a that b does not have. A slot of a table is itself; a place in code may begin some bytes away, because a byte of the address of our
    relay can be the original's by chance."""
    b = set(b)
    return {p for p in a if p not in b and (p >= TABLES or not any(q in b for q in range(p - 8, p + 9)))}


# ---------------------------------------------------------------- one case
class Runner:
    def __init__(self, kind, lanes):
        self.kind, self.src = kind, os.path.join(ROOT, 'build', 'development', DLLS[kind])
        names = re.search(r'^\$taskPackageModules=@\(([^)]*)\)', open(os.path.join(ROOT, 'distribution', 'SplitManage.ps1'), encoding='utf-8-sig').read(), re.M)
        self.packages = re.findall(r"'([^']+)'", names.group(1))
        self.dlls = FIXED + self.packages
        self.free = list(range(lanes))
        global TABLES
        with open(os.path.join(WORK, 'SAN14.exe'), 'rb') as g:
            d = g.read(4096)
        TABLES, = struct.unpack_from('<I', d, d.index(b'.rdata\0') + 12)
        for i in self.free:
            f = self.folder(i)
            os.makedirs(os.path.join(f, 'AI_TacticsMod', 'data'), exist_ok=True)
            for n in ('SAN14.exe', 'switch_image_host.dll'):
                shutil.copyfile(os.path.join(WORK, n), os.path.join(f, n))
            assets = os.path.join(ROOT, 'assets', 'ccz')
            if os.path.isdir(assets) and not os.path.isdir(os.path.join(f, 'AI_TacticsMod', 'assets', 'ccz')):
                shutil.copytree(assets, os.path.join(f, 'AI_TacticsMod', 'assets', 'ccz'))
            for n in self.dlls:
                shutil.copyfile(os.path.join(self.src, n), os.path.join(f, n))

    def folder(self, lane):
        return os.path.join(WORK, self.kind, f'w{lane}')

    def run(self, ini, away=(), block=(), bench='', wait=60):
        lane = self.free.pop()
        try:
            f = self.folder(lane)
            mod = os.path.join(f, 'AI_TacticsMod')
            for n in ('out.json', 'block.txt', 'bench.txt', r'AI_TacticsMod\data\start_state.txt', r'AI_TacticsMod\data\fail_notes.txt'):
                if os.path.exists(os.path.join(f, n)):
                    os.remove(os.path.join(f, n))
            for n in self.dlls:
                there, p = n not in away, os.path.join(f, n)
                if there and not os.path.exists(p):
                    shutil.copyfile(os.path.join(self.src, n), p)
                elif not there and os.path.exists(p):
                    os.remove(p)
            with open(os.path.join(mod, '기능설정.ini'), 'wb') as g:
                g.write(b'\xff\xfe' + ini.encode('utf-16-le'))
            with open(os.path.join(mod, 'load_list.ini'), 'wb') as g:
                g.write(b'\xff\xfe' + ('[packages]\r\n' + ''.join(f'{n}=1\r\n' for n in self.packages if n not in away)).encode('utf-16-le'))
            if block:
                with open(os.path.join(f, 'block.txt'), 'w', encoding='ascii') as g:
                    g.write('\n'.join(f'{b:X}' for b in block))
            if bench:
                with open(os.path.join(f, 'bench.txt'), 'w', encoding='utf-8', newline='\n') as g:
                    g.write(bench)
            p = subprocess.Popen([os.path.join(f, 'SAN14.exe')], cwd=f, creationflags=0x4000 | 0x08000000)   # below normal, no window
            try:
                p.wait(wait)
            except subprocess.TimeoutExpired:
                p.kill()                                    # the process this tool started
                p.wait()
            path = os.path.join(f, 'out.json')
            r = load(path) if os.path.exists(path) else {'status': 'gone', 'code': p.returncode, 'sites': []}
            state = os.path.join(mod, 'data', 'start_state.txt')
            r['state'] = open(state, encoding='ascii', errors='replace').read().splitlines()[1:] if os.path.exists(state) else []
            r['lands'] = {s[0]: s[3] for s in r.get('sites', []) if s[2]}
            r['sites'] = {s[0]: s[2] for s in r.get('sites', [])}
            return r
        finally:
            self.free.append(lane)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--build', action='store_true')
    ap.add_argument('--kind', default='release', choices=list(DLLS))
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--only', default='')
    ap.add_argument('--block', default='')
    ap.add_argument('--learn', action='store_true')
    ap.add_argument('--jobs', type=int, default=4, help='a case is mostly waiting: 4 at a time use about two cores')
    ap.add_argument('--editor', action='store_true', help='the scenario editor alone: every other feature off, then also without the DLLs it does not need')
    ap.add_argument('--again', action='store_true', help='judge the results of the last run once more')
    a = ap.parse_args()
    if a.build:
        build()
        print('built', WORK)
        return 0
    sw, run = Switches(), Runner(a.kind, a.jobs)
    known = load(EXPECT) if os.path.exists(EXPECT) else {'known': {}, 'own': {}}
    every, floor = set(sw.all), set(sw.groups) - {'groups.combat'}
    t = time.time()
    cases = {'base': (sw.ini(every), (), ())}
    asked = [k for k in a.only.split(',') if k]
    if set(asked) - every:
        raise SystemExit('not a switch: ' + ', '.join(sorted(set(asked) - every)))
    if a.all or asked:
        cases['base again'] = cases['base third'] = cases['base']
        cases['floor'] = (sw.ini(floor), (), ())
        for k in asked or sw.all:
            cases['off ' + k] = (sw.ini(every - {k}), (), ())
            cases['only ' + k] = (sw.ini(floor | sw.parents(k) | {k}), (), ())
        if a.all:
            for n in run.dlls:
                if n not in ('dinput8.dll', 'SAN14_Layout.dll'):       # nothing at all comes up without these two
                    cases['away ' + n] = (sw.ini(every), (n,), ())
    if a.editor:
        return editor(sw, run, a.jobs)
    out = os.path.join(WORK, a.kind, 'result.json')
    if a.again:
        got = load(out)
        for r in got.values():
            r['sites'] = {int(k): v for k, v in r['sites'].items()}
        return report(sw, run, got, known, a, asked, t)
    with cf.ThreadPoolExecutor(a.jobs) as pool:
        jobs = {n: pool.submit(run.run, *c) for n, c in cases.items()}
        got = {n: j.result() for n, j in jobs.items()}
        if a.block:
            base = got['base']['sites']
            places = sorted(base) if a.block == 'all' else [int(x, 16) for x in a.block.split(',')]
            more = {f'block {b:X}': pool.submit(run.run, sw.ini(every), (), (b,)) for b in places}
            got.update({n: j.result() for n, j in more.items()})
    with open(out, 'w', encoding='utf-8') as f:
        json.dump(got, f, ensure_ascii=False)
    return report(sw, run, got, known, a, asked, t)


NEEDED = ('dinput8.dll', 'SAN14_Layout.dll', 'SAN14_Host.dll', 'SAN14_ScenarioEditor.dll', 'SAN14_Convenience.dll')


# edui1228-16: one place of each feature that lives in the editor DLL's second unit, taken by another mod first: nothing of that feature may stand, everything else has to
TAKEN = {'stats200': (0x226E2A, ('stats200',)), 'nine traits': (0x2C13B3, ('traits9', 'traits9_screens')), 'new traits': (0x2346C2, ('extra_traits',)), 'new tactics': (0x16F65C, ('extra_tactics',))}
WITHOUT = {'SAN14_Convenience.dll': 12}   # what nobody else stands in for: the ground (10) and the refused saves (2) (release build)


def places_of(owners):
    subprocess.run([sys.executable, '-B', '-X', 'utf8', os.path.join(ROOT, 'tools', 'hook_map.py')], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    m = load(os.path.join(ROOT, 'build', 'development', 'hook_map.json'))
    return {v for s in m['sites'] if s['owner'] in owners for v in s['rva'].values() if v} | ({0x231B42} if 'stats200' in owners else set())   # its clamp: found by its bytes at the start, so the map has no number


def editor(sw, run, jobs):
    """편집기만 쓰기 (audit1226-2): what the editor puts into the game next to every other feature has to stand when it is alone, and with only the DLLs it needs."""
    e, every = 'scenario_editor.enabled', set(sw.all)
    # edui1228-16: with the rows of its own tab that need nothing but it (new traits, new tactics), as 편집기만 쓰기 leaves them
    alone, spare = sw.ini({e} | {k for k in sw.children(e) if sw.parents(k) <= {e}}), tuple(n for n in run.dlls if n not in NEEDED)
    cases = {'full': (sw.ini(every), (), ()), 'without': (sw.ini(every - {e}), (), ()), 'nothing': (sw.ini(set()), (), ()), 'alone': (alone, (), ()), 'six': (alone, spare, ())}
    for n in NEEDED[3:]:
        cases['six less ' + n] = (alone, spare + (n,), ())
    for t, (at_place, _) in TAKEN.items():
        cases['taken ' + t] = (alone, spare, (at_place,))
        cases['alone taken ' + t] = (alone, spare + ('SAN14_Convenience.dll',), (at_place,))
    with cf.ThreadPoolExecutor(jobs) as pool:
        got = {n: j.result() for n, j in {n: pool.submit(run.run, *c) for n, c in cases.items()}.items()}
    bad, at = [f"{n}: {r['status']} {r.get('module', '')} {r.get('code', '')} {r.get('offset', '')}" for n, r in got.items() if r['status'] != 'ok'], {n: r['sites'] for n, r in got.items()}
    own = minus(at['full'], at['without'])
    for n in ('alone', 'six'):
        if minus(own, at[n]):
            bad.append(f'{n}: places of the editor that are not there: {show(minus(own, at[n]), at["full"])}')
        bad += [f'{n}: {l}' for l in got[n]['state'] if 'refused' in l and not l.startswith('hooks ') and not re.match(r'hook .* refused=0 ', l) and l not in got['full']['state']]
    if minus(at['alone'], at['six']) or minus(at['six'], at['alone']):
        bad.append(f"the DLLs left out still do something: {show(set(at['alone']) ^ set(at['six']), {**at['six'], **at['alone']})}")
    for t, (at_place, owners) in TAKEN.items():
        group = places_of(owners)
        for head, whole in (('taken ', at['six']), ('alone taken ', at['six less SAN14_Convenience.dll'])):
            now, near = at[head + t], set(range(at_place - 8, at_place + 9))
            left = {p for p in now if p in group and p not in near}
            gone = {p for p in minus(whole, now) if p not in group and p not in near and not any(q in group for q in range(p - 8, p + 9))}
            had = {p for p in whole if p in group}
            if not had or left or gone:
                bad.append(f'{head}{t}: {len(had)} places before, still there {show(left, now) or "none"}, others that are gone {show(gone, whole) or "none"}')
    away = minus(at['six'], at['six less SAN14_Convenience.dll'])
    if run.kind == 'release' and len(away) != WITHOUT['SAN14_Convenience.dll']:
        bad.append(f"without SAN14_Convenience.dll {len(away)} places are missing, not {WITHOUT['SAN14_Convenience.dll']}")
    for b in bad:
        print('BAD', b)
    print('  beside the editor:', show(minus(at['alone'], own), at['alone']) or 'nothing')
    print('  nothing on:', show(set(at['nothing']), at['nothing']) or 'nothing')
    for n in NEEDED[3:]:
        print(f'  without {n}:', show(minus(at['six'], at['six less ' + n]), at['six']) or 'nothing', 'missing')
    print(json.dumps({'status': 'editor_alone_failed' if bad else 'editor_alone_passed', 'kind': run.kind, 'own': len(own), 'alone': len(at['alone']), 'six': len(at['six']), 'bad': len(bad)}))
    return 1 if bad else 0


def report(sw, run, got, known, a, asked, t):
    bad, own = judge(sw, run, got, known['known'])
    if a.learn and a.all and a.kind == 'release':
        os.makedirs(os.path.dirname(EXPECT), exist_ok=True)
        known['own'] = {k: ' '.join(f'{r:X}' for r in v) for k, v in own.items()}
        with open(EXPECT, 'w', encoding='utf-8', newline='\n') as f:
            json.dump(known, f, ensure_ascii=False, indent=1)
            f.write('\n')
    for k, v in own.items():
        was = known['own'].get(k)
        if a.kind == 'release' and was is not None and was != ' '.join(f'{r:X}' for r in v):
            old = set(was.split())
            new = {f'{r:X}' for r in v}
            print(f'  places of {k}: +{len(new - old)} -{len(old - new)}')
    for b in bad:
        print('BAD', b)
    print(json.dumps({'status': 'switch_image_failed' if bad else 'switch_image_passed', 'kind': a.kind, 'cases': len(got), 'places': len(got['base']['sites']),
                      'switches': len(asked or sw.all) if a.all or asked else 0, 'value_only': sum(not v for v in own.values()), 'bad': len(bad), 'seconds': round(time.time() - t)}))
    return 1 if bad else 0


def show(places, sites):
    who = {}
    for p in places:
        who.setdefault(sites.get(p) or '?', []).append(f'{p:X}')
    return '; '.join(f"{w} {len(v)} ({' '.join(v[:6])}{' ..' if len(v) > 6 else ''})" for w, v in sorted(who.items()))


def judge(sw, run, got, known):
    """known: 'off X -> Y' / 'away D' / 'gain ..' with the reason it is meant to be so. Returns what is not explained, and the places of every switch."""
    bad, own = [], {}
    base = got['base']['sites']
    for n, r in got.items():
        if r['status'] != 'ok':
            bad.append(f"{n}: {r['status']} {r.get('module', '')} {r.get('code', '')} {r.get('offset', '')}")
        elif not n.startswith('block'):
            new = [l for l in r['state'] if 'refused' in l and not l.startswith('hooks ') and not re.match(r'hook .* refused=0 ', l) and l not in got['base']['state']]
            if new and f'state {n}' not in known:
                bad.append(f'{n}: {new[:3]}')
    for n in ('base again', 'base third'):
        if n in got and (minus(base, got[n]['sites']) or minus(got[n]['sites'], base)):
            bad.append(f"{n}: not the same: {show(set(base) ^ set(got[n]['sites']), base)}")
    if 'floor' not in got:
        return bad, own
    floor = set(got['floor']['sites'])
    alone = {n[5:]: set(r['sites']) for n, r in got.items() if n.startswith('only ')}
    for k in alone:
        off = got['off ' + k]['sites']
        lost, gained = minus(base, off), minus(off, base)
        own[k] = sorted(lost)
        if gained and f'gain off {k}' not in known:
            bad.append(f"off {k}: new places {show(gained, off)}")
        extra = minus(alone[k], base)
        if extra and f'gain only {k}' not in known:
            bad.append(f"only {k}: new places {show(extra, got['only ' + k]['sites'])}")
        family = sw.children(k) | {k}
        if family <= set(alone) or k in alone and not sw.children(k):
            left = minus(lost, set().union(*(alone[c] for c in family if c in alone)))
            if left and f'two {k}' not in known:
                bad.append(f'{k}: places that need another switch too: {show(left, base)}')
        for o in alone:
            if o in family or o in sw.parents(k):
                continue
            taken = minus(lost - minus(lost, alone[o]), floor)
            if taken and f'off {k} -> {o}' not in known:
                bad.append(f'off {k} takes places of {o} away: {show(taken, base)}')
    for n, r in got.items():
        if n.startswith('away '):
            d = n[5:]
            lost = {p for p in minus(base, r['sites']) if base[p] != d}
            others = {base[p] for p in lost} - {'', '?'}
            if others and f'away {d}' not in known:
                bad.append(f'without {d}: others lose {show(lost, base)}')
            gained = minus(r['sites'], base)
            if gained and f'gain away {d}' not in known:
                bad.append(f"without {d}: new places {show(gained, r['sites'])}")
    return bad, own


if __name__ == '__main__':
    sys.exit(main())
