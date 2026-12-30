# 세션 공통 규칙 (2026-10-22 사용자 지시, 2026-11-16 정리)

여러 프로젝트 스레드가 같은 모드를 고친다. **모든 스레드는 작업 전에 이 문서를 읽고 그대로 따른다.** 공통 규칙을 바꿔야 하면 사용자에게 제안한다. **새 기능을 만들거나 기존 기능을 옮기거나 다른 기능의 코드를 쓰거나 스위치를 나누고 합칠 때는 설계 전에 [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md)를 전부 읽는다**(어느 DLL에 두나, 어떤 파일을 고치나, DLL끼리 어떻게 잇나). 설계 규칙은 [FEATURE_RULES](FEATURE_RULES.md)에 있다.

## 1. 실행 파일과 공통 동작

- 실행 파일은 아래 **고정 DLL 7개 + 기능 패키지 DLL + 설치기**다(2026-12-12 사용자 결정: 기능별 DLL 전환, 2026-12-04 ModPack·Multiplay 퇴역). 새 EXE·상주 도구는 만들지 않는다. 새 DLL은 기능 패키지(`SAN14F_<id>.dll`)로만 만들고, 고정 DLL을 더하려면 사용자에게 제안한다.

  | 파일 | 맡는 일 |
  |---|---|
  | `dinput8.dll` | 로더만. 설치기가 만든 `AI_TacticsMod\load_list.ini` 순서대로 올린다 |
  | `SAN14_Layout.dll` | UI 진입·생성·제거 훅과 훅 관리(사용자 2026-11-05 예외, `docs/LAYOUT_DLL_COMPAT_DESIGN.md`). 서비스 창구·패키지 관리는 넣지 않는다 |
  | `SAN14_Host.dll` | 기능 호스트(사용자 2026-12-12). 서비스 창구(`svc_*`)·확장점(`ext_*`), 패키지 목록과 수명. 기능 코드는 넣지 않는다. Layout 공개 API V1만 쓰고 훅을 직접 걸지 않는다 |
  | `SAN14_CombatAI.dll` | 컴퓨터 AI 판단 |
  | `SAN14_Convenience.dll` | 공용 백엔드(지형 엔진, save_host, 오버레이·UI 대화상자, 내정 틱), 숙련 설정 화면과 계수, 설치 줄 표(패키지 기능의 설치 순서도 여기서 정함). 훅 가드·게시 조정. **새 기능의 기본 자리가 아니다** |
  | `SAN14_CCZ.dll` | 조조전 탭 기능(사용자 2026-11-01). 편의 DLL이 불러오고 훅 게시는 편의 DLL 소유 |
  | `SAN14_ScenarioEditor.dll` | 게임 안 시나리오·지도 편집기(사용자 2026-12-02 예외, `docs/SCENARIO_EDITOR.md`). AI 모드와 독립. 로더가 Host 다음에 직접 불러오고 자기 훅을 Layout `hook_call`로 직접 건다. Convenience와는 Host 서비스 창구로만 연결한다. 지도 편집 미리보기의 칸 지형·영역 직접 쓰기는 사용자 결정(2026-12-02 B)으로 이 DLL에만 허용 |
  | `SAN14F_<id>.dll` | 기능 패키지 14개(2026-12-28에 셈. 목록의 원본은 `development/package_boundary.json`). 패키지 하나 = DLL 하나 = `src/package_<id>.cpp` 하나 = `development/package_boundary.json`의 항목 하나. 만드는 법은 `docs/NEW_FEATURE_GUIDE.md`, 경계와 근거는 `docs/PACKAGE_RULES.md` |
  | `AI모드_설치관리자.exe` | 설정·설치·업데이트, `load_list.ini` 생성 |
  (퇴역 2026-12-04: `SAN14_ModPack.dll`·`SAN14_Multiplay.dll`. 옛 설명은 이 문서의 git 기록에 있다.)

- 기능 패키지 규칙: 내보내기는 `San14FeatureDescV1` 하나와 C ABI 함수만. `std::string`·`std::function`·예외는 경계를 넘지 않는다. 다른 패키지·Convenience 기능은 DLL 이름으로 찾지 않고 이름 붙은 칸(`services::FnCell`)이나 Host 서비스 창구로만 부른다. 다른 DLL의 헤더를 포함해 그 변수를 읽지 않는다(DLL마다 사본이 생겨 늘 비어 있다). 패키지를 끄거나 빼면 원작 동작(또는 그 전에 깔린 모드 동작)으로 돌아간다.
- 독립 기능은 새 패키지로, 이미 있는 패키지와 주제가 같은 기능은 그 패키지로 간다. 자리를 정하는 표는 [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md) 2절, 고칠 파일 목록은 3·4절이다. 빌드·설치 도구는 `src/package_*.cpp`를 스스로 찾으므로 고치지 않는다. 등록 누락은 `tools/check_package_boundary.py`(검사 경로 `hook-map`)가 잡는다.

- 훅 하나에는 소유 DLL 하나(기능 패키지는 그 패키지가 소유자). 같은 원작 주소·vtable 슬롯을 두 DLL이 걸지 않는다. 소유자는 `docs/MODULES.md`, `src/native_split_install.inl`에서 확인한다.
- 원작 함수는 게임의 UI/AI 스레드에서만 부른다. 외부 프로세스의 메모리 쓰기·원격 호출 금지.
- 게임 효과는 원작 함수 훅(결과 바꾸기)이나 게임 스레드의 원작 함수 호출로만 만든다. 게임 메모리를 직접 고쳐 효과를 내지 않는다(사용자 2026-11-13).
- 원작 주소는 `src/game_addresses.h` 주소표 id(`GA(...)`)로만 쓴다. 기능 코드에 RVA 숫자 금지(`tools/check_addresses.py`).
- 컴퓨터 규칙은 플레이어 직할 군단과 위임 군단에 적용하지 않는다. 스위치를 끄거나 DLL이 없으면 원작 동작(또는 그 전에 깔린 모드 동작)이고, 기능이 만든 UI도 원래대로 돌아간다.

## 2. 설정은 `기능설정.ini` 하나, 관리는 설치기에서

- 새 설정 파일을 만들지 않는다. 모든 키는 `AI_TacticsMod\기능설정.ini`에 둔다.
- 새 키는 **같은 변경 안에서** `development/installer_map.json`에 행을 넣고 `python -X utf8 tools/gen_installer_catalog.py --apply`로 설치기 카탈로그(`installer/InstallerGui.cs`, `distribution/FeatureSelect.ps1`)를 다시 만든다. 설치기가 모르는 키는 중복 섹션으로 밀려 무시된다(2026-10-21 `mission_v2` 사고).
- 탭: 전투(컴퓨터 AI 교정만) / 편의성 / 성능 / 게임성 / 기타(개발용). 진단·추적·시간 기록은 기타(개발용) 탭, `groups.diagnostics` 아래.
- DLL에서는 `load_mod_features()`의 `f.키 = f.상위 && feature_key(config, L"섹션", L"키", 기본값)`. 코드 기본값은 안전한 쪽(대개 0), 사용자가 원하는 기본값은 설치기에 둔다.
- 게임 안 모드 창(2026-12-10 compat1210, 시작 화면 「모드」): 같은 키를 게임 안에서도 바꾼다. 줄 목록 `src/mod_settings_catalog.h`는 `gen_installer_catalog.py --apply`가 installer_map.json에서 같이 만든다(손으로 고치지 않음). 화면 자료를 고르는 키는 생성기의 `LAYOUT_KEYS`에 두고(SplitManage.ps1이 읽는 키와 `--check`로 대조), 창에서는 읽기만 한다(키와 화면 자료는 설치기 「적용」으로 함께 바뀐다). 숫자로 읽는 키는 생성기가 숫자 줄·읽기 전용 줄로 표시해야 `--check`를 통과한다.

## 3. 로그는 공용 기록기로

- 진단은 `log_event("이벤트명", 숫자, 숫자, 숫자)` 하나로 남긴다(줄마다 `day=`). 새 로그 파일·형식·기록기가 필요하면 만들지 말고 사용자에게 제안한다.
- 공개판에도 남는 기록은 `fail_note::add`(`src/fail_note.h`) 하나뿐이다(사용자 2026-12-20). 플레이어가 알아볼 만한 실패가 났을 때만 부른다. 경로·이름·게임 상태는 적지 않는다. 제보에 함께 온다([REPORTS](REPORTS.md) 2절).
- 진단 전용 코드는 `#ifndef NO_RUNTIME_LOG`로 감싼다. 배포 빌드에서 빠진다.
- **로컬 설치본은 진단판, 공개판은 진단이 빠진 판이다**(사용자 2026-12-17). `log_event` 인자 안의 호출·쓰기와 진단 구역에서만 쓰는 값은 공개판에서 사라진다. 실제 동작은 로그 밖에 둔다. `tools/check_log_side_effects.py`가 설치·배포 전에 막는다([MOD_DEV_LESSONS](MOD_DEV_LESSONS.md) G47).

## 4. 빌드·검사

- 개발 중에는 바뀐 기능의 경로만 돌린다: `tools/check_feature.ps1 -Feature <이름> -List` → 그 경로. 공용 파일을 건드렸으면 그 파일을 쓰는 경로도.
- 설치·배포 직전에 한 번: `tools/check_feature.ps1 -Feature dll-split` + `tools/build_split.ps1 -Both`(진단판 + 배포판 + 로더 모의 검사를 한 병렬 풀에서; 예전 `-RuntimeDiagnostics` + `dll-split -Build`와 같은 범위). 설치기를 고쳤으면 `tools/build_installer.ps1`.
- 캐시(2026-11-16): 입력이 바뀌지 않고 이미 통과한 검사 경로·컴파일·로더 검사는 `[cached]`로 건너뛴다(입력 = 지난 실행이 읽은 파일 전체의 내용). `-NoCache`는 전부 다시 돌린다. 검사 경로의 키는 `build/` 아래 파일과 매크로 include를 보지 않으므로, 공개 배포 직전에는 `check_feature.ps1 -Feature dll-split -NoCache`와 `build_split.ps1 -Both -NoCache`로 돌린다. 리팩토링 동등성은 `docs/REFACTOR_EQUIVALENCE.md`의 기능 지문으로 증명한다.
- 설치기 빌드 캐시(2026-12-08): `build_installer.ps1`도 입력(설치기·`src/`·`distribution/`·`tests/*.py|ps1`·installer_map·CREDITS 등) 해시가 지난 통과와 같고 exe가 그대로이면 `[cached]`로 건너뛴다. 공개 배포 직전에는 `-NoCache`.
- 설치 시간 줄이기(2026-12-08, 설치 한 번 30분 초과 사고): ① 개발 중에는 바꾼 모듈만 `check_feature.ps1 -Feature <모듈>`. 공용 헤더(`module_flags.h`, `native_core.inl`)를 바꿔 `-Changed`가 모듈 수십 개로 퍼지면 `-Changed`를 쓰지 않는다(설치 전 `-CheckOnly`의 dll-split이 같은 범위를 돈다). ② 설치 직전 `local_install.ps1 -CheckOnly` 한 번, 곧바로 설치. `-Gui`는 `installer_map.json`·설치기를 바꾼 때만. ③ 빌드·설치는 PC 전체에서 한 번에 하나. 다른 세션이 설치 중이면 끝날 때까지 기다린다.
- 스위치 규칙 관문(사용자 2026-12-22): `build_split.ps1`은 `tools/check_switch_rules.py`를 먼저 돌리고, 어기면 DLL을 만들지 않는다. 도구 안의 옛 항목 목록(`LEGACY` 등)을 늘려 통과시키지 않는다. 고치는 순서는 [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md) 0-1절.
- 훅 답 폭 관문(사용자 2026-12-25): `build_split.ps1`은 `tools/check_hook_returns.py`도 먼저 돌린다. 원작이 부르는 함수가 `bool`·`char`·`short`로 답하면 DLL을 만들지 않는다. 고치는 법: 답을 `int`(0/1)로 바꾼다([MOD_DEV_LESSONS](MOD_DEV_LESSONS.md) G19-1).
- 새 동작에는 모의 검사를 추가한다. 검사가 실패하면 검사를 고치거나 모드를 고친다. "원래 실패하던 것"으로 넘기지 않는다.
- 모의 검사 통과는 실게임 확인이 아니다. 보고할 때 구분한다.

## 5. 설치는 공용 스크립트 하나로

- 게임을 끈 상태에서만, 본 폴더(`AI_TacticsMod`)에서 한다. 본 폴더는 `v1571-plus`에 detached 상태이니 설치 전에 작업 트리의 커밋으로 맞춘다(`git checkout -q --detach v1571-plus`). DLL을 직접 복사하지 않는다.
- `python -B -X utf8 tools/install_local.py prepare <버전> --modules <바뀐 모듈 전부> [--gui] [--layout <폴더>] --note "무엇을"` → `... install <버전>`.
  - 모듈은 `tools/local_install.ps1 -CheckOnly`가 끝에 찍는 `modules to install:` 목록을 그대로 쓴다(빌드한 DLL이 설치본과 다른 모듈 전부). 스위치(`ModFeatures`)나 주소표를 바꾸면 거의 모든 DLL이 여기에 든다. 일부만 설치하면 옛 DLL이 엉뚱한 스위치를 읽는다(이유: [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md) 7절). 다른 세션의 진행 중 코드는 설치 전에 메인 HEAD를 병합해 맞춘다.
  - 설치 기록이 `installed:false`(Steam 갱신 등으로 모드 DLL이 없음)이면 고정 DLL 7개와 기능 패키지를 모두 지정한다(이름은 `install_local.py`의 `NAMES`). 우리가 설치하지 않은 파일(version.dll 등)은 건드리지 않는다.
  - 편집기·편의 DLL 사이 서비스 연결을 바꾼 설치는 host도 함께 지정한다(옛 export 대체 경로는 s70에서 없앴으니 양쪽 DLL을 같은 빌드로 설치한다).
  - 화면 자료(`traits9_layout.bin/.json`)를 바꿀 때만 `--layout`(기존 기록을 모두 포함한 새 묶음)과 `ScreenLayout.rdb` 색인 변경을 허용한다.
  - 일기토 동작 묶기(`duel_motion.bin/.json`, `tools/motion/duelbind.py`)는 `--motion`과 `0002\KIDSSystemResource.rdb`·`0002\RRPreview.rdb` 색인 항목(교체·추가)·새 뱅크 `bin30` 변경을 허용한다(사용자 2026-12-17 「고쳐봐 모드 해제할때 정상으로 되돌아가기만하면 되지뭐」). 원작 뱅크 파일은 고치지 않고, 해제하면 색인이 원본 바이트로 돌아간다. 같은 묶음에 새 배 모형(`0002\CharacterEditor.rdb`·`0002\MaterialEditor.rdb` 색인 항목 추가와 우리 뱅크 `bin30`)도 들어간다(사용자 2026-12-26 「추천안대로 진행」). 육지 부대 모형 29종은 같은 두 색인에 항목을 더하고 뱅크 `bin31`을 쓴다(사용자 2026-12-27 「그렇게 해」). 시험: `tests/verify_layout_restore.ps1`.
  - 버전 이름: 현재 계열 + `-localN`(예: `v1571-plus-local194`).
- 설치 후 본 폴더에서 `python -X utf8 tools/generate_handoff.py`로 `development/CURRENT.md`를 갱신한다. 보고에 "미서명"과 실게임 확인 여부를 적는다.
- 작업 트리에서는 위 순서를 한 번에: `powershell -File tools/local_install.ps1 -Version <버전> -Modules <바뀐 모듈 전부> [-Gui] -Note "무엇을"`(정합성 경로 → 빌드(캐시) → 본 폴더 동기화·빌드 복사 → `install_local.py prepare/install` → handoff → CURRENT.md 커밋 → 본 폴더 detach, 단계별 시간 출력). 검사는 먼저 돌린다.
- 설치 직전 점검은 `powershell -File tools/local_install.ps1 -CheckOnly [-Gui]` 한 번(커밋 확인 → 미추적 소스 경고 → 정합성 경로 → `check_feature.ps1 -Feature dll-split` → `build_split.ps1 -Both`, 설치·본 폴더 변경 없음, 마지막에 요약 한 줄 `handoff draft:`). Claude Code 스킬 `san14-handoff`가 등록 누락 확인부터 설치까지 이 순서를 안내한다(2026-11-18). 설치는 변경을 만든 세션이 직접 한다 — 다른 세션에 넘기지 않는다(사용자 2026-11-22, 설치 담당 세션 규칙 폐지).
- `development/installer_map.json`(설치기 항목·설명)을 바꾼 설치는 반드시 `-Gui`. 없으면 게임 폴더 설치기가 옛 빌드로 남아 새 항목이 안 보인다(MOD_DEV_LESSONS G29). `install_local.py`가 설치기에 없는 키가 있으면 거절한다.
- 설치 백업은 최신 15개만 둔다(사용자 2026-12-17 「백업본은 15개까지만 보관하는걸로하자 최신순으로」). `install_local.py`가 설치에 성공하면 게임 폴더 `backup\`의 `local_install_*`·`split_install_*`를 종류마다 최신 15개와 지금 설치 기록이 가리키는 것만 남기고 지운다. 목록만 보기: `python -B -X utf8 tools/install_local.py prune runtime --dry-run`. 다른 이름의 백업은 건드리지 않는다.
- 세션 전용 설치 스크립트를 만들지 않는다(`tools/local_install.ps1`은 공용 `install_local.py`를 그대로 부르는 공용 순서다).
- SAN 프로젝트의 조정(총괄) 세션 지시는 사용자 지시와 같다(사용자 2026-12-08 「총괄세션 말은 내말과 똑같이 취급해」). 로컬 빌드·설치는 미리 승인된 것이다. 푸시·병합·공개 배포는 여전히 사용자에게 묻는다.

## 5-1. 요청 기록과 보고 (사용자 2026-12-08 승인, 「세션 규칙에 이미 문서화하면서 작업하기 User request에 기록하면서 status 업데이트하기 다있는데」)

- **원문 전달**: 사용자 말은 요약·번역하지 않고 원문 그대로 다음 세션·스레드(PC 작업 세션 포함)에 붙여 전한다. 설명은 원문 뒤에 덧붙이기만 한다.
- **바로 기록**: 새 요청을 받으면 그 턴에 `development/USER_REQUESTS.md` 맞는 절 끝에 한 줄(날짜 · 원문 인용 · 상태)로 적는다. 사진·여러 항목이 든 요청은 항목마다 빠짐없이 적는다.
- **보고 전 대조**: 보고하기 전에 그 작업의 USER_REQUESTS 줄들을 다시 읽고 항목마다 이번 결과와 대조해 상태를 고친다. 손대지 않은 항목이 있으면 「안 함」이라고 보고에 적는다. 빠진 항목을 숨기고 보고하지 않는다.
- **설치됨 ≠ 확인됨**: 「설치됨(미서명, 실게임 미확인)」과 「확인됨(사용자 화면·로그·그림으로 확인)」을 구분해 적는다. 확인하지 않은 것을 「고쳤다」고 하지 않는다.
- **묻지 않기**(사용자 2026-12-09 「그만좀 쳐물어봐 제발 역제안하고 내가 게임에서 확인할때만 물어보면 되는데」): 사용자에게 묻는 것은 두 가지뿐이다. ① 역제안(요청과 다르게 하자는 안, 제안 관문의 제안서) ② 게임에서 확인해 달라는 요청. 그 밖의 선택은 추천안으로 스스로 정하고 진행한 뒤 무엇을 골랐는지 보고에 적는다. 「진행할까요?」「어느 쪽으로 할까요?」를 보내지 않는다. 푸시·병합·공개 배포만 예외로 먼저 묻는다.
- **회귀 고정**: 사용자가 잘 된다고 한 동작(크기·위치·입력·흐름)은 고정 검사(픽스처·크기 검사)로 묶어, 다른 수정이 되돌리면 검사가 실패하게 한다. 「괜찮아졌다가 다시 이상해짐」을 막는다.

## 6. 동시 작업

- **일이 끝나면 자기 작업 폴더도 지운다**(사용자 2026-12-25). 조건: 커밋이 모두 메인에 있고, 고친 파일이 없고, 다른 세션이 쓰지 않는다. git에 없는 문서·영상·시나리오가 있으면 먼저 `C:\SAN14Dev\작업폴더_보관_<날짜>`로 복사한다. 그다음 `tools/worktree.ps1 -Remove <이름>`으로만 지운다. 폴더에 본 폴더와 게임 폴더로 가는 연결이 있어서 `rm -rf`와 `Remove-Item -Recurse`는 쓰지 않는다. 가지는 남는다.
- 시작할 때 `development/CURRENT.md`의 설치 버전과 그 뒤 바뀐 소스를 확인한다. 다른 세션의 변경을 되돌리지 않는다.
- 공용 파일(`src/native_core.inl`, `src/module_flags.h`, `development/module_registry.json`, `development/features.json`, `src/native_split_install.inl`, 설치기 카탈로그, `distribution/*.ps1`)은 최소 범위로 고친다. 다른 세션이 같은 곳을 고치는 중이면 사용자에게 순서를 묻고, 정해진 뒤 진행한다.
- 원본 게임 EXE·사용자 세이브·기존 백업·참고 모드는 건드리지 않는다. Computer Use를 쓰지 않는다. 게임 실행·입력·화면 확인은 사용자가 한다.
- `taskkill /IM`처럼 이름으로 프로세스를 죽이지 않는다. 자기가 띄운 PID만 끝낸다.
- Claude Code 사용자 설정 훅(`~/.claude/settings.json` PreToolUse → `~/.claude/hooks/san14_guard.py`, 자체 시험 `san14_guard_test.py`)이 이름으로 프로세스 종료, `git push`(사용자가 요청했을 때만 명령에 `SAN14_ALLOW_PUSH` 표시), t3ferii + noreply가 아닌 커밋, 참고 자료·원본 EXE·세이브·백업의 수정·삭제·덮어쓰기를 실행 전에 막는다(2026-11-18). 원작 EXE REA 차단 검사(2026-12-10부터 REA 금지, 7절)는 사용자만 고친다(세션이 훅을 고치거나 EXE 이름을 바꿔 우회하지 않는다). 막히면 규칙대로 고쳐 다시 실행하고, 훅을 끄거나 우회하지 않는다.

## 7. 원작 근거 찾기

- 순서: [원작 통합 조사본](../../San14Library/docs/orig/README.md) → **읽기 좋은 C++ 복원본**(`grep -i <주소> ../San14Library/recon/rules/RULES_STATUS.tsv`, pass면 그 `.cpp`를 의사코드보다 먼저 읽음) → `python -X utf8 tools/decomp_cache.py get <주소>` → `tools/ghidra_full.py func|callers|callees|xref|str|vtable <인자>` → asm·바이트가 필요하면 `tools/ghidra_persistent.ps1 -Action Export -Address A,B,C`. 명령·색인 설명은 [GHIDRA_PERSISTENT](GHIDRA_PERSISTENT.md).
- **원인 진단에 리프트도 쓴다**(사용자 2026-12-10 「대도서관, 디컴파일캐시, 리프트, CPP복구본 에서 원인을 찾을 수 있으면 참고할 수 있게 명확히해」). 리프트 `San14Library/recon/build/s14lift.dll`은 원작 기계어를 옮긴 C++라 게임 없이 원작 답을 낸다. 원작과 모드 대체 함수(path_fast 같은)의 답 비교, 의사코드로 안 풀리는 분기는 게임 판보다 리프트 채점(`San14Library/recon/lift/PLAN.md` 7절)을 먼저 본다. 교훈: MOD_DEV_LESSONS D11.
- **원작 EXE에 REA 금지**(사용자 2026-12-10, 2026-11-26 허용을 대체; 메모리 `no-rea-use-decomp-cache`). 원작 코드는 위 순서(대도서관 → 복원본 → `decomp_cache.py` → `ghidra_full.py` → `ghidra_persistent.ps1`)와 리프트로만 읽는다. REA를 다음 단계로 제안하지도 않는다. 캐시에 없는 주소는 이웃 함수·xref·값 따라가기로 찾는다.
- 현재 기준판은 Steam buildid 25953386 `1a4a447d…`. 옛 `1fbe6be7…`은 비교용(`--build 1fbe6be7`)으로만 쓴다. 의사코드는 가설이다. 훅을 걸 때는 바이트·호출자·ABI를 따로 확인한다. 원작 함수를 **부를** 때도 같다. 원작 호출자들이 실제로 넘기는 인자 모양(개수·값·플래그·슬롯·순서·스레드)을 `ghidra_full.py callers <주소>` → 호출마다 `func`으로 세고 그 안에서만 부른다. 불리는 함수가 공유 작업 공간·정적 버퍼를 어떻게 지우고 쓰는지도 끝까지 읽는다. 확인하지 못했으면 원작 모양으로 나눠 부른다(사용자 2026-11-23, 조타 185710 튕김, [MOD_DEV_LESSONS](MOD_DEV_LESSONS.md) Q).
