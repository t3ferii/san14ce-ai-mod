#!/usr/bin/env python
"""A pointer variable that every DLL has a copy of, filled in one DLL and read in another (audit1226, STRUCTURE.md 2-3; MOD_DEV_LESSONS G).

A `static` or `inline` pointer of a header is one copy per DLL. When DLL A fills it and DLL B only reads it, B reads nullptr for ever: it compiles, no
log says so, and the feature is silently half there (the made faces of the group board, 2026-12-26). The check follows the #includes of every DLL root,
takes the pointers and function pointers of the shared files, and refuses a DLL that reads one it never sets.
Meant so: a comment `// per-dll: why an empty one is right` on the line of the declaration.

  python -B -X utf8 tools/check_dll_slots.py              the sources
  python -B -X utf8 tools/check_dll_slots.py --selftest   catches made-up violations
"""
import os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hookmap_extract as hx

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DECL = re.compile(r'^\s*(?:static|inline)\s+(?!constexpr|const\s+\w+\s+\w+\s*=)(?:thread_local\s+|volatile\s+)*(?:const\s+)?[\w:<>,\s*]+?'
                  r'(?:\(\s*(?:\w+\s+)?\*\s*(?:volatile\s+)?(\w+)\s*\)\s*\([^;]*?\)|[\s*]\*\s*(?:volatile\s+)?(\w+))\s*(?:=\s*(?:nullptr|0|NULL)|\{\s*\})?\s*;(.*)$')
NAMESPACE = re.compile(r'\bnamespace\s+([\w:]+)\s*\{')


def scopes(lines):
    """[(line, text without comment and strings, namespace path or None inside a function or a class)]"""
    out, stack, block = [], [], False
    for l in lines:
        t = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])\'', '""', l)
        if block:
            i = t.find('*/')
            t, block = ('', True) if i < 0 else (t[i + 2:], False)
        t = re.sub(r'/\*.*?\*/', ' ', t)
        if '/*' in t:
            t, block = t[:t.index('/*')], True
        t = t.split('//')[0]
        out.append((t, '::'.join(stack) if all(stack) else None))
        if t.lstrip().startswith('#'):
            continue
        i = 0
        for m in re.finditer(r'\bnamespace\s*([\w:]*)\s*\{|\{|\}', t):
            if m.group(0) == '}':
                if stack:
                    stack.pop()
            elif m.group(0) == '{':
                stack.append('')
            else:
                stack.append(m.group(1) or '(anonymous)')
    return out


def find(files, roots):
    """files {name: [lines]}, roots {dll: {name: set(active lines)}} -> [(file, line, variable, reads without setting, sets)]"""
    where = {}
    for d, acts in roots.items():
        for f in acts:
            where.setdefault(f, set()).add(d)
    parsed = {f: scopes(files[f]) for f in where if f in files}
    words = {f: set(re.findall(r'\w+', '\n'.join(t for t, _ in rows))) for f, rows in parsed.items()}
    bad = []
    for f, rows in parsed.items():
        if len(where[f]) < 2:
            continue
        for i, (t, ns) in enumerate(rows):
            m = DECL.match(files[f][i]) if ns is not None and 'operator' not in t else None
            if not m or 'per-dll:' in files[f][i]:
                continue
            name, last = m.group(1) or m.group(2), (ns.split('::')[-1] if ns else '')
            own = re.compile(r'(?<![\w.>:])' + name + r'\b')
            far = re.compile(r'(?:\b' + re.escape(last) + r'::)' + name + r'\b') if last else own
            aliases = set()
            for g, gr in parsed.items():
                for u, _ in gr if last and last in words[g] else ():
                    if 'namespace' in u and '=' in u:
                        aliases |= {a.group(1) for a in re.finditer(r'namespace\s+(\w+)\s*=\s*[\w:]*?\b' + re.escape(last) + r'\s*;', u)}
            if aliases:
                far = re.compile(r'\b(?:' + '|'.join(re.escape(x) for x in aliases | {last}) + r')::' + name + r'\b')
            reads, sets = {}, set()
            for d in where[f]:
                if i + 1 not in roots[d].get(f, ()):
                    continue
                for g, act in roots[d].items():
                    if name not in words.get(g, ()):
                        continue
                    for k, (u, n) in enumerate(parsed.get(g, ())):
                        if k + 1 not in act or (g == f and k == i):
                            continue
                        inside = g == f or (last and n is not None and last in n.split('::'))
                        hits = [h for r in ((own, far) if inside or g == f else (far,)) for h in r.finditer(u)] if name in u else ()
                        for h in hits:
                            rest = u[h.end():].lstrip()
                            before = u[:h.start()].rstrip()
                            if (rest.startswith('=') and not rest.startswith('==')) or before.endswith('&') and not before.endswith('&&'):
                                sets.add(d)
                            else:
                                reads.setdefault(d, f'{g}:{k + 1}')
            lost = {d: w for d, w in reads.items() if d not in sets}
            if sets and lost:
                bad.append((f, i + 1, (ns + '::' if ns else '') + name, lost, sets))
            elif not sets and reads:
                bad.append((f, i + 1, (ns + '::' if ns else '') + name, lost, sets))
    return bad


def sources():
    tree = hx.as_tree(ROOT)
    srcs = hx.load_sources(tree)
    base, roots = hx.parse_flags(tree), {}
    for dll, rf, extra in hx.DLL_ROOTS + hx.package_roots(srcs):
        if rf not in srcs or dll == 'loader':
            continue
        for cfg in (('NO_RUNTIME_LOG',), ('RUNTIME_COST_PROFILE',)):
            for fn, ls in hx.active_lines(srcs, rf, tuple(base) + tuple(extra) + cfg).items():
                roots.setdefault(dll, {}).setdefault(fn, set()).update(ls)
    files = {}
    for f in srcs:                                          # with the comments: hookmap_extract blanks them out
        with open(os.path.join(ROOT, 'src', f), encoding='utf-8-sig', errors='replace') as g:
            files[f] = g.read().split('\n')
    return files, roots


def selftest():
    n = 0

    def case(want, files, dlls):
        nonlocal n
        n += 1
        files = {k: v.split('\n') for k, v in files.items()}
        got = find(files, {d: {f: set(range(1, len(files[f]) + 1)) for f in fs} for d, fs in dlls.items()})
        assert bool(got) == want, (n, got)
    head = 'namespace faces {\nstatic const char *(*path)(int);\nstatic int read() {return path?1:0;}\n}'
    both = {'a': ['h', 'a'], 'b': ['h', 'b']}
    case(True, {'h': head, 'a': 'void f() {faces::path=&g;}', 'b': 'int x=faces::read();'}, both)                                   # the bug itself
    case(False, {'h': head, 'a': 'void f() {faces::path=&g;}', 'b': 'void f() {faces::path=&k;}'}, both)
    case(False, {'h': head.replace('(int);', '(int);   // per-dll: no picture of its own'), 'a': 'void f() {faces::path=&g;}', 'b': 'int x;'}, both)
    case(False, {'h': head, 'a': 'void f() {faces::path=&g;}', 'b': 'int x;'}, {'a': ['h', 'a'], 'b': ['b']})                        # b does not have the file
    case(True, {'h': 'inline Table *table=nullptr;', 'a': 'void f() {table=&t;}', 'b': 'int x=table->n;'}, both)
    case(False, {'h': 'inline Table *table=nullptr;', 'a': 'void f() {table=&t;}', 'b': 'int x=other.table;'}, both)
    case(True, {'h': head, 'a': 'namespace q=faces;\nvoid f() {q::path=&g;}', 'b': 'int x=faces::read();'}, both)                    # filled under another name
    case(False, {'h': 'namespace s {\ninline void (*run)(int);\n}\nvoid bind() {s::run=r;}\nvoid go() {s::run(1);}', 'a': '', 'b': ''}, both)  # set by its full name
    case(False, {'h': 'static int f() {\nstatic char *kept;\nreturn kept?1:0;\n}', 'a': '', 'b': ''}, both)                          # a local of a function
    print(f'check_dll_slots selftest passed: {n} cases')


def main():
    if '--selftest' in sys.argv:
        return selftest()
    files, roots = sources()
    bad = find(files, roots)
    for f, line, name, lost, sets in bad:
        print(f'src/{f}:{line} {name}: ' + (f"set in {', '.join(sorted(sets))}; " if sets else 'set nowhere; ') +
              'only read in ' + ', '.join(f'{d} ({w})' for d, w in sorted(lost.items())))
    if bad:
        print(f'{len(bad)} pointers that a DLL reads and never sets. Set them there, ask the owner through a Host service or a named cell '
              '(docs/NEW_FEATURE_GUIDE.md 5), or say on the line why an empty one is right: // per-dll: ...')
        return 1
    print(f'check_dll_slots passed: {len(roots)} DLLs, {len(files)} files')
    return 0


if __name__ == '__main__':
    sys.exit(main())
