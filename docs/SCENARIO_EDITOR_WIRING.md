# 시나리오 편집기 연결표 — 누르는 자리마다 무엇을 보이고 무엇을 바꾸나 (baseid-125, 2026-12-19)

사용자 2026-12-19: 「새 세션에서는 실제 UI와 연결된 함수들의 정합성을 꼼꼼하게 살펴줘 이런 짜치는 포인트가 없어야해. 각각의 기능들이 어떻게 연결되는지 이런것들말이야」

새 화면을 만들거나 단추를 더하면 이 표의 2~4절을 고치고, 5절의 검사에 화면 한 줄을 더한다. 6절은 검사가 만든 목록이다(손으로 고치지 않는다).

## 1. 규칙: 보이는 대상 = 바뀌는 대상

1. 그리는 쪽이 대상을 적는다. `const About about(AbBase,거점);` 아래에서 그린 숫자칸·단추·글자칸은 모두 그 대상을 갖는다(`HotRect::about` = 종류<<24 | 번호).
2. 누르면 그 대상이 사건에 실려 간다(`press(e,…)` → `step(arg,dir,shift,about)` / `act(code,now,about)` / `row_pressed(list,row,about)` / `end_text`).
3. 쓰는 쪽은 `target(about,종류)`만 쓴다. 전역 선택(`m.base_detail`, `m.area`, `m.menu_area`, `m.base_area`)으로 대상을 정하지 않는다. 종류가 다르면 0이 나오고, 아무것도 바꾸지 않고, 로그 `scenario_editor_target_lost`와 `targets_lost`가 남는다.
4. 숫자칸의 범위와 지금 값(`num_meta`)도 (대상, 칸)으로 묶는다. 같은 칸 번호를 두 화면이 함께 보여도 섞이지 않는다.
5. 잠긴 자리는 `const Why why(L"이유");`로 이유를 적는다. 누르면 아래 줄에 이유가 나온다(`HLocked`).
6. 두 번 눌러야 하는 단추(여러 명 사망·이민족 없애기·이민족 성 지우기)는 첫 누름의 대상을 기억한다. 대상이 바뀌면 처음부터 다시 묻는다(`kill_for`·`extinct_for`·`tribe_armed_for`).

## 2. 시작 로그: 기능별 연결 상태

편집 화면이 열릴 때 개발판은 `scenario_editor_link`를 기능마다 한 줄 남긴다(`log_links`, `scenario_editor_dll.cpp`). b = 1 연결됨 / 0 거절됨 / 2 화면을 열 때 연결.

| a | 기능 | 거는 때 | 거절되면 화면에 보이는 것 |
|---|---|---|---|
| 1 | 진형 규모 상한(5 넘게) | 시작 | 진형 화면의 숫자칸이 잠기고 이유가 나옴 |
| 2 | 규모별 상한(`limits`) | 「규모별 상한」 화면을 열 때 | 숫자칸이 잠기고 「다른 모드가 같은 자리를 쓰고 있으면」이 나옴 |
| 3 | 관직 개성·명품 개성(`posts`) | 시작 | 관직 효과를 쓰지 못했다는 줄 |
| 4 | 교역·수리 특전(`perks`) | 바로 쓰기(훅 없음) | 숫자칸이 잠김 |
| 5 | 세력 색(`palette`) | 바로 쓰기(훅 없음) | RGB 칸이 잠김 |
| 6 | 새 성·새 관문(`base_ext_hooks`) | 시작 | 새 거점이 새 게임에서만 섬 |
| 7 | 세력 선택 건너뛰기(`direct`) | 시작 | 원작 선택 화면을 지나 들어감 |

## 3. 화면마다의 연결

읽는 줄임말 — **다시 그림**: 값을 쓰는 함수는 모두 다음 프레임에 편집 화면을 다시 그린다. 아래에는 그 밖에 지도에서 바뀌는 것만 적는다. **되돌리기**: 「한 번」 = 누름 한 번이 되돌리기 한 번. 잇달아 누른 −·+는 하나로 묶인다. **파일**: `.s14scn`에 적히는 작업 이름. 새 게임과 편집한 세이브를 불러올 때 같은 작업을 다시 한다(세이브 쪽은 정의·능력치 차이만).

### 3-1. 무장 화면 (거점 하나가 열림)

| 자리 | 보이는 대상(읽기) | 바뀌는 대상(쓰기) | 파일 | 되돌리기 | 지도 |
|---|---|---|---|---|---|
| 금·군량·병사·사기·내구 −/+/숫자 (0x400~) | 열린 거점 `read_base_field(base)` | 그 거점 `step_base_field → live_tail` | `basefield` | 한 번 | 이름 옆 숫자 |
| 규모 단추 | 열린 성 | 그 성 `set_base_size` | `basefield` | 한 번 | 성 모델 |
| 본성 인구·산출 (0x420~) | 본성이 선 지역 `base_area_of(base)` | 그 지역만 `step_area_field` | `areafield` | 한 번 | 이름 옆 숫자 |
| 딸린 지역 목록 → 지역 숫자 | 고른 지역 `m.base_area` | 그 지역 | `areafield` | 한 번 | — |
| 주인 세력 바꾸기 → 세력 줄 | 물어본 거점 `m.owner_target` | 그 거점 `apply_base_owner` | `baseowner`(군주가 있으면 `rulermove`) | 한 번 | 땅 색 |
| 무장 줄 | 그 무장 | 그 무장의 화면을 엶 | — | — | — |
| 무장 줄의 신분 낱말 | 그 줄의 무장 | 그 무장 `cycle_status` | `personfree` 등 | 한 번 | — |
| 무장 줄 끌기 → 지도·이름 옆 숫자 | 끄는 무장 | 놓은 거점으로 `live_structure` | `personmove` | 한 번 | 이름 옆 숫자 |
| 무장 넣기 | 열린 거점 | 고른 무장을 그 거점으로 | `personmove` | 모두 한 번 | — |
| 이름 옆 숫자 | 숫자가 붙은 거점. 인구·산출은 그 본성 지역 | 같은 대상. Ctrl로 고른 여러 곳은 고른 곳 모두 | `basefield`·`areafield` | 한 번 | 그 숫자 |

### 3-2. 무장 한 명

| 자리 | 바뀌는 대상 | 파일 | 되돌리기 |
|---|---|---|---|
| 능력·충성·상성·연도·성향 숫자 (0x00~), 진형·논공·주의·정책 단추 | 카드의 무장 `target(AbPerson)` → `live_person_field` | `personfield` | 한 번(같은 칸은 묶임) |
| 개성·전법·관직·관계 고르기 줄 | 카드의 무장 | `personfield`, 관계는 `relation`(상대 무장의 칸도 함께) | 한 번 |
| 거점 옮기기·소속 바꾸기·포로로·재야로·사망·되살리기 | 카드의 무장 → `live_structure` | `personmove`·`personhome`·`personcapture`·`personfree`·`personkill`·`revive` | 한 번(친애·혐오·배우자·의형제 포함) |
| 새 세력의 군주로 | 카드의 무장 | `newforce` | 한 번 |

### 3-3. 집중 편집 (표)

| 자리 | 바뀌는 대상 | 파일 | 되돌리기 |
|---|---|---|---|
| 숫자 칸 | 그 줄의 무장. 그 줄이 고른 무리에 들어 있으면 고른 무장 모두 | `personfield` | 모두 한 번 |
| 거점·세력·신분·관직·개성·전법 칸 → 오른쪽 고르기 | 고른 무장 모두 | `personfield`·`personmove`·`personfree`·`personcapture` | 모두 한 번 |
| 거점으로 보내기: 「그 세력 무장으로」/「포로로」/「재야로」 | 고른 무장 모두. **포로로 = 섬기던 세력을 원소속으로 두고 그 성에 갇힘**(baseid-126) | `personmove`/`personcapture`/`personfree` | 모두 한 번 |
| 신분 칸의 「포로로」 | 고른 무장. 원소속 세력을 물음(있는 자리 그대로) | `personcapture` | 모두 한 번 |
| 여러 명 고치기 단추 | 고른 무장 모두. 사망은 같은 무리일 때만 두 번째 누름이 통함 | 위와 같음 | 모두 한 번 |
| 개성·명품 표의 줄 | 옆 패널에 그 개성·명품이 열림 | 3-6절 | — |

### 3-4. 영역 화면과 우클릭 메뉴

영역 화면의 대상은 고른 영역(`m.area`), 우클릭 메뉴의 대상은 누른 거점(`m.menu_area`)이다. 둘은 서로 다를 수 있고, 각자의 `About`을 갖는다.

| 자리 | 보이는·바뀌는 대상 | 파일 | 되돌리기 | 지도 |
|---|---|---|---|---|
| 메뉴 「병사·금·군량 등 수치」 | 누른 거점 | `basefield` | 한 번 | 이름 옆 숫자 |
| 이름 칸 | 그 영역. 성·관문이 서 있으면 거점 이름도 함께 | `placename` | 한 번 | 이름표 |
| 종류 바꾸기 | 그 영역 `live_place_kind`. 이름은 그대로 따라감(baseid-123) | `areakind`·`basecreate`·`basefound`·`basevoid`·`areabase` | 한 번 | 모델·땅·이름표 |
| 소속 성 바꾸기 | 그 영역 | `areabase`(c=1 = 사용자가 정함) | 한 번 | 땅 색 |
| 중심 옮기기·넓히기·떼어내기 | 그 영역의 칸 | `hexarea`·`areamove` | 누름 한 번(끌기 전체) | 칸·길 |
| 인접선 잇기·끊기 | 두 영역 | `arealink` | 한 번 | 길 |
| 관문 돌리기·모델 각도 | 그 관문 | `gateturn`·`gateangle` | 한 번 | 벽·모델 |
| 포위점령 설정 | 그 영역, 또는 그 성의 모든 지역 | `areafield`(칸 5) | 한 번 | 표시 |
| 주 바꾸기 | 누른 성 → 지역이점 화면이 그 성으로 열림 | `cityprovince` | 한 번 | — |
| 확인할 것 → 소속 성 정하기·이름 고치기 | 줄의 영역 | `areabase`(c=1)·`placename` | 한 번 | 땅 색·이름표 |
| 인구·치안 (영역 화면) | 고른 영역 | `areafield` | 한 번 | 이름 옆 숫자 |

### 3-5. 지형 화면

| 자리 | 바뀌는 대상 | 파일 | 되돌리기 |
|---|---|---|---|
| 지형 그림·붓 크기·어울림·높이 값 | 붓의 설정(게임 자료 아님) | — | — |
| 지도 누르기·끌기 | 커서 둘레의 칸 | `terrain`·`height` | 누름 한 번(끌기 전체) |

### 3-6. 자료 화면

| 화면 | 대상 | 쓰는 함수 | 파일 | 되돌리기 | 비고 |
|---|---|---|---|---|---|
| 세력: 색·작위·우호·동맹·군단·흡수·멸망 | 고른 세력(외교는 두 세력) | `step_color_slot`·`step_rank`·`step_diplo`·`live_structure` | `forceset`·`palette`·`diplo`·`corpsnew` 등 | 한 번 | 이민족 없애기·이민족 성 모두 지우기는 두 번 눌러야 함 |
| 관직 | 고른 관직 | `step_post_value`·`post_fx_pick` | `postset`·`posttrait` | 한 번 | |
| 개성 | 고른 개성 | `step_trait`·`set_trait_field` | `traitdef`·`traitname` | 한 번 | 집중 편집 안에서도 같은 화면 |
| 전법 | 고른 전법 | `step_tactic`·`set_tactic_field` | `tacticdef` | 한 번 | |
| 명품 | 고른 명품 | `step_treasure`·`give_treasure` | `treasure`·`treasurename`·`treasureowner`·`treasuretrait` | 한 번 | |
| 진형 | 고른 진형 | `step_formation` | `formation` | 한 번 | |
| 지역이점 | 주 → 그 주의 지역이점 하나 | `step_geo`·`LGeoPick` | `geo` | 한 번 | 성을 다른 주로 옮기면 `cityprovince`, 두 주의 필요 성 수를 다시 맞춤 |
| 교역 특전, 성·관문 수리 | 게임 전체 규칙 값 | `step_perk` | `perk` | 한 번 | |
| 규모별 상한 | 성 규모마다의 상한 | `step_cap` | `cap` | 한 번 | 화면을 열 때 훅을 검(2절) |
| 정보: 이름·소개·연도·사실·초상화 | 시나리오 머리 | `session::…` | 파일 머리 | **없음** | 바꾼 값은 저장할 때 들어감. 전에도 같았음 |
| 고친 곳 | 줄의 작업 | 원본 값으로 / 바꾼 값으로 | 그 작업 | 한 번 | 줄을 누르면 고친 화면으로 감 |
| 프리셋 | 고른 프리셋 | 값만 고침(소유·지형은 안 바꿈) | 값 작업들 | 모두 한 번 | 두 번 눌러야 지움 |
| 찾기 | 줄의 무장·거점·개성·명품 | 그 화면을 엶 | — | — | |

### 3-7. 글쇠

| 글쇠 | 하는 일 |
|---|---|
| Esc | 안쪽부터 하나씩 닫음: 글자칸 → 우클릭 메뉴 → 고르기 → 상세 → 도구 → 끝내기 물음 |
| Ctrl+Z | 되돌리기 한 번(글자칸이 열려 있으면 안 함) |
| Ctrl+F | 찾기 |
| ↑ ↓ Tab Enter | 집중 편집에서 칸·줄 옮기기 |
| 휠 | 지도 확대, 목록 넘기기, 이름 옆 숫자와 숫자칸 위에서는 값 한 단계 |

## 4. 점검에서 찾아 고친 어긋남 (local680)

1. 우클릭 메뉴·영역 화면의 거점 숫자가 무장 화면에서 고른 성을 바꿨다(baseid-119).
2. 영역 화면의 인구·치안이 고른 영역을 보이고 무장 화면의 지역(`m.base_area`)을 바꿨다.
3. 영역 화면의 관문 단추가 우클릭 메뉴의 영역과 고른 영역을 섞어 썼다.
4. 휠로 이름 옆 숫자를 바꿀 때 `m.base_detail`을 잠깐 바꿔 끼웠다.
5. 글자칸(이름·RGB)이 확정하는 순간의 전역 선택에 썼다.
6. 숫자칸 범위가 칸 번호로만 묶여, 같은 칸 번호를 쓰는 두 화면이 서로의 범위를 썼다.
7. 잠긴 단추가 아무 말도 하지 않았다.
8. 성 인구가 딸린 지역의 합이었다(baseid-120).
9. 규모별 상한 훅이 영영 걸리지 않았다(baseid-122). 「고친 곳」에서 이 화면으로 가는 길도 훅을 걸지 않았다.
10. 종류를 바꾸면 이름이 「새관」이 됐다(baseid-123).
11. 집중 편집의 「포로로」가 새 세력을 물어 무장이 그 세력 사람이 됐다(baseid-126). 「재야로」도 같은 뜻으로 고쳤다.
12. 「이민족 없애기」와 여러 명 사망의 두 번째 누름이 다른 대상에도 통했다.
13. 무장 사망을 되돌려도 다른 무장의 친애·혐오·배우자·의형제 칸이 비어 있었다.
14. 지역이점과 초상화 고르기에서 Esc가 「편집 끝내기」로 넘어갔다.
15. 집중 편집의 개성 화면에서 「목록」 단추가 아무 일도 하지 않았다. 지나간 탭을 보고 전법 화면을 닫고 있었다.
16. 집중 편집 표가 다른 시나리오의 개성·명품 목록을 개수만 보고 그대로 썼다.
17. 무장을 넣은 새 관문의 태수가 첫 순까지 비어 있었다.
18. 「정도」을, 「수춘」(으)로처럼 이름 뒤의 조사가 틀렸다. `josa()`가 이름의 끝소리로 맞춘다.
19. 「고친 곳」의 줄을 목록의 몇째인지로 찾았다. 그린 줄의 이름표(작업 종류와 대상)로 찾는다.
20. 하네스가 「훅이 늘 걸려 있다」고 답해 9번을 못 잡았다. 이제 게임처럼 `install()` 뒤에만 걸린 것으로 답한다.

알고 남긴 것: 「정보」 화면의 값에는 되돌리기가 없다(파일 머리라서 작업 목록에 들어가지 않음).

## 5. 검사

- **모든 자리 누르기** `tests/scenario_editor_press_checks.inl`. 돌리기: `tests/scenario_editor_panel_harness.ps1 -Press`(프로세스 셋, 약 20분), 화면 하나만은 `-Press -Page <화면 이름>`(화면 이름은 `pages[]`). 정식 회귀 경로에는 넣지 않았다(길어서). 편집기 화면을 고쳤으면 그 화면만 돌린다. 무장 화면의 성·영역·우클릭 메뉴·지역을 모두 다른 곳에 둔 채, 모든 화면의 모든 자리를 한 번씩 누른다. 확인하는 것:
  1. 숫자는 화면에 적힌 대상의 바이트만 바꾼다. 화면의 값도 바뀐다.
  2. 눌러서 아무 일도 없으면 실패다. 잠긴 자리는 이유가 나와야 한다.
  3. 되돌리면 세계의 모든 바이트와 작업 목록이 돌아온다.
  4. 저장 글을 다시 읽어 처음 지도에 적용하면 같은 세계가 된다(새 관문이 든 것은 픽스처가 대신 본다).
- **사용자가 찾은 버그의 길** `feedback_checks`·`check_base_change`(`tests/scenario_editor_panel_harness.cpp`): baseid-119~123.
- 저장·끝내기·지우기(파일을 쓰는 단추)와 지도 끌기는 하네스의 다른 검사가 본다(`run`, `siege_checks`, `preset_checks`).
- 만든 세계에서의 검사다. 게임 안 확인은 따로 적는다.

## 6. 눌러서 바뀐 것의 목록 (검사가 만듦)

`python -X utf8 tools/editor_press_table.py --doc <presses*.tsv>`가 아래 표를 다시 쓴다. 화면을 여닫기만 하는 자리는 뺐다.

<!-- presses:begin -->
| 대상 | 파일에 적히는 작업 | 자리 | 보인 화면 | 안내문의 예 |
|---|---|---|---|---|
| — | (시나리오 머리) | HFact 0x0 | info | 가상 시나리오로 저장합니다. |
| — | (시나리오 머리) | HName 0x100 | area_numbers, city, city_areas, city_numbers 외 2 | 이름을 「반동탁 연합 편집 11」로 바꿨습니다. 시나리오로 저장할 때 적용됩니다. |
| — | (시나리오 머리) | HName 0x400 | info | 설명을 바꿨습니다. 시나리오로 저장할 때 적용됩니다. |
| — | (시나리오 머리) | HRow LFacePick | info_face | 목록 초상화 1을 바꿨습니다. 「저장」하면 시나리오 목록에 보입니다. |
| — | (시나리오 머리) | 숫자칸 0x303 | info |  |
| — | areafield | 이름 옆 숫자 0x13~0x14 | city_numbers |  |
| — | basefield | 이름 옆 숫자 0x0, 0x2~0x5 | city_numbers, officers |  |
| — | basefield, cityprovince, personfield | HAct ActChangeRedo | changes | 원본 값으로 돌렸습니다. 「되돌리기」 한 번으로 취소합니다. |
| — | personcapture | HRow LCellPick | table_base_jail | 「마돈」을 「업」에 있는 「손돈군」의 포로로 보냈습니다. 섬기던 세력은 그대로 원소속으로 남습니다. 관직은 해제했습니다. |
| — | personfield | HAct ActBulkAdd | table_many | 「통솔」 +5: 무장 3명이 바뀌었습니다. |
| — | personfield | HAct ActBulkSet | table_many | 「통솔」 5: 무장 3명이 바뀌었습니다. |
| — | personfield | HAct ActBulkSub | table_many | 「통솔」 −5: 무장 3명이 바뀌었습니다. |
| — | personfield | HAct ActBulkTraitsClear | table_many | 개성 모두 비우기: 무장 3명이 바뀌었습니다. |
| — | personfield | HRow LCellPick | table_tactic_in, table_trait_in | 「조정」 넣기: 무장 2명이 바뀌었습니다. |
| — | personfree | HAct ActBulkFree | table_many | 재야로: 무장 3명이 바뀌었습니다. |
| — | personfree | HCycle LPeople | all | 「공손권」의 신분을 재야로 바꿨습니다. |
| — | personmove | HRow LCellPick | table_base | 「마돈」을 「업」(「손돈군」)에 넣었습니다. 관직은 해제했습니다. |
| 개성 | traitdef | HRow LTraitCondPick | trait_pick0 |  |
| 개성 | traitdef | HSelf 0x0, 0x2 | table_trait, trait, trait_new, trait_pick1 |  |
| 개성 | traitdef | 숫자칸 0x100, 0x102, 0x105~0x107 | table_trait, trait, trait_new, trait_pick1 |  |
| 개성 | traitname | HName 0x300 | table_trait, trait, trait_new, trait_pick0 외 1 | 개성 이름을 「용장1」로 바꿨습니다. 시나리오로 저장할 때 함께 저장됩니다. |
| 거점 | basefield | HAct ActSize1 | city, city_areas, city_numbers, menu_city 외 11 | 「진양」을 소규모 성으로 바꿨습니다. |
| 거점 | basefield | HAct ActSize2 | city, city_areas, city_numbers, menu_city 외 11 | 「진양」을 중규모 성으로 바꿨습니다. |
| 거점 | basefield | HAct ActSize3 | city, city_areas, city_numbers, menu_city 외 11 | 「진양」을 대규모 성으로 바꿨습니다. |
| 거점 | basefield | HAct ActSize4 | city, city_areas, city_numbers, menu_city 외 11 | 「진양」을 거대 성으로 바꿨습니다. |
| 거점 | basefield | 숫자칸 0x400~0x405, 0x407 | city, city_areas, city_numbers, gate 외 12 | 범위 100~9999 안으로 맞췄습니다: 9999 |
| 거점 | baseowner, rulermove | HRow LForces | owner | 「진양」을 빈 성으로 만들었습니다. 그 거점에 살던 무장은 재야가 됩니다. 군주는 먼저 「장안」으로 옮겼습니다. |
| 거점 | cityprovince | HRow LProvincePick | geo_city | 「낙양」을 유주로 옮겼습니다. 유주의 지역이점은 「교오」입니다. 유주 지역이점 조건은 성 3곳 중 3곳으로 맞췄습니다. 회남 지역이점 조건은 성 |
| 거점 | personfree | HCycle LBaseOfficers | city, city_numbers, menu_city, menu_city_kinds 외 10 | 「사마근」의 신분을 재야로 바꿨습니다. |
| 거점 | personmove | HAct ActPutGo | put_chosen | 2명을 「진양」(「마근군」)에 넣었습니다. 관직은 해제했습니다. |
| 게임 규칙 값 | cap | 숫자칸 0xa04~0xa17, 0xa1a | caps |  |
| 게임 규칙 값 | perk | 숫자칸 0x900~0x90b | info, trade |  |
| 고른 무장 | personfield | 표의 숫자 칸 0xa~0x10, 0x28~0x2a, 0x35, 0x3c~0x47 | table, table_base, table_base_jail, table_filters 외 5 | 「통솔」 33: 바꿨습니다. |
| 고른 무장 | treasure | 표의 칸 0x5, 0x7 | table_item, table_items |  |
| 관직 | postset | 숫자칸 0xc00~0xc05 | post |  |
| 관직 | posttrait | HRow LPostFxPick | post_trait | 「편장군」의 관직 효과를 지웠습니다. |
| 두 세력 | diplo | 숫자칸 0xb10~0xb11 | force_color |  |
| 명품 | treasure | HAct ActTreasureTemplate | table_item, treasure | 「청룡언월도」의 그림과 숨은 값을 썼습니다. |
| 명품 | treasure | 숫자칸 0x500~0x504 | table_item, treasure |  |
| 명품 | treasurename | HName 0x500 | table_item, treasure | 명품 이름을 「의천검1」로 바꿨습니다. |
| 명품 | treasureowner | HAct ActTreasureTake | table_item, treasure | 「의천검」을 빼앗아 「진양」 영역에 숨겼습니다. |
| 명품 | treasureowner | HRow LTreasureOwner | treasure_give | 「의천검」을 「마근」에게 주었습니다. |
| 명품 | treasuretrait | HRow LTreasureTraitPick | treasure_trait | 「의천검」의 개성을 지웠습니다. |
| 무장 | personcapture | HRow LDest | person_hold | 「마돈」을 「평원」의 포로로 두었습니다. 원소속은 「마근군」입니다. |
| 무장 | personfield | HAct ActGovFirst | person3 |  |
| 무장 | personfield | HFormBit 0x1~0xa, 0xe | person4 |  |
| 무장 | personfield | HMeritArea 0x1~0x3 | person3 |  |
| 무장 | personfield | HMeritRank 0x1~0x6 | person3 |  |
| 무장 | personfield | HMeritTroops 0x1~0x3 | person3 |  |
| 무장 | personfield | HPrinciple 0x1~0x6 | person4 |  |
| 무장 | personfield | HRow LPicker | person_tactic, person_trait | 「조정」을 넣었습니다. |
| 무장 | personfield | HRow LPolicyPick | person_policy |  |
| 무장 | personfield | 숫자칸 0x0~0x6, 0x1e~0x20, 0x2b, 0x2f, 0x32~0x3d, 0x700 | person0, person3, person4, table_one |  |
| 무장 | personfree | HAct ActFree | person3, person_dest, person_hold, person_home 외 1 | 「마돈」을 재야로 돌렸습니다. |
| 무장 | personkill | HAct ActKill | person3, person_dest, person_hold, person_home 외 1 | 「마돈」을 사망 처리했습니다. |
| 무장 | personmove | HRow LDest | person_dest | 「마돈」을 「업」(「손돈군」)으로 옮겼습니다. |
| 무장 | relation | HAct ActRelClear | person_relation | 친애 칸을 비웠습니다. |
| 무장 | relation | HRow LRelPick | person_relation | 「하후근」을 친애 목록에 넣었습니다. |
| 무장 | revive | HRow LDest | person_revive | 「손돈」을 되살려 「업」의 재야로 두었습니다. |
| 세력 | forceabsorb | HRow LForce2 | force_join | 「손돈군」을 「마근군」에 흡수시켰습니다. |
| 세력 | forcedisband | HAct ActDisband | force_one | 「손돈군」을 멸망시켰습니다. 무장은 재야가 됩니다. |
| 세력 | forceset | 숫자칸 0xb00, 0xb20 | force_color, force_one |  |
| 세력 | forceset, palette | HName 0x600 | force_color | 「손돈군」의 색을 RGB 200,30,40 (색 번호 1)로 바꿨습니다. 다른 세력과 번호가 겹쳐 빈 번호로 옮겼습니다. |
| 영역 | areabase | HRow LAreaBases | area_home | 「정도」 영역을 「업」에 붙였습니다. |
| 영역 | areabase, areakind, basecreate, basevoid | HAct ActKindGate | area_city, menu_city_kinds | 「낙양」을 관문으로 바꿨습니다. 「낙양」의 무장은 「수춘」으로, 딸린 지역은 가까운 성으로 옮겼습니다. 소속 성을 정할 지역이 4곳 있습니다.  |
| 영역 | areabase, areakind, basevoid | HAct ActKindTown | area_city, menu_city_kinds | 「낙양」을 마을로 바꿨습니다. 「낙양」의 무장은 「수춘」으로, 딸린 지역은 가까운 성으로 옮겼습니다. 소속 성을 정할 지역이 4곳 있습니다. 「 |
| 영역 | areafield | HAct ActSiegeCityOn | area_siege, area_siege_list | 「건업」의 지역 8곳을 모두 예외로 두었습니다. |
| 영역 | areafield | HAct ActSiegeOn | area_siege, area_siege_list | 「정도」 — 이제 포위점령이 일어나지 않습니다. |
| 영역 | areafield | 숫자칸 0x420~0x425 | area_city, area_gate, area_numbers, area_town 외 15 |  |
| 영역 | areakind | HAct ActKindTown | menu_port_kinds | 「소패」를 마을로 바꿨습니다. |
| 영역 | areakind, basecreate | HAct ActKindGate | area_numbers, area_place, area_town, menu_port_kinds 외 1 | 「정도」를 관문으로 바꿨습니다. |
| 영역 | areakind, basevoid | HAct ActKindTown | area_gate, menu_gate_kinds | 「사수관」을 마을로 바꿨습니다. 「사수관」의 무장은 「하비」로, 딸린 지역은 가까운 성으로 옮겼습니다. |
| 영역 | arealink | HCycle LAreaNear | area_city, area_gate, area_numbers, area_town | 「정도」 — 「호로관」 길을 끊었습니다. |
| 영역 | gateangle | 숫자칸 0x305 | area_gate |  |
| 영역 | gateturn | HAct ActGateLeft | area_gate, menu_gate | 관문을 왼쪽으로 60° 돌렸습니다. 벽과 모델이 함께 돕니다. |
| 영역 | gateturn | HAct ActGateRight | area_gate, menu_gate | 관문을 오른쪽으로 60° 돌렸습니다. 벽과 모델이 함께 돕니다. |
| 영역 | placename | HName 0x800 | area_city, area_gate, area_names, area_numbers 외 5 | 이름을 「시험1」로 바꿨습니다. |
| 전법 | tacticdef | HMask 0x1~0xe | tactic |  |
| 전법 | tacticdef | HRow LTacticKindPick | tactic_pick |  |
| 전법 | tacticdef | 숫자칸 0x200~0x207 | tactic |  |
| 지역이점 | geo | HRow LGeoPick | geo_pick | 청주의 지역이점을 「중평」에서 「교오」로 바꿨습니다. |
| 지역이점 | geo | 숫자칸 0x800~0x803 | geo |  |
| 진형 | formation | 숫자칸 0x600~0x604 | formations |  |
<!-- presses:end -->
