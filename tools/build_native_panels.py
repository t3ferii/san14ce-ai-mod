"""Original-style windows built as ScreenLayout data (user 2026-12-08 「원작 UI처럼 구성」, docs/NATIVE_PANELS.md).

A window of our own is one LCSK body in the ScreenLayout bank, drawn by the original engine (original 9-slice frame, original
buttons and labels made by the runtime on Preset nodes). No KIDSSystemResource change: the body is stored under the final KTID of
a registered logical name the game never loads (an `_en` variant whose `_cn` twin is the literal the EXE passes, San14Library
ui_layouts.json locale_pattern_candidates; no PE literal and no suffix construction in the EXE). The runtime loads it by that name
(870470 through layout_client::ui_sublayout).

Records written (appended to the current bank, every staged record kept byte-for-byte):
  A3B4A82E  00_03_00_list_re (the shared list window of 36 CDataSelectDlgBase<T> + CInfoBelongingsDlg): ONE extra 88-byte Preset
            node 37 under Root at x=1546 (right of the frame). An 88-byte node draws nothing, so the 35 other lists and a missing or
            switched-off DLL see the original window. The officer list attaches the filter panel there (930640, the original then
            frees it with the list).
  A8EDFDA8  name 12_01_01_help_offset_04_en: the officer filter panel. local475: copy of the pristine 06_07_01_jinji_search_cn
            body (01358D6E, as the delegate window; it holds the caption plate), frame resized to 360x688, its rows off screen
            (x=-6000), plus nodes 56.. under window for the 「검색창」 plate, field, buttons, texts and the dropdown items.
  4478851E  name 09_01_01_event_list_offset_00_en: the step 3 delegation settings window ([game_flow] auto_search / auto_reward).
            Copy of the pristine 06_07_01_jinji_search_cn body (01358D6E, LCSK9500): the three original radio rows narrowed and moved
            under two tabs, the info line off screen, frame 820x600 (design size), Preset nodes 56..77 (title, tabs, 제외 rows, 포상 tab, 저장/닫기).
  52337EC8  name 06_07_03_item_en: the step 2 test window ([diagnostics] native_panel_test). The same list copy stretched to 820x600
            (Root 820x647) with Preset nodes 37..42 (title, two tabs, text, two buttons).

Input : build/input_package/traits9_layout.{bin,json} (current staged bank) and the ORIGINAL ScreenLayout entries (read-only, through
        the staged records' original_entry once our records are installed).
Output: build/native_panels/traits9_layout.{bin,json}
  python -X utf8 tools/build_native_panels.py
"""
import base64,collections,hashlib,json,re,struct,sys
from pathlib import Path
P=Path(__file__).resolve().parents[1]
MAIN=P.parent/'AI_TacticsMod'
for sub in ('research/speed_buttons','research/ui_atlas','research/auto_commands'):
    sys.path.insert(0,str((MAIN if (MAIN/sub).exists() else P)/sub))
import g1t
from build_patch import idrk_entry,lcsk_sections,index_entry
from build_main_buttons import parse_body,table_entries,build_table,table_names
from build_layouts import parse_layout,decompress
sys.path.insert(0,str(P/'tools'))   # this checkout's own copy: the research folders put the main checkout's tools first
import form_window_layout as form_window   # formrules1228: the places of the 「진형 규칙」 window
import prepare_ccz_title_layout as title_layout   # compat1210: the title record (49 nodes, 「모드」 and 「고용무장 편집기」 rows) is rebuilt with the panels
TITLE_KTID=title_layout.K
sha=lambda b:hashlib.sha256(b).hexdigest()

LIST_KTID=0xA3B4A82E
LIST_NODES=37
# local475 (user 「무장검색기로 왼쪽으로 창을 밀면 밀었던 창에서 마우스오버 되는 무장 초상화도 다 우측으로 해야한다고」, ui1209-51/65): the
# hover portrait belongs to the row layout cmn_btn_list_set (F2C06161, LCSK4500; the original person list code names it, PE literal
# 013B08F0): face cmn_face_type_04 (node 37, -185) and its frame 000_cmn_prt_face_frame (node 39, -74) sit left of each row. The
# list_re face nodes 21/23/28/30 are only templates (local457~474 moved them, and moved their controls at run time: no effect in game).
# Both nodes move right by FACE_DX in place (no other byte changes), so the frame starts after the 무장 name column (user local457
# 「이름 우측 … 세력칸 정도」) in every person list our panel pushes left (무장일람, 출진 ...).
FACE_ROW_KTID=0xF2C06161
FACE_ROW_NODES=((37,b'cmn_face_type_04',-185.0),(39,b'000_cmn_prt_face_frame',-74.0))
FACE_DX=220
ANCHOR=dict(name=b'Preset_zzmod_officer_filter',x=1546.0,y=0.0,w=360,h=735)
PANEL_KTID=0xA8EDFDA8
PANEL_NAME='12_01_01_help_offset_04_en'
# local464: 360 wide again, the local452~456 composition the user liked (「검색기는 아까 구도 좋았는데 왜 오른쪽으로 짜부된거야」).
# local457 made it 262 with 42/44-tall buttons 46..113 wide: on screen the panel shrank to a strip at the right edge, the search field
# became a small button and the dropdown items drew as faded text. Rule (docs/MOD_DEV_LESSONS.md): standard buttons (style 3) stay
# 48 tall and at least 108 wide, the panel stays 360; check_panel_pins() below pins it (route native-panels).
PANEL_W,PANEL_H=360,688
STD_BUTTON_H=48
STD_BUTTON_MIN_W=108   # hanyou_defo: narrowest original use 108 (research/ui_atlas/button_styles.py, UI_ADD_GUIDE 4)
# (name, x, y, w, h) relative to Null_window (node 1). Kind is decided by the runtime (src/native_officer_filter.inl kNodes).
# Node numbers follow this order from 37 (LIST_NODES): keep src/native_officer_filter.inl's enum in step.
# local477 (user ui1209-66..74, design v2 approved 「이대로 만들어」): one search field, 조건 rows 능력 / 내면, 관계 group with its
# result box, a summary line of the active conditions, and a 내면 picker (items, description, 단계) with 결정 / 뒤로. Buttons and the
# texts that lie on no plate come first, then the plates (copies of the delegate caption plate), then the texts on the plates (node
# order = draw order). 소속도시 / 전법 / 시정 are gone (ui1209-69: the search word covers them).
PANEL_PRESETS=[
    (b'Preset_zzmod_stat_pick',24,-154,150,48),    # 능력: 전체 / 통솔 / 무력 / 지력 / 정치 / 매력 (items below)
    (b'Preset_zzmod_stat_value',182,-154,108,48),  # number field: 능력 >= N (the original number pad opens under it)
    (b'Preset_zzmod_stat_ge',294,-158,42,40),      # 「이상」 / 「이하」 text, press to switch (field_rects ge)
    (b'Preset_zzmod_inner_pick',24,-210,150,48),   # 내면 항목 -> picker
    (b'Preset_zzmod_inner_value',182,-210,154,48), # 단계 / 물자 -> picker
    (b'Preset_zzmod_rel_link',24,-308,152,48),
    (b'Preset_zzmod_rel_sworn',184,-308,152,48),
    (b'Preset_zzmod_rel_parent',24,-364,152,48),
    (b'Preset_zzmod_rel_hate',184,-364,152,48),
    (b'Preset_zzmod_summary0',24,-540,312,24),     # 「적용 중: …」, two lines (a text record does not break lines: local477 photo 5)
    (b'Preset_zzmod_summary1',24,-562,312,24),
    (b'Preset_zzmod_clear',24,-588,312,48),
    (b'Preset_zzmod_count',24,-640,312,40),
]+[(b'Preset_zzmod_stat_item%d'%i,24,-202-48*i,150,48) for i in range(6)]+[   # 능력 items, hidden until the pick opens
]+[(b'Preset_zzmod_inner_item%d'%i,24+160*(i%2),-150-52*(i//2),152,48) for i in range(8)]+[   # picker: 의리 야망 / 한조 호전 / 외교 건설 / 물자 전체
]+[(b'Preset_zzmod_stage%d'%i,24+160*(i%2),-458-52*(i//2),152,48) for i in range(6)]+[        # picker: 1..5단계 + 전체, or 금 / 군량 / 병사 / 전체
    (b'Preset_zzmod_pick_ok',24,-630,152,48),      # 결정 left, 뒤로 right (ui1209-66)
    (b'Preset_zzmod_pick_back',184,-630,152,48),
]
PANEL_PLATES=[
    (b'Plate_zzmod_search_cap',24,-16,312,32),
    (b'Plate_zzmod_field',24,-56,312,48),          # the field box: the original image 0x2BA (00_btn_base_white_0) is set at run time
    (b'Plate_zzmod_cond_cap',24,-114,312,32),
    (b'Plate_zzmod_rel_cap',24,-268,312,32),
    (b'Plate_zzmod_rel_box',24,-420,312,120),      # relation result box (relation mode only)
    (b'Plate_zzmod_desc_box',24,-362,312,88),      # picker description box (picker only)
]
PANEL_LATE=[
    (b'Preset_zzmod_search_cap',34,-18,292,28),
    (b'Preset_zzmod_field_light',39,-67,284,28),   # typed word, light copies 1 px off: an outline, readable whatever 0x2BA draws
    (b'Preset_zzmod_field_light2',37,-65,284,28),
    (b'Preset_zzmod_field_txt',38,-66,284,28),     # typed word, dark (on the white box)
    (b'Preset_zzmod_field_hint',38,-66,284,28),    # 「이름·개성·전법·도시」 while empty, grey
    (b'Preset_zzmod_cond_cap',34,-116,292,28),     # 「조건」 / 「내면 항목 고르기」
    (b'Preset_zzmod_rel_cap',34,-270,292,28),      # 「관계」
]+[(b'Preset_zzmod_rel_line%d'%i,34,-422-22*i,292,24) for i in range(5)]+[   # 「연계 기준: 장비」, then ◎ 하후씨 ... (one node a line)
]+[(b'Preset_zzmod_desc%d'%i,34,-368-26*i,292,26) for i in range(3)]          # item description, wrapped by the code
# ui1214-2 (user 「연계기준창 지워버리고 그자리에 최근 검색어를 4개까지 저장할 수 있게」): four standard buttons over the old relation box
# (2 x 2, the box plate stays hidden), appended last so every older node keeps its number (112..115 = NRecent0..).
PANEL_RECENT=[(b'Preset_zzmod_recent%d'%i,24+160*(i%2),-424-52*(i//2),152,48) for i in range(4)]
PANEL_ALL=PANEL_PRESETS+PANEL_PLATES+PANEL_LATE+PANEL_RECENT
PANEL_HIDE=(6,21,33,42,43,51)       # the delegate body's rows, divider and info line: off screen in the panel copy
# standard-button nodes of the panel (src/native_officer_filter.inl buttons[])
PANEL_BUTTONS=(b'Preset_zzmod_stat_pick',b'Preset_zzmod_stat_value',b'Preset_zzmod_inner_pick',b'Preset_zzmod_inner_value',
    b'Preset_zzmod_rel_link',b'Preset_zzmod_rel_sworn',b'Preset_zzmod_rel_parent',b'Preset_zzmod_rel_hate',b'Preset_zzmod_clear',
    b'Preset_zzmod_pick_ok',b'Preset_zzmod_pick_back')+tuple(b'Preset_zzmod_stat_item%d'%i for i in range(6))+tuple(
    b'Preset_zzmod_inner_item%d'%i for i in range(8))+tuple(b'Preset_zzmod_stage%d'%i for i in range(6))+tuple(p[0] for p in PANEL_RECENT)
# panel node -> officer_filter enum name (check_panel_pins compares every one)
PANEL_ENUM={b'Preset_zzmod_stat_pick':'NStatPick',b'Preset_zzmod_stat_value':'NStatValue',b'Preset_zzmod_stat_ge':'NStatGe',
    b'Preset_zzmod_inner_pick':'NInnerPick',b'Preset_zzmod_inner_value':'NInnerValue',b'Preset_zzmod_rel_link':'NLink',b'Preset_zzmod_rel_sworn':'NSworn',
    b'Preset_zzmod_rel_parent':'NParent',b'Preset_zzmod_rel_hate':'NHate',b'Preset_zzmod_summary0':'NSummary0',b'Preset_zzmod_clear':'NClear',
    b'Preset_zzmod_count':'NCount',b'Preset_zzmod_stat_item0':'NStatItem0',b'Preset_zzmod_inner_item0':'NInnerItem0',b'Preset_zzmod_stage0':'NStage0',
    b'Preset_zzmod_pick_ok':'NPickOk',b'Preset_zzmod_pick_back':'NPickBack',b'Plate_zzmod_search_cap':'NSearchPlate',b'Plate_zzmod_field':'NField',
    b'Plate_zzmod_cond_cap':'NCondPlate',b'Plate_zzmod_rel_cap':'NRelPlate',b'Plate_zzmod_rel_box':'NRelBox',b'Plate_zzmod_desc_box':'NDescBox',
    b'Preset_zzmod_search_cap':'NSearchCap',b'Preset_zzmod_field_light':'NFieldLight',b'Preset_zzmod_field_txt':'NFieldTxt',
    b'Preset_zzmod_field_hint':'NFieldHint',b'Preset_zzmod_cond_cap':'NCondCap',b'Preset_zzmod_rel_cap':'NRelCap',b'Preset_zzmod_rel_line0':'NRelLine0',
    b'Preset_zzmod_desc0':'NDesc0',b'Preset_zzmod_recent0':'NRecent0'}
# Step 2 test window (docs/NATIVE_PANELS.md 4): 820x600, the same frame stretched, two tabs, a text area and two buttons.
TEST_KTID=0x52337EC8
TEST_NAME='06_07_03_item_en'
TEST_W,TEST_H=820,600
TEST_PRESETS=[
    (b'Preset_zzmod_test_title',24,-16,772,44),
    (b'Preset_zzmod_test_tab1',24,-68,180,64),
    (b'Preset_zzmod_test_tab2',204,-68,180,64),
    (b'Preset_zzmod_test_body',24,-150,772,300),
    (b'Preset_zzmod_test_ok',400,-524,190,48),
    (b'Preset_zzmod_test_close',606,-524,190,48),
]
# Step 3 delegation settings window (docs/NATIVE_PANELS.md 3-3): the original auto-search settings body 06_07_01_jinji_search_cn
# (01358D6E, LCSK9500) under the registered unused name below, at the approved design size 820x600 (auto_commands kW/kH; local438~439
# were removed because an original-layout window did not match the design). Its three radio rows (실행무장 4, 귀환 일수 3, 중시항목 2,
# made by the original radio styles 0x12/0x13/0x14) are narrowed to the 742-wide inner area and move down under two tabs; the
# 명령/파견 info line goes off screen; Preset nodes 56..77 under the window carry the title, tabs, 제외 rows, the 포상 tab and 저장/닫기.
# Original records of the same image at widths 252/332/492 differ only in id, size (+44/+46), parent and their nine slot refs, and
# list_re's frame differs from this one the same way: a size is only +44/+46 (no 9-slice data to rescale).
DELEGATE_KTID=0x4478851E
DELEGATE_NAME='09_01_01_event_list_offset_00_en'
DELEGATE_SOURCE=0x01358D6E
DELEGATE_NODES=56
DELEGATE_W,DELEGATE_H=1044,600     # local457: the original width again (user local456: radio texts wider than 742/4 buttons)
DELEGATE_INNER=970                  # 39 left margin as the original rows
DELEGATE_ROWS=(6,21,33)             # Null_jikkou_busyo, Null_kikan, Null_juyou (Root children)
# (x, y, width) per row: 실행 무장 full width under the tabs, 귀환 일수 and 중시 항목 side by side below it (user mockup B)
DELEGATE_ROW_XYW=((39,-128,970),(39,-224,475),(534,-224,475))
# radio nodes per row; the original steps them by width-12 (12 px overlap), image child = same size, label child at x 12
DELEGATE_RADIOS=((9,12,15,18),(24,27,30),(36,39))
DELEGATE_HIDE=(42,43,51)            # 000_cmn_line_info, Null_meirei, Null_haken
DELEGATE_SOURCE_PRESET=43          # Null_meirei: 88 bytes; copies get no children and no slots
DELEGATE_PLATE_SOURCE=7            # 000_cmn_base_txt_jikkou: 144-byte image record (the dark caption plate), no children
def radio_step(width,n):return (width-12)//n
LOY_W=(970-4*12)//5                 # five 의리 columns, 12 apart
DELEGATE_PRESETS=[
    (b'Preset_zzmod_dlg_title',39,-14,600,40),
    (b'Preset_zzmod_dlg_tab_search',39,-54,220,64),
    (b'Preset_zzmod_dlg_tab_reward',259,-54,220,64),
    # 탐색 tab, under the three original rows
    (b'Preset_zzmod_dlg_ex_officer',39,-354,475,48),
    (b'Preset_zzmod_dlg_ex_base',534,-354,475,48),
    # footer
    (b'Preset_zzmod_dlg_hint',46,-540,560,40),
    (b'Preset_zzmod_dlg_save',613,-536,190,48),
    (b'Preset_zzmod_dlg_close',819,-536,190,48),
    # 포상 tab (shown in place of the three rows and the 제외 row: ui_node_visible)
    (b'Preset_zzmod_dlg_common',39,-162,240,48),
]+[(b'Preset_zzmod_dlg_star%d'%(i+1),39+i*(LOY_W+12),-300,LOY_W,48) for i in range(5)]+[   # number fields under the plates
    (b'Preset_zzmod_dlg_star_hint',46,-356,960,32),
    (b'Preset_zzmod_dlg_gov',39,-430,240,48),
    (b'Preset_zzmod_dlg_gov_hint',299,-434,710,40),
]
# 의리 plates: copies of the original caption plate (DELEGATE_PLATE_SOURCE), one per column; node ids after the presets
# local474 (user 「제외 무장, 제외 도시 도 실행무장처럼 테두리 감싸줘 … 포상위임쪽도 이런방식으로」): the five captions sit on the same
# plate as the original 실행 무장 row: plate at row x+7, 210x32; centred text at row x+17, y-2, 190x28 (06_07_01_jinji_search_cn 7/8).
# local475 (user 「포상위임은 ui 칸좀 버튼이랑 잘좀 맞춰줘」, ui1209-62): each plate starts where the button under it starts and is as wide
# as the 공통 / 태수 buttons (240); the text is centred on it.
CAPTION_W=240
CAPTIONS=[(b'dlg_ex_officer_cap',39,-322),(b'dlg_ex_base_cap',534,-322),(b'dlg_common_cap',39,-130),(b'dlg_star_cap',39,-226),(b'dlg_gov_cap',39,-398)]
DELEGATE_PLATES=[(b'Plate_zzmod_dlg_loy%d'%(i+1),39+i*(LOY_W+12),-262,LOY_W,32) for i in range(5)]+[
    (b'Plate_zzmod_'+n,x,y,CAPTION_W,32) for n,x,y in CAPTIONS]
# 「의리 N」 texts and the captions (text records), after the plates so they draw over them
DELEGATE_LATE=[(b'Preset_zzmod_dlg_loy%d'%(i+1),39+i*(LOY_W+12),-262,LOY_W,32) for i in range(5)]+[
    (b'Preset_zzmod_'+n,x+10,y-2,CAPTION_W-20,28) for n,x,y in CAPTIONS]
# local463 (user 「탭이 활성화 되었다는 네모 테두리 느낌이 안나」): copies of the original gold divider 000_cmn_line_info (node 42,
# 144 bytes, 8 tall) along the tab bottom, open under the active tab (runtime shows one set per tab), plus one above the footer.
DELEGATE_LINE_SOURCE=42
TAB_LINE_Y=-114
DELEGATE_LINES=[
    (b'Line_zzmod_dlg_tab0',259,TAB_LINE_Y,750,8),   # 탐색 active: right of the 탐색 tab
    (b'Line_zzmod_dlg_tab1a',39,TAB_LINE_Y,220,8),   # 포상 active: left of the 포상 tab
    (b'Line_zzmod_dlg_tab1b',479,TAB_LINE_Y,530,8),  # 포상 active: right of the 포상 tab
    (b'Line_zzmod_dlg_foot',25,-522,994,8),          # above 저장/닫기
]
DELEGATE_ALL=DELEGATE_PRESETS+DELEGATE_PLATES+DELEGATE_LATE+DELEGATE_LINES   # node order from DELEGATE_NODES
# local461 small pick window (user mockups v5/v6: 제외 무장 선택 / 제외 도시 선택, 640 wide). One layout for both pickers: the list
# frame stretched as the panel, a title, a search field (officers) or a note line (cities), five column captions, nine row buttons
# with five cell texts each, ▲/▼ scroll, a footer hint and 뒤로/결정. Columns: officers 무장 / 소속 / 신분 / 개성 (the 개성 cell runs
# into the empty fifth), cities 거점 / 종류 / 태수 / 소속 무장 / 군단. Node order below = runtime node numbers from 37
# (src/native_auto_commands.inl pick_native).
PICK_KTID=0x4ACE73EE
PICK_NAME='11_01_08_00_item_en'
# local475 (user 「제외무장 선택 패널이랑 제외도시 선택 패널을 폭을 좀 넓히란거야」「지금 아무것도 안보여」「도시목록은 왜 저렇게 휑한거야」):
# 1200 wide. Each row is a run of original radio segments, one per column (0x12 left, 0x13 centre, 0x14 right, stepped by width-12
# as the original radio rows), each with its own button text (local474 texts as row children drew under the bars: nothing showed;
# childless tab/radio buttons show their own text, photo of local474 위임 tabs). Officers and cities have their own segment sets
# (4 / 5 columns); one set shows. All segments of a row share the click code and ui_select (orange = chosen). Empty rows stay as
# disabled bars so a short list still reads as a list.
PICK_W,PICK_H=1200,760
PICK_ROWS=10
PICK_ROW_W=1152
PICK_SEGS={b'o':(200,200,140,648),b'c':(230,140,230,180,420)}   # widths; overlaps 12 between neighbours
def pick_segs(kind):
    out,x=[],0
    for w in PICK_SEGS[kind]:out.append((x,w));x+=w-12
    assert x+12==PICK_ROW_W,(kind,x+12)
    return out
PICK_PRESETS=[
    (b'Preset_zzmod_pick_title',24,-14,1152,40),
    (b'Preset_zzmod_pick_field',24,-60,1016,48),
    (b'Preset_zzmod_pick_clear',1052,-60,124,48),
    (b'Preset_zzmod_pick_note',24,-112,1152,28),
]+[(b'Preset_zzmod_pick_head_%s%d'%(k,c),24+x,-142,w,32) for k in (b'o',b'c') for c,(x,w) in enumerate(pick_segs(k))]+[
    (b'Preset_zzmod_pick_seg_%s%d_%d'%(k,r,c),24+x,-176-r*50,w,48) for k in (b'o',b'c') for r in range(PICK_ROWS) for c,(x,w) in enumerate(pick_segs(k))]+[
    (b'Preset_zzmod_pick_up',696,-694,108,48),
    (b'Preset_zzmod_pick_down',812,-694,108,48),
    (b'Preset_zzmod_pick_hint',24,-698,660,40),
    (b'Preset_zzmod_pick_back',1056,-694,120,48),  # local477 (ui1209-66): 결정 left, 뒤로 right
    (b'Preset_zzmod_pick_ok',928,-694,120,48),
]
# local501 (user 2026-12-09 「제외무장 제외도시 그리고 무장검색기 잘만들었잖아 또 왜 바보가 됐어」): the sortie 전법 습득 window and the
# 명품 board were descriptor windows (870410: a see-through blur panel, bare text, tab-skin toggles = local497~500 photos). Both are now
# list_re copies like the pick window above: opaque original frame, caption / text records, rows of original radio segments
# (0x12 / 0x13 / 0x14 kind 1, own button text, ui_select = orange), standard buttons 108+ wide and 48 tall.
LEARN_KTID=0x0E8E59D2
LEARN_NAME='11_01_05_00_info_area0_en'
LEARN_W,LEARN_H=1200,520
LEARN_ROWS,LEARN_COLS=6,5
LEARN_SEG_W=(1152+(LEARN_COLS-1)*12)//LEARN_COLS   # five segments of one run, 12 overlap: 240
LEARN_PRESETS=[
    (b'Preset_zzmod_lrn_title',24,-14,1152,40),
    (b'Preset_zzmod_lrn_note',24,-58,1152,28),
]+[(b'Preset_zzmod_lrn_seg_%d_%d'%(r,c),24+c*(LEARN_SEG_W-12),-96-r*56,LEARN_SEG_W,48) for r in range(LEARN_ROWS) for c in range(LEARN_COLS)]+[
    (b'Preset_zzmod_lrn_hint',24,-456,880,40),
    (b'Preset_zzmod_lrn_ok',928,-452,120,48),
    (b'Preset_zzmod_lrn_back',1056,-452,120,48),
]
BOARD_KTID=0x0C3BC8F5
BOARD_NAME='11_01_06_00_info_gundan0_en'
BOARD_W,BOARD_H=1880,752
# local504 (user 2026-12-10 「칸을 이어붙인듯한 네모칸 직렬연결 극혐임. 하나로 인식되게끔」「탭에 통솔 버튼이나 지력버튼 누르면 … 정렬」
# 「스크롤방식으로」「명품이랑 초상화 … 안보이니까」, mockup v1 「시안대로 진행」): one radio per row (the runtime writes the column texts
# into it, Layout ui_cells), header tabs as radio runs, category tabs, a slim track + thumb per list. Rows, tabs and buttons stay 48 tall
# (UI_ADD_GUIDE 4); x/y are the top-left, y down from the window top.
# local506 (ui1210-11/13, user 2026-12-10 「하얀글씨로 과한 설명은 독이 됌.. 설명은 간단하게 테두리로 감싸서 키워드식으로 / 명품칸 테두리
# 칠하고 무장칸 테두리 칠하고」「레이아웃을 3단으로 나누고 좌측 명품 우측 무장 중간에 위에는 선택된 명품 아래는 선택된 무장 네모 초상화
# (원작 명품칸처럼) 해서 수여버튼」, mockup v2 「제안대로 진행」): three framed columns (items 736, the trade column 336, officers 752).
# The bottom strip and its three long white lines are gone; the middle column shows the chosen item (picture, name, keyword chips) over
# the chosen officer (square portrait in a frame, name, chips), the order cost chip and 수여 / 해제 + 닫기. 같은 칸 left the officer
# list (radio widths: 96 minimum) for a middle chip; ten rows per list. Frames and chips are copies of list_re's own face frame
# (24 win_000_cmn_prt_face_frame, 9-slice, lesson AY: same-body image records only); the chip words are text records over them.
# Node order = draw order: frames, then pictures, then texts, then the buttons the runtime makes on their Presets.
BOARD_ROWS,BOARD_THUMBS=10,9
BOARD_ROW_Y0,BOARD_ROW_STEP=182,52
BOARD_ITEM_X,BOARD_ITEM_W=28,684
BOARD_PERSON_X,BOARD_PERSON_W=1124,712
BOARD_TRACK_H=BOARD_ROWS*BOARD_ROW_STEP-4
BOARD_THUMB_H=80
# ui1210-28 (local513, user 「스크롤바 네모는 원작 UI랑 비슷한 노란색계열로 칠해주고」): the thumb is a copy of list_re's scroll-arrow image record
# (35, unrotated) showing part 55 = the opaque middle third of 000_cmn_scr_base (a pale 197,202,189 bar in the common atlas), with the
# record's four corner colours (+64, RGBA as the text records) set to caption gold, so it draws as a gold bar.
THUMB_PART,THUMB_RGBA=55,(255,214,92,255)
# local514 (ui1210-29 「스크롤바가 그냥 노란색 선으로 보이는데? 상자가 아니라?」): 000_cmn_scr_base is 16 wide with only columns 6..9 opaque,
# so the node is 4x the bar: 48 wide centred on the track draws a 12 px gold box.
THUMB_W=48
BOARD_ITEM_HEADS=((0,264),(252,168),(408,96),(492,192))                            # 명품 / 효과 / 가치 / 가진 무장 (relative to the row; ui1210-31 가치)
BOARD_PERSON_HEADS=((0,192),(180,96),(264,96),(348,96),(432,96),(516,96),(600,112))   # 무장 / 통솔..매력 / 오름
BOARD_CATS=8
BOARD_CAT_W=(BOARD_ITEM_W+(BOARD_CATS-1)*12)//BOARD_CATS   # one run over the item rows, 12 overlap: 96 (the radio minimum)
BOARD_FRAMES=((16,736),(764,336),(1112,752))   # x, width of the item / trade / officer columns; all from y 60, 676 tall
BOARD_MID_X=776                                # inner left of the trade column (312 wide)
# ui1210-17/22/24 (local510, user 「원작에 네모난 초상화랑 명품 그림 제대로 크기 맞춰서 못하나?」): list_re's dummy_face record (22) is a two-layer
# part (table 4 entry 29: dummy_face + the square mask 000_cmn_mask_face_04shikaku2). Shrunk to 128x128 it squeezed the 484x512 face and
# showed only the small mask square (local506~509 「콩알만」), and the item art was clipped by the same mask (the 82x75 box). Both picture
# nodes also loaded into the one dummy_face texture, so the last art showed in both (local508 「무장무장 / 명품명품」).
# Now: the item picture is a copy of dummy_pad (record 10, part 18: texture dummy_pad alone, full UV), a 128x128 square; the portrait is a
# copy of dummy_face at the original row's scale 0.459 (record 21) and offset (the mask square sits 38.5 px above the face centre, under
# the 140x140 cmn_face_frame), so it is the original 무장선택 square face.
BOARD_PIC_X,BOARD_PIC_PAD=18,12   # local515 (ui1210-30 「초상화랑 무장칸 테두리가 그림을 못품는」): 6 left the ornate band under the picture
#                # picture left inside the trade column, frame margin around the item picture
BOARD_ITEM_PIC=140                             # item picture (dummy_pad copy), square; local512: the portrait square's size (ui1210-27)
BOARD_ITEM_Y=144   # local514 (ui1210-29) moved the middle column down; local515: frames 164, captions 48-tall tabs (layout below)
BOARD_FACE_FRAME,BOARD_FACE_Y=140,412          # the original row's cmn_face_frame size; its top
BOARD_FACE_S=0.44                              # the original row's cmn_face_type_04 scale is 0.459 (record 21 +0x24/+0x28); local514 (ui1210-29
                                               # 「초상화 담는 테두리랑 약간 언밸런스해서 테두리가 작아보이는」): 0.44, the square ~4% smaller inside the same frame
BOARD_FACE_W,BOARD_FACE_H=round(484*BOARD_FACE_S),round(512*BOARD_FACE_S)   # 222 x 235
BOARD_FACE_CX=BOARD_PIC_X+BOARD_FACE_FRAME//2  # frame centre (relative to BOARD_MID_X)
BOARD_FACE_CY=BOARD_FACE_Y+BOARD_FACE_FRAME//2+round(38.5*BOARD_FACE_S/0.459)   # title1217-9 (local631 photo: the face covered the frame's top line and left 19 below): the 9 up of local512 is gone
BOARD_SIDE_X=BOARD_PIC_X+BOARD_FACE_FRAME+BOARD_PIC_PAD+12   # names and chips right of the picture frames
BOARD_SIDE_W=312-BOARD_SIDE_X
# ui1210-27 (local512, user 「명품칸이랑 사진칸이랑 받을무장 칸이랑 무장 사진칸이랑 미묘하게 테두리 정렬 안맞는거」): the caption boxes
# (명품 / 받을 무장) and the cost box start at the picture frames' left edge, the captions as wide as the frames.
BOARD_BOX_X=BOARD_PIC_X-BOARD_PIC_PAD
BOARD_BOX_W=BOARD_FACE_FRAME+2*BOARD_PIC_PAD
DIV_Y,DIV_LEN,DIV_L_CX,DIV_R_CX=320,112,80,232   # ui1210-30: the ▼ line between the item frame (ends 296) and the officer tab (344)
DIV_RGBA=(255,214,92,190)
def _y(y):return -y
BOARD_PRESETS=[(b'Preset_zzmod_awd_frame_%s'%k,x,_y(60),w,676) for k,(x,w) in zip((b'item',b'mid',b'person'),BOARD_FRAMES)]+[
    # title1217-5 (user 「이미지도 나노바나나한테서왔어 이대로 해보자」): the user's picture over the trade column's frame, under everything else
    (b'Preset_zzmod_awd_back',BOARD_FRAMES[1][0],_y(60),BOARD_FRAMES[1][1],676),
    (b'Preset_zzmod_awd_chipf_orders',1664,_y(12),200,40),
    # ui1210-30 (local515, user 「하얀색 테두리에 글만 적어놓으니까 … 명품이니까 너무 심심하지 않으면」 → proposal 「추천안대로 진행」): the
    # captions are header tabs shown chosen (dark red, gold edge and words, as 「효과 ▼」) and the keyword chips are list-row bars (cream),
    # both made by the runtime on these Presets (buttons: 48 tall); the text records below them stay blank.
    (b'Preset_zzmod_awd_tab_icap',BOARD_MID_X+BOARD_BOX_X,_y(BOARD_ITEM_Y-BOARD_PIC_PAD-56),BOARD_BOX_W,48),
    (b'Preset_zzmod_awd_bar_ieff',BOARD_MID_X+BOARD_SIDE_X,_y(184),BOARD_SIDE_W,48),
    (b'Preset_zzmod_awd_bar_ihold',BOARD_MID_X+BOARD_SIDE_X,_y(240),BOARD_SIDE_W,48),
    (b'Preset_zzmod_awd_tab_pcap',BOARD_MID_X+BOARD_BOX_X,_y(BOARD_FACE_Y-BOARD_PIC_PAD-56),BOARD_BOX_W,48),
    (b'Preset_zzmod_awd_bar_pchg',BOARD_MID_X+BOARD_SIDE_X,_y(452),BOARD_SIDE_W,48),
    (b'Preset_zzmod_awd_bar_pslot',BOARD_MID_X+BOARD_SIDE_X,_y(508),BOARD_SIDE_W,48),
    (b'Preset_zzmod_awd_tab_cost',BOARD_MID_X+BOARD_BOX_X,_y(572),300,48),
    (b'Preset_zzmod_awd_picf_item',BOARD_MID_X+BOARD_PIC_X-BOARD_PIC_PAD,_y(BOARD_ITEM_Y-BOARD_PIC_PAD),BOARD_ITEM_PIC+2*BOARD_PIC_PAD,BOARD_ITEM_PIC+2*BOARD_PIC_PAD),
    (b'Preset_zzmod_awd_picf_taker',BOARD_MID_X+BOARD_PIC_X-BOARD_PIC_PAD,_y(BOARD_FACE_Y-BOARD_PIC_PAD),BOARD_FACE_FRAME+2*BOARD_PIC_PAD,BOARD_FACE_FRAME+2*BOARD_PIC_PAD),
    (b'Preset_zzmod_awd_pic_item',BOARD_MID_X+BOARD_PIC_X,_y(BOARD_ITEM_Y),BOARD_ITEM_PIC,BOARD_ITEM_PIC),
    (b'Preset_zzmod_awd_pic_taker',BOARD_MID_X+BOARD_FACE_CX-BOARD_FACE_W//2,_y(BOARD_FACE_CY-BOARD_FACE_H//2),BOARD_FACE_W,BOARD_FACE_H),
    # ui1210-30: gold hairlines left and right of the ▼ (the thumb's tinted scr_base middle: only the middle quarter of the width is drawn,
    # so a node 4x the line's length and 2 tall draws the line)
    (b'Preset_zzmod_awd_div_l',BOARD_MID_X+DIV_L_CX-2*DIV_LEN,_y(DIV_Y-1),4*DIV_LEN,2),
    (b'Preset_zzmod_awd_div_r',BOARD_MID_X+DIV_R_CX-2*DIV_LEN,_y(DIV_Y-1),4*DIV_LEN,2),
    (b'Preset_zzmod_awd_title',24,_y(14),600,40),
    (b'Preset_zzmod_awd_orders',1672,_y(16),184,32),
    (b'Preset_zzmod_awd_icap',BOARD_MID_X+BOARD_BOX_X+4,_y(BOARD_ITEM_Y-BOARD_PIC_PAD-48),BOARD_BOX_W-8,32),
    (b'Preset_zzmod_awd_iname',BOARD_MID_X+BOARD_SIDE_X,_y(BOARD_ITEM_Y-4),BOARD_SIDE_W,32),
    (b'Preset_zzmod_awd_ieff',BOARD_MID_X+BOARD_SIDE_X+4,_y(192),BOARD_SIDE_W-8,32),
    (b'Preset_zzmod_awd_ihold',BOARD_MID_X+BOARD_SIDE_X+4,_y(248),BOARD_SIDE_W-8,32),
    (b'Preset_zzmod_awd_arrow',BOARD_MID_X,_y(DIV_Y-16),312,32),
    (b'Preset_zzmod_awd_pcap',BOARD_MID_X+BOARD_BOX_X+4,_y(BOARD_FACE_Y-BOARD_PIC_PAD-48),BOARD_BOX_W-8,32),
    (b'Preset_zzmod_awd_pname',BOARD_MID_X+BOARD_SIDE_X,_y(BOARD_FACE_Y-4),BOARD_SIDE_W,32),
    (b'Preset_zzmod_awd_pchg',BOARD_MID_X+BOARD_SIDE_X+4,_y(460),BOARD_SIDE_W-8,32),
    (b'Preset_zzmod_awd_pslot',BOARD_MID_X+BOARD_SIDE_X+4,_y(516),BOARD_SIDE_W-8,32),
    (b'Preset_zzmod_awd_cost',BOARD_MID_X+BOARD_BOX_X+4,_y(580),292,32),
    (b'Preset_zzmod_awd_note',BOARD_MID_X,_y(626),312,32),
    (b'Preset_zzmod_awd_listcap',BOARD_PERSON_X,_y(80),BOARD_PERSON_W,32),
    (b'Preset_zzmod_awd_track_i',BOARD_ITEM_X+BOARD_ITEM_W+4,_y(BOARD_ROW_Y0),12,BOARD_TRACK_H),
    (b'Preset_zzmod_awd_track_p',BOARD_PERSON_X+BOARD_PERSON_W+4,_y(BOARD_ROW_Y0),12,BOARD_TRACK_H),
]+[(b'Preset_zzmod_awd_thumb_i%d'%k,BOARD_ITEM_X+BOARD_ITEM_W+4+6-THUMB_W//2,_y(BOARD_ROW_Y0+k*(BOARD_TRACK_H-BOARD_THUMB_H)//(BOARD_THUMBS-1)),THUMB_W,BOARD_THUMB_H) for k in range(BOARD_THUMBS)]+[
    (b'Preset_zzmod_awd_thumb_p%d'%k,BOARD_PERSON_X+BOARD_PERSON_W+4+6-THUMB_W//2,_y(BOARD_ROW_Y0+k*(BOARD_TRACK_H-BOARD_THUMB_H)//(BOARD_THUMBS-1)),THUMB_W,BOARD_THUMB_H) for k in range(BOARD_THUMBS)]+[
    (b'Preset_zzmod_awd_cat%d'%c,BOARD_ITEM_X+c*(BOARD_CAT_W-12),_y(72),BOARD_CAT_W,48) for c in range(BOARD_CATS)]+[
    (b'Preset_zzmod_awd_head_i%d'%c,BOARD_ITEM_X+x,_y(128),w,48) for c,(x,w) in enumerate(BOARD_ITEM_HEADS)]+[
    (b'Preset_zzmod_awd_head_p%d'%c,BOARD_PERSON_X+x,_y(128),w,48) for c,(x,w) in enumerate(BOARD_PERSON_HEADS)]+[
    (b'Preset_zzmod_awd_row_i%d'%r,BOARD_ITEM_X,_y(BOARD_ROW_Y0+r*BOARD_ROW_STEP),BOARD_ITEM_W,48) for r in range(BOARD_ROWS)]+[
    (b'Preset_zzmod_awd_row_p%d'%r,BOARD_PERSON_X,_y(BOARD_ROW_Y0+r*BOARD_ROW_STEP),BOARD_PERSON_W,48) for r in range(BOARD_ROWS)]+[
    (b'Preset_zzmod_awd_go',BOARD_MID_X,_y(672),150,48),
    (b'Preset_zzmod_awd_close',BOARD_MID_X+162,_y(672),150,48),
]
# The runtime's node names (src/native_awards.inl award_board enum) in BOARD_PRESETS order from 37; check_panel_pins compares them.
BOARD_ENUM=((b'frame_item','nFrameI'),(b'frame_mid','nFrameM'),(b'frame_person','nFrameP'),(b'back','nBack'),(b'chipf_orders','nChipOrders'),(b'tab_icap','nChipICap'),
    (b'bar_ieff','nChipIEff'),(b'bar_ihold','nChipIHold'),(b'tab_pcap','nChipPCap'),(b'bar_pchg','nChipPChg'),(b'bar_pslot','nChipPSlot'),
    (b'tab_cost','nChipCost'),(b'picf_item','nPicFrameI'),(b'picf_taker','nPicFrameP'),(b'pic_item','nPic'),(b'pic_taker','nTaker'),(b'div_l','nDivL'),(b'div_r','nDivR'),
    (b'title','nTitle'),(b'orders','nOrders'),(b'icap','nICap'),(b'iname','nIName'),(b'ieff','nIEff'),(b'ihold','nIHold'),(b'arrow','nArrow'),
    (b'pcap','nPCap'),(b'pname','nPName'),(b'pchg','nPChg'),(b'pslot','nPSlot'),(b'cost','nCost'),(b'note','nNote'),(b'listcap','nListCap'),
    (b'track_i','nTrackI'),(b'track_p','nTrackP'),(b'thumb_i0','nThumbI0'),(b'thumb_p0','nThumbP0'),(b'cat0','nCat0'),(b'head_i0','nHeadI0'),
    (b'head_p0','nHeadP0'),(b'row_i0','nRowI0'),(b'row_p0','nRowP0'),(b'go','nGo'),(b'close','nClose'))
def board_enum_text():
    names=[p[0] for p in BOARD_PRESETS]
    return ','.join('%s=%d'%(e,37+names.index(b'Preset_zzmod_awd_'+k)) for k,e in BOARD_ENUM)+',nNodes=%d'%(37+len(names))
# compat1210 (user 2026-12-10 「우리 모드 설정을 게임 안으로 … 시작화면에 모드 버튼」, 「모드 칸 만들기는 … 한번에 가자」): the in-game mod
# window opened from the title row 「모드」 (src/native_mod_window.inl). A list_re copy like the 명품 board: one framed list of original
# radio rows (one radio per setting, ui_cells texts name / note / 켬·끔, orange = on), the eight tabs as one radio run, the wheel
# scrolls (no page buttons), a slim track + thumb, a keyword chip with the clicked row's effect, 저장 / 닫기 (48 tall, 150 wide).
MOD_KTID=0x5B813344
MOD_NAME='11_01_01_00_info_seiryoku0_en'
MOD_W,MOD_H=1280,872
MOD_ROWS,MOD_TABS,MOD_THUMBS=11,8,9
MOD_ROW_X,MOD_ROW_W,MOD_ROW_Y0,MOD_ROW_STEP=28,1196,136,52
MOD_TRACK_H=MOD_ROWS*MOD_ROW_STEP-4
MOD_THUMB_H=80
MOD_TAB_W=(1228+(MOD_TABS-1)*12)//MOD_TABS   # one run of 1228 with 12 overlap: 164
MOD_PRESETS=[
    (b'Preset_zzmod_mod_frame_list',16,_y(120),1248,600),
    (b'Preset_zzmod_mod_chipf_state',1000,_y(14),264,40),
    (b'Preset_zzmod_mod_chipf_desc',16,_y(732),1248,48),
    (b'Preset_zzmod_mod_title',24,_y(14),600,40),
    (b'Preset_zzmod_mod_state',1004,_y(18),256,32),
    (b'Preset_zzmod_mod_desc',32,_y(740),1216,32),
    (b'Preset_zzmod_mod_hint',24,_y(812),900,40),
    (b'Preset_zzmod_mod_track',MOD_ROW_X+MOD_ROW_W+4,_y(MOD_ROW_Y0),12,MOD_TRACK_H),
]+[(b'Preset_zzmod_mod_thumb%d'%k,MOD_ROW_X+MOD_ROW_W+4,_y(MOD_ROW_Y0+k*(MOD_TRACK_H-MOD_THUMB_H)//(MOD_THUMBS-1)),12,MOD_THUMB_H) for k in range(MOD_THUMBS)]+[
    (b'Preset_zzmod_mod_tab%d'%c,24+c*(MOD_TAB_W-12),_y(66),MOD_TAB_W,48) for c in range(MOD_TABS)]+[
    (b'Preset_zzmod_mod_row%d'%r,MOD_ROW_X,_y(MOD_ROW_Y0+r*MOD_ROW_STEP),MOD_ROW_W,48) for r in range(MOD_ROWS)]+[
    (b'Preset_zzmod_mod_save',942,_y(808),150,48),
    (b'Preset_zzmod_mod_close',1106,_y(808),150,48),
]
# hire1217-14 (user 「0에서 100사이에 마커 두개를 두고 조절하면 좋을거같아 … 확률바는 조금 컸으면 좋겠어」): the 개성 수 page of the 고용무장
# 편집기 (src/native_hire_window.inl) over the first five rows of this same body: three coloured parts, two gold marks with ▼ and value.
# The parts and marks are plain coloured pieces (SOLID_PART); the
# runtime sets their width and place (9338A0 / 932500, as the duel gauge does). The mod window hides all of them.
HIRE_BAR_X,HIRE_BAR_W,HIRE_BAR_Y,HIRE_BAR_H=76,1100,212,84
# title1217-11 (user 「너무 딱딱이라서 디자인감각이 없어 슬라이더랑 마커가」): painted pieces instead of flat boxes. One sheet (tools/make_hire_bar.py)
# rides on the item picture 148; the pieces are cut by the UV entries of parts 9..17 and 19, whose own nodes 9 and 12 are off screen here.
HIRE_EDGE_X,HIRE_EDGE_Y=15,15          # the frame around the bar
HIRE_TAG_W,HIRE_TAG_H,HIRE_NEEDLE_W=100,56,40
HIRE_SHEET=(2048,256)
HIRE_ART=dict(frame=(4,4,HIRE_BAR_W+2*HIRE_EDGE_X,HIRE_BAR_H+2*HIRE_EDGE_Y),
    fill0=(1192,4,48,HIRE_BAR_H),fill1=(1248,4,48,HIRE_BAR_H),fill2=(1304,4,48,HIRE_BAR_H),fill3=(1360,4,48,HIRE_BAR_H),
    shine=(1420,4,240,HIRE_BAR_H),needle=(1680,4,HIRE_NEEDLE_W,HIRE_BAR_H+HIRE_EDGE_Y+28),needle_lit=(1728,4,HIRE_NEEDLE_W,HIRE_BAR_H+HIRE_EDGE_Y+28),
    tag=(1784,4,HIRE_TAG_W,HIRE_TAG_H),tag_lit=(1892,4,HIRE_TAG_W,HIRE_TAG_H))
HIRE_PARTS=dict(zip(('fill0','fill1','fill2','fill3','frame','needle','needle_lit','tag','tag_lit','shine'),(9,10,11,12,13,14,15,16,17,19)))
HIRE_PIECE=((b'hpart0','fill0'),(b'hpart1','fill1'),(b'hpart2','fill2'),(b'hpart3','fill3'),(b'hframe','frame'),(b'hshine','shine'),(b'hmark','needle'),(b'hlmark','needle_lit'),
    (b'htag','tag'),(b'hltag','tag_lit'))
HIRE_ENUM=((b'hpart0','nPart0'),(b'hframe','nBarFrame'),(b'hshine','nShine'),(b'hmark0','nMark0'),(b'hlmark','nMarkLit'),(b'htag0','nTag0'),(b'hltag','nTagLit'),
    (b'hvalue0','nValue0'),(b'hname0','nName0'),(b'hzero','nZero'),(b'hfull','nFull'),(b'hsum','nSum'),(b'hthumb','nGold'))   # src/native_hire_window.inl
def hire_uv(name):   # a fill is stretched, so it is cut inside its piece: no neighbour's colour at its ends
    x,y,w,h=HIRE_ART[name];e=8 if name.startswith('fill') else 0;W,H=HIRE_SHEET
    return (x+e)/W,y/H,(x+w-e)/W,(y+h)/H
def hire_piece(name):
    k=name[len(b'Preset_zzmod_mod_'):]
    return next((v for n,v in HIRE_PIECE if k.startswith(n)),None) if name.startswith(b'Preset_zzmod_mod_') else None
HIRE_PRESETS=[(b'Preset_zzmod_mod_hpart%d'%k,HIRE_BAR_X,_y(HIRE_BAR_Y),48,HIRE_BAR_H) for k in range(4)]+[   # 0개 / 1개 / 2개 / 3개 (hire1217-22)
    (b'Preset_zzmod_mod_hframe',HIRE_BAR_X-HIRE_EDGE_X,_y(HIRE_BAR_Y-HIRE_EDGE_Y),*HIRE_ART['frame'][2:]),
    (b'Preset_zzmod_mod_hshine',HIRE_BAR_X,_y(HIRE_BAR_Y),*HIRE_ART['shine'][2:])]+[
    (b'Preset_zzmod_mod_hmark%d'%k,HIRE_BAR_X,_y(HIRE_BAR_Y-HIRE_EDGE_Y),*HIRE_ART['needle'][2:]) for k in range(3)]+[
    (b'Preset_zzmod_mod_hlmark',HIRE_BAR_X,_y(HIRE_BAR_Y-HIRE_EDGE_Y),*HIRE_ART['needle_lit'][2:])]+[
    (b'Preset_zzmod_mod_htag%d'%k,HIRE_BAR_X,_y(HIRE_BAR_Y-HIRE_EDGE_Y-HIRE_TAG_H),HIRE_TAG_W,HIRE_TAG_H) for k in range(3)]+[
    (b'Preset_zzmod_mod_hltag',HIRE_BAR_X,_y(HIRE_BAR_Y-HIRE_EDGE_Y-HIRE_TAG_H),HIRE_TAG_W,HIRE_TAG_H)]+[
    (b'Preset_zzmod_mod_hvalue%d'%k,HIRE_BAR_X-50,_y(HIRE_BAR_Y-HIRE_EDGE_Y-HIRE_TAG_H+6),100,34) for k in range(3)]+[
    (b'Preset_zzmod_mod_hname%d'%k,HIRE_BAR_X,_y(HIRE_BAR_Y+26),200,32) for k in range(4)]+[
    (b'Preset_zzmod_mod_hzero',HIRE_BAR_X-40,_y(HIRE_BAR_Y+HIRE_BAR_H+30),80,30),
    (b'Preset_zzmod_mod_hfull',HIRE_BAR_X+HIRE_BAR_W-40,_y(HIRE_BAR_Y+HIRE_BAR_H+30),80,30),
    (b'Preset_zzmod_mod_hsum',HIRE_BAR_X+50,_y(HIRE_BAR_Y+HIRE_BAR_H+54),HIRE_BAR_W-100,34),
    (b'Preset_zzmod_mod_hthumb',MOD_ROW_X+MOD_ROW_W+4,_y(MOD_ROW_Y0),12,MOD_THUMB_H)]
MOD_PRESETS+=HIRE_PRESETS
assert HIRE_BAR_Y-HIRE_EDGE_Y-HIRE_TAG_H>=MOD_ROW_Y0 and HIRE_BAR_Y+HIRE_BAR_H+88<=MOD_ROW_Y0+5*MOD_ROW_STEP-8,'the bar page stays inside the first five rows'
# The runtime's node names (src/native_mod_window.inl) in MOD_PRESETS order from 37; check_panel_pins compares them.
MOD_ENUM=((b'frame_list','nFrame'),(b'chipf_state','nChipState'),(b'chipf_desc','nChipDesc'),(b'title','nTitle'),(b'state','nState'),
    (b'desc','nDesc'),(b'hint','nHint'),(b'track','nTrack'),(b'thumb0','nThumb0'),(b'tab0','nTab0'),(b'row0','nRow0'),(b'save','nSave'),
    (b'close','nClose'),(b'hpart0','nBar'))
def mod_enum_text():
    names=[p[0] for p in MOD_PRESETS]
    return ','.join('%s=%d'%(e,37+names.index(b'Preset_zzmod_mod_'+k)) for k,e in MOD_ENUM)+',nNodes=%d'%(37+len(names))
# ui1213-11 (user 2026-12-13 「B로가 새로 만드는게 낫다는게 내판단이야. 내정 버튼 누를때 보여주면되잖아」, 「우리 명품창을 재설계했을때 무장
# 초상화도 띄우고 잘했어 참고해보면 좋을거같아」): the 본성 menu's 내정 panel (src/native_domestic_shortcut.inl). A list_re copy like the
# 명품 board: two framed columns 모병담당 / 훈련담당, each a caption tab, the square portrait in the original face frame size (140, the
# board's math), the officer name button (opens the picker) and 해임. The two portraits use the two face records of list_re
# (22 dummy_face_0001, 29 dummy_face_0002: parts 29 / 39) so they do not share one texture (local508 「무장무장」).
DOM_KTID=0x11A26016
DOM_NAME='06_03_05_naisei_city_en'
# ui1213-24 (user 2026-12-13 「사진5에서 보이잖아 병사 랑 사기변화 (모병 훈련) 그리고 비용/월 비용/순 … 내정 담당도 한줄 넣어서
# 다시만들면 되겠구만」): three rows like the original city screen (06_03_05_naisei_city): 내정방침 (the five original choices
# 현상·상업·농업·병영·위임 as one radio run), 모병담당 and 훈련담당 (square portrait, name button, 해임, change and cost lines).
# title1217-3 (user 2026-12-17 「난 좀더 아기자기하게 minimum으로」「본성 메뉴랑 높이를 비슷하게 구성해서 폭만 조금 조절해서」「도시내정에 개성칸은 꼭 넣고싶고 원작처럼
# 초상화 위에 무장이름 해임 버튼 넣고 내정방침을 세로로 쌓는 방식」): the 본성 menu is 168 x 368, so the panel is 372 tall. Left: the five policies in a
# column; right: one card each for 모병 and 훈련 (name button and 해임 over the portrait, the original trait chip with the cost beside it, two
# number lines). Widths come from the user's photo (body text: a hangul 25, a digit 14): 「금 1250/월」 is 136, 「통솔 84  무력 84」 214.
# title1217-8 (user 「초상화가 많이 작긴하네.. 초상화 크기를 키울 방법없나?」): the portrait takes the card's whole height (the visible square 88 -> 122),
# the buttons and numbers stand right of it; the policy column is 10 narrower and the panel 24 wider.
DOM_W,DOM_H=576,372
DOM_POL_X,DOM_POL_W,DOM_POL_Y,DOM_POL_STEP=12,96,84,54
DOM_SEG_N=5
DOM_OFF_Y,DOM_OFF_STEP=50,158
DOM_CARD_X=114
DOM_PICF=148                   # the ornate frame (its line is drawn 139 wide); the visible square of the portrait is DOM_FACE_FRAME inside it
DOM_FACE_FRAME=122
DOM_FACE_S=0.44*DOM_FACE_FRAME/135   # local631 photo: scale 0.44 shows a 135 square
DOM_FACE_W,DOM_FACE_H=round(484*DOM_FACE_S),round(512*DOM_FACE_S)
DOM_TRAIT_X,DOM_TRAIT_DY=272,52   # the 158 x 40 chip, made by the runtime right of the portrait (no node here)
def _dom_officer(k):
    y0=DOM_OFF_Y+k*DOM_OFF_STEP
    fx,fy=DOM_CARD_X+4,y0
    cx=fx+DOM_PICF//2
    # ui1213-39: the mask square sits 38.5 px (at scale 0.459) above the picture's centre; below it the picture is transparent
    cy=fy+DOM_PICF//2+round(38.5*DOM_FACE_S/0.459)
    return [
        (b'Preset_zzmod_dom_frame%d'%(k+1),DOM_CARD_X,_y(y0-4),DOM_W-8-DOM_CARD_X,156),
        (b'Preset_zzmod_dom_picf%d'%k,fx,_y(fy),DOM_PICF,DOM_PICF),
        (b'Preset_zzmod_dom_pic%d'%k,cx-DOM_FACE_W//2,_y(cy-DOM_FACE_H//2),DOM_FACE_W,DOM_FACE_H),
        (b'Preset_zzmod_dom_name%d'%k,DOM_TRAIT_X-4,_y(y0),192,48),
        (b'Preset_zzmod_dom_fire%d'%k,458,_y(y0),108,48),
        (b'Preset_zzmod_dom_cost%d'%k,432,_y(y0+56),136,32),
        (b'Preset_zzmod_dom_chg%d'%k,DOM_TRAIT_X,_y(y0+94),294,28),
        (b'Preset_zzmod_dom_stat%d'%k,DOM_TRAIT_X,_y(y0+121),294,28),
    ]
# ui1213-51 (user 「개성칸 원작처럼 넓게해주면 안돼?」): the officer card (cmn_dlg_officer_new, CB7DEBFC) shows its trait chips 158 x 40
# (records 28..31: chip 158x40, HitArea at 79,-20 152x34, mrk_base 152x34, val_fc001 144x28); the stand-alone cmn_mrker is 70 x 38.
# cmn_mrker_en (registry key C7084970 -> layout 08788670, no PE literal: the game never loads it) has the same 7 records, so its body
# becomes the card-sized chip (same textures, own body tables; only the sizes and the two centred offsets change).
MRK_KTID=0x08788670
MRK_NAME='cmn_mrker_en'
MRK_SIZES={0:(None,None,158,40),1:(79,-20,152,34),2:(None,None,152,34),3:(None,None,144,28),4:(79,-20,158,40),5:(None,None,158,40),6:(None,None,158,40)}
def build_wide_chip(d):
    from build_main_buttons import node_offsets
    out=bytearray(d);S=lcsk_sections(out);pos=node_offsets(out,S)[5]
    rec,tabs,_=parse_body(bytes(out))
    assert [table_names(raw) for kk,c,raw in tabs if kk==1][0]==[b'Root',b'HitArea',b'mrk_base',b'val_fc001',b'mrk_forcus',b'000_cmn_cur_waku',b'000_cmn_cur_waku_0001']
    for i,(x,y,w,h) in MRK_SIZES.items():
        r=bytearray(out[pos[i]:pos[i+1]]);set_xywh(r,x,y,w,h);out[pos[i]:pos[i+1]]=r
    return bytes(out)
DOM_PRESETS=[(b'Preset_zzmod_dom_title',16,_y(8),114,34),   # the city's name
    (b'Preset_zzmod_dom_info',134,_y(8),136,34),        # its gold
    (b'Preset_zzmod_dom_order',298,_y(8),262,34),       # 명령서, right edge
    (b'Preset_zzmod_dom_frame0',8,_y(46),104,314),
    (b'Preset_zzmod_dom_poltab',8,_y(50),104,32)]+[
    (b'Preset_zzmod_dom_pol%d'%c,DOM_POL_X,_y(DOM_POL_Y+c*DOM_POL_STEP),DOM_POL_W,48) for c in range(DOM_SEG_N)]+_dom_officer(0)+_dom_officer(1)
assert DOM_POL_W>=96 and DOM_POL_Y+(DOM_SEG_N-1)*DOM_POL_STEP+48<=360 and DOM_OFF_Y+DOM_OFF_STEP+152<=DOM_H-8 and DOM_TRAIT_X+158<=432 and DOM_CARD_X+4+DOM_PICF<=DOM_TRAIT_X and DOM_PICF<=152,'policy column and the two cards inside the panel (title1217-3)'
# The runtime's node names (src/native_domestic_shortcut.inl) in DOM_PRESETS order from 37; check_panel_pins compares them.
DOM_ENUM=((b'title','nTitle'),(b'info','nInfo'),(b'order','nOrder'),(b'frame0','nFrame0'),(b'poltab','nPolTab'),(b'pol0','nPol0'),
    (b'frame1','nFrame1'),(b'picf0','nPicF0'),(b'pic0','nPic0'),(b'name0','nName0'),(b'fire0','nFire0'),(b'cost0','nCost0'),(b'chg0','nChg0'),(b'stat0','nStat0'),
    (b'frame2','nFrame2'),(b'picf1','nPicF1'),(b'pic1','nPic1'),(b'name1','nName1'),(b'fire1','nFire1'),(b'cost1','nCost1'),(b'chg1','nChg1'),(b'stat1','nStat1'))
def dom_enum_text():
    names=[p[0] for p in DOM_PRESETS]
    return ','.join('%s=%d'%(e,37+names.index(b'Preset_zzmod_dom_'+k)) for k,e in DOM_ENUM)+',nNodes=%d'%(37+len(names))
# local504: picture and scroll nodes are copies of list_re's own image records (lesson AY: image records point into their body's
# tables, so they are copied only inside the same body): 22 dummy_face_0001 (144, the 932D40 target), 36 000_cmn_scr_base_0000
# (736, the original scroll track), 24 win_000_cmn_prt_face_frame (736, the thumb; local506 also the column frames, the picture
# frames and the chips). Byte 48 is the pivot (high nibble x, low nibble y: 0 = left/top, 1 = centre); the copies get 0 so x, y are
# the top-left like every other copy here.
# local512 (ui1210-26, user 「가운데 레이어 흰색선이 조금 초라해보인다 … 테두리도 세련되게 한번 감싸서」): the trade column and the two picture
# frames are copies of the window's own 000_cmn_base_dialog_00 (record 3, the ornate frame of the board itself) instead of the thin
# face-frame line; the small chips keep the line (the dialog corners need more than 36 px).
IMAGE_SPECS={b'Preset_zzmod_awd_frame_mid':(3,736),b'Preset_zzmod_awd_picf_':(3,736),b'Preset_zzmod_awd_pic_taker':(22,144),b'Preset_zzmod_awd_pic_item':(10,144),b'Preset_zzmod_awd_back':(13,144),b'Preset_zzmod_awd_track_':(36,736),b'Preset_zzmod_awd_thumb_':(35,144),b'Preset_zzmod_awd_div_':(35,144),
             b'Preset_zzmod_awd_frame_':(24,736),b'Preset_zzmod_awd_chipf_':(24,736),
             b'Preset_zzmod_mod_track':(36,736),b'Preset_zzmod_mod_thumb':(24,736),b'Preset_zzmod_mod_frame_':(24,736),
             b'Preset_zzmod_mod_chipf_':(24,736),b'Preset_zzmod_mod_hthumb':(35,144),**{b'Preset_zzmod_mod_'+k:(10,144) for k,v in HIRE_PIECE},
             b'Preset_zzmod_frw_back':(3,736),b'Preset_zzmod_fra_back':(3,736),   # formrules1228: the frame twice more, so the title does not show through
             b'Preset_zzmod_dom_frame':(24,736),b'Preset_zzmod_dom_picf':(3,736),b'Preset_zzmod_dom_pic0':(22,144),b'Preset_zzmod_dom_pic1':(29,144)}
def image_spec(name):   # the longest matching prefix wins (pic_taker before pic_)
    for k in sorted(IMAGE_SPECS,key=len,reverse=True):
        if name.startswith(k):return IMAGE_SPECS[k]
    return None
COPY_SOURCE=5            # cmn_btn_tab_l: 88 bytes, no children, no slots
HIDE_ROOT_KIDS=(4,8,11,14,17,32)   # tabs, pad icons, header, list area, scroll bar: off screen in the panel copy

# title1217-5: the trade column's picture rides on the item picture 149 (kind 0x11, table sti_item149 = the whole texture): no item and no
# tactic book of the game's data or its 50 scenarios uses 142..149, and the original item editor lists only the pictures of real items
# (5FE5A0). Record 13 (dummy_pad_0000, part 28) is off screen in the copy; the chosen item's picture uses record 10 (part 18).
BACK_KTID,BACK_TABLE,BACK_ART,BACK_SIZE=0x06E6D1EE,0x6FEE3A23,149,(512,1024)
BACK_FILE=P/'development/native_art/award_back_512x1024.bc3z'
HIRE_KTID,HIRE_TABLE,HIRE_ITEM=0x7A46A6ED,0xD54D77A2,148
HIRE_FILE=P/'development/native_art/hire_bar_2048x256.bc3z'
def build_picture(old,file,size):
    import zlib
    blocks=zlib.decompress(file.read_bytes());w,h=size;assert len(blocks)==w*h
    assert old[:8]==b'GT1G0600' and len(old)==56+512*512 and old[36:39]==bytes((0x10,0x5B,0x99)) and struct.unpack_from('<I',old,8)[0]==len(old),'unused item picture: one 512 x 512 BC3 texture'
    new=bytearray(old[:56]);new[38]=(w.bit_length()-1)|(h.bit_length()-1)<<4;struct.pack_into('<I',new,8,56+w*h);new+=blocks   # sizes as powers of two
    t=g1t.g1t_textures(bytes(new))[0];assert (t['w'],t['h'],t['mip'],t['data'],t['end'])==(w,h,1,56,len(new))
    return bytes(new)

def h31(name):
    h,p=0,1
    for c in name.encode():
        p=(p*31)&0xffffffff;h=(h+p*(c-256 if c>127 else c))&0xffffffff
    return h

def locator(index):   # 'offset@size#bank&part' (hex): the last +0x10 bytes of the entry (a texture's entry has fields before it)
    return index[-struct.unpack_from('<Q',index,16)[0]:].split(bytes(1))[0].decode('ascii')

def original_raw(ktid,staged):
    """The original IDRK entry of ktid, read through its ORIGINAL index entry (after an install the live index points to our bank)."""
    index=original_index(ktid,staged)
    loc=locator(index);off,rest=loc.split('@')
    size,bank=(rest.split('#')+['0'])[:2];bank=int(bank.split('&')[0],16)
    bp=g1t.RDB.with_name(g1t.RDB.name+'.bin'+(str(bank) if bank else ''))
    with bp.open('rb') as f:f.seek(int(off,16));return f.read(int(size,16))

def pristine_body(ktid,staged):
    body=decompress(original_raw(ktid,staged))
    ref=MAIN/('research/ui_atlas/layout_bodies/%08X.lcsk'%ktid)
    if ref.exists():assert ref.read_bytes()==body,('original body differs from atlas copy',hex(ktid))
    return body

def original_index(ktid,staged):
    prior=next((x for x in staged if x['ktid']==ktid),None)
    if prior is not None:return base64.b64decode(prior['original_entry'])
    index=index_entry(ktid)
    assert struct.unpack_from('<I',index,36)[0]==ktid
    loc=locator(index)   # 'offset@size#bank&part' (hex) after the 56-byte entry head
    bank=int(loc.split('#')[1].split('&')[0],16) if '#' in loc else 0
    assert bank<24,('index entry already points to a mod bank (another mod changed this layout)',hex(ktid),loc)
    return index

def set_xywh(rec,x=None,y=None,w=None,h=None):
    if x is not None:struct.pack_into('<f',rec,8,float(x))
    if y is not None:struct.pack_into('<f',rec,12,float(y))
    if w is not None:struct.pack_into('<H',rec,44,w)
    if h is not None:struct.pack_into('<H',rec,46,h)

def rebuild(d,rec,tabs,S,new_names,add88,add144=0):
    """Body with records `rec` (old ones possibly edited, new ones appended), k1 names extended by new_names."""
    k1=S[1][0];old=struct.unpack_from('<H',d,20)[0];count=len(rec)
    outtabs=[]
    for kk,c,raw in tabs:
        kind,entries=table_entries(raw)
        if kk==1:
            assert len(entries)==old
            entries=entries+[struct.pack('<I',len(n))+n for n in new_names]
        outtabs.append(build_table(kind,entries))
    nrec=b''.join(bytes(r) for r in rec);xtab=b''.join(outtabs)
    hsize0=struct.unpack_from('<I',d,k1+20)[0]
    k1head=bytearray(d[k1:k1+hsize0])
    struct.pack_into('<III',k1head,4,hsize0+len(nrec)+len(xtab),len(nrec),len(xtab))
    struct.pack_into('<H',k1head,18,count);struct.pack_into('<I',k1head,24,hsize0+len(nrec))
    k1new=bytes(k1head)+nrec+xtab
    out=bytearray(d[:k1])+k1new
    for k,(p,sz) in S.items():   # section order as stored (never sorted)
        if k<=1:continue
        out+=d[p:p+sz]
    struct.pack_into('<I',out,8,len(out))
    struct.pack_into('<H',out,20,count)                                  # decimal +20: u16 node count
    added=collections.Counter(len(r) for r in rec[old:])   # local473: appended records by size (88 Preset, 144 image, 224 text)
    struct.pack_into('<H',out,24,struct.unpack_from('<H',d,24)[0]+added[88])    # decimal +24: 88-byte record count
    struct.pack_into('<H',out,26,struct.unpack_from('<H',d,26)[0]+added[144])   # decimal +26: 144-byte record count
    struct.pack_into('<H',out,28,struct.unpack_from('<H',d,28)[0]+added[224])   # decimal +28: 224-byte (text) record count
    struct.pack_into('<H',out,30,struct.unpack_from('<H',d,30)[0]+added[736])   # decimal +30: 736-byte (frame) record count (local504)
    return bytes(out)

def copy_preset(src,node_id,parent,x,y,w,h):
    b=bytearray(src)
    struct.pack_into('<HH',b,0,node_id,node_id);struct.pack_into('<H',b,50,parent);struct.pack_into('<H',b,54,0)
    set_xywh(b,x,y,w,h);return b

# local473 (user 「원작 창을 1자로 활용하면서 글자를 띄워서 잘 표시하던데」, the reference search window): text-only nodes are copies of the
# original 224-byte text records of 06_07_01_jinji_search_cn, not Presets with a runtime label (ui_label's control draws a gold-edged
# dark plate behind every text: local461~472 「네모칸」). The runtime writes them with ui_node_text (933 2B0), as the original captions.
# Record fields (all original records compared, 2026-12-09): +150 high nibble = horizontal alignment (0 left, 1 centre, 2 right), low
# nibble = vertical (1 middle, 0 top); +120 four corner colours RGBA; +116 0 = the colours above are used. No table references (slots
# 0xFFFF), so a copy works in any layout; header decimal +28 counts them (rebuild counts by record size).
# local474: +116 is the face colour preset (val_fc004 = 4, the others 0 = use the +120 colours below). Texts on light buttons are
# the buttons' own text (local475), so only the dark-window faces are copied.
TEXT_TEMPLATES={'cap':8,'txt':50}   # cap_jikkou_fc014, txt_fc001_0002 in DELEGATE_SOURCE
TPL={}                              # filled by main() from the pristine DELEGATE_SOURCE body
GOLD=(255,231,120);CAPTION=(226,204,132);BODY=(236,228,204);HINT=(176,160,112);INK=(46,40,30);GREY=(140,134,120)
TEXT_SPECS={   # preset name -> (template, alignment, colour[, vertical]); every other preset stays an 88-byte Preset
    b'Preset_zzmod_stat_ge':('txt',1,CAPTION),b'Preset_zzmod_search_cap':('cap',1,CAPTION),b'Preset_zzmod_cond_cap':('cap',1,CAPTION),
    b'Preset_zzmod_rel_cap':('cap',1,CAPTION),b'Preset_zzmod_field_light2':('txt',0,BODY),
    b'Preset_zzmod_field_txt':('txt',0,INK),b'Preset_zzmod_field_hint':('txt',0,GREY),b'Preset_zzmod_field_light':('txt',0,BODY),b'Preset_zzmod_count':('cap',1,CAPTION),b'Preset_zzmod_rel_info':('txt',0,BODY,0),
    b'Preset_zzmod_pick_title':('cap',0,GOLD),b'Preset_zzmod_pick_note':('txt',0,HINT),b'Preset_zzmod_pick_hint':('txt',0,BODY),
    b'Preset_zzmod_dlg_title':('cap',0,GOLD),b'Preset_zzmod_dlg_ex_officer_cap':('cap',1,CAPTION),b'Preset_zzmod_dlg_ex_base_cap':('cap',1,CAPTION),
    b'Preset_zzmod_dlg_hint':('txt',0,HINT),b'Preset_zzmod_dlg_common_cap':('cap',1,CAPTION),b'Preset_zzmod_dlg_star_cap':('cap',1,CAPTION),
    b'Preset_zzmod_dlg_star_hint':('txt',0,HINT),b'Preset_zzmod_dlg_gov_cap':('cap',1,CAPTION),b'Preset_zzmod_dlg_gov_hint':('txt',0,HINT),
}
def text_spec(name):
    if name in TEXT_SPECS:return TEXT_SPECS[name]
    if name.startswith(b'Preset_zzmod_pick_head'):return ('cap',1,CAPTION)
    if name in form_window.SPECS:   # formrules1228: the size stands in the record as a part of 32
        q=form_window.SPECS[name];return ('cap' if q[7]==form_window.GOLD else 'txt',q[8],q[7],1,q[6]/32)
    if name in (b'Preset_zzmod_lrn_title',b'Preset_zzmod_awd_title'):return ('cap',0,GOLD)
    if name==b'Preset_zzmod_lrn_note':return ('txt',0,HINT)
    if name==b'Preset_zzmod_lrn_hint':return ('txt',0,BODY)
    # local506 board: chip words centred on their frames, the names gold, the officer list caption left
    if name in (b'Preset_zzmod_awd_orders',b'Preset_zzmod_awd_icap',b'Preset_zzmod_awd_pcap'):return ('cap',1,CAPTION)
    if name in (b'Preset_zzmod_awd_iname',b'Preset_zzmod_awd_pname'):return ('cap',0,GOLD)
    if name in (b'Preset_zzmod_awd_ieff',b'Preset_zzmod_awd_ihold',b'Preset_zzmod_awd_pchg',b'Preset_zzmod_awd_pslot',b'Preset_zzmod_awd_cost'):return ('txt',1,BODY)
    if name==b'Preset_zzmod_awd_note':return ('txt',1,HINT)
    if name==b'Preset_zzmod_awd_listcap':return ('cap',0,CAPTION)
    if name==b'Preset_zzmod_awd_arrow':return ('cap',1,GOLD)
    if name==b'Preset_zzmod_dom_title':return ('cap',0,GOLD)   # ui1213-11 내정 panel
    if name==b'Preset_zzmod_dom_poltab':return ('cap',1,GOLD)
    if name.startswith((b'Preset_zzmod_dom_chg',b'Preset_zzmod_dom_cost',b'Preset_zzmod_dom_stat')):return ('txt',0,BODY)
    if name==b'Preset_zzmod_dom_order':return ('txt',2,BODY)
    if name==b'Preset_zzmod_dom_info':return ('cap',0,GOLD)
    if name==b'Preset_zzmod_mod_title':return ('cap',0,GOLD)   # compat1210 mod window
    if name==b'Preset_zzmod_mod_state':return ('cap',1,CAPTION)
    if name==b'Preset_zzmod_mod_desc':return ('txt',0,BODY)
    if name==b'Preset_zzmod_mod_hint':return ('txt',0,HINT)
    if name.startswith(b'Preset_zzmod_mod_hvalue'):return ('cap',1,GOLD)   # hire1217-14
    if name.startswith(b'Preset_zzmod_mod_hname'):return ('cap',1,(255,255,255))
    if name in (b'Preset_zzmod_mod_hzero',b'Preset_zzmod_mod_hfull'):return ('txt',1,HINT)
    if name==b'Preset_zzmod_mod_hsum':return ('txt',1,BODY)
    if name.startswith(b'Preset_zzmod_dlg_loy'):return ('cap',1,CAPTION)
    if name.startswith(b'Preset_zzmod_summary'):return ('txt',0,CAPTION)
    if name.startswith(b'Preset_zzmod_rel_line') or name.startswith(b'Preset_zzmod_desc'):return ('txt',0,BODY)
    return None
def make_text(spec,node_id,parent,x,y,w,h):
    kind,align,rgb=spec[:3];vert=spec[3] if len(spec)>3 else 1
    b=copy_preset(TPL[kind],node_id,parent,x,y,w,h)
    assert len(b)==224 and struct.unpack_from('<H',b,56)[0]==2
    b[150]=(align<<4)|vert
    struct.pack_into('<I',b,116,0)
    if len(spec)>4:struct.pack_into('<ff',b,136,spec[4],spec[4])
    for k in range(4):b[120+4*k:124+4*k]=bytes((rgb[0],rgb[1],rgb[2],255))
    return b
def node_record(src,name,node_id,parent,x,y,w,h):   # a text record for text-only names, else a copy of src
    spec=text_spec(name)
    return make_text(spec,node_id,parent,x,y,w,h) if spec else copy_preset(src,node_id,parent,x,y,w,h)

def build_face_row(d):   # local475: the person list row layout with the hover portrait moved right (bytes in place)
    rec,tabs,S=parse_body(d);names=[table_names(raw) for kk,c,raw in tabs if kk==1][0]
    assert d[:8]==b'LCSK4500' and len(rec)==40 and names[0]==b'Root','unexpected cmn_btn_list_set'
    k1=S[1][0];at=k1+struct.unpack_from('<I',d,k1+20)[0];offs=[]
    for r in rec:offs.append(at);at+=len(r)
    out=bytearray(d)
    for i,name,x in FACE_ROW_NODES:
        assert names[i]==name and struct.unpack_from('<f',d,offs[i]+8)[0]==x and bytes(d[offs[i]:offs[i]+len(rec[i])])==bytes(rec[i]),(i,name)
        struct.pack_into('<f',out,offs[i]+8,x+FACE_DX)
    assert sum(1 for i in range(len(d)) if d[i]!=out[i])<=8 and len(out)==len(d)
    lay,nodes=parse_layout(bytes(out),0)
    assert lay['node_count']==40 and lay['parent_tree_status']=='all_indices_and_child_counts_consistent'
    return bytes(out)

def build_list_anchor(d):
    assert d[:8]==b'LCSK7500' and struct.unpack_from('<H',d,20)[0]==LIST_NODES,'unexpected 00_03_00_list_re'
    rec,tabs,S=parse_body(d);assert len(rec)==LIST_NODES and len(rec[COPY_SOURCE])==88
    names=[table_names(raw) for kk,c,raw in tabs if kk==1][0]
    assert names[0]==b'Root' and names[COPY_SOURCE]==b'cmn_btn_tab_l'
    rec=[bytearray(r) for r in rec]
    rec.append(copy_preset(rec[COPY_SOURCE],LIST_NODES,0,ANCHOR['x'],ANCHOR['y'],ANCHOR['w'],ANCHOR['h']))
    struct.pack_into('<H',rec[0],54,struct.unpack_from('<H',rec[0],54)[0]+1)
    return rebuild(d,rec,tabs,S,[ANCHOR['name']],1)

# hire1217-14: the gold thumb's part 55 is opaque only in its middle columns, so its edge blurs by a quarter of the drawn width: fine for an
# 8 px bar, not for a part 600 wide. In the mod body the part of the original scroll arrow (record 35, off screen there, its only user)
# shows those opaque columns alone, so a node is drawn over its whole width with straight edges.
SOLID_PART,SOLID_PLACE,SOLID_U=50,52,(7/16,9/16)
def solid_part(rec,tabs):
    T={kk:table_entries(raw) for kk,c,raw in tabs};p4,p5=T[4][1],T[5][1]
    assert p4[THUMB_PART][:4]==p4[SOLID_PART][:4]==bytes.fromhex('1c000000') and len(p4[SOLID_PART])==len(p4[THUMB_PART])==32
    q,tex=SOLID_PLACE,struct.unpack_from('<H',p4[THUMB_PART],8)[0]
    assert struct.unpack_from('<H',p4[SOLID_PART],6)[0]==q and sum(1 for e in p4 if struct.unpack_from('<H',e,6)[0]==q)==1,'the solid part has its own place entry'
    assert [i for i,r in enumerate(rec) if len(r)==144 and i<LIST_NODES and struct.unpack_from('<H',r,112)[0]==SOLID_PART]==[35]
    v0,v1=struct.unpack_from('<f',p5[struct.unpack_from('<H',p4[THUMB_PART],6)[0]],8)[0],struct.unpack_from('<f',p5[struct.unpack_from('<H',p4[THUMB_PART],6)[0]],24)[0]
    e4=bytearray(p4[SOLID_PART]);struct.pack_into('<H',e4,8,tex)
    e5=p5[q][:4]+struct.pack('<8f',SOLID_U[0],v0,SOLID_U[1],v0,SOLID_U[0],v1,SOLID_U[1],v1);assert len(e5)==len(p5[q])
    n4=list(p4);n4[SOLID_PART]=bytes(e4);n5=list(p5);n5[q]=e5
    return [(kk,c,build_table(T[4][0],n4) if kk==4 else build_table(T[5][0],n5) if kk==5 else raw) for kk,c,raw in tabs]

# title1217-10 (user photo: the chosen item's picture filled the whole trade column): 932DD0 loads a picture into the TEXTURE of the node's part
# (material +0x18), so every picture node of one pane needs a texture of its own, not only a part of its own. The column's picture (record 13,
# part 28) moves from dummy_pad (7, the item picture's) to dummy_base_pad (5), whose own nodes 9 and 12 are off screen in the copy.
PIC_TEXTURE,BACK_PART=5,28
def own_texture(tabs):
    T={kk:table_entries(raw) for kk,c,raw in tabs};n4=list(T[4][1]);e=bytearray(n4[BACK_PART])
    assert len(e)==32 and struct.unpack_from('<H',e,8)[0]==7;struct.pack_into('<H',e,8,PIC_TEXTURE);n4[BACK_PART]=bytes(e)
    return [(kk,c,build_table(T[4][0],n4) if kk==4 else raw) for kk,c,raw in tabs]

def hire_parts(tabs):   # the pieces of the 개성 수 bar: parts of dummy_base_pad, each with a place entry of its own
    T={kk:table_entries(raw) for kk,c,raw in tabs};p4=T[4][1];n5=list(T[5][1])
    for name,part in HIRE_PARTS.items():
        assert len(p4[part])==32 and p4[part][:6]==bytes.fromhex('1c000000ffff') and struct.unpack_from('<HH',p4[part],6)==(part,PIC_TEXTURE),('painted part',part)
        u0,v0,u1,v1=hire_uv(name);n5[part]=n5[part][:4]+struct.pack('<8f',u0,v0,u1,v0,u0,v1,u1,v1)
    return [(kk,c,build_table(T[5][0],n5) if kk==5 else raw) for kk,c,raw in tabs]

def build_panel(d,w=PANEL_W,h=PANEL_H,presets=PANEL_PRESETS,root_h=None):
    assert d[:8]==b'LCSK7500' and struct.unpack_from('<H',d,20)[0]==LIST_NODES
    rec,tabs,S=parse_body(d);rec=[bytearray(r) for r in rec]
    names=[table_names(raw) for kk,c,raw in tabs if kk==1][0]
    assert names[1]==b'Null_window' and names[2]==b'Blur' and names[3]==b'000_cmn_base_dialog_00'
    set_xywh(rec[0],w=w,h=root_h)
    set_xywh(rec[1],w=w,h=h)
    set_xywh(rec[2],w=w-16,h=h-16)
    set_xywh(rec[3],w=w,h=h)
    for i in HIDE_ROOT_KIDS:
        assert struct.unpack_from('<H',rec[i],50)[0]==0;set_xywh(rec[i],x=-6000)
    kids=collections.Counter(p[5] for p in presets if len(p)>5)   # local474: a sixth field = index of the parent preset (else node 1)
    for n,p in enumerate(presets):
        name,x,y,pw,ph=p[:5];parent=LIST_NODES+p[5] if len(p)>5 else 1
        img=image_spec(name)
        if img:   # local504: a same-body image record, pivot top-left
            src_i,size=img;assert len(rec[src_i])==size
            rec.append(copy_preset(rec[src_i],LIST_NODES+n,parent,x,y,pw,ph));rec[-1][48]=0
            struct.pack_into('<ff',rec[-1],36,1.0,1.0)   # local510: scale 1 (dummy_pad is stored at 0.75), the size is w x h
            if name.startswith(b'Preset_zzmod_awd_thumb_') or name.startswith(b'Preset_zzmod_awd_div_'):   # ui1210-28/30: solid middle of 000_cmn_scr_base (part 55), tinted gold
                struct.pack_into('<H',rec[-1],112,THUMB_PART)
                for k in range(4):rec[-1][64+4*k:68+4*k]=bytes(THUMB_RGBA if b'thumb' in name else DIV_RGBA)
            if hire_piece(name):struct.pack_into('<H',rec[-1],112,HIRE_PARTS[hire_piece(name)])   # title1217-11
            if name.startswith(b'Preset_zzmod_mod_hthumb'):   # hire1217-14: solid over its whole width
                struct.pack_into('<H',rec[-1],112,SOLID_PART)
                for k in range(4):rec[-1][64+4*k:68+4*k]=bytes(THUMB_RGBA)
        else:rec.append(node_record(rec[COPY_SOURCE],name,LIST_NODES+n,parent,x,y,pw,ph))
        if kids[n]:struct.pack_into('<H',rec[-1],54,kids[n])
    struct.pack_into('<H',rec[1],54,struct.unpack_from('<H',rec[1],54)[0]+sum(1 for p in presets if len(p)<=5))
    if presets is MOD_PRESETS:tabs=hire_parts(solid_part(rec,tabs))
    if presets is BOARD_PRESETS:tabs=own_texture(tabs)
    return rebuild(d,rec,tabs,S,[p[0] for p in presets],len(presets))

def build_officer_panel(d):   # local475: the officer filter panel on the delegate body (caption plate available there)
    assert d[:8]==b'LCSK9500' and struct.unpack_from('<H',d,20)[0]==DELEGATE_NODES,'unexpected 06_07_01_jinji_search_cn'
    rec,tabs,S=parse_body(d);rec=[bytearray(r) for r in rec]
    names=[table_names(raw) for kk,c,raw in tabs if kk==1][0]
    assert names[:6]==[b'Root',b'window',b'000_cmn_mask_dialog_00',b'Blur',b'Blur_0000',b'000_cmn_base_dialog_00']
    assert [struct.unpack_from('<H',rec[i],50)[0] for i in PANEL_HIDE]==[0]*6 and struct.unpack_from('<H',rec[0],54)[0]==7
    # as the list_re panel: Root at the anchor's origin with the anchor's size, the window 47 below it
    set_xywh(rec[0],x=0,y=0,w=PANEL_W,h=ANCHOR['h'])
    set_xywh(rec[1],x=0,y=-47,w=PANEL_W,h=PANEL_H)
    for i in (2,3,4,5):
        assert struct.unpack_from('<ff',rec[i],8)==(0.0,0.0);set_xywh(rec[i],w=PANEL_W,h=PANEL_H)
    for i in PANEL_HIDE:set_xywh(rec[i],x=-6000)
    assert len(rec[DELEGATE_PLATE_SOURCE])==144 and len(rec[DELEGATE_SOURCE_PRESET])==88
    at=DELEGATE_NODES
    for name,x,y,pw,ph in PANEL_PRESETS:rec.append(node_record(rec[DELEGATE_SOURCE_PRESET],name,at,1,x,y,pw,ph));at+=1
    for name,x,y,pw,ph in PANEL_PLATES:rec.append(copy_preset(rec[DELEGATE_PLATE_SOURCE],at,1,x,y,pw,ph));at+=1
    for name,x,y,pw,ph in PANEL_LATE+PANEL_RECENT:rec.append(node_record(rec[DELEGATE_SOURCE_PRESET],name,at,1,x,y,pw,ph));at+=1
    struct.pack_into('<H',rec[1],54,struct.unpack_from('<H',rec[1],54)[0]+len(PANEL_ALL))
    return rebuild(d,rec,tabs,S,[p[0] for p in PANEL_ALL],len(PANEL_PRESETS)+len(PANEL_LATE)+len(PANEL_RECENT),len(PANEL_PLATES))

def build_delegate(d):
    assert d[:8]==b'LCSK9500' and struct.unpack_from('<H',d,20)[0]==DELEGATE_NODES,'unexpected 06_07_01_jinji_search_cn'
    rec,tabs,S=parse_body(d);rec=[bytearray(r) for r in rec]
    names=[table_names(raw) for kk,c,raw in tabs if kk==1][0]
    assert names[:6]==[b'Root',b'window',b'000_cmn_mask_dialog_00',b'Blur',b'Blur_0000',b'000_cmn_base_dialog_00']
    assert [names[i] for i in DELEGATE_ROWS]==[b'Null_jikkou_busyo',b'Null_kikan',b'Null_juyou']
    assert [names[i] for i in DELEGATE_HIDE]==[b'000_cmn_line_info',b'Null_meirei',b'Null_haken']
    assert len(rec[DELEGATE_SOURCE_PRESET])==88   # copy_preset clears the child count
    x0,y0=struct.unpack_from('<ff',rec[0],8);w0,h0=struct.unpack_from('<HH',rec[0],44)
    assert (x0,y0,w0,h0)==(-508.0,141.0,1044,282)
    # Root keeps its original relation to the window (x = -w/2+14, top 141 for 398, height 398-116): same centre, new size.
    set_xywh(rec[0],x=-DELEGATE_W//2+14,y=y0+(DELEGATE_H-398)//2,w=DELEGATE_W,h=DELEGATE_H-116)
    for i in (1,2,3,4,5):
        assert struct.unpack_from('<HH',rec[i],44)==(1044,398);set_xywh(rec[i],w=DELEGATE_W,h=DELEGATE_H)
    for row,radios,(rx,ry,rw) in zip(DELEGATE_ROWS,DELEGATE_RADIOS,DELEGATE_ROW_XYW):
        assert struct.unpack_from('<H',rec[row],50)[0]==0 and struct.unpack_from('<H',rec[row],44)[0]==970
        set_xywh(rec[row],x=rx,y=ry,w=rw)
        step=radio_step(rw,len(radios));w_orig=struct.unpack_from('<H',rec[radios[0]],44)[0]
        for k,r in enumerate(radios):
            img,label=r+1,r+2
            assert [struct.unpack_from('<H',rec[j],50)[0] for j in (r,img,label)]==[row,r,r] and len(rec[img])==736 and len(rec[label])==224
            assert struct.unpack_from('<f',rec[r],8)[0]==k*(w_orig-12)
            set_xywh(rec[r],x=k*step,w=step+12);set_xywh(rec[img],w=step+12);set_xywh(rec[label],w=step+12-24)
    for i in DELEGATE_HIDE:
        assert struct.unpack_from('<H',rec[i],50)[0]==0;set_xywh(rec[i],x=-6000)
    assert len(rec[DELEGATE_PLATE_SOURCE])==144 and names[DELEGATE_PLATE_SOURCE]==b'000_cmn_base_txt_jikkou'
    for n,(name,x,y,pw,ph) in enumerate(DELEGATE_PRESETS):
        rec.append(node_record(rec[DELEGATE_SOURCE_PRESET],name,DELEGATE_NODES+n,1,x,y,pw,ph))
    for n,(name,x,y,pw,ph) in enumerate(DELEGATE_PLATES):   # after the presets: node ids DELEGATE_NODES+len(PRESETS)+n
        rec.append(copy_preset(rec[DELEGATE_PLATE_SOURCE],DELEGATE_NODES+len(DELEGATE_PRESETS)+n,1,x,y,pw,ph))
    for n,(name,x,y,pw,ph) in enumerate(DELEGATE_LATE):
        rec.append(node_record(rec[DELEGATE_SOURCE_PRESET],name,DELEGATE_NODES+len(DELEGATE_PRESETS)+len(DELEGATE_PLATES)+n,1,x,y,pw,ph))
    assert len(rec[DELEGATE_LINE_SOURCE])==144 and names[DELEGATE_LINE_SOURCE]==b'000_cmn_line_info'
    for n,(name,x,y,pw,ph) in enumerate(DELEGATE_LINES):
        rec.append(copy_preset(rec[DELEGATE_LINE_SOURCE],DELEGATE_NODES+len(DELEGATE_ALL)-len(DELEGATE_LINES)+n,1,x,y,pw,ph))
    struct.pack_into('<H',rec[1],54,struct.unpack_from('<H',rec[1],54)[0]+len(DELEGATE_ALL))
    return rebuild(d,rec,tabs,S,[p[0] for p in DELEGATE_ALL],len(DELEGATE_PRESETS)+len(DELEGATE_LATE),len(DELEGATE_PLATES)+len(DELEGATE_LINES))

def check_body(new,old,added,expect_names,added144=0,added736=0,changed=None):   # changed = {table: entries that may differ}
    nrec,ntabs,nS=parse_body(new);orec,otabs,oS=parse_body(old)
    count=len(orec)+added+added144+added736
    assert list(nS)==list(oS) and len(nrec)==count and struct.unpack_from('<H',new,20)[0]==count
    for k,(p,sz) in oS.items():
        if k<=1:continue
        q=nS[k][0];assert new[q:q+sz]==old[p:p+sz],('section',k)
    for (kn,cn,tn),(ko,co,to) in zip(ntabs,otabs):
        assert kn==ko
        if kn==1:assert table_names(tn)==table_names(to)+expect_names
        elif changed and kn in changed:   # title1217-10/11: same entries and lengths but for the named ones
            a,b=table_entries(tn)[1],table_entries(to)[1];diff=[i for i in range(len(b)) if a[i]!=b[i]]
            assert len(a)==len(b) and len(tn)==len(to) and diff==sorted(changed[kn]),('changed parts',kn,diff)
        else:assert tn==to,('nested table changed',kn)
    # Header decimal +24/+26/+28/+30: 88/144/224/736 record counts. The original 144 count can differ (Blur), so compare deltas.
    o4=struct.unpack_from('<4H',old,24);n4=struct.unpack_from('<4H',new,24)
    cn=collections.Counter(len(r) for r in nrec);co=collections.Counter(len(r) for r in orec)
    texts=cn[224]-co[224]   # local473: some of `added` are text records
    assert n4==(o4[0]+added-texts,o4[1]+added144,o4[2]+texts,o4[3]+added736) and cn[88]==co[88]+added-texts
    assert collections.Counter(len(r) for r in nrec)[144]==collections.Counter(len(r) for r in orec)[144]+added144
    assert cn[736]==co[736]+added736,'736 count'
    expect=bytearray(old[:76]);struct.pack_into('<I',expect,8,len(new));struct.pack_into('<H',expect,20,count);struct.pack_into('<H',expect,24,n4[0])
    struct.pack_into('<H',expect,26,n4[1]);struct.pack_into('<H',expect,28,n4[2]);struct.pack_into('<H',expect,30,n4[3])
    assert n4[2]-o4[2]==collections.Counter(len(r) for r in nrec)[224]-collections.Counter(len(r) for r in orec)[224],'224 count'
    assert new[:76]==bytes(expect),'header'
    lay,nodes=parse_layout(new,0)
    assert lay['node_count']==count and lay['parent_tree_status']=='all_indices_and_child_counts_consistent'
    return nodes

def check_panel_pins():
    """local464 regression pin: panel width, standard button sizes, and the runtime's button table (all style 3, kind 0) and kPanelW."""
    assert PANEL_W==360 and ANCHOR['w']==PANEL_W,'officer_filter panel width must stay 360 (MOD_DEV_LESSONS local464)'
    byname={p[0]:p for p in PANEL_ALL}
    for n in PANEL_BUTTONS:
        _,x,y,w,h=byname[n]
        assert h==STD_BUTTON_H and w>=STD_BUTTON_MIN_W,('standard button too small',n,w,h)
    for name,x,y,w,h in PANEL_ALL:
        assert 0<=x and x+w<=PANEL_W and y<=0 and -y+h<=PANEL_H,('outside the panel',name)
    src=(P/'src/native_officer_filter.inl').read_text(encoding='utf-8')
    m=re.search(r'kPanelW=(\d+)',src);assert m and int(m.group(1))==PANEL_W,'kPanelW differs from PANEL_W'
    m=re.search(r'static const int buttons\[\]\[3\]=\{(.*?)\};',src,re.S);assert m,'buttons table not found'
    rows=re.findall(r'\{([^{}]+)\}',m.group(1))
    assert len(rows)==len(PANEL_BUTTONS),('buttons table size',len(rows))   # local475: every panel button is bound (no × node)
    for r in rows:
        node,style,kind=[t.strip() for t in r.split(',')]
        assert (style,kind)==('3','0'),('officer_filter button must be standard style 3 kind 0',node,style,kind)
    # local474 (user 「무장검색기에 입력 넣었는데 뭐 아무것도 안보여」): the word and the number are the field buttons' own text. A text
    # record placed over a button control is drawn under it (local473 nodes 58/59: nothing visible); button text is what the 위임 menu
    # and the 포상 fields show. local466's left label is gone with ui_label (its dark plate, local473).
    assert all(p[0] not in (b'Preset_zzmod_field_txt',b'Preset_zzmod_value_txt') for p in PANEL_PRESETS),'no text nodes over buttons (local474); field texts lie on the field plate'
    # local468: the labels over the field buttons are not bound (local467 lost every field click); the drawn inline fields show
    # the text (officer_inline) and take their own presses; no 「× 지우기」 button (the drawn field has its ×)
    # local471: the word and the number are the original labels 58/59 (no drawn fields; they close with the list), presses by node rect
    assert 'put(state.button[NStatValue],' in src and 'field_rects::hit(hwnd,lp)' in src ,'field = text records, presses by rect (local477)'
    # ui1214-1..4 (user 「검색어1, 검색어2, 검색어3, .. 이렇게 연결하면 or처럼」「연계기준창 지워버리고 그자리에 최근 검색어를 4개까지」
    # 「연계누르면 … 연계탭 … 내면누르면 내면탭 의형제누르면 관계탭」, 2026-12-14 「진행」): pins of the confirmed behaviour
    assert re.search(r"c==L','\s*\|\|\s*c==0xFF0C",src),'search word cut at 「,」 and 「，」 (OR terms)'
    assert 'kRecent=4' in src and 'NRecent0=112' in src and 'kPanelNodes=116' in src,'four recent-word buttons, panel nodes 112..115'
    assert len(PANEL_RECENT)==4 and all(n[0] in PANEL_BUTTONS for n in PANEL_RECENT),'recent buttons are bound standard buttons'
    assert 'show_node(NRelBox,false)' in src,'the relation base box stays hidden (replaced by recent words)'
    assert 'GA(GA_523920)' in src and 'GA_85FC00' not in src and 'GA(GA_2DE5B0)' in src and 'GA(GA_2DE3F0)' in src and 'GA_2F4360' not in src and 'kMsgLink=0x235,kMsgPersonal=0x451,kMsgInner=0x7E8' in src,\
        'a press goes to 연계 / 개인 / 내면 by the original tab select (2DE5B0 / 2DE3F0 as 2F3C60 / 2F3C40), never the column sort 2F4360'
    assert 'want_tab=r==RLink?extra_tabs::kMsgLink:extra_tabs::kMsgPersonal' in src and 'want_tab=extra_tabs::kMsgInner' in src,'연계 -> 연계 tab, 의형제/부모/혐오 -> 개인, 내면 -> 내면'
    assert 'kTabsCall=GA(GA_2C2CA2)' in src,'extra tabs are added before 2C2BA0 builds the tab bar (ui1214-7: 2C3214 was after it, no buttons)'
    assert 'GA(GA_2F0A80))(dialog,&keep)' in src,'selection restored by the base 2F0A80, never the sortie 7E8F30 (ui1214-6 repeated unit slots)'
    assert 'extra_tabs::greyed' in src and 'pointer(config,0x38)' not in src,'greyed rows copied during 2C2BA0, never read later (ui1214-5 crash)'
    assert 'GA(GA_2D8BF0)' in src and 'go_back(dialog)' in src,'연계 headers rebuilt, relation off goes back (ui1214-8)'
    assert 'layout_client::ui_forget(nullptr)' in src,'v18.3.3: the last open pane is forgotten in the Layout ledger before a new one (ledger full -> 도시 내정 창 failed)'
    # local480 (user 「원작 ui에 검색창만 코드로」): the white field is code-drawn (drawn_field), the 931AB0 image call made every copied
    # plate look like the field (local479 photo); the field follows its window, not a frame timeout
    assert 'GA_931AB0' not in src and 'drawn_field::publish(drawn_field::SOfficerList' in src,'drawn field, no image call (local480)'
    # local495: the user-tuned portrait place (local489) is locked; local494's move right of the dialog was rejected (ui1209-109)
    assert 'enum : int {kFaceX=94,kFaceBelow=154,kFaceAbove=-47,kFaceListBottom=645,kFaceH=147};' in src and 'const int ty=game_y+kFaceBelow+kFaceH>kFaceListBottom?game_y+kFaceAbove:game_y+kFaceBelow;' in src and 'ui_move(state.face,kFaceX,ty)' in src,'portrait place tuned by the user local484~489 (locked after local494 moved it: 「내가 토큰을 얼마나 써써 조정했는데」)'
    # local493: the local492 face renewal is gone (it did not change the draw order); GA_305E60 removed with it
    # local496 (user: 「전법2부터 보이더라」): the face is taken out of and put back into the UI manager (vt+0x40, vt+0x38) at the first hover after every page change
    assert 'GA_305E60' not in src and 'face_trial' not in src and 'if(visible)face_raise(dialog);' in src and src.index('if(visible)face_raise(dialog);')<src.index('    if(visible)move_face(dialog);') and 'pointer(pointer(face,0),0x40))(face);' in src and src.index('pointer(pointer(face,0),0x40))(face);')<src.index('pointer(pointer(face,0),0x38))(face);') and 'if(page!=raise_page){raise_page=page;raise_pending=true;return;}' in src,'face back on top after a tab change (local496)'
    assert 'renew_face' not in src and 'officer_filter_face_tree' in src and 'officer_filter_face_node90' in src,'no face renewal; face scene-node diagnostics (local493/494)'
    # local491 (user ui1209-98): one officer_filter_face_z line per (face, page) pair, diagnostic build only
    assert 'log_event("officer_filter_face_z"' in src and src.index('static void face_diag')>src.rindex('#ifndef NO_RUNTIME_LOG',0,src.index('static void face_diag')),'face layer diagnostics (local491)'
    # local490 (user 「렉 조사해」): the hover face is read at list +0x140 only (the pointer scan cost a 200 ms frame at the first open)
    assert 'kFaceSlot=0x140' in src and 'off<0x600' not in src,'face: one slot, no pointer scan (local490)'
    # local488 (user 「시간차 코드 지우고」): no timer in the drawn field; it follows the original shown test 871600 ((flags & 3) == 3 up the parents)
    df_=(P/'src/drawn_field.h').read_text(encoding='utf-8')
    # local492 verified by the user (2026-12-09 「출진기억은 잘 되는거같네」): bare 「출진 기억」 label, switch on by default (flags bit1 = off)
    tpg_=(P/'src/native_tactic_priority_grid.inl').read_text(encoding='utf-8');tms_=(P/'src/tactic_memory_store.h').read_text(encoding='utf-8')
    assert 'set_node_text(tog.pane,0,L"출진 기억");' in tpg_ and '출진 기억 켬' not in tpg_ and 'return (r.flags&kFlagOff)==0;' in tms_,'출진 기억 label/default (local492, user verified)'
    # local490 (user ui1209-94): the field follows the dialog's close bit 0x20 that 8637F0 (vt+0x198 of every officer list) clears first
    assert 'kOwnerOpen=0x20' in df_ and 'closed_owner=f.owner' in df_ and 'state.field_focus,state.pane,state.dialog);' in src,'field: owner close bit (local490)'
    assert 'x+1546+kPanelW+8>1920)make_room(dialog)' in src,'dialog pushed left every visible frame (local490)'
    assert 'alive_ms' not in df_ and '(dword(node,0x40)&3)!=3' in df_ and '(dword(w,0x40)&3)!=3' in df_,'drawn field: original shown test, no timer (local488)'
    assert 'pc-f.mark>kFramesLate' in df_ and 'GetTickCount64()-f.at>' not in df_,'drawn field: list frames counted in presents, no clock (local489)'
    # local498 (user 2026-12-09 사진: 습득 단추가 타일 자리, 닫기 옆 빈 단추): descriptor windows count the type-8 frame as node 0
    # local501: both windows are list_re copies (node numbers from 37 in LEARN_PRESETS / BOARD_PRESETS order); the runtime checks the count
    aw_=(P/'src/native_awards.inl').read_text(encoding='utf-8')
    ln=[p[0] for p in LEARN_PRESETS];bn=[p[0] for p in BOARD_PRESETS]
    assert 'kLearnTitle=37,kLearnNote=38,kLearnTile0=39,' in tpg_ and 'kLearnHint=%d,kLearnGo=%d,kLearnClose=%d,kLearnNodes=%d'%(37+ln.index(b'Preset_zzmod_lrn_hint'),37+ln.index(b'Preset_zzmod_lrn_ok'),37+ln.index(b'Preset_zzmod_lrn_back'),37+len(ln)) in tpg_,'learn window node numbers'
    assert 'kLearnName[]="%s"'%LEARN_NAME in tpg_ and 'ui_window(main' not in tpg_[tpg_.index('bool build_learn'):tpg_.index('void open_learn')],'learn window = layout copy (local501)'
    assert 'kName[]="%s"'%BOARD_NAME in aw_ and 'ui_window(' not in aw_,'board = layout copy (local501)'
    # local504 board (mockup v1, user 「시안대로 진행」): node numbers, one radio per row with ui_cells texts, header tabs sort, the wheel
    # scrolls (no 이전/다음/정렬 바꾸기/반대로 buttons: user 「너무 짜침」), pictures through ui_node_image, 수여 keeps the window open
    # local506 (ui1210-11/13, mockup v2 「제안대로 진행」): node numbers from BOARD_ENUM, three framed columns, keyword chips, no bottom strip
    assert board_enum_text() in aw_,('board node numbers',board_enum_text())
    assert 'kRows=%d,kCats=%d,kThumbs=%d,kHeadI=%d,kHeadP=%d,'%(BOARD_ROWS,BOARD_CATS,BOARD_THUMBS,len(BOARD_ITEM_HEADS),len(BOARD_PERSON_HEADS)) in aw_,'board counts'
    board_src=aw_[aw_.index('namespace award_board {'):aw_.index('}   // namespace award_board')]
    assert 'ui_cells(b.row_i[r],kCellI,kCellsI)' in board_src and 'ui_cells(b.row_p[r],kCellP,kCellsP)' in board_src and 'make(nRowI0+r,cRowI0+r,0x13,1)' in board_src,'one radio per row with its texts'
    assert 'L"◀ 이전"' not in board_src and 'L"정렬 바꾸기"' not in board_src and 'L"반대로"' not in board_src and 'nIPrev' not in board_src and 'WM_MOUSEWHEEL' in board_src,'no page/sort buttons, wheel scroll'
    assert 'ui_node_image(b.pane,node,kind,art)' in board_src and 'b.sort_p=6' not in board_src,'pictures; ui1210-23: picking an item keeps the officer sort'
    # ui1210-12 (user 「지력은 여러번 누르면 명품창을 꺼버림」): 수여 / 닫기 had click codes 102 / 103 = the 무력 / 지력 tabs; their codes stay outside every range
    m=re.search(r'cCat0=(\d+),cHeadI0=(\d+),cHeadP0=(\d+),cRowI0=(\d+),cRowP0=(\d+),cGo=(\d+),cClose=(\d+)',board_src)
    cat0,hi0,hp0,ri0,rp0,go,cl=map(int,m.groups())
    taken=set(range(cat0,cat0+BOARD_CATS))|set(range(hi0,hi0+len(BOARD_ITEM_HEADS)))|set(range(hp0,hp0+len(BOARD_PERSON_HEADS)))|set(range(ri0,ri0+BOARD_ROWS))|set(range(rp0,rp0+BOARD_ROWS))
    assert go not in taken and cl not in taken and go!=cl and 'make(nGo,cGo,3,0)' in board_src and 'make(nClose,cClose,3,0)' in board_src and 'code==nGo' not in board_src,'수여 / 닫기 codes'
    # title1217-5/6 (user 2026-12-17): the picture under the trade column, empty rows hidden (they were black bars)
    assert 'kBackArt=%d'%BACK_ART in board_src and 'ui_node_image(b.pane,nBack,0x11,kBackArt)' in board_src,'trade column picture'
    assert 'ui_show(b.row_i[r],row?1:0)' in board_src and 'ui_show(b.row_p[r],row?1:0)' in board_src,'empty rows hidden'
    assert 'DIV_REL=(%d-60)/676'%DIV_Y in (P/'tools/make_award_back.py').read_text(encoding='utf-8'),'the ornament lies on the divider'
    assert bn.index(b'Preset_zzmod_awd_back')==3 and not [1 for n in bn if image_spec(n)==(13,144) and n!=b'Preset_zzmod_awd_back'],'picture under the column, its own part'
    # ui1210-11 (user 「무장이나 명품 선택하면 글자색이 이상해져서」): the chosen row keeps the row colour (original 6C5390: 4/3/5 from row flags only)
    assert 'kOnChosen' not in board_src,'chosen rows keep the row colour'
    # ui1210-13: item picture number as the original item pane 79F720 (+0x51, +0xC9 with +0x4F bit 0x10); local505 read +0x53 = 0 for every item
    assert 'what[0x51]' in board_src and '0xC9' in board_src and 'what[0x53]' not in board_src,'item picture number'
    # ui1210-13 (user 「명품만 선택하면 … 해제가 떠서 착용하는 무장한테서 해제되고 (명품이 세력창고나 군주에 있으면 해제할수없음)」): the original
    # recall (ruler + item -> award_transfer -> warehouse), refused for warehouse and ruler items
    assert 'Obj pair[]={ruler,item};' in board_src and 'ruler==holder' in board_src and 'award_stored(item)' in board_src,'해제 = original recall'
    assert not any(p[0].startswith(b'Preset_zzmod_awd_line') or p[0]==b'Preset_zzmod_awd_pic_giver' for p in BOARD_PRESETS),'no bottom strip (ui1210-13)'
    # compat1210 mod window (title row 「모드」): a list_re copy with the board's parts (UI_ADD_GUIDE 7.6a), node numbers from MOD_ENUM
    mw_=(P/'src/native_mod_window.inl').read_text(encoding='utf-8')
    assert mod_enum_text() in mw_,('mod window node numbers',mod_enum_text())
    dw_=(P/'src/native_domestic_shortcut.inl').read_text(encoding='utf-8')
    assert dom_enum_text() in dw_,('내정 panel node numbers',dom_enum_text())   # ui1213-11
    assert 'kTraitX=%d,'%DOM_TRAIT_X in dw_ and 'kRowY=%d,kRowStep=%d,kChipDY=%d'%(DOM_OFF_Y,DOM_OFF_STEP,DOM_TRAIT_DY) in dw_ and 'kPanelW=%d,kPanelH=%d'%(DOM_W,DOM_H) in dw_,'trait chip beside the portrait, panel size (ui1213-49/51, title1217-3)'
    # s65 (refactor1214-38): the layout names moved to the header layout_wait reads them ahead from
    br_=(P/'src/pick_window.h').read_text(encoding='utf-8')
    assert 'kPanelLayout[]="%s",kChipLayout[]="%s",kListLayout[]="00_03_00_list_re"'%(DOM_NAME,MRK_NAME) in br_ and \
        'kPanelName=pick_window::kPanelLayout;' in dw_ and 'kChipName=pick_window::kChipLayout;' in dw_,'본성 panel layout names'
    # local587 verified by the user (2026-12-13 「잘되네」, ui1213-12/14), restored by ui1213-40 (「결정버튼 두번눌러서 월드맵으로복귀하는건
    # 유지하기로 했어」): area 지역내정 = no camera move, the 지역담당 picker first, after 결정 the original flow; nothing hidden.
    assert 'return fake_camera;' in dw_ and 'GA_76B9C0' not in dw_ and 'area_enter' not in dw_ and 'area_pick' not in dw_,'area path: the camera skip alone stays (march1227-1: the button and its picker retired)'
    # ui1213-55: the area screen hidden only while its picker is up, shown again by any of five signals (ui1213-30: never stay blank)
    assert 'ui_show(layout,0)' not in dw_ and 'ui_move(layout' not in dw_ and 'hold_' not in dw_ ,'area: original screen at once with its own picker in the same frame, nothing hidden or moved (ui1213-59)'
    assert 'GA_14501E0' not in dw_ and 'GA_14416A8' not in dw_ and 'GA(GA_743290)' not in dw_,'area path: original flow after 결정 (ui1213-14, local587)'
    assert 'kName[]="%s"'%MOD_NAME in mw_ and 'ui_window(' not in mw_ and 'ui_label(' not in mw_,'mod window = layout copy, text records only'
    assert 'kRows=%d,kTabs=%d,kThumbs=%d'%(MOD_ROWS,MOD_TABS,MOD_THUMBS) in mw_,'mod window counts'
    assert 'for(int k=nBar;k<nNodes;++k)layout_client::ui_node_visible(p,k,0);' in mw_,'hire1217-14: the bar page is hidden in the mod window'
    hw_=(P/'src/native_hire_window.inl').read_text(encoding='utf-8')
    hn=[p[0][len(b'Preset_zzmod_mod_'):].decode() for p in MOD_PRESETS];hi=lambda k:37+hn.index(k)
    assert ','.join('%s=%d'%(e,hi(k.decode())) for k,e in HIRE_ENUM)+',nNodes=%d'%(37+len(hn)) in re.sub(r'\s*\n\s*','',hw_),'hire1217-14, title1217-11: bar nodes'
    assert 'kTrackX=%d,kTrackY=%d,kTrackH=%d,kGoldH=%d'%(MOD_ROW_X+MOD_ROW_W+4,MOD_ROW_Y0,MOD_TRACK_H,MOD_THUMB_H) in hw_,'hire1217-20: scroll track'
    assert 'kBarX=%d,kBarW=%d,kBarY=%d,kBarH=%d,kEdgeY=%d,kTagW=%d,kTagH=%d,kNeedleW=%d,kShineW=%d,kBarArt=%d'%(HIRE_BAR_X,HIRE_BAR_W,HIRE_BAR_Y,HIRE_BAR_H,HIRE_EDGE_Y,HIRE_TAG_W,HIRE_TAG_H,HIRE_NEEDLE_W,HIRE_ART['shine'][2],HIRE_ITEM) in hw_,'hire1217-14: bar place'
    assert 'WM_MOUSEWHEEL' in mw_ and 'ui_cells(w.row[r],kCell,kCells)' in mw_ and 'make(nRow0+r,cRow0+r,0x13,1)' in mw_,'one radio per row, wheel scroll'
    assert 'ui_hover_reset(' in mw_ and 'ui_activate(p)' in mw_,'hover reset every frame, window registered (vt+0x38)'
    m=re.search(r'cTab0=(\d+),cRow0=(\d+),cSave=(\d+),cClose=(\d+)',mw_);t0,r0,sv,cl=map(int,m.groups())
    taken=set(range(t0,t0+MOD_TABS))|set(range(r0,r0+MOD_ROWS))
    assert sv not in taken and cl not in taken and sv!=cl and 'make(nSave,cSave,3,0)' in mw_ and 'make(nClose,cClose,3,0)' in mw_,'저장 / 닫기 codes'
    assert all(p[3]>=108 and p[4]==48 for p in MOD_PRESETS if p[0] in (b'Preset_zzmod_mod_save',b'Preset_zzmod_mod_close')),'standard buttons 48 tall, 108+ wide'
    assert [p[1:] for p in BOARD_PRESETS if p[0].startswith(b'Preset_zzmod_awd_frame_')]==[(x,-60,w,676) for x,w in BOARD_FRAMES],'three framed columns'
    assert 'hold(false);b=Board()' in board_src and board_src.count('hold(false)')>=3,'wheel hold released on every way out'
    # row cells line up with the header tabs (each cell starts on its tab's left edge or inside it)
    ci=re.search(r'kCellI\[kCellsI\*6\]=\{([^}]*)\}',board_src).group(1);cp=re.search(r'kCellP\[kCellsP\*6\]=\{([^}]*)\}',board_src).group(1)
    cxi=[int(v) for v in ci.replace('kCellSize','0').split(',')][0::6];cxp=[int(v) for v in cp.replace('kCellSize','0').split(',')][0::6]
    assert len(cxi)==len(BOARD_ITEM_HEADS) and all(hx<=cx<hx+hw for cx,(hx,hw) in zip(cxi,BOARD_ITEM_HEADS)),'item cells under their tabs'
    assert len(cxp)==len(BOARD_PERSON_HEADS)+1 and all(hx<=cx<hx+hw for cx,(hx,hw) in zip(cxp,BOARD_PERSON_HEADS)),'officer cells under their tabs'
    assert BOARD_PERSON_HEADS[0][0]<=cxp[-1]<cxp[0],'ui1210-19: the worn count left of the name, under the first tab'
    assert cp.split(',')[5].strip()=='4','ui1210-19: the officer name centred'
    assert 'chosen?kInkChosen:kInk' in board_src and 'kInkChosen=5' in board_src,'ui1210-18: the chosen row in caption gold'
    assert ',art,p,1,0,1);' in (P/'src/native_layout_ui.inl').read_text(encoding='utf-8'),'ui1210-24: 932D40 fifth argument 1 (0 = the pane slot 0: empty grey boxes, local509)'
    assert 'kTrackIX=kX+%d+%d+4,kTrackPX=kX+%d+%d+4'%(BOARD_ITEM_X,BOARD_ITEM_W,BOARD_PERSON_X,BOARD_PERSON_W) in board_src and 'kThumbH=%d'%BOARD_THUMB_H in board_src,'ui1210-28: drag geometry = the track presets'
    assert image_spec(b'Preset_zzmod_awd_thumb_i0')==(35,144) and THUMB_PART==55,'ui1210-28: gold thumb (scr_base middle, tinted)'
    assert image_spec(b'Preset_zzmod_awd_pic_item')==(10,144) and image_spec(b'Preset_zzmod_awd_pic_taker')==(22,144),'ui1210-22: item = dummy_pad texture, portrait = dummy_face (own textures)'
    pf={p[0]:p for p in BOARD_PRESETS}
    fx,fy,fw,fh=pf[b'Preset_zzmod_awd_picf_item'][1:5];nx,ny,nw,nh=pf[b'Preset_zzmod_awd_pic_item'][1:5]
    assert (nx-fx,-(ny-fy),nw,nh,fw)==(BOARD_PIC_PAD,BOARD_PIC_PAD,140,140,140+2*BOARD_PIC_PAD),'ui1210-24/27: item picture 140 square (the portrait square), frame hugs it'
    for c,f in ((b'Preset_zzmod_awd_tab_icap',b'Preset_zzmod_awd_picf_item'),(b'Preset_zzmod_awd_tab_pcap',b'Preset_zzmod_awd_picf_taker')):assert pf[c][1]==pf[f][1] and pf[c][3]==pf[f][3],'ui1210-27: caption box on the picture frame edges'
    assert pf[b'Preset_zzmod_awd_picf_item'][3]==pf[b'Preset_zzmod_awd_picf_taker'][3],'ui1210-27: both picture frames one size'
    # ui1210-30 (local515): frames 164 (12 around the 140 pictures), tabs / bars made by the runtime, nothing overlaps top to bottom
    assert BOARD_PIC_PAD==12 and pf[b'Preset_zzmod_awd_picf_item'][3]==164,'ui1210-30: frame margin 12'
    # ui1210-31~34 (local516, user 「명품쪽에는 명품 가치」「오름 수치는 탭을 따로두지말고 거길 충성도로」「파란색(+x) 또는 빨간색(-x)」「99(+5) 로 표현」):
    # 가치 = runtime +0x49 (San14Library structs.md), 충성 = +0xE8 with the original gift rule min(100, L+min(50, 가치)) (functions.md 1F16B0),
    # rises written the original way (7A0100 「^02+%d^00)」, 7806C0 「%d(^03-%d^00)」: ^02 blue, ^03 red, ^00 back)
    assert 'L"가치"' in board_src and 'L"충성"' in board_src and 'L"오름"' not in board_src and 'it[0x49]' in board_src and 'p[0xE8]' in board_src,'ui1210-31/32: 가치 column, 충성 replaces 오름'
    assert 'L"창고"' not in board_src and 'L"세력창고"' in board_src,'ui1210-38: 세력창고 (the warehouse name the user wants)'
    # ui1210-39 (local519, user 「파란색 뭔가 시인성이 개판인데」): ^02 / ^03 were pale on the cream bars; cream uses ^07~66~ / ^07~68~ (original
    # colour table presets 65 012eaf dark blue / 67 b92407 dark red), the chosen dark row keeps ^02 and ^07~69~ (ffa881)
    assert 'L"(^07~66~+"' in board_src and 'L"(^07~68~"' in board_src and 'L"(^02+"' in board_src and 'L"(^07~69~"' in board_src and 'L"(^03"' not in board_src and 'L"→"' not in board_src,'ui1210-33/34/39: 99(+5), dark blue / dark red on cream'
    # ui1210-41 (local519): 충성 = the game's own text 35EE80 (the mod's hidden-loyalty switch lifts its cap), the gift preview only for an
    # officer the original rule 1F16B0 changes (not 234FF0 / kin without hate / 애호)
    assert 'GA(GA_35EE80)' in board_src and 'r.keeps_loyalty=keeps_loyalty(p)' in board_src and 'GA(GA_234880)' in board_src and 'r.loyal>100' not in board_src,'ui1210-41: hidden loyalty shown, kept officers do not rise'
    # ui1210-43 (local519, 1안 「역제안대로 해줘」): 「첫 효과 외 N」, ability·special on one bar, the editor trait on its own bar, 「+개성」 for the taker
    # the trait export name now lives in host_links.h (SAN14_EXT_ITEM_TRAIT); the board reaches it through host_links::ItemTrait
    _host_links_src=(P/'src/host_links.h').read_text(encoding='utf-8')
    assert 'host_links::ItemTrait' in board_src and 'link.trait(1,id)' in board_src and 'SAN14_EXT_ITEM_TRAIT' in _host_links_src and 'L" 외 "' in board_src and 'L"개성 "+it->trait_name' in board_src and 'slot=L"+"+it->trait_name' in board_src,'ui1210-43: item effects and trait (1안)'
    lui_=(P/'src/native_layout_ui.inl').read_text(encoding='utf-8');hr_=lui_[lui_.index('svc_ui_hover_reset'):];hr_=hr_[:hr_.index(chr(10)+'}')]
    assert 'input+0x170' in hr_ and 'GA_86D640' not in hr_,'ui1210-40: hover = input manager +0x170 (875FF0), not 86D640 (+0x178, the clicked control)'
    # ui1210-44 (local519, user-confirmed 2026-12-10 「응응 다확인했어」): the original 관직 screen's column 10 (공로랭크) becomes 「개성」 through the
    # editor DLL's hook of CCmnInfoList<CPostData> slot 60 (6E6BA0), only with a post trait and the hooks standing; the 1안 board reads the
    # item trait through the editor export
    sed_=(P/'src/scenario_editor_dll.cpp').read_text(encoding='utf-8')
    assert 'constexpr unsigned kCols=11,kRec=0x60,kMerit=10,kMeritHeader=0x822,kTraitHeader=0x23D;' in sed_ and 'posts::hooked() && any_post() && build()' in sed_ and 'layout->hook_vtable(ListOwner,GA(GA_14489F8),GA(GA_6E6BA0)' in sed_ and 'post_list::install();' in sed_ and 'SAN14EditorExtraTrait(unsigned kind,unsigned id)' in sed_,'ui1210-44: 관직창 개성 열 (user-confirmed)'
    assert 'make(nChipICap+k,cDeco0+k,0x13,1)' in board_src and 'ui_show(c,v.empty()?0:1)' in board_src,'ui1210-30: caption tabs and keyword bars are buttons'
    col=lambda k:(-pf[b'Preset_zzmod_awd_'+k][2],-pf[b'Preset_zzmod_awd_'+k][2]+pf[b'Preset_zzmod_awd_'+k][4])
    order=[col(k) for k in (b'tab_icap',b'picf_item')]+[(DIV_Y-8,DIV_Y+8)]+[col(k) for k in (b'tab_pcap',b'picf_taker',b'tab_cost',b'note')]
    assert -pf[b'Preset_zzmod_awd_frame_mid'][2]+8<=order[0][0] and all(a[1]+6<=b[0] for a,b in zip(order,order[1:])) and order[-1][1]<=672,('ui1210-30: middle column top to bottom without overlap',order)
    for k in (b'bar_ieff',b'bar_ihold'):assert col(b'picf_item')[0]<=col(k)[0] and col(k)[1]<=col(b'picf_item')[1],'item bars beside the item frame'
    for k in (b'bar_pchg',b'bar_pslot'):assert col(b'picf_taker')[0]<=col(k)[0] and col(k)[1]<=col(b'picf_taker')[1],'officer bars beside the portrait frame'
    for k in (b'tab_icap',b'tab_pcap',b'tab_cost',b'picf_item',b'picf_taker'):assert BOARD_MID_X<=pf[b'Preset_zzmod_awd_'+k][1] and pf[b'Preset_zzmod_awd_'+k][1]+pf[b'Preset_zzmod_awd_'+k][3]<=BOARD_MID_X+312,('inside the middle column',k)
    assert pf[b'Preset_zzmod_awd_bar_ieff'][1]+pf[b'Preset_zzmod_awd_bar_ieff'][3]<=BOARD_MID_X+312,'bars inside the middle column'
    fx,fy,fw,fh=pf[b'Preset_zzmod_awd_picf_taker'][1:5];nx,ny,nw,nh=pf[b'Preset_zzmod_awd_pic_taker'][1:5]
    assert (fw,fh,nw,nh)==(140+2*BOARD_PIC_PAD,)*2+(BOARD_FACE_W,BOARD_FACE_H) and abs(nx+nw//2-(fx+fw//2))<=1 and abs(-ny+nh//2-(-fy+fh//2+round(38.5*BOARD_FACE_S/0.459)))<=1,'ui1210-24/26: portrait at the original row scale, square on the frame'
    assert image_spec(b'Preset_zzmod_awd_frame_mid')==(3,736) and image_spec(b'Preset_zzmod_awd_picf_item')==(3,736),'ui1210-26: ornate dialog frame for the trade column and pictures'
    for f in (b'Preset_zzmod_awd_picf_item',b'Preset_zzmod_awd_picf_taker'):assert pf[f][1]+pf[f][3]+12<=BOARD_MID_X+BOARD_SIDE_X,'chips right of the picture frame'
    for name,x,y,w,h in LEARN_PRESETS+BOARD_PRESETS:
        if text_spec(name) is None and image_spec(name) is None:assert h==STD_BUTTON_H and w>=96,('button or radio segment too small',name,w,h)
    # local484 (user 「출진창 무장목록을 껐는데 검색창은 남아있는 버그」「정책도 넣어야지」「키워드가없으면 필터가 안되서」): the field also goes off
    # when the list's own update stops; policies are searched; apply() snapshots again while the page is still the original's
    assert 'drawn_field::shown(state.pane))drawn_field::publish(' in src and 'state.field_focus,state.pane' in src and 'policy_name(pol)' in src and '!state.page_filtered' in src,'local484 pins'
    # local473 (user 「원작 창을 1자로 활용하면서 글자를 띄워서」): no runtime label in these windows (it draws a dark plate behind its text)
    ac_=(P/'src/native_auto_commands.inl').read_text(encoding='utf-8')
    panel_src=src[:src.index('namespace panel_test')] if 'namespace panel_test' in src else src
    assert 'ui_label(' not in ac_ and 'ui_label(pane,N' not in panel_src.replace('ui_label(pane,NTitle)','').replace('ui_label(pane,NBody)',''),'text records, not labels (local473)'
    assert text_spec(b'Preset_zzmod_pick_head_o0')[:2]==('cap',1) and text_spec(b'Preset_zzmod_pick_seg_o0_0') is None and text_spec(b'Preset_zzmod_dlg_loy1'),'text specs (local475: row segments are buttons)'
    assert 'caret_on' not in src and '\u258f' not in src,'no caret: the centred word moved while it blinked (local477, ui1209-67)'
    # local473 (user 「이상 칸으로하지말고 화살표만」「칸을 넓히지말고」): the ability row keeps its widths, the switch is an arrow only
    assert [p[1:] for p in PANEL_PRESETS if p[0] in (b'Preset_zzmod_stat_pick',b'Preset_zzmod_stat_value',b'Preset_zzmod_stat_ge')]==[(24,-154,150,48),(182,-154,108,48),(294,-158,42,40)],'ability row widths (ui1209-47)'
    assert 'state.stat_below?L"이하":L"이상"' in src and '" ▼"' not in src and '" ▲"' not in src,'이상 / 이하 words, no dropdown arrows (local477, ui1209-68)'
    assert 'move_faces' not in src and 'kFaceNodes' not in src and FACE_ROW_KTID==0xF2C06161 and FACE_DX>0,'portrait: moved in the row layout cmn_btn_list_set only (local475, ui1209-65)'
    assert 'officer_filter_links' not in src and 'officer_inline' not in src,'no drawn inline fields (local471)'
    assert '{NFieldX,3,0}' not in src,'no native × button (local468: the drawn field has its own)'
    assert 'NTitle' not in panel_src and 'NStatus' not in panel_src and 'NInjury' not in src and 'state.injury' not in src and 'NFieldX' not in src,'no title / status / 부상 (local471, ui1209-60)'
    # local475 (ui1209-59/60): 「검색창」 caption plate over the field, 소속도시 / 전법 / 시정 dropdowns; node numbers follow PANEL_ALL
    enum={k:int(v) for k,v in re.findall(r'\b(N[A-Za-z0-9]+|kPanelNodes|kPanelFirst)=(\d+)',src[:src.index('enum : LONG')])}
    names_=[p[0] for p in PANEL_ALL]
    for nm,cn in PANEL_ENUM.items():assert enum.get(cn)==56+names_.index(nm),('officer_filter enum',cn,enum.get(cn),56+names_.index(nm))
    assert enum.get('kPanelNodes')==56+len(PANEL_ALL),'kPanelNodes'
    assert PANEL_PLATES[0][1:4]==(24,-16,312) and PANEL_PLATES[1][1:]==(24,-56,312,48) and text_spec(b'Preset_zzmod_search_cap')[:2]==('cap',1),'검색창 plate over the field (ui1209-59)'
    assert chr(92)+'n' not in src[src.index('static void update_info()'):src.index('static void apply()')],'one text node a line: records do not break lines (local477 photo 5)'
    assert 'PPickBack=1' in src and 'static_assert' in src,'every panel bit fits a LONG (local477 review: PItem0<<20 overflowed)'
    assert 'NCity' not in src and 'NTactic' not in src and 'NPolicy' not in src,'no 소속도시 / 전법 / 시정 buttons (ui1209-69)'
    byn={p[0]:p for p in PANEL_ALL};assert byn[b'Preset_zzmod_pick_ok'][1]<byn[b'Preset_zzmod_pick_back'][1],'결정 left of 뒤로 (ui1209-66)'
    assert re.search(r'kInnerSlot\[7\]=\{1,9,8,0,7,11,-1\}',src),'내면 slots 의리 1, 야망 9, 한조 8, 호전 0, 외교 7, 건설 11, 물자 (structs.md +0x16A)'
    assert '이름·개성·전법·도시로 찾습니다' not in src,'no separate hint line under the field (user local467)'
    # local469: the window procedure is subscribed when the panel is made, not only after a native button click (local467 dead input)
    body=src[src.index('static void build(Obj dialog)'):src.index('static void frame_work(Obj dialog)')]
    assert 'if(field::ready())field::request(field::Keyword);' in body.split('log_event("officer_filter_built"')[0],'build() must subscribe the field (local469) and focus the name field (local470)'
    # local470 (user 「숫자입력기는 숫자 누른칸에서 보여야지」): both number pads open at the pressed field, not centred / fixed
    assert 'number_pad_at(px,py' in src and 'calc::open(state.stat_value,at)' in src,'officer list pad under the 「N 이상」 field (local470)'
    ac=(P/'src/native_auto_commands.inl').read_text(encoding='utf-8')
    assert 'number_pad_at(model.pad_x,model.pad_y' in ac and 'pad_place(model,code)' in ac and 'kPadX' not in ac,'포상 pad under the pressed field (local470)'
    # local470 (user 「제외 무장 고르기에 신분 개성 같이 보이게 해달라고 몇번 말했는데」「개성을 네모칸으로」): the pick list keeps the 신분
    # column and shows each trait in 「[ ]」; local472 (user 「원작 ui로 하겠다고 했잖아」): both windows are original nodes only
    # local475 (ui1209-17/49/53/56/63): officers 무장 / 소속 / 신분 / 개성 (「개성1, 개성2」), cities 거점 / 종류 / 태수 / 소속 무장 / 군단; one
    # radio segment per column with its own text, the orange chosen state on every segment of the row, no ✓, 1200 wide
    assert '{L"무장",L"소속",L"신분",L"개성"}' in ac and 'if(!t.empty())t+=L", ";t+=x;' in ac and 't+=L"["' not in ac and 'L"✓ "' not in ac,'pick columns and traits (ui1209-17/49)'
    assert 'kSegStyle[3]={0x12,0x13,0x14}' in ac and 'layout_client::ui_select(b,sel?1:0)' in ac,'pick rows = original radio segments (ui1209-56)'
    assert PICK_W==1200 and PICK_ROWS==10 and all(p[4]>=48 and p[3]>=108 for p in PICK_PRESETS if re.search(rb'_(field|clear|up|down|back|ok|seg_.*)$',p[0])),'pick window size (ui1209-56)'
    assert f'kNodes={LIST_NODES+len(PICK_PRESETS)},kX={(1920-PICK_W)//2}' in ac,'pick_native node count matches PICK_PRESETS'
    pidx={p[0]:LIST_NODES+i for i,p in enumerate(PICK_PRESETS)}
    assert (pidx[b'Preset_zzmod_pick_head_o0'],pidx[b'Preset_zzmod_pick_head_c0'],pidx[b'Preset_zzmod_pick_seg_o0_0'],pidx[b'Preset_zzmod_pick_seg_c0_0'],pidx[b'Preset_zzmod_pick_up'])==(41,45,50,90,140),'pick node numbers'
    assert 'NHeadO=41,NHeadC=45,NSegO=50,NSegC=90,NUp=140,NDown=141,NHint=142,NBack=143,NOk=144' in ac,'pick node numbers in the code'
    # local474 (ui1209-54): delegate_native's node numbers follow DELEGATE_ALL (captions over their plates)
    btns={p[0]:p for p in DELEGATE_PRESETS}
    for cap,btn in ((b'dlg_common_cap',b'Preset_zzmod_dlg_common'),(b'dlg_gov_cap',b'Preset_zzmod_dlg_gov'),(b'dlg_ex_officer_cap',b'Preset_zzmod_dlg_ex_officer'),(b'dlg_ex_base_cap',b'Preset_zzmod_dlg_ex_base')):
        plate=next(p for p in DELEGATE_PLATES if p[0]==b'Plate_zzmod_'+cap);assert plate[1]==btns[btn][1],('caption plate starts with its button (ui1209-62)',cap)
    assert all(next(p for p in DELEGATE_PLATES if p[0]==b'Plate_zzmod_'+c)[3]==btns[b][3] for c,b in ((b'dlg_common_cap',b'Preset_zzmod_dlg_common'),(b'dlg_gov_cap',b'Preset_zzmod_dlg_gov'))),'포상 plates as wide as their buttons (ui1209-62)'
    order={p[0]:DELEGATE_NODES+i for i,p in enumerate(DELEGATE_ALL)}
    for cname,pname in (('NExOffCap',b'Preset_zzmod_dlg_ex_officer_cap'),('NCapPlate0',b'Plate_zzmod_dlg_ex_officer_cap'),('NPlate0',b'Plate_zzmod_dlg_loy1'),
                        ('NLoy0',b'Preset_zzmod_dlg_loy1'),('NLineTab0',b'Line_zzmod_dlg_tab0'),('NGovHint',b'Preset_zzmod_dlg_gov_hint'),('NExOff',b'Preset_zzmod_dlg_ex_officer')):
        assert f'{cname}={order[pname]},' in ac or f'{cname}={order[pname]}}}' in ac,('delegate node number',cname,order[pname])
    assert f'kNodes={DELEGATE_NODES+len(DELEGATE_ALL)},kX=438' in ac,'delegate_native node count'
    # local474 (ui1209-52): a toggle keeps the menu open unless both are on, 설정 closes it, saving turns both on
    assert 'InterlockedExchange(&menu_close_req,i==2?1:2);' in ac and 'if(req==1 || all_on)menu_show(false);else menu_labels();' in ac,'menu stays open (ui1209-52)'
    assert 'if(search_ready && !search_on_state)toggle_search();' in ac and 'if(reward_ready && !reward_on_state)toggle_reward();' in ac,'save turns both on (ui1209-52)'
    assert 'delegate_region_paint' not in ac and 'hide_retired' not in ac,'no drawn delegate regions (local472)'
    # local480 (user 2026-12-09 「원작 ui에 검색창만 코드로」): the one drawn part is the search field (namespace drawn_field); no other draw
    df=(P/'src/drawn_field.h').read_text(encoding='utf-8')
    assert 'draw_raw(' not in ac and 'namespace drawn_field {' in df and '#include "drawn_field.h"' in ac,'only the search field is drawn, in src/drawn_field.h (local481)'
    assert 'else if(made!=22)why=6;' in ac and 'layout_client::ui_node_visible(pane,NPlate0+i,reward)' in ac,'native 포상 fields and 의리 plates (ui1209-20)'
    assert 'const int *f=node>=0?r+node*5:r;' in ac,'포상 pad under the pressed native field node (local472)'
    assert 'model.typing=true;' in ac and '(m.list==1 || m.list==2) && m.typing' in ac,'both pick searches are focused when they open (local472; cities local480)'
    assert '258f' not in ac and 'now_on!=phase' not in ac,'no caret in the pick field (local480: the drawn field, no 40-cell resync)'

def main():
    check_panel_pins()
    assert (P/'src/form_window_layout.h').read_text(encoding='utf-8')==form_window.header(),'src/form_window_layout.h: python -X utf8 tools/form_window_layout.py --apply'
    # ui1213-17 (2026-12-13): the staged bank is the installed runtime's (install_local.py writes RT/build/input_package); the
    # checkout's own build/input_package may be an old copy (main had a 2026-12-11 folder, not a junction, so local588's record
    # 0x11A26016 was missing there and the original index read pointed at our bank).
    from san14_paths import RUNTIME
    src=RUNTIME/'build/input_package' if (RUNTIME/'build/input_package/traits9_layout.json').is_file() else P/'build/input_package'
    sj=json.loads((src/'traits9_layout.json').read_text(encoding='utf-8'));sb=(src/'traits9_layout.bin').read_bytes()
    assert sha(sb)==sj['bank_sha256']
    records=[dict(x) for x in sj['records']]
    ours=(LIST_KTID,PANEL_KTID,TEST_KTID,DELEGATE_KTID,PICK_KTID,FACE_ROW_KTID,LEARN_KTID,BOARD_KTID,MOD_KTID,DOM_KTID,MRK_KTID,TITLE_KTID,BACK_KTID,HIRE_KTID,form_window.KTID,form_window.ASK_KTID)
    # compat1210: one --layout folder carries the title row 「모드」 and its window. An earlier install left the title record inside the
    # bank: its row goes and its bytes stay (as prepare_ccz_title_layout.py does); the new title record joins our tail.
    titles=sorted((r for r in records if r['ktid']==TITLE_KTID),key=lambda r:r['offset'])
    records=[r for r in records if r['ktid']!=TITLE_KTID]
    # Records another tool added behind ours (encirclebtn1224: the 포위점령 도우미 button's layout, icon table and picture): set aside with
    # their bytes and joined again after our new records, so a rebuild neither fails nor loses them.
    later=[]
    if any(r['ktid'] in ours for r in records) and records[-1]['ktid'] not in ours:
        last=max(i for i,r in enumerate(records) if r['ktid'] in ours)
        behind=records[last+1:];records=records[:last+1]
        assert all(a['offset']+a['size']==b['offset'] for a,b in zip(behind,behind[1:])) and behind[-1]['offset']+behind[-1]['size']==len(sb),'records behind ours: one run to the end of the bank'
        later=[(r,sb[r['offset']:r['offset']+r['size']]) for r in behind];sb=sb[:behind[0]['offset']]
    # Rebuild from a package that already holds this script's output: drop our records at the bank tail. compat1210g: that output ends
    # with the title record right after our records (it joined our tail), so its bytes count as part of the cut.
    if records and records[-1]['ktid'] in ours:
        tail=[r for r in records if r['ktid'] in ours]
        end=tail[-1]['offset']+tail[-1]['size']
        for t in titles:
            if t['offset']==end:end+=t['size']
        assert records[-len(tail):]==tail and end==len(sb)
        cut=tail[0]['offset'];records=records[:-len(tail)];sb=sb[:cut]
    assert all(r['ktid'] not in ours for r in records),'our KTIDs elsewhere in the bank'
    assert all(r['offset']+r['size']<=len(sb) for r in records)
    # The panel name must hash to a registered key whose final layout is PANEL_KTID (no new registry rows).
    reg=json.loads((P.parent/'San14Library/docs/orig/ui_layouts.json').read_text(encoding='utf-8'))['layouts']
    for ktid,name in ((PANEL_KTID,PANEL_NAME),(TEST_KTID,TEST_NAME),(DELEGATE_KTID,DELEGATE_NAME),(PICK_KTID,PICK_NAME),(LEARN_KTID,LEARN_NAME),(BOARD_KTID,BOARD_NAME),(MOD_KTID,MOD_NAME),(DOM_KTID,DOM_NAME),(MRK_KTID,MRK_NAME),(form_window.KTID,form_window.NAME),(form_window.ASK_KTID,form_window.ASK_NAME)):
        row=next(r for r in reg if r['layout']=='%08X'%ktid)
        assert int(row['key_hash'],16)==h31(name),('name hash',name)
        assert sum(1 for r in reg if r['layout']==row['layout'])==1 and not row.get('pe_literals')
    bank=bytearray(sb);meta={}
    dlg_old=pristine_body(DELEGATE_SOURCE,sj['records'])
    trec,ttabs,_=parse_body(dlg_old);tnames=[table_names(raw) for kk,c,raw in ttabs if kk==1][0]
    assert tnames[TEXT_TEMPLATES['cap']]==b'cap_jikkou_fc014' and tnames[TEXT_TEMPLATES['txt']]==b'txt_fc001_0002'
    for k,i in TEXT_TEMPLATES.items():TPL[k]=bytes(trec[i])
    list_old=pristine_body(LIST_KTID,sj['records']);list_new=build_list_anchor(list_old)
    n=check_body(list_new,list_old,1,[ANCHOR['name']])
    assert (n[LIST_NODES]['parent_id'],n[LIST_NODES]['x'],n[LIST_NODES]['width'])==(0,ANCHOR['x'],ANCHOR['w'])
    panel_new=build_officer_panel(dlg_old)
    n=check_body(panel_new,dlg_old,len(PANEL_PRESETS)+len(PANEL_LATE)+len(PANEL_RECENT),[p[0] for p in PANEL_ALL],len(PANEL_PLATES))
    assert all(n[DELEGATE_NODES+i]['parent_id']==1 for i in range(len(PANEL_ALL)))
    assert (n[5]['width'],n[5]['height'])==(PANEL_W,PANEL_H)
    # The test window copies the same pristine list body (its own KTID's original body is only used for the IDRK entry head).
    test_new=build_panel(list_old,TEST_W,TEST_H,TEST_PRESETS,TEST_H+47)
    n=check_body(test_new,list_old,len(TEST_PRESETS),[p[0] for p in TEST_PRESETS])
    assert all(n[LIST_NODES+i]['parent_id']==1 for i in range(len(TEST_PRESETS)))
    assert (n[0]['height'],n[3]['width'],n[3]['height'])==(TEST_H+47,TEST_W,TEST_H)
    pick_new=build_panel(list_old,PICK_W,PICK_H,PICK_PRESETS,PICK_H+47)
    n=check_body(pick_new,list_old,len(PICK_PRESETS),[p[0] for p in PICK_PRESETS])
    assert all(n[LIST_NODES+i]['parent_id']==1 for i in range(len(PICK_PRESETS)))
    for name,x,y,pw,ph in PICK_PRESETS:assert 0<=x and x+pw<=PICK_W and y<=0 and -y+ph<=PICK_H,name
    windows={}
    for ktid,(w,h,presets) in ((LEARN_KTID,(LEARN_W,LEARN_H,LEARN_PRESETS)),(BOARD_KTID,(BOARD_W,BOARD_H,BOARD_PRESETS)),(MOD_KTID,(MOD_W,MOD_H,MOD_PRESETS)),(DOM_KTID,(DOM_W,DOM_H,DOM_PRESETS)),
            (form_window.KTID,(form_window.W,form_window.H,form_window.PRESETS)),(form_window.ASK_KTID,(form_window.AW,form_window.AH,form_window.ASK_PRESETS))):
        body=build_panel(list_old,w,h,presets,h+47)
        i144=sum(1 for p in presets if image_spec(p[0]) and image_spec(p[0])[1]==144);i736=sum(1 for p in presets if image_spec(p[0]) and image_spec(p[0])[1]==736)
        n=check_body(body,list_old,len(presets)-i144-i736,[p[0] for p in presets],i144,i736,
            {4:[SOLID_PART],5:[SOLID_PLACE]+list(HIRE_PARTS.values())} if ktid==MOD_KTID else {4:[BACK_PART]} if ktid==BOARD_KTID else None)
        assert all(n[LIST_NODES+i]['parent_id']==1 for i in range(len(presets)))
        for name,x,y,pw,ph in presets:assert 0<=x and x+pw<=w and y<=0 and (-y+ph<=h or name==b'Preset_zzmod_dom_pic1'),name   # title1217-3: below its mask square the portrait is transparent
        windows[ktid]=body
    # Step 3: the delegation window copies the pristine auto-search settings body (LCSK9500).
    dlg_new=build_delegate(dlg_old)
    n=check_body(dlg_new,dlg_old,len(DELEGATE_PRESETS)+len(DELEGATE_LATE),[p[0] for p in DELEGATE_ALL],len(DELEGATE_PLATES)+len(DELEGATE_LINES))
    assert all(n[DELEGATE_NODES+i]['parent_id']==1 for i in range(len(DELEGATE_ALL)))
    assert [(n[i]['width'],n[i]['height']) for i in (1,2,3,4,5)]==[(DELEGATE_W,DELEGATE_H)]*5
    assert [(n[i]['x'],n[i]['y'],n[i]['width']) for i in DELEGATE_ROWS]==[(float(x),float(y),w) for x,y,w in DELEGATE_ROW_XYW]
    assert all(n[i]['x']==-6000 for i in DELEGATE_HIDE)
    for name,x,y,pw,ph in DELEGATE_ALL:   # every Preset inside the frame
        assert 0<=x and x+pw<=DELEGATE_W and y<=0 and -y+ph<=DELEGATE_H,name
    face_new=build_face_row(pristine_body(FACE_ROW_KTID,sj['records']))
    mrk_old=pristine_body(MRK_KTID,sj['records']);mrk_new=build_wide_chip(mrk_old)
    mr,_,_=parse_body(mrk_new);mo,_,_=parse_body(mrk_old)
    assert len(mrk_new)==len(mrk_old) and [struct.unpack_from('<HH',bytes(r),44) for r in mr]==[(158,40),(152,34),(152,34),(144,28),(158,40),(158,40),(158,40)]
    assert all(bytes(a)[:8]==bytes(b)[:8] and bytes(a)[48:]==bytes(b)[48:] for a,b in zip(mr,mo)),'only xywh change'
    title_new=title_layout.patch(pristine_body(TITLE_KTID,sj['records']))
    lay,_=parse_layout(title_new,TITLE_KTID)
    assert lay['node_count']==49 and lay['parent_tree_status']=='all_indices_and_child_counts_consistent','title 49 nodes'
    pictures={}
    for ktid,table_ktid,art,file,size in ((BACK_KTID,BACK_TABLE,BACK_ART,BACK_FILE,BACK_SIZE),(HIRE_KTID,HIRE_TABLE,HIRE_ITEM,HIRE_FILE,HIRE_SHEET)):
        table=decompress(original_raw(table_ktid,sj['records']))
        assert table[4:68].split(bytes(1))[0]==b'sti_item%03d'%art and struct.unpack_from('<I8fI',table,68)==(0,0,0,1,0,0,1,1,1,1),('the picture shows its whole texture',art)
        pictures[ktid]=build_picture(decompress(original_raw(ktid,sj['records'])),file,size)
    for ktid,body in ((LIST_KTID,list_new),(PANEL_KTID,panel_new),(TEST_KTID,test_new),(DELEGATE_KTID,dlg_new),(PICK_KTID,pick_new),(FACE_ROW_KTID,face_new),(LEARN_KTID,windows[LEARN_KTID]),(BOARD_KTID,windows[BOARD_KTID]),(MOD_KTID,windows[MOD_KTID]),(TITLE_KTID,title_new),(DOM_KTID,windows[DOM_KTID]),(MRK_KTID,mrk_new),*pictures.items(),*((k,windows[k]) for k in (form_window.KTID,form_window.ASK_KTID))):   # records already public keep their offsets; new ones go last (prepare_public_release)
        index=original_index(ktid,sj['records'])
        e=idrk_entry(original_raw(ktid,sj['records']),body);off=len(bank);bank+=e
        records.append(dict(ktid=ktid,offset=off,size=len(e),dsz=len(body),original_entry=base64.b64encode(index).decode()))
    assert set(ours)<=set(r['ktid'] for r in records),'every layout of ours is in the bank'   # formrules1228: two windows were built and left out
    for r,raw in later:
        records.append(dict(r,offset=len(bank)));bank+=raw
    meta=dict(list_layout=hex(LIST_KTID),list_nodes=LIST_NODES+1,anchor=LIST_NODES,panel_layout=hex(PANEL_KTID),
              panel_name=PANEL_NAME,panel_nodes=DELEGATE_NODES+len(PANEL_ALL),panel_first=DELEGATE_NODES,panel_source=hex(DELEGATE_SOURCE),
              panel_size=[PANEL_W,PANEL_H],presets=[p[0].decode() for p in PANEL_ALL])
    j=dict(sj);j['ccz_title']=dict(layout=TITLE_KTID,node=37,art=38,nodes=49,original_sha256=title_layout.ORIGINAL,native_position=[1360,940],
        original_menu_preserved=True,editor_node=39,editor_art=40,editor_position=[1360,855.5],mod_node=41,mod_art=42,mod_position=[1360,771],hire_node=43,hire_art=44,hire_position=[1360,686.5],top_node=45,top_art=46,top_position=[1360,602],forms_node=47,forms_art=48,forms_position=[1360,517.5])
    j.update(bank_sha256=sha(bank),bank_size=len(bank),records=records,
        replaces_ktids=sorted(set(sj.get('replaces_ktids',[]))|set(ours)),native_panels=dict(officer_filter=meta,panel_test=dict(
            layout=hex(TEST_KTID),name=TEST_NAME,nodes=LIST_NODES+len(TEST_PRESETS),first=LIST_NODES,size=[TEST_W,TEST_H],
            presets=[p[0].decode() for p in TEST_PRESETS]),delegate=dict(layout=hex(DELEGATE_KTID),name=DELEGATE_NAME,
            source=hex(DELEGATE_SOURCE),nodes=DELEGATE_NODES+len(DELEGATE_ALL),first=DELEGATE_NODES,size=[DELEGATE_W,DELEGATE_H],
            presets=[p[0].decode() for p in DELEGATE_ALL]),pick=dict(layout=hex(PICK_KTID),name=PICK_NAME,
            nodes=LIST_NODES+len(PICK_PRESETS),first=LIST_NODES,size=[PICK_W,PICK_H],presets=[p[0].decode() for p in PICK_PRESETS]),
        sortie_learn=dict(layout=hex(LEARN_KTID),name=LEARN_NAME,nodes=LIST_NODES+len(LEARN_PRESETS),first=LIST_NODES,size=[LEARN_W,LEARN_H]),
        award_board=dict(layout=hex(BOARD_KTID),name=BOARD_NAME,nodes=LIST_NODES+len(BOARD_PRESETS),first=LIST_NODES,size=[BOARD_W,BOARD_H],back=dict(texture=hex(BACK_KTID),item_picture=BACK_ART,size=list(BACK_SIZE))),
        mod_window=dict(layout=hex(MOD_KTID),name=MOD_NAME,nodes=LIST_NODES+len(MOD_PRESETS),first=LIST_NODES,size=[MOD_W,MOD_H],hire_bar=dict(texture=hex(HIRE_KTID),item_picture=HIRE_ITEM,size=list(HIRE_SHEET))),
        domestic_panel=dict(layout=hex(DOM_KTID),name=DOM_NAME,nodes=LIST_NODES+len(DOM_PRESETS),first=LIST_NODES,size=[DOM_W,DOM_H]),
        form_window=dict(layout=hex(form_window.KTID),name=form_window.NAME,nodes=LIST_NODES+len(form_window.PRESETS),first=LIST_NODES,size=[form_window.W,form_window.H]),
        form_window_ask=dict(layout=hex(form_window.ASK_KTID),name=form_window.ASK_NAME,nodes=LIST_NODES+len(form_window.ASK_PRESETS),first=LIST_NODES,size=[form_window.AW,form_window.AH])))
    out=P/'build/native_panels';out.mkdir(parents=True,exist_ok=True)
    (out/'traits9_layout.bin').write_bytes(bank)
    (out/'traits9_layout.json').write_text(json.dumps(j,indent=1)+'\n',encoding='utf-8')
    print(json.dumps(dict(records=len(records),bank=len(bank),bank_sha256=j['bank_sha256'],officer_filter=meta),ensure_ascii=False))

if __name__=='__main__':main()
