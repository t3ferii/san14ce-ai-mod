#!/usr/bin/env python
"""Installer catalog: one mapping file, generated GUI and PowerShell catalogs (docs/MOD_MANAGER_DESIGN.md W9-2).

development/installer_map.json is the source for the 94 installer items (tab/group/section/key/default/requires/inherit,
label/note, the retired set and the owning module). The C# catalog in installer/InstallerGui.cs and the PowerShell
catalog in distribution/FeatureSelect.ps1 (copied to the game folder) are generated from it, so a new mod adds one item
in one place. Labels/notes may differ between the GUI and the console: the map keeps the GUI text and optional *_ps
overrides.

  python -X utf8 tools/gen_installer_catalog.py --migrate   # build the map from the current catalogs (once)
  python -X utf8 tools/gen_installer_catalog.py --apply     # generate the catalogs from the map
  python -X utf8 tools/gen_installer_catalog.py --check     # catalogs and map agree; every item has a module
  python -X utf8 tools/gen_installer_catalog.py --map       # print the item -> module map

Nothing here is compiled into a DLL. Standard library only.
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GUI = os.path.join(ROOT, 'installer', 'InstallerGui.cs')
PS = os.path.join(ROOT, 'distribution', 'FeatureSelect.ps1')
PS_COPY = os.path.join(ROOT, 'FeatureSelect.ps1')
FEATURES = os.path.join(ROOT, 'development', 'features.json')
REGISTRY = os.path.join(ROOT, 'development', 'module_registry.json')
MAP = os.path.join(ROOT, 'development', 'installer_map.json')
SPLIT_MANAGE = os.path.join(ROOT, 'distribution', 'SplitManage.ps1')
# compat1210 (user 2026-12-10 「우리 모드 설정을 게임 안으로」): the in-game mod window (src/native_mod_window.inl) lists the same
# live items, generated here so the window, the installer and the DLL keys cannot drift.
CPP = os.path.join(ROOT, 'src', 'mod_settings_catalog.h')
# window tab -> installer tabs; [compat] rows go to 호환 whatever their installer tab (the installer keeps them next to their parent)
WINDOW_TABS = (('전투', ('전투',)), ('게임성', ('게임성',)), ('편의성', ('편의성',)), ('성능', ('게임렉제거(성능)',)),
               ('조조전', ('조조전',)), ('맵에디터', ('맵에디터',)), ('호환', ()), ('개발용', ('기타(개발용)',)))
COMPAT_TAB = 6
# Keys whose value also decides which screen-layout records distribution/SplitManage.ps1 applies: the window saves them like any
# other key, but only the installer's 「적용」 changes the screen data (check() compares this set with SplitManage.ps1).
# compat1212-10 (user 2026-12-12 「모드전투지휘는 그냥 설치기에서만 바꾸게해」): shown only in the mod window, without screen records.
# groups.combat decides whether SAN14_CombatAI.dll loads; its base hooks stay installed for the whole run.
INSTALLER_ONLY_KEYS = {'groups.combat'}
LAYOUT_KEYS = {'groups.convenience', 'groups.ccz', 'groups.diagnostics', 'ccz.ccz_sprites', 'diagnostics.ai_trace',
               'diagnostics.ai_trace_original', 'game_flow.speed_buttons', 'game_flow.auto_search', 'game_flow.auto_reward',
               'officer_ui.officer_filter', 'compat.speed_buttons'}
# compat1211-13 (docs/SETTINGS_LIVE.md): keys the in-game mod window changes in the running game (src/settings_live.h kLive,
# tests/verify_settings_live.py keeps the two equal). Every other key waits for the next launch.
LIVE_KEYS = {'scenario_editor.pack_seungrii', 'combat.morale', 'combat.retake_adjacent', 'combat.gate_intercept', 'combat.helm_intercept', 'combat.no_tribe_target', 'combat.tribe_full_sortie',
             'combat.ai_tactic_order', 'combat.ai_tactic_rate', 'combat.siege_detachments', 'combat.officer_rotation',
             # compat1211-20: hook entries / services read these switches on every use
             'domestic.officer_quick', 'officer_ui.move_estimate', 'game_flow.speed_buttons', 'officer_ui.officer_filter', 'officer_ui.lord_change',
             'officer_ui.stat_exp', 'officer_ui.dispatch_days', 'officer_ui.damage_preview', 'officer_ui.route_display', 'officer_ui.encircle_helper',
             'officer_ui.group_board', 'officer_ui.board_routes',
             'domestic.region_officers', 'game_flow.occupy_fast', 'game_flow.caravan_stay', 'game_flow.hire_editor', 'game_flow.district_policy',
             'personnel.governor_lead', 'stratagem.building_destruction_all',
             'stratagem.building_destruction_boost', 'diplomacy.diplomacy_counterturn',
             # compat1211-24: rows whose hooks the window takes out / puts back (native_split_install.inl kSplitLiveRows)
             'extensions.duel_relay', 'extensions.duel_relay_cam', 'officer_ui.mediation_plus', 'officer_ui.drag_learn',
             'officer_ui.tactic_priority', 'game_flow.auto_search', 'game_flow.auto_reward', 'game_flow.advisor_briefing', 'game_flow.ambush', 'ccz.bands',
             'ccz.band_setting', 'ccz.ccz_block', 'ccz.ccz_critical', 'extensions.battle_deaths', 'groups.performance',
             'domestic.region_officer_trait_text',
             # compat1211-24 core bundle: split_publish steps in their own journal rows (kCoreLiveRows)
             'personnel.recruit', 'personnel.recruit_ai', 'personnel.awards', 'personnel.awards_ai', 'officer_ui.loyalty',
             'domestic.domestic', 'domestic.population',
             # compat1211-25: injury (shared slots in their own rows)
             'personnel.injury', 'personnel.merit', 'battle_rules.battle_rules', 'battle_rules.adjacency_ramp',
             # compat1211-25: the combat module's folded keys (its journal rows, combat.links live)
             'combat.aggression', 'combat.neutral_wall', 'combat.computer_trade'}
# Keys that hold a number, not 0/1, and have no list in the installer (FeatureSelect.ps1 reads them as numbers): 0 = off, N = the value.
NUMBER_KEYS = {'diagnostics.path_fast_verify'}


def choice_lists():
    """compat1211-21: the installer's value lists (InstallerGui.cs Choices, ChoiceBase, OffChoice/SwitchChoice) for the mod window's
    value picker: id -> (labels, base, off). Value = base + list index; off = the row also has 0 = 끔 (SwitchChoice). OffChoice rows
    keep 0 inside the list (base 0)."""
    gui = read(GUI)
    body = re.search(r'Choices = new Dictionary<string, string\[\]> \{(.*?)\n    \};', gui, re.S)
    lists = {}
    if body:
        for m in re.finditer(r'\{\s*"([a-z_]+\.[a-z_0-9]+)",\s*new\[\]\s*\{(.*?)\}\s*\}', body[1], re.S):
            lists[m[1]] = re.findall(r'"((?:[^"\\]|\\.)*)"', m[2])
    def ids(name):
        m = re.search(name + r'\(string id\)\s*\{(.*?)\n?\s*\}', gui, re.S)
        return set(re.findall(r'"([a-z_]+\.[a-z_0-9]+)"', m[1])) if m else set()
    switch = ids('SwitchChoice')
    base_src = re.search(r'ChoiceBase\(string id\)\s*\{(.*?)\}\n', gui, re.S)[1]
    special = {k: int(v) for k, v in re.findall(r'if \(id == "([a-z_]+\.[a-z_0-9]+)"\) return (\d+);', base_src)}
    ones = set(re.findall(r'id == "([a-z_]+\.[a-z_0-9]+)"', base_src.split('return', 2)[-1])) | switch
    out = {}
    for ident, labels in lists.items():
        base = special.get(ident, 1 if ident in ones else 0)
        out[ident] = (labels, base, ident in switch)
    return out


def short_label(ident, label):
    """One-cell form of a value label: 「무공 1·2단계 병력 3000 (기본)」 -> 「3000」, 「사기 변화 약하게」 -> 「약하게」."""
    text = re.sub(r'\s*\([^)]*\)', '', label).strip()
    if '—' in text:
        return text.split('—')[0].strip()
    return text.split()[-1] if text.split() else label


def value_kinds(live):
    """(choice, fixed) key sets for the mod window. choice: a number row - with an installer value list the window opens that list
    (compat1211-21, user 「설치기에서 조정하던 숫자도 여기서 조정할 수 있게」), without one (NUMBER_KEYS) it switches off and back to
    the saved number. fixed: shown only (LAYOUT_KEYS need the installer's 「적용」 for their screen data)."""
    choice = (set(choice_lists()) | NUMBER_KEYS) & live - LAYOUT_KEYS
    fixed = (LAYOUT_KEYS | INSTALLER_ONLY_KEYS) & live
    return choice, fixed


SECTION_DEFAULT = {
    'real_estate': 'terrain-edit', 'diplomacy': 'diplomacy-intel', 'battle_rules': 'expert-combat',
    'personnel': 'personnel', 'domestic': 'domestic', 'extensions': 'modpack-v16',
    'officer_ui': 'personnel', 'game_flow': 'convenience-misc', 'performance': '',
    'progress_native': 'progress-native', 'stratagem': 'building-destruction',
    'ccz': 'ccz-sprites', 'combat': 'ai', 'groups': '', 'diagnostics': '',
}
OVERRIDE = {
    'personnel.awards': 'awards', 'personnel.awards_ai': 'awards',
    'personnel.recruit': 'recruitment', 'personnel.recruit_ai': 'recruitment',
    'personnel.merit': 'merit', 'personnel.merit_troops_level': 'merit', 'personnel.merit_friendship': 'merit',
    'personnel.injury': 'injury', 'personnel.injury_herbal': 'injury',
    'personnel.ai_search2': 'corps-domestic', 'personnel.officer_first': 'corps-domestic',
    'personnel.officer_rotation': 'ai', 'combat.officer_rotation': 'ai',   # 10.9: officer rotation is part of the combat AI module
    'domestic.region_officers': 'region-officers', 'domestic.region_officer_traits': 'region-officers',
    'domestic.population': 'domestic', 'domestic.population_rate': 'domestic',
    'extensions.battle_deaths': 'battle-deaths', 'extensions.tooltip_collab': 'trait-hover',
    'extensions.traits9': 'traits9-captive', 'extensions.stats200': 'stats200',
    'extensions.stats200_growth': 'stats200', 'extensions.scenery_skip': 'modpack-v16',
    'officer_ui.loyalty': 'personnel', 'officer_ui.damage_preview': 'damage-preview',
    'officer_ui.stat_exp': 'stat-exp', 'officer_ui.dispatch_days': 'dispatch-days',
    'officer_ui.mediation_plus': 'mediation-plus', 'officer_ui.drag_learn': 'drag_learn',
    'officer_ui.lord_change': 'lord-change', 'officer_ui.tactic_priority': 'tactic-priority',
    'officer_ui.unified': 'personnel',
    'game_flow.speed_buttons': 'speed-buttons', 'game_flow.occupy_fast': 'convenience-misc',
    'game_flow.advisor_briefing': 'advisor-briefing', 'game_flow.caravan_stay': 'convenience-misc',
    'game_flow.fast_save': 'convenience-misc',
    'performance.name_lookup': 'name-lookup', 'performance.layout_keep': 'layout-wait',
    'performance.fast_menu': 'fast-menu', 'performance.appear_batch': 'appear-batch',
    'performance.area_index': 'area-index', 'performance.path_fast': 'path-fast',
    'performance.face_keep': 'face-keep', 'performance.face_prefetch': 'face-keep',
    'performance.timer_1ms': 'convenience-misc',
    'combat.sortie_formation': 'sortie', 'combat.district_intercept_block': 'district-intercept', 'game_flow.district_policy': 'district-intercept',
    'ccz.ccz_hide_model': 'ccz-sprites', 'ccz.ccz_depth': 'ccz-sprites', 'ccz.ccz_far_keep': 'ccz-sprites',
}
GLOBAL_SECTIONS = {'groups', 'diagnostics'}


def read(path):
    with open(path, encoding='utf-8-sig') as f:
        return f.read()


def write(path, text):
    raw = open(path, 'rb').read()
    bom = raw.startswith(b'\xef\xbb\xbf')
    crlf = raw.count(b'\r\n') > 0 and raw.count(b'\r\n') >= raw.count(b'\n') // 2
    with open(path, 'w', encoding='utf-8-sig' if bom else 'utf-8', newline=('\r\n' if crlf else '\n')) as f:
        f.write(text)


def parse_args(s):
    out, cur, quote, esc = [], '', False, False
    for ch in s:
        if quote:
            if esc:
                cur += ch; esc = False
            elif ch == '\\':
                cur += '\\'; esc = True
            elif ch == '"':
                quote = False
            else:
                cur += ch
        else:
            if ch == '"':
                quote = True
            elif ch == ',':
                out.append(cur.strip()); cur = ''
            elif ch == ')':
                out.append(cur.strip()); break
            else:
                cur += ch
    return out


def parse_cs():
    text = read(GUI)
    body = text[text.index('public static readonly Feature[] Items = {'):]
    body = body[:body.index('};')]
    items = []
    for line in body.splitlines():
        if 'new Feature(' not in line:
            continue
        args = parse_args(line[line.index('new Feature(') + len('new Feature('):])
        if len(args) != 9:
            raise SystemExit('bad Feature row: %r' % line)
        items.append({'tab': args[0], 'group': args[1], 'section': args[2], 'key': args[3],
                      'default': int(args[4]), 'requires': args[5], 'inherit': args[6],
                      'label': args[7], 'note': args[8]})
    retired = set(re.findall(r'"([\w.]+)"', re.search(r'HashSet<string> Retired = new HashSet<string> \{(.*?)\};', text, re.S).group(1)))
    return items, retired


def parse_ps():
    text = read(PS)
    body = text[text.index('$taskFeatureCatalog = @('):]
    body = body[:body.index('\n)')]
    items = []
    for line in body.splitlines():
        if not line.strip().startswith('@{'):
            continue

        def field(name):
            m = re.search(name + r"=('(?:[^']|'')*'|\$true|-?\d+)", line)
            if not m:
                return None
            v = m.group(1)
            if v.startswith("'"):
                return v[1:-1].replace("''", "'")
            if v == '$true':
                return True
            return int(v)
        items.append({'tab': field('Tab'), 'group': field('Group'), 'section': field('Section'),
                      'key': field('Key'), 'default': field('Default'), 'requires': field('Requires'),
                      'inherit': field('Inherit'), 'label': field('Label'), 'note': field('Note'),
                      'retired': field('Retired') is True})
    return items


def flag_owners():
    """mod_features.<flag> -> module from the generated activation rows."""
    reg = json.load(open(REGISTRY, encoding='utf-8-sig'))
    out = {}
    for row in reg.get('rows', []):
        for flag in re.findall(r'mod_features\.(\w+)', row.get('wanted', '')):
            out.setdefault(flag, row.get('module'))
    return out


def module_for(item, modules, flags):
    ident = item['section'] + '.' + item['key']
    if ident in OVERRIDE:
        return OVERRIDE[ident]
    if item['section'] in GLOBAL_SECTIONS:
        return ''
    if item['key'] in flags:
        return flags[item['key']] or ''
    norm = item['key'].replace('_', '-')
    if norm in modules:
        return norm
    return SECTION_DEFAULT.get(item['section'], '')


def build_map():
    cs, retired = parse_cs()
    ps = parse_ps()
    features = json.load(open(FEATURES, encoding='utf-8-sig'))
    modules = set(features['modules'])
    flags = flag_owners()
    psmap = {(x['section'], x['key']): x for x in ps}
    items = []
    for item in cs:
        ident = (item['section'], item['key'])
        p = psmap.get(ident, {})
        row = dict(item)
        row['retired'] = ident[0] + '.' + ident[1] in retired
        row['module'] = module_for(item, modules, flags)
        if p.get('label') and p['label'] != row['label']:
            row['label_ps'] = p['label']
        if p.get('note') and p['note'] != row['note'].replace('\n', ' / '):
            row['note_ps'] = p['note']
        items.append(row)
    return {'schema': 1, 'generated_from': 'installer/InstallerGui.cs + distribution/FeatureSelect.ps1',
            'items': items}


def save_map(data):
    with open(MAP, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(data, f, ensure_ascii=False, indent=1)
        f.write('\n')


def load_map():
    return json.load(open(MAP, encoding='utf-8-sig'))


def cs_quote(s):
    return s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n')


def ps_quote(s):
    return s.replace("'", "''")


def render_cs(data):
    lines = ['public static readonly Feature[] Items = {']
    for i in data['items']:
        lines.append('        new Feature("%s", "%s", "%s", "%s", %d, "%s", "%s", "%s", "%s"),' % (
            cs_quote(i['tab']), cs_quote(i['group']), cs_quote(i['section']), cs_quote(i['key']), i['default'],
            cs_quote(i['requires']), cs_quote(i['inherit']), cs_quote(i['label']), cs_quote(i['note'])))
    lines.append('    };')
    retired = ['public static readonly HashSet<string> Retired = new HashSet<string> {']
    rows = [s + '.' + i['key'] for i in data['items'] for s in [i['section']] if i.get('retired')]
    for k in range(0, len(rows), 4):
        retired.append('        ' + ', '.join('"%s"' % x for x in rows[k:k + 4]) + (',' if k + 4 < len(rows) else ''))
    retired.append('    };')
    return '\n'.join(lines), '\n'.join(retired)


def render_ps(data):
    lines = ['$taskFeatureCatalog = @(']
    for i in data['items']:
        parts = ["Group='%s'" % ps_quote(i['group']), "Section='%s'" % ps_quote(i['section']),
                 "Key='%s'" % ps_quote(i['key']), 'Default=%d' % i['default'],
                 "Requires='%s'" % ps_quote(i['requires']), "Inherit='%s'" % ps_quote(i['inherit']),
                 "Tab='%s'" % ps_quote(i['tab'])]
        if i.get('retired'):
            parts.append('Retired=$true')
        parts += ["Label='%s'" % ps_quote(i.get('label_ps', i['label'])),
                  # 2026-11-12: GUI notes are several lines (원작 / 변경 / 효과 / 필요); the console menu keeps one row per item.
                  "Note='%s'" % ps_quote(i.get('note_ps', i['note']).replace('\n', ' / '))]
        lines.append('    @{' + '; '.join(parts) + '}')
    lines.append(')')
    return '\n'.join(lines)


def cpp_quote(s):
    return s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n')


def effect_line(note):
    lines = [x.strip() for x in note.split('\n') if x.strip()]
    for prefix in ('효과:', '변경:'):
        for x in lines:
            if x.startswith(prefix):
                return x[len(prefix):].strip()
    return lines[0] if lines else ''


def window_tab(i):
    if i['section'] == 'compat':
        return COMPAT_TAB
    for n, (_, tabs) in enumerate(WINDOW_TABS):
        if i['tab'] in tabs:
            return n
    return -1


def window_rows(data):
    """Live items in window order: per window tab the [groups] master first, then each root in map order with its children
    (same tab) right below it."""
    live = [i for i in data['items'] if not i.get('retired')]
    ident = lambda i: i['section'] + '.' + i['key']
    out = []
    for t in range(len(WINDOW_TABS)):
        rows = [i for i in live if window_tab(i) == t]
        names = {ident(i) for i in rows}
        roots = [i for i in rows if i['section'] == 'groups'] + [i for i in rows if i['section'] != 'groups' and i['requires'] not in names]
        def walk(i):
            out.append(i)
            for c in rows:
                if c['requires'] == ident(i) and c['section'] != 'groups':
                    walk(c)
        for r in roots:
            walk(r)
    return out


def render_cpp(data):
    rows = window_rows(data)
    index = {r['section'] + '.' + r['key']: n for n, r in enumerate(rows)}
    choice, fixed = value_kinds(set(index))
    lines = ['// Generated by tools/gen_installer_catalog.py --apply from development/installer_map.json. Do not edit by hand.',
             '// The in-game mod window (src/native_mod_window.inl, compat1210, user 2026-12-10 「우리 모드 설정을 게임 안으로」) lists these',
             '// rows; --check keeps them equal to the installer catalogs. flags: 1 = the key also picks screen-layout records (only the',
             '// installer applies those), 2 = a [compat] same-feature choice, 4 = a number (0 = off, else the installer value, kept), 8 = shown',
             '// only (the installer changes it: screen-layout keys and value lists without off), 16 = live (src/settings_live.h: changes in the running game). parent = row index of the requires item, group = row index of',
             '// the [groups] master of the item group (the installer AND rule: a row counts only with both on), -1 none.',
             '#pragma once',
             'namespace mod_settings_catalog {',
             'enum : int {%s,TabCount};' % ','.join('Tab%d' % n for n in range(len(WINDOW_TABS))),
             'static const wchar_t *const kTabNames[TabCount]={%s};' % ','.join('L"%s"' % cpp_quote(t) for t, _ in WINDOW_TABS),
             'const int kCompatTab=%d;' % COMPAT_TAB,
             'enum : unsigned char {RowLayout=1,RowCompat=2,RowChoice=4,RowFixed=8,RowLive=16};',
             'struct Row {unsigned char tab,flags,def;short parent,group;const wchar_t *section,*key,*label,*effect;};',
             '// compat1211-21: value lists of number rows (the installer\'s, tools/gen_installer_catalog.py choice_lists). value = base + index;',
             '// off: the row also has 0 = 끔. shorts: the one-cell form for the value column.',
             'struct Choice {short row;unsigned char base,count;bool off;const wchar_t *const *labels,*const *shorts;};',
             'static const Row kRows[]={']
    for r in rows:
        ident = r['section'] + '.' + r['key']
        flags = ((1 if ident in LAYOUT_KEYS else 0) | (2 if r['section'] == 'compat' else 0) | (4 if ident in choice else 0) |
                 (8 if ident in fixed else 0) | (16 if ident in LIVE_KEYS else 0))
        master = index.get('groups.' + r['group'], -1) if r['section'] != 'groups' else -1
        lines.append('    {%d,%d,%d,%d,%d,L"%s",L"%s",L"%s",L"%s"},' % (
            window_tab(r), flags, 1 if r['default'] else 0, index.get(r['requires'], -1), master, cpp_quote(r['section']),
            cpp_quote(r['key']), cpp_quote(r['label']), cpp_quote(effect_line(r['note']))))
    lines += ['};', 'const int kRowCount=static_cast<int>(sizeof(kRows)/sizeof(kRows[0]));']
    picks = [(index[k], k, v) for k, v in choice_lists().items() if k in index and k in choice]
    picks.sort()
    for n, ident, (labels, base, off) in picks:
        lines.append('static const wchar_t *const kPick%d[]={%s};' % (n, ','.join('L"%s"' % cpp_quote(l) for l in labels)))
        lines.append('static const wchar_t *const kPickShort%d[]={%s};' % (n, ','.join('L"%s"' % cpp_quote(short_label(ident, l)) for l in labels)))
    lines.append('static const Choice kChoices[]={%s};' % ','.join(
        '{%d,%d,%d,%s,kPick%d,kPickShort%d}' % (n, base, len(labels), 'true' if off else 'false', n, n) for n, _, (labels, base, off) in picks))
    lines += ['const int kChoiceCount=static_cast<int>(sizeof(kChoices)/sizeof(kChoices[0]));', '}', '']
    return '\n'.join(lines)


def replace_block(text, start_marker, end_marker, replacement, include_end=False):
    start = text.index(start_marker)
    end = text.index(end_marker, start + len(start_marker))
    if include_end:
        end += len(end_marker)
    return text[:start] + replacement + text[end:]


def apply(data):
    cs_items, cs_retired = render_cs(data)
    text = read(GUI)
    original = text
    text = replace_block(text, 'public static readonly Feature[] Items = {', '\n    };', cs_items, include_end=True)
    text = replace_block(text, 'public static readonly HashSet<string> Retired = new HashSet<string> {', '\n    };', cs_retired, include_end=True)
    if text != original:
        write(GUI, text)
    ps = render_ps(data)
    text = read(PS)
    text = replace_block(text, '$taskFeatureCatalog = @(', '\n)', ps, include_end=True)
    write(PS, text)
    write(PS_COPY, text)
    cpp = render_cpp(data)
    if not os.path.exists(CPP) or read(CPP) != cpp:
        with open(CPP, 'w', encoding='utf-8', newline='\n') as f:
            f.write(cpp)
    print('wrote installer/InstallerGui.cs, distribution/FeatureSelect.ps1, FeatureSelect.ps1 and src/mod_settings_catalog.h')


def check(data):
    errs = []
    features = json.load(open(FEATURES, encoding='utf-8-sig'))
    modules = set(features['modules'])
    for i in data['items']:
        ident = i['section'] + '.' + i['key']
        if i.get('module') and i['module'] not in modules:
            errs.append('unknown module for %s: %s' % (ident, i['module']))
        if not i.get('module') and i['section'] not in GLOBAL_SECTIONS:
            errs.append('no module mapping for %s' % ident)
        if i.get('retired') and i['default'] != 0 and i['section'] not in GLOBAL_SECTIONS:
            pass
    # catalogs must carry the same structural fields
    try:
        cs, retired = parse_cs()
    except Exception as e:  # noqa: BLE001
        return ['cannot parse installer/InstallerGui.cs: %s' % e]
    try:
        ps = parse_ps()
    except Exception as e:  # noqa: BLE001
        return ['cannot parse distribution/FeatureSelect.ps1: %s' % e]
    csmap = {(x['section'], x['key']): x for x in cs}
    psmap = {(x['section'], x['key']): x for x in ps}
    if set(csmap) != set(psmap):
        errs.append('GUI/PS key sets differ: %s' % sorted(set(csmap) ^ set(psmap))[:10])
    for i in data['items']:
        k = (i['section'], i['key'])
        for label, m in (('GUI', csmap), ('PS', psmap)):
            x = m.get(k)
            if not x:
                errs.append('%s is missing %s.%s' % (label, i['section'], i['key']))
                continue
            for f in ('tab', 'group', 'default', 'requires', 'inherit'):
                if x[f] != i[f]:
                    errs.append('%s %s.%s %s differs' % (label, i['section'], i['key'], f))
        if ((k[0] + '.' + k[1]) in retired) != bool(i.get('retired')):
            errs.append('retired flag differs for %s.%s' % k)
    # compat1210: the in-game mod window catalog
    if not os.path.exists(CPP) or read(CPP) != render_cpp(data):
        errs.append('src/mod_settings_catalog.h differs from the map (run --apply)')
    live = {i['section'] + '.' + i['key'] for i in data['items'] if not i.get('retired')}
    choice, fixed = value_kinds(live)
    # compat1210d: a section-qualified test (the legacy [game_flow] fast_menu source of performance.fast_menu) is no number read
    number_keys = {x['section'] + '.' + x['key'] for x in ps
                   if x['key'] in set(re.findall(r"(?<!-and \$taskItem\.)Key -eq '([a-z_0-9]+)'", read(PS)))}
    for k in sorted((number_keys & live) - choice - fixed):
        errs.append('mod window: %s is read as a number by FeatureSelect.ps1 but is neither a choice nor a fixed row' % k)
    for i in data['items']:
        if not i.get('retired') and window_tab(i) < 0:
            errs.append('no mod window tab for %s.%s (tab %s)' % (i['section'], i['key'], i['tab']))
    split = read(SPLIT_MANAGE)
    used = {k for line in split.splitlines() if 'FeatureValues' in line or '$taskKey in' in line
            for k in re.findall(r"'([a-z_]+\.[a-z_0-9]+)'", line)}
    if used != LAYOUT_KEYS:
        errs.append('LAYOUT_KEYS differ from the keys SplitManage.ps1 reads: %s' % sorted(used ^ LAYOUT_KEYS))
    # D9: installer parent feature -> module dependency (direct depends is enough for a warning)
    byid = {(i['section'], i['key']): i for i in data['items']}
    for i in data['items']:
        if not i.get('requires'):
            continue
        parts = i['requires'].split('.', 1)
        if len(parts) != 2:
            continue
        parent = byid.get(tuple(parts))
        if parent and parent.get('module') and i.get('module') and parent['module'] != i['module']:
            deps = features['modules'].get(i['module'], {}).get('depends', [])
            if parent['module'] not in deps:
                errs.append('D9: %s.%s requires %s but module %s does not depend on %s' % (
                    i['section'], i['key'], i['requires'], i['module'], parent['module']))
    return errs


def main(argv=None):
    ap = argparse.ArgumentParser(description='installer catalog from development/installer_map.json')
    ap.add_argument('--migrate', action='store_true', help='build installer_map.json from the current catalogs')
    ap.add_argument('--apply', action='store_true', help='regenerate both installer catalogs from the map')
    ap.add_argument('--check', action='store_true', help='catalogs and map agree, every item has a module')
    ap.add_argument('--map', action='store_true', help='print item -> module')
    a = ap.parse_args(argv)
    if a.migrate:
        data = build_map()
        save_map(data)
        print('wrote development/installer_map.json (%d items)' % len(data['items']))
        return 0
    data = load_map()
    if a.apply:
        apply(data)
    if a.map:
        for i in data['items']:
            print('%s.%s -> %s%s' % (i['section'], i['key'], i['module'] or '(global)', ' [retired]' if i.get('retired') else ''))
    errs = check(data)
    for e in errs[:40]:
        print('ERROR', e)
    print('installer catalog: %d items, %d problem(s)' % (len(data['items']), len(errs)))
    return 0 if not errs else 1


if __name__ == '__main__':
    sys.exit(main())
