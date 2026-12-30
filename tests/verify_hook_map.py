#!/usr/bin/env python
"""Self test of tools/hook_map.py (check redesign package A, 2026-11-06, docs/HISTORY.md section 7 A).

Builds a small synthetic source tree (a miniature of src/ + development/, two builds) under
build/development/hookmap_selftest/<case>/ and checks:
  - the clean tree gives no error and no warning,
  - each rule R1..R14 fires exactly once (one distinct finding group, no other error) when the matching defect is added,
  - a policy entry suppresses an error (and is counted), a policy entry that matches nothing is reported as stale,
  - a hook_sites.json entry that matches nothing is reported as stale.
Writes only below build/development/hookmap_selftest. No game, no EXE (R13 uses an in-memory reader). Standard library only.
"""
import os, sys, json, shutil, re, collections

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import hookmap_extract as X          # noqa: E402
import hook_map as H                 # noqa: E402

BASE = os.path.join(ROOT, 'build', 'development', 'hookmap_selftest')
OLD, NEW = '1fbe6be7', '1a4a447d'
IDS = ['6000', '9002', 'A000', 'A010', 'B000', 'B002', 'B008', 'C000', 'D00E', 'F000', 'F010', 'F100']     # old-build RVAs
NEW_DELTA = 0x100


def data_inl(kinds=None):
    k = dict(KINDS)
    k.update(kinds or {})
    entries = ','.join('{0x%s,%d,0,0,0u,0u,0u,0}' % (g, ('func', 'mid', 'slot', 'data').index(k[g])) for g in IDS)
    n = len(IDS)
    enum = ','.join('GA_%s=%d' % (g, i) for i, g in enumerate(IDS)) + ',GA_COUNT=%d' % n
    old = ','.join('0x%s' % g for g in IDS)
    new = ','.join('0x%X' % (int(g, 16) + NEW_DELTA) for g in IDS)
    return ('// synthetic game_addresses_data.inl\nenum GaId : unsigned {\n%s};\n'
            'static const unsigned ga_val_%s[GA_COUNT]={\n%s};\nstatic const unsigned ga_val_%s[GA_COUNT]={\n%s};\n'
            'enum : unsigned {GA_OBSERVER_COUNT=1};\nstruct GaObserver {unsigned rva[2];unsigned char len;unsigned char bytes[16];};\n'
            'static const GaObserver ga_observers[GA_OBSERVER_COUNT]={{{0x9000,0x9100},5,{0x40,0x55,0x56,0x57,0x41,0,0,0,0,0,0,0,0,0,0,0}}};\n'
            'static const GaEntry ga_entries[GA_COUNT]={%s};\n') % (enum, OLD, old, NEW, new, entries)


REGISTRY = '''#pragma once
#include "layout_api.h"
enum LayoutRowKind : unsigned char {LR_VT=1,LR_CALL=2,LR_JUMP=3};
struct LayoutRow {const char *owner;unsigned char kind;uint32_t rva,original,flags;};
enum : uint32_t {
    LF_C=LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE,
    LF_CY=LF_C|LAYOUT_YIELD_IF_PEER,
    LF_CW=LF_C|LAYOUT_NEED_WHITELIST
};
static const LayoutRow layout_rows[]={
    {"alpha",LR_VT,GA(GA_A000),GA(GA_F000),LF_CY},
    {"alpha",LR_CALL,GA(GA_B000),GA(GA_F100),LF_C},
    {"beta",LR_VT,GA(GA_A010),GA(GA_F010),LF_CW},
};
static const unsigned layout_row_count=sizeof(layout_rows)/sizeof(layout_rows[0]);
static const uint32_t layout_blocked_entries[]={GA(GA_6000)};
'''
CORE = '''static const unsigned kMaxHooks=384;
static const PeerRule peer_rules[]={
    {"alpha",1,{R1_MOD(L"Alpha.ini")}},
};
static const uint32_t blocked_entries[]={GA(GA_6000)};
'''
CLIENT = 'static const unsigned kMaxHandles=384;\n'
ADAPTER = '''#include "game_addresses.h"
#include "layout_registry.h"
#include "native_layout_client.inl"
#ifdef SPLIT_BASE
#include "native_alpha.inl"
#include "native_beta.inl"
#include "native_c.inl"
#endif
'''
ALPHA = '''static bool register_alpha() {
    if(layout_client::vt(GA(GA_A000),reinterpret_cast<void *>(&alpha_vt),&next_vt)<=0 ||
       layout_client::call(GA(GA_B000),reinterpret_cast<void *>(&alpha_call),&next_call)<=0)return false;
    return true;
}
'''
BETA = '''static bool register_beta() {
    return layout_client::vt(GA(GA_A010),reinterpret_cast<void *>(&beta_vt),&next_beta)>0;
}
'''
C_FILE = '''static const unsigned char kExpect[16]={0x40,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8D,0x6C,0x24};
static bool prepare_c(Obj relay) {
    if(ga::mcmp(image,GA_C000,0,kExpect,16))return false;
    return prepare_link(link,GA(GA_C000),0xE9,relay);
}
'''
FILES = {'src/game_addresses_data.inl': None, 'src/layout_registry.h': REGISTRY, 'src/native_layout_core.inl': CORE,
         'src/native_layout_client.inl': CLIENT, 'src/native_adapter.cpp': ADAPTER, 'src/native_alpha.inl': ALPHA,
         'src/native_beta.inl': BETA, 'src/native_c.inl': C_FILE,
         'src/layout_main.cpp': '#include "native_layout_core.inl"\n',
         'src/ccz_module.cpp': '#include "game_addresses.h"\n',
         'development/hook_sites.json': json.dumps({'schema': 1, 'bindings': [], 'ignore_calls': [], 'com_sites': []}),
         'development/foreign_hooks.json': json.dumps({'schema': 1, 'mods': {}, 'sites': [], 'relations': []}),
         'development/hook_policy.json': json.dumps({'schema': 1, 'entries': []})}
KINDS = {'A000': 'slot', 'A010': 'slot', 'B000': 'mid', 'B002': 'mid', 'B008': 'mid', 'C000': 'func', 'D00E': 'func', 'F000': 'func',
         'F010': 'func', 'F100': 'func', '6000': 'func', '9002': 'mid'}


def write_tree(case, edits=None, extra=None, kinds=None):
    d = os.path.join(BASE, case)
    if os.path.isdir(d):
        shutil.rmtree(d)
    files = dict(FILES)
    files['src/game_addresses_data.inl'] = data_inl(kinds)
    for path, fn in (edits or {}).items():
        files[path] = fn(files[path]) if callable(fn) else fn
    files.update(extra or {})
    for path, text in files.items():
        p = os.path.join(d, path)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
    return d


class FakeReader:
    """in-memory EXE of both builds, filled from the registry rows themselves (correct bytes), then corrupted on request."""

    def __init__(self, root, corrupt=None):
        self.mem = {OLD: bytearray(0x20000), NEW: bytearray(0x20000)}
        mp = X.build_map(root)
        for s in mp.sites:
            if s['via'] != 'layout' or not s.get('original'):
                continue
            for b in (OLD, NEW):
                r, o = s['rva'].get(b), s['original']['rva'].get(b)
                if r is None or o is None:
                    continue
                if s['kind'] == 'vt':
                    self.mem[b][r:r + 8] = (H.IMAGE_BASE + o).to_bytes(8, 'little')
                elif s['kind'] == 'call':
                    self.mem[b][r] = 0xE8
                    self.mem[b][r + 1:r + 5] = ((o - (r + 5)) & 0xFFFFFFFF).to_bytes(4, 'little')
        for b in (OLD, NEW):                                   # direct CALL sites must start with E8 (none here)
            pass
        for (b, r, data) in (corrupt or []):
            self.mem[b][r:r + len(data)] = data

    def raw(self, build, rva, n):
        return bytes(self.mem[build][rva:rva + n])


def run_case(case, edits=None, extra=None, kinds=None, corrupt=None):
    root = write_tree(case, edits, extra, kinds)
    reader = FakeReader(root, corrupt) if corrupt is not None else None
    res = H.analyse(root, nexe=reader is None, reader=reader)
    return res


def groups(res, rule, sev):
    g = set()
    for f in res['findings']:
        if f['rule'] == rule and f['severity'] == sev:
            g.add((tuple(f['keys']), tuple(f['owners'])))
    return g


def other_errors(res, rule):
    return sorted({(f['rule'], f['msg'][:90]) for f in res['findings'] if f['severity'] == 'error' and f['rule'] != rule})


CASES = []


def case(rule, sev='error'):
    def deco(fn):
        CASES.append((rule, sev, fn))
        return fn
    return deco


def add_include(name):
    return lambda o: o.replace('#include "native_c.inl"', '#include "native_c.inl"\n#include "%s"' % name)


def append(path, text):
    return lambda old: old + text


# ---------------------------------------------------------------- the defects (one per rule)
@case('R1')
def c_r1():
    return run_case('r1', edits={'src/native_adapter.cpp': add_include('native_d.inl')},
                    extra={'src/native_d.inl': 'static bool prepare_d() {\n    return patch_pointer(GA(GA_A000),GA(GA_F000),x);\n}\n'})


@case('R2')
def c_r2():
    return run_case('r2', edits={'src/native_adapter.cpp': lambda o: o.replace('#include "native_c.inl"', '#include "native_c.inl"\n#include "native_d.inl"')},
                    extra={'src/native_d.inl': 'static bool prepare_d(Obj relay) {\n    if(ga::mcmp(image,GA_B002,0,k,16))return false;\n    return prepare_link(l,GA(GA_B002),0xE9,relay);\n}\n'})


@case('R3')
def c_r3():
    return run_case('r3', edits={'src/native_adapter.cpp': lambda o: o.replace('#include "native_c.inl"', '#include "native_c.inl"\n#include "native_d.inl"')},
                    extra={'src/native_d.inl': 'static bool prepare_d(Obj relay) {\n    if(ga::mcmp(image,GA_B008,0,k,16))return false;\n    return prepare_link(l,GA(GA_B008),0xE9,relay);\n}\n'})


@case('R4')
def c_r4():
    return run_case('r4', edits={'src/native_adapter.cpp': lambda o: o.replace('#include "native_c.inl"', '#include "native_c.inl"\n#include "native_d.inl"')},
                    extra={'src/native_d.inl': 'static bool prepare_d(Obj relay) {\n    if(ga::mcmp(image,GA_D00E,0,k,16))return false;\n    return prepare_link(l,GA(GA_D00E),0xE9,relay);\n}\n'})


@case('R5')
def c_r5():
    return run_case('r5', edits={'src/native_adapter.cpp': lambda o: o.replace('#include "native_c.inl"', '#include "native_c.inl"\n#include "native_d.inl"')},
                    extra={'src/native_d.inl': 'static bool prepare_d(Obj relay) {\n    if(ga::mcmp(image,GA_6000,0,k,16))return false;\n    return prepare_link(l,GA(GA_6000),0xE9,relay);\n}\n'})


@case('R6')
def c_r6():
    return run_case('r6', edits={'src/native_adapter.cpp': lambda o: o.replace('#include "native_c.inl"', '#include "native_c.inl"\n#include "native_d.inl"')},
                    extra={'src/native_d.inl': 'static bool prepare_d(Obj relay) {\n    if(ga::mcmp(image,GA_9002,0,k,16))return false;\n    return prepare_link(l,GA(GA_9002),0xE9,relay);\n}\n'})


@case('R7')
def c_r7():
    fh = json.dumps({'schema': 2, 'mods': {'m1': {'label': 'foreign', 'complete': False}},
                     'sites': [{'id': 'm1_vt_A000', 'mod': 'm1', 'kind': 'vt', 'rva': {OLD: 'A000', NEW: '%X' % (0xA000 + NEW_DELTA)}, 'len': 8}], 'relations': []})
    return run_case('r7', edits={'development/foreign_hooks.json': fh})


@case('R8')
def c_r8():
    # beta's NEED_WHITELIST row is registered from code that only the combat DLL compiles
    return run_case('r8', edits={'src/native_adapter.cpp': lambda o: o.replace('#include "native_beta.inl"', '#endif\n#ifdef SPLIT_COMBAT\n#include "native_beta.inl"\n#endif\n#ifdef SPLIT_BASE')})


@case('R8')
def c_r8_relay():
    # a relay entry (package_boundary.json, s56a) excuses a SAN14F_ package only: the same combat registration still fails
    slots = json.dumps({'relay_entries': [{'slot': 'beta:GA_A010', 'args': 4, 'reason': 'test'}]})
    return run_case('r8_relay', edits={'src/native_adapter.cpp': lambda o: o.replace('#include "native_beta.inl"', '#endif\n#ifdef SPLIT_COMBAT\n#include "native_beta.inl"\n#endif\n#ifdef SPLIT_BASE')},
                    extra={'development/package_boundary.json': slots})


@case('R9')
def c_r9():
    return run_case('r9', edits={'src/native_alpha.inl': lambda o: o.replace('layout_client::call(GA(GA_B000),reinterpret_cast<void *>(&alpha_call),&next_call)<=0)', 'false)')})


@case('R10')
def c_r10():
    return run_case('r10', edits={'src/ccz_module.cpp': '#include "game_addresses.h"\n#include "native_c_links.inl"\n'},
                    extra={'src/native_c_links.inl': C_FILE.replace('prepare_c', 'prepare_c_ccz')})


@case('R11')
def c_r11():
    return run_case('r11', edits={'src/native_layout_core.inl': lambda o: o.replace('kMaxHooks=384', 'kMaxHooks=2')})


@case('R12')
def c_r12():
    return run_case('r12', kinds={'A000': 'func'})


@case('R13')
def c_r13():
    return run_case('r13', corrupt=[(OLD, 0xA000, (0x1234).to_bytes(8, 'little'))])


@case('R14')
def c_r14():
    return run_case('r14', edits={'src/native_c.inl': lambda o: o.replace('    if(ga::mcmp(image,GA_C000,0,kExpect,16))return false;\n', '')})


# ---------------------------------------------------------------- driver
EDITOR = '''#include "game_addresses.h"
static const char *const Owner="editor_x";
static void install() {
    if(!layout || !layout->hook_vtable)return;
    layout->hook_vtable(Owner,GA(GA_A000)+0x20,GA(GA_F000),x,&next,LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE);
%s}
'''
ROW = 'struct Row {unsigned id,at;bool jump;};\nstatic const Row rows[]={{GA_B008,0,false},{%s,4,true}};\n'
TERNARY = '    for(const Row &r:rows)(r.jump?layout->hook_jump:layout->hook_call)(Owner,GA(r.id)+r.at,GA(GA_F100),x,&next,LAYOUT_CHAIN_OK);\n'
ROWS = {'file': 'scenario_editor_dll.cpp', 'call': 'api::jump|api::call', 'arg': 'GA(r.id)+r.at', 'table': 'rows', 'field': 'id', 'add_field': 'at',
        'kind_field': {'field': 'jump', 'values': {'true': 'jmp5', 'false': 'call5'}}}


def closed_world(check):
    """manifest1223-1 (user 2026-12-23): a hook that the tool cannot read must stop the check. One omission each; every one of them passed before."""
    n = [0]

    def run(edits=None, extra=None, **sites):
        n[0] += 1
        e = dict(edits or {})
        e['development/hook_sites.json'] = json.dumps(dict({'schema': 1, 'bindings': [], 'ignore_calls': [], 'com_sites': []}, **sites))
        return run_case('closed%d' % n[0], edits=e, extra=extra)
    errors = lambda res: [f['msg'] for f in res['findings'] if f['severity'] == 'error']
    keys = lambda res: {(s['owner'], s['kind'], s['key']) for s in res['mp'].sites if s['dll'] != 'unreached'}

    def stops(text, msg, *a, **k):
        es = errors(run(*a, **k))
        check(len(es) == 1 and text in es[0], '%s (%s)' % (msg, [x[:110] for x in es] or 'no error'))
    editor = lambda body='', head='': {'src/scenario_editor_dll.cpp': EDITOR.replace('static void install', head + 'static void install') % body}

    res = run(extra=editor())
    check(not errors(res) and ('editor_x', 'vt', 'GA_A000+32') in keys(res), 'a hook of the editor DLL is a site, a null check of the API is none (%s)' % errors(res)[:2])
    res = run(extra=editor(TERNARY, ROW % 'GA_D00E'), bindings=[ROWS])
    check(not errors(res) and {('editor_x', 'call', 'GA_B008'), ('editor_x', 'jump', 'GA_D00E+4')} <= keys(res),
          'each row of a bound table is a site with its own kind and offset (%s)' % errors(res)[:2])
    stops('not resolvable', 'a call through ?: without a binding stops', extra=editor(TERNARY, ROW % 'GA_D00E'))
    es = errors(run(extra=editor(TERNARY, ROW % 'late_id'), bindings=[ROWS]))
    check(any('row 1 of table rows does not resolve' in x for x in es), 'a table row without an address stops')
    stops('rows give no site', 'a table of which a binding takes only a part stops', extra=editor(TERNARY, ROW % 'GA_D00E'), bindings=[dict(ROWS, where={'jump': 'false'})])
    stops('used as a value', 'a hook function of the API kept in a variable stops', extra=editor('    auto later=layout->hook_call;\n'))
    late = 'static void late(unsigned at){layout->hook_call(Owner,at,GA(GA_F100),x,&next,LAYOUT_CHAIN_OK);}\n'
    stops('not resolvable', 'a parameter is not the local of the same name in another function',
          extra=editor(head='static void other(){unsigned at=GA(GA_B008);use(at);}\n' + late))
    stops('not resolvable', 'a parameter hides the constant of the same name', extra=editor(head='static const unsigned at=GA(GA_B008);\n' + late))
    for what, arg, use, head, beta in (
            ('a parameter is not the constant of another file', 'unsigned k', 'k', '', 'static const unsigned k=GA(GA_B008);\n'),
            ('a parameter is not the array of another function', 'const unsigned *v', 'v[0]', 'static void o(){const unsigned v[]={GA(GA_B008)};use(v);}\n', ''),
            ('a parameter is not the array of another file', 'const unsigned *v', 'v[0]', '', 'static const unsigned v[]={GA(GA_B008)};\n'),
            ('a reference to an array is not the array of another file', 'const unsigned (&v)[2]', 'v[0]', '', 'static const unsigned v[]={GA(GA_B008)};\n'),
            ('a parameter hides the array of its file', 'const unsigned *v', 'v[0]', 'static const unsigned v[]={GA(GA_B008)};\n', '')):
        stops('not resolvable', what, edits={'src/native_beta.inl': append('', beta)} if beta else None,
              extra=editor(head=head + 'static void late(%s){layout->hook_call(Owner,%s,GA(GA_F100),x,&next,LAYOUT_CHAIN_OK);}\n' % (arg, use)))
    stops('not resolvable', 'a local without a readable value is not the constant of another file', edits={'src/native_beta.inl': append('', 'static const unsigned k=GA(GA_B008);\n')},
          extra=editor('    unsigned k=next_site();\n    layout->hook_call(Owner,k,GA(GA_F100),x,&next,LAYOUT_CHAIN_OK);\n'))
    stops('flags', 'flags that cannot be read stop', extra=editor('    layout->hook_call(Owner,GA(GA_B008),GA(GA_F100),x,&next,some_flags());\n'))
    stops('DLL_ROOTS', 'a new DLL of build_split.ps1 stops until the tool knows its source',
          extra={'tools/build_split.ps1': "Add-Job 'SAN14_New.dll' $f @() @((Join-Path $taskSrc 'new_dll.cpp')) @() -Dll\n"})
    res = run(edits={'src/native_beta.inl': append('', """static void late(unsigned at) {
    layout_client::span("beta",at,expect,5,relay,LF_Y);   // layout_rows is named in this file
}
""")})
    check(any('not resolvable' in x for x in errors(res)), 'a span whose address cannot be read stops, also in a file that names layout_rows')
    writer = append('', "static bool poke(unsigned at) {\n    DWORD old=0;\n    return VirtualProtect(image+at,8,PAGE_READWRITE,&old)!=0;\n}\n")
    judged = {'file': 'native_c.inl', 'function': 'poke', 'writes': 1, 'covers': 'own_memory', 'reason': 'self test'}
    stops('does not judge', 'a new function that can write protected memory stops', edits={'src/native_c.inl': writer})
    check(not errors(run(edits={'src/native_c.inl': writer}, raw_writes=[judged])), 'and passes once raw_writes judges it')
    stops('judge it again', 'one more write in a judged function stops', edits={'src/native_c.inl': writer}, raw_writes=[dict(judged, writes=2)])
    stops('names none', 'raw_writes "sites" without a site stops', edits={'src/native_c.inl': writer}, raw_writes=[dict(judged, covers='sites')])
    two = append('', """static bool one(Obj relay) {
    static const unsigned at[]={GA(GA_B002)};
    if(ga::mcmp(image,GA_B002,0,k,16))return false;
    return prepare_link(l,at[0],0xE9,relay);
}
static bool two() {
    static const unsigned at[]={GA(GA_B008),GA(GA_D00E)};
    return at[0]!=0;
}
""")
    res = run(edits={'src/native_c.inl': two})
    check(('c', 'jump', 'GA_B002') in keys(res), 'of two arrays with one name the visible one is read (%s)' % sorted(k for k in keys(res) if k[0] == 'c'))
    ign = {'file': 'native_c.inl', 'call': 'prepare_link', 'arg': 'at', 'reason': 'self test'}
    free = append('', "static bool any(Obj relay,unsigned at) {return prepare_link(l,at,0xE9,relay);}\n")
    stops('needs body_of', 'an ignored call that does not say where its sites are stops', edits={'src/native_c.inl': free}, ignore_calls=[ign])
    # the generator: a hook without a module is an error, and the lists hold every active hook
    import gen_module_manifests as G
    res, keep = run(extra=editor()), (H.analyse, G.read, G._HOOKS, list(G._GAPS), G.BUILD)
    try:
        for owned, want in ((['alpha', 'beta', 'c'], 1), (['alpha', 'beta', 'c', 'editor_x'], 0)):
            mods = {'m': {'hook_owners': owned, 'owns': []}}
            for s in res['mp'].sites:
                s['feature'] = 'm' if s['owner'] in owned else ''
            H.analyse, G.read, G._HOOKS, G._GAPS[:] = (lambda *a, **k: res), (lambda p: {'modules': mods, 'sites': []}), None, []
            hooks = G.hook_sites()
            check(sum(map(len, hooks.values())) == sum(s['dll'] != 'unreached' for s in res['mp'].sites) and len(G._GAPS) == want and
                  (not want or 'belongs to no module' in G._GAPS[0]), 'manifests: %s (%s)' % ('a hook of no module stops' if want else 'every hook has a module', G._GAPS[:1] or 'no gap'))
    finally:
        H.analyse, G.read, G._HOOKS, G._GAPS[:], G.BUILD = keep


def main():
    ok = True
    total = 0

    def check(cond, msg):
        nonlocal ok, total
        total += 1
        print('%s %s' % ('PASS' if cond else 'FAIL', msg))
        if not cond:
            ok = False

    base = run_case('clean')
    nonclean = [f for f in base['findings'] if f['severity'] in ('error', 'warn')]
    check(not nonclean, 'clean synthetic tree: no error, no warning (%s)' % ([(f['rule'], f['msg'][:70]) for f in nonclean][:3] or 'none'))
    check(len([s for s in base['mp'].sites if s['dll'] != 'unreached']) >= 4, 'clean tree: sites extracted (%d)' % len(base['mp'].sites))
    for rule, sev, fn in CASES:
        res = fn()
        g = groups(res, rule, sev)
        oe = other_errors(res, rule)
        check(len(g) == 1 and (sev != 'error' or not oe), '%s fires once (%s findings group%s, other errors: %s)' % (rule, len(g), '' if len(g) == 1 else 's', oe[:2] or 'none'))
    # schema 1 string = old-build (1fbe6be7) RVA: never read as a current-build address (the 2026-11-16 R7 blind spot)
    fh = json.dumps({'schema': 1, 'mods': {'m1': {'label': 'foreign', 'complete': False}},
                     'sites': [{'id': 'm1_vt_old', 'mod': 'm1', 'kind': 'vt', 'rva': '%X' % (0xA000 + NEW_DELTA), 'len': 8}], 'relations': []})
    res = run_case('r7_old_string', edits={'development/foreign_hooks.json': fh})
    r7n = [f for f in res['findings'] if f['rule'] == 'R7' and f.get('build') == NEW]
    check(not r7n, 'old-build RVA string is not compared at the current build (%d R7 findings at %s)' % (len(r7n), NEW))
    # policy suppression: the R1 defect becomes suppressed, the entry is counted, exit status would be 0
    pol = {'schema': 1, 'entries': [{'rule': 'R1', 'sites': ['GA_A000'], 'owners': ['alpha', 'd'], 'kind': 'accepted', 'reason': 'self test', 'decided': '2026-11-06', 'evidence': 'tests/verify_hook_map.py'}]}
    res = run_case('policy', edits={'src/native_adapter.cpp': lambda o: o.replace('#include "native_c.inl"', '#include "native_c.inl"\n#include "native_d.inl"'),
                                    'development/hook_policy.json': json.dumps(pol)},
                   extra={'src/native_d.inl': 'static bool prepare_d() {\n    return patch_pointer(GA(GA_A000),GA(GA_F000),x);\n}\n'})
    errs = [f for f in res['findings'] if f['severity'] == 'error']
    sup = [f for f in res['findings'] if f['severity'] == 'suppressed']
    check(not errs and sup and not res['stale'], 'policy suppresses the R1 error (%d suppressed, %d errors, %d stale)' % (len(sup), len(errs), len(res['stale'])))
    # stale policy entry and stale hook_sites entry
    pol2 = {'schema': 1, 'entries': [{'rule': 'R2', 'sites': ['GA_F010'], 'owners': ['x'], 'kind': 'mutex', 'reason': 'self test', 'decided': '2026-11-06', 'evidence': 'tests/verify_hook_map.py'}]}
    hs = {'schema': 1, 'bindings': [{'file': 'native_none.inl', 'call': 'patch_pointer', 'arg': 'q.slot', 'table': 'nothing', 'field': 0}], 'ignore_calls': [], 'com_sites': []}
    res = run_case('stale', edits={'development/hook_policy.json': json.dumps(pol2), 'development/hook_sites.json': json.dumps(hs)})
    msgs = [f['msg'] for f in res['findings'] if f['severity'] == 'warn']
    check(any('stale policy entry' in m for m in msgs), 'stale policy entry is reported as a warning')
    check(any('hook_sites.json' in f['msg'] and 'stale' in f['msg'] for f in res['findings'] if f['severity'] == 'error'), 'stale hook_sites.json entry is an error (2026-12-23)')
    closed_world(check)
    # policy entry without reason is an error
    pol3 = {'schema': 1, 'entries': [{'rule': 'R2', 'sites': ['GA_F010'], 'kind': 'mutex'}]}
    res = run_case('noreason', edits={'development/hook_policy.json': json.dumps(pol3)})
    check(any(f['rule'] == 'policy' and f['severity'] == 'error' for f in res['findings']), 'policy entry without reason/decided/evidence is an error')
    # active_lines: a nested #if..#endif inside an inactive group must not re-activate the rest of that group (W0-1, 2026-11-07)
    nested = {'root.cpp': X.Src('root.cpp', '#ifdef SPLIT_COMBAT\n#if 0\n#endif\nint combat_only;\n#endif\nint always_line;\n#ifdef SPLIT_BASE\n#if 1\n#endif\nint base_line;\n#endif\n')}
    al_base = X.active_lines(nested, 'root.cpp', ('SPLIT_BASE',)).get('root.cpp', set())
    al_comb = X.active_lines(nested, 'root.cpp', ('SPLIT_COMBAT',)).get('root.cpp', set())
    check(4 not in al_base and 6 in al_base and 10 in al_base, 'active_lines: nested #if in an inactive group stays inactive (lines %s)' % sorted(al_base))
    check(4 in al_comb and 6 in al_comb and 10 not in al_comb, 'active_lines: nested #if in an active group keeps working (lines %s)' % sorted(al_comb))
    # s63: the original column of a table of direct slot patches (hook_sites.json "original_field") is compared with the EXE as well
    table = {'src/layout_registry.h': lambda o: o.replace('    {"beta",LR_VT,GA(GA_A010),GA(GA_F010),LF_CW},\n', ''),
             'src/native_beta.inl': 'struct BetaSlot {unsigned slot,original;void *replacement;};\n'
                                    'static const BetaSlot beta_slots[]={{GA(GA_A010),GA(GA_F010),reinterpret_cast<void *>(&beta_vt)}};\n'
                                    'static bool publish_beta() {\n    for(const auto &s:beta_slots)if(!patch_pointer(s.slot,s.original,s.replacement))return false;\n    return true;\n}\n',
             'development/hook_sites.json': json.dumps({'schema': 1, 'ignore_calls': [], 'com_sites': [], 'bindings': [
                 {'file': 'native_beta.inl', 'call': 'patch_pointer', 'arg': 's.slot', 'table': 'beta_slots', 'field': 'slot', 'original_field': 'original', 'owner': 'beta'}]})}
    right = [(b, r, (H.IMAGE_BASE + o).to_bytes(8, 'little')) for b, r, o in ((OLD, 0xA010, 0xF010), (NEW, 0xA010 + NEW_DELTA, 0xF010 + NEW_DELTA))]
    res = run_case('table_original', edits=table, corrupt=right)
    site = [s for s in res['mp'].sites if s['key'] == 'GA_A010' and s['dll'] == 'convenience']
    check(len(site) == 1 and (site[0]['original'] or {}).get('ga') == 'GA_F010' and not groups(res, 'R13', 'error'), 'a table row of a direct slot patch carries its original target')
    res = run_case('table_original_wrong', edits=table, corrupt=right[:1] + [(NEW, 0xA010 + NEW_DELTA, (H.IMAGE_BASE + 0x1234).to_bytes(8, 'little'))])
    check(len(groups(res, 'R13', 'error')) == 1, 'and another value in the EXE is an R13 error')
    # s61b: ROUTE_VT goes through Layout in the convenience build and in a feature package; only the combat unit patches the slot itself
    routed = BETA.replace('layout_client::vt(GA(GA_A010),reinterpret_cast<void *>(&beta_vt),&next_beta)>0', 'ROUTE_VT(GA(GA_A010),GA(GA_F010),&beta_vt,&next_beta)')
    slots = json.dumps({'relay_entries': [{'slot': 'beta:GA_A010', 'args': 2, 'reason': 'test'}]})
    res = run_case('package_route', edits={'src/native_beta.inl': routed, 'src/native_adapter.cpp': lambda o: o.replace('#include "native_beta.inl"\n', '')},
                   extra={'src/package_beta.cpp': '#include "game_addresses.h"\n#include "native_layout_client.inl"\n#include "native_beta.inl"\n',
                          'development/package_boundary.json': slots})
    errs = [(f['rule'], f['msg'][:90]) for f in res['findings'] if f['severity'] == 'error']
    direct = [s for s in res['mp'].sites if s['via'] == 'direct' and s['key'] == 'GA_A010']
    check(not errs and not direct, 'ROUTE_VT in a feature package registers the row through Layout (%s)' % (errs[:2] or 'no error'))
    # the self test must have written only below build/development/hookmap_selftest
    check(os.path.isdir(BASE), 'synthetic trees live under build/development/hookmap_selftest')
    print('%s: %d checks' % ('hook_map self test passed' if ok else 'hook_map self test FAILED', total))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
