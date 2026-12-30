# 기능 추가·수정 필수 체크리스트

**새 기능이면 [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md)를 먼저 읽는다**(2026-12-16). 파일을 고치는 전체 순서는 안내서 3·4절이고, 이 문서는 의존 방향·설정 키·원작 호출·퇴역의 자세한 규칙이다.

새 기능(모드)을 만들거나 기존 기능의 진입점·설정·의존성을 바꿀 때 **같은 변경 안에서** 아래를 모두 처리한다. W9 모드 매니저·설치기 종속 작업 뒤에 생긴 규칙이며, `feature_deps`·`gen_installer_catalog`·`verify_installer_gui` 검사가 이 문서의 항목을 확인한다.

## 1. 기능의 진입점을 먼저 정한다

- 기능을 어디서 여는지 적는다: 지도, 도시 메뉴, 군사보고, 설치기, 자동 AI 등.
- **다른 기능의 UI/버튼으로만 열린다면 그 기능은 부모 기능의 자식이다.** 예: 부동산 개발은 군사보고의 「부동산 개발」 버튼으로만 열리므로 군사보고의 자식이다.
- 기능이 꺼졌을 때 진입점도 사라지는지, 부모가 꺼지면 자식도 꺼지는지 확인한다.

## 2. 다섯 곳을 같은 방향으로 맞춘다

| 위치 | 무엇을 적나 | 검사 |
|---|---|---|
| `development/features.json` | 모듈 `depends`(빌드·코드 의존), `owns`/`sources` | `gen_module_manifests --check`, `mod_compat` |
| `development/modules/<id>/module.json` | 위에서 생성된 모듈 매니페스트. 훅은 빠짐없이 들어가야 한다. 읽지 못한 훅이 있으면 생성도 검사도 실패(`NEW_FEATURE_GUIDE` 훅 선언 단계) | `gen_module_manifests --check`, `hook_map` |
| `development/installer_map.json` | 플레이어 설정 종속 `requires`(부모 키), 필요할 때만 `inherit` | `gen_installer_catalog --check` D9 |
| `src/native_core.inl` `load_mod_features()` | `f.자식 = f.부모 && feature_key(config, ...)` | `feature_deps --check` D1 |
| `tools/gen_installer_catalog.py` `LIVE_KEYS` + `src/settings_live.h` `kLive` (2026-12-12) | 새 키는 모드 탭 「바로 적용」([FEATURE_RULES](FEATURE_RULES.md) 2절, [SETTINGS_LIVE](SETTINGS_LIVE.md) 2-2). 못 하면 사용자에게 역제안하고, 받아들인 결정의 날짜와 말을 `development/not_live_keys.json`과 SETTINGS_LIVE 2-2-2에 | `tests/verify_settings_live.py`: 두 곳 중 어디에도 없는 설치기 키는 실패 |

- **새 키는 처음부터 모드 탭 「바로 적용」 줄이다.** 스킬 `san14-add-setting`과 `tools/add_setting.py`는 설치기 표·플래그·읽기 줄만 만든다. 바로 적용 연결은 직접 한다(2026-12-12 local560 「전법 발동률 균형」이 「다시 시작 후」 줄로 나간 실수, MOD_DEV_LESSONS BM).
- **설치기 `Requires`와 모듈 `depends`는 같은 방향이어야 한다.** D9가 불일치를 실패시킨다.
- **`└` 종속 행은 부모와 자식이 같은 탭에 있어야 보인다.** `Requires`만 걸고 자식을 다른 탭에 두면 자동 켜짐은 되지만 설치기 목록에는 들여쓰기로 보이지 않는다. 진입점이 부모 UI라면 자식도 부모 탭으로 옮긴다. 예: 부동산 개발은 게임성 → 편의성 탭으로 옮겨 군사보고 아래에 표시한다.
- **DLL의 실제 코드 의존 방향도 모듈 `depends`와 같아야 한다.** D1이 새 역방향 엣지를 실패시킨다.
- UI만의 종속이라도 설치기 `Requires`와 모듈 `depends`에 적는다. 코드 의존이 반대 방향이면 공용 상태를 중립 헤더나 부모 모듈 소유 헤더로 옮겨 순환을 만들지 않는다. 예: `src/advisor_terrain_bridge.h`는 advisor-briefing 소유, terrain-edit이 include한다.
- `inherit`은 한 스위치를 둘로 나눌 때만 쓴다. 새 키가 없는 옛 설정 파일에서 원래 스위치의 값을 이어받게 한다([NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md) 5-3절 「나누기」). 일반 종속은 `Requires`다.

## 2-1. 새 설정 키 만들기 — 한 장 순서 (2026-12-12)

사용자 2026-12-12 「모드탭 바로적용으로 새 모드키 만들때 지켜야하는 규칙들이 확립이 안되서 네가 고생이 많네. 문서화해서 잘정리해 그리고 다른세션이 새로 만들땐 제대로 만들게」. `combat.ai_tactic_rate`(전법 발동률 균형)를 만들며 세 번 다시 설치한 경위(local560 다시 시작 줄 → local562 바로 적용 → local563 첫 시도 롤백)를 정리했다. 위에서 아래로 따른다. 줄 끝 검사가 빠진 단계를 잡는다. 스킬 `san14-add-setting`과 `tools/add_setting.py`는 2단계만 한다.

| # | 할 일 | 빠지면 | 잡는 검사 |
|---|---|---|---|
| 0 | **의존을 먼저 정한다:** [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md) 0-1절 1~5단계(재료의 주인, 상대가 없을 때, 거절되면 자기만 끔). 아래 3단계의 바로 적용은 여기서 정한 자리를 그대로 걸고 푼다 | 다른 스위치를 끄면 조용히 멈추고, 훅 하나가 거절되면 상관없는 기능까지 꺼짐 | `tools/check_switch_rules.py`(빌드 첫 단계) |
| 1 | 읽기: [FEATURE_RULES](FEATURE_RULES.md) 1~5절, [SETTINGS_LIVE](SETTINGS_LIVE.md) 2-2절, 이 절 | 아래 단계를 모름 | — |
| 2 | 설치기 표·플래그·읽기 줄: `tools/add_setting.py … --apply`, `src/native_core.inl` 두 줄(부모가 있으면 `f.키 = f.부모 && feature_key(`). 새 부모-자식 쌍은 `tests/verify_installer_gui.py` `expected_requires` | 설치기가 키를 모름 | `gen_installer_catalog --check`, `verify_installer_gui`, `feature_deps` D9 |
| 3 | **모드 탭 바로 적용(기본):** `tools/gen_installer_catalog.py` `LIVE_KEYS` + `src/settings_live.h` `kLive`. 훅은 입구에서 매번 스위치를 읽거나(A안), 기록 행에 넣는다: 편의·공용 = `kSplitLiveRows`, 전투 DLL = `native_split_install.inl` `kCombat*` 다섯 자리(`combat_row_want`·`_guards_match`·`_late`·`_drop`·`_moves`) + 시작 publish를 `patch_journal::Scope(행)` 안에서. 값 목록은 `also_*`로 숫자 필드를 실어 보낸다. 못 하면 사용자에게 역제안하고, 받아들인 결정의 날짜와 말을 `development/not_live_keys.json`과 SETTINGS_LIVE 2-2-2에 | 「다시 시작 후」 줄로 나감(local560) | `tests/verify_settings_live.py` |
| 4 | **값 목록 키(스위치 + 1안/2안…):** `installer/InstallerGui.cs` `Choices`(「꺼짐」 항목 없이: 끔은 스위치가 함), `SwitchChoice`, 값 읽기 범위 줄(`f.Id == "섹션.키" ? Math.Max(0, Math.Min(N, n))`); `FeatureSelect.ps1` 두 벌(루트·`distribution/`: 값 읽기 범위, 표시 `[n안]`, 번호 입력); `tests/installer_gui_roundtrip.ps1` 범위 경우(Max·Default); DLL 읽기 `min(N, …)` | 설치기가 2를 1로 바꾸고 설치가 「Existing setting changed」로 롤백(local563 첫 시도) | `verify_installer_gui`(값 목록 범위), `build_installer.ps1`(왕복) |
| 5 | **끔 = 원작 픽스처:** 판단은 순수 함수로 떼어 모든 경우를 확인. 훅은 캡처한 원작 코드 위에서 켬 → 끔(원래 바이트) → 다시 켬(같은 바이트), 시작 때 끔 = 아무것도 안 씀, 남의 바이트 = 거부 | 바로 적용이 실제로 풀고 거는지 모름 | 그 기능의 픽스처(예: `split_module_fixture.cpp` 전법 발동률 블록) |
| 6 | **설치기 설명:** `원작:`·`변경:`·`효과:` + 이 키가 **바꾸지 않는** 것은 `주의:` 줄(사용자 2026-12-12: 인접 지역 효과 불균형은 그대로라고 알려야 함). 플레이어 말로, 함수·주소 없이 | 효과를 부풀려 읽힘 | 사람 검토 |
| 7 | **진단 로그:** 설치 줄(성공·값)과 효과가 실제로 난 자리마다 한 줄(사용자 「어느경로로 터졌는지 정확히 볼 수 있어야지」). `#ifndef NO_RUNTIME_LOG` 안. **로그 인자와 진단 구역은 배포판에서 사라지므로** 기능의 동작과 기능이 읽는 값은 밖에 둔다(NEW_FEATURE_GUIDE 3-1절) | 「잘 되는 것 같다」를 로그로 확인 못 함. 동작을 로그에 넣으면 배포판에서만 안 됨(v18.5) | `check_log_side_effects` |
| 8 | 문서: `docs/FEATURE_SWITCHES.md`, `docs/MOD_CHANGES_VS_ORIGINAL.md`, SETTINGS_LIVE 표(바로 적용 묶음) | — | `feature_switches` 검사 일부 |
| 9 | 설치: `installer_map.json`이 바뀌면 `-Gui`. 주소 표(`game_addresses_data.inl`)가 바뀌면 편집기를 포함한 모든 DLL. 설치할 모듈은 `-CheckOnly`가 찍는 `modules to install:` 목록 그대로. 설명만 바꿔도 `gen_module_manifests --apply` | 검사 실패·옛 설치기 | `-CheckOnly` |
| 10 | 게임 확인 요청: 설치 줄, 판정 줄, 모드 탭에서 켬/끔/값 바꾸기 → `settings_live_combat`(또는 행 로그) | 바로 적용 미확인 | 사용자 실행 + 로그 |

## 3. 생성기와 검사를 순서대로 실행한다

```powershell
python -B -X utf8 tools/gen_module_manifests.py --apply
python -B -X utf8 tools/gen_installer_catalog.py --apply
python -B -X utf8 tools/gen_module_table.py --apply

python -B -X utf8 tools/gen_installer_catalog.py --check   # D9: 설치기 Requires ↔ 모듈 depends
python -B -X utf8 tools/feature_deps.py --check             # D1/D10: 코드 엣지·순환
python -B -X utf8 tools/mod_compat.py --selftest
python -B -X utf8 tools/installer_preflight.py
python -B -X utf8 tests/verify_installer_gui.py
```

- 기능 경로도 함께 돌린다: `tools/check_feature.ps1 -Feature <기능> -List`로 고른 뒤 실행.
- 코드 변경이면 설치 전에 `tools/local_install.ps1 -CheckOnly`(정합성 경로 + `dll-split` + 빌드)를 통과한다.
- 새 종속 쌍은 `tests/verify_installer_gui.py`의 `expected_requires`에 추가해 다시 깨지지 않게 한다.
- 진입점 UI를 바꿨으면 해당 fixture에 클릭·차단·부모 OFF 동작을 추가한다.

### 3-1. 원작 함수를 새로 부르거나 새 모양으로 부를 때 (사용자 2026-11-23)

조타 경로 확인(local270)이 원작 길찾기 `185710`에 목적지를 여러 개 넘겨 v16.5~v16.8 공개판이 몇 턴 뒤 튕겼다(MOD_DEV_LESSONS Q). 모의 검사는 가짜 `185710`으로 통과했고, 문제는 그 기능이 실제로 오래 돈 판에서만 드러났다.

- 원작 호출자들이 넘기는 인자 모양을 세어 `docs/NATIVE_FUNCTIONS.md` 해당 기록에 적는다(호출 수, 값 범위, 미확인 수). 원작이 쓰지 않는 모양이면 쓰지 않는다.
- 불리는 함수(와 그 아래)가 쓰는 공유 작업 공간·정적 버퍼·임계 구역을 읽는다. 무엇을 언제 지우는지, 크기 검사가 있는지 적는다.
- 픽스처의 가짜 원작 함수는 호출 모양만 확인한다. 원작 안의 안전성은 모의 검사로 확인할 수 없으므로 보고에 「모의 검사로 확인 불가」라고 적는다.
- 공개 전에 진단판에서 그 기능이 실제로 돈 판(그 기능의 로그 사건이 찍힌 판)을 길게(데모 플레이 등) 돌린다. 그리고 `native_exception_first_chance`에 `game_rva`가 없는지 본다(`tools/runtime_smoke.py`가 센다). 그런 판이 없으면 보고에 적는다. 공개 노트에는 적지 않는다(사용자 2026-12-10, [PUBLISH](PUBLISH.md) 원칙).

### 3-2. 훅의 답 폭 (사용자 2026-12-25)

원작이 부르는 우리 함수는 `int`(0/1) 이상이나 `void`로 답한다. `bool`·`char`·`short` 답은 공개판에서만 「안 됨」이 「됨」으로 읽힌다. 자세한 규칙과 예는 [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md) 3-1절, 사고 기록은 [MOD_DEV_LESSONS](MOD_DEV_LESSONS.md) G19-1. `tools/check_hook_returns.py`가 빌드를 막는다.

## 4. 문서도 같은 변경에 포함한다

- `docs/FEATURE_SWITCHES.md`: 해당 행의 `묶음 / 필요 기능`에 부모를 적는다.
- `docs/MOD_MANAGER_DESIGN.md`: 새 종속·예외·소프트 의존을 기록한다.
- `docs/ADVISOR_BRIEFING.md` 등 기능 문서: 진입점·화면 흐름·꺼졌을 때 동작.
- 릴리스 시 `docs/RELEASE_NOTES.md`, `docs/CHANGES_ALL.md`, 필요하면 README.
- `development/CURRENT.md`는 설치·검증 경계만 짧게 갱신한다.

## 4-1. 기능을 퇴역시킬 때 (사용자 2026-12-07)

사용자: 「퇴역한 코드는 따로 보관하는게 맞지 않아? 쓸모 없이 있는것보다」.

1. 설치기 키만 `retired`로 바꾸고 코드를 꺼 두는 것으로 끝내지 않는다. 기능 코드·플래그·분기·검사를 빌드에서 뺀다.
2. 같은 커밋에 `development/retired/<날짜>_<기능>/`을 만든다: `removal.patch`(그 제거의 diff, 되살리기는 `git apply -R`), `README.md`(하던 일, 퇴역 이유, 사용자 원문, 마지막 코드 커밋).
3. 설치기 행은 `retired: true`로 남긴다(옛 기능설정.ini에 키가 있어도 문제없게). `module_registry.json`은 손으로 쓴 서식이라 글자 단위로만 고치고, 생성 파일(`module_flags.h`, `module_closure.inl`, `module_table_convenience.inl`, 설치기 카탈로그, `development/modules/*`)은 생성기로 다시 만든다. 설치 순서 고정 파일 `tests/data/feature_order_7b343e3.txt`에서도 그 줄을 주석으로 바꾼다.
4. 로그 해석에 쓰이는 비트 목록(예: `combat_features_enabled`)은 자리를 지우지 않고 `false`로 남긴다.
5. 기능은 남고 스위치만 없어지는 것(다른 스위치 밑으로 합치기, 「늘 켬」)은 이 절차가 아니라 [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md) 5-3절 「합치기」를 따른다. 세이브 데이터를 쓰는 기능은 옛 세이브를 읽고 건너뛰는 부분을 남긴다.
6. 설치할 때 `-CheckOnly`가 찍는 `modules to install:` 목록을 전부 `-Modules`에 넣는다. 패키지의 기능을 퇴역시키면 `development/package_boundary.json`·`package_moves.json`·PACKAGE_RULES 2절 표·`src/package_<id>.cpp`의 줄도 같이 뺀다.

## 5. 배포는 PUBLISH.md만 따른다

- `docs/PUBLISH.md`의 빌드·패키지·릴리스 순서를 그대로 따른다.
- 공개 DLL은 진단 없이 빌드하고(`-RuntimeDiagnostics` 금지), ZIP·`release_features.json` 두 자산을 확인한다.
- 배포 전 `build_share.py`와 `tests/verify_share.py`를 통과한다.

## 최근 실수 기록 (2026-11-08)

부동산 개발을 군사보고 버튼으로 옮겼는데 설치기 행은 최상위 `real_estate.terrain_edit`로 남겨 두었다. 그래서 보고를 꺼도 부동산 개발이 따로 켜질 수 있었다. 수정은 세 방향을 동시에 맞췄다.

- 설치기: `real_estate.terrain_edit` → `Requires='game_flow.advisor_briefing'`, 탭도 게임성 → 편의성으로 옮겨 `└`로 보이게 함
- 모듈: `terrain-edit` → `depends`에 `advisor-briefing`
- DLL: `f.terrain_edit = f.advisor_briefing && feature_key(...)`
- 공용 arm 상태는 `src/advisor_terrain_bridge.h`(advisor-briefing 소유)로 옮겨 코드 엣지도 `terrain-edit → advisor-briefing`으로 맞췄다.
- `verify_installer_gui` 기대 목록과 `feature_deps` D1이 이 쌍을 검사한다.
