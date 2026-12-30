#!/usr/bin/env python
"""What the mod keeps for one game: when each record ends, and what happens to a save when the feature that made it is not there (audit1226-13).

Two mistakes compile and pass every other check: a record that outlives its game, its number or its switch (a charge of the last game, the banner text of a
force whose number was used again), and a save that holds more than the original's tables, opened without the DLL that made the tables longer. Neither can be
read off the code, so the author says it once in development/saved_state.json and this tool holds the list against the sources:
  records   every save_host::SidecarPlugin of src and the tables of the scenario editor kept by number: who switches it, what ends it, whether the file goes on
            when it is switched off (keep must be what the source says), and the case of a fixture that walks it ("untested" = why there is none)
  limits    every file of the scenario editor that lengthens or widens a table of the original: what a save does without it. "refused" names the function that
            refuses, and that function must stand in a DLL that is there without the editor
  editor_stops  the ways the editor's start can end with nothing installed; a new one takes the load and the save of an edited scenario with it

  python -B -X utf8 tools/check_saved_state.py [--selftest]
"""
import copy, glob, json, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hookmap_extract as hx

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROW = re.compile(r'save_host::SidecarPlugin\s+\w+\s*=\s*\{\s*"(\w+)"(.*?)\};', re.S)
PATCH = re.compile(r'\bhook_(?:bytes|span)\(')                            # bytes of a function of the original: a limit, a width, a count
EDITOR = 'scenario_editor_dll.cpp'


def text(path):
    with open(os.path.join(ROOT, path), encoding='utf-8-sig', errors='replace') as f:
        return f.read()


def load():
    tree = hx.as_tree(ROOT)
    srcs = hx.load_sources(tree)
    base = tuple(hx.parse_flags(tree))
    used = {}
    for dll, rf, extra in hx.DLL_ROOTS + hx.package_roots(srcs):
        if rf in srcs:
            used.setdefault(dll, set()).update(hx.active_lines(srcs, rf, base + tuple(extra) + ('NO_RUNTIME_LOG',)))
    editor = next(d for d, fs in used.items() if EDITOR in fs)
    src = {os.path.basename(p): text(os.path.relpath(p, ROOT)) for p in glob.glob(os.path.join(ROOT, 'src', '*')) if p.endswith(('.inl', '.h', '.cpp'))}
    tests = {os.path.relpath(p, ROOT).replace('\\', '/'): text(os.path.relpath(p, ROOT))
             for k in ('*.cpp', '*.inl', 'bench/*.py') for p in glob.glob(os.path.join(ROOT, 'tests', k))}
    return {'src': src, 'tests': tests, 'editor': used[editor], 'others': set().union(*(f for d, f in used.items() if d not in (editor, 'loader'))),
            'policy': json.loads(text('development/saved_state.json'))}


def case_there(d, case):
    path, _, words = case.partition(': ')
    return bool(words) and words in d['tests'].get(path, '')


def check(d):
    out, p = [], d['policy']
    rows = {}
    for f, t in d['src'].items():
        for m in ROW.finditer(t):
            body = re.sub(r'//[^\n]*', '', m.group(2))
            rows[m.group(1)] = 'yes' if re.search(r',\s*true\s*$', body) else 'always' if re.search(r'^\s*,\s*L"\w+"\s*,\s*\d+\s*,\s*[^,]+,\s*[^,]+,\s*nullptr\s*,', body) else 'no'
    said = p['records']
    for n in sorted(set(rows) - set(said)):
        out.append(f'기록 {n}: development/saved_state.json records에 없습니다. 스위치, 끝나는 때, 끈 채 저장하면 어떻게 되는지, 시험을 적으세요')
    for n, r in said.items():
        if 'table' in r:
            f, _, word = r['table'].partition(': ')
            if not word or word not in d['src'].get(f, ''):
                out.append(f'기록 {n}: {r["table"]}이 소스에 없습니다')
        elif n not in rows:
            out.append(f'기록 {n}: 소스에 저장 줄이 없습니다. 목록에서 지우세요')
        elif r.get('keep') != rows[n]:
            out.append(f'기록 {n}: keep을 {r.get("keep")}로 적었는데 소스는 {rows[n]}입니다')
        for k in ('switch', 'ends') + (('why',) if r.get('keep') == 'no' else ()):
            if not str(r.get(k, '')).strip():
                out.append(f'기록 {n}: {k}가 비었습니다')
        if not r.get('untested') and not case_there(d, r.get('test', '')):
            out.append(f'기록 {n}: 시험 경우 「{r.get("test", "")}」가 없습니다')
    listed = {f for l in p['limits'].values() for f in l.get('files', ())} | set(p['not_saved'])
    patching = {f for f in d['editor'] if f not in d['others'] and PATCH.search(d['src'].get(f, ''))}
    for f in sorted(patching - listed):
        out.append(f'{f}: 원작 함수의 바이트를 고칩니다. 세이브에 원작 한도를 넘는 값을 남기면 limits에, 아니면 not_saved에 까닭과 함께 적으세요')
    for f in sorted(listed - set(d['src'])):
        out.append(f'{f}: 이제 없는 파일입니다')
    for n, l in p['limits'].items():
        if not l.get('files') or l.get('without') not in ('refused', 'safe') or not l.get('why', '').strip():
            out.append(f'한도 {n}: files, without(refused·safe), why를 적으세요')
        if l.get('without') == 'refused':
            f, _, word = l.get('by', '').partition(': ')
            if not word or word not in d['src'].get(f, ''):
                out.append(f'한도 {n}: 막는 함수 「{l.get("by", "")}」가 없습니다')
            elif f not in d['others']:
                out.append(f'한도 {n}: 막는 함수가 편집기 DLL에만 있습니다. 편집기가 없을 때 막지 못합니다')
        if not case_there(d, l.get('test', '')):
            out.append(f'한도 {n}: 시험 경우 「{l.get("test", "")}」가 없습니다')
    body = d['src'][EDITOR].split('bool __cdecl SAN14EditorInitialize(', 1)[1].split('BOOL WINAPI DllMain', 1)[0]
    stops = len(re.findall(r'return false;', body))
    if stops != p['editor_stops']['count']:
        out.append(f'편집기 시작의 「return false」가 {stops}곳입니다(적힌 수 {p["editor_stops"]["count"]}). 저장과 불러오기까지 멈추는지 보고 고치세요')
    return out


def selftest():
    base = load()
    assert not check(base), '먼저 지금 소스가 통과해야 합니다: ' + '; '.join(check(base)[:3])
    n = 0

    def case(words, change):
        nonlocal n
        d = copy.deepcopy(base);change(d);got = check(d);n += 1
        assert any(words in x for x in got), (words, got)
    row = 'const save_host::SidecarPlugin future={"future",L"future",1,"a","b",&active,&snapshot,&write,&begin,&restore%s};'
    record = lambda d, **k: d['policy']['records'].update(future=dict({'switch': 's', 'ends': 'e', 'keep': 'no', 'why': 'w', 'test': 'tests/x.cpp: a new game'}, **k))
    case('기록 future: development', lambda d: d['src'].update({'future.inl': row % ''}))
    case('keep을 no로', lambda d: (d['src'].update({'future.inl': row % ',true'}), record(d)))
    case('시험 경우', lambda d: (d['src'].update({'future.inl': row % ''}), record(d)))
    case('ends가 비었', lambda d: (d['src'].update({'future.inl': row % ''}), record(d, ends='')))
    case('소스에 저장 줄이', lambda d: record(d))
    case('원작 함수의 바이트', lambda d: (d['src'].update({'native_longer.inl': 'layout->hook_bytes(O,at,a,b,4,0);'}), d['editor'].add('native_longer.inl')))
    first = next(k for k, l in base['policy']['limits'].items() if l['without'] == 'refused')
    case('편집기 DLL에만', lambda d: d['others'].discard(d['policy']['limits'][first]['by'].partition(': ')[0]))
    case('막는 함수 「', lambda d: d['policy']['limits'][first].update(by='native_save_limits.inl: no_such_function'))
    case('return false', lambda d: d['src'].update({EDITOR: d['src'][EDITOR].replace('if(!play_on)return false;', 'if(!play_on)return false;if(!x)return false;')}))
    print(f'check_saved_state selftest passed: {n} cases')
    return 0


def main():
    if '--selftest' in sys.argv:
        return selftest()
    d = load()
    bad = check(d)
    for b in bad:
        print(b)
    if bad:
        return 1
    r = d['policy']['records']
    print(f'check_saved_state passed: {len(r)} records, {len(d["policy"]["limits"])} limits; no fixture yet: ' + ' '.join(n for n, x in r.items() if x.get('untested')))
    return 0


if __name__ == '__main__':
    sys.exit(main())
