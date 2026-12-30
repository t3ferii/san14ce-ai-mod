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
| 8 | 시작 메뉴의 줄(편의 DLL이 `title.menu`를 물었나) | 화면을 열 때 | 메뉴에 줄이 없어 편집 화면에 들어갈 수 없음 |
| 9 | 칠한 땅의 그림(편의 DLL의 `terrain.marks`) | 화면을 열 때 | 칸의 종류만 바뀌고 땅 그림은 그대로 |
| 10 | 능력치 상한 200(편집기 DLL, 편의 DLL이 켬) | 화면을 열 때 | 숫자칸이 120에서 멈춤 |
| 11 | 개성 9칸(편집기 DLL, 편의 DLL이 켬) | 화면을 열 때 | 개성을 5칸까지만 줄 수 있음 |

8~11은 다른 DLL이 하는 일이다. 하나라도 없으면 공개판에도 `data\fail_notes.txt`에 `editor.alone menu=.. ground=.. cap=.. traits=..` 한 줄이 남는다(0 = 없음). 제보에 함께 온다.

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
| 주인 없이 두기·성 소속으로 되돌리기 (새 관문) | 그 관문 | `gatefree` | 한 번 | 땅 색 |
| 인구·치안 (영역 화면) | 고른 영역 | `areafield` | 한 번 | 이름 옆 숫자 |

### 3-5. 지형 화면

| 자리 | 바뀌는 대상 | 파일 | 되돌리기 |
|---|---|---|---|
| 지형 그림·붓 크기·어울림·붓 고르기 | 붓의 설정(게임 자료 아님) | — | — |
| 땅 칠하기: 지도 누르기·끌기 | 커서 둘레의 칸과 그 모서리 | `terrain`·`terraincorner`·`terraincell`(판정만·그림만이면 `terrainlook`) | 누름 한 번(끌기 전체) |
| 모양: 끌기 붓 다섯 | 지나간 칸(한 획에 칸마다 한 번) | `terraincorner`·`terraincell`·`terrainfine` | 누름 한 번 |
| 모양: 모양 그림·방향·막대·바닥 무늬 | 골라 둔 칸 | `terraincorner`·`terraincell`·`terrainfine`·`terrainpaint`(작은 붓은 `terraindab`) | 한 번 |
| 원작 복사: 지도 누르기 | 놓은 칸과 그 모서리 | `terrain`·`terraincorner`·`terraincell` | 누름 한 번 |
| 한 칸: 손잡이 일곱 | 고른 칸의 모서리·가운데(모서리는 이웃 칸과 함께) | `terraincorner`·`terraincell` | 손잡이마다 한 번 |

### 3-6. 자료 화면

| 화면 | 대상 | 쓰는 함수 | 파일 | 되돌리기 | 비고 |
|---|---|---|---|---|---|
| 세력: 색·작위·우호·동맹·군단·흡수·멸망 | 고른 세력(외교는 두 세력) | `step_color_slot`·`step_rank`·`step_diplo`·`live_structure` | `forceset`·`palette`·`diplo`·`corpsnew` 등 | 한 번 | 이민족 없애기·이민족 성 모두 지우기는 두 번 눌러야 함 |
| 관직 | 고른 관직 | `step_post_value`·`post_fx_pick` | `postset`·`posttrait` | 한 번 | |
| 개성 | 고른 개성 | `step_trait`·`set_trait_field` | `traitdef`·`traitname` | 한 번 | 집중 편집 안에서도 같은 화면 |
| 전법 | 고른 전법 | `step_tactic`·`set_tactic_field` | `tacticdef` | 한 번 | |
| 명품 | 고른 명품 | `step_treasure`·`give_treasure` | `treasure`·`treasurename`·`treasureowner`·`treasuretrait` | 한 번 | |
| 진형 → 육지 진형 | 고른 진형. 「+ 새 진형」은 고른 원작 진형을 베낌 | 숫자 `step_formation`, 사거리 `ActFormReach`, 「+ 새 진형」 `new_form`, 「없애기」 `drop_form` | `formation`·`shipdef`(사거리)·`formbase`·`text 15~17` | 한 번 | 새 진형 21~32의 열두 개. 없애면 그 진형을 쓰던 `forceform`·`traitform` 줄도 함께 지움 |
| 세력 → 육지 진형(`page_force_forms`) | 열린 세력의 진형 자리 열하나 | `LShipPick` → `ForceForm` | `forceform` | 한 번 | 「모두 원작대로」는 열한 자리를 함께 지움 |
| 개성 → 대장이면 → 진형(`trait_form_page`) | 열린 개성의 진형 자리 | `LShipPick` → `TraitForm` | `traitform` | 한 번 | 자리를 먼저 고르고 그 자리에 설 진형을 고름 |
| 진형 → 수군 진형(배 7종 표, `body_ships`) | 줄의 배. 아래 숫자·글은 고른 배 | 숫자 `step_formation`, 원거리·격류 단추 `ship_op_done` | `formation`·`shipdef`·`text 15~17` | 한 번 | 「처음대로」는 배 하나를 통째로. 훅을 걸지 못하면 까닭을 말하고 아무것도 바꾸지 않음 |
| 세력 → 배와 수군(`page_force_ships`) | 열린 세력의 수군육성 Lv1·Lv5·Lv10 | `LShipPick` → `ForceShip` | `forceship`·`text 18` | 한 번 | 「원작대로」는 세 단계를 함께 지움. 설명을 비우면 배 이름으로 저절로 씀 |
| 개성 → 대장이면 → 배(`trait_ship_page`) | 열린 개성 | `LShipPick` → `TraitShip` | `traitship` | 한 번 | 원작이 꺼 둔 개성이면 까닭을 말함 |
| 지역이점 | 주 → 그 주의 지역이점 하나 | `step_geo`·`LGeoPick` | `geo` | 한 번 | 성을 다른 주로 옮기면 `cityprovince`, 두 주의 필요 성 수를 다시 맞춤 |
| 교역 특전, 성·관문 수리 | 게임 전체 규칙 값 | `step_perk` | `perk` | 한 번 | |
| 규모별 상한 | 성 규모마다의 상한 | `step_cap` | `cap` | 한 번 | 화면을 열 때 훅을 검(2절) |
| 정보: 이름·소개·연도·사실·초상화 | 시나리오 머리 | `session::…` | 파일 머리 | **없음** | 바꾼 값은 저장할 때 들어감. 전에도 같았음 |
| 고친 곳 | 줄의 작업 | 원본 값으로 / 바꾼 값으로 | 그 작업 | 한 번 | 줄을 누르면 고친 화면으로 감 |
| 프리셋 | 고른 프리셋 | 값만 고침(소유·지형은 안 바꿈) | 값 작업들 | 모두 한 번 | 두 번 눌러야 지움 |
| 찾기 | 줄의 무장·거점·개성·명품 | 그 화면을 엶 | — | — | |

### 3-6-1. 개성·전법·무장 만들기와 고치기 (te1223)

| 누르는 자리 | 대상 | 남는 편집 | 되돌리기 |
|---|---|---|---|
| 「새 개성」·「새 전법」·「새 무장」 → 본뜰 것 고르기 | 스스로 찾은 빈 번호 | `traitdef`·`traitname` / `tacticdef`·`text` / `personnew`·`personfield`·`text` | 한 번 |
| 개성·전법의 언제·누구에게·무엇을·얼마나 | 열린 개성·전법 | `traitdef`(필요한 칸을 함께 채움) / `tacticdef` | 한 번 |
| 색·전법 그림 | 열린 개성·전법 | `traitdef`(색 칸) / `tacticdef`(그림 칸) | 한 번 |
| 이름·설명·열전 글자칸 | 열린 개성·전법·무장 | `traitname` 또는 `text` | 한 번 |
| 얼굴 그림판·성별·음성·능력 상한·혈통·사인 | 열린 무장 | `personfield` | 한 번 |
| 「들어 보기」 | 열린 무장의 음성 | 없음(소리만) | — |
| 「이 개성/전법/무장 지우기」(두 번 누름) | 열린 것 | 그것을 만든 편집과 그것을 부르는 편집을 함께 뺌 | 한 번 |

### 3-6-2. 그림 만들기 (audit1226-31)

| 누르는 자리 | 대상 | 남는 편집 | 되돌리기 |
|---|---|---|---|
| 새 얼굴 만들기 → 그림 고르기·붙여넣기 | 화면만(그림을 읽는다) | — | — |
| 금색 틀 끌기·휠·크게·작게·자동 맞춤, 배경색 지우기, 작은 그림의 배경 | 화면만(만들어질 모습을 다시 그린다) | — | — |
| 이 얼굴로 정하기 | 열린 무장의 얼굴. 그림 파일 세 장을 `made`에 쓴다 | `personfield` | 한 번(그림 파일은 남음) |
| 그림과 글씨 → 고르기·붙여넣기 → 정하기 | 열린 전법의 컷인 또는 글씨. 그림 파일 두 장 | `tacticdef`(그림 칸) | 한 번(그림 파일은 남음) |
| 여러 명 한꺼번에 → 줄 | 화면만(그 줄의 틀을 맞춘다) | — | — |
| 맞은 n명에게 입히기 | **이름이 맞은 무장 모두**의 얼굴. 열린 무장만 바꾸는 규칙의 예외이고, 줄마다 누구인지 보인다 | `personfield` 여러 줄 | 모두 한 번 |
| 안 쓰는 얼굴 치우기(두 번 누름) | 아무도 쓰지 않는 `made`의 그림을 `made\삭제됨`으로 옮긴다. 게임 자료는 그대로 | — | 없음(파일은 남음) |

### 3-7. 글쇠

| 글쇠 | 하는 일 |
|---|---|
| Esc | 안쪽부터 하나씩 닫음: 글자칸 → 우클릭 메뉴 → 고르기 → 상세 → 도구 → 끝내기 물음 |
| Ctrl+Z | 되돌리기 한 번(글자칸이 열려 있으면 안 함) |
| Ctrl+V | 얼굴 그림판, 전법의 「그림과 글씨」, 그림 만들기 쪽에서 복사한 그림이나 그림 파일을 붙여넣음(글자칸이 열려 있으면 안 함) |
| Ctrl+F | 찾기 |
| ↑ ↓ Tab Enter | 집중 편집에서 칸·줄 옮기기 |
| 휠 | 지도 확대, 목록 넘기기, 이름 옆 숫자와 숫자칸 위에서는 값 한 단계 |

### 3-8. 다시 설계한 화면에서 새로 생긴 자리 (edui1227)

위의 표는 그대로다. 자리만 카드로 모였고, 아래 것이 더해졌다.

| 누르는 자리 | 바뀌는 대상 | 남는 편집 | 되돌리기 |
|---|---|---|---|
| 지도와 카드의 이름 | 그 거점·영역·무장 | `placename`·`text` | 한 번 |
| 이름 옆 숫자(마을·항구의 산출·인구·치안, 관문의 산출 포함) | 그 거점, 또는 거점이 선 땅 | `basefield`·`areafield` | 한 번 |
| 내구 막대, 카드의 지금/최대 내구 | 그 성·관문 하나 | `basefield` | 한 번 |
| 집중 편집 → 성·관문·항구 | 그 줄의 거점. 고른 줄이면 고른 거점 모두 | `basefield`·`areafield`·`placename` | 모두 한 번 |
| 최근 편집 칸 | 화면만(고치던 자리로 감) | — | — |
| 무엇이든 찾기(Ctrl+F) | 화면만 | — | — |
| 무장 얼굴을 끌어 성·성 이름·세력 줄에 놓기 | 그 무장 | `personmove` 등(놓기 전에 말한다) | 한 번 |
| 세력 목록이나 세력 화면의 깃발을 끌어 성에 놓기 | 그 성 | `baseowner` | 한 번 |
| 카드의 개성·전법·명품을 끌어 다른 무장에게 놓기 | 받는 무장(명품은 옮김) | `personfield`·`treasureowner` | 한 번 |
| 개성 화면 오른쪽 → 출진 화면에 보일까: 원작대로·항상 보이기·숨기기 | 그 개성. 효과는 그대로다 | `traitshow` | 한 번 |
| 얼굴 맞추기: 틀, 모서리, 원작 창 속의 얼굴을 끌기 | 화면만. 「이 얼굴로 정하기」에서 파일을 만든다 | `personfield` | 한 번 |
| 얼굴 맞추기 → 숨쉬기: 숨쉬기 없음·숨쉬기 켬, 두 선과 점을 끌기, 선을 두 번 눌러 점 더하기, 점을 두 번 눌러 빼기, 처음 자리로 | 화면만. 「이 얼굴로 정하기」에서 그 얼굴 번호에 적는다 | `facebreath` | 한 번 |
| 모든 무장·새 무장·프리셋 → 무장 데려오기 → 시나리오 → 얼굴들 → 데려오기 | 고른 무장을 본뜬 새 무장(재야). 있던 무장은 그대로다 | `personnew`·`personfield`·`text`, 없던 개성과 전법 | 모두 한 번 |
| 개성을 넣거나 바꾸기 | 그 무장의 개성 칸이 황금·파랑·적색 차례로 저절로 선다 | `personfield` | 한 번 |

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

- **모든 자리 누르기** `tests/scenario_editor_press_checks.inl`. 돌리기: `tests/scenario_editor_panel_harness.ps1 -Press`(쪽을 여섯 갈래로 나눠 함께 돈다. 글자 대신 글자 내용으로 만든 점을 찍는다. 2026-12-28에 16분 → 3분, [CHECKS](CHECKS.md) 끝 절), 화면 하나만은 `-Press -Page <화면 이름>`(화면 이름은 `pages[]`). 정식 회귀 경로에는 넣지 않았다(길어서). 편집기 화면을 고쳤으면 그 화면만 돌린다. 무장 화면의 성·영역·우클릭 메뉴·지역을 모두 다른 곳에 둔 채, 모든 화면의 모든 자리를 한 번씩 누른다. 확인하는 것:
  1. 숫자는 화면에 적힌 대상의 바이트만 바꾼다. 화면의 값도 바뀐다.
  2. 눌러서 아무 일도 없으면 실패다. 잠긴 자리는 이유가 나와야 한다.
  3. 되돌리면 세계의 모든 바이트와 작업 목록이 돌아온다.
  4. 저장 글을 다시 읽어 처음 지도에 적용하면 같은 세계가 된다(새 관문이 든 것은 픽스처가 대신 본다).
- **섞어 누르기** `-Walk`(`tests/scenario_editor_walk_checks.inl`, te1222-52, 2026-12-23): 앞의 누름이 남긴 상태에서 이어서 누른다. 화면 단추·목록·숫자 입력·오른쪽 메뉴·지도 누르기와 끌기·Esc·되돌리기를 무작위로 섞고, 한 줄(60~130번)이 끝나면 ① 규칙 감사(`scenario_editor_audit.h`)에 새로 틀린 것이 없는지 ② 저장 글이 그대로 다시 읽히는지 ③ 모두 되돌리면 처음과 바이트가 같은지 ④ 새 게임이 같은 세계를 만드는지 본다. 실패하면 꼭 필요한 누름만 남을 때까지 줄여서 적는다(씨앗이 같으면 다시 나온다). 보통 검사는 처음 10줄을 매번 돈다. 원작 시나리오 위의 큰 편집은 엔진 쪽 `San14Headless/tools_editor/sessions.py`가, 그 편집들을 다른 시나리오에 프리셋으로 얹는 조합은 `presets.py`가 본다. 파일로 저장·끝내기, 게임 화면 그리기, 새 관문의 새 게임 적용은 여기서 보지 않는다.
- **극한 시험** (`tests/scenario_editor_stress_checks.inl`·`_storage_checks.inl`·`_file_faults.inl`, edui1227-35, 2026-12-27): 하니스를 직접 켠다. `h.exe <글꼴> <그림> stress <씨앗> <줄 수> <줄마다 조작> <초> <크기 0~2> <0 보통, 1 한도까지 참>`은 끌기·휠·글쇠·창 크기·뗌 놓침을 진짜 창 처리기로 섞는다. `saving`은 저장의 모든 파일 호출을 하나씩 실패시킨다. `broken <씨앗> <초>`는 깨진 파일을 읽힌다. 등록 검사는 셋을 짧게 돌린다.
- **사용자가 찾은 버그의 길** `feedback_checks`·`check_base_change`(`tests/scenario_editor_panel_harness.cpp`): baseid-119~123.
- 저장·끝내기·지우기(파일을 쓰는 단추)와 지도 끌기는 하네스의 다른 검사가 본다(`run`, `siege_checks`, `preset_checks`).
- 만든 세계에서의 검사다. 게임 안 확인은 따로 적는다.

## 6. 눌러서 바뀐 것의 목록 (검사가 만듦)

`python -X utf8 tools/editor_press_table.py --doc <presses*.tsv>`가 아래 표를 다시 쓴다. 화면을 여닫기만 하는 자리는 뺐다.

<!-- presses:begin -->
| 대상 | 파일에 적히는 작업 | 자리 | 보인 화면 | 안내문의 예 |
|---|---|---|---|---|
| — | (시나리오 머리) | HFact 0x0 | info | 가상 시나리오로 저장합니다. |
| — | (시나리오 머리) | HName 0x100 | all, city, city_areas, city_numbers 외 10 | 이름을 「반동탁 연합 편집 11」로 바꿨습니다. 시나리오로 저장할 때 적용됩니다. |
| — | (시나리오 머리) | HName 0x400 | info | 설명을 바꿨습니다. 시나리오로 저장할 때 적용됩니다. |
| — | (시나리오 머리) | HRow LFacePick | info_face | 목록 초상화 1을 바꿨습니다. 「저장」하면 시나리오 목록에 보입니다. |
| — | (시나리오 머리) | 숫자칸 0x303 | info |  |
| — | basefield, cityprovince | HAct ActChangeRedo | changes | 원본 값으로 돌렸습니다. 「되돌리기」 한 번으로 취소합니다. |
| — | bookplace | HAct ActSearchRescue | search_books | 1곳을 가까운 땅으로 옮겼습니다. 「되돌리기」 한 번으로 취소합니다. |
| — | bookplace, scenic, treasureowner | HAct ActSearchRescue | q_table_books, q_table_scenic, search | 12곳을 가까운 땅으로 옮겼습니다. 「되돌리기」 한 번으로 취소합니다. |
| — | forceform, formation, formbase, formface, formmatch, shipdef, text, traitform | HAct ActFaceTableAll | form_match_many, form_match_set | 진형 13개에 추천값을 넣었습니다. |
| — | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFacePlainAll | form_face_set | 모든 진형의 앞·옆·뒤를 원작과 같게 했습니다. |
| — | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceTableAll | form_all_force, form_all_trait, form_big, form_big_edit 외 22 | 진형 111개에 추천값을 넣었습니다. |
| — | forceform, formation, formbase, shipdef, text, traitform | HFormUse 0x423 | form_all_force | 「손돈군」에서 「새 어린」을 뺐습니다. 원작의 「방원」을 씁니다. |
| — | forceform, formation, formbase, shipdef, text, traitform | HFormUse 0xb23 | form_all_trait | 「용장」에서 「새 어린」을 뺐습니다. 세력에 정한 것이 없으면 원작 진형을 씁니다. |
| — | forceform, formation, formbase, shipdef, text, traitform | HName 0xd01 | form_start | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| — | forceform, formation, formbase, shipdef, text, traitform | HName 0xd02 | form_start | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| — | forceform, formation, formbase, shipdef, text, traitform | HName 0xd61 | form_start_many | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| — | forceform, formation, formbase, shipdef, text, traitform | HName 0xd62 | form_start_many | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| — | formface | HAct ActFaceTableAll | form_face, form_face_ship, form_face_side, form_land 외 8 | 진형 11개에 추천값을 넣었습니다. |
| — | numbertag, personfield, personnew, tacticdef, text, traitdef, traitname | HAct ActGuestGo | person_guests | 「데려올 곳」의 무장 2명이 「진양」에 재야로 들어왔습니다. |
| — | numbertag, personfield, personnew, text | HAct ActGuestGo | person_guests_many | 「많은 곳」의 무장 2명이 「진양」에 재야로 들어왔습니다. |
| — | personcapture | HRow LCellPick | table_base_jail | 「마돈」을 「업」에 있는 「손돈군」의 포로로 보냈습니다. 섬기던 세력은 그대로 원소속으로 남습니다. 관직은 해제했습니다. |
| — | personfield | HAct ActBulkAdd | table_many | 「통솔」 +5: 무장 3명이 바뀌었습니다. |
| — | personfield | HAct ActBulkSet | table_many | 「통솔」 5: 무장 3명이 바뀌었습니다. |
| — | personfield | HAct ActBulkSub | table_many | 「통솔」 −5: 무장 3명이 바뀌었습니다. |
| — | personfield | HAct ActBulkTraitsClear | table_many | 개성 모두 비우기: 무장 3명이 바뀌었습니다. |
| — | personfield | HRow LCellPick | table_tactic_in, table_trait_in | 「조정」 넣기: 무장 2명이 바뀌었습니다. |
| — | personfree | HAct ActBulkFree | table_many | 재야로: 무장 3명이 바뀌었습니다. |
| — | personfree | HCycle LPeople | all | 「공손권」의 신분을 재야로 바꿨습니다. |
| — | personmove | HRow LCellPick | table_base | 「마돈」을 「업」(「손돈군」)에 넣었습니다. 관직은 해제했습니다. |
| — | policydef, text | HAct ActPolicyNew | policies | 새 정책을 만들었습니다. 이름과 효과를 정한 뒤 「무장에게 주기」를 누르세요. |
| — | scenic | HAct ActSearchRescue | search_scenic | 10곳을 가까운 땅으로 옮겼습니다. 「되돌리기」 한 번으로 취소합니다. |
| — | scenic | HRow LScenic | q_here_scenic | 「거용관1」을 「정도」 땅에 놓았습니다. |
| — | terraincell, terraincorner | HAct ActEqualForm | ground_shape_height |  |
| — | terraincell, terraincorner | HAct ActKeepForm | ground_shape_height |  |
| — | terraincell, terraincorner | HShape 0x0 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x1 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x10 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x11 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x2 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x3 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x4 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x5 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x6 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x7 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x8 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0x9 | ground_shape |  |
| — | terraincell, terraincorner | HShape 0xa | ground_shape |  |
| — | terraincell, terraincorner | HShape 0xb | ground_shape |  |
| — | terraincell, terraincorner | HShape 0xc | ground_shape |  |
| — | terraincell, terraincorner | HShape 0xd | ground_shape |  |
| — | terraincell, terraincorner | HShape 0xe | ground_shape |  |
| — | terraincell, terraincorner | HShape 0xf | ground_shape |  |
| — | terraincell, terraincorner | HSlide 0x1 | ground_shape_height |  |
| — | terraincell, terraincorner | HSlide 0x4 | ground_cell |  |
| — | terraincell, terraincorner | 숫자칸 0x311, 0x314 | ground_cell, ground_shape_height |  |
| — | terraincell, terraincorner, terrainfine | HSlide 0x2 | ground_shape_height |  |
| — | terraincell, terraincorner, terrainfine | HSlide 0x3 | ground_shape_height |  |
| — | terrainoption | HAct ActPadsTurn | ground_shape_height | 옮긴 거점 자리 자동 평탄화를 껐습니다. 지금은 새로 세우거나 옮긴 거점이 없어서 지도에서 바뀐 곳은 없습니다. |
| — | treasureowner | HAct ActSearchRescue | search_items | 1곳을 가까운 땅으로 옮겼습니다. 「되돌리기」 한 번으로 취소합니다. |
| — | treasureowner | HRow LHideAll | q_here_item | 「적토마」를 「정도」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다. |
| — | yearshift | 숫자칸 0x307 | info |  |
| 개성 | forceform, formation, formbase, personfield, shipdef, text, traitform | HRow LGivePick | form_who | 「하후근」에게 「용장」을 주었습니다. 「방원」 진형도 켰습니다. |
| 개성 | forceform, formation, formbase, shipdef, text, traitform | HRow LShipPick | trait_form_many, trait_form_new, trait_form_pick | 「용장」 무장이 이끄는 부대는 「어린」 대신 「새 어린」을 씁니다. |
| 개성 | personfield | HRow LGivePick | q_give_held, q_give_trait | 「하후근」에게 「용장」을 주었습니다. |
| 개성 | personfield, traitdef | HAct ActColor0+1 | table_trait, trait, trait_full, trait_pick1 |  |
| 개성 | personfield, traitdef | HAct ActColor0+2 | table_trait, trait, trait_full, trait_pick1 |  |
| 개성 | personfield, traitdef | HAct ActColorLast | table_trait, trait, trait_full, trait_pick1 |  |
| 개성 | personfield, traitdef, traitname | HRow LCopyPick | q_made_trait, q_make_trait | 새 개성 #354을 만들었습니다. 이름과 효과를 정하고 아래 「무장에게 주기」를 누르세요. |
| 개성 | personfield, traitname | HName 0x300 | trait_full | 개성 이름을 「용장1」로 바꿨습니다. 시나리오로 저장할 때 함께 저장됩니다. |
| 개성 | text | HName 0xa01 | table_trait, trait, trait_full, trait_full_new 외 2 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 개성 | traitdef | HAct ActColor0+1 | trait_full_new, trait_new |  |
| 개성 | traitdef | HAct ActColor0+2 | trait_full_new, trait_new |  |
| 개성 | traitdef | HAct ActColorLast | trait_full_new, trait_new |  |
| 개성 | traitdef | HAct ActTraitFlag0 | trait_full |  |
| 개성 | traitdef | HAct ActTraitFlag0+1 | trait_full |  |
| 개성 | traitdef | HAct ActTraitFlag0+2 | trait_full |  |
| 개성 | traitdef | HAct ActTraitFlag0+3 | trait_full |  |
| 개성 | traitdef | HAct ActTraitFlag4 | trait_full |  |
| 개성 | traitdef | HRow LTraitCondPick | trait_pick0 |  |
| 개성 | traitdef | HSelf 0x0, 0x2 | trait_full |  |
| 개성 | traitdef | 숫자칸 0x100, 0x102, 0x105~0x107 | table_trait, trait, trait_full, trait_full_new 외 1 |  |
| 개성 | traitdef, traitname | HRow LCopyPick | trait_copy | 새 개성 #355을 만들었습니다. 이름과 효과를 정하고 아래 「무장에게 주기」를 누르세요. |
| 개성 | traitname | HName 0x300 | table_trait, trait, trait_full_new, trait_new 외 1 | 개성 이름을 「용장1」로 바꿨습니다. 시나리오로 저장할 때 함께 저장됩니다. |
| 개성 | traitship | HRow LShipPick | trait_ship | 「용장」 무장이 이끄는 부대는 언제나 「주가」를 탑니다. |
| 개성 | traitshow | HAct ActSortie0+1 | table_trait, trait, trait_full, trait_full_new 외 1 | 「용장」의 이름이 이제 출진 화면에 나옵니다. |
| 개성 | traitshow | HAct ActSortieLast | table_trait, trait, trait_full, trait_full_new 외 1 | 「용장」의 이름이 이제 출진 화면에 나오지 않습니다. 효과는 그대로 납니다. |
| 거점 | basefield | HAct ActSize1 | city, city_areas, city_numbers, find 외 23 | 「진양」을 소규모 성으로 바꿨습니다. |
| 거점 | basefield | HAct ActSize2 | city, city_areas, city_numbers, find 외 23 | 「진양」을 중규모 성으로 바꿨습니다. |
| 거점 | basefield | HAct ActSize3 | city, city_areas, city_numbers, find 외 23 | 「진양」을 대규모 성으로 바꿨습니다. |
| 거점 | basefield | HAct ActSize4 | city, city_areas, city_numbers, find 외 23 | 「진양」을 거대 성으로 바꿨습니다. |
| 거점 | basefield | HAct ActWallFull | gate |  |
| 거점 | basefield | HWall 0x3 | city, find, menu_city, menu_city_found 외 19 |  |
| 거점 | basefield | HWall 0x35 | gate |  |
| 거점 | basefield | HWall 0x4 | city_areas |  |
| 거점 | basefield | HWall 0x5 | city_numbers |  |
| 거점 | basefield | HWall 0x7f | newcity, newcity_areas |  |
| 거점 | basefield | 이름 옆 숫자 0x0, 0x2~0x5 | city_numbers, newcity, officers |  |
| 거점 | basefield | 숫자칸 0x400~0x405, 0x407 | city, city_areas, city_numbers, find 외 24 | 범위 0~2000 안으로 맞췄습니다: 2000 |
| 거점 | baseowner, rulermove | HRow LForces | owner | 「진양」을 빈 성으로 만들었습니다. 그 거점에 살던 무장은 재야가 됩니다. 군주는 먼저 「장안」으로 옮겼습니다. |
| 거점 | cityprovince | HRow LProvincePick | geo_city | 「낙양」을 「유주」로 옮겼습니다. 지역이점은 「교오」입니다. 유주 지역이점 조건은 성 3곳 중 3곳으로 맞췄습니다. 회남 지역이점 조건은 성 2 |
| 거점 | personfree | HCycle LBaseOfficers | city, city_numbers, find, menu_city 외 21 | 「사마근」의 신분을 재야로 바꿨습니다. |
| 거점 | personmove | HAct ActPutGo | put_chosen | 2명을 「진양」(「마근군」)에 넣었습니다. 관직은 해제했습니다. |
| 게임 규칙 값 | cap | 숫자칸 0xa04~0xa17, 0xa1a | caps |  |
| 게임 규칙 값 | perk | 숫자칸 0x900~0x90b | info, trade |  |
| 고른 무장 | personfield | 표의 숫자 칸 0xa~0x10, 0x28~0x2a, 0x35, 0x3c~0x47 | table, table_base, table_base_jail, table_filters 외 5 | 「통솔」 33: 바꿨습니다. |
| 고른 무장 | scenicfound | 표의 칸 0xf | q_table_scenic, q_table_scenic1 | 게임을 시작할 때 이미 발견되어 지도에 보입니다. 찾은 상은 아무도 받지 않습니다. |
| 고른 무장 | treasure | 표의 칸 0x5, 0x7 | q_table_hidden, table_item, table_items |  |
| 관직 | postset | 숫자칸 0xc00~0xc05 | post |  |
| 관직 | posttrait | HRow LPostFxPick | post_trait | 「편장군」의 관직 효과를 지웠습니다. |
| 두 세력 | diplo | 숫자칸 0xb10~0xb11 | force_color |  |
| 명승지 | scenic | HAct ActScenicLook0 | q_table_scenic1, scenic, scenic_lost, scenic_put | 모습을 「절」로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicLook0+1 | q_table_scenic1, scenic, scenic_lost, scenic_put | 모습을 「큰 산」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicLook0+2 | q_table_scenic1, scenic, scenic_lost, scenic_put | 모습을 「푸른 산」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicLook0+3 | q_table_scenic1, scenic, scenic_lost, scenic_put | 모습을 「옛 관문」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicLook0+4 | q_table_scenic1, scenic, scenic_lost, scenic_put | 모습을 「옛 성터」로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicLook0+5 | q_table_scenic1, scenic, scenic_lost, scenic_put | 모습을 「유적」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicLook0+6 | q_table_scenic1, scenic, scenic_lost, scenic_put | 모습을 「누각」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicLookLast | q_table_scenic1, scenic, scenic_lost, scenic_put | 모습을 「물가」로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicOut | q_table_scenic1, scenic, scenic_put | 「공묘7」을 이 시나리오에서 뺐습니다. 다시 넣으려면 자리를 고르세요. |
| 명승지 | scenic | HAct ActScenicPicture0 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「장성」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+1 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「태산」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+10 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「산」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+11 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「폭포·계곡」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+12 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「협곡·강」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+13 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「호수·바다」로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+14 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「절」로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+15 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「누각·잔도」로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+16 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「옛 성」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+17 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「유적」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+18 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「무덤」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+2 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「공묘」로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+3 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「황학루」로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+4 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「병마용」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+5 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「황산」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+6 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「도강언」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+7 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「황룡」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+8 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「석림」으로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPicture0+9 | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「큰 폭포」로 바꿨습니다. |
| 명승지 | scenic | HAct ActScenicPictureLast | q_table_scenic1, scenic, scenic_lost, scenic_put | 설명 창 그림을 「높은 대」로 바꿨습니다. |
| 명승지 | scenic | HRow LLandPick | q_land_scenic | 「공묘7」을 「업」 땅에 놓았습니다. |
| 명승지 | scenicfound | HAct ActScenicFound | q_table_scenic1, scenic, scenic_lost, scenic_put | 게임을 시작할 때 이미 발견되어 지도에 보입니다. 찾은 상은 아무도 받지 않습니다. |
| 명승지 | text | HName 0xa0e | q_table_scenic1, scenic, scenic_lost, scenic_put | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 명품 | treasure | HAct ActTreasureTemplate | table_item, treasure | 「청룡언월도」의 그림과 숨은 값을 썼습니다. |
| 명품 | treasure | 숫자칸 0x500~0x504, 0x506 | table_item, treasure |  |
| 명품 | treasurename | HName 0x500 | table_item, treasure | 명품 이름을 「의천검1」로 바꿨습니다. |
| 명품 | treasureowner | HAct ActHideHere | q_give | 「맹덕신서」를 「낙양」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다. |
| 명품 | treasureowner | HAct ActTreasureTake | table_item, treasure | 「의천검」을 빼앗아 「진양」 영역에 숨겼습니다. |
| 명품 | treasureowner | HRow LItemTo | q_give | 「맹덕신서」를 「조근」에게 주었습니다. |
| 명품 | treasureowner | HRow LLandPick | q_land_item, q_land_treasure | 「맹덕신서」를 「평원」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다. |
| 명품 | treasureowner | HRow LTreasureOwner | q_table_hidden, treasure_give | 「의천검」을 「마근」에게 주었습니다. |
| 명품 | treasuretrait | HRow LTreasureTraitPick | treasure_trait | 「의천검」의 개성을 지웠습니다. |
| 무장 | facebreath, personfield | HAct ActPicAll | picture_many | 무장 1명에게 얼굴을 입혔습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. (추가 그림 5/1000) |
| 무장 | facebreath, personfield | HAct ActPicDone | picture_fit, picture_fit_empty, picture_fit_small | 얼굴을 만들어 「마돈」에게 입혔습니다. 「다시 맞추기」로 언제든 고칩니다. (추가 그림 4/1000) |
| 무장 | personcapture | HRow LDest | person_hold | 「마돈」을 「평원」의 포로로 두었습니다. 원소속은 「마근군」입니다. |
| 무장 | personfield | HAct ActDeath1 | person0, table_one |  |
| 무장 | personfield | HAct ActFemale | person5, person_voice, picture_worn |  |
| 무장 | personfield | HAct ActGovFirst | person3 |  |
| 무장 | personfield | HAct ActPicDone | picture_again_large | 「마돈」의 얼굴을 다시 맞췄습니다. 「되돌리기」를 누르면 바로 전 얼굴로 돌아갑니다. (추가 그림 5/1000) |
| 무장 | personfield | HAct ActPickClear | person_trait | 칸을 비웠습니다. |
| 무장 | personfield | HFaceCell 0x1f3e | picture_made | 얼굴을 바꿨습니다. 마음에 들면 「닫기」를 누르세요. |
| 무장 | personfield | HFormBit 0x1~0xa, 0xe | person4 |  |
| 무장 | personfield | HMeritArea 0x1~0x3 | person3 |  |
| 무장 | personfield | HMeritRank 0x1~0x6 | person3 |  |
| 무장 | personfield | HMeritTroops 0x1~0x3 | person3 |  |
| 무장 | personfield | HPrinciple 0x0~0x3, 0x5~0x6 | person4 |  |
| 무장 | personfield | HRow LPicker | person_tactic, person_trait | 「조정」을 넣었습니다. 개성은 황금, 청, 적 순서로 놓입니다. |
| 무장 | personfield | HRow LPolicyPick | person_policy |  |
| 무장 | personfield | 숫자칸 0x0~0x6, 0x1e~0x20, 0x2b, 0x2f, 0x32~0x3d, 0x42~0x47 | person0, person1, person3, person4 외 4 |  |
| 무장 | personfield, personnew, text | HAct ActMakePerson | person_make | 새 무장 「신무장1」을 만들었습니다. 이름은 맨 위의 칸에서 언제든 고칩니다. |
| 무장 | personfield, text | HName 0xa04 | picture_worn | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 무장 | personfield, text | HName 0xa05 | picture_worn | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 무장 | personfield, text | HName 0xa06 | picture_worn | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 무장 | personfield, text | HName 0xa07 | picture_worn | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 무장 | personfield, traitdef, traitname | HAct ActMakeOwn | person_trait | 새 개성을 만들어 「마돈」에게 주었습니다. 이름과 효과를 정하고 「완료」를 누르세요. |
| 무장 | personfree | HAct ActFree | person3 | 「마돈」을 재야로 돌렸습니다. |
| 무장 | personkill | HAct ActKill | person3 | 「마돈」을 사망 처리했습니다. |
| 무장 | personmove | HRow LDest | person_dest | 「마돈」을 「업」(「손돈군」)으로 옮겼습니다. |
| 무장 | relation | HAct ActRelClear | person_relation | 친애 칸을 비웠습니다. |
| 무장 | relation | HRow LRelPick | person_relation | 「하후근」을 친애 목록에 넣었습니다. |
| 무장 | revive | HRow LDest | person_revive | 「손돈」을 되살려 「업」의 재야로 두었습니다. |
| 무장 | text | HName 0xa04 | person5, person_voice | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 무장 | text | HName 0xa05 | force_home, person0, person1, person2 외 17 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 무장 | text | HName 0xa06 | force_home, person0, person1, person2 외 17 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 무장 | text | HName 0xa07 | person0, person1, person2, person3 외 16 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 무장 | treasureowner | HRow LPersonItem | q_person_item | 「적토마」를 빼앗아 「평원」 영역에 숨겼습니다. |
| 세력 | basefield | HAct ActSupply0 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+1 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+10 | force_supply | 성 6곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+11 | force_supply | 성 6곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+12 | force_supply | 성 6곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+13 | force_supply | 성 6곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+2 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+3 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+4 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+5 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+6 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+7 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+8 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupply0+9 | force_supply | 성 4곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | basefield | HAct ActSupplyLast | force_supply | 성 6곳을 바꿨습니다. 「되돌리기」 한 번으로 모두 돌아옵니다. |
| 세력 | councilrule | 숫자칸 0x1030~0x1034, 0x1038~0x103c | force_council |  |
| 세력 | flagletter | HName 0xb00 | force_home | 깃발 글자를 「1」로 바꿨습니다. |
| 세력 | forceabsorb | HRow LForce2 | force_join | 「손돈군」을 「마근군」에 흡수시켰습니다. |
| 세력 | forcedisband | HAct ActDisband | force_home | 「손돈군」을 멸망시켰습니다. 무장은 재야가 됩니다. |
| 세력 | forceform, formation, formbase, shipdef, text, traitform | HAct ActForceFormPlain | force_forms | 「손돈군」이 원작의 진형을 씁니다. |
| 세력 | forceform, formation, formbase, shipdef, text, traitform | HRow LShipPick | force_form_many, force_form_pick | 「손돈군」은 「어린」 대신 「새 어린」을 씁니다. |
| 세력 | forceset | HAct ActFortuneOn | force_leaders | 「손돈군」은 천시를 받고 시작합니다. |
| 세력 | forceset | HRow LForcePick | force_adviser, force_kingdom, force_seat | 「손돈군」의 국호를 「위」로 정했습니다. |
| 세력 | forceset | HRow LStudy | force_plans |  |
| 세력 | forceset | 숫자칸 0xb00, 0xb20, 0x1000, 0x1003 | force_books, force_color, force_leaders, force_plans |  |
| 세력 | forceset, palette | HName 0x600 | force_color | 「손돈군」의 색을 RGB 200,30,40 (색 번호 1)로 바꿨습니다. 다른 세력과 번호가 겹쳐 빈 번호로 옮겼습니다. |
| 세력 | forceship | HRow LShipPick | force_ship_first, force_ship_pick | 「손돈군」은 수군육성 Lv5부터 「주가」를 탑니다. |
| 세력 | rulerset | HRow LForcePick | force_ruler | 「제갈권」이 새 군주가 되었습니다. |
| 세력 | text | HAct ActKingdomNew | force_kingdoms | 새 국호를 만들었습니다. 아래 「이름」을 눌러 3자까지 쓰세요. |
| 세력 | text | HName 0xa12 | force_ships | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 영역 | areabase | HRow LAreaBases | area_home | 「정도」 영역을 「업」에 붙였습니다. |
| 영역 | areabase, areakind, basecreate, basevoid | HAct ActKindGate | area_city, menu_city_kinds, menu_newcity_kinds, newcity_area | 「정도」를 관문으로 바꿨습니다. 「정도」의 무장은 「진양」으로, 딸린 지역은 가까운 성으로 옮겼습니다. |
| 영역 | areabase, areakind, basevoid | HAct ActKindTown | area_city, menu_city_kinds, menu_newcity_kinds, newcity_area | 「정도」를 마을로 바꿨습니다. 「정도」의 무장은 「진양」으로, 딸린 지역은 가까운 성으로 옮겼습니다. |
| 영역 | areafield | HAct ActAreaCopy | city_areas | 「하비」의 모든 지역을 같은 인구·치안·건설 상한·상업·농업·병영 기준으로 맞췄습니다. |
| 영역 | areafield | HAct ActSiegeCityOn | area_siege, area_siege_list | 「건업」의 지역 8곳을 모두 예외로 두었습니다. |
| 영역 | areafield | HAct ActSiegeOn | area_siege, area_siege_list | 「정도」 — 이제 포위점령이 일어나지 않습니다. |
| 영역 | areafield | 이름 옆 숫자 0x10, 0x13~0x15 | city_numbers, newcity |  |
| 영역 | areafield | 숫자칸 0x420~0x425 | area_city, area_gate, area_town, city 외 28 |  |
| 영역 | areakind | HAct ActKindTown | menu_port_kinds | 「소패」를 마을로 바꿨습니다. |
| 영역 | areakind, basecreate | HAct ActKindGate | area_place, area_town, menu_port_kinds, menu_town_kinds | 「정도」를 관문으로 바꿨습니다. |
| 영역 | areakind, basevoid | HAct ActKindTown | area_gate, menu_gate_kinds | 「사수관」을 마을로 바꿨습니다. 「사수관」의 무장은 「하비」로, 딸린 지역은 가까운 성으로 옮겼습니다. |
| 영역 | arealink | HCycle LAreaNear | area_city, area_gate, area_town, newcity_area | 「정도」 — 「호로관」 두 지역을 잇는 인접선을 끊었습니다. 지도의 연결선이 없어집니다. |
| 영역 | areaneutral | HAct ActAreaNeutral | area_town | 「정도」를 무소속으로 두었습니다. 새 게임에서 주인 없이 시작하고, 부대로 점령한 세력의 땅이 됩니다. |
| 영역 | areaneutral | HAct ActCityNeutral | area_city | 「낙양」에 딸린 마을·항구 3곳을 무소속으로 두었습니다. 새 게임에서 주인 없이 시작합니다. |
| 영역 | gateangle | 숫자칸 0x305 | area_gate |  |
| 영역 | gateturn | HAct ActGateLeft | area_gate, menu_gate | 관문을 왼쪽으로 60° 돌렸습니다. 벽과 모델이 함께 돕니다. |
| 영역 | gateturn | HAct ActGateRight | area_gate, menu_gate | 관문을 오른쪽으로 60° 돌렸습니다. 벽과 모델이 함께 돕니다. |
| 영역 | placename | HName 0x800 | area_city, area_gate, area_names, area_town 외 29 | 이름을 「시험1」로 바꿨습니다. |
| 전법 | personfield | HRow LGivePick | q_give_tactic | 「하후근」에게 「화시」를 주었습니다. |
| 전법 | personfield, tacticdef | HAct ActPicDone | picture_words | 글씨를 넣었습니다. 시나리오를 저장하면 공유 파일에 함께 들어갑니다. (추가 그림 3/1000) |
| 전법 | personfield, tacticdef, text | HRow LCopyPick | q_made_tactic, q_make_tactic | 새 전법을 만들었습니다. 이름과 효과를 정하고 아래 「무장에게 주기」를 누르세요. |
| 전법 | tacticdef | HAct ActAbility1 | tactic_full |  |
| 전법 | tacticdef | HAct ActAbility2 | tactic_full |  |
| 전법 | tacticdef | HAct ActAllForms | q_table_tactic, tactic |  |
| 전법 | tacticdef | HAct ActFamily0+1 | tactic_full |  |
| 전법 | tacticdef | HAct ActFamily0+2 | tactic_full |  |
| 전법 | tacticdef | HAct ActFamily0+3 | tactic_full |  |
| 전법 | tacticdef | HAct ActFamily0+5 | tactic_full |  |
| 전법 | tacticdef | HAct ActFamily0+6 | tactic_full |  |
| 전법 | tacticdef | HAct ActFamily0+7 | tactic_full |  |
| 전법 | tacticdef | HAct ActFamilyLast | tactic_full |  |
| 전법 | tacticdef | HAct ActLetterName | q_look, q_table_look, tactic_look |  |
| 전법 | tacticdef | HAct ActLetterOwn | q_look, q_table_look |  |
| 전법 | tacticdef | HAct ActPicDone | picture_cut | 컷인 그림을 넣었습니다. 시나리오를 저장하면 공유 파일에 함께 들어갑니다. (추가 그림 2/1000) |
| 전법 | tacticdef | HAct ActSiegeTactic | q_table_tactic, tactic, tactic_full |  |
| 전법 | tacticdef | HMask 0x1~0xe | tactic_full |  |
| 전법 | tacticdef | HPick 0x281 | q_table_tactic, tactic |  |
| 전법 | tacticdef | HRow LLookPick | q_look_cut, q_look_icon, q_look_letter |  |
| 전법 | tacticdef | HRow LTacticKindPick | tactic_pick |  |
| 전법 | tacticdef | 숫자칸 0x200~0x207, 0x20a | q_table_tactic, tactic, tactic_full |  |
| 전법 | tacticdef, text | HRow LCopyPick | tactic_copy | 새 전법을 만들었습니다. 이름과 효과를 정하고 아래 「무장에게 주기」를 누르세요. |
| 전법 | text | HName 0xa02 | q_table_tactic, tactic, tactic_full | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 전법 | text | HName 0xa03 | q_table_tactic, tactic | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 전법서 | bookplace | HAct ActBookClear0 | q_book_put, q_here_book_full, q_table_book, search_book | 「돌격의 서」의 1번 자리를 비웠습니다. |
| 전법서 | bookplace | HAct ActBookClear0+1 | q_book_put, q_here_book_full, q_table_book, search_book | 「돌격의 서」의 2번 자리를 비웠습니다. |
| 전법서 | bookplace | HAct ActBookClear0+2 | q_book_put, q_here_book_full, q_table_book, search_book | 「돌격의 서」의 3번 자리를 비웠습니다. |
| 전법서 | bookplace | HAct ActBookClear0+3 | q_book_put, q_here_book_full, q_table_book, search_book | 「돌격의 서」의 4번 자리를 비웠습니다. |
| 전법서 | bookplace | HAct ActBookClearLast | q_book_put, q_here_book_full, q_table_book, search_book | 「돌격의 서」의 5번 자리를 비웠습니다. |
| 전법서 | bookplace | HAct ActBookPut0 | q_here_book_full | 「돌격의 서」를 「정도」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다. |
| 전법서 | bookplace | HAct ActBookPut0+1 | q_here_book_full | 「돌격의 서」를 「정도」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다. |
| 전법서 | bookplace | HAct ActBookPut0+2 | q_here_book_full | 「돌격의 서」를 「정도」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다. |
| 전법서 | bookplace | HAct ActBookPut0+3 | q_here_book_full | 「돌격의 서」를 「정도」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다. |
| 전법서 | bookplace | HAct ActBookPutLast | q_here_book_full | 「돌격의 서」를 「정도」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다. |
| 전법서 | bookplace | HRow LLandPick | q_land_book, q_table_land | 「돌격의 서」를 「업」에 숨겼습니다. 이 지역에서 탐색하면 나옵니다. |
| 정책 | personfield | HRow LForcePick | policy_give | 「유근」의 정책을 뺐습니다. |
| 정책 | policydef | HAct ActPolicyRow0 | policy | 분야를 바꿨습니다. 이 정책으로 시정에 있던 무장은 자리에서 빠집니다. |
| 정책 | policydef | HAct ActPolicyRow0+2 | policy | 분야를 바꿨습니다. 이 정책으로 시정에 있던 무장은 자리에서 빠집니다. |
| 정책 | policydef | HAct ActPolicyRow0+3 | policy | 분야를 바꿨습니다. 이 정책으로 시정에 있던 무장은 자리에서 빠집니다. |
| 정책 | policydef | HAct ActPolicyRowLast | policy | 분야를 바꿨습니다. 이 정책으로 시정에 있던 무장은 자리에서 빠집니다. |
| 정책 | policydef | HRow LForcePick | policy_fx_pick |  |
| 정책 | policydef | 숫자칸 0x1001 | policy |  |
| 정책 | policytrait | HRow LForcePick | policy_trait |  |
| 정책 | text | HName 0xa09 | policy | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 정책 | text | HName 0xa0a | policy | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 정책 효과 | policylevel | 숫자칸 0x1010~0x1019 | policy_fx |  |
| 주 | text | HName 0xa0b | geo | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 주의 | principledef | 숫자칸 0x1020~0x1029 | ways |  |
| 지역이점 | geo | HRow LGeoPick | geo_pick | 청주의 지역이점을 「중평」에서 「교오」로 바꿨습니다. |
| 지역이점 | geo | 숫자칸 0x800~0x803 | geo |  |
| 지역이점 | text | HName 0xa0c | geo | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+1 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격하지 않습니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+10 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+11 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+12 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+13 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+14 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+15 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+16 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+17 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+18 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+19 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+2 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격하지 않습니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+20 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+21 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+22 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+23 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+24 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+25 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+26 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+27 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+28 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+29 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+3 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격하지 않습니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+30 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+31 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+32 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+33 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+34 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+4 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격하지 않습니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+5 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격하지 않습니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+6 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+7 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+8 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCell0+9 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceCellLast | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 이 칸을 공격합니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFacePlain | form_face_set | 「새 어린」의 앞·옆·뒤를 원작과 같게 했습니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HAct ActFaceTable | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」에 추천값을 넣었습니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HFormUse 0x423 | form_face_set | 「손돈군」에서 「새 어린」을 뺐습니다. 원작의 「방원」을 씁니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | HFormUse 0xb23 | form_face_set | 「용장」에서 「새 어린」을 뺐습니다. 세력에 정한 것이 없으면 원작 진형을 씁니다. |
| 진형 | forceform, formation, formbase, formface, shipdef, text, traitform | 숫자칸 0x4400~0x4401 | form_many, form_many_last, form_own, form_own_reach 외 2 | 「새 어린」이 옆에서 맞을 때의 피해를 101%로 정했습니다. |
| 진형 | forceform, formation, formbase, formmatch, shipdef, text, traitform | HAct ActFormRapid | form_match_set | 「거북선」이 격류를 지나가지 못합니다. |
| 진형 | forceform, formation, formbase, formmatch, shipdef, text, traitform | HAct ActFormReachTo0+1 | form_match_many | 「새 어린」의 사거리를 2칸으로 정했습니다. |
| 진형 | forceform, formation, formbase, formmatch, shipdef, text, traitform | HAct ActFormReachToLast | form_match_many | 「새 어린」의 사거리를 3칸으로 정했습니다. |
| 진형 | forceform, formation, formbase, formmatch, shipdef, text, traitform | HAct ActMatchPlain | form_match_many, form_match_set | 「거북선」이 「새 어린」을 칠 때의 피해를 원작대로 돌렸습니다. |
| 진형 | forceform, formation, formbase, formmatch, shipdef, text, traitform | HAct ActMatchPlainAll | form_match_many, form_match_set | 「거북선」의 상성을 모두 지웠습니다. |
| 진형 | forceform, formation, formbase, formmatch, shipdef, text, traitform | 숫자칸 0x401c~0x401e, 0x4080~0x4082, 0x40a8~0x40aa, 0x42a8~0x42aa | form_big_edit, form_match_many, form_match_set, form_match_takes | 「거북선」이 「새 어린」을 칠 때의 피해를 바꿨습니다. |
| 진형 | forceform, formation, formbase, personfield, shipdef, text, traitform | HAct ActFormGiveDo | form_give_move, form_give_trait_to | 「용장」 개성은 「방원」 대신 「새 안행」을 씁니다. 무장 47명의 「방원」 진형도 켰습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitdef, traitform, traitname | HAct ActFormGiveDo | form_give_new | 「새 안행」 개성은 「사이」 대신 「새 안행」을 씁니다. 이제 이 개성을 가질 무장을 누르세요. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActFormDrop | form_give_trait_to, form_many, form_many_last, form_match_many 외 2 | 「새 어린」을 지웠습니다. 이 진형을 쓰던 자리는 원작 진형으로 돌아갑니다. 「되돌리기」로 되살립니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActFormGiveDo | form_give_force | 「손돈군」의 부대는 「방원」 대신 「새 안행」을 씁니다. 지금은 이 진형을 배운 무장이 없습니다. 무장의 「진형」에서 켜 주세요. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActFormReachTo0 | form_many, form_own_reach | 「새 안행」의 사거리를 1칸으로 정했습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActFormReachTo0+1 | form_many, form_many_last, form_own, form_own_reach 외 3 | 「새 어린」의 사거리를 2칸으로 정했습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActFormReachToLast | form_many_last, form_own, form_shape, form_shape_end 외 1 | 「새 어린」의 사거리를 3칸으로 정했습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActFormationReset | form_give_force, form_give_new, form_give_trait, form_give_trait_to 외 2 | 「새 안행」을 처음 값으로 돌렸습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActPicDone | form_picture | 「새 어린」의 그림을 넣었습니다. 시나리오를 저장하면 공유 파일에 함께 들어갑니다. (추가 그림 6/1000) |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+1 | form_shape | 「새 어린」 부대가 「개마무사」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+10 | form_shape | 「새 어린」 부대가 「승병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+11 | form_shape | 「새 어린」 부대가 「의병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+12 | form_shape | 「새 어린」 부대가 「조총병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+13 | form_shape | 「새 어린」 부대가 「기마무사」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+14 | form_shape | 「새 어린」 부대가 「절강병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+15 | form_shape | 「새 어린」 부대가 「호표기」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+16 | form_shape, form_shape_end | 「새 학익」 부대가 「백마의종」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+17 | form_shape, form_shape_end | 「새 학익」 부대가 「대극사」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+18 | form_shape, form_shape_end | 「새 학익」 부대가 「함진영」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+19 | form_shape, form_shape_end | 「새 학익」 부대가 「강족 낙타병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+2 | form_shape | 「새 어린」 부대가 「백제 중기병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+20 | form_shape_end | 「새 학익」 부대가 「원융노병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+21 | form_shape_end | 「새 학익」 부대가 「백이병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+22 | form_shape_end | 「새 학익」 부대가 「무당비군」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+23 | form_shape_end | 「새 학익」 부대가 「해번병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+24 | form_shape_end | 「새 학익」 부대가 「등갑병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+25 | form_shape_end | 「새 학익」 부대가 「맹수 부대」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+26 | form_shape_end | 「새 학익」 부대가 「황건 역사」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+27 | form_shape_end | 「새 학익」 부대가 「벽력거」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+28 | form_shape_end | 「새 학익」 부대가 「목우유마」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+3 | form_shape | 「새 어린」 부대가 「노당」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+30 | form_shape_end | 「새 학익」 부대가 「조선 장군」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+31 | form_shape_end | 「새 학익」 부대가 「조선 기마 궁수」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+4 | form_shape | 「새 어린」 부대가 「코끼리병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+5 | form_shape | 「새 어린」 부대가 「검차」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+6 | form_shape | 「새 어린」 부대가 「몽골 궁기병」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+7 | form_shape | 「새 어린」 부대가 「화차」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+8 | form_shape | 「새 어린」 부대가 「대완구」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShape0+9 | form_shape | 「새 어린」 부대가 「팽배수」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HAct ActShapeLast | form_shape_end | 「새 학익」 부대가 「홍의장군」 모습으로 보입니다. 그림도 함께 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x10 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x101 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x102 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x103 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x104 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x105 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x106 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x107 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x108 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x109 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x10a | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x10b | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x10c | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x10d | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x10e | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x10f | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x11 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x110 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x111 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x112 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x113 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x114 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x115 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x116 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x117 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x118 | form_mark | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x119 | form_mark, form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x11a | form_mark, form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x11b | form_mark, form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x11c | form_mark, form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x11d | form_mark, form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x11e | form_mark, form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x11f | form_mark, form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x12 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x120 | form_mark, form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x2 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x3 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x4 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x5 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x6 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x7 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x8 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0x9 | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0xa | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0xb | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0xc | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0xd | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0xe | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormMark 0xf | form_mark_low | 「새 어린」의 그림을 바꿨습니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormUse 0x423 | form_files, form_match_takes, form_own | 「손돈군」에서 「새 어린」을 뺐습니다. 원작의 「방원」을 씁니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HFormUse 0xb23 | form_files, form_match_takes, form_own | 「용장」에서 「새 어린」을 뺐습니다. 세력에 정한 것이 없으면 원작 진형을 씁니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HName 0xa0f | form_many, form_many_last, form_own, form_shape 외 1 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HName 0xa10 | form_many, form_many_last, form_own, form_own_reach 외 2 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HName 0xa11 | form_many, form_many_last, form_own, form_own_reach 외 2 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HName 0xd15 | form_files, form_match_takes, form_own, form_picture 외 2 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | HName 0xd16 | form_own_reach | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | forceform, formation, formbase, shipdef, text, traitform | 숫자칸 0x600~0x604 | form_many, form_many_last, form_own, form_own_reach 외 2 |  |
| 진형 | formation | 숫자칸 0x600~0x604 | form_land, formations, ship_new, ships 외 2 |  |
| 진형 | formation, formbase, shipdef, text | HAct ActFormDrop | form_mark, form_match_takes, form_own, form_picture 외 2 | 「새 어린」을 지웠습니다. 이 진형을 쓰던 자리는 원작 진형으로 돌아갑니다. 「되돌리기」로 되살립니다. |
| 진형 | formation, formbase, shipdef, text | HName 0xd01 | form_face_side, formations | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | formation, formbase, shipdef, text | HName 0xd03 | form_face | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | formation, formbase, shipdef, text | HName 0xd05 | form_land, form_match | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | formface | HAct ActFaceCell0+1 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격하지 않습니다. |
| 진형 | formface | HAct ActFaceCell0+10 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+11 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+12 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+13 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+14 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+15 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+16 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+17 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+18 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+19 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+2 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격하지 않습니다. |
| 진형 | formface | HAct ActFaceCell0+20 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+21 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+22 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+23 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+24 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+25 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+26 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+27 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+28 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+29 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+3 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격하지 않습니다. |
| 진형 | formface | HAct ActFaceCell0+30 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+31 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+32 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+33 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+34 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+4 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격하지 않습니다. |
| 진형 | formface | HAct ActFaceCell0+5 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격하지 않습니다. |
| 진형 | formface | HAct ActFaceCell0+6 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+7 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+8 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCell0+9 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceCellLast | form_land, formations, ship_new, ships 외 2 | 「거북선」이 이 칸을 공격합니다. |
| 진형 | formface | HAct ActFaceTable | form_face_side, form_land, form_match, formations 외 2 | 「학익」에 추천값을 넣었습니다. |
| 진형 | formface | 숫자칸 0x4400~0x4401 | form_land, formations, ship_new, ships 외 2 | 「거북선」이 옆에서 맞을 때의 피해를 101%로 정했습니다. |
| 진형 | formmatch | 숫자칸 0x4018~0x401a | form_match | 「학익」이 「안행」을 칠 때의 피해를 바꿨습니다. |
| 진형 | shipdef | HAct ActFormRapid | form_face_ship, ship_give_force, ship_new, ships 외 2 | 「거북선」이 격류를 지나가지 못합니다. |
| 진형 | shipdef | HAct ActFormReachTo0 | ship_new, ships, ships_reach_two | 「판옥선」의 사거리를 1칸으로 정했습니다. |
| 진형 | shipdef | HAct ActFormReachTo0+1 | ships_first, ships_reach_two | 「거북선」의 사거리를 2칸으로 정했습니다. |
| 진형 | shipdef | HAct ActFormReachToLast | ship_new, ships, ships_first | 「거북선」의 사거리를 3칸으로 정했습니다. |
| 진형 | text | HName 0xa0f | form_land, formations, ship_new, ships 외 2 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | text | HName 0xa10 | form_land, formations, ship_new, ships 외 2 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | text | HName 0xa11 | form_land, formations, ship_new, ships 외 2 | 글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다. |
| 진형 | traitship | HAct ActFormGiveDo | ship_give_trait | 「용장」 개성은 물에서 언제나 「거북선」을 씁니다. |
<!-- presses:end -->
