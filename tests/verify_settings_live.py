"""compat1211-13/20: the live keys of the in-game mod window agree in the three places (docs/SETTINGS_LIVE.md 2).
tools/gen_installer_catalog.py LIVE_KEYS, src/settings_live.h kLive, and the generated catalog flag RowLive; each live key is a plain
0/1 combat row of installer_map.json (not a number, choice, compat, group or screen-layout key)."""
import json, re, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
fail = []
# compat1211-20: owners whose switch must wait for the next launch - save sidecars (the save must not change with a switch) and
# block/span/byte patches (no entry where a switch can be read).
# compat1211-24: sidecar rows (tactic_priority, auto_commands, ambush, ccz_bands) and Layout block / span rows (mediation_plus,
# battle_deaths) switch at the title now: no save is loaded there and every sidecar is read again at each load (services::sidecars
# subscriptions read the live switch); Layout block / span registrations are unhooked and rehooked by the manager.
# compat1211-24 core bundle: awards switches at the title too (its warehouse sidecar rides the merit save host, published whenever
# save_ready); merit (IC late worker, window hook) and battle_rules (expert range writes) stay next launch.
NOT_LIVE_OWNERS = {'terrain_edit', 'multiplay', 'tooltip_collab', 'fast_save'}
# A key whose name differs from its ModFeatures field (the field the window reads back).
FIELD_ALIAS = {'ccz.bands': 'ccz_bands', 'ccz.band_setting': 'ccz_bands',
               'game_flow.district_policy': 'district_intercept_block'}   # s65: new key, the old field
# A number key with a value list may be live when its row rides the numbers (settings_live.h also_*).
LIVE_NUMBERS = {'extensions.duel_relay', 'ccz.band_setting', 'domestic.population', 'personnel.merit', 'combat.ai_tactic_rate', 'battle_rules.adjacency_ramp'}
gen = (ROOT / 'tools/gen_installer_catalog.py').read_text(encoding='utf-8')
m = re.search(r'LIVE_KEYS = \{([^}]*)\}', gen, re.S)
gen_keys = set(re.findall(r"'([a-z_]+\.[a-z0-9_]+)'", m.group(1))) if m else set()
hdr = (ROOT / 'src/settings_live.h').read_text(encoding='utf-8')
rows = re.findall(r'\{L"([a-z_]+)",L"([a-z0-9_]+)",&ModFeatures::([a-z0-9_]+),(\d),(?:nullptr|"[a-z0-9_]+")(?:,(?:&also_[a-z_]+|nullptr))?(?:,&ModFeatures::[a-z0-9_]+)?\}', hdr)
hdr_keys = {s + '.' + k for s, k, _, _ in rows}
for s, k, f, _ in rows:
    if FIELD_ALIAS.get(s + '.' + k, k) != f:
        fail.append('kLive %s.%s points at field %s' % (s, k, f))
cat = (ROOT / 'src/mod_settings_catalog.h').read_text(encoding='utf-8')
cat_live = {s + '.' + k for fl, s, k in re.findall(r'\{\d+,(\d+),\d+,-?\d+,-?\d+,L"([a-z_]+)",L"([a-z0-9_]+)"', cat) if int(fl) & 16}
items = {i['section'] + '.' + i['key']: i for i in json.loads((ROOT / 'development/installer_map.json').read_text(encoding='utf-8'))['items']}
if not gen_keys:
    fail.append('LIVE_KEYS missing in the generator')
if gen_keys != hdr_keys:
    fail.append('generator %s vs settings_live.h %s' % (sorted(gen_keys - hdr_keys), sorted(hdr_keys - gen_keys)))
if gen_keys != cat_live:
    fail.append('generator vs catalog RowLive: %s / %s' % (sorted(gen_keys - cat_live), sorted(cat_live - gen_keys)))
for key in sorted(gen_keys):
    i = items.get(key)
    if not i or i.get('retired'):
        fail.append(key + ': not a live installer item'); continue
    if (i['section'] in ('compat', 'diagnostics') or (i['section'] == 'groups' and key != 'groups.performance') or
            ((i.get('values') or i.get('choices')) and key not in LIVE_NUMBERS)):
        fail.append(key + ': only plain 0/1 feature rows (and the lag-removal group) may be live')
    if key.split('.')[1] in NOT_LIVE_OWNERS:
        fail.append(key + ': save sidecar or byte-patch owner (docs/SETTINGS_LIVE.md 2: next launch only)')
# refactor1214-18 (user 2026-12-15 「찌꺼기가 아직 남아있네?」): a key whose hooks go out at the title while its pictures stay leaves empty
# plates. Every switch layout_residue::active() reads for a record group carries that group in kLive, and no other key does; every live
# key whose value picks installer records (LAYOUT_KEYS) has a group.
residue = (ROOT / 'src/native_layout_residue.inl').read_text(encoding='utf-8')
m = re.search(r'enum Group : unsigned char \{([^}]*)\}', residue)
group_no = {n.split('=')[0].strip(): i for i, n in enumerate(m[1].split(','))} if m else {}
reads = {f: group_no.get(g, -1) for g, body in re.findall(r'case (k\w+):return ([^;]*);', residue[residue.find('inline bool active(Group g) {'):]) for f in re.findall(r'f\.(\w+)', body)}
if len(reads) < 5:
    fail.append('layout_residue::active() not parsed')
for s, k, f, g in rows:
    if reads.get(f, 0) != int(g):
        fail.append('kLive %s.%s: records %s, layout_residue::active() has its switch in group %d' % (s, k, g, reads.get(f, 0)))
m = re.search(r'LAYOUT_KEYS = \{([^}]*)\}', gen, re.S)
for s, k, f, g in rows:
    if m and "'%s.%s'" % (s, k) in m[1] and g == '0':
        fail.append('kLive %s.%s picks installer records (LAYOUT_KEYS) but has no record group' % (s, k))
# compat1211-21: rows whose hooks the mod window takes out / puts back (native_split_install.inl kSplitLiveRows) - every kLive row name is
# one of them, and every game-code write of such a row goes through a journaled writer (src/patch_journal.h): Layout registrations or
# the native_patch_core.inl publishers. A row the hook map cannot see names the file whose writer was read by hand.
split = (ROOT / 'src/native_split_install.inl').read_text(encoding='utf-8')
m = re.search(r'kSplitLiveRows\[\]=\{(.*?)\n\};', split, re.S)
live_rows = re.findall(r'\{"([a-z_]+)",(?:nullptr|&)', m[1]) if m else []
groups = set(re.findall(r'\{"[a-z_]+",(?:nullptr|&[a-z_]+),(?:nullptr|"[a-z_]+"),"([a-z_]+)"', m[1])) if m else set()
key_rows = set(re.findall(r'&ModFeatures::[a-z0-9_]+,\d,"([a-z0-9_]+)"(?:,&also_[a-z_]+)?\}', hdr))
if not live_rows:
    fail.append('kSplitLiveRows missing')
core_rows = set(re.findall(r'\{"([a-z_]+)",\{[^}]*\},\d\}', split[split.find('kCoreLiveRows[]'):]))
if not core_rows:
    fail.append('kCoreLiveRows missing')
groups |= core_rows   # core bundle rows: split_publish steps (prepare_link / publish_link / patch_pointer / Layout), all journaled
# compat1211-25: row "combat" = the combat module's rows (combat_live_ready / combat_live_sync, combat.links live = SAN14CombatLive)
if 'combat_live_sync' not in split or 'SAN14CombatLive' not in (ROOT / 'src' / 'native_adapter.cpp').read_text(encoding='utf-8'):
    fail.append('row "combat" without combat_live_sync / SAN14CombatLive')
groups.add('combat')
if split.count('if(!strcmp(name,"editor_reads"))return true;') == 2:   # map1224-57: a key the scenario editor reads itself, at every list; no hook
    groups.add('editor_reads')
# 2026-12-12 (user 「네가 놓친 문서화부분을 … 다른 세션을 새로 열었을때 모드 만드는데 이 규칙을 지킬 수 있도록」): every installer key that
# is not retired is either live (LIVE_KEYS) or listed with its reason in development/not_live_keys.json (FEATURE_RULES 2절). A new key
# that is neither fails here, so a session that skipped the rule learns it before the install.
_imap = json.loads((ROOT / 'development/installer_map.json').read_text(encoding='utf-8'))
_not_live = json.loads((ROOT / 'development/not_live_keys.json').read_text(encoding='utf-8'))['keys']
_installer_keys = {i['section'] + '.' + i['key'] for i in _imap['items'] if not i.get('retired')}
for _k in sorted(_installer_keys - set(gen_keys) - set(_not_live)):
    fail.append('%s: new keys are live by default (FEATURE_RULES 2절): add it to LIVE_KEYS + kLive (docs/SETTINGS_LIVE.md 2-2), '
                'or give the reason in development/not_live_keys.json and SETTINGS_LIVE 2-2-2' % _k)
for _k in sorted(set(_not_live) & set(gen_keys)):
    fail.append('%s: live now, remove it from development/not_live_keys.json' % _k)
for _k in sorted(set(_not_live) - _installer_keys):
    fail.append('%s: in development/not_live_keys.json but not an installer key (retired or renamed)' % _k)
# 2026-12-12 (user 「새기능 만들때 모드탭에서 바로적용으로 만들기로 했는데」): ai_tactic_rate's CALL 16CC08 is combat journal row
# kCombatTacticRate; each of the five places a combat row needs must name it, or switching it in the mod window would leave the hook.
for need in ('case kCombatTacticRate:return f.ai_tactic_rate;', 'case kCombatTacticRate:return tactic_rate_hook::site_matches();',
             'case kCombatTacticRate:ok=tactic_rate_hook::prepare()==0 && tactic_rate_hook::publish();',
             'case kCombatTacticRate:split_feature_off(f.ai_tactic_rate,122,5);',
             'if(field==&ModFeatures::ai_tactic_rate)return r==kCombatTacticRate;',
             'patch_journal::Scope scope(kCombatTacticRate);'):
    if need not in split:
        fail.append('ai_tactic_rate combat row incomplete: ' + need)
if key_rows - set(live_rows) - groups:
    fail.append('kLive rows without a kSplitLiveRows entry or group: %s' % sorted(key_rows - set(live_rows) - groups))
if 'performance' not in groups:
    fail.append('the lag-removal group (performance) has no rows')
# 2026-12-16 (refactor1214-58, docs/NEW_FEATURE_GUIDE.md 5-3절): a switch folded into another one (native_core.inl `f.child = f.parent;`) is no
# key of its own, so the mod window moves it only when the parent's also_* function copies it; and the child's own install row needs the
# parent's row name as its group. Without them the child keeps its start state until the next launch and nothing says so.
_core = (ROOT / 'src/native_core.inl').read_text(encoding='utf-8')
_load = _core[_core.index('inline void load_mod_features_into('):]
_load = re.sub(r'//[^\n]*', '', _load[:_load.index('\n}')])
_follows = dict(re.findall(r'\bf\.(\w+) = (?:on && )?f\.(\w+);', _load))
_follows.update((c, 'performance') for c in re.findall(r'\bf\.(\w+) = fast;', _load))   # fast = f.performance: the lag-removal switch
_also = {n: set(re.findall(r'd\.(\w+)=s\.\w+', b)) for n, b in re.findall(r'inline void (also_\w+)\(ModFeatures &d,const ModFeatures &s\) \{(.*?)\n?\}', hdr, re.S)}
_field_also = dict(re.findall(r'&ModFeatures::([a-z0-9_]+),\d,(?:nullptr|"[a-z0-9_]+")(?:,(?:&(also_[a-z_]+)|nullptr))?(?:,&ModFeatures::[a-z0-9_]+)?\}', hdr))
# Read by hand: the child needs no copy, or the gap is known.
FOLD_READ = {
    'scenery_skip': 'the field is read at the start only; its hooks ask scenery_collect_live, which the briefing package sets from its topic list',
    # 게임 렉 제거 parts that are read once, when their hooks are installed: they follow the switch at the next launch (SETTINGS_LIVE.md 2절).
    'distance': 'start only: install_progress_native', 'name_lookup': 'start only: its install row has no live entry',
    'layout_keep': 'start only: the layout wait install', 'fast_save': 'start only: save_codec_hook::install',
}
for _child in sorted(_follows):
    _chain = [_follows[_child]]
    while _chain[-1] in _follows and len(_chain) < 9:
        _chain.append(_follows[_chain[-1]])
    _live = [p for p in _chain if p in _field_also]
    if _live and _child not in _field_also and _child not in FOLD_READ and not any(_child in _also.get(_field_also[p], ()) for p in _live):
        fail.append('%s follows %s (native_core.inl), but no also_* function of that kLive row copies it: it would keep its start state (NEW_FEATURE_GUIDE 5-3절)' % (_child, _live[0]))
for _child in sorted(set(FOLD_READ) - set(_follows)):
    fail.append(_child + ': in FOLD_READ but no folded switch any more')
_rows = {n: (h.strip('"'), g.strip('"')) for n, h, g in
         re.findall(r'\{"([a-z_]+)",(?:nullptr|&\w+),(nullptr|"[a-z_]+"),(nullptr|"[a-z_]+")', m[1] if m else '')}
_any_key = {r.split('"')[1] for r in re.findall(r'\{"[^}]*\}', m[1] if m else '') if r.count(',') >= 8 and r.split(',')[8].strip(' }') == 'true'}
# Rows of two keys whose install differs by key, so a key that started off needs the next launch (any_key stays false).
PER_KEY_INSTALL = {'auto_commands': 'each key makes its own buttons', 'building_destruction': 'the spread hooks and the ticket hook are separate'}
for _row, (_host, _group) in sorted(_rows.items()):
    if _row not in key_rows and _group not in key_rows:
        fail.append('kSplitLiveRows %s: no kLive key names it or its group, so the mod window never switches it (NEW_FEATURE_GUIDE 5-3절)' % _row)
    if _group in core_rows or _group == 'combat':   # split_live_sync answers those names before it looks at groups
        fail.append('kSplitLiveRows %s: group %s is a core / combat row, which switches only itself (NEW_FEATURE_GUIDE 5-3절)' % (_row, _group))
# A row two switches share (wanted = a || b): the other switch's key must move this row too - the same row, its group, or as its host.
_key_row = {f: r.strip('"') for f, r in re.findall(r'&ModFeatures::([a-z0-9_]+),\d,(nullptr|"[a-z0-9_]+")', hdr)}
for _r in json.loads((ROOT / 'development/module_registry.json').read_text(encoding='utf-8'))['rows']:
    if _r['name'] not in _rows:
        continue
    for _f in re.findall(r'mod_features\.(\w+)', _r['wanted']):
        _other = _key_row.get(_f)
        if _other and _other not in (_r['name'], _rows[_r['name']][1]) and _rows.get(_other, ('', ''))[0] != _r['name']:
            fail.append('install row %s is wanted by %s, but that key moves only row %s: give that row host "%s" or use one row for both (NEW_FEATURE_GUIDE 5-3절)' % (
                _r['name'], _f, _other, _r['name']))
    _keys = sorted({_f for _f in re.findall(r'mod_features\.(\w+)', _r['wanted']) if _key_row.get(_f) == _r['name']})
    if len(_keys) > 1 and _r['name'] not in _any_key and _r['name'] not in PER_KEY_INSTALL:
        fail.append('install row %s serves %s: set any_key (ninth column of its kSplitLiveRows line), or say in PER_KEY_INSTALL why its install '
                    'differs by key - else the key that started off waits for the next launch (NEW_FEATURE_GUIDE 5-3절)' % (_r['name'], ' + '.join(_keys)))
# jump_patch = prepare_bytes + publish_link (native_drag_learn.inl); layout_patch_row = Layout block / span registrations (remember()).
# compat1212-09: prepare_message_link / prepare_picture_link (native_advisor_briefing.inl) = relay page + prepare_link, published by publish_link.
JOURNALED = {'call_prepare', 'prepare_link', 'patch_pointer', 'prepare_bytes', 'layout_rows', 'jump_patch', 'layout_patch_row',
             'prepare_message_link', 'prepare_picture_link',
             'prepare_call', 'link_call'}   # manifest1223-1: path_fast / route_display wrappers, call_prepare (+ call_publish) with the same arguments
# A row that registers through the Layout client itself: span()/bytes() remember their handle (native_layout_client.inl), and every hook_call of its file stands inside
# remember(), so rollback_to(mark) and the switch reach all of them (traits1227-5). row -> (methods, file); checked below, not only written here.
REMEMBERED = {'extra_traits': ({'layout_owner_rows', 'layout_api'}, 'src/native_extra_traits.inl'),
              'extra_tactics': ({'layout_owner_rows', 'layout_api'}, 'src/native_extra_tactics.inl')}
# Hook map owners of a row whose owner names differ from the row name.
ROW_OWNERS = {'encircle': ['encircle_button', 'encircle_ground'], 'auto_commands': ['auto_buttons'], 'face_keep': ['face_keep', 'face_keep_portrait'], 'ccz_combat': ['ccz_bridge']}
HAND_READ = {'route_display': ('src/native_route_display.inl', 'call_prepare(l,site,relay) || !call_publish(l)'),
             'ambush': ('src/native_ambush.inl', 'static bool usable() {return mod_features.ambush && shared;}'),   # bridge row: no game write
             'strategy_chain': ('src/native_progress.inl', 'static bool install() {'),   # owner 'progress' in the hook map
             'tactic_priority': ('src/native_tactic_priority.inl', 'layout_client::')}
hook_map = json.loads((ROOT / 'build/development/hook_map.json').read_text(encoding='utf-8')) if (ROOT / 'build/development/hook_map.json').exists() else None
for row in live_rows:
    if row in NOT_LIVE_OWNERS:
        fail.append(row + ': a live row may not be a save sidecar or byte-patch owner')
    if hook_map is None:
        continue
    sites = [x for x in hook_map['sites'] if x['owner'] in ROW_OWNERS.get(row, [row])]
    bad = sorted({x['method'] for x in sites if x['method'] not in JOURNALED})
    if bad and row in REMEMBERED and set(bad) <= REMEMBERED[row][0]:
        text = (ROOT / REMEMBERED[row][1]).read_text(encoding='utf-8')
        client = (ROOT / 'src/native_layout_client.inl').read_text(encoding='utf-8')
        loose = [h for h in re.findall(r'(\S*)api->hook_(?!state\()\w+\(', text) if not h.endswith('layout_client::remember(')]
        if not loose and all('return api?remember(api->hook_%s(' % k in client for k in ('span', 'bytes')):
            bad = []
    if bad:
        fail.append('%s: hook writers outside the journal: %s' % (row, bad))
    if not sites:
        hand = HAND_READ.get(row)
        if not hand or hand[1] not in (ROOT / hand[0]).read_text(encoding='utf-8'):
            fail.append(row + ': no hook map sites and no hand-read writer')
# compat1211-24 (advisor): a late install from the title checks the game code after the other rows and DLLs hooked it. ga::original_view
# reads back only the bytes this DLL's journal wrote; a Layout / combat DLL site inside a row's guard range would refuse the late install.
# Each live row's ga::mcmp / mcmp_at ranges (reference RVAs, source literals) against every other owner's hook map site.
def arr_len(text, name):
    mm = re.search(r'\b%s\[(\d*)\]\s*=\s*\{([^}]*)\}' % re.escape(name), text)
    if not mm:
        return None
    return int(mm[1]) if mm[1] else len([x for x in mm[2].split(',') if x.strip()])
def num(s):
    s = s.strip()
    return int(s, 16) if s.lower().startswith('0x') else int(s) if s.isdigit() else None
def guard_ranges(path):
    text = (ROOT / path).read_text(encoding='utf-8', errors='replace')
    out = []
    for g, off, arr, n in re.findall(r'mcmp\(image,GA_([0-9A-F]+),([^,]+),([A-Za-z_][\w\.]*),([^)]+)\)', text):
        o = num(off); size = num(n) if num(n) is not None else arr_len(text, arr.split('.')[-1])
        if o is not None and size:
            out.append((int(g, 16) + o, size))
    for g, add, arr, n in re.findall(r'mcmp_at\(image,GA\(GA_([0-9A-F]+)\)(\+0x[0-9A-Fa-f]+|\+\d+)?,([A-Za-z_][\w\.]*),([^)]+)\)', text):
        size = num(n) if num(n) is not None else arr_len(text, arr.split('.')[-1])
        if size:
            out.append((int(g, 16) + (num(add[1:]) if add else 0), size))
    return out
# Overlaps read by hand: (row, other owner) - the other site is never live while the row installs late, or the guard skips it.
OVERLAP_READ = set()
if hook_map is not None:
    def site_ref(x):
        return int(x['ga'][3:], 16) + int(x.get('add') or 0) if (x.get('ga') or '').startswith('GA_') else None
    for row in live_rows:
        owners = ROW_OWNERS.get(row, [row])
        files = {x['src'].split(':')[0] for x in hook_map['sites'] if x['owner'] in owners and x.get('src')}
        if row in HAND_READ:
            files.add(HAND_READ[row][0])
        for path in sorted(files):
            if not (ROOT / path).exists():
                continue
            for lo, size in guard_ranges(path):
                for x in hook_map['sites']:
                    s = site_ref(x)
                    if s is None or x['owner'] in owners or not (s < lo + size and lo < s + (x.get('len') or 1)):
                        continue
                    masked = x.get('dll') == 'convenience' and x.get('via') != 'layout' and x['method'] in JOURNALED
                    if not masked and (row, x['owner']) not in OVERLAP_READ:
                        fail.append('%s: guard %X+%d (%s) covers %s site %X (%s, %s) - a late install would see that hook' % (
                            row, lo, size, path, x['owner'], s, x.get('dll'), x['method']))
# v18.3.3 (user report 2026-12-14 「조조전 탭 설치안하면 노란색 글씨 자체가 아예 안나오더라구요」): a feature that draws or takes input
# through the Present overlay installs the overlay itself at start; before, only CCZ / terrain / the briefing did, so without
# SAN14_CCZ.dll the route labels never showed.
_table = (ROOT / 'src/module_table_convenience.inl').read_text(encoding='utf-8')
for _row in ('route_display', 'auto_commands', 'encircle'):
    _m = re.search(r'\{"%s",\d+,.*\n' % _row, _table)
    if not _m or 'unified_overlay::install()' not in _m.group(0):
        fail.append('%s: install row must call unified_overlay::install() (labels/input without SAN14_CCZ.dll)' % _row)
for line in fail:
    print('FAIL', line)
print('settings live keys: %d, %s' % (len(gen_keys), 'failed' if fail else 'ok'))
sys.exit(1 if fail else 0)
