# 추가 개성·진형 상성·추가 전법 인계 (2026-12-27, traits1227)

받는 세션: 「시나리오 편집기」. 보낸 가지: `wt/traits` (작업 폴더 `C:\SAN14Dev\AI_TacticsMod_wt_traits`).

사용자 원문:

> 잘연결되는거 확인했으면 편집기세션에 인계해 문서화해서

> 메인 HEAD가 b04b6eba로 바뀌었고 v18.8.7-local771이 설치됐습니다. 설치하기 전에 이 HEAD를 병합하고, 번호는 설치 직전에 CURRENT.md를 보고 local772 이후로 정하세요.

앞선 요청의 원문은 `development/USER_REQUESTS.md`의 traits1227-1~7 줄에 있다. 조사와 근거는 [TRAIT_TACTIC_FORMATION_RESEARCH](TRAIT_TACTIC_FORMATION_RESEARCH.md)에 있다.

## 1. 한눈에

| 부분 | 엔진(패키지) | 편집기 화면·파일·세이브 | 시험 | 설치 |
|---|---|---|---|---|
| 추가 개성 356~1355 | 끝 | 끝 | 원작 기계어, 진짜 DLL, 화면 모의 | local774 |
| 진형 상성표 | 끝(편집기 DLL이 훅을 가짐) | 끝 | 원작 기계어, 진짜 DLL | local774 |
| 추가 전법 256~1255 | 끝 | 끝(2026-12-28, 5-6절) | 원작 기계어, 진짜 DLL, 화면 모의(6절) | 엔진은 local774, 화면은 local776 |

- 실게임에서는 아무것도 확인하지 않았다. 전부 모의 시험과 원작 기계어 비교다.
- 전법의 스위치 `[scenario_editor] extra_tactics`는 설치기 기본값이 **1**이다(2026-12-28, 전법 화면이 들어감).

## 2. 가지와 설치

- `wt/traits`에는 메인 `b04b6eba`(local771), 메인 `39d865ee`(더빙 문서), `wt/edui` `cf078873`(edui1227-35)이 병합되어 있다. `wt/edui`에서 `git merge wt/traits`를 하면 그 뒤에 바뀐 것만 충돌한다.
- 병합에서 손으로 푼 곳은 두 군데다. 되돌리기 코드를 더 고칠 때 둘 다 살린다.
  - `struct Undo`: 편집 목록을 통째로 되살리는 `ListBefore`(edui1227-35)와 `PersonKept.cells`(추가 개성 칸).
  - `watch_locked`: 값 바뀜 확인 `value==last`(edui1227-35)와 `learn_extra_traits`·`refresh_extra_rows`(추가 개성).
- `wt/troops`(부대 모양, 새 진형 21~120)와는 합치지 않았다. 편집기 세션이 `wt/edui`에서 합친다. 그때 맞출 것:
  - 상성의 번호 칸 `match_b`: `kind<<6`은 64번부터 틀린다. `kind<<8`로 넓힌다. 자리: `scenario_form_rules.h` 28 129, `scenario_editor_model.h` 694 3987, `scenario_editor_presets.inl` 171, `tests/bench/form_matchup.py` 42, `form_extremes.py` 10 56 65 79, `tests/scenario_editor_extreme_checks.inl` 139. `formmatch` 줄은 설치된 적이 없어 옛 파일과의 호환은 필요 없다.
  - `scenario_form_rules.h`의 `WornMost`, `trait[]`, `trait_land[]`, `list_worn`, `trait_has_form`은 `LastTrait`(1355)를 살린다. `leader_form`의 `found`는 `wt/troops`의 배열을 살린다.
- **공개 관문.** 사용자 규칙은 「완성 전 코드는 공개판에서 뺀다」이다. 전법은 만드는 화면이 없으면 완성이 아니다. 그래서 둘 가운데 하나를 한다.
  1. 5절을 끝낸 뒤 메인에 병합하고 공개한다(권하는 길).
  2. 개성과 상성을 먼저 공개해야 하면, `src/package_extra_traits.cpp`의 전법 줄을 `#ifndef NO_RUNTIME_LOG`로 감싸고 `tools/prepare_public_release.py`에 표식 검사를 더한다. 설치기의 전법 줄도 함께 숨긴다. 이때 배포판 실행대의 `extra_tactics`와 `host_services` 시험은 건너뛰게 한다.
- 로컬 설치는 지금 상태로 해도 된다. 전법 줄은 꺼져 있어서 원작 그대로다.
- 설치 번호는 설치 직전에 메인의 `development/CURRENT.md`를 보고 **local772 이후**로 정한다. 그때의 메인 HEAD를 다시 병합한다.
- 주소표(`src/game_addresses_data.inl`)와 `ModFeatures`가 바뀌었다. 그래서 **거의 모든 DLL이 다르다**. `tools/local_install.ps1 -CheckOnly -Gui`가 끝에 찍는 `modules to install:` 목록을 그대로 쓴다. 새 패키지 `SAN14F_extra_traits`가 목록에 있어야 한다.
- `installer_map.json`이 바뀌었으므로 `-Gui`가 꼭 필요하다.
- Host의 서비스 표 128칸(표가 차서 `features.state`·`combat.reach`가 거절되던 결함의 고침)은 local770에 이미 들어 있다. 새 서비스 `tactics.extra`·`editor.matchup`이 거절되지 않는지는 게임 기록에 `host_service_full`이 없는 것으로 본다.

## 3. 파일

| 하는 일 | 파일 |
|---|---|
| 패키지 | `src/package_extra_traits.cpp`(줄 두 개: `extra_traits`, `extra_tactics`. 서로 필요로 하지 않음) |
| 개성 엔진 | `src/extra_traits.h`, `src/extra_trait_places.h`, `src/extra_trait_*.inl`, `src/native_extra_traits.inl` |
| 전법 엔진 | `src/extra_tactics.h`(규칙과 중계 코드), `src/extra_tactic_places.h`, `src/extra_tactic_{branches,numbers,limits,calls,loops}.inl`(생성 파일), `src/native_extra_tactics.inl`(훅과 서비스) |
| 고칠 자리를 뽑는 도구 | `tools/extra_trait_sites.py`, `tools/extra_tactic_sites.py`(`--apply`로 `.inl`을 다시 씀) |
| 계약과 읽기 도우미 | `src/service_contracts.h`(`traits.extra`, `tactics.extra`), `src/host_links.h` |
| 편집기 쪽 개성 | `src/scenario_extra_traits.h`, `scenario_editor_dll.cpp`의 `extra_link` |
| 편집기 쪽 상성 | `formmatch` 줄(`OpKind::FormMatch=94`), 서비스 `editor.matchup` v1 |
| 시험 | `tests/extra_traits_fixture.cpp`, `tests/extra_tactics_fixture.cpp`, `tools/extra_trait_bench.py`, `tools/extra_tactic_bench.py`, `tests/bench/{extra_traits,extra_trait_extremes,extra_tactics,form_matchup,form_extremes}.py` |

## 4. 전법 엔진이 하는 일

**원칙.** 원작의 전법 표(201칸)와 세이브는 바꾸지 않는다. 무장 칸(`+0x130`, 10칸)과 부대 칸(`+0x1D`, 3칸)은 1바이트라서 늘 원작 번호(바탕)를 담는다. 그 옆의 추가 칸 `{바탕, 우리 번호}`가 진짜 전법을 가리킨다. 추가 칸은 원작 칸이 아직 그 바탕을 담고 있을 때만 센다.

- 번호: 1~200 원작, 201~255 아무도 쓰지 않음, **256~1255 우리 것**.
- 모드를 지우거나 스위치를 끄면 그 무장은 바탕이 된 원작 전법을 쓴다. 세이브는 그대로 열린다.
- 우리 전법의 기록은 원작 기록(0x90바이트)의 사본이고 `+0x70`의 암호화 벡터가 비어 있다. 벡터가 비면 원작의 읽기 함수가 모두 평문 바이트를 읽는다(원작 200개 × 질문 14가지 = 2,800건이 같음). 그래서 **우리 전법은 평문 바이트만 쓰면 된다**.
- 원작이 부대를 만들 때(`2D4C80`) 우리 번호가 부대 칸으로 저절로 넘어간다. 전법서로 배울 때(`1F18E0`)도 칸을 옮기고 정렬한다.
- 훅 156곳을 모두 걸지 못하면 하나도 걸지 않는다. 그때 `ready()`는 0이고 원작 그대로다. 개성 줄은 영향을 받지 않는다.

**서비스 `tactics.extra` v1** (`San14ExtraTacticsV1`). 편집기는 `host_links::extra_tactics()`로만 받는다. 답이 `nullptr`이면 스위치가 꺼졌거나 패키지가 없는 것이다.

| 멤버 | 뜻 |
|---|---|
| `first`, `last` | 256, 1255 |
| `rows`, `people`, `row_cells` | 무장 번호 × 16칸. 0~9만 쓴다 |
| `army_rows`, `armies`, `army_cells` | 부대 자리(1~500) × 4칸. 0~2만 쓴다 |
| `objects`, `object_size` | 번호 256부터의 기록, 0x90바이트씩 |
| `bases` | 번호 → 바탕(1~200). 0이면 만든 적이 없는 번호 |
| `clear()` | 모두 비운다. 새 게임·불러오기의 맨 앞에서 부른다 |
| `make(번호, 바탕)` | 바탕의 **지금** 기록을 복사한다. 바탕 0이면 비운다. 범위 밖이면 0을 답한다 |

읽기 도우미(`src/host_links.h`): `officer_tactic(무장, 칸)`, `troop_tactic(부대, 자리, 칸)`, `extra_tactic(번호)`(기록), `extra_tactic_number(기록)`, `tactic_base(번호)`.

**개성과 다른 점 두 가지.** 편집기 쪽을 개성의 본보기대로 만들 때 이 둘을 놓치기 쉽다.

1. 전법에는 바탕이 0인 것이 없다. 원작의 1바이트 칸이 0이면 빈칸이기 때문이다. 빈손에서 만든 전법도 바탕 1~200 하나를 꼭 정한다.
2. 무장은 게임 중에 전법을 배우고, 원작이 그때 칸의 순서를 바꾼다. 그래서 세이브를 불러올 때 편집 줄만 보고 칸을 되살릴 수 없다. 세이브 옆의 표식에 「누가 어느 칸에 무엇을 갖고 있나」를 적어야 한다(5-3절).

## 5. 전법의 편집기 쪽 (만들기 전에 쓴 설계. 만든 결과는 5-6절)

아래는 설계 제안이다. 개성 쪽(`src/scenario_extra_traits.h`, `extra_link`)이 같은 틀의 완성본이니 옆에 놓고 옮긴다. 줄 번호는 이 가지의 커밋 `c47451a3` 기준이다.

### 5-1. 자료

- `src/scenario_editor_model.h`: `MaxTactic=200`(179)은 원작의 한도로 남기고, 우리 번호를 포함하는 한도를 따로 둔다. 거점 전법(도시 `+0x48`)과 전법서(`+0x52`)는 **원작 번호만** 담는다. 여기에는 `MaxTactic`을 그대로 쓴다(385, `scenario_editor_ui.inl` 1631~1633).
- `trait_room`처럼 `tactic_room`을 두고, 무장의 열 칸을 `TacticRow`로 읽고 쓴다. 무장 번호 자리의 바이트를 직접 읽는 곳을 모두 이 함수로 바꾼다.
- 새 필드 `TacticFieldBase`(번호 18, `TacticFields`는 19). 우리 번호에만 쓰고 값은 1~200이다. 원작이 비워 둔 번호(27~30, 174, 184~200)는 바탕으로 쓰지 않는다.
- 바탕은 고른 본에서 정한다: 원작이면 그 번호, 우리 전법이면 그 전법의 바탕, 비워 둔 번호면 그 모양의 원작 번호, 그것도 없으면 1.
- `spare_tactic(번호)`는 우리 번호에 참을 답한다. `own_shape(우리 번호)`는 바탕의 답과 같다.
- `tactics::write`(`scenario_editor_dll.cpp`)는 우리 번호이면 평문 바이트만 쓴다. 암호화 벡터를 만들지 않는다.
- **바탕이 「꺼진」 원작이면 무장의 열 칸이 날아간다.** `226DB0`은 무장의 칸에 꺼진 전법(`+0x44`의 비트 1이 0이고 전법서에도 없음)이 하나라도 있으면 열 칸을 모두 1로 바꾼다. 새 게임, 불러오기, **전략턴의 한 단계(`42AE20`)**에서 돈다. 무장 4101~4200과 5101~5200은 건너뛴다. 원작의 101~135번과 170~183번은 **처음부터 꺼져 있다**. 이 번호를 복사하는 일은 흔하다. 규칙은 다음과 같다.
  1. 우리 전법을 가진 무장이 있으면 그 바탕도 「준 것」으로 센다. `given_by`가 바탕의 `tactic[]`을 켜면 `open_locked`가 새 게임·불러오기·편집 때 바탕을 연다. 개성은 이미 이렇게 한다(`given_by`의 `stored_trait` 줄).
  2. 플레이어가 그 원작을 직접 껐으면(`tactic_said`) 열지 않는다. 이때만 바탕을 켜져 있는 원작(같은 분류의 첫 번호, 없으면 1)으로 옮긴다: 기록의 바이트를 남겨 두고 `make(번호, 새 바탕)`을 부른 뒤 바이트를 다시 쓴다. 그다음 가진 무장의 칸을 다시 적는다. 개성의 `sync_extra_traits`와 `refresh_extra_rows`가 본보기다.
  3. 전법서가 바탕을 지켜 주던 경우가 있다(136~139번). 전법서의 전법이 바뀌면 1을 다시 본다.
  - 무장 칸에 0을 담고 추가 칸을 `{0, 우리 번호}`로 적어도 엔진은 센다(6절). 그러나 쓰지 않는다. 게임 중에 전법을 배우면 원작이 그 칸에 바탕 번호를 다시 적는다.
  - 이 맞춤은 **편집하는 그 순간과 되돌리는 그 순간**에 한다. 다음 프레임으로 미루면 되돌리기가 옛 칸을 남긴다(개성에서 실제로 난 결함).

### 5-2. 화면과 파일

**먼저 볼 것: 개성에 이미 있는 코드의 짝.** 아래 자리는 무장의 바이트를 통째로 옮기거나 추가 칸을 다룬다. 전법 이름으로 찾으면 나오지 않는다. 하나라도 짝이 없으면 되돌리기, 묶음 편집, 세이브가 칸을 잃거나 다른 전법에 잇는다.

| 자리(`src/scenario_editor_dll.cpp`) | 개성이 하는 일 | 전법이 할 일 |
|---|---|---|
| 509 | 되돌리기용 사본에 추가 칸(`extra_cells`)을 넣음 | 전법의 추가 칸도 넣음 |
| 1784~1815 `extra_link` | 새 게임·불러오기의 맨 앞에서 서비스를 받고 비움, 다시 채움 | `tactics.extra`로 같은 일. 부대 칸은 표식에서(5-3절) |
| 2036 `fixdefs::restore` | 새 게임과 불러오기의 맨 앞에서, 편집이 없는 판에서도 `extra_link::reset()`으로 비움 | 같은 자리에서 전법도 `clear()` |
| 2148~2167 `open_locked`, `watch_locked` | 준 원작을 열고, 바뀔 때마다 칸을 맞춤 | 5-1절의 바탕 규칙 |
| 2614~2631 | 바탕이나 켬/끔을 바꾸는 편집 뒤에 칸을 맞춤 | `TacticFieldBase`, `TacticFieldUsable`에서 같은 일 |
| 3372 `before_the_tail` | 개성 칸은 건드리지 않음(우리 번호가 바이트에 없음) | 전법 칸(`FieldTactic`~)도 같은 까닭으로 빼야 함. **지금은 빠져 있지 않음** |
| 3419, 3741 `PersonKept.cells` | 여러 무장 편집의 사본과 되돌리기 | 전법 칸의 사본을 더함 |
| 3598 | 「모두 바꾸기」 묶음의 사본 | 같음 |
| 3684 `undo_last`의 `Follow` | 되돌리기가 끝나는 모든 길에서 칸을 맞춤 | 같음 |
| 4386 `hook_load` | 편집 줄에서 개성 칸을 되살림 | 표식에서 되살림. 원작의 정리(`226DB0`)는 `hook_load`가 끝난 뒤에 돌므로, 바탕을 여는 일도 여기서 끝내야 함 |
| 4406~4420 `hook_save` | (할 일 없음) | 표식에 `TacticHeld`를 적음 |
| `scenario_editor_people_pages.inl` 401, 480 | 무장 바꾸기의 사본, 만든 개성 지우기 | 전법 칸의 사본, 만든 전법 지우기 |

**그다음: 전법을 이름으로 다루는 자리.**

| 파일(`src/`) | 줄 |
|---|---|
| `scenario_editor_model.h` | 179 212~214 240~274 357 380 385 506~531 554 605 622 685 752 1769 1860~1909 2247~2265 2663 2843 3539 3544 3909 3974 4003 |
| `scenario_editor_people.h` | 87~115 146 183 184 194 |
| `scenario_editor_people_pages.inl` | 44 263~361 380~383 422~441 482~486 684~750 813~845 |
| `scenario_editor_dll.cpp` | 996 1842 1843 1984 2038 2150 2298 3442 3550 3551 |
| `scenario_editor_ui.inl` | 104 394 1336~1340 1631 1633 1735 1736 1894 2083~2109 2810~2860 3748 4117~4129 4317 4318 4352 5111 5371~5388 |
| `scenario_editor_table.inl` | 57 58 62 116 122 130 161 193 475~500 577 640~701 |
| `scenario_editor_tactic_art.inl` | 11 31 32 56~79 101 113~115 |
| `scenario_guests.h`, `scenario_import.h`, `scenario_seat.h`, `scenario_share.h` | 26~170 / 88 99 187~196 / 69 109~138 / 102 |
| 그 밖 | `cards` 86, `drag` 61 68 106 107, `force_page` 254, `guest_page` 69 78 137, `make` 21~173, `people_hooks` 146 149, `person_card` 119~122, `picture_many` 113, `picture_page` 191 206, `presets` 19 82 165 168 305, `recent` 30 56 232, `screen` 1270~1272, `shelf` 44 64 |

- 그림: `scenario_editor_tactic_art.inl`은 기록 주소를 원작 표로 나눠 번호를 얻는다. 우리 기록이면 `host_links::extra_tactic_number`를 먼저 묻는다. 우리 번호의 그림이 없으면 바탕의 그림을 쓴다. `restore`가 `tactic_looks`·`tactic_arts`를 `MaxTactic+1`개만 지우는 것도 함께 넓힌다.
- 원작 화면의 「모든 전법」 목록에는 우리 전법이 나오지 않는다. 무장이 가진 전법으로는 나온다.
- 200개가 넘는 목록: 고르기 창은 개성(1,100개)에서 쓰는 창을 그대로 쓴다.

### 5-3. 세이브

- 표식에만 적는 줄을 하나 만든다. 예: `TacticHeld=95`, a = 무장 번호 또는 `0x10000 + 부대 자리`, b = 칸, c = 우리 번호. `UnitShip=87`·`ForceReborn=88`이 표식에만 적는 줄의 본보기다(`scenario_editor_model.h` 363 549 690 2639, `scenario_editor_people.h` 127, `scenario_editor_presets.inl` 160, `scenario_ship_model.h` 75~98).
- `hook_save`에서 지금의 칸을 읽어 적고, `hook_load`에서 원작 칸이 그 전법의 바탕을 담고 있을 때만 되돌린다. 모드 없이 이어 하다가 전법을 배워 칸이 바뀐 세이브를 이렇게 가린다.
- 시나리오 파일·공유·가져오기에는 이 줄이 들어가지 않는다.
- 표식에 없는 것은 **추측하지 않는다**. 바탕이 같은 무장이 여럿이면 틀린 사람이 받는다. 못 찾으면 바탕 전법으로 둔다.
- 새 게임은 편집 줄(무장의 전법 칸)로 채운다. 부대 칸은 게임이 부대를 만들 때 저절로 찬다.

### 5-4. 꼭 돌릴 시험

- 번호: 빈칸, 1, 200, 201, 255, 256, 1255, 1256.
- 1,000개를 모두 만든 상태. 한 무장의 열 칸이 모두 우리 전법인 상태. 같은 전법이 두 칸에 든 상태.
- 전법서로 배워서 칸이 밀린 뒤의 저장과 불러오기. 저장과 불러오기를 여러 번.
- 처음부터 꺼진 원작(101, 135, 170, 183)과 전법서로만 켜진 원작(136)을 복사해 무장에게 준 뒤 새 게임, 불러오기, 전략턴 한 번. 열 칸이 1이 되면 안 된다.
- 바탕인 원작 전법을 끄고 켜기, 그 되돌리기.
- 추가 전법을 쓰는 판을 하다가 시작 화면으로 나가 편집이 없는 시나리오로 새 게임(앞 판의 칸이 남으면 안 된다). 그 사이에 스위치를 껐다 켜기.
- 스위치를 끈 채 새 게임과 불러오기.
- 무작위 편집을 하고 모두 되돌려 처음과 비교(`tests/scenario_editor_walk_checks.inl`). 개성에서는 이 시험이 결함을 가장 많이 찾았다.

### 5-5. 편집기 밖에서 전법을 번호로 읽는 곳

우리 전법을 바탕의 번호로 보여 줄 뿐 고장은 나지 않는다. 이름까지 맞추려면 `host_links`의 도우미로 바꾼다.

`native_trait_hover.inl`(77 110), `trait_hover_profile.h`, `native_tactic_priority.inl`(34 95 122~137 220), `tactic_priority_profile.h`, `tactic_memory_store.h`(1바이트로 저장), `native_tactic_memory_save.inl`(23), `native_tactic_priority_grid.inl`(177 925), `native_drag_learn.inl`(28 37), `native_officer_filter.inl`(409), `native_sortie.inl`(296 354 470), `native_tactic_rate.inl`(44~51), 서비스 `editor.texts`의 `tactic(1..200)`.

### 5-6. 만든 것 (2026-12-28, 「시나리오 편집기」 세션)

- 자료: `src/scenario_extra_tactics.h`(번호, 바탕, 칸, 비우기), `src/scenario_editor_model.h`(`TacticFieldBase`, `TacticHeld`, `next_tactic`, `free_tactic`), `src/scenario_editor_people.h`(표식의 줄 만들기와 되살리기), `src/scenario_editor_dll.cpp`의 `extra_link`.
- 번호 순서: 빈 22칸 → 256~1255. 고유 전법의 사본은 고유 모양이 있는 빈 칸(174, 184~200) → 256~1255 → 27~30. 「거점에서도 쓰기」를 켜면 22칸에서만 고른다.
- 화면: 전법 목록·고르기 창·표에 「모든 전법/원작 전법/새 전법」, 「쉽게」에 「바탕」 줄, 「자세히」에 「바탕 전법」 단추. 거점 전법 고르기에는 원작 번호만 나오고 까닭이 적힌다.
- 표식: `TacticHeld`는 세이브 표식에만 있다. 패키지 없이 저장하면 불러올 때 읽은 줄 가운데 아직 맞는 것을 다시 적는다.
- 툴팁(`trait_hover_profile.h`)은 우리 전법을 안다. 5-5절의 나머지 자리는 바탕의 이름과 번호로 본다. 고장은 없다.
- 시험: `tests/scenario_editor_tactic_checks.inl`(번호의 끝, 열 칸, 꺼진 바탕, 저장과 불러오기, 공유, 새 판 따라가기), `tests/scenario_editor_tactic_round.inl`(화면에서 만들고 주고 지우고 되돌리기, 무작위 140걸음 24번, 저장 50번, 1,000개). 1,000개일 때 화면 한 번 다시 그리기 평균 10~15 ms, 불러오기 15 ms.

## 6. 시험 결과

원작 실행대는 원작 기계어에 우리 코드를 얹고, 같은 질문의 답과 바뀐 메모리를 원작만 돌린 것과 비교한다. 게임을 켜서 본 것이 아니다.

| 시험 | 결과 |
|---|---|
| `tools/extra_tactic_bench.py` 우리 전법 없음 / 같은 사본 / 다른 바탕 | 12,046건씩 세 번, 모두 같음. 전법이 든 공격 72번, 배우기 40번, 부대 만들기 60번, 전법 명령 86번이 들어 있음 |
| 같은 도구 `edge`(번호 -1, 0, 1, 199~201, 255~257, 1254~1256, 32767, 65535, 65792, 0x7FFFFFFF, 한 무장의 열 칸이 모두 우리 것) | 1,313건 모두 맞음 |
| 같은 도구 `bases`(원작 200개를 모두 바탕으로, 「아무도 못 씀」 비트를 뒤집어서, 칸에 0을 담아서) | 1,600건 모두 맞음 |
| 같은 도구 `--without`(고친 자리를 하나씩 뺌) | 15곳 가운데 14곳에서 실패함(시험이 고장을 잡음). 남은 `22BE09`는 우리 기록이 지나지 않는 길이라 통과가 맞음(디스어셈블리로 확인) |
| `tests/extra_tactics_fixture.cpp` | 40,998개 확인, 실패 0 |
| `tests/bench/extra_tactics.py` 진짜 DLL, 진단판과 배포판 | 통과. 원작 200개의 사본, 범위 밖 거절 11가지, 열 칸, 셋 고르기, 부대 만들기, 원작 저장·불러오기 함수, 비우기 |
| 개성 줄과 전법 줄을 함께 켬 | 자리 299곳이 모두 걸리고 두 시험 모두 통과 |
| `tools/extra_trait_bench.py`, `tests/bench/extra_traits.py`, `extra_trait_extremes.py` | 통과(병합한 뒤 다시 돌림) |
| `tests/bench/form_matchup.py`, `form_extremes.py` | 통과(병합한 뒤 다시 돌림, 진단판만) |
| `tests/bench/host_services.py` | 통과. 서비스 14개가 모두 있음 |
| 검사 경로 `hook-map` `module-manifests` `settings-live` `feature-deps` `extra-traits` `installer-gui` `scenario-editor` | 커밋 `80f98467`에서 모두 통과. `scenario-editor`는 단위 검사 2,480,220건 실패 0, 화면 시험(누르기, 무작위 걷기, stress, saving, broken)은 진단판과 공개판 모두 빠뜨린 것 0. `wt/troops`를 합친 뒤에는 다시 돌려야 함 |

아직 안 돌린 것: `check_feature.ps1 -Feature dll-split` 전체, `local_install.ps1 -CheckOnly`. 설치 직전에 한 번 돌린다.

다시 돌리는 법(한 번에 하나씩, 약 1~4분):

```powershell
uv run --no-project python -X utf8 tools/extra_tactic_bench.py
uv run --no-project python -X utf8 tools/original_bench.py extra_tactics
```

## 7. 게임에서 확인할 것

설치한 뒤 「v19.1이후확인」 세션의 목록에 더한다.

1. 새 개성을 만들어 무장 한 명에게 준다. 새 게임을 시작해 무장 정보와 툴팁에 이름과 설명이 나오는지 본다.
2. 같은 원작 개성을 복사해 두 무장에게 다른 수치로 준다. 전투에서 피해가 다르게 나오는지 본다.
3. 저장하고 게임을 껐다 켜서 불러온다. 두 무장의 개성이 그대로인지 본다.
4. 진형 상성을 하나 정한다(예: 어린진이 방원진을 칠 때 +50 %). 평소 공격의 피해가 바뀌는지 본다. **전법 피해와 컴퓨터의 판단에는 상성이 들어가지 않는다.**
5. 설치기에서 「시나리오 편집기」를 끄고(2026-12-30부터 새 개성의 자기 스위치는 없다) 같은 세이브를 연다. 그 무장이 원작 개성을 갖는지 본다.
6. (전법 화면이 들어간 뒤) 원작 전법을 복사해 위력을 바꾸고 한 무장에게 준다. 전법을 쓰는 화면, 피해, 저장과 불러오기를 본다.

## 8. 알아둘 것

- 스위치는 시작 화면의 모드 창에서만 바뀐다(`src/settings_live.h`). 그래서 끄고 켠 뒤에는 꼭 새 게임이나 불러오기를 거친다. **그 맨 앞에서 `clear()`를 늘 부른다.** 편집한 것이 하나도 없어도 부른다. 부르지 않으면 앞 판의 무장 칸과 부대 칸이 남아, 바탕이 같은 다른 무장과 부대가 이어받는다.
- 진형 상성은 평소 공격에만 든다. 증감은 0~400 %, 더함과 뺌은 0~999이고 결과는 1 이상, 맞는 부대의 병력 이하(최대 9,999)다.
- `16B730`의 유일한 호출자 `16AF27`에 상성 훅이 있다. 소유자는 편집기 DLL이다.
- 개성의 극한 시험이 찾아서 고친 결함은 네 가지다: 다른 조각에 있던 한도 162h 세 곳, 바탕이 없는 개성이 든 부대 칸, 「진형 상성 →」 단추 줄의 간격, 원작 개성을 끄고 켠 뒤의 되돌리기.
- 실행대는 한 번에 하나만 돌린다. 두 개를 같이 돌리면 `status: gone`으로 죽는다. 이것은 고장이 아니다.
- 실행대에서 답 `0xC0000409`는 화면이 없어서 나온다. 그림 함수(`169B60`, `1B5C90`)를 막고 다시 묻는다.
- 원작 분석용 EXE 사본은 파일 배치 그대로다. 바이트를 비교할 때 RVA를 파일 위치로 바꾼다.
