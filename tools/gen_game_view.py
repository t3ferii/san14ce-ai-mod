#!/usr/bin/env python3
"""Generate src/game_view.h, the read-only game data view, from the San14 Grand Library struct table.

Why: feature code reads officers, cities and the world root with raw offsets (table(0x158,id,6000), person[0x161], ...),
repeated in many files. game_view.h gives each field ONE named accessor whose offset comes from the library's checked
struct table, so a later public API (docs/GAME_VIEW.md) only has to export what already exists.

Inputs (all in this repository, so the check needs no library checkout and no game):
  development/game_view.json                     which lookups and fields are exposed (a deliberate allowlist)
  development/grand_library/structs_extract.json  the structs we use, copied from one pinned library commit
  development/grand_library/lock.json             that commit and the sha256 of the library file and of the extract

Rules (each is checked; a violation stops generation):
  - only fields whose library conf is exactly one of ACCEPTED_CONF are exposed ("추정", "미해결", mixed values are not)
  - a field (or world table) any of whose bytes is named in the struct's conflict notes, written "+0xNN" or "0xNN",
    needs "conflict_ack" with a reason in game_view.json
  - one offset and one width per field; a range "+0xA..+0xB" must match the element count and size
  - every field and every lookup pins its offset with "expect_off"; a library refresh that moves one stops generation
  - a utf16[N] width counts bytes (library notation); the field must say "chars" and chars*2 must equal N
  - world lookups must name a WORLD field with an accepted conf and a table width; when the library states the id range
    ("id 0~0x33"), "last" must equal it
  - unknown keys in game_view.json are refused, so a misspelled "expect_of" cannot drop a pin silently
  - library text copied into comments is cleaned (no backslash, no control characters)

Modes:
  (none)                    write src/game_view.h
  --check                   regenerate in memory; fail if the header, the extract hash or a rule differs
  --refresh --library DIR [--commit SHA]
                            re-extract the structs from one library commit (default HEAD), read with
                            "git show <commit>:docs/orig/structs.json"; nothing in the library is executed
  --selftest                rule checks on synthetic input
"""
import argparse, hashlib, json, os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG = os.path.join(ROOT, 'development', 'game_view.json')
EXTRACT = os.path.join(ROOT, 'development', 'grand_library', 'structs_extract.json')
LOCK = os.path.join(ROOT, 'development', 'grand_library', 'lock.json')
HEADER = os.path.join(ROOT, 'src', 'game_view.h')
LIB_FILE = 'docs/orig/structs.json'
GEN_VERSION = 2
ACCEPTED_CONF = {'확정', '확정(코드)', '확정(덤프)'}
SCALAR = {'u8': ('uint8_t', 1), 'u16': ('uint16_t', 2), 'u32': ('uint32_t', 4), 'i32': ('int32_t', 4),
          's16': ('int16_t', 2), 'i16': ('int16_t', 2), 'ptr': ('const unsigned char *', 8)}
TABLE_WIDTHS = {'ptr table', 'u64 table'}
CONFIG_KEYS = {'_doc', 'lookups', 'structs'}
LOOKUP_KEYS = {'name', 'world_field', 'last', 'expect_off', 'why', 'conflict_ack'}
STRUCT_KEYS = {'namespace', 'fields'}
FIELD_KEYS = {'library', 'as', 'expect_off', 'chars', 'conflict_ack', '_note'}
LICENSE_NOTE = ('San14 Grand Library contributors, https://github.com/t3ferii/san14-grand-library, docs/ under CC BY 4.0 '
                '(https://creativecommons.org/licenses/by/4.0/). Modified: only the structs listed in development/game_view.json are kept.')


class Reject(Exception):
    pass


def sha256_bytes(b):
    return hashlib.sha256(b).hexdigest()


def sha256_file(p):
    with open(p, 'rb') as f:
        return sha256_bytes(f.read())


def load_json(p):
    with open(p, encoding='utf-8') as f:
        return json.load(f)


def parse_off(text):
    t = text.strip()
    m = re.fullmatch(r'\+0x([0-9A-Fa-f]+)', t)
    if m:
        return int(m.group(1), 16), None
    m = re.fullmatch(r'\+0x([0-9A-Fa-f]+)\.\.\+0x([0-9A-Fa-f]+)', t)
    if m:
        return int(m.group(1), 16), int(m.group(2), 16)
    raise Reject('offset is not one value or one range: %r' % text)


def parse_width(text):
    t = text.strip()
    if t in SCALAR:
        return t, 1
    m = re.fullmatch(r'(u8|u16|u32|utf16)\[(\d+)\]', t)
    if m:
        return m.group(1), int(m.group(2))
    m = re.fullmatch(r'(u8|u16|u32) x(\d+)', t)
    if m:
        return m.group(1), int(m.group(2))
    raise Reject('width is not a plain type: %r' % text)


def element_size(kind):
    return 2 if kind == 'utf16' else SCALAR[kind][1]


def field_spec(struct, field, want):
    """Validate one library field against the rules; return (offset, kind, count)."""
    where = '%s.%s' % (struct['id'], field['name'])
    if field.get('conf') not in ACCEPTED_CONF:
        raise Reject('%s: conf %r is not accepted' % (where, field.get('conf')))
    off, last = parse_off(field['off'])
    kind, count = parse_width(field['width'])
    if last is not None and last - off + element_size(kind) != count * element_size(kind):
        raise Reject('%s: range %s does not hold %d x %s' % (where, field['off'], count, kind))
    if kind == 'utf16':
        chars = want.get('chars')
        if not isinstance(chars, int) or chars * 2 != count:
            raise Reject('%s: utf16[%d] counts bytes; set "chars": %d (got %r)' % (where, count, count // 2, chars))
    check_conflict(struct, where, off, count * element_size(kind), want)
    check_expect(where, off, want)
    return off, kind, count


def conflict_offsets(struct):
    """Every hex offset a conflict note names, with or without '+' (bare function addresses like `279DE0` are not offsets)."""
    found = set()
    for c in struct.get('conflicts', []):
        for m in re.finditer(r'(?<![0-9A-Za-z_])\+?0x([0-9A-Fa-f]+)(?![0-9A-Fa-f])', ' '.join(map(str, c))):
            found.add(int(m.group(1), 16))
    return found


def check_conflict(struct, where, off, size, want):
    hit = sorted(o for o in conflict_offsets(struct) if off <= o < off + size)
    if hit and not str(want.get('conflict_ack', '')).strip():
        raise Reject('%s: the library lists a conflict at %s; add "conflict_ack" with a reason' % (where, ', '.join('+0x%X' % o for o in hit)))


def check_expect(where, off, want):
    if 'expect_off' not in want:
        raise Reject('%s: add "expect_off" (every exposed offset is pinned)' % where)
    try:
        pinned = int(str(want['expect_off']), 16)
    except ValueError:
        raise Reject('%s: expect_off %r is not hex' % (where, want['expect_off']))
    if pinned != off:
        raise Reject('%s: library offset 0x%X differs from the expected %s' % (where, off, want['expect_off']))


def check_keys(where, obj, allowed):
    extra = sorted(set(obj) - allowed)
    if extra:
        raise Reject('%s: unknown key(s) %s' % (where, ', '.join(extra)))


def check_config(config):
    check_keys('game_view.json', config, CONFIG_KEYS)
    for lk in config.get('lookups', []):
        check_keys('lookup %s' % lk.get('name'), lk, LOOKUP_KEYS)
    for sid, sel in config['structs'].items():
        check_keys(sid, sel, STRUCT_KEYS)
        for f in sel['fields']:
            check_keys('%s.%s' % (sid, f.get('library')), f, FIELD_KEYS)


def stated_last(meaning):
    """The id range the library states for a table ("도시 id 0~0x33"), or None."""
    m = re.search(r'id\s*0\s*[~\-]\s*(0x[0-9A-Fa-f]+|\d+)', meaning or '')
    return int(m.group(1), 0) if m else None


def clean(text):
    """Library text for a // comment: one line, no backslash (a trailing one would swallow the next line), no controls."""
    t = re.sub(r'[\x00-\x1f\x7f]', ' ', str(text)).replace('\\', '/')
    return re.sub(r'\s+', ' ', t).strip()


def world_spec(world, name, want=None):
    want = want if want is not None else {}
    f = next((x for x in world['fields'] if x['name'] == name), None)
    if not f:
        raise Reject('WORLD.%s: not in the library extract' % name)
    if f.get('conf') not in ACCEPTED_CONF:
        raise Reject('WORLD.%s: conf %r is not accepted' % (name, f.get('conf')))
    if f.get('width') not in TABLE_WIDTHS:
        raise Reject('WORLD.%s: width %r is not a pointer table' % (name, f.get('width')))
    off, last = parse_off(f['off'])
    if last is not None:
        raise Reject('WORLD.%s: a table needs one offset' % name)
    check_conflict(world, 'WORLD.%s' % name, off, 8, want)
    check_expect('WORLD.%s' % name, off, want)
    if 'last' in want:
        stated = stated_last(f.get('meaning'))
        if stated is not None and stated != int(str(want['last']), 0):
            raise Reject('WORLD.%s: last %s differs from the library range id 0..0x%X' % (name, want['last'], stated))
    return off


def ident(name):
    if not re.fullmatch(r'[a-z][a-z0-9_]*', name):
        raise Reject('accessor name %r is not a C identifier in lower case' % name)
    return name


def render(config, extract, lock):
    check_config(config)
    structs = {s['id']: s for s in extract['structs']}
    out = []
    w = out.append
    stamp = sha256_bytes(json.dumps([config, extract, GEN_VERSION], ensure_ascii=False, sort_keys=True).encode('utf-8'))[:16]
    w('#pragma once')
    w('// GENERATED by tools/gen_game_view.py from development/game_view.json and the San14 Grand Library struct table.')
    w('// Do not edit: change development/game_view.json (or refresh the library extract) and regenerate. docs/GAME_VIEW.md')
    w('// Library: %s @ %s (%s).' % (lock['repo'], lock['commit'][:12], lock['baseline_build']))
    w('// Offsets and notes from %s' % LICENSE_NOTE)
    w('// Stamp %s. Only fields the library marks %s are here.' % (stamp, ' / '.join(sorted(ACCEPTED_CONF))))
    w('// Thread contract: call only on the game thread, inside a game-thread hook. Do not look anything up inside the load hook')
    w('// (the world tables are filled after it). Other threads (faction AI workers, Present, WndProc) use copies made on the')
    w('// game thread. The accessors only read and never call the game; whether an object is still alive is the caller\'s')
    w('// question, as with the raw reads they replace. Lookups return the same writable pointer type as native_core table()')
    w('// so call sites change without casts; game_view itself never writes.')
    w('#include <stdint.h>')
    w('#include <string.h>')
    w('namespace game_view {')
    w('#ifdef _WIN32')
    w('using text16 = wchar_t;')
    w('#else')
    w('using text16 = char16_t;')
    w('#endif')
    w('template<class T> inline T load(const unsigned char *p,unsigned off) {T v;memcpy(&v,p+off,sizeof v);return v;}')
    w('inline unsigned char *slot(unsigned char *root,unsigned off,unsigned id,unsigned last) {')
    w('    return root && id<=last?load<unsigned char *>(root,off+id*8u):nullptr;   // the same read as native_core table()')
    w('}')
    w('constexpr unsigned generator_version=%du;' % GEN_VERSION)
    w('')
    world = structs.get('WORLD')
    if config.get('lookups'):
        if not world:
            raise Reject('lookups need WORLD in the extract')
        w('namespace world {')
        for lk in config['lookups']:
            name = ident(lk['name'])
            off = world_spec(world, lk['world_field'], lk)
            last = int(lk['last'], 0)
            w('constexpr unsigned %s_table=0x%Xu;   // WORLD.%s' % (name, off, lk['world_field']))
            w('constexpr unsigned %s_last=%uu;   // %s' % (name, last, clean(lk.get('why', ''))))
            w('inline unsigned char *%s(unsigned char *root,unsigned id) {return slot(root,%s_table,id,%s_last);}' % (name, name, name))
        w('}')
        w('')
    for sid, sel in config['structs'].items():
        s = structs.get(sid)
        if not s:
            raise Reject('%s: not in the library extract' % sid)
        ns = ident(sel['namespace'])
        w('namespace %s {   // %s %s: library stride %s, anchor %s' % (ns, sid, clean(s.get('ko', '')), clean(s.get('stride')), clean(s.get('anchor'))))
        seen = set()
        for want in sel['fields']:
            lib = next((x for x in s['fields'] if x['name'] == want['library']), None)
            if not lib:
                raise Reject('%s.%s: not in the library extract' % (sid, want['library']))
            off, kind, count = field_spec(s, lib, want)
            name = ident(want.get('as', lib['name']))
            if name in seen:
                raise Reject('%s.%s: accessor name used twice' % (sid, name))
            seen.add(name)
            note = clean(re.split(r'\.\s', clean(lib.get('meaning') or ''))[0][:90])
            ack = (' Conflict note: ' + clean(want['conflict_ack'])) if want.get('conflict_ack') else ''
            w('// %s +0x%X %s: %s (library conf %s).%s' % (clean(lib['name']), off, clean(lib['width']), note, clean(lib['conf']), ack))
            w('constexpr unsigned %s_off=0x%Xu;' % (name, off))
            if kind == 'utf16':
                w('constexpr unsigned %s_len=%uu;   // UTF-16 characters (library utf16[%u] counts bytes)' % (name, count // 2, count))
                w('inline const text16 *%s(const unsigned char *p) {return reinterpret_cast<const text16 *>(p+%s_off);}' % (name, name))
            elif count == 1:
                ctype = SCALAR[kind][0]
                w('inline %s %s(const unsigned char *p) {return load<%s>(p,%s_off);}' % (ctype, name, ctype, name))
            else:
                ctype, size = SCALAR[kind]
                w('constexpr unsigned %s_count=%uu;' % (name, count))
                w('inline %s %s(const unsigned char *p,unsigned i) {return i<%s_count?load<%s>(p,%s_off+i*%uu):%s(0);}'
                  % (ctype, name, name, ctype, name, size, ctype))
        w('}')
        w('')
    w('}   // namespace game_view')
    return '\n'.join(out) + '\n'


def git(library, *args):
    """Run git on the library checkout (git reads its objects; nothing in the library is executed). Fails loudly."""
    try:
        r = subprocess.run(['git', '-C', library] + list(args), capture_output=True, check=True)
    except FileNotFoundError:
        raise Reject('git is not installed')
    except subprocess.CalledProcessError as e:
        raise Reject('git %s failed: %s' % (' '.join(args), e.stderr.decode('utf-8', 'replace').strip()))
    return r.stdout


def refresh(library, commit_arg=None):
    commit = git(library, 'rev-parse', '--verify', (commit_arg or 'HEAD') + '^{commit}').decode().strip()
    raw = git(library, 'show', '%s:%s' % (commit, LIB_FILE))   # the committed file, not the working tree
    data = json.loads(raw.decode('utf-8'))
    config = load_json(CONFIG)
    check_config(config)
    keep = set(config['structs']) | ({'WORLD'} if config.get('lookups') else set())
    extract = {
        '_source': {'repo': 'https://github.com/t3ferii/san14-grand-library', 'commit': commit, 'file': LIB_FILE,
                    'license': LICENSE_NOTE},
        'meta': data['meta'],
        'structs': [s for s in data['structs'] if s['id'] in keep],
    }
    text = json.dumps(extract, ensure_ascii=False, indent=1) + '\n'
    os.makedirs(os.path.dirname(EXTRACT), exist_ok=True)
    with open(EXTRACT, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    lock = {'repo': extract['_source']['repo'], 'commit': commit, 'baseline_build': data['meta'].get('baseline_build', ''),
            'license': 'docs CC BY 4.0 (San14 Grand Library contributors)', 'library_file': LIB_FILE, 'library_sha256': sha256_bytes(raw),
            'extract_sha256': sha256_bytes(text.encode('utf-8'))}
    with open(LOCK, 'w', encoding='utf-8', newline='\n') as f:
        f.write(json.dumps(lock, ensure_ascii=False, indent=1) + '\n')
    print('extract: %d structs from %s @ %s' % (len(extract['structs']), LIB_FILE, commit[:12]))


def build():
    lock = load_json(LOCK)
    if sha256_file(EXTRACT) != lock['extract_sha256']:
        raise Reject('structs_extract.json differs from lock.json; refresh it from a library checkout, do not edit it')
    return render(load_json(CONFIG), load_json(EXTRACT), lock)


def selftest():
    s = {'id': 'T', 'fields': [
        {'off': '+0x10', 'width': 'u16', 'name': 'a', 'conf': '확정'},
        {'off': '+0x20', 'width': 'u8', 'name': 'guess', 'conf': '추정'},
        {'off': '+0x30', 'width': 'u8', 'name': 'mixed', 'conf': '확정(위치)/추정(의미)'},
        {'off': '+0x40 / +0x44', 'width': 'u8', 'name': 'two', 'conf': '확정'},
        {'off': '+0x50', 'width': 'u8', 'name': 'clash', 'conf': '확정'},
        {'off': '+0x60..+0x64', 'width': 'u8 x5', 'name': 'five', 'conf': '확정'},
        {'off': '+0x70..+0x73', 'width': 'u8 x5', 'name': 'short', 'conf': '확정'},
        {'off': '+0x80', 'width': 'bits', 'name': 'bits', 'conf': '확정'},
        {'off': '+0x5', 'width': 'u8', 'name': 'p5', 'conf': '확정'},
        {'off': '+0x90', 'width': 'u32', 'name': 'inner', 'conf': '확정'},
        {'off': '+0xA0', 'width': 'u16', 'name': 'noplus', 'conf': '확정'},
        {'off': '+0xB0', 'width': 'utf16[14]', 'name': 'text', 'conf': '확정'}],
        'conflicts': [['충돌', 'T +0x50 width differs; +0x92 is the high half; 0xA1 high byte; `279DE0` is a function', 'src']]}
    f = {x['name']: x for x in s['fields']}
    P = lambda off, **k: dict(expect_off=off, **k)
    cases = [('accepted', 'a', P('0x10'), (0x10, 'u16', 1)), ('guess', 'guess', P('0x20'), None), ('mixed conf', 'mixed', P('0x30'), None),
             ('two offsets', 'two', P('0x40'), None), ('conflict without ack', 'clash', P('0x50'), None),
             ('conflict with ack', 'clash', P('0x50', conflict_ack='u8 read is the same in both readings'), (0x50, 'u8', 1)),
             ('range', 'five', P('0x60'), (0x60, 'u8', 5)), ('range too short', 'short', P('0x70'), None), ('bits', 'bits', P('0x80'), None),
             ('expected offset differs', 'a', P('0x12'), None), ('expected offset missing', 'a', {}, None),
             ('+0x5 is not the conflict at +0x50', 'p5', P('0x5'), (0x5, 'u8', 1)),
             ('conflict inside a u32', 'inner', P('0x90'), None), ('conflict written without +', 'noplus', P('0xA0'), None),
             ('utf16 without chars', 'text', P('0xB0'), None), ('utf16 chars wrong', 'text', P('0xB0', chars=14), None),
             ('utf16 chars right', 'text', P('0xB0', chars=7), (0xB0, 'utf16', 14))]
    bad = 0
    for label, name, want, expect in cases:
        try:
            got = field_spec(s, f[name], want)
        except Reject:
            got = None
        ok = got == expect
        bad += not ok
        print('%s %s' % ('PASS' if ok else 'FAIL', label))
    world = {'id': 'WORLD', 'fields': [{'off': '+0x158', 'width': 'u64 table', 'name': 'lk', 'conf': '확정'},
                                       {'off': '+0x10', 'width': '-', 'name': 'nottable', 'conf': '확정'},
                                       {'off': '+0x300', 'width': 'ptr table', 'name': 'cities', 'conf': '확정', 'meaning': '도시 표. 도시 id 0~0x33'},
                                       {'off': '+0x400', 'width': 'ptr table', 'name': 'clashing', 'conf': '확정'}],
             'conflicts': [['충돌', 'WORLD +0x404 table name differs', 'src']]}
    for label, name, want, expect in [('world table', 'lk', {'expect_off': '0x158'}, 0x158), ('world not a table', 'nottable', {'expect_off': '0x10'}, None),
                                      ('world missing', 'zz', {}, None), ('world table not pinned', 'lk', {}, None),
                                      ('world last matches library', 'cities', {'expect_off': '0x300', 'last': '0x33'}, 0x300),
                                      ('world last differs from library', 'cities', {'expect_off': '0x300', 'last': '61'}, None),
                                      ('world conflict needs ack', 'clashing', {'expect_off': '0x400'}, None),
                                      ('world conflict acked', 'clashing', {'expect_off': '0x400', 'conflict_ack': 'name only'}, 0x400)]:
        try:
            got = world_spec(world, name, want)
        except Reject:
            got = None
        ok = got == expect
        bad += not ok
        print('%s %s' % ('PASS' if ok else 'FAIL', label))
    for label, name in [('identifier upper case', 'Bad'), ('identifier ok', 'good_1')]:
        try:
            ident(name)
            got = True
        except Reject:
            got = False
        ok = got == (name == 'good_1')
        bad += not ok
        print('%s %s' % ('PASS' if ok else 'FAIL', label))
    for label, cfg, ok_expected in [('config ok', {'structs': {'T': {'namespace': 't', 'fields': [{'library': 'a', 'expect_off': '0x10'}]}}}, True),
                                    ('misspelled expect_of', {'structs': {'T': {'namespace': 't', 'fields': [{'library': 'a', 'expect_of': '0x10'}]}}}, False),
                                    ('unknown top key', {'structs': {}, 'lookup': []}, False)]:
        try:
            check_config(cfg)
            got = True
        except Reject:
            got = False
        ok = got == ok_expected
        bad += not ok
        print('%s %s' % ('PASS' if ok else 'FAIL', label))
    c = clean('ends with a backslash \\\nand a newline')
    ok = '\\' not in c and '\n' not in c
    bad += not ok
    print('%s comment text cleaned' % ('PASS' if ok else 'FAIL'))
    print('selftest: %s' % ('ok' if not bad else '%d failed' % bad))
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--refresh', action='store_true')
    ap.add_argument('--library')
    ap.add_argument('--commit', help='library commit for --refresh (default HEAD)')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    try:
        if a.refresh:
            if not a.library:
                raise Reject('--refresh needs --library <library checkout>')
            refresh(a.library, a.commit)
        text = build()
    except Reject as e:
        print('game_view: ' + str(e))
        return 1
    if a.check:
        try:
            with open(HEADER, encoding='utf-8', newline='') as f:
                cur = f.read()
        except FileNotFoundError:
            cur = ''
        if cur != text:
            print('game_view: src/game_view.h differs from the generator; run tools/gen_game_view.py')
            return 1
        print('game_view: ok')
        return 0
    with open(HEADER, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print('game_view: wrote src/game_view.h')
    return 0


if __name__ == '__main__':
    sys.exit(main())
