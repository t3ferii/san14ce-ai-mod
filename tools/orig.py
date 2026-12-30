#!/usr/bin/env python
"""What is known of an original function, from every source at once, by its address (user 2026-12-26 audit1226-14·15; docs/ORIGINAL_EVIDENCE.md).

  python -X utf8 tools/orig.py find 일기토 확률           words -> candidates (the library, the function notes, the screens, the C++ restoration)
  python -X utf8 tools/orig.py card 2C5FA0               one function on one sheet: what it does, C++, lift, screens, callers and what they pass, our hooks, our tests
  python -X utf8 tools/orig.py card adjacency-ramp       every original function a module of ours hooks or uses, the weakest evidence first
  python -X utf8 tools/orig.py seen <module> [--test 이름]  the tests of the module passed: remember what the sources say today
  python -X utf8 tools/orig.py watch [module]            what has changed since in the C++, the library and the screens
  python -X utf8 tools/orig.py new --base <commit>       hooks added since that commit that no test names (a notice before an install, never a stop)

Only reads. Words help to find a function, the machine code says what it does: a candidate is confirmed in tools/original_bench.py or the lift before a
design rests on it. Nothing of the changing sources is copied; `seen` keeps hashes only (development/evidence_seen.json)."""
import argparse, bisect, collections, csv, functools, glob, hashlib, json, os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIB = os.path.join(os.path.dirname(ROOT), 'San14Library')
SEEN = os.path.join(ROOT, 'development', 'evidence_seen.json')
BUILD = '1a4a447d'
sys.path.insert(0, os.path.join(ROOT, 'tools'))
ADDRESS = re.compile(r'(?<![0-9A-Za-z_])(?:0x|FUN_140|s14_)?([0-9A-F]{4,7})(?![0-9A-Za-z_])')


def text_of(path):
    with open(path, encoding='utf-8-sig', errors='replace') as f:
        return f.read()


def table(path):
    with open(path, encoding='utf-8-sig', errors='replace', newline='') as f:
        return list(csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE))


def addresses(line):
    """(address, end of it in the line); a word of digits only is a number, not an address"""
    return [(int(m.group(1), 16), m.start(), m.end()) for m in ADDRESS.finditer(line) if re.search('[A-F]', m.group(1)) or len(m.group(1)) >= 6]


# ---------------------------------------------------------------- the sources
@functools.lru_cache(None)
def ghidra():
    import ghidra_full
    r = ghidra_full.select_roots(None)
    return ghidra_full, (r[0] if isinstance(r, (list, tuple)) else r)


@functools.lru_cache(None)
def functions():
    f = ghidra()[1].functions()
    f = f[0] if isinstance(f, tuple) else f
    return [int(x['rva'], 16) for x in f], f


def function_at(a):
    starts, rows = functions()
    i = bisect.bisect_right(starts, a) - 1
    return rows[i] if i >= 0 and a <= int(rows[i]['end'], 16) else None


def start_of(a):
    f = function_at(a)
    return int(f['rva'], 16) if f else None


@functools.lru_cache(None)
def notes():
    return {int(x['rva'], 16): x for x in table(os.path.join(LIB, 'docs', 'orig', 'cycle', 'notes_all.tsv')) if re.fullmatch('[0-9A-Fa-f]+', x['rva'] or '')}


@functools.lru_cache(None)
def screens():
    return {int(x['rva'], 16): x for x in table(os.path.join(LIB, 'docs', 'orig', 'ui_screen_functions.tsv'))}


@functools.lru_cache(None)
def rules():
    return {int(x['rva'], 16): x for x in table(os.path.join(LIB, 'recon', 'rules', 'RULES_STATUS.tsv'))}


@functools.lru_cache(None)
def library():
    """address -> [(file, line number, line, the words nearest to the address)]; SOURCES.md only counts where an address stands"""
    out = collections.defaultdict(list)
    for p in sorted(glob.glob(os.path.join(LIB, 'docs', 'orig', '*.md')) + glob.glob(os.path.join(LIB, 'docs', 'orig', 'ai', '*.md'))):
        name = os.path.relpath(p, LIB).replace('\\', '/')
        if name.endswith('/SOURCES.md'):
            continue
        for i, l in enumerate(text_of(p).splitlines(), 1):
            hits = addresses(l)
            for k, (a, s, e) in enumerate(hits):
                before = hits[k - 1][2] if k else 0
                after = hits[k + 1][1] if k + 1 < len(hits) else len(l)
                out[a].append((name, i, l.strip(), l[max(before, s - 40):s] + ' ' + l[e:min(after, e + 160)]))
    return out


@functools.lru_cache(None)
def restorations():
    """address -> (file, line number, the comment above, the body)"""
    out = {}
    for p in sorted(glob.glob(os.path.join(LIB, 'recon', 'rules', '*.cpp'))):
        t = text_of(p).splitlines()
        for i, l in enumerate(t):
            m = re.search(r'\bs14_([0-9A-F]{4,7})\(', l)
            if not m or l[:1].isspace() or '{' not in l + (t[i + 1] if i + 1 < len(t) else '') or l.rstrip().endswith(';') and '{' not in l:
                continue
            j = i
            while j > 0 and t[j - 1].lstrip().startswith('//'):
                j -= 1
            k = i
            while k < len(t) and not t[k].startswith('}') and not (k == i and l.count('{') and l.count('{') == l.count('}')):
                k += 1
            out.setdefault(int(m.group(1), 16), (os.path.relpath(p, LIB).replace('\\', '/'), i + 1, ' '.join(x.strip(' /') for x in t[j:i]), '\n'.join(t[i:k + 1])))
    return out


@functools.lru_cache(None)
def lifted():
    p = os.path.join(LIB, 'recon', 'lift', 'gen', 'lift_report.tsv')           # written with the lifted code (the sources themselves are 435 files)
    return {int(x['rva'], 16) for x in table(p)} if os.path.exists(p) else set()


# ---------------------------------------------------------------- the mod
@functools.lru_cache(None)
def hook_sites():
    """The places the mod changes (the bytes it only compares are left out). A site without a module belongs to the module that owns its source."""
    p = os.path.join(ROOT, 'build', 'development', 'hook_map.json')
    if not os.path.exists(p):
        raise SystemExit('no build/development/hook_map.json: run tools/hook_map.py once')
    owner = {s: n for n, m in modules().items() for s in m.get('owns', [])}
    out = [s for s in json.loads(text_of(p))['sites'] if s['kind'] not in ('span', 'bytes')]
    for s in out:
        s['feature'] = s['feature'] or owner.get(s['src'].rsplit(':', 1)[0], '') or s['dll']
    return out


def site_function(s):
    a = ((s.get('original') or {}).get('rva') or {}).get(BUILD) if s['kind'] == 'vt' else s['rva'].get(BUILD)
    return start_of(a) if a else None


@functools.lru_cache(None)
def modules():
    m = json.loads(text_of(os.path.join(ROOT, 'development', 'features.json')))['modules']
    return m if isinstance(m, dict) else {x.get('id') or x.get('name'): x for x in m}


@functools.lru_cache(None)
def touched():
    """module -> {'hook': functions, 'use': functions}"""
    out = collections.defaultdict(lambda: {'hook': set(), 'use': set()})
    for s in hook_sites():
        f = site_function(s)
        if f:
            out[s['feature']]['hook'].add(f)
    for n, m in modules().items():
        for s in m.get('owns', []):
            p = os.path.join(ROOT, s)
            if s.startswith('src/') and 'addresses' not in s and os.path.exists(p):
                for a in set(re.findall(r'\bGA_([0-9A-F]{4,7})\b', text_of(p))):
                    f = start_of(int(a, 16))
                    if f:
                        out[n]['use'].add(f)
    return out


@functools.lru_cache(None)
def tests():
    out = collections.defaultdict(set)
    for p in glob.glob(os.path.join(ROOT, 'tests', '*.py')) + glob.glob(os.path.join(ROOT, 'tests', '*.cpp')) + glob.glob(os.path.join(ROOT, 'tests', '*.inl')):
        for a in set(re.findall(r'(?:GA_|0x|\b)([0-9A-F]{5,7})\b', text_of(p))):
            out[int(a, 16)].add(os.path.basename(p))
    return out


# ---------------------------------------------------------------- find
ALIKE = {'초상화': ('얼굴',), '사망': ('전사', '죽'), '신설': ('새로 만들', '새 '), '확률': ('판정', '굴림'), '컷인': ('전법 그림', '연출'), '포로': ('포획',), '세이브': ('저장',)}


def score(a, words, all_words=True):
    """Every word somewhere, a word in the name first, then near the address in a line of the library. Another word for the same counts less."""
    total, where = 0, set()
    for w in words:
        best, at = one_word(a, w)
        for o in ALIKE.get(w, ()):
            s, t = one_word(a, o)
            if s - 1 > best:
                best, at = s - 1, t
        if not best and all_words:
            return 0, where
        total, where = total + best, where | at
    return total + (1 if total and a in rules() and rules()[a]['status'] == 'pass' else 0), where


def one_word(a, w):
    n, u, c = notes().get(a), screens().get(a), restorations().get(a)
    name = (n or {}).get('name') or ''
    more = ((n or {}).get('role') or '') + ' ' + ' '.join((u or {}).get(k) or '' for k in ('title', 'class', 'layouts'))
    near = [x[3] for x in library().get(a, ())]
    best, where = 0, set()
    if w in name:
        best = 6 + (2 if name.startswith(w) else 0)
        where.add('이름')
    if w in more and best < 4:
        best = 4
        where.add('설명')
    k = sum(w in t for t in near)
    if k and best < 6:
        best = max(best, min(5, 3 + k))
        where.add('대도서관')
    if c and w in c[2] and best < 3:
        best = 3
        where.add('C++')
    return best, where


def find(words, count):
    everything = set(notes()) | set(library()) | set(screens()) | set(restorations())
    rows = sorted(((*score(a, words), a) for a in everything), key=lambda x: (-x[0], x[2]))
    rows = [r for r in rows if r[0]]
    if not rows and len(words) > 1:
        print('모든 말이 함께 나오는 함수가 없음. 일부만 맞는 것:')
        rows = sorted(((*score(a, words, False), a) for a in everything), key=lambda x: (-x[0], x[2]))
        rows = [r for r in rows if r[0]]
    for s, where, a in rows[:count]:
        n = notes().get(a)
        line = n['name'] if n else next((x[2] for x in library().get(a, ()) if any(w in x[3] for w in words)), '') or (screens().get(a) or {}).get('title', '')
        print(f"{a:X}  [{'·'.join(sorted(where))}] C++ {rules()[a]['status'] if a in rules() else '-'} | {line[:150]}")
    print(f'{len(rows)} functions. 말은 후보를 고를 때만 쓴다: 설계 전에 card로 보고 실행대나 리프트로 확인한다.')


# ---------------------------------------------------------------- card
def callers(a):
    r = subprocess.run([sys.executable, '-X', 'utf8', os.path.join(ROOT, 'tools', 'ghidra_full.py'), 'callers', f'{a:X}'], capture_output=True, text=True, encoding='utf-8', errors='replace')
    rows = [l.split('\t') for l in r.stdout.splitlines()]
    return [(int(x[0], 16), int(x[1], 16)) for x in rows if len(x) >= 3 and re.fullmatch('[0-9A-Fa-f]{6,8}', x[0])]


def shapes(a, rows):
    _, root = ghidra()
    out = collections.OrderedDict()
    for f in sorted({c for c, _ in rows}):
        fn = root.find_func(f'{f:X}')
        if not fn:
            continue
        body = '\n'.join(root.body(fn))
        for m in re.finditer(r'FUN_14%07x\s*\(' % a, body, re.I):
            depth, i = 1, m.end()
            while i < len(body) and depth:
                depth += (body[i] == '(') - (body[i] == ')')
                i += 1
            out.setdefault(' '.join(body[m.end():i - 1].split())[:110], []).append(f)
    return out


def card(a):
    f = function_at(a)
    if f:
        s = int(f['rva'], 16)
        print(f"# {a:X}" + (f' (함수 {s:X} 안 +{a - s:X})' if s != a else '') + f"  크기 {f['size']}  {f['signature']}")
        a = s
    else:
        print(f'# {a:X} (함수가 아님)')
    n = notes().get(a)
    if n:
        print(f"이름: {n['name']}\n설명: {n['role']} [{n['conf']}, {n['src']}]")
    c, r = restorations().get(a), rules().get(a)
    print('C++: ' + (f"{r['status']} · recon/rules/{r['file']}" + (f':{c[1]}' if c else '') + (f" · 안 돈 가지: {r['not_run']}" if r['not_run'] else '') if r else '없음') +
          ('' if r and r['status'] == 'pass' else ' → 의사코드는 가설: 기계어나 리프트로 확인'))
    print('리프트: ' + ('있음' if a in lifted() else '없음'))
    u = screens().get(a)
    if u:
        print(f"화면: {u['title']} {u['class']} {u['layouts']}")
    lines = library().get(a, ())
    print(f'대도서관: {len(lines)}줄')
    for name, i, l, _ in lines[:8]:
        k = max(0, l.find(f'{a:X}') - 60)
        print(f'  {name}:{i} {l[k:k + 260]}')
    rows = callers(a)
    print(f'부르는 곳: {len(rows)}곳, 함수 {len({c for c, _ in rows})}개')
    for text, who in list(shapes(a, rows).items())[:10]:
        print(f"  ({text})  ← {', '.join(f'{w:X}' for w in who[:4])}{' ..' if len(who) > 4 else ''}")
    try:
        import original_virtual
        for l in original_virtual.sheet(a, lambda x: (notes().get(x) or {}).get('name') or ''):
            print(l)
    except SystemExit as e:
        print(f'가상 함수와 실행 중 주소: 볼 수 없음 ({e})')
    ours = [s for s in hook_sites() if site_function(s) == a or s['rva'].get(BUILD) and start_of(s['rva'][BUILD]) == a]
    for s in ours[:12]:
        print(f"우리 훅: {s['feature']} ({s['dll']}) {s['kind']} {(s['rva'].get(BUILD) or 0):X} {s['src']}")
    using = [n for n, v in touched().items() if a in v['use']]
    if using:
        print('쓰는 기능: ' + ', '.join(sorted(using)))
    t = sorted(tests().get(a, ()))
    print('주소가 나오는 시험: ' + (', '.join(t) if t else '없음'))


def weakness(f):
    r = rules().get(f)
    return (0 if f not in library() and f not in notes() else 1) + (2 if r and r['status'] == 'pass' else 0) + (1 if f in tests() else 0) + (1 if f in lifted() else 0)


def module_card(name):
    v = touched()[name]
    rows = sorted(v['hook'] | v['use'], key=lambda f: (weakness(f), f not in v['hook'], f))
    print(f"# {name}: 훅을 건 함수 {len(v['hook'])}개, 쓰는 함수 {len(v['use'])}개 (근거가 약한 것부터)")
    for f in rows:
        r, n = rules().get(f), notes().get(f)
        print(f"{f:7X} {'훅' if f in v['hook'] else '씀'} C++ {r['status'] if r else '없음':5} 리프트 {'o' if f in lifted() else '-'} 시험 {'o' if f in tests() else '-'} | "
              f"{n['name'][:90] if n else next((x[2][:90] for x in library().get(f, ())), '설명 없음')}")


# ---------------------------------------------------------------- seen, watch
def digest(*parts):
    return hashlib.sha256('\n'.join(parts).encode('utf-8')).hexdigest()[:8]


def state(f):
    r, c, u, n = rules().get(f), restorations().get(f), screens().get(f), notes().get(f)
    return ' '.join((('_'.join(r['status'].split()) if r else '-') + ':' + (digest(c[3]) if c else '-'),
                     digest(*sorted({x[2] for x in library().get(f, ())}), json.dumps(n, ensure_ascii=False, sort_keys=True) if n else ''),
                     digest(json.dumps(u, ensure_ascii=False, sort_keys=True)) if u else '-'))


def changed_modules(base):
    r = subprocess.run(['git', '-C', ROOT, 'diff', '--name-only', base, '--', 'src'], capture_output=True, text=True, encoding='utf-8', errors='replace')
    files = set(r.stdout.split())
    return [n for n, m in modules().items() if files & set(m.get('owns', []))]


def watch(names):
    seen = json.loads(text_of(SEEN)) if os.path.exists(SEEN) else {}
    total = 0
    for name in names or sorted(seen):
        was = seen.get(name)
        if not was:
            print(f'{name}: 아직 적은 것이 없음 (시험이 통과한 뒤 seen)')
            continue
        rows = []
        for k, old in was['functions'].items():
            (cpp, doc, ui), (cpp_now, doc_now, ui_now) = old.split(), state(int(k, 16)).split()
            if cpp_now != cpp:
                rows.append(f'{k} C++ ' + (f"{cpp.split(':')[0]} → {cpp_now.split(':')[0]}: 의사코드로 설계했으면 한 번 견줘 봄" if not cpp.startswith('pass') else 'pass 본문이 바뀜: 이 기능의 실행대 시험을 다시 돌림'))
            if doc_now != doc:
                rows.append(f'{k} 대도서관의 줄이 바뀜: 정정이면 설계의 가정을 다시 봄')
            if ui_now != ui:
                rows.append(f'{k} 화면 자료가 바뀜: 그 화면의 검사를 다시 돌림')
        total += len(rows)
        if not rows and len(names) != 1:
            continue
        print(f"{name} ({was['day']}, {', '.join(was['tests']) or '시험 이름 없음'}): " + (f'{len(rows)}가지 바뀜' if rows else '그대로'))
        for r in rows:
            print('  ' + r)
    print(f'watch: {total} changes')


def remember(name, names, day):
    v = touched()[name]
    if not v['hook'] | v['use']:
        raise SystemExit(f'{name}: no original function of it is known (development/features.json owns, hook_map)')
    seen = json.loads(text_of(SEEN)) if os.path.exists(SEEN) else {}
    seen[name] = {'day': day, 'tests': names, 'functions': {f'{f:X}': state(f) for f in sorted(v['hook'] | v['use'])}}
    with open(SEEN, 'w', encoding='utf-8', newline='\n') as g:
        g.write('{\n' + ',\n'.join(f'{json.dumps(k)}: {json.dumps(v, ensure_ascii=False)}' for k, v in sorted(seen.items())) + '\n}\n')      # a line a module
    print(f"{name}: {len(seen[name]['functions'])} functions remembered")


# ---------------------------------------------------------------- new hooks without a test
def new_hooks(base):
    r = subprocess.run(['git', '-C', ROOT, 'diff', '-U0', base, '--', 'src'], capture_output=True, text=True, encoding='utf-8', errors='replace')
    added = {int(a, 16) for l in r.stdout.splitlines() if l.startswith('+') and not l.startswith('+++') for a in re.findall(r'\bGA_([0-9A-F]{4,7})\b', l)}
    bare = []
    for s in hook_sites():
        at = s['rva'].get(BUILD)
        if at in added:
            f = site_function(s)
            if not (tests().get(at) or f and tests().get(f)):
                bare.append(f"{at:X} ({s['feature']}, {s['src']})")
    print(f'새로 건 훅 가운데 시험에 주소가 없는 것: {len(set(bare))}곳' + (' — 알림만, 설치를 막지 않음' if bare else ''))
    for b in sorted(set(bare)):
        print('  ' + b)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('command', choices=['find', 'card', 'seen', 'watch', 'new'])
    ap.add_argument('what', nargs='*')
    ap.add_argument('--count', type=int, default=12)
    ap.add_argument('--test', action='append', default=[])
    ap.add_argument('--day', default='')
    ap.add_argument('--base', default='v1571-plus')
    ap.add_argument('--changed', action='store_true', help='watch: the modules whose sources differ from --base')
    a = ap.parse_args()
    if a.command == 'find':
        find(a.what, a.count)
    elif a.command == 'card':
        for w in a.what:
            if w in modules():
                module_card(w)
            elif re.fullmatch(r'(?:0x|GA_|FUN_140|s14_)?[0-9A-Fa-f]{4,8}', w):
                card(int(re.sub(r'^(?:0x|GA_|FUN_140|s14_)', '', w), 16))
            else:
                raise SystemExit(f'{w}: neither an address nor a module of development/features.json')
    elif a.command == 'seen':
        import datetime
        for w in a.what or [n for n, v in sorted(touched().items()) if n in modules() and n != 'ai-trace' and v['hook'] | v['use']]:
            remember(w, a.test, a.day or datetime.date.today().isoformat())
    elif a.command == 'watch':
        watch(changed_modules(a.base) if a.changed else a.what)
    else:
        new_hooks(a.base)


if __name__ == '__main__':
    main()
