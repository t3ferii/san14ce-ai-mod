#!/usr/bin/env python
"""Reject game/UI calls passed as log_event() arguments (FX4: empty tactic-priority popup in the release build).

  python -X utf8 tools/check_log_side_effects.py

log_event(...) discards every argument when the logger is compiled out (NO_RUNTIME_LOG, src/native_adapter.cpp) or diagnostics are
off: `#define log_event(...) do {if constexpr(false)runtime_log_discard(__VA_ARGS__);}while(0)`. A call placed inside log_event's
argument list therefore never runs in the release build, which is exactly what hid the tactic-priority popup
(src/native_tactic_priority_grid.inl: layout_client::ui_activate(pane) lived inside the log call).

The scan joins each log_event( call up to its matching closing paren, then flags the arguments when they call a UI/game entry point:
layout_client::ui_, ui_activate, show_object(, set_visible(, fn<, or a GA(GA_xxx)( indirect game call.

hire1217-26 (2026-12-17, public v18.5): naming the bad calls is not enough. `window->open(state)`, `publish_link(...)` and
`InterlockedIncrement(&title_visits)` inside log_event passed the list above, and the hire editor never opened in the release build.
So now every call in the arguments must be in tools/log_pure_calls.txt (read-only functions, each read before it was added), and
++ / -- / assignments / Interlocked writes are refused except on the log-only counters in LOG_COUNTERS. A new name: read its body;
if it changes nothing, add it to the file; otherwise run it before the log line and log its result.

Second check (hire1217-28, user 2026-12-17: 「배포용 코드에는 진단이 빠진다는거 빼먹고 설계하는일이 있는데」): a variable whose only working
write stands where the release build has no code (#ifndef NO_RUNTIME_LOG, RUNTIME_COST_PROFILE, `if(diagnostic_logging`) while released
code reads it. There the feature works in the diagnostic build and stays at its start value for every player. The ones that were read
and found harmless (counters, a second write) are in tools/log_only_writes.txt as file:name.
Third check (report1220-11, user 2026-12-20 「비슷한 다른 버그도 있을 수 있나 점검해줘」): a conditional on NO_RUNTIME_LOG whose two halves return
different things (a return only in the diagnostic half is not listed: those are the log writers). v18.2..v18.8 had `probe_enabled()` (true / false) decide whether the hooks
that retry the Present connection exist, so the retry lived only in our own builds. Each one that was read is in
tools/log_split_returns.txt as `file | first return line of the released half (or of the other half when it has none)`.
Exit code 0 when clean, 1 for every hit. Read-only game getters in PURE_GETTERS are allowed
(they only compute the logged value; skipping them in a release build changes nothing).
"""
import collections, os, sys, re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'src')
CALL = re.compile(r'(?<![A-Za-z0-9_])log_event\s*\(')
# Read-only getters (no game state change): 22F830 = tile -> area id.
PURE_GETTERS = {'GA_22F830'}
PURE_CALL = re.compile(r'fn\s*<[^>]*>\s*\(\s*GA\s*\(\s*(GA_[0-9A-Fa-f]+)\s*\)\s*\)')
PURE_FILE = os.path.join(ROOT, 'tools', 'log_pure_calls.txt')
LOG_COUNTERS = {'calls', 'samples', 'diag_clicks', 'book_capture', 'book_record', 'rd_state', 'rd_grab', 'pool_calls', 'mismatches'}
KEYWORDS = {'static_cast', 'reinterpret_cast', 'const_cast', 'sizeof', 'unsigned', 'int', 'GA', 'GH', 'fn', 'if', 'return', 'pure_getter',
            'InterlockedCompareExchange'}
MEMBERS = {'size', 'empty', 'front', 'back', 'data', 'load'}     # read-only members of containers
CALLEE = re.compile(r'((?:[A-Za-z_]\w*\s*(?:::|->|\.)\s*)*)([A-Za-z_]\w*)\s*(?:<[^<>()]*>)?\s*\(')
METHOD = re.compile(r'[\])]\s*(?:->|\.)\s*([A-Za-z_]\w*)\s*\(')
WRITE = re.compile(r'(?:\+\+|--)\s*([A-Za-z_]\w*)|([A-Za-z_]\w*)(?:\[[^\]]*\])?\s*(?:\+\+|--)|([A-Za-z_]\w*)(?:\[[^\]]*\])?\s*(?:(?<![=!<>])=(?!=)|[+\-*/%|&^]=|<<=|>>=)')
ATOMIC = re.compile(r'\b(Interlocked\w+)\s*\(\s*&?\s*(?:\w+\s*(?:::|->|\.)\s*)*([A-Za-z_]\w*)(?:\[[^\]]*\])?\s*((?:,[^,()]*)*)\)')
SIDE_EFFECT = re.compile(r'layout_client::ui_|ui_activate|show_object\s*\(|set_visible\s*\(|fn\s*<|GA\s*\(\s*GA_[A-Za-z0-9_]+\)\s*\(')


def args_after(text, start):
    """Return (raw argument text, code-only argument text) for the call whose '(' is at start-1.

    The scan is string/char/comment aware both for paren depth and for matching: literals and comments are blanked in the
    code-only copy, so a log message that merely contains 'show_object(' is not a hit."""
    depth = 0
    i = start - 1
    n = len(text)
    code = []
    while i < n:
        c = text[i]
        if c == '"' or c == "'":
            quote = c
            code.append(' ')
            i += 1
            while i < n and text[i] != quote:
                code.append(' ')
                i += 2 if text[i] == '\\' else 1
            code.append(' ')
            i += 1
            continue
        if c == '/' and i + 1 < n and text[i + 1] == '/':
            j = text.find('\n', i)
            j = n if j < 0 else j
            code.append(' ' * (j - i))
            i = j
            continue
        if c == '/' and i + 1 < n and text[i + 1] == '*':
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            code.append(' ' * (j - i))
            i = j
            continue
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0:
                return text[start:i], ''.join(code)
        code.append(c)
        i += 1
    return text[start:], ''.join(code)


def pure_names():
    with open(PURE_FILE, encoding='utf-8') as f:
        return {line.split('#')[0].strip() for line in f} - {''}


def unlisted(code, pure):
    """The first call or write in the arguments that is not known to be read-only, else None."""
    def atomic(m):
        name, var, rest = m.group(1), m.group(2), [x.strip() for x in m.group(3).split(',')[1:]]
        if name.startswith('InterlockedCompareExchange'):
            return ' 0 ' if len(rest) == 2 and rest[0] == rest[1] else m.group(0).replace('InterlockedCompareExchange', 'InterlockedWrite')
        return ' 0 ' if var in LOG_COUNTERS else m.group(0)
    code = ATOMIC.sub(atomic, code)
    for m in WRITE.finditer(code):
        if not (m.group(1) or m.group(2) or m.group(3)) in LOG_COUNTERS:
            return m.group(0)
    for m in METHOD.finditer(code):
        if m.group(1) not in MEMBERS and m.group(1) not in pure:
            return m.group(0)
    for m in CALLEE.finditer(code):
        owner, name = re.sub(r'\s+', '', m.group(1)), m.group(2)
        if name in KEYWORDS or (owner and name in MEMBERS):
            continue
        # a call through an object or a table (a->b, a.b) must be listed with its owner: `open` says nothing, `window->open` does
        key = owner + name if owner.endswith(('->', '.')) else name
        if key not in pure:
            return key + '('
    return None


def scan(path, pure=frozenset()):
    with open(path, encoding='utf-8', errors='replace') as f:
        text = f.read()
    hits = []
    for m in CALL.finditer(text):
        line = text.count('\n', 0, m.start()) + 1
        line_text = text[text.rfind('\n', 0, m.start()) + 1:text.find('\n', m.start())].lstrip()
        if line_text.startswith('#define'):     # the macro definitions themselves
            continue
        raw, code = args_after(text, m.end())
        code = PURE_CALL.sub(lambda g: 'pure_getter' if g.group(1) in PURE_GETTERS else g.group(0), code)
        bad = SIDE_EFFECT.search(code)
        what = bad.group(0) if bad else unlisted(code, pure)
        if what:
            hits.append((line, ' '.join(raw.split())[:120], what))
    return hits


ONLY_FILE = os.path.join(ROOT, 'tools', 'log_only_writes.txt')
QUAL = r'(?:\w+(?:::|\.|->))*'
WRITES = re.compile(r'(?:\+\+|--)\s*' + QUAL + r'([A-Za-z_]\w*)|\b([A-Za-z_]\w*)(?:\[[^\]]*\])?\s*(?:\+\+|--|(?<![=!<>])=(?!=)|[+\-*/%|&^]=|<<=|>>=)|'
                    r'Interlocked(?:Exchange|Increment|Decrement|Or|And|Add|CompareExchange)\w*\s*\(\s*&\s*' + QUAL + r'([A-Za-z_]\w*)')
WORD = re.compile(r'[A-Za-z_]\w*')
TYPES = r'(?:static|const|constexpr|auto|unsigned|int|bool|LONG\w*|ULONGLONG|float|double|Obj|size_t|LARGE_INTEGER|DWORD|UINT|wchar_t|char|void|uintptr_t|uint\w+_t|std|enum|struct|[A-Z]\w*(?=\s+\w+\s*(?:[=;,]|$)))'
SHARED = re.compile(r'(?m)^\s*(?:extern|inline)\s+(?:volatile\s+|__declspec\(\w+\)\s+)*[\w:]+[\s*]+(?:volatile\s+)?([A-Za-z_]\w{3,})\s*(?:=[^;(]*|\{[^;(]*)?;')


def halves(text):
    """(released code, log-only code) as [(line, code)], literals and // comments blanked."""
    rel, log, stack = [], [], []
    for i, line in enumerate(text.splitlines(), 1):
        t = line.strip()
        if re.match(r'#\s*if', t):
            only = re.match(r'#\s*(?:ifndef\s+NO_RUNTIME_LOG|ifdef\s+RUNTIME_COST_PROFILE|if\s+!\s*defined\s*\(?\s*NO_RUNTIME_LOG\s*\)?\s*$)', t) or \
                re.match(r'#\s*if\s+defined\(RUNTIME_COST_PROFILE\)\s*(?:&&.*)?$', t)
            stack.append('log' if only else 'rel' if re.match(r'#\s*ifdef\s+NO_RUNTIME_LOG', t) else '')
            continue
        if re.match(r'#\s*el', t) and stack:
            stack[-1] = {'log': 'rel', 'rel': 'log'}.get(stack[-1], '')
            continue
        if re.match(r'#\s*endif', t) and stack:
            stack.pop()
            continue
        code = re.sub(r'//.*', '', re.sub(r'"(?:\\.|[^"\\])*"', '""', line))
        (log if 'log' in stack or re.search(r'\bif\s*\(\s*diagnostic_logging\b', code) else rel).append((i, code))
    return rel, log


def declared(code):
    """Names declared in this code: the words of every statement that starts with a type."""
    out, before = set(), None
    while before != code:                                        # calls, casts, indexes and start values go, the names stay
        before, code = code, re.sub(r'\([^()]*\)|\[[^\[\]]*\]|=\s*\{[^{}]*\}', ' ', code)
    for part in re.split(r'[;{}]|\)\s*', code):
        if re.match(r'\s*' + TYPES + r'\b', part):
            out.update(WORD.findall(part))
    return out


def names(m):
    return m.group(1) or m.group(2) or m.group(3)


def log_only_writes(texts):
    """[(file, line, name, code)]: written in log-only code, read in released code, with at most one write there (its start value)."""
    hits, parts = [], {p: halves(t) for p, t in texts.items()}
    # shared variables (inline / extern in a header) are read in other files too
    shared = {m.group(1) for p, t in texts.items() if p.endswith('.h') or p.endswith('native_core.inl') for m in SHARED.finditer(t)}
    strip = lambda rows: re.sub(r'log_event\([^;]*;', '', '\n'.join(c for _, c in rows))
    released = {p: strip(rel) for p, (rel, _) in parts.items()}
    uses = {p: collections.Counter(WORD.findall(t)) for p, t in released.items()}
    sets = {p: collections.Counter(names(m) for m in WRITES.finditer(t)) for p, t in released.items()}
    all_uses, all_sets = sum(uses.values(), collections.Counter()), sum(sets.values(), collections.Counter())
    for path, (rel, log) in sorted(parts.items()):
        local = declared('\n'.join(c for _, c in log))
        first = {}
        for i, code in log:
            for m in WRITES.finditer(code):
                first.setdefault(names(m), (i, code.strip()))
        for name, (i, code) in first.items():
            if len(name) < 3 or name in ('else', 'operator') or (name not in shared and name in local):
                continue                                         # a local of the log-only code
            # its declaration alone is one use; its start value is one write
            if (all_uses if name in shared else uses[path])[name] < 2 or (all_sets if name in shared else sets[path])[name] > 1:
                continue
            hits.append((path, i, name, code[:110]))
    return hits


SPLIT_FILE = os.path.join(ROOT, 'tools', 'log_split_returns.txt')
ONLY_IF = re.compile(r'#\s*(?:ifndef\s+NO_RUNTIME_LOG|if\s+!\s*defined\s*\(?\s*NO_RUNTIME_LOG\b|ifdef\s+RUNTIME_COST_PROFILE)')
REL_IF = re.compile(r'#\s*(?:ifdef\s+NO_RUNTIME_LOG|if\s+defined\s*\(?\s*NO_RUNTIME_LOG\b)')


def split_returns(text):
    """[(line, key)]: conditionals on NO_RUNTIME_LOG whose released half returns."""
    hits, stack = [], []
    for i, line in enumerate(text.splitlines(), 1):
        t = line.strip()
        if re.match(r'#\s*if', t):
            stack.append(['log' if ONLY_IF.match(t) else 'rel' if REL_IF.match(t) else '', {'log': [], 'rel': []}])
        elif re.match(r'#\s*el', t) and stack:
            stack[-1][0] = {'log': 'rel', 'rel': 'log'}.get(stack[-1][0], '')
        elif re.match(r'#\s*endif', t) and stack:
            rows = stack.pop()[1]
            if rows['rel']:
                hits.append(rows['rel'][0])
        elif stack and stack[-1][0] and re.search(r'\breturn\b', re.sub(r'//.*', '', line)):
            stack[-1][1][stack[-1][0]].append((i, ' '.join(t.split())[:100]))
    return hits


def main():
    files = []
    for folder, _, names in sorted(os.walk(SRC)):
        files += [os.path.join(folder, name) for name in sorted(names) if name.endswith(('.inl', '.cpp', '.h'))]
    pure = pure_names()
    # The three mistakes of v18.5 must stay caught, and plain readings must pass.
    for bad in ('(window->open(state)?1u:0u,phase)', '(publish_link(code.days)?1u:0u,6,0)', '(static_cast<unsigned>(InterlockedIncrement(&settings_live::title_visits)),0,0)',
                '(n++,0)', '(x=3,0)', '(InterlockedCompareExchange(&a,1,0),0)'):
        assert unlisted(bad[1:-1], pure), 'not caught: ' + bad
    for good in ('a==b?1u:0u,c<=d,e!=f', 'static_cast<unsigned>(list.size()),InterlockedCompareExchange(&on,0,0)', 'word(army,0x14),army_id(army)|(x<<16)'):
        assert not unlisted(good, pure), 'wrongly refused: %s (%s)' % (good, unlisted(good, pure))
    sample = {'src/x.inl': 'static bool ready;\n#ifndef NO_RUNTIME_LOG\nready=true;\n#endif\nbool on(){return ready;}\n',
              'src/y.h': 'inline volatile LONG visits=0;\n', 'src/y.inl': 'void f(){if(diagnostic_logging)InterlockedIncrement(&visits);}\n',
              'src/z.inl': 'int g(){return visits;}\nstatic int good=0;\n#ifndef NO_RUNTIME_LOG\nstatic int seen;seen=1;good=2;\n#endif\nvoid h(){good=1;good=3;use(good);}\n'}
    assert [h[2] for h in log_only_writes(sample)] == ['ready', 'visits'], log_only_writes(sample)
    assert split_returns('static bool p(){\n#ifdef NO_RUNTIME_LOG\nreturn false;\n#else\nreturn true;\n#endif\n}') == [(3, 'return false;')]
    total = 0
    for path in files:
        for line, args, what in scan(path, pure):
            total += 1
            print('%s:%d: log_event argument calls %s -> %s' % (os.path.relpath(path, ROOT).replace('\\', '/'), line, what, args))
    texts = {}
    for path in files:
        with open(path, encoding='utf-8', errors='replace') as f:
            texts[os.path.relpath(path, ROOT).replace('\\', '/')] = f.read()
    with open(ONLY_FILE, encoding='utf-8') as f:
        known = {line.split('#')[0].strip() for line in f} - {''}
    for path, line, name, code in log_only_writes(texts):
        if '%s:%s' % (path, name) not in known:
            total += 1
            print('%s:%d: %s is written only in code the release build drops, but released code reads it -> %s' % (path, line, name, code))
    with open(SPLIT_FILE, encoding='utf-8') as f:
        split_known = {line.split('  #')[0].strip() for line in f} - {''}
    for path, text in sorted(texts.items()):
        for line, key in split_returns(text):
            if '%s | %s' % (path, key) not in split_known:
                total += 1
                print('%s:%d: the release build returns something else here than the diagnostic build -> %s' % (path, line, key))
    print('%d file(s) scanned, %d hit(s)' % (len(files), total))
    return 1 if total else 0


if __name__ == '__main__':
    sys.exit(main())
