#!/usr/bin/env python
"""Writable globals defined in more than one DLL (docs/PACKAGE_RULES.md section 1.1, refactor stage 1.5).

A C++17 `inline` variable or a `static` global of a shared header is one copy PER DLL IMAGE. When a feature package includes
such a header it gets a private copy nobody else updates (core_services subscription lists, mod_features, log state, the
layout_client handle, settings caches). This tool reads the COFF object files of each DLL (MSVC .obj, also mingw-w64 .o) and
fails when the same writable data symbol is defined in two DLLs:

  external    an external data symbol (inline variable COMDAT, `extern` definition, class static member) in a writable section
  static      a file-local data symbol (namespace-scope `static`, anonymous namespace) in a writable section; reported because
              a header's static is the same object source in both DLLs (names are mangled with their namespace, so a match of
              the full name is rarely a coincidence)

Writable = section characteristics IMAGE_SCN_MEM_WRITE (.data, .bss, writable COMDAT sections). Read-only data (.rdata),
code and debug sections are ignored, and so are compiler-made symbols (string literals, guards, `$`/`.` names, `__`
runtime names).

    python -B -X utf8 tools/check_duplicate_globals.py --dll NAME=DIR_OR_OBJ[,DIR_OR_OBJ...] --dll NAME=... [--allow FILE] [--json OUT]
    python -B -X utf8 tools/check_duplicate_globals.py selftest
A DIR is searched for *.obj and *.o (not recursively). --allow is a json list of {"symbol", "dlls": [...], "reason"}: an
intended copy (e.g. a per-DLL log prefix). An allow entry without a reason, or one that matches nothing, fails.
Exit 0 = no unallowed duplicate. Standard library only.
"""
import argparse
import glob
import json
import os
import struct
import sys

IMAGE_SCN_CNT_CODE = 0x20
IMAGE_SCN_MEM_WRITE = 0x80000000
IMAGE_SCN_LNK_INFO = 0x200
IMAGE_SCN_LNK_REMOVE = 0x800
SYM_EXTERNAL, SYM_STATIC = 2, 3
BIGOBJ_CLASSID = bytes.fromhex('c7a1bad1eedba943 8a96c76f5d9cf9a6'.replace(' ', ''))  # ANON_OBJECT_HEADER_BIGOBJ ClassID


def read_coff(data):
    """-> list of (name, storage_class, section_flags) for data symbols defined in a section of this object."""
    big = len(data) >= 56 and data[0:4] == b'\x00\x00\xff\xff' and data[12:28] == BIGOBJ_CLASSID
    if big:
        nsect, symptr, nsym = struct.unpack_from('<III', data, 44)
        sect_off, sym_size, sect_field = 56, 20, 'i'
    else:
        machine, nsect, _, symptr, nsym, opt, _ = struct.unpack_from('<HHIIIHH', data, 0)
        if machine not in (0x8664, 0x14c, 0xaa64) or symptr == 0:
            raise ValueError('not a COFF object')
        sect_off, sym_size, sect_field = 20 + opt, 18, 'h'
    flags = []
    for i in range(nsect):
        flags.append(struct.unpack_from('<I', data, sect_off + 40 * i + 36)[0])
    strtab = symptr + nsym * sym_size
    out, i = [], 0
    while i < nsym:
        off = symptr + i * sym_size
        raw = data[off:off + 8]
        if raw[:4] == b'\x00\x00\x00\x00':
            p = strtab + struct.unpack_from('<I', raw, 4)[0]
            name = data[p:data.index(b'\x00', p)].decode('latin-1')
        else:
            name = raw.rstrip(b'\x00').decode('latin-1')
        if big:
            value, sect, typ, cls, naux = struct.unpack_from('<IiHBB', data, off + 8)
        else:
            value, sect, typ, cls, naux = struct.unpack_from('<IhHBB', data, off + 8)
        if sect > 0 and cls in (SYM_EXTERNAL, SYM_STATIC) and (typ >> 4) != 2 and sect <= nsect:   # 2 = function
            f = flags[sect - 1]
            out.append((name, cls, f, naux))
        i += 1 + naux
    return out


def interesting(name, cls, f, naux):
    if not (f & IMAGE_SCN_MEM_WRITE) or (f & IMAGE_SCN_CNT_CODE) or (f & (IMAGE_SCN_LNK_INFO | IMAGE_SCN_LNK_REMOVE)):
        return False
    if cls == SYM_STATIC and naux:          # section definition symbol (.data, .bss, COMDAT section names)
        return False
    if not name or name[0] in '.$' or name.startswith(('??_C@', '__', '_TSS', '?$TSS', '_Init_thread', '??_R', '??_7')):
        return False
    if name.startswith(('_ZGV', '_ZTV', '_ZTI', '_ZTS', '.L', 'L_', '__emutls')):   # mingw guards, vtables, RTTI, locals
        return False
    if '$' in name and not name.startswith('?'):
        return False
    return True


def objects(spec):
    files = []
    for part in spec.split(','):
        part = part.strip()
        if os.path.isdir(part):
            files += sorted(glob.glob(os.path.join(part, '*.obj')) + glob.glob(os.path.join(part, '*.o')))
        elif part:
            files.append(part)
    return files


def collect(dlls):
    """dlls: {name: [object paths]} -> {(kind, symbol): {dll: [object]}}"""
    seen = {}
    for dll, files in dlls.items():
        for path in files:
            with open(path, 'rb') as fh:
                data = fh.read()
            for name, cls, f, naux in read_coff(data):
                if not interesting(name, cls, f, naux):
                    continue
                kind = 'external' if cls == SYM_EXTERNAL else 'static'
                seen.setdefault((kind, name), {}).setdefault(dll, []).append(os.path.basename(path))
    return seen


def check(dlls, allow):
    seen = collect(dlls)
    dup = [(k, n, sorted(d)) for (k, n), d in sorted(seen.items()) if len(d) > 1]
    problems, used = [], set()
    for i, a in enumerate(allow):
        if not a.get('reason'):
            problems.append('allow entry %s has no reason' % a.get('symbol'))
    bad = []
    for kind, name, ds in dup:
        hit = [i for i, a in enumerate(allow) if a.get('symbol') == name and set(a.get('dlls', ds)) >= set(ds)]
        if hit:
            used.update(hit)
        else:
            bad.append({'kind': kind, 'symbol': name, 'dlls': ds,
                        'objects': {d: sorted(set(seen[(kind, name)][d])) for d in ds}})
    for i, a in enumerate(allow):
        if i not in used:
            problems.append('allow entry %s matches no duplicate (remove it)' % a.get('symbol'))
    return {'status': 'duplicate_globals_passed' if not bad and not problems else 'duplicate_globals_failed',
            'dlls': {d: len(f) for d, f in dlls.items()}, 'symbols': len(seen), 'duplicates': bad,
            'allowed': len(used), 'problems': problems}


def make_obj(syms, sections):
    """Tiny AMD64 COFF writer for the selftest. sections: [flags]; syms: [(name, section, class, naux)]."""
    nsect = len(sections)
    hdr_size, sect_size = 20, 40 * nsect
    symptr = hdr_size + sect_size
    strtab = b''
    symbytes = b''
    count = 0
    for name, sect, cls, naux in syms:
        nb = name.encode()
        if len(nb) <= 8:
            raw = nb.ljust(8, b'\x00')
        else:
            raw = b'\x00\x00\x00\x00' + struct.pack('<I', 4 + len(strtab))
            strtab += nb + b'\x00'
        symbytes += raw + struct.pack('<IhHBB', 0, sect, 0, cls, naux) + b'\x00' * (18 * naux)
        count += 1 + naux
    out = struct.pack('<HHIIIHH', 0x8664, nsect, 0, symptr, count, 0, 0)
    for i, f in enumerate(sections):
        out += ('.s%d' % i).encode().ljust(8, b'\x00') + struct.pack('<IIIIIIHHI', 0, 0, 0, 0, 0, 0, 0, 0, f)
    return out + symbytes + struct.pack('<I', 4 + len(strtab)) + strtab


def selftest():
    import tempfile
    W = IMAGE_SCN_MEM_WRITE | 0x40     # writable initialized data
    R = 0x40000040                     # read-only data
    X = IMAGE_SCN_CNT_CODE | 0x20000000
    d = tempfile.mkdtemp(prefix='dupglob_')

    def obj(dll, name, syms, sections=(W, R, X)):
        os.makedirs(os.path.join(d, dll), exist_ok=True)
        p = os.path.join(d, dll, name)
        with open(p, 'wb') as f:
            f.write(make_obj(syms, list(sections)))
        return p

    obj('conv', 'a.obj', [('?mod_features@@3UModFeatures@@A', 1, 2, 0), ('?tbl@@3QBHB', 2, 2, 0), ('?fn@@YAXXZ', 3, 2, 0),
                          ('?state@log@@3HA', 1, 3, 0), ('.data', 1, 3, 1), ('??_C@_03abc', 2, 3, 0), ('only_conv_long_name', 1, 2, 0)])
    obj('pkg', 'b.obj', [('?mod_features@@3UModFeatures@@A', 1, 2, 0), ('?tbl@@3QBHB', 2, 2, 0), ('?fn@@YAXXZ', 3, 2, 0),
                         ('?state@log@@3HA', 1, 3, 0), ('.data', 1, 3, 1), ('??_C@_03abc', 2, 3, 0)])
    obj('pkg', 'c.o', [('_ZN8services8map_tickE', 1, 2, 0), ('_ZGVZ1fvE1x', 1, 2, 0)])
    obj('conv', 'd.o', [('_ZN8services8map_tickE', 1, 2, 0), ('_ZGVZ1fvE1x', 1, 2, 0)])
    dlls = {'conv': objects(os.path.join(d, 'conv')), 'pkg': objects(os.path.join(d, 'pkg'))}
    cases = []
    r = check(dlls, [])
    got = sorted((x['kind'], x['symbol']) for x in r['duplicates'])
    cases.append(('finds data dups only', got == [('external', '?mod_features@@3UModFeatures@@A'),
                                                   ('external', '_ZN8services8map_tickE'), ('static', '?state@log@@3HA')], got))
    r = check(dlls, [{'symbol': '?state@log@@3HA', 'reason': 'per-DLL log prefix'}])
    cases.append(('allow with reason', len(r['duplicates']) == 2 and r['allowed'] == 1 and not r['problems'], r))
    r = check(dlls, [{'symbol': '?state@log@@3HA'}, {'symbol': 'gone', 'reason': 'x'}])
    cases.append(('allow problems', len(r['problems']) == 2 and r['status'] == 'duplicate_globals_failed', r['problems']))
    r = check({'conv': dlls['conv']}, [])
    cases.append(('one dll passes', r['status'] == 'duplicate_globals_passed', r['status']))
    long_name = '?a_very_long_symbol_name@ns@@3HA'
    p = obj('x', 'e.obj', [(long_name, 1, 2, 0)])
    cases.append(('long names', read_coff(open(p, 'rb').read())[0][0] == long_name, None))
    bad = [(n, g) for n, ok, g in cases if not ok]
    print(json.dumps({'status': 'selftest_passed' if not bad else 'selftest_failed', 'cases': len(cases), 'bad': bad}))
    return 0 if not bad else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('cmd', nargs='?', default='check', choices=['check', 'selftest'])
    ap.add_argument('--dll', action='append', default=[], help='NAME=DIR_OR_OBJ[,DIR_OR_OBJ...]')
    ap.add_argument('--allow', help='json list of intended copies')
    ap.add_argument('--json', help='write the full result here')
    a = ap.parse_args()
    if a.cmd == 'selftest':
        return selftest()
    if len(a.dll) < 2:
        ap.error('give at least two --dll NAME=OBJECTS')
    dlls = {}
    for spec in a.dll:
        name, _, paths = spec.partition('=')
        dlls[name] = objects(paths)
        if not dlls[name]:
            ap.error('no object files for ' + name)
    allow = []
    if a.allow:
        with open(a.allow, encoding='utf-8') as f:
            allow = json.load(f)
    res = check(dlls, allow)
    if a.json:
        with open(a.json, 'w', encoding='utf-8', newline='\n') as f:
            json.dump(res, f, ensure_ascii=False, indent=1)
    for x in res['duplicates']:
        print('%-8s %s  in %s' % (x['kind'], x['symbol'], ', '.join(x['dlls'])))
    for p in res['problems']:
        print('ALLOW    ' + p)
    print(json.dumps({k: res[k] for k in ('status', 'dlls', 'symbols', 'allowed')} | {'duplicates': len(res['duplicates'])}))
    return 0 if res['status'] == 'duplicate_globals_passed' else 1


if __name__ == '__main__':
    sys.exit(main())
