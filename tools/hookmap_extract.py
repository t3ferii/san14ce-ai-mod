#!/usr/bin/env python
"""Static hook-site extractor for the San14 mod (check redesign package A, 2026-11-06, docs/HISTORY.md section 4).

Reads only source files under <root>/src (+ development/hook_sites.json, optional research/rva_map tables) and produces a
hook map: every place where our code patches the original game (vtable slots, E8/E9 sites, byte patches, COM slots, window
procedure, windows hooks) with owner, DLL, build RVAs, patch length and guard classification. No game, no EXE needed
(the unpacked EXE is only used by tools/hook_map.py rule R13 through ExeReader). Python standard library only.

Heuristics (documented limits, see docs/CHECKS.md / hook_map.py --help):
 - comments are stripped, preprocessor conditions (#if/#ifdef/#elif/#else, defined, !, &&, ||) are evaluated per DLL root with
   the build_split.ps1 flags; release (NO_RUNTIME_LOG) and diagnostic (RUNTIME_COST_PROFILE) configurations are united.
 - address arguments are resolved from GA(GA_X)[+N], file constants (k...=GA(..)), constant arrays and local table rows;
   everything else must be bound in development/hook_sites.json, otherwise it is reported as "unresolved".
 - closed world (2026-12-23, manifest1223-1; user: the module manifests must stay exact for every new feature): each DLL that
   build_split.ps1 builds is a root, each use of a hook function of the Layout API and each function that can write protected memory
   (raw_writers) is either a site or a reasoned entry of hook_sites.json, each row of a bound table resolves. What is left over goes
   to Map.unresolved / Map.problems and tools/hook_map.py reports it as an error.
"""
import os, re, sys, json, bisect

SRC_EXT = ('.h', '.inl', '.cpp', '.c')
PATCH_CALLS = ('prepare_link', 'prepare_bytes', 'call_prepare', 'patch_pointer', 'ROUTE_VT', 'replace_code16', 'modpack_write',
               'layout_client::vt', 'layout_client::vt_for', 'layout_client::call', 'layout_client::jump', 'layout_client::block',
               'layout_client::span', 'layout_client::bytes', 'add_hook', 'hook_abs_slot')
TYPE_WORDS = {'bool', 'int', 'void', 'unsigned', 'char', 'long', 'short', 'static', 'inline', 'const', 'auto', 'size_t',
              'LONG_PTR', 'HHOOK', 'BOOL', 'DWORD', 'Obj', 'define', 'int32_t', 'uint32_t'}
FLAG_NAMES = ('CHAIN_OK', 'ALL_OR_NONE', 'YIELD_IF_PEER', 'NEED_WHITELIST', 'REFUSE_IF_FOREIGN', 'LATE_INSTALL')
DLL_ROOTS = (   # (dll, root file, extra defines)  - flags per tools/build_split.ps1
    ('convenience', 'native_adapter.cpp', ('SPLIT_BASE',)),
    ('convenience', 'gpu_profile.cpp', ('SPLIT_BASE',)),
    ('combat', 'native_adapter.cpp', ('SPLIT_COMBAT',)),
    ('ccz', 'ccz_module.cpp', ()),
    ('layout', 'layout_main.cpp', ()),
    ('editor', 'scenario_editor_dll.cpp', ()),
    ('editor', 'scenario_editor_rows.cpp', ()),   # edui1228-5: compiled like a package (SPLIT_PACKAGE), so routed below
    ('host', 'host_main.cpp', ()),
    ('loader', 'module_loader.cpp', ()),
    ('loader', 'input_proxy.cpp', ()),
)
# built by build_split.ps1 but never installed (install_local.py RETIRED): their code is no site
RETIRED_ROOTS = ('modpack_dll.cpp', 'season_engine.c', 'multiplay_dll.cpp')
DEFAULT_FLAGS = ('MERIT_CANDIDATE', 'RECRUITMENT_UI_CANDIDATE', 'HIDDEN_LOYALTY', 'INJURY_PROTECTION', 'AWARD_WAREHOUSE',
                 'SORTIE_FORMATION', 'LAYOUT_OWNS_PRESENT')
LAYOUT_FILES_HINT = ('native_layout_core.inl', 'native_layout_ui.inl', 'native_layout_present.inl', 'native_layout_input.inl', 'layout_main.cpp')


# ------------------------------------------------------------------ source loading
_COMMENT = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)


def _blank(m):
    t = m.group(0)
    if t[0] in '"\'':
        return t
    return re.sub(r'[^\n]', ' ', t)


def strip_comments(text):
    return _COMMENT.sub(_blank, text)


class Src:
    """one stripped source file with line lookup."""

    def __init__(self, name, raw):
        self.name = name
        self.text = strip_comments(raw.replace('\r\n', '\n').replace('\r', '\n'))
        self.lines = self.text.split('\n')
        self.nl = [m.start() for m in re.finditer('\n', self.text)]

    def line_of(self, off):
        return bisect.bisect_left(self.nl, off) + 1


class FsTree:
    """files of a working copy (root = folder that contains src/, development/, tools/)."""

    def __init__(self, root):
        self.root = os.path.abspath(root)
        self.label = 'working tree'

    def read(self, rel):
        try:
            with open(os.path.join(self.root, rel), 'rb') as f:
                return f.read()
        except OSError:
            return None

    def list(self, rel):
        d = os.path.join(self.root, rel)
        try:
            return sorted(fn for fn in os.listdir(d) if os.path.isfile(os.path.join(d, fn)))
        except OSError:
            return []


class GitTree:
    """files of a git revision, read in memory with `git archive` (nothing is written to disk)."""

    def __init__(self, root, rev, paths=('src', 'development', 'tools/build_split.ps1'), fallback=None):
        import subprocess
        import tarfile
        import io
        self.root = os.path.abspath(root)
        self.label = 'git ' + rev
        self.files = {}
        self.fallback = fallback        # working-tree files used for development/*.json that the revision does not have yet
        r = subprocess.run(['git', '-C', self.root, 'archive', '--format=tar', rev] + list(paths), capture_output=True)
        if r.returncode != 0:
            raise RuntimeError('git archive %s failed: %s' % (rev, r.stderr.decode('utf-8', 'replace').strip()))
        with tarfile.open(fileobj=io.BytesIO(r.stdout)) as tf:
            for m in tf:
                if m.isfile():
                    self.files[m.name.replace('\\', '/')] = tf.extractfile(m).read()

    def read(self, rel):
        v = self.files.get(rel.replace('\\', '/'))
        if v is None and self.fallback is not None and rel.startswith('development/hook_'):
            v = self.fallback.read(rel)
        return v

    def list(self, rel):
        pre = rel.replace('\\', '/').rstrip('/') + '/'
        return sorted(n[len(pre):] for n in self.files if n.startswith(pre) and '/' not in n[len(pre):])


def as_tree(x):
    return x if hasattr(x, 'read') else FsTree(x)


def load_sources(tree):
    tree = as_tree(tree)
    out = {}
    texts = {}
    for fn in tree.list('src'):
        if fn.endswith(SRC_EXT):              # *.bak_* backups end with another extension and are skipped
            raw = tree.read('src/' + fn)
            if raw is not None:
                texts[fn] = raw.decode('utf-8', 'replace')
    for fn, text in texts.items():
        out[fn] = Src(fn, text)
    return out


def read_json(tree, rel, default=None):
    raw = as_tree(tree).read(rel)
    if raw is None:
        return default
    try:
        return json.loads(raw.decode('utf-8-sig'))
    except ValueError:
        return default


# ------------------------------------------------------------------ preprocessor
def _eval_cond(expr, defs):
    e = re.sub(r'defined\s*\(\s*(\w+)\s*\)|defined\s+(\w+)', lambda m: '1' if (m.group(1) or m.group(2)) in defs else '0', expr)
    e = e.replace('&&', ' and ').replace('||', ' or ')
    e = re.sub(r'!(?!=)', ' not ', e)

    def ident(m):
        w = m.group(0)
        if w in ('and', 'or', 'not'):
            return w
        v = defs.get(w)
        if v is not None and re.fullmatch(r'-?\d+', str(v).strip() or '0'):
            return str(int(str(v).strip() or '0'))
        return '0'
    e = re.sub(r'\b[A-Za-z_]\w*\b', ident, e)
    e = re.sub(r'(\d)[uUlL]+\b', r'\1', e)
    try:
        return bool(eval(e, {'__builtins__': {}}, {}))
    except Exception:
        return False


def active_lines(srcs, root_file, defines):
    """{file: set(active line numbers)} reachable from root_file with the given defines."""
    out = {}
    defs = {d: '1' for d in defines}
    pragma_seen = set()

    def proc(fn, depth):
        s = srcs.get(fn)
        if s is None or depth > 40:
            return
        if fn in pragma_seen:
            return
        act = out.setdefault(fn, set())
        stack = []          # (parent_active, taken, active)
        active = True
        cont = False
        for i, l in enumerate(s.lines, 1):
            t = l.lstrip()
            if cont:
                cont = t.rstrip().endswith('\\')
                continue
            if not t.startswith('#'):
                if active and t:
                    act.add(i)
                continue
            m = re.match(r'#\s*(\w+)\s*(.*)', t)
            if not m:
                continue
            d, rest = m.group(1), m.group(2).strip()
            if d in ('if', 'ifdef', 'ifndef'):
                if d == 'if':
                    c = _eval_cond(rest, defs)
                elif d == 'ifdef':
                    c = rest.split()[0] in defs if rest else False
                else:
                    c = rest.split()[0] not in defs if rest else True
                stack.append((active, c and active, c and active))
                active = active and c
            elif d == 'elif':
                if stack:
                    par, taken, _a = stack[-1]
                    c = (not taken) and par and _eval_cond(rest, defs)
                    stack[-1] = (par, taken or c, c)
                    active = c
            elif d == 'else':
                if stack:
                    par, taken, _a = stack[-1]
                    c = par and not taken
                    stack[-1] = (par, True, c)
                    active = c
            elif d == 'endif':
                if stack:
                    stack.pop()
                    active = stack[-1][2] if stack else True
            elif active:
                if d == 'define':
                    mm = re.match(r'(\w+)(\([^)]*\))?\s*(.*)', rest)
                    if mm:
                        defs[mm.group(1)] = '1' if mm.group(2) else (mm.group(3).strip() or '1')
                elif d == 'undef':
                    defs.pop(rest.split()[0] if rest else '', None)
                elif d == 'pragma' and rest.startswith('once'):
                    pragma_seen.add(fn)
                elif d == 'include':
                    mm = re.match(r'"([^"]+)"', rest)
                    if mm:
                        proc(os.path.basename(mm.group(1)), depth + 1)
            if t.rstrip().endswith('\\') and d == 'define':
                cont = True
    proc(root_file, 0)
    return out


def parse_flags(tree):
    raw = as_tree(tree).read('tools/build_split.ps1')
    if raw:
        m = re.search(r'\$taskFlags=@\(([^)]*)\)', raw.decode('utf-8', 'replace'))
        if m:
            fl = re.findall(r"'/D(\w+)'", m.group(1))
            if fl:
                return tuple(fl)
    return DEFAULT_FLAGS


def package_roots(srcs):
    """Feature packages (refactor stage 2, docs/PACKAGE_RULES.md 1.6): src/package_<id>.cpp is SAN14F_<id>.dll, built with the
    convenience flags (tools/build_split.ps1); the root defines SPLIT_PACKAGE itself."""
    return tuple(('SAN14F_' + fn[len('package_'):-len('.cpp')], fn, ()) for fn in sorted(srcs) if re.match(r'package_\w+\.cpp$', fn))


def unknown_roots(srcs, tree):
    """sources that build_split.ps1 compiles into a DLL and that neither DLL_ROOTS nor RETIRED_ROOTS names."""
    raw = as_tree(tree).read('tools/build_split.ps1')
    known = {rf for _d, rf, _e in DLL_ROOTS} | set(RETIRED_ROOTS)
    out = set()
    for line in (raw or b'').decode('utf-8', 'replace').splitlines():
        if not line.lstrip().startswith('#'):
            out |= {os.path.basename(x.replace('\\', '/')) for x in re.findall(r"Join-Path \$taskSrc '([^'*]+\.(?:cpp|c))'", line)} - known
    return sorted(out)


def compute_variants(srcs, tree, configs=(('NO_RUNTIME_LOG',), ('RUNTIME_COST_PROFILE',))):
    """{file: {dll: set(lines)}} united over the release and diagnostic configurations."""
    base = parse_flags(tree)
    res = {}
    for dll, rf, extra in DLL_ROOTS + package_roots(srcs):
        if rf not in srcs:
            continue
        flags = base if dll in ('convenience', 'combat', 'ccz', 'layout', 'editor', 'host') or dll.startswith('SAN14F_') else ()
        for cfg in configs:
            al = active_lines(srcs, rf, tuple(flags) + tuple(extra) + cfg)
            for fn, ls in al.items():
                res.setdefault(fn, {}).setdefault(dll, set()).update(ls)
    return res


# ------------------------------------------------------------------ generic parsing helpers
_SPECIAL = {}


def match_close(text, i, open_c, close_c):
    """index of the bracket closing text[i]==open_c (strings skipped); -1 if none."""
    pat = _SPECIAL.get((open_c, close_c))
    if pat is None:
        pat = _SPECIAL[(open_c, close_c)] = re.compile('["\'\\\\' + re.escape(open_c) + re.escape(close_c) + ']')
    depth = 0
    n = len(text)
    pos = i
    while True:
        m = pat.search(text, pos)
        if not m:
            return -1
        c = m.group(0)
        j = m.start()
        if c == '"' or c == "'":
            k = j + 1
            while k < n and text[k] != c:
                k += 2 if text[k] == '\\' else 1
            pos = k + 1
            continue
        if c == '\\':
            pos = j + 2
            continue
        if c == open_c:
            depth += 1
        else:
            depth -= 1
            if depth == 0:
                return j
        pos = j + 1


def split_top(s):
    """split on top-level commas ((), {}, [] and strings respected)."""
    out, depth, cur, i, n = [], 0, [], 0, len(s)
    while i < n:
        c = s[i]
        if c == '"':
            j = i + 1
            while j < n and s[j] != '"':
                j += 2 if s[j] == '\\' else 1
            cur.append(s[i:j + 1])
            i = j + 1
            continue
        if c in '({[':
            depth += 1
        elif c in ')}]':
            depth -= 1
        if c == ',' and depth == 0:
            out.append(''.join(cur).strip())
            cur = []
        else:
            cur.append(c)
        i += 1
    last = ''.join(cur).strip()
    if last or out:
        out.append(last)
    return out


class GaTable:
    """game_addresses_data.inl: GA id -> RVA per build (0 = unresolved), observers."""

    def __init__(self, srcs):
        self.ok = False
        self.index, self.vals, self.builds, self.observers = {}, {}, [], []
        s = srcs.get('game_addresses_data.inl')
        if not s:
            return
        t = s.text
        m = re.search(r'enum\s+GaId\s*:\s*unsigned\s*\{(.*?)\}\s*;', t, re.S)
        if not m:
            m = re.search(r'enum\s+GaId[^{]*\{(.*?)\}\s*;?', t, re.S)
        if m:
            for name, num in re.findall(r'(GA_\w+?)\s*=\s*(\d+)', m.group(1)):
                if name != 'GA_COUNT':
                    self.index[name] = int(num)
        for m in re.finditer(r'ga_val_(\w+)\s*\[[^\]]*\]\s*=\s*\{(.*?)\}\s*;', t, re.S):
            self.builds.append(m.group(1))
            self.vals[m.group(1)] = [int(x, 16) for x in re.findall(r'0[xX]([0-9A-Fa-f]+)', m.group(2))]
        for m in re.finditer(r'\{\{((?:0[xX][0-9A-Fa-f]+,?)+)\},(\d+),\{([^}]*)\}\}', t[t.find('ga_observers'):] if 'ga_observers' in t else ''):
            self.observers.append({'rva': [int(x, 16) for x in re.findall(r'0[xX]([0-9A-Fa-f]+)', m.group(1))], 'len': int(m.group(2)),
                                   'bytes': [int(x, 16) for x in re.findall(r'0[xX]([0-9A-Fa-f]+)', m.group(3))]})
        self.ok = bool(self.index and self.builds)

    def rva(self, ga, build):
        i = self.index.get(ga)
        v = self.vals.get(build)
        if i is None or v is None or i >= len(v):
            return None
        return v[i] or None

    def hexid(self, ga):
        return ga[3:] if ga and ga.startswith('GA_') else None


GA_RE = re.compile(r'^GA\(\s*(GA_\w+)\s*\)\s*(?:\+\s*(0[xX][0-9A-Fa-f]+|\d+))?$')


def block_depths(t):
    """[(offset, function/block depth after the brace)] ignoring namespace braces."""
    out, stack = [], []
    for m in re.finditer(r'[{}]', t):
        if m.group(0) == '{':
            stack.append('ns' if re.search(r'\bnamespace\s*\w*\s*$|extern\s*"C"\s*$', t[max(0, m.start() - 60):m.start()]) else 'blk')
        elif stack:
            stack.pop()
        out.append((m.start(), sum(1 for x in stack if x == 'blk')))
    return out


def braces_at(depths, off):
    lo, hi = 0, len(depths)
    while lo < hi:
        mid = (lo + hi) // 2
        if depths[mid][0] < off:
            lo = mid + 1
        else:
            hi = mid
    return depths[lo - 1][1] if lo else 0


FUNC_DEF = re.compile(r'^(?!(?:if|for|while|switch|else|return|namespace|struct|using|do|catch)\b)(?:template[^\n]*?>\s*)?[A-Za-z_\[]'
                      r'[^\n;={}()]*?\b(\w+)\s*\([^;{}]*\)\s*(?:const\s*)?(?:noexcept\s*)?(?:->\s*\w+\s*)?\{', re.M)


def function_at(s, off):
    """name of the function (defined at column 0) that contains offset `off` of the source `s`; '' outside."""
    if not hasattr(s, 'funcs'):
        s.funcs = [(m.start(), m.group(1)) for m in FUNC_DEF.finditer(s.text)]
    i = bisect.bisect_right(s.funcs, (off, '\uffff')) - 1
    return s.funcs[i][1] if i >= 0 else ''


def scope_end(s, off):
    """offset of the brace that closes the innermost block around `off` (end of the text at file scope)."""
    if not hasattr(s, 'blocks'):
        stack, s.blocks = [], []
        for m in re.finditer(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[{}]', s.text):
            if m.group(0) == '{':
                stack.append(m.start())
            elif m.group(0) == '}' and stack:
                s.blocks.append((stack.pop(), m.start()))
        s.blocks.sort()
    best = len(s.text)
    for a, b in s.blocks:
        if a >= off:
            break
        if b > off:
            best = b                    # sorted by start: a later one that still contains off is an inner one
    return best


def hidden_between(s, name, lo, off):
    """True when the function around `off` declares `name` itself after offset `lo`: a parameter, a loop variable or a local that is no
    readable definition. The name then does not mean the definition at `lo` (-1: one of another file) and only the code knows its value."""
    scope_end(s, off)                       # builds s.blocks
    param = re.compile(r'[(,]\s*(?:const\s+)?[\w:<>]+[\s*&]+(?:\(\s*[&*]\s*)?%s\s*[,):=\[]' % re.escape(name))
    local = re.compile(r'(?<![\w.>])(?!(?:return|else|case|goto|new|delete|throw|and|or|not)\b)[\w:]+(?:<[^;{}<>]*>)?[\s*&]+%s\s*(?:=(?!=)|;|\{|\[[^\]]*\]\s*[={;])'
                       % re.escape(name))
    for a, b in s.blocks:
        if a >= off:
            break
        if b <= off:
            continue
        head = s.text[max(s.text.rfind(c, 0, a) for c in ';{}') + 1:a]
        if a > lo and param.search(head):
            return True
        if '(' in head and any(m.start() > lo + 1 and scope_end(s, m.start()) >= off for m in local.finditer(s.text, a, off)):
            return True                     # inside a function (a namespace has no parenthesis in its header)
    return False


GA_USE = re.compile(r'GA\(\s*GA_\w+\s*\)(?:\s*\+\s*(?:0[xX][0-9A-Fa-f]+|\d+))?\s*[;,)]')
LOOKBACK = re.compile(r'(\w+)\s*=\s*$')


class Resolver:
    """resolves address expressions to (GA id, addend) with file constants, constant arrays and table rows (tables are parsed lazily)."""

    SKIP = ('game_addresses_data.inl', 'game_addresses_gates.inl')

    def __init__(self, srcs):
        self.srcs = srcs
        self.consts = {}     # name -> {file: expr}
        self.raw = {}        # name -> {file: (type, body text)}
        self.structs = {}    # type -> {file: [field names]}
        self._sizes = {}     # lazily: array name -> declared size, '=name' -> integer constant
        self.scoped = set()  # (name, file) of constants defined outside any function body (namespace/global scope)
        self._rows = {}
        self._scan()

    def _scan(self):
        for fn, s in self.srcs.items():
            if fn in self.SKIP:
                continue
            t = s.text
            braces = None
            if 'GA(' in t:
                for m in GA_USE.finditer(t):
                    pm = LOOKBACK.search(t, max(0, m.start() - 70), m.start())
                    if not pm:
                        continue
                    name = pm.group(1)
                    self.consts.setdefault(name, {}).setdefault(fn, []).append((pm.start(1), re.sub(r'\s+', '', m.group(0)[:-1])))
                    if braces is None:
                        braces = block_depths(t)
                    if braces_at(braces, pm.start(1)) == 0:
                        self.scoped.add((name, fn))
            for m in re.finditer(r'\b(\w+)\s*((?:\[[^\]]*\])+)\s*=\s*\{', t):
                name = m.group(1)
                ob = m.end() - 1
                pre = t[max(0, m.start() - 80):m.start()]
                tm = re.search(r'(\w+)\s*$', pre.rstrip())
                self.raw.setdefault(name, {}).setdefault(fn, []).append((tm.group(1) if tm else '', ob))       # body is cut lazily (rows_of)
            for m in re.finditer(r'\bstruct\s+(\w+)\s*\{([^{}]*)\}', t):
                names = []
                for decl in m.group(2).split(';'):
                    for part in decl.split(','):
                        mm = re.search(r'(\w+)\s*(?:\[[^\]]*\])?\s*$', part.strip())
                        if mm and part.strip():
                            names.append(mm.group(1))
                if names:
                    self.structs.setdefault(m.group(1), {})[fn] = names

    def size_of(self, key):
        """declared array size of `name` or integer value of `=name` (searched on demand)."""
        if key in self._sizes:
            return self._sizes[key]
        name = key.lstrip('=')
        pat = re.compile(r'\b%s\s*=\s*(\d+)\s*[;,]' % re.escape(name)) if key.startswith('=') else re.compile(r'\b%s\s*\[\s*(\d+)\s*\]' % re.escape(name))
        val = None
        for fn, s in self.srcs.items():
            if fn in self.SKIP or name not in s.text:
                continue
            m = pat.search(s.text)
            if m:
                val = int(m.group(1))
                break
        self._sizes[key] = val
        return val

    def definition(self, name, fn, off=None, contains=None, strict=False):
        """(type, offset of the opening brace) of the array `name` of file fn that is visible at `off` (nearest one before it); with
        several definitions and none visible -> None, never a guess. strict: also a single one must be visible (a name read from code; a
        table named in hook_sites.json may stand in the caller of the function that writes)."""
        defs = self.raw.get(name, {}).get(fn, [])
        if contains:
            s = self.srcs[fn].text
            defs = [d for d in defs if contains in s[d[1]:match_close(s, d[1], '{', '}') + 1]]
        elif off is not None and (strict or len(defs) > 1):
            defs = [d for d in defs if d[1] < off <= scope_end(self.srcs[fn], d[1])][-1:]
        return defs[0] if len(defs) == 1 else None

    def rows_of(self, name, fn, off=None, contains=None):
        d = self.definition(name, fn, off, contains)
        if d is None:
            return '', []
        typ, ob = d
        key = (name, fn, ob)
        if key not in self._rows:
            t = self.srcs[fn].text
            cb = match_close(t, ob, '{', '}')
            body = t[ob + 1:cb] if cb > 0 else ''
            # a generated table lives in an included file (base_ext_sites.inl); other preprocessor lines inside a table are no rows
            body = re.sub(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"[^\n]*$', lambda m: self.srcs[os.path.basename(m.group(1))].text
                          if os.path.basename(m.group(1)) in self.srcs else m.group(0), body, flags=re.M)
            body = re.sub(r'^[ \t]*#[ \t]*(?:if|ifdef|ifndef|else|elif|endif)\b[^\n]*$', '', body, flags=re.M)
            rows = []
            for p in split_top(body):
                p = p.strip()
                if p.startswith('{') and p.endswith('}'):
                    rows.append([re.sub(r'\s+', ' ', x).strip() for x in split_top(p[1:-1])])
                elif p:
                    rows.append([re.sub(r'\s+', ' ', p)])
            self._rows[key] = (typ, rows)
        return self._rows[key]

    def _pick(self, store, name, fn):
        d = store.get(name)
        if not d:
            return None
        if fn in d:
            return fn
        if len(d) == 1:
            return next(iter(d))
        return None

    def hides(self, name, fn, k, off):
        """the function around `off` (file fn) declares `name` itself, so the array of file k is not meant"""
        if off is None:
            return False
        d = self.definition(name, k, off, strict=True) if k == fn else None
        return d is None and k == fn or hidden_between(self.srcs[fn], name, d[1] if d else -1, off)

    def array(self, name, fn, off=None):
        k = self._pick(self.raw, name, fn)
        if k is None:
            return None
        if self.hides(name, fn, k, off):
            return None
        typ, rows = self.rows_of(name, k, off if k == fn else None)
        if rows and all(len(r) == 1 for r in rows):
            return [r[0].replace(' ', '') for r in rows], k
        return None

    def const_expr(self, name, fn, off, qualified=False):
        d = self.consts.get(name)
        if not d:
            return None
        if fn in d:
            lst = d[fn]
            best = None
            bo = 0
            for o, e in lst:
                if off is None or (o <= off and off <= scope_end(self.srcs[fn], o)):      # a local of another function is not this name
                    best, bo = e, o
            if best is None:
                return lst[0][1] if off is None else None
            if off is not None and re.search(r'\b%s\s*=(?!=)' % re.escape(name), self.srcs[fn].text[bo + len(name) + 1:off]):
                return None                 # re-assigned with something else before the use
            if off is not None and hidden_between(self.srcs[fn], name, bo + len(name), off):
                return None                 # a parameter or local of the same name hides it
            return best
        if off is not None and not qualified and hidden_between(self.srcs[fn], name, -1, off):
            return None
        if not qualified:
            d = {f2: lst for f2, lst in d.items() if (name, f2) in self.scoped}   # local variables (site, rva, entry...) never resolve across files
        exprs = {e for lst in d.values() for _o, e in lst}
        return next(iter(exprs)) if len(exprs) == 1 else None

    def eval(self, expr, fn, off=None):
        """-> (ga_id, addend) or None. off: source offset of the use (nearest preceding assignment of a local name wins)."""
        e = re.sub(r'\s+', '', expr or '')
        e = re.sub(r'^\(+(?=GA\()', '', e)
        m = re.match(r'^GA\((GA_\w+)\)\?(GA\(\1\)(?:\+\w+)?):0[uU]?$', e)       # GA(X)?GA(X)+0xB0:0u
        e = re.sub(r'(?<=[0-9A-Fa-f])[uU]$', '', m.group(2) if m else e)
        m = GA_RE.match(e)
        if m:
            return m.group(1), int(m.group(2), 0) if m.group(2) else 0
        m = re.match(r'^(?:\w+::)*(\w+)(?:\[(\d+)\])?(?:\+(0[xX][0-9A-Fa-f]+|\d+))?$', e)
        if m:
            name, idx, add = m.group(1), m.group(2), m.group(3)
            extra = int(add, 0) if add else 0
            if idx is not None:
                arr = self.array(name, fn, off)
                if arr and int(idx) < len(arr[0]):
                    r = self.eval(arr[0][int(idx)], arr[1], off if arr[1] == fn else None)
                    return (r[0], r[1] + extra) if r else None
                return None
            ce = self.const_expr(name, fn, off, '::' in e)
            if ce:
                r = self.eval(ce, fn)
                return (r[0], r[1] + extra) if r else None
            if re.fullmatch(r'GA_\w+', name):
                return name, extra
        return None

    def table(self, name, fn, off=None, contains=None):
        """(type, rows, defining file) of the table: the one of fn, else the only one there is."""
        k = self._pick(self.raw, name, fn)
        if k is None:
            return None
        typ, rows = self.rows_of(name, k, off if k == fn else None, contains)       # named by a binding: may be the table of a caller
        return (typ, rows, k) if rows else None

    def field_index(self, typ, field, fn):
        if isinstance(field, int):
            return field
        d = self.structs.get(typ) or {}
        names = d.get(fn) or (list(d.values())[0] if d else None)
        if names and field in names:
            return names.index(field)
        return None


# ------------------------------------------------------------------ call extraction
CALL_RE = re.compile(r'(?<![\w.>])(' + '|'.join(re.escape(c) for c in sorted(PATCH_CALLS, key=len, reverse=True)) + r')\s*\(')
KIND_OF = {'layout_client::vt_for': 'vt', 'layout_client::vt': 'vt', 'layout_client::call': 'call', 'layout_client::jump': 'jump', 'layout_client::block': 'block',
           'layout_client::span': 'span', 'layout_client::bytes': 'bytes', 'patch_pointer': 'vt', 'ROUTE_VT': 'vt',
           'call_prepare': 'call', 'replace_code16': 'block', 'modpack_write': 'bytes', 'prepare_bytes': 'bytes',
           'hook_abs_slot': 'com'}


def owner_label(fn, text_before, aliases):
    stem = fn
    stem = re.sub(r'\.(inl|cpp|h|c)$', '', stem)
    stem = re.sub(r'^native_', '', stem)
    stem = re.sub(r'_links?$', '', stem)
    if stem in aliases:
        return aliases[stem]
    if fn in ('native_adapter.cpp', 'native_split_install.inl', 'native_core.inl', 'native_patch_core.inl'):
        return 'adapter'        # shared core of both gameplay DLLs (and, since 2026-11-16, of every unit): one owner label
    return stem


def find_calls(srcs, variants, aliases, wrappers):
    """raw patch calls: [dict(file,line,call,args,owner,dlls)]"""
    out = []
    names = list(PATCH_CALLS)
    for w in wrappers:
        names.append(w['name'])
    pat = re.compile(r'(?<![\w.>])(' + '|'.join(re.escape(c) for c in sorted(names, key=len, reverse=True)) + r')\s*\(')
    for fn, s in srcs.items():
        t = s.text
        for m in pat.finditer(t):
            call = m.group(1)
            # skip declarations/definitions/macros: preceded by a type word
            pre = t[max(0, m.start() - 40):m.start()]
            pm = re.search(r'([\w:]+)\s*[*&]*\s*$', pre)
            if pm and pm.group(1) in TYPE_WORDS:
                continue
            if re.search(r'#\s*define\s+$', pre):
                continue
            op = m.end() - 1
            cp = match_close(t, op, '(', ')')
            if cp < 0:
                continue
            args = split_top(t[op + 1:cp])
            # a definition has a '{' right after ')' (function body) - skip
            after = t[cp + 1:cp + 6].lstrip()
            if after.startswith('{') and re.search(r'\b(bool|void|int|static)\b', pre):
                continue
            line = s.line_of(m.start())
            dlls = sorted(d for d, ls in variants.get(fn, {}).items() if line in ls)
            out.append({'file': fn, 'line': line, 'call': call, 'args': [re.sub(r'\s+', ' ', a) for a in args],
                        'owner': owner_label(fn, t[:m.start()], aliases), 'dlls': dlls, 'off': m.start()})
    return out


API_USE = re.compile(r'(?:->|\.)\s*hook_(vtable|call|jump|block|span|bytes)\b')


def find_api_uses(srcs, variants):
    """every use of a hook function of San14LayoutApiV1 outside the manager: (calls like find_calls, uses that are neither a call nor
    a null check). `(jump?api->hook_jump:api->hook_call)(...)` is one call named 'api::jump|api::call'."""
    calls, odd = [], []
    for fn, s in srcs.items():
        t = s.text
        if 'hook_' not in t:
            continue
        carried = ''
        for m in API_USE.finditer(t):
            line = s.line_of(m.start())
            dlls = sorted(d for d, ls in variants.get(fn, {}).items() if line in ls)
            name, rest = 'api::' + m.group(1), t[m.end():m.end() + 200]
            before = re.sub(r'[\w.]+(?:\s*\(\s*\))?$', '', t[max(0, m.start() - 80):m.start()]).rstrip()
            if re.match(r'\s*:\s*\w+(?:->|\.)hook_\w+\s*\)\s*\(', rest):
                carried = name + '|'
                continue
            am = re.match(r'\s*\)?\s*\(' if carried else r'\s*\(', rest)
            if not am:
                if not (before.endswith('!') or re.match(r'\s*(?:&&|\|\|)', rest) or
                        (before.endswith(('&&', '||', 'if(')) and re.match(r'\s*\)', rest))):
                    odd.append({'file': fn, 'line': line, 'call': name, 'arg': '(used as a value)', 'dlls': dlls})
                continue
            op = m.end() + am.end() - 1
            cp = match_close(t, op, '(', ')')
            args = [re.sub(r'\s+', ' ', a) for a in split_top(t[op + 1:cp])] if cp > 0 else []
            calls.append({'file': fn, 'line': line, 'call': carried + name, 'args': args, 'owner': None, 'dlls': dlls, 'off': m.start()})
            carried = ''
    return calls, odd


def string_const(srcs, name, fn):
    """value of `const char *const NAME="..."` (this file first, else the only definition of the sources)."""
    pat = re.compile(r'\*\s*(?:const\s+)?%s\s*=\s*"(\w+)"' % re.escape(name))
    m = pat.search(srcs[fn].text)
    if m:
        return m.group(1)
    vals = {v for s in srcs.values() if name in s.text for v in pat.findall(s.text)}
    return vals.pop() if len(vals) == 1 else None


def api_flags(expr, s, off):
    """LAYOUT_* names of a flags argument (literal, or the nearest `name=LAYOUT_..` before it); None = not readable."""
    e = expr.strip()
    if e == '0':
        return []
    if re.fullmatch(r'[a-z]\w*', e):
        ds = list(re.finditer(r'\b%s\s*=\s*([^;,]+)[;,]' % re.escape(e), s.text[:off]))
        if not ds:
            return None
        e = ds[-1].group(1).strip()
    if not re.fullmatch(r'LAYOUT_\w+(?:\s*\|\s*LAYOUT_\w+)*', e):
        return None
    return sorted(flag_set(e, {}))


def byte_list(expr):
    """bytes of "\\x83..." or {0x83,..}; None when it is something else."""
    e = (expr or '').strip()
    if e.startswith('"'):
        return [int(x, 16) for x in re.findall(r'\\x([0-9A-Fa-f]{2})', e)] or None
    if e.startswith('{') and re.fullmatch(r'\{(?:\s*(?:0[xX][0-9A-Fa-f]+|\d+)\s*,?)+\}', e):
        return [int(x, 0) for x in re.findall(r'0[xX][0-9A-Fa-f]+|\d+', e)]
    return None


# Anything that can put bytes over the game's code or a table of function pointers: a request for writable protection (not in
# VirtualAlloc / a file mapping), the 16-byte swap, WriteProcessMemory, a pointer swap at a place that is not a variable of ours.
RAW_WRITE = re.compile(r'\bPAGE_(?:EXECUTE_)?(?:READWRITE|WRITECOPY)\b|\b_?InterlockedCompareExchange128\b|\bWriteProcessMemory\b|'
                       r'\bNtProtectVirtualMemory\b|\b_?Interlocked(?:Compare)?ExchangePointer\s*\(')


def raw_writers(srcs, variants):
    """{(file, function): {'writes': number of uses, 'line': first line, 'dlls': [...]}} of the active code."""
    out = {}
    for fn, s in srcs.items():
        if fn.startswith('game_addresses'):
            continue
        t = s.text
        for m in RAW_WRITE.finditer(t):
            line = s.line_of(m.start())
            dlls = {d for d, ls in variants.get(fn, {}).items() if line in ls}
            if not dlls:
                continue
            k = m.group(0)
            if k.startswith('PAGE'):
                pre = t[max(0, m.start() - 400):m.start()]
                seg = pre[max(pre.rfind(';'), pre.rfind('{')) + 1:]
                if re.search(r'(?:VirtualAlloc|CreateFileMapping\w*)\s*\([^;]*$', seg) and 'VirtualProtect' not in seg:
                    continue
            elif 'Pointer' in k:
                a = split_top(t[m.end():match_close(t, m.end() - 1, '(', ')')])[0].replace(' ', '')
                if re.match(r'(?:(?:static|reinterpret)_cast<[^>]*>\()?&', a):
                    continue
            e = out.setdefault((fn, function_at(s, m.start())), {'writes': 0, 'line': line, 'dlls': set()})
            e['writes'] += 1
            e['dlls'] |= dlls
    return out


# ------------------------------------------------------------------ registry & patch rows
def flag_set(expr, symbols):
    out = set()
    for tok in re.split(r'[|\s]+', expr.strip()):
        if not tok:
            continue
        if tok.startswith('LAYOUT_'):
            out.add(tok[7:])
        elif tok in symbols:
            out |= symbols[tok]
    return out


def parse_registry(srcs, variants):
    """layout_registry.h -> dict(rows, patch_rows, traits9, blocked, file, symbols)."""
    res = {'rows': [], 'patch_rows': [], 'traits9': [], 'blocked': [], 'present': False}
    s = srcs.get('layout_registry.h')
    if not s:
        return res
    res['present'] = True
    t = s.text
    sym = {}
    m = re.search(r'enum\s*:\s*uint32_t\s*\{(.*?)\};', t, re.S)
    if m:
        for name, expr in re.findall(r'(\bLF_\w+)\s*=\s*([^,\n]+)', m.group(1)):
            sym[name] = flag_set(expr.split('//')[0], sym)
    for m in re.finditer(r'\{\s*"(\w+)"\s*,\s*LR_(VT|CALL|JUMP)\s*,\s*GA\(\s*(GA_\w+)\s*\)\s*,\s*GA\(\s*(GA_\w+)\s*\)\s*,\s*([\w|:\s]+?)\s*\}', t):
        res['rows'].append({'owner': m.group(1), 'kind': {'VT': 'vt', 'CALL': 'call', 'JUMP': 'jump'}[m.group(2)], 'ga': m.group(3),
                            'orig': m.group(4), 'flags': sorted(flag_set(m.group(5), sym)), 'line': s.line_of(m.start())})
    expects = {}
    for m in re.finditer(r'static\s+const\s+uint8_t\s+(\w+)\s*\[[^\]]*\]\s*=\s*\{([^}]*)\}', t):
        expects[m.group(1)] = [int(x, 16) for x in re.findall(r'0[xX]([0-9A-Fa-f]{1,2})', m.group(2))]
    for m in re.finditer(r'LayoutPatchRow\s+(\w+)\s*=\s*\{\s*"(\w+)"\s*,\s*GA\(\s*(GA_\w+)\s*\)\s*,\s*(\d+)\s*,\s*([\w|\s]+?)\s*\}', t):
        name = m.group(1)
        stem = re.sub(r'_(row|span)$', '', name)
        res['patch_rows'].append({'var': name, 'owner': m.group(2), 'ga': m.group(3), 'len': int(m.group(4)),
                                  'flags': sorted(flag_set(m.group(5), sym)), 'expect': expects.get(stem + '_expect'),
                                  'kind': 'span' if name.endswith('span') else 'block', 'line': s.line_of(m.start())})
    m = re.search(r'layout_traits9_sites\s*\[\]\s*=\s*\{(.*?)\};', t, re.S)
    if m:
        for mm in re.finditer(r'\{\s*LP_(SPAN|BYTES)\s*,\s*GA\(\s*(GA_\w+)\s*\)\s*,\s*(\d+)\s*\}', m.group(1)):
            res['traits9'].append({'owner': 'traits9', 'kind': mm.group(1).lower(), 'ga': mm.group(2), 'len': int(mm.group(3)),
                                   'flags': sorted(sym.get('LF_Y', {'YIELD_IF_PEER', 'ALL_OR_NONE'})), 'line': s.line_of(m.start())})
    m = re.search(r'layout_blocked_entries\s*\[\]\s*=\s*\{(.*?)\};', t, re.S)
    if m:
        res['blocked'] = re.findall(r'GA\(\s*(GA_\w+)\s*\)', m.group(1))
    return res


def parse_core(srcs):
    res = {'blocked': [], 'max_hooks': None, 'max_handles': None, 'peer_owners': [], 'present': False}
    s = srcs.get('native_layout_core.inl')
    if s:
        res['present'] = True
        m = re.search(r'blocked_entries\s*\[\]\s*=\s*\{(.*?)\};', s.text, re.S)
        if m:
            res['blocked'] = re.findall(r'GA\(\s*(GA_\w+)\s*\)', m.group(1))
        m = re.search(r'kMaxHooks\s*=\s*(\d+)', s.text)
        res['max_hooks'] = int(m.group(1)) if m else None
        m = re.search(r'peer_rules\s*\[\]\s*=\s*\{(.*?)\n\};', s.text, re.S)
        if m:
            res['peer_owners'] = sorted(set(re.findall(r'\{\s*"(\w+)"\s*,\s*\d+\s*,', m.group(1))))
    c = srcs.get('native_layout_client.inl')
    if c:
        m = re.search(r'kMaxHandles\s*=\s*(\d+)', c.text)
        res['max_handles'] = int(m.group(1)) if m else None
    return res


def parse_split_pointers(srcs, variants, res, ga):
    """split_pointers rows (#ifdef SPLIT_COMBAT aware) -> list of row dicts. The rows are generated (W5): src/module_pointers.inl."""
    s = srcs.get('module_pointers.inl')
    out = []
    if not s:
        return out
    m = re.search(r'split_pointers\s*\[\]\s*=\s*\{', s.text)
    if not m:
        return out
    ob = m.end() - 1
    cb = match_close(s.text, ob, '{', '}')
    base = s.line_of(ob)
    for i in range(base, s.line_of(cb) + 1):
        l = s.lines[i - 1]
        mm = re.match(r'\s*\{\s*(.+?)\s*\}\s*,?\s*$', l)
        if not mm:
            continue
        cols = split_top(mm.group(1))
        if len(cols) < 3:
            continue
        dlls = sorted(d for d, ls in variants.get('module_pointers.inl', {}).items() if i in ls)
        rep = re.search(r'&\s*([\w:]+)', cols[2])
        out.append({'slot': cols[0], 'original': cols[1], 'replacement': rep.group(1) if rep else cols[2],
                    'owner_enum': cols[3] if len(cols) > 3 else 'kPointerShared', 'next': cols[4].lstrip('&') if len(cols) > 4 else None,
                    'line': i, 'dlls': dlls})
    return out


# ------------------------------------------------------------------ site building
ADDR_ARG = {'prepare_link': 1, 'prepare_bytes': 1, 'call_prepare': 1, 'patch_pointer': 0, 'ROUTE_VT': 0, 'replace_code16': 0,
            'modpack_write': 0, 'layout_client::vt_for': 1, 'layout_client::vt': 0, 'layout_client::call': 0, 'layout_client::jump': 0,
            'layout_client::block': 1, 'layout_client::span': 1, 'layout_client::bytes': 1, 'add_hook': 2}
LEN_ARG = {'prepare_bytes': 2, 'modpack_write': 3, 'layout_client::block': 3, 'layout_client::span': 3, 'layout_client::bytes': 4,
           'add_hook': 7}
ADD_HOOK_KIND = {'kVtable': 'vt', 'kCall': 'call', 'kBlock': 'block', 'kAbsSlot': 'com'}
DIRECT_GUARD = {'add_hook': 'layout-original', 'patch_pointer': 'exact', 'ROUTE_VT': 'exact', 'modpack_write': 'exact', 'replace_code16': 'exact', 'call_prepare': 'opcode'}
BIND_KIND = {'call5': 'call', 'jmp5': 'jump', 'slot8': 'vt', 'bytes': 'bytes'}


def norm_stem(fn):
    stem = re.sub(r'\.(inl|cpp|h|c)$', '', fn)
    stem = re.sub(r'^native_', '', stem)
    return re.sub(r'_(links?|save|profile|policy|ui|settings|api)$', '', stem)


def resolve_len(expr, fn, rs):
    if expr is None:
        return None
    e = expr.strip()
    if re.fullmatch(r'\d+|0[xX][0-9A-Fa-f]+', e):
        return int(e, 0)
    m = re.fullmatch(r'sizeof\s*\(\s*(?:\w+::)*(\w+)\s*\)', e)
    if m:
        arr = rs.array(m.group(1), fn)
        if arr:
            return len(arr[0])
        return rs.size_of(m.group(1))
    m = re.fullmatch(r'(?:\w+::)*(\w+)', e)
    if m:
        return rs.size_of('=' + m.group(1))
    return None


class Map:
    def __init__(self):
        self.sites = []
        self.registrations = []     # layout_client registrations
        self.unresolved = []        # calls whose address could not be read
        self.problems = []          # other gaps of the closed world (text)
        self.table_rows = {}        # (table, file, offset) -> [rows, set(read rows), excused]
        self.meta = {}

    def add(self, **kw):
        kw['id'] = 'S%04d' % (len(self.sites) + 1)
        self.sites.append(kw)
        return kw


def canon_key(ga, ga_id, add):  # noqa
    """GA id of (id + addend) when the table has it (GA ids are old-build RVAs), else 'GA_X+N'."""
    if not ga_id or not add:
        return ga_id
    c = 'GA_%X' % (int(ga_id[3:], 16) + add)
    return c if c in ga.index else '%s+%d' % (ga_id, add)


def rvas_for(ga, ga_id, add):
    d = {}
    for b in ga.builds:
        r = ga.rva(ga_id, b) if ga_id else None
        d[b] = (r + add) if r is not None else None
    return d


def build_map(root):
    tree = as_tree(root)
    root = tree.root
    srcs = load_sources(tree)
    variants = compute_variants(srcs, tree)
    released = compute_variants(srcs, tree, (('NO_RUNTIME_LOG',),))
    ga = GaTable(srcs)
    reg = parse_registry(srcs, variants)
    core = parse_core(srcs)
    hs = read_json(tree, 'development/hook_sites.json', {}) or {}
    aliases = hs.get('owner_aliases', {})
    wrappers = hs.get('wrappers', [])
    rs = Resolver(srcs)
    mp = Map()
    mp.meta = {'root': root, 'tree': tree.label, 'builds': ga.builds, 'src_files': len(srcs), 'ga_ok': ga.ok, 'registry': reg['present'],
               'max_hooks': core['max_hooks'], 'max_handles': core['max_handles'], 'peer_owners': core['peer_owners'],
               'blocked_registry': reg['blocked'], 'blocked_core': core['blocked']}
    mp.ga, mp.reg, mp.core, mp.srcs, mp.variants, mp.resolver, mp.hook_sites, mp.tree = ga, reg, core, srcs, variants, rs, hs, tree
    rowmap = {r['ga']: r for r in reg['rows']}
    rowvar = {p['var']: p for p in reg['patch_rows']}

    def new_site(kind, ga_id, add, length, owner, dll, via, src, **kw):
        key = canon_key(ga, ga_id, add) if ga_id else kw.pop('key', None)
        f, _c, ln = src[4:].partition(':')
        if f != 'layout_registry.h' and any(int(ln) in ls for ls in variants.get(f, {}).values()) and \
                not any(int(ln) in ls for ls in released.get(f, {}).values()):
            kw['diag'] = True                   # only in the diagnostic build: a player's game does not have this hook
        return mp.add(kind=kind, ga=ga_id, add=add, key=key, rva=rvas_for(ga, ga_id, add), len=length, owner=owner, feature='',
                      dll=dll, via=via, src=src, **kw)

    # --- registry rows (the Layout manager writes them)
    for r in reg['rows']:
        new_site(r['kind'], r['ga'], 0, 8 if r['kind'] == 'vt' else 5, r['owner'], 'layout', 'layout', 'src/layout_registry.h:%d' % r['line'],
                 original={'ga': r['orig'], 'rva': rvas_for(ga, r['orig'], 0)}, flags=r['flags'], guard='layout-original',
                 method='layout_rows', snap=False, variant='layout')
    for p in reg['patch_rows']:
        new_site(p['kind'], p['ga'], 0, p['len'], p['owner'], 'layout', 'layout', 'src/layout_registry.h:%d' % p['line'],
                 flags=p['flags'], guard='exact', expect=p['expect'], method='layout_patch_row', snap=False, variant='layout')
    for p in reg['traits9']:
        new_site(p['kind'], p['ga'], 0, p['len'], p['owner'], 'layout', 'layout', 'src/layout_registry.h:%d' % p['line'],
                 flags=p['flags'], guard='layout-original', method='layout_traits9_sites', snap=False, variant='layout')

    # --- split_pointers table
    for r in parse_split_pointers(srcs, variants, reg, ga):
        sl = rs.eval(r['slot'], 'native_split_install.inl')
        og = rs.eval(r['original'], 'native_split_install.inl')
        if not sl:
            mp.unresolved.append({'file': 'module_pointers.inl', 'line': r['line'], 'call': 'split_pointers', 'arg': r['slot']})
            continue
        row = rowmap.get(sl[0])
        owner = row['owner'] if row else None
        if owner is None:
            ns = r['replacement'].split('::')
            owner = ns[0] if len(ns) > 1 else ('combat_ai:' if 'combat' in r['dlls'] else 'shared:') + r['replacement']
        if r['next']:
            mp.registrations.append({'file': 'module_pointers.inl', 'line': r['line'], 'ga': sl[0], 'add': sl[1], 'key': canon_key(ga, sl[0], sl[1]), 'dlls': ['convenience'],
                                     'kind': 'vt', 'via': 'split_pointers', 'orig': og[0] if og else None})
        else:
            for d in (r['dlls'] or ['unreached']):
                new_site('vt', sl[0], sl[1], 8, owner, d, 'direct', 'src/module_pointers.inl:%d' % r['line'],
                         original={'ga': og[0], 'rva': rvas_for(ga, og[0], 0)} if og else None, guard='exact', method='split_pointers',
                         snap=False, variant=d, flags=[])

    # --- raw patch calls
    calls = find_calls(srcs, variants, aliases, wrappers)
    api_calls, odd = find_api_uses(srcs, variants)
    mp.unresolved.extend({k: v for k, v in o.items() if k != 'dlls'} for o in odd if o['dlls'])
    mp.problems.extend('build_split.ps1 builds a DLL from %s, which hookmap_extract.DLL_ROOTS does not name' % x for x in unknown_roots(srcs, tree))
    ignores = hs.get('ignore_calls', [])
    bindings = hs.get('bindings', [])
    wrap_by_name = {w['name']: w for w in wrappers}
    dynamics = hs.get('dynamic_sites', [])
    api_call_handler = lambda c: api_site(mp, c, bindings, new_site, ignored, dynamic)

    def dynamic(c, aexpr, kind, owner, length, flags, via='layout', method='dynamic'):
        """a site whose address exists only at run time: declared with a reason (and, for the builds where it is known, the address)."""
        for d in dynamics:
            if d.get('file') != c['file'] or d.get('arg') != aexpr or d.get('call') not in (None, c['call']) or \
                    d.get('in_function') not in (None, function_at(srcs[c['file']], c['off'])):
                continue
            d['_hit'] = d.get('_hit', 0) + 1
            src = 'src/%s:%d' % (c['file'], c['line'])
            names = d.get('sites') or [{'key': d.get('key')}]
            for dll in (['layout'] if via == 'layout' and c['dlls'] else c['dlls'] or ['unreached']):
                for n in names:
                    st = new_site(kind, None, 0, d.get('len') or length or 1, d.get('owner') or owner, dll, via, src, key='dyn:' + str(n.get('key')),
                                  flags=flags or [], guard='exact', method=method, snap=False, variant=dll, dynamic=d.get('reason') or '')
                    st['rva'] = {b: int(n['found'][b], 16) if b in (n.get('found') or {}) else None for b in ga.builds}
            return True
        return False

    def ignored(c, argtext):
        for ig in ignores:
            if ig.get('in_function') and function_at(srcs[c['file']], c['off']) != ig['in_function']:
                continue
            if ig.get('file') not in (None, c['file']) or ig.get('call') not in (None, c['call']) or ig.get('arg') not in (None, argtext):
                continue
            if ig.get('line_contains') and ig['line_contains'] not in srcs[c['file']].lines[c['line'] - 1]:
                continue
            ig['_hit'] = ig.get('_hit', 0) + 1
            return ig
        return None

    for c in api_calls:
        api_call_handler(c)
    for c in calls:
        call, args, fn = c['call'], c['args'], c['file']
        active = bool(c['dlls'])
        dlls = c['dlls'] or ['unreached']
        src = 'src/%s:%d' % (fn, c['line'])
        if fn == 'native_layout_core.inl' and call in ('add_hook', 'hook_abs_slot'):
            continue                                   # manager implementation (wrappers with variable arguments)
        w = wrap_by_name.get(call)
        ai = w['site_arg'] if w else ADDR_ARG.get(call)
        li = w.get('len_arg') if w else LEN_ARG.get(call)

        def unresolved(arg):
            if active:
                mp.unresolved.append({'file': fn, 'line': c['line'], 'call': call, 'arg': arg})
        if call == 'hook_abs_slot':
            owner_lit = re.match(r'"(\w+)"', args[0] if args else '')
            ol = owner_lit.group(1) if owner_lit else None
            com = None
            for cs in hs.get('com_sites', []):
                if cs.get('file') == fn and cs.get('owner') == ol:
                    com = cs
                    cs['_hit'] = cs.get('_hit', 0) + 1
            if com:
                for d in dlls:
                    new_site('com', None, 0, 8, ol, d, 'layout_self', src, key='com:' + com['com'], guard='layout-original',
                             flags=['CHAIN_OK'], method=call, snap=False, variant=d)
            else:
                unresolved(args[1] if len(args) > 1 else '')
            continue
        if ai is None or ai >= len(args):
            unresolved('')
            continue
        aexpr = args[ai]
        if call in ('layout_client::block', 'layout_client::span', 'layout_client::bytes', 'add_hook'):
            mm = re.match(r'(\w+)\.rva$', aexpr)
            if mm and mm.group(1) in rowvar:
                aexpr = 'GA(%s)' % rowvar[mm.group(1)]['ga']
        if call == 'replace_code16' and re.search(r'\bblock\b', aexpr):
            continue                                   # undo/publish of an already prepared link
        ig = ignored(c, aexpr)
        if ig:
            if ig.get('loop_owner'):
                mp.registrations.append({'file': fn, 'line': c['line'], 'ga': None, 'add': 0, 'dlls': dlls, 'kind': KIND_OF.get(call),
                                         'via': call, 'loop_owners': [ig['loop_owner']]})
            continue
        kind = KIND_OF.get(call)
        if call == 'add_hook':
            kind = ADD_HOOK_KIND.get(args[1].strip(), 'block') if len(args) > 1 else 'block'
        if call == 'prepare_link':
            op = args[2].strip().lower() if len(args) > 2 else ''
            kind = 'call' if op == '0xe8' else 'jump' if op == '0xe9' else 'branch'
        if w:
            kind = BIND_KIND.get(w.get('kind'), 'call')
        ln = resolve_len(args[li], fn, rs) if li is not None and li < len(args) else None
        owner = c['owner']
        if call in ('layout_client::block', 'layout_client::span', 'layout_client::bytes', 'layout_client::vt_for'):
            mo = re.match(r'"(\w+)"', args[0])
            if mo:
                owner = mo.group(1)
            else:
                mo = re.match(r'(\w+)\.owner$', args[0])
                if mo and mo.group(1) in rowvar:
                    owner = rowvar[mo.group(1)]['owner']
        elif call == 'add_hook':
            mo = re.match(r'"(\w+)"', args[0])
            owner = mo.group(1) if mo else owner
        # --- address list: one resolved expression, or the rows of a bound table
        addrs = []
        r = rs.eval(aexpr, fn, c['off'])
        if r:
            addrs.append({'r': r, 'kind': None, 'len': None, 'owner': None, 'rows': None})
        else:
            addrs.extend(bound_addrs(c, aexpr, bindings, rs, mp))
        if not addrs:
            lf = args[-1].strip() if call.startswith('layout_client::') and args else ''
            if not dynamic(c, aexpr, kind, owner, ln, ['ALL_OR_NONE', 'YIELD_IF_PEER'] if lf == 'LF_Y' else [],
                           'layout' if call.startswith('layout_client::') else 'direct'):
                unresolved(aexpr)           # a loop over registry rows needs an ignore_calls entry with loop_owner (no guess from the file text)
            continue
        for a in addrs:
            r = a['r']
            k = a['kind'] or kind
            lng = a['len'] if a['len'] else ln
            if w and w.get('len_arg') is not None:
                lng = ln or 5                           # wrapper writes E9 + NOP padding over `len` bytes
            elif k in ('call', 'jump', 'branch'):
                lng = 5
            elif k == 'vt':
                lng = 8
            elif call == 'replace_code16':
                lng = 16
            own = a['owner'] or owner
            if call.startswith('layout_client::') or call == 'ROUTE_VT':
                kinds = {'layout_client::vt_for': 'vt', 'layout_client::vt': 'vt', 'layout_client::call': 'call', 'layout_client::jump': 'jump', 'ROUTE_VT': 'vt'}
                # LAYOUT_ROUTED (native_layout_client.inl): the convenience build and, since the feature packages, every SAN14F_ unit
                routed = lambda d: d in ('convenience', 'editor') or d.startswith('SAN14F_')
                rd = [d for d in dlls if call != 'ROUTE_VT' or routed(d)]
                if rd:
                    ent = {'file': fn, 'line': c['line'], 'ga': r[0], 'add': r[1], 'key': canon_key(ga, r[0], r[1]), 'dlls': rd, 'kind': kinds.get(call, k), 'via': call}
                    if call in ('layout_client::block', 'layout_client::span', 'layout_client::bytes', 'layout_client::vt_for'):
                        ent['owner_lit'] = own
                    mp.registrations.append(ent)
                    # 2026-11-18: byte/span patches an owner registers itself (stats200 cap rows from stats200_tables.h, its growth span)
                    # have no registry row, so they used to be missing from the site list (and from overlap checks against other mods).
                    # Add them as Layout sites unless a registry/patch row already describes the same address.
                    if call in ('layout_client::span', 'layout_client::bytes', 'layout_client::block', 'layout_client::vt_for') and own and ent['key'] and \
                            (ent['key'], own) not in {(st['key'], st['owner']) for st in mp.sites if st['via'] == 'layout'}:
                        lf = args[-1].strip() if args else ''
                        new_site(k, r[0], r[1], lng or 1, own, 'layout', 'layout', src,
                                 flags=rowmap[ent['key']]['flags'] if call == 'layout_client::vt_for' and ent['key'] in rowmap else
                                 sorted({'YIELD_IF_PEER', 'ALL_OR_NONE'}) if lf == 'LF_Y' else [],
                                 original={'ga': a['original'][0], 'rva': rvas_for(ga, a['original'][0], 0)} if a.get('original') else None,
                                 guard='exact', method='layout_owner_rows', snap=False, variant='layout',
                                 bound=a['rows'] is not None, table=a.get('table'))
                if call != 'ROUTE_VT':
                    continue
                dd = [d for d in dlls if not routed(d)]    # outside the routed builds ROUTE_VT is patch_pointer
                if not dd or canon_key(ga, r[0], r[1]) in rowmap:
                    continue                                     # the production (routed) path owns slots that have a registry row
            else:
                dd = dlls
            orig = None
            if call in ('patch_pointer', 'ROUTE_VT') and len(args) > 1:
                o2 = rs.eval(args[1], fn)
                if o2:
                    orig = {'ga': o2[0], 'rva': rvas_for(ga, o2[0], 0)}
            if orig is None and w and w.get('original_arg') is not None and w['original_arg'] < len(args):
                o2 = rs.eval(args[w['original_arg']], fn, c['off'])
                orig = {'ga': o2[0], 'rva': rvas_for(ga, o2[0], 0)} if o2 else None
            if orig is None and a.get('original'):
                orig = {'ga': a['original'][0], 'rva': rvas_for(ga, a['original'][0], 0)}
            for d in dd:
                ln_eff = lng
                for lo in hs.get('len_overrides', []):
                    if lo.get('file') == fn and lo.get('ga') == r[0]:
                        ln_eff = lo['len']
                        lo['_hit'] = lo.get('_hit', 0) + 1
                new_site(k, r[0], r[1], ln_eff or 1, own, d, 'direct', src, original=orig, guard=a.get('guard') or DIRECT_GUARD.get(call),
                         method=call, flags=[], variant=d,
                         snap=call in ('prepare_link', 'prepare_bytes', 'replace_code16', 'call_prepare'), shared=len(dlls) > 1,
                         bound=a['rows'] is not None, table=a.get('table'), _off=c['off'])

    # --- window procedure / windows hooks / COM slots by symbol
    for fn, s in srcs.items():
        for m in re.finditer(r'\bSetWindowLongPtrW\s*\([^;]*?GWLP_WNDPROC', s.text):
            line = s.line_of(m.start())
            for d in (sorted(dd for dd, ls in variants.get(fn, {}).items() if line in ls) or ['unreached']):
                new_site('wndproc', None, 0, 8, owner_label(fn, s.text[:m.start()], aliases), d, 'direct', 'src/%s:%d' % (fn, line),
                         key='wndproc:game', guard='none', method='SetWindowLongPtrW', flags=[], variant=d, snap=False)
        for m in re.finditer(r'\bSetWindowsHookExW\s*\(\s*(\w+)', s.text):
            line = s.line_of(m.start())
            for d in (sorted(dd for dd, ls in variants.get(fn, {}).items() if line in ls) or ['unreached']):
                new_site('winhook', None, 0, 0, owner_label(fn, s.text[:m.start()], aliases), d, 'direct', 'src/%s:%d' % (fn, line),
                         key='winhook:' + m.group(1), guard='none', method='SetWindowsHookExW', flags=[], variant=d, snap=False)
    for cs in hs.get('com_sites', []):
        if 'symbol' not in cs or cs.get('file') not in srcs:
            continue
        s = srcs[cs['file']]
        m = re.search(r'\b%s\b' % re.escape(cs['symbol']), s.text)
        if not m:
            continue
        cs['_hit'] = cs.get('_hit', 0) + 1
        line = s.line_of(m.start())
        for d in (sorted(dd for dd, ls in variants.get(cs['file'], {}).items() if line in ls) or ['unreached']):
            new_site('com', None, 0, 8, cs.get('owner') or norm_stem(cs['file']), d, 'direct', 'src/%s:%d' % (cs['file'], line),
                     key='com:' + cs['com'], guard='exact', method='com_site', flags=[], variant=d, snap=False)
    raw_write_sites(mp, new_site, rs, wrappers)
    for (tn, tf, _ob), (total, read_rows, excused) in sorted(mp.table_rows.items()):
        left = sorted(set(range(total)) - read_rows)
        if left and not excused:
            mp.problems.append('table %s of %s: %d of %d rows give no site (rows %s)' % (tn, tf, len(left), total, left[:12]))
    for st in mp.sites:
        if st['via'] == 'direct' and st['guard'] is None:
            st['guard'] = guard_for(mp, st)
    return mp


def api_site(mp, c, bindings, new_site, ignored, dynamic):
    """one registration through San14LayoutApiV1 (scenario editor): owner, address, original / expected bytes, length and flags come from
    the arguments themselves or from a binding; what cannot be read is a gap, never a guess."""
    rs, srcs, ga, fn = mp.resolver, mp.srcs, mp.ga, c['file']
    args, kinds, src = c['args'], [k[5:] for k in c['call'].split('|')], 'src/%s:%d' % (fn, c['line'])

    def gap(what):
        if c['dlls']:
            mp.unresolved.append({'file': fn, 'line': c['line'], 'call': c['call'], 'arg': what})
    if ignored(c, args[1] if len(args) > 1 else ''):
        return
    if len(args) != 6:
        return gap('%d arguments' % len(args))
    kind = {'vtable': 'vt'}.get(kinds[0], kinds[0])
    om = re.fullmatch(r'"(\w+)"', args[0])
    owner = om.group(1) if om else string_const(srcs, args[0], fn)
    flags = api_flags(args[5], srcs[fn], c['off'])
    if flags is None:
        return gap('flags ' + args[5])
    pos = kind in ('vt', 'call', 'jump')
    ln = {'vt': 8, 'call': 5, 'jump': 5}.get(kind) or resolve_len(args[4 if kind == 'bytes' else 3], fn, rs)
    r = rs.eval(args[1], fn, c['off'])
    addrs = [{'r': r, 'rows': None}] if r else bound_addrs(c, args[1], bindings, rs, mp)
    if not addrs:
        if not dynamic(c, args[1], kind, owner, ln, flags, method='layout_api'):
            gap(args[1])
        return
    if len(kinds) > 1 and not all(a.get('kind') for a in addrs):
        return gap('kind of ' + args[1])
    ob = rs.eval(args[2], fn, c['off']) if pos else None
    ex = None
    if not pos:
        em = re.fullmatch(r'(\w+)', args[2])
        arr = rs.array(em.group(1), fn, c['off']) if em else None
        ex = byte_list('{%s}' % ','.join(arr[0])) if arr else None
    for a in addrs:
        own, lng, k = a.get('owner') or owner, a.get('len') or ln, a.get('kind') or kind
        o = a.get('original') or ob
        if not own or not lng or (pos and not o):
            gap('%s of %s' % ('owner' if not own else 'length' if not lng else 'original', args[1]))
            continue
        for d in (['layout'] if c['dlls'] else ['unreached']):
            new_site(k, a['r'][0], a['r'][1], lng, own, d, 'layout', src, flags=flags, guard='layout-original' if pos else 'exact',
                     original={'ga': o[0], 'rva': {b: (v + o[1] if v is not None else None) for b, v in rvas_for(ga, o[0], 0).items()}} if o else None,
                     expect=a.get('expect') or ex, method='layout_api', snap=False, variant='layout', module_dlls=c['dlls'],
                     bound=a['rows'] is not None, table=a.get('table'))


def raw_write_sites(mp, new_site, rs, wrappers):
    """compares the functions that can write protected memory with hook_sites.json raw_writes and adds the sites those entries name."""
    entries = {(e.get('file'), e.get('function')): e for e in mp.hook_sites.get('raw_writes', [])}
    helpers = set(PATCH_CALLS) | {w['name'] for w in wrappers}
    for (fn, func), w in sorted(raw_writers(mp.srcs, mp.variants).items()):
        e = entries.get((fn, func))
        if e is None:
            mp.problems.append('%s:%d %s() can write protected memory and hook_sites.json raw_writes does not judge it' % (fn, w['line'], func))
            continue
        e['_hit'] = 1
        what = '%s %s()' % (fn, func)
        if e.get('writes') != w['writes']:
            mp.problems.append('raw_writes %s: %d writing places now, %s when it was judged; judge it again' % (what, w['writes'], e.get('writes')))
        if e.get('calls') is not None:
            n = len(re.findall(r'(?<![\w.>])%s\s*\(' % re.escape(func), mp.srcs[fn].text)) - 1
            if n != e['calls']:
                mp.problems.append('raw_writes %s: %d callers now, %d when it was judged; judge it again' % (what, n, e['calls']))
        cov = e.get('covers')
        if cov == 'helper' and e.get('helper', func) not in helpers:
            mp.problems.append('raw_writes %s: %s is not a call this tool follows (PATCH_CALLS / wrappers)' % (what, e.get('helper', func)))
        elif cov == 'undo' and (fn, e.get('undo_of')) not in entries:
            mp.problems.append('raw_writes %s: undo_of %s has no entry' % (what, e.get('undo_of')))
        elif cov == 'sites' and not (e.get('com') or e.get('bind') or e.get('dynamic')):
            mp.problems.append('raw_writes %s: covers sites but names none' % what)
        elif cov == 'com_sites' and e.get('owner') not in {c.get('owner') for c in mp.hook_sites.get('com_sites', [])}:
            mp.problems.append('raw_writes %s: com_sites has no entry of owner %s' % (what, e.get('owner')))
        elif cov not in ('helper', 'undo', 'sites', 'com_sites', 'own_memory', 'check_only', 'manager'):
            mp.problems.append('raw_writes %s: covers must be helper, undo, sites, com_sites, own_memory, check_only or manager' % what)
        src = 'src/%s:%d' % (fn, w['line'])
        owner = e.get('owner') or norm_stem(fn)
        for d in sorted(w['dlls']):
            for slot in e.get('com', []):
                new_site('com', None, 0, 8, owner, d, 'direct', src, key='com:' + slot, guard='exact', method='raw_write',
                         flags=['CHAIN_OK'] if e.get('chain') else [], variant=d, snap=False)
            for n in e.get('dynamic', []):
                new_site(n.get('kind', 'vt'), None, 0, n.get('len', 8), owner, d, 'direct', src, key='dyn:' + n['key'], guard='exact',
                         method='raw_write', flags=[], variant=d, snap=False, dynamic=e.get('reason'))
        for b in e.get('bind', []):
            c = {'file': fn, 'call': 'raw_write', 'off': None, 'dlls': sorted(w['dlls'])}
            rows = bound_addrs(c, b.get('arg'), [b], rs, mp)
            if not rows:
                mp.problems.append('raw_writes %s: binding %s gives no site' % (what, b.get('table')))
            for a in rows:
                k = a['kind'] or 'vt'
                for d in c['dlls']:
                    new_site(k, a['r'][0], a['r'][1], a['len'] or (8 if k == 'vt' else 5), a['owner'] or owner, d, 'direct', src,
                             original={'ga': a['original'][0], 'rva': rvas_for(mp.ga, a['original'][0], 0)} if a['original'] else None,
                             expect=a['expect'], guard='exact', method='raw_write', flags=['CHAIN_OK'] if e.get('chain') else [], variant=d,
                             snap=False, bound=True, table=b.get('table'))


def rs_col(rs, typ, field, dfile, row):
    i = rs.field_index(typ, field, dfile)
    return row[i] if i is not None and i < len(row) else None


def bound_addrs(c, aexpr, bindings, rs, mp):
    """address list for an argument that is not a plain GA expression: rows of a table named by a hook_sites.json binding. Every binding
    that matches adds its rows; a row that does not resolve, or that no binding of the table takes, is a problem."""
    fn = c['file']
    out = []

    def gap(text):
        if c['dlls'] and text not in mp.problems:
            mp.problems.append('%s %s(%s): %s' % (fn, c['call'], aexpr, text))
    for b in bindings:
        if b.get('file') not in (None, fn) or b.get('call') not in (None, c['call']):
            continue
        if b.get('arg') is not None and b['arg'] != aexpr:
            continue
        if b.get('in_function') and function_at(rs.srcs[fn], c['off']) != b['in_function']:
            continue
        made = 0
        for text in b.get('addresses', []):         # a few fixed places; each id and offset must stand in the file itself
            m = re.fullmatch(r'(GA_[0-9A-F]+)(?:\+(0x[0-9A-Fa-f]+))?', text)
            if not m or m.group(1) not in rs.srcs[fn].text or (m.group(2) and m.group(2).lower() not in rs.srcs[fn].text.lower()):
                gap('bound address %s does not stand in the source' % text)
                continue
            out.append({'r': (m.group(1), int(m.group(2) or '0', 0)), 'kind': BIND_KIND.get(b.get('kind')), 'len': b.get('len'), 'owner': b.get('owner'),
                        'rows': True, 'table': None, 'guard': b.get('guard') or 'exact', 'original': rs.eval(b.get('original'), fn), 'expect': None})
            made += 1
        for tn in b.get('tables') or ([b['table']] if b.get('table') else []):
            tf = b.get('table_file') or fn
            t = rs.table(tn, tf, c['off'] if tf == fn else None, b.get('table_contains'))
            if not t:
                gap('table %s not found in %s' % (tn, tf))
                continue
            typ, rows, dfile = t
            at = rs.definition(tn, dfile, c['off'] if dfile == fn else None, b.get('table_contains'))
            use = mp.table_rows.setdefault((tn, dfile, at[1]), [len(rows), set(), False]) if c['dlls'] else [0, set(), True]
            fi = rs.field_index(typ, b.get('field', 0), dfile)
            wh = {rs.field_index(typ, k, dfile): v for k, v in (b.get('where') or {}).items()}
            col = lambda name, r: rs_col(rs, typ, b[name], dfile, r) if b.get(name) is not None else None
            if fi is None or None in wh:
                gap('field of table %s unknown' % tn)
                continue
            if b.get('rows') is not None and b.get('why'):
                use[2] = True
            adds = rs.array(b['add_table'], fn, c['off']) if b.get('add_table') else None
            for idx, r in enumerate(rows):
                if b.get('rows') is not None and idx not in b['rows']:
                    continue
                if any(i >= len(r) or r[i] != v for i, v in wh.items()):
                    continue
                v = rs.eval(r[fi], dfile, at[1]) if fi < len(r) else None
                extra = 0
                for x in ([col('add_field', r)] if b.get('add_field') is not None else []) + ([adds[0][idx]] if adds and idx < len(adds[0]) else []):
                    extra = extra + int(re.sub(r'[uU]$', '', x), 0) if x and re.fullmatch(r'(?:0[xX][0-9A-Fa-f]+|\d+)[uU]?', x) else None
                    if extra is None:
                        break
                if not v or extra is None or (b.get('add_table') and not adds):
                    gap('row %d of table %s does not resolve: %s' % (idx, tn, ' | '.join(r)[:80]))
                    continue
                g = b.get('guard') or table_guard(rs, fn, tn)
                ln = b.get('len')
                if b.get('len_field') is not None:
                    ln = resolve_len(col('len_field', r) or '', dfile, rs)
                    if not ln:
                        gap('row %d of table %s has no readable length' % (idx, tn))
                kind = BIND_KIND.get(b.get('kind'))
                if b.get('kind_field') is not None:         # {column, value -> kind}
                    kind = BIND_KIND.get(b['kind_field']['values'].get(rs_col(rs, typ, b['kind_field']['field'], dfile, r)))
                    if not kind:
                        gap('row %d of table %s has no readable kind' % (idx, tn))
                        continue
                # s63 (2026-12-16): the column with the original target, so R13 compares it with the EXE
                og = rs.eval(col('original_field', r), dfile, at[1]) if b.get('original_field') is not None else rs.eval(b.get('original'), fn, c['off'])
                out.append({'r': (v[0], v[1] + extra), 'kind': kind, 'len': ln, 'owner': b.get('owner'), 'rows': True,
                            'table': tn, 'guard': g, 'original': og, 'expect': byte_list(col('expect_field', r))})
                use[1].add(idx)
                made += 1
        if made:
            b['_hit'] = b.get('_hit', 0) + 1
    return out


def table_guard(rs, fn, table):
    """a loop over the same table that compares bytes / slot pointers / opcodes counts as the guard of every row."""
    s = rs.srcs.get(fn)
    pat = r'for\s*\([^)]*\b%s\b[^)]*\)[\s\S]{0,400}?(mcmp|pointer\(|!=\s*0x[Ee][89]|memcmp)' % re.escape(table)
    if s and re.search(pat, s.text):
        return 'exact'
    return None


GUARD_PATTERNS = (r'ga::mcmp\w*\s*\(\s*image\s*,\s*(?:GA\(\s*)?%s\b', r'mcmp\w*\([^;]*?\b%s\b', r'\{\s*GA\(\s*%s\s*\)\s*,\s*\d+\s*,\s*GH\(',
                  r'image\s*\[\s*(?:GA\(\s*)?%s\b[^\]]*\]\s*!=\s*0x[Ee][89]', r'pointer\(image\s*,\s*(?:GA\(\s*)?%s\b', r'GH\([^;]*%s\b')


FUNC_GUARD = re.compile(r'\bcall_to\s*\(|mcmp\w*\s*\(|\bmemcmp\s*\(|\bGH\s*\(|\bguards\w*\s*\(|_guards_match\s*\(|\bpointer\s*\(\s*image|image\s*\[[^\]]*\]\s*[!=]=\s*0x[0-9A-Fa-f]{2}')


def guard_for(mp, st):
    """heuristic guard class of a direct patch: exact (bytes/hash compare earlier in the same function, or a compare of the id), none."""
    ga_id = st.get('ga')
    if not ga_id:
        return 'none'
    fn = st['src'].split(':')[0][4:]
    off = st.get('_off')
    if off is not None:
        text = mp.srcs[fn].text[:off]
        ms = list(re.finditer(r'^(?:\[\[maybe_unused\]\]\s*)?(?:static|template[^\n]*\n\s*static)\s[^\n(=;]*?\b(\w+)\s*\([^;{)]*\)\s*\{', text, re.M))
        body = text[ms[-1].start():] if ms else ''
        if FUNC_GUARD.search(body):
            return 'exact'
    w = next((x for x in mp.hook_sites.get('wrappers', []) if x['name'] == st.get('method')), None)
    if w and w.get('guard'):                    # judged in hook_sites.json, with its why
        return w['guard']
    if w:                                       # the wrapper itself compares the place before it writes
        for f, sf in mp.srcs.items():
            for o, n in (function_at(sf, 0), getattr(sf, 'funcs', []))[1]:
                if n == w['name'] and FUNC_GUARD.search(sf.text[o:scope_end(sf, sf.text.index('{', o) + 1)]):
                    return 'exact'
    stem = norm_stem(fn).split('_')[0]
    names = {ga_id}
    for name, d in mp.resolver.consts.items():
        if any(e.startswith('GA(%s)' % ga_id) for _o, e in d.get(fn, [])):
            names.add(name)
    for f in mp.srcs:
        if not (f == fn or norm_stem(f).split('_')[0] == stem or f.endswith('_profile.h')):
            continue
        t = mp.srcs[f].text
        for nm in names:
            if nm not in t:
                continue
            q = re.escape(nm)
            if any(re.search(p % q, t) for p in GUARD_PATTERNS):
                return 'exact'
    return 'none'
