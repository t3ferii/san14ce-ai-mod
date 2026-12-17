# 기능 패키지 리팩토링 인계 (2026-12-15 13시 KST, 클라우드 세션 → 로컬 세션)

> **끝난 작업의 기록이다(2026-12-16, s70, 공개판 v18.4).** 이어서 할 단계는 없다. 새 기능을 만들거나 기능을 옮기려면 [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md)를 읽는다.

이 문서는 이 리팩토링을 처음 보는 로컬 세션이 이어갈 수 있게 처음부터 지금까지를 한곳에 모은 것이다. 클라우드 세션(리눅스, MSVC 없음)이 비공개 저장소 `t3ferii/san14ce-ai-mod-dev`에서 브랜치를 만들고, 사용자가 윈도에서 검사·설치·게임 확인·병합을 했다. 사용자가 사용량 때문에 여기서 로컬 세션으로 넘긴다(USER_REQUESTS refactor1214-13).

처음 계획서와 검토 판정은 `development/archive/refactor_plan_20261212/`에 있다(9절).

읽는 순서: 이 문서 → `docs/PACKAGE_RULES.md`(규칙과 경계표, 1.5~1.8절이 패키지 틀) → `docs/REFACTOR_EQUIVALENCE.md`(지문 비교) → `docs/RUNTIME_SMOKE.md`(실게임 로그 비교). 저장소 기본 규칙은 `AGENTS.md`(첫 줄 MODDER_COMPAT 안내는 이 일과 무관), `docs/SESSION_RULES.md`, `docs/START.md`.

## 1. 목표 (사용자 결정)

- 모드 관리자처럼 기능을 켜고 끌 수 있는 구조. 기능을 `SAN14F_<id>.dll` 패키지로 나누고, 기능끼리는 Host 서비스로만 만난다. 다른 모더 모드 받기는 미룬다(2026-12-12).
- 옮기기 전과 똑같이 동작해야 한다. 단계마다 동등성을 기계로 보이고, 사용자가 실게임으로 확인한다. 사용자는 모든 기능을 직접 확인할 수 없으니 로그로 확인할 수 있어야 하고, 게임 안에서 해야 할 행동은 적어서 준다(2026-12-14).
- 스위치 독립: 종속이 아닌 스위치가 다른 기능에 숨어서 의존하면 안 된다. 공용 부분은 백엔드로 나누고 각 스위치가 따로 접근한다(refactor1214-11, 2026-12-15, 끝남).
- 묶음 이전은 회차로: 묶음마다 커밋은 따로, 회차마다 설치·게임 확인 한 번(refactor1214-12). 퇴역한 multiplay·modpack도 코드가 남아 있으니 같이 옮긴다(「아니 같이 옮기자 어차피 나중엔 할거같으니」).
- 경계표는 「추천안」: 묶음 9개 + 시범 2개(PACKAGE_RULES 2절·4.6절). DLL은 이득이 있을 때만 늘린다(「이득이 크지 않으면 그럴필요는 없어 네가 판단햅화」).

## 2. 구조 (지금 코드)

| 파일 | 하는 일 |
|---|---|
| `dinput8.dll` 로더 | Layout → Host → 편집기 → CombatAI·Convenience → CCZ 순서. `AI_TacticsMod\load_list.ini`(UTF-16, `[packages]`)에 적힌 `SAN14F_*.dll`을 Convenience 시작 직전에 올린다(`src/load_list.h`, `src/module_loader.cpp`) |
| `SAN14_Layout.dll` | 훅 관리자·주소표. V1 끝에 칸만 덧붙임. 옆의 `SAN14F_*.dll`을 우리 것(Kind::Package)으로 알아본다 |
| `SAN14_Host.dll` | 서비스 창구 `svc_*`, 확장점 `ext_*`. 훅을 걸지 않는다(`src/host_api.h`, `native_host_services.inl`) |
| `SAN14_Convenience.dll` | 공용 백엔드와 구동 훅, 아직 안 옮긴 기능. 패키지 줄을 자기 설치 순서 안에서 돌린다 |
| `SAN14_CombatAI.dll`, `SAN14_CCZ.dll`, `SAN14_ScenarioEditor.dll` | 그대로. Convenience ↔ CombatAI 이름 찾기는 Host `combat.links`로 바뀜(s49) |
| `SAN14F_<id>.dll` | 기능 패키지. 내보내기는 `SAN14FeatureDescribe` 하나 |

패키지가 동작하는 방식(PACKAGE_RULES 1.6):
- 패키지 `start()`는 Host 확장점 `core.module`에 줄 `San14CoreModuleV1{size, owner, name, install}`을 올리기만 한다(`package_core::start_rows`).
- Convenience 설치 표(`src/module_table_convenience.inl`, `development/module_registry.json`에서 생성)의 그 줄은 `package_rows::install("<줄 이름>")`로 바뀌어, 원래 순서·시점에 패키지의 install을 부른다. 그래서 설치 순서, patch_journal(모드 창 실시간 끄고 켜기), 실패 처리(refused)가 옮기기 전과 같다.
- Convenience는 Host 서비스 `core.runtime`(`San14CoreRuntimeV1`, `src/service_contracts.h`)으로 공유 상태를 빌려준다: image, mod_features(사본 아님, 실시간), log, patch_journal note, view_miss, 진단 칸(s52a), appear_prefetch(s54b), leg_sink·progress_profile·progress_scope(s54d), Layout 등록과 bridge_cell(s55a). 칸은 끝에만 덧붙이고 `package_core::bind`가 크기로 확인한다.
- 패키지 번역 단위는 `src/package_<id>.cpp`: `SPLIT_PACKAGE` 정의 → `native_core.inl`, `package_core.h`, 옮긴 `.inl`을 그대로 포함. `.inl` 본문은 바꾸지 않고 `native_core.inl`의 `SPLIT_PACKAGE` 갈래가 이름을 돌려준다(전처리 결과 비교로 확인).
- 빌드·설치 도구가 `src/package_*.cpp`에서 패키지를 스스로 찾는다(`tools/install_local.py`, `build_split.ps1`, hookmap_extract, prepare_public_release). `SplitManage.ps1`(루트와 `distribution/` 두 벌)의 `$taskPackageModules`만 손으로 적는다.

## 3. 지금 상태 (2026-12-16, s70 설치 뒤)

| 무엇 | 어디 |
|---|---|
| dev main | s70까지 병합(옛 내보내기 제거, 3단계; s69: 이민족 모드 콜백 칸 이어 걸기 refactor1214-54, v18.4 배포 문서; s68: 이민족 2만 명 출진, 이민족 모드 호환, 편집 시나리오를 세이브에 적용; refactor1214-46·48·50·51). 병합 뒤 로컬 main, `wt/domestic`, dev main의 끝 트리가 같다(확인: `git rev-parse <브랜치>^{tree}`). 바로 앞 s63 병합은 `f2075410` |
| 사용자 PC에 설치된 것 | `v18.3.5-refactor-s70`(브랜치 `refactor-install-s70`). 미서명, **실게임 확인됨**(2026-12-16 「돌렸어 모두 정상이야」). 옛 내보내기와 대체 경로를 없앤 판(3단계, 6.2p절). 새 기능은 없다. 되돌리기는 `install_local.py rollback v18.3.5-refactor-s70` |
| 공개판 | **v18.4**(2026-12-16, 미서명). s69와 같은 소스. 패키지와 Host가 든 첫 공개판이다 |
| 앞의 확인된 판 (s69) | `v18.3.5-refactor-s69`(브랜치 `refactor-install-s69`). 미서명, **실게임 확인됨**(2026-12-16: 이민족 모드를 넣은 판과 뺀 판 모두). s68에 이민족 모드 충돌 고침(refactor1214-54, 6.2o절)만 얹은 판. 되돌리기는 `install_local.py rollback v18.3.5-refactor-s69` |
| 바로 앞의 판 (s68) | `v18.3.5-refactor-s68`(브랜치 `refactor-install-s68`). 미서명. **실게임 확인됨**(2026-12-16 「나머지는 다 확인했어」): 이민족 2만 명 출진, 편집 시나리오를 세이브에 적용. **작동 안 함**: 이민족 모드와 함께일 때 컴퓨터의 이민족 공격(refactor1214-52, 까닭은 6.2n절). 새로 설치한 것: 전투, 편의, 편집기 DLL과 기능 패키지 11개(모두 14개), 설치기(6.2n절). 되돌리기는 `install_local.py rollback v18.3.5-refactor-s68` |
| 앞의 판 (s67) | `v18.3.5-refactor-s67`(브랜치 `refactor-install-s67`). 미서명. 출진창 개성 글자는 실행 기록으로 확인함(`traits9_unit_node` 4줄, 화면 확인 말은 없음). 부장모드 파일은 사용자 뜻으로 뺐다(refactor1214-49) |
| 그 앞의 확인된 판 (s66) | `v18.3.5-refactor-s66`(브랜치 `refactor-install-s66`). 미서명, **실게임 확인됨**(2026-12-16: 경로와 성장 확인, 부장모드는 출진창 글자만 남아 s67로 감). 버그 2회차(6.2l절). 새로 설치한 DLL: convenience, editor, perf, modpack, advisor(주소표·설치기 변경 없음). 부장모드 파일(`version.dll`, `SAN14Ext`)을 함께 넣어 둠. 되돌리기는 `install_local.py rollback v18.3.5-refactor-s66` |
| 그 앞의 확인된 판 (s65) | `v18.3.5-refactor-s65`(브랜치 `refactor-install-s65`). 미서명, **실게임 확인됨**(2026-12-16 「모두 정상이야」, 세 번 실행 모두 정상 종료). 버그 1회차(6.2k절). 로더와 Host를 뺀 DLL 16개를 새로 설치함(주소표가 바뀜). 되돌리기는 `install_local.py rollback v18.3.5-refactor-s65` |
| 그 앞의 확인된 판 (s64) | `v18.3.5-refactor-s64` = `5dd85dc3`(브랜치 `refactor-install-s64`). 미서명. **실게임 확인됨**(2026-12-16 「모두정상」). 모듈: s63d의 것과 duel(DLL 18개, 패키지 11개). 되돌리기는 `install_local.py rollback v18.3.5-refactor-s64` |
| 그 앞의 확인된 판 (s63d) | `v18.3.5-refactor-s63d` = `c3875196`(브랜치 `refactor-install-s63d`). s63(`9cc13806`, 브랜치 `refactor-install-s63`)에 편의 DLL 하나를 고쳐 얹은 판이다. 미서명. **실게임 확인됨**(2026-12-16 「모두정상」, 90일 진행, 정상 종료). 모듈: loader, layout, host, combat, convenience, ccz, editor, caravan-stay, name-lookup, perf, advisor, quick, modpack, info, merit, personnel, tactics. 되돌리기는 `install_local.py rollback v18.3.5-refactor-s63d`, 그다음 `rollback v18.3.5-refactor-s63` |
| 진행 중 | 없음. 39 진양은 확정하지 못해 넘김, 38의 턴 시작 대기는 재현 안 됨 |

### 3.1 전체 진행도 (2026-12-16, s70 뒤. 회차마다 고친다, refactor1214-23)

| 무엇 | 끝남 | 남음 |
|---|---|---|
| 단계(6·7은 보류 확정이라 세지 않음) | 0, 0.5, 1, 1.5, 2, 3, 4, 4.5, 4.7, 5 | 없음 |
| 5단계와 시범에서 옮길 모듈 29개 | 29개(100%) | 없음 |
| 추가 작업: convenience-misc 다시 나누기 | 일기토를 `SAN14F_duel.dll`로 옮김(s64) | 없음. 남은 것은 작아서 그대로 둔다 |
| 패키지 DLL 11개 | 11개 모두 다 채움 | 없음 |
| 공개 전 버그 묶음 17개(refactor1214-25, 27~42) | 1회차 13개(s65)와 2회차 40 경로·42 성장(s66) 게임 확인됨, 39 진양은 조사 뒤 넘김 | 없음(45 출진창 개성 글자는 s67 실행 기록으로 확인, 부장모드는 뺌) |
| 새 요청: 편집 시나리오를 세이브에도 적용(refactor1214-46) | s68, 게임 확인됨 | 없음 |
| 새 요청: 이민족 모드와 함께일 때 컴퓨터의 이민족 공격(refactor1214-48·51·52) | s69, 게임 확인됨(넣은 판과 뺀 판) | 없음 |
| 새 요청: 이민족 2만 명 출진(refactor1214-50) | s68, 게임 확인됨 | 없음 |
| 공개판 v18.3.5 → 패키지 판 업데이트 점검 | 임시 게임 폴더에서 통과(6.5절). 공개 배포 v18.4 끝남 | 없음 |
| 옮긴 코드 | 옮긴 모듈이 소유한 `src/` 파일 약 3만 2천 줄(s63까지 2만 4천 줄) | 없음 |

윈도 쪽(사용자 PC, 원격 이름 `dev`):
- `C:\SAN14Dev\AI_TacticsMod` 주 폴더(로컬 main). 추적 안 되는 `tools/bond_calc/`는 사용자의 다른 작업이다. 절대 건드리지 않는다.
- `C:\SAN14Dev\AI_TacticsMod_wt_domestic` = `wt/domestic`, 사용자 최신 코드 줄. 병합은 여기 먼저 넣는다.
- `C:\SAN14Dev\AI_TacticsMod_wt_refactor-check` 검사용 worktree(분리된 HEAD로 씀).
- 게임: `C:\Program Files (x86)\Steam\steamapps\common\Romance_of_the_Three_Kingdoms_14`.
- 설치 때마다 주 폴더가 `CURRENT.md` 커밋 하나를 얹은 분리 HEAD가 된다. 그 커밋을 `refactor-install-<단계>` 브랜치로 남겨 두고 병합에 함께 넣어 왔다.

## 4. 단계 기록

| 단계 | 내용 | 결과 |
|---|---|---|
| 0 | 규칙(PACKAGE_RULES), 동치 도구 `package_equivalence.py`·`trace_equivalence.py` | 병합 |
| 0.5 | `game_view` 생성기(대도서관 구조체 → 읽기 함수), personnel·officer_filter 일부 이전 | 병합 |
| 1 | `SAN14_Host.dll`, 편집기 연결 계약 4개(옛 내보내기는 한 배포 동안 대체 경로) | 병합, 실게임 확인 |
| 1.5 | 공유 상태 서비스(`features.state`, core.* 확장점 12개), Layout이 패키지 알아보기 | 병합 |
| 2 | `load_list.ini`, 패키지 틀, 6층 `runtime_table.py`, `off_equivalence.py`. 시범: caravan-stay(s51), name-lookup(s52) | 병합, 실게임 확인 |
| 4.5 | 경계 감사(`check_package_boundary.py audit`) | 병합 |
| 4.7 | 결합 지도(`coupling_map.py`), DLL 사이 이름 찾기 → Host(`combat.links`, `overlay.first`, Layout save_write_slot), 경계표 「추천안」(s50), 스위치 독립(s53: `switch_independence.py`, 숨은 의존 고침 3건) | 병합(6ac5fe0), 실게임 확인 |
| 5 | 묶음 이전. perf 첫 묶음: s54a rank-fast, s54b appear-batch, s54c 줄 owner, s54d path-fast·path-count. s54e 로그 실행 나누기. s55a 패키지 Layout 등록 + domestic-shortcut → advisor | s54 병합(836fbaee), s55 병합(dev main b0725ab5). s56 quick 묶음(배속·위임·2P) 병합(dev main 790e250d). 모두 실게임 확인(2P 제외) |
| 추가 | convenience-misc 다시 나누기: 일기토 → `SAN14F_duel.dll`(s64) | 병합, 실게임 확인 |
| 3 | 옛 내보내기 대체 경로 제거(s70, 공개판 v18.4 뒤) | 병합, 실게임 확인 |
| 4 | save.plugin | 끝. 틀은 s56c(`core.save_plugin`, PACKAGE_RULES 1.10), 구독자는 auto_commands·multiplay(s56d), merit 기록(s61b), awards 등(s62b), tactic_priority·ambush(s62c). Convenience에 남은 내장 줄 넷(`.terrain`, 숙련 설정 연결, 조조전 부대, 벽 나이)은 Convenience에 남는 기능의 것이다(s63a) |
| 6 | 설치기 패키지 화면 | 아직 |
| 7 | 개발판 핫 리로드 | 아직 |

브랜치 이름에 `-r2`~`-r7`가 붙은 것은 강제 push를 하지 않으려고 같은 내용을 새 이름으로 올린 흔적이다. 모두 병합에 들어갔다.

## 5. 마지막 실게임 결과 (ingame-result-7, 7b)

- 7번 결과는 게임을 두 번 시작한 로그(12:38:17 첫 시작은 세이브 없이 타이틀만, 12:38:52 두 번째에 40일 진행)를 한 실행으로 읽어 숫자가 두 배로 보였다. s54e `tools/log_runs.py`가 한 번만 찍히는 시작 표시(package_load army=1, feature_order, layout_initialized, addr_build)가 다시 나오면 실행을 자른다. 7b에서 두 실행으로 갈린 것을 확인했다.
- 7b 판정: s54 회귀 없음. 병합해도 된다.
  - runtime_smoke compare의 문제 2건 `path_fast_kind_fail` 0→6, `path_fast_shadow_fail` 0→29는 진단판 일일 통계 줄(길 없는 탐색 수)이다. progress_native 프로필이 켜져 있을 때만 찍히는데, 기준 실행에는 그 줄이 하나도 없었다. 설정 차이로 본다(`progress_native.ini`는 profile=0이지만 `기능설정.ini`가 우선한다). 추정이니 다음 회차에 두 실행의 설정을 같이 적어 확인하면 좋다.
  - runtime_table 문제 4건은 모두 face_keep_portrait(옮기지 않은 Convenience 기능)의 layout_removed 4자리(670AF1, 670B53, 670BA2, 892234)가 기준 1, 새 0. 기준 실행에서 한 번 내린 일이고 s54와 무관해 보이지만 원인은 못 밝혔다. 다음 회차에 다시 나오면 본다.
  - advisor_direction open/close 활동 없음은 게임 중 그 창을 안 연 것이다.

### 5.1 s55 실게임 결과 (2026-12-15 21:24:37 시작, 30일, 정상 종료)

사용자: 「다 확인했어 정상작동하네」. 로그 비교 판정: s54d·s55a 회귀 없음.
- 패키지 4개 시작, `core.module` 줄 7개, `svc_install` 7목록의 개수와 순서 해시가 기준과 같다. `path_fast_installed`, `path_count_skipped_path_fast`, `domestic_shortcut_installed`가 한 번씩 찍혔다.
- 내정 단축: 거점 바로 열기 2회, 본성 메뉴 7회, 모병·훈련 담당 임명 2건과 해임 1건이 확정됐다. 모드 창에서 두 스위치를 끈 동안(21:28:22~21:29:25)에는 단축 창이 뜨지 않았고 다시 켠 뒤 떴다.
- 길 찾기: 30일 동안 8,208회, 비교 표본 128개에서 원작 35.6ms, 모드 17.8ms(기준 179개 49.3ms, 25.7ms). `path_fast_mismatch` 없음.
- 4층 `runtime_smoke compare`는 문제 3건으로 종료 1이고, 6층 `runtime_table compare`는 예외 2개(`development/fingerprint/allow-runtime-table-s55.json`)를 주면 같다. 낸 문제의 설명:
  - `layout_input` 훅 2개와 `layout_input_registered`: 글자 입력이 처음 필요할 때 건다. 기준은 타이틀의 모드 창(day=-1), 이번은 무장 검색칸(day=68790)에서 걸려 시작 구역 밖이 됐다. 칸 번호 474·475도 같다. 다음에도 나올 수 있다.
  - `sortie_power_small_unavailable`·`sortie_split_unavailable` 1회씩(21:26:23): 바로 앞의 `sortie_roster_none`이 이유다. 출발 성 20·21에 쓸 무장이 2명씩뿐이라 편성이 안 됐다. 길 찾기 결과와 무관하다. 같은 줄은 12-11부터의 전투 로그에 59회·187회 있지만, 이 세이브의 s54 실행 5개에는 없었다.
- 경로 표시 연결(`core.runtime` leg_sink): `route_display_edit` 17줄 중 16줄의 구간 수가 1~6이다(한 줄은 0). 구간은 패키지의 길 찾기가 leg_sink로 넘길 때만 쌓이므로 연결이 작동한 증거다(기준 실행에는 경로 편집이 없었다).
- 스위치를 끈 구간에서 로그로 보이는 것은 본성 메뉴뿐이다(`domestic_hex_leave army=0`). 거점 쪽은 사용자 화면 확인만 있다.
- 끊김(`perf_spike`): 날짜 진행 중에는 기준 39초에 7회, 이번 38초에 8회로 같다. 전체 25회 → 56회는 불러오기를 3번 해서다.
  - 모드 오버레이(`unified_overlay_present`)가 442, 197, 90, 72ms 걸린 프레임 4개가 있다(앞 3개는 첫 불러오기 직후, 하나는 날짜 진행 중). s54의 다섯 실행에는 50ms를 넘은 것이 없다. 하지만 s55 전부터 있던 현상이다: `function_stall_Convenience_*.csv` 119개에서 446(12-11), 1,159(12-12), 753ms(12-14)가 보인다. 스택은 GDI 글꼴 함수 안의 대기다. 쉬는 시간이 길 때만 나는 것도 아니어서(8.5시간 뒤 없음, 몇 분 뒤 1,159ms) 원인은 모른다. 오버레이 소스는 s55에서 바뀌지 않았다.
- 5절의 의문 둘: `path_fast_kind_fail`·`shadow_fail`은 s54와 s55 실행 모두에 찍혀 새 문제로 나오지 않았다. face_keep_portrait의 `layout_removed` 4자리도 차이로 나오지 않았다. 원인은 여전히 확인하지 못했다.

### 5.2 s56 실게임 결과 (2026-12-15 22:56:23 시작, 30일, 정상 종료)

사용자: 「시킨거 다해봤어 정상작동이야」. 로그 비교 판정: s56 회귀 없음.
- 6층 `runtime_table compare --moves`: 같음(allow 없음). 패키지 5개, `svc_ext` 1 → 3(`core.save_plugin` 2개). 4층 `runtime_smoke compare`: 문제 0건, 확인할 차이 14건은 이번에 안 쓴 화면과 다른 전투 전개다.
- 세이브: `svc_install 5`가 개수 10, 해시 4646092로 s55와 같다. s55에서 만든 세이브의 `.autocmd`를 읽었고(충성 기준 97), 바꾼 값(99)이 저장·불러오기 뒤에도 남았다(`auto_commands_load` hex 353 → 355). 목록 파일은 늘 10항목.
- 위임 창, 숫자 판, 제외 고르기 검색칸, 알림, 군사보고의 포상 줄이 패키지에서 돌았다(`ui_links`). 게임을 켠 뒤 첫 턴의 포상은 보고에 안 나온다(`auto_reward_brief` hex 0): 보고 묶음이 아직 시작되지 않아서이고, 옮기기 전과 같은 코드다.
- 비용 기록 CSV에 `auto_commands:*`가 나온다. 패키지 안의 `COST_SCOPE`가 잡힌다(6.6절 해소 확인).
- 사용자가 새로 알린 두 가지(refactor1214-18)는 s56 전부터 있던 모드 창의 동작이다. 원인은 `docs/SETTINGS_LIVE.md` 2-2-7절. 2P는 퇴역한 기능이라(`hotseat` 키를 읽지 않음) 게임에서 확인할 수 없다.

## 6. 다음 할 일 (순서대로)

### 6.1 s54 병합 (`6ac5fe0..d2dd5e2`)

지금까지 쓴 순서(merge-result-2~9에서 모두 이렇게 했다):
0. 설치 때 생긴 주 폴더 분리 HEAD(CURRENT.md 커밋, 부모 c94e53b)가 `refactor-install-s54`에 남아 있는지 본다.
1. A: `wt/domestic`이 깨끗하고 그 트리가 `6ac5fe0`의 트리와 같은지 확인 → `6ac5fe0..c94e53b`(설치판이 CURRENT.md 커밋이면 그것까지) cherry-pick → `d2dd5e2` cherry-pick. 끝 트리가 기대와 같은지 확인(다르면 멈춘다).
2. B: 주 폴더 `main`이 같은 트리인지 확인(추적 안 되는 `tools/bond_calc/`만 허용) → `git merge --no-ff wt/domestic`.
3. C: `git commit-tree wt/domestic^{tree} -p dev/main`으로 커밋을 만들고 `git push dev <SHA>:refs/heads/main`(빨리감기만). 강제 push는 하지 않는다.
4. 병합 뒤 USER_REQUESTS refactor1214-12 줄의 진행 상태를 고친다.

주의: 로컬 main이 오래된 커밋일 때 트리 확인을 건너뛰어 dev main이 옛 코드로 덮인 일이 한 번 있었다(2026-12-14, 곧 되돌림). 트리 같음 확인은 빼지 않는다.

### 6.2 다음 회차: s54d + s55a 설치·확인

`refactor/s55a-package-layout`의 커밋 3개 중 `c1ad01c`는 d2dd5e2와 내용이 같다. s54가 먼저 병합되면 새 main 위로 `7c240ef`, `ddba5d5`(와 이 문서 커밋)만 옮기면 된다(c1ad01c는 빈 커밋이 되니 건너뛴다).

s54d(7c240ef): path-fast·path-count 본문을 `SAN14F_perf`로. Convenience에는 guard만 남는다. `core.runtime`에 leg_sink·progress_profile·progress_scope, path_count는 `core.progress_flush` 확장점(order 10)으로 flush. 리눅스에서 본 것: unused static 기준과 같음, 전처리 결과는 패키지 이름만 다름, fixture 구문 0 오류, 생성기·경계·스위치 독립·selftest 통과.

s55a(ddba5d5): 패키지도 Convenience의 Layout으로 훅을 등록하는 틀(PACKAGE_RULES 1.8). 첫 소비자 domestic-shortcut(설치 항목 「거점 클릭 지역내정 바로 열기」 `[domestic] area_direct`, 「본성 내정 메뉴 모병·훈련담당 바로 임명·해임」 `officer_quick`, Layout vtable 훅 8개)을 새 `SAN14F_advisor.dll`로.
- 리눅스에서 통과: advisor 진단판·배포판 링크와 내보내기, release 구문 검사(알려진 mingw 전용 오류 5개뿐), gen_module_table/gen_module_manifests/gen_installer_catalog `--check`, `check_package_boundary`, unused static, `switch_independence`, `package_equivalence selftest`.
- 리눅스에서 안 한 것: fixture 구문 검사, `native_domestic_shortcut.inl` 전처리 결과 비교(Convenience 기준 vs 패키지), `verify_layout_registry.py`·layout_p3_fixture(domestic_shortcut를 참조함), runtime_table·off_equivalence selftest(이 브랜치), MSVC 빌드, 지문, 설치, 실게임. 윈도에서 먼저 볼 위험: MSVC `/we4505`(안 쓰는 static 함수), Layout이 패키지 replacement 포인터를 받는지, 모드 창에서 두 스위치를 끄고 켤 때 patch_journal 경로.

윈도 회차 순서(지금까지 쓴 방식, 명령 이름은 각 도구 `--help`와 REFACTOR_EQUIVALENCE를 따른다):
1. 검사 worktree를 끝 커밋으로 → `tools\check_feature.ps1`의 `dll-split -Build`, `build_split.ps1 -Both`(진단판도 새로 빌드. `-Build`만 하면 배포판만 빌드돼 진단 지문이 옛것이 된다).
2. `tools\hook_map.py`로 훅 지도. by_dll에서 convenience가 줄고 `SAN14F_perf`·`SAN14F_advisor`가 늘어야 한다(advisor는 8).
3. `tools\feature_fingerprint.py capture --note <커밋>` 기준·새 지문 → `tools\package_equivalence.py compare <기준> <새> --commits <기준 SHA> <새 SHA> --allow development\fingerprint\allow-refactor-s5x.json`. 원본 문자열 규칙 때문에 이웃 바이트만 바뀐 문자열이 걸리면 이유를 적어 allow에 넣는다(allow 항목마다 reason 필수).
4. 실게임 기준값: `tools\runtime_smoke.py sessions`로 30일 이상 진행한 마지막 실행을 골라 `snapshot --out build\development\smoke_before_s55.json`, `tools\runtime_table.py extract --out build\development\table_before_s55.json`.
5. `tools\local_install.ps1 -Version v18.3.5-refactor-s55 -Modules loader,layout,host,combat,convenience,ccz,editor,caravan-stay,name-lookup,perf,advisor`(새 묶음 id는 `install_local.py`가 `src/package_*.cpp`에서 찾는다. advisor가 빠지면 install_local이 멈춘다). `load_list.ini`에 `SAN14F_advisor.dll=1`이 있는지 본다.
6. 사용자 게임 행동: 30일 이상 진행, 길 찾기가 도는 출진·이동(경로 표시 N일), 거점 클릭으로 지역 내정 바로 열기, 본성 내정 메뉴에서 모병·훈련 담당 임명·해임, 모드 창에서 두 내정 스위치를 끄고 켜기, 지형 편집기의 도시 트리 메뉴(bridge_cell `domestic_shortcut.city_rows` 소비자). 게임은 한 번만 시작하고 끝낸다.
7. 비교: `runtime_smoke.py compare --baseline ... --limit 200 --values`, `runtime_table.py extract --out ..._after` → `compare before after`. 기대: `host_extension core.module` 줄이 domestic-shortcut만큼 늘고(owner domestic-shortcut), Layout 설치 줄은 owner 그대로 같은 수, `domestic_shortcut_installed` 한 번, `package_load` 4개 status 1. 로그 위치는 게임 폴더의 Convenience 로그.
8. 문제 없으면 6.1과 같은 순서로 병합.

윈도 회차 진행 (2026-12-15 22시, refactor1214-15·16): 1~5번 끝(설치한 DLL 11개가 진단판 빌드와 같음, `load_list.ini`에 `SAN14F_advisor.dll=1`). 6~7번도 끝(5.1절). 8번(병합)도 끝: wt/domestic e5925f8c, 로컬 main 4d70a874, dev main b0725ab5(세 곳 끝 트리 eea19c86). 사용자가 이 세션의 병합·push·설치를 미리 승인함(refactor1214-17).
- 브랜치 `refactor/s55a-package-layout-r2`(836fbaee 위, push 안 함). 코드 끝은 `9c8255c3`이고 그 뒤는 문서 커밋이다.
- 검사 쪽이 s54d를 따라가지 못한 곳 4개를 고쳤다: `callsite_compat_fixture.inl`이 부르는 `path_fast::movement()`의 가드, `core_services_fixture.cpp`(path_count는 이제 Host 항목), `verify_path_count.py`, `verify_path_fast.py`.
  - `movement()` 가드는 `#ifndef SPLIT_BASE`, 몸체 가드는 `#if defined(SPLIT_PACKAGE) && !defined(SPLIT_MODULE_FIXTURE)`로 따로 둔다. 하나로 합치면 몸체가 `TACTICS_FIXTURE` 빌드에 들어가 `advisor-briefing`이 깨진다(C4459 `pops`).
- 2번의 기대값 정정: 내정 단축의 훅 8개는 Layout 등록이라 hook_map의 `by_dll`에서 전과 같이 `layout`에 센다. `SAN14F_advisor` 칸은 생기지 않는다. 실제 값은 합계 824 그대로, convenience 237→234, SAN14F_perf 3→6.
- 3번: 기준 `development/fingerprint/s55-base.json`(836fbaee), 새 `s55-new.json`(9c8255c3). 실패 0, allow 파일 필요 없음.
- `check_duplicate_globals.py`(Convenience와 패키지 4개): 같은 이름 50개. 45개는 이미 게임에서 확인한 패키지도 똑같이 갖는 DLL별 사본(주소표, 비용 측정, 로그, core.runtime에서 받은 포인터)이고, 5개는 `path_fast`의 주소 상수 표다(Convenience는 guard 검사, 패키지는 몸체가 씀). MSVC 이름의 allow 목록은 아직 없다(1.1절).
- 비용 기록(`cost_profile=1`)에서 path_fast 3칸, path_count 1칸, 내정 단축 6칸이 빠진다(6.6절의 알려진 빈틈).
- 4번 기준값: `build/development/smoke_before_s55.json`, `table_before_s55.json`(2026-12-15 12:38:52 실행, 40일).
- path_fast가 켜져 있으면 path_count는 설치를 건너뛰고 `path_count_skipped_path_fast` 한 줄만 남긴다(기준 실행도 같다). 그래서 path_count의 몸체는 실게임에서 돌지 않고 fixture로만 확인했다. 게임에서는 이 한 줄과 `core.progress_flush` 등록 줄만 볼 수 있다.
- 7번의 `runtime_table.py compare`가 낼 거짓 실패 3개(적재 순서, rank-fast·appear-batch 줄)를 예행연습으로 찾아 설치 전에 고쳤다(REFACTOR_EQUIVALENCE 5.3).

### 6.2a s56 회차 (2026-12-15, 브랜치 `refactor/s56-round1`)

- s56a 틀 3: 화이트리스트 칸의 중계 입구, 패키지의 `feature_enabled`·원본 바이트·비용 기록 연결(PACKAGE_RULES 1.9). 6.6절의 `COST_SCOPE` 빈틈이 풀렸다.
- s56b: speed-buttons → 새 `SAN14F_quick.dll`.
- s56c 틀 2: 세이브 확장점 `core.save_plugin`(1.10)과 공용 창 부품 `ui_links`(1.11).
- s56d: auto-commands와 multiplay → `SAN14F_quick.dll`. `SAN14F_multiplay`는 만들지 않는다(서로 부르므로 한 묶음).
- 동등성: 지문 실패 0(`allow-refactor-s56.json` 1건), 훅 824개 그대로, 전처리 비교에서 세 모듈 모두 패키지 이름만 다름(위임 창 덧그림 줄 등록 1줄 제외).
- 검사: `check_feature.ps1 -Changed -Base b0725ab5` 129단계, `local_install -CheckOnly` 통과. `dll-split`만 돌렸을 때는 못 본 두 곳(`feature_deps` D7, `switch_links`)을 `-Changed`가 잡았다. 회차마다 `-Changed`도 돌린다.
- 설치: DLL 12개가 진단판 빌드와 같고 `load_list.ini`에 `SAN14F_quick.dll=1`이 있다.
- 실게임 비교 기준: `build/development/smoke_before_s56.json`, `table_before_s56.json`(s55 확인 실행 12-15 21:24:37, 30일).
- 게임에서 확인할 수 없는 것: 2P는 2026-12-04에 퇴역해(`hotseat` 키를 읽지 않음) 모의 검사와 지문으로만 확인한다.
- 실게임 로그에서 의도한 차이: `svc_ext` 등록 수 +2(`core.save_plugin` 2개), `core.module` 줄 +3, `package_load` 5개. `svc_install 5`의 개수 10과 해시, sidecar 번호·순서는 같아야 한다.
- diag는 만들지 않는다: progress-log에 옮길 설치 줄과 훅이 없다.
- modpack(modpack-v16, traits9-captive)은 이번 회차에 안 옮겼다. 설치 줄이 없고 허브가 다섯 단계에서 직접 부른다. s57 회차(6.2b절)에서 옮긴다.

### 6.2b s57 회차 (2026-12-15, 브랜치 `refactor/s57-round`, dev main `790e250d` 위)

- 먼저 refactor1214-18 고침(`5130c100`)을 넣었다: 모드 창이 끈 기능의 그림도 되돌리고, 뒤 타이틀 방문에서도 게임이 그 그림을 안 쓰면 바꾼다(`docs/SETTINGS_LIVE.md` 2-2-7절). 사용자가 승인한 제안대로 이 회차의 설치 한 번에 묶는다.
- modpack 옮기기의 전제를 고친다: 6.2a절에 「사용자 설정이 모두 꺼져 있다」고 적었던 것은 틀렸다. `[extensions] stats200`·`traits9`·`scenery_skip`은 퇴역한 키라 읽지 않는다. 능력치 200·성장·개성 9칸은 `[scenario_editor] enabled`, 명승 연출 넘김은 `[game_flow] advisor_briefing`을 따른다(`native_core.inl`). 사용자 게임에서는 모두 켜져 있다: s56 실행의 `modpack_installed army=63 value=1`, `stats200_rows 13/1/1`, `traits9_emitted 447`, `traits9_screens_installed 82/4/2047`, `traits9_sortie_list 0`. 그래서 ① 이 줄들이 옮긴 뒤에도 같아야 하고 ② 사용자에게 스위치를 켜 달라고 할 필요가 없고 ③ 패키지가 안 올라오면 지금 쓰는 기능(능력치 상한 200)이 빠진다.
- modpack(modpack-v16, traits9-captive) → `SAN14F_modpack.dll`. 틀은 새 확장점 `core.stage`다(PACKAGE_RULES 1.12절). 스위치·양보·시작 검사·로그는 Convenience에 남고 준비와 게시의 몸체만 옮겼다. 처음 계획은 「동작 불변 커밋 → 이전 커밋」 두 개였지만, 단계 입구가 패키지 없이는 쓸모가 없어서 한 커밋으로 했다. 대신 옮긴 글자를 전처리 결과로 비교했다: 배포판에서 세 파일의 차이는 공유 변수 선언 위치 1줄과 `mod_features`를 읽는 경로 2줄뿐이다.
- 실게임 로그에서 의도한 차이: `core.stage` 등록 2줄(modpack-v16, traits9-captive), `core.module` 1줄(traits9-captive), `package_load` 6개, `path_caller_dll` 1줄. `tools/runtime_table.py`가 이 줄을 안다. 그 밖에 `package_rows` 10 → 11, 새 줄 `modpack_bridge`(army 63 = 빌린 칸 여섯 개가 모두 붙음, value 1 = 콜라보 해금 칸에 패키지 함수가 들어감, hex = 그때의 명승 보고 주제). 나머지는 s56 실행과 같아야 한다. `package_row_missing`·`package_runtime_rejected`는 없어야 한다.
- 동등성: 지문 실패 0(훅 824개 그대로, allow 없음), 바뀐 파일 검사 128단계 통과(`-Changed -Base 790e250d`). `check_duplicate_globals.py`의 같은 이름은 47 → 51개: 새 4개(`modpack_bytes`, `modpack_data_bytes`, `traits9_core`, `traits9_sites`)는 시작 검사 때문에 양쪽에 두는 const 표다.
- 설치(12-16): `local_install -CheckOnly` 통과(dll-split 포함) → 첫 설치는 준비 단계에서 거절됐다(게임 폴더 변경 없음). `install_local.py`의 짧은 이름 `modpack`이 퇴역한 `SAN14_ModPack.dll`과 겹쳤다. 옛 둘을 `retired-modpack`·`retired-multiplay`로 바꾸고(`4e3edb76`) 다시 설치했다. DLL 13개가 진단판 빌드와 같고 `load_list.ini`에 `SAN14F_modpack.dll=1`이 있다. 되돌리려면 `install_local.py rollback v18.3.5-refactor-s57`.
- 게임 확인 뒤 볼 로그: `package_load` 6개 상태 1, `modpack_bridge 63/1`, `modpack_installed 63/1`, `stats200_rows 13/1/1`, `traits9_emitted 447`, `traits9_screens_installed 82/4/2047`, `trait_hover_installed 152/4/0`, `trait_hover_collab_bootstrap 1`, `traits9_sortie_list 0`. 고침 쪽은 `layout_residue_switch`·`layout_residue_use`·`settings_live_held`.
- 실게임 결과(12-16 00:33~00:49, 실행 5회, 사용자 「나머지 동작들은 내가 확인하기에 다 정상이었어」): `runtime_table compare` 문제 0건(옮긴 패키지 6개, 빠진 줄 없음). `modpack_bridge 63/1/1`, `modpack_installed 63/1`, `stats200_rows 13/1/1`, `traits9_emitted 447`, `traits9_screens_installed 82/4/2047`, `trait_hover_installed 152/4/0`, `trait_hover_collab_bootstrap 1`, `traits9_sortie_list 0/1`이 기대와 같다. 일기토 개성 표식 `trait_hover_duel_capture` 8줄. 마지막 실행에서 세이브 셋으로 10일·30일·40일 진행했다. 세이브가 기준과 달라 30일 활동 비교는 하지 않았다. 명승 발견은 로그로 확인하지 못했다.
- 같은 실행의 접근 위반 기록 4건(`mod_rva=1B45B7`)은 편의 DLL `advisor_briefing::face_texture_from`(초상화 진단 `face_manager_survey`, 진단판만)이 읽다가 `__except`로 처리한 것이다. 남아 있는 로그에서는 이 실행들에 처음 나왔고 원인은 조사하지 않았다. 이번 회차는 그 파일을 고치지 않았다. 다음 설치 때 고친다(refactor1214-20). `sortie_power_small_unavailable`은 오류가 아니다. 모드 편성 조건이 안 되면 원작 계획이 그대로 나가는 기록이다(남은 로그 61건 모두 원작 계획 실행 확인). 비교 도구가 이름만 보고 문제로 세던 것을 `DECISIONS` 표로 고쳤다.
- 한도 확인: Host 서비스·확장점 표 64칸 중 24칸, `core.module` 16칸 중 11칸, `core.stage` 8칸 중 2칸, 경로 호출자 패키지 칸 11개 중 6개.
- 실게임 비교 기준: `build/development/smoke_before_s57.json`, `table_before_s57.json`(s56 확인 실행 12-15 22:56:23, 30일). 지문 기준 `development/fingerprint/s57-base.json`(`da244dfa`).
- 2P(`hotseat`)는 2026-12-04에 퇴역해 키를 읽지 않는다. 사용자 설정과 무관하게 실게임에서 확인할 길이 없다(모의 검사와 지문만).

### 6.2c s58 회차 (2026-12-16, 브랜치 `refactor/s58-round`, dev main `8982b49e` 위)

패키지 이전이 아니라 동작 고침 회차다. 묶음 이전은 다음 회차에서 잇는다.

- **바로 적용(refactor1214-19):** 배속, 탐색·포상 위임, 군주 변경, 무장 찾기는 게임에 한 번 들어갔다 온 뒤에도 재시작 없이 켜고 끌 수 있게 했다. 화면 자료를 바꿔 끼우지 않고, 꺼져 있으면 화면이 만들어질 때 우리 칸을 숨긴다. 설계·근거·로그는 SETTINGS_LIVE 2-2-8절.
- 새 Layout 소유자 `layout_residue` 3줄(`1476F98`, `14772C8`, `13D9220`, 원작 `8706D0`). 등록 줄 410 → 413. 주소표에 세 개를 더했다. 그래서 주소표를 쓰는 DLL은 모두 다시 설치한다.
- **배포판에서도 동작한다.** 화면 이름이나 KTID로 구분하지 않는다. 배포판에는 그 값이 오지 않는다.
- 검토에서 잡은 결함 둘: Layout이 다음 함수를 주지 않으면(null) 원작 `8706D0`을 부른다. `layout_client::vt`의 음수는 거절이다(`<= 0`). 둘 다 `settings_live_fixture.cpp` 14번 장면에 있다.
- **초상화 읽기 오류(refactor1214-20):** 오류 주소가 `face_texture_from`의 첫 읽기와 같다(`rbx` = `address` = `0x309400`). 그림이 아직 안 만들어진 칸의 `+0xD8` 값을 주소로 읽었다. `ReadProcessMemory`로 확인하고 읽는다. 다음 실행에서 `mod_rva`가 이 함수인 `native_exception_first_chance` 줄이 없어야 한다.
- 설치(12-16): 바뀐 파일 검사 38경로 104단계 통과, `-CheckOnly` 통과(142초), 설치 48초. DLL 13개가 진단판 빌드와 같다. 되돌리려면 `install_local.py rollback v18.3.5-refactor-s58`.
- **게임 확인 뒤 볼 로그:**
  - `layout_residue_masks` = 1/1/1(훅 걸림). 꺼진 채 시작한 실행에서 `layout_residue_restore`에 `40F993CE`·`454A1BCC`·`036BB544`가 있으면 숨기기 훅 없이 옛 방식으로 돈 것이다.
  - `layout_residue_mask`, 꺼짐(hex 0): 팝업 army 3072 value 66052, 막대 8193/512, 주 화면(93칸) 23810/3. 켜짐: value 0, hex 1.
  - `layout_residue_switch`는 `_en` 자료 네 개(위임 창, 무장 찾기)에서 나와야 한다. 이 경로는 실게임에서 아직 한 번도 돌지 않았다.
  - 0줄이어야 하는 것: `layout_residue_mask_fault`, 다섯 줄을 바꿀 때의 `settings_live_held`, `face_texture_from`의 `native_exception_first_chance`.
- 조사만 한 것: 개성·전법 툴팁과 지형 변경의 바로 적용(SETTINGS_LIVE 2-2-8절 끝).
- 실게임 비교 기준: `build/development/smoke_before_s58.json`(s56 실행, 30일), `smoke_before_s58b.json`·`table_before_s58.json`(s57 실행 12-16 00:43:28). 표 비교에서 새로 생기는 것은 `layout_residue` 소유자 3줄뿐이어야 한다.

### 6.2d s59 회차 (2026-12-16, 같은 브랜치 `refactor/s58-round`)

사용자 「진행속도버튼은 꺼진채로 시작했을때 다시시작해야 켜지는데? 쉬운것만 마무리하고 얼른 리팩토링 마무리짓자」(refactor1214-21).

- **s58 실게임 결과(12-16 01:55:49, 02:00:44):** 배속·위임 둘·군주 변경·무장 찾기를 끄고 켜기가 재시작 없이 됐다(`settings_live_held` 없음). 꺼진 채 시작한 실행에서는 배속만 켜지지 않았다. 등록 표 비교: 첫 실행은 `layout_residue` 3줄만 새로 생겼다. 둘째 실행에서 빠진 15줄은 늦게 설치된 11줄(표는 시작 때 줄만 센다)과 거절된 배속 4줄이다. 초상화 조사 `face_survey_missing`이 16번 돌았고 접근 위반은 0건이다(s57 실행 4건).
- **배속 거절의 원인(`84d21fdc`):** `patch_journal::remember_origin`이 시작 주소가 같은 기록이 있으면 더 긴 기록도 버렸다. 진단판의 하루 단계 시간 측정(`native_face_timing.inl`)은 CALL `44E72F`(4바이트, `44E730`부터)를 먼저, CALL `44E736`(16바이트 묶음 `44E730`)을 다음에 쓴다. 뒤 기록이 버려져 8바이트가 「원본 아님」으로 읽혔다. 원본 EXE 바이트로 같은 쓰기 순서를 흉내 내면 옛 규칙은 8바이트가 어긋나고 새 규칙은 0이다. 이 함수에 쓰는 우리 훅 36곳(전투 DLL의 `44E50D` 포함)을 넣고 설치 순서를 400번 섞어도 어긋남이 없다. 배포판에는 이 시간 측정이 없어 일어나지 않는다.
- **s59a(`05cf06da`):** `damage-preview` → 새 `SAN14F_info.dll`(설치 id `info`). 본문은 그대로다. 지문 비교(`84d21fdc` → `05cf06da`) 실패 0, 훅 827개 그대로. 기준을 새 빌드 뒤에 떠서, 폴더에 남은 `SAN14F_info.dll` 두 항목(진단판·배포판)을 기준 파일에서 손으로 뺐다.
- 설치(12-16): `-CheckOnly` 통과(264초, dll-split 포함), 설치 50초. DLL 14개가 진단판 빌드와 같고 `load_list.ini`에 패키지 7개가 모두 1이다.
- 실게임 결과(사용자 「잘켜져」): 배속을 끈 채 시작한 뒤 모드 창에서 켜기 확인. 예상 피해량 표시는 사용자가 말하지 않았다.
- 이 회차에서 리팩토링을 「닫음」으로 적었던 것은 사용자 말을 잘못 읽은 것이다(refactor1214-22). 묶음 이전은 이어 간다.
- **게임 확인 뒤 볼 로그:** `package_load` 7개 상태 1, `package_rows` 12, `damage_preview_installed` 1줄. 배속을 끈 채 시작 → 모드 창에서 켜기: `settings_live_late 8/1`, `speed_buttons_guard_rejected` 0줄. 표 비교 기준은 `build/development/table_s58_-2.json`(s58 첫 실행).

### 6.2e s60 회차 (2026-12-16, 브랜치 `refactor/s60-round`, dev main `a4237bfe`와 같은 트리 위)

- **s60a(`d10919a5`):** `diplomacy-intel`, `army-label`, `route-display` → `SAN14F_info.dll`. info 묶음은 끝났다. 틀은 PACKAGE_RULES 1.13절(설치 줄 없는 콜백, 함수 칸, `leg_sink`).
- 지문 비교(s59 `05cf06da` → `d10919a5`): 훅 827개 그대로, 설정·기능 차이 없음. 글자열 2건(배포판 `domestic_shortcut`, `tactic_priority`)은 비교 도구가 서로 다른 글자열의 가짓수를 세서 나온 것이다. 새 DLL 바이트에 두 글자열이 있다(`development/fingerprint/allow-refactor-s60a.json`).
- merit는 세이브 호스트와 얽혀 있어 이 회차에 넣지 않고 다음 회차(s61)로 나눈다.
- 검사와 설치(12-16): `check_feature -Changed`(52경로, 144단계) 통과, `-CheckOnly` 통과, 설치 56초. DLL 14개가 진단판 빌드와 같고 `load_list.ini`에 패키지 7개가 모두 1이다. 실게임 미확인.
- **게임 확인 뒤 볼 로그:** `package_load` 7개 상태 1, `package_rows` 14, `overlay_sub`, `diplomacy_intel_installed` 1줄, `damage_preview_installed` 1줄. 표 비교 기준은 `build/development/table_s58_-2.json`.

### 6.2f s61 회차 (2026-12-16, 브랜치 `refactor/s61-round`, dev main `f4a2c36f`와 같은 트리 위)

- **s61a(`df29443a`):** 세이브 호스트를 모듈 `save-host`로 나눔. Convenience에 남는다.
- **s61b(`78e53d3d`):** 논공을 `SAN14F_merit.dll`로 옮김. 틀과 「DLL이 없을 때」는 PACKAGE_RULES 1.14절.
- 지문 비교(s60 `d10919a5` → s61b): 차이 0. 세이브 호스트 자리 5개는 `package_moves.json`의 `renamed`(모듈 이름만 바뀜).
- 실제 경로 확인(모의 검사는 stage 함수를 직접 부르므로 코드로 따로 봄): 패키지 항목은 `module_subscribe_all`에서 받고, 그다음 `merit_stage::switch_off_missing`, 그다음 시작 검사다. 중계 입구는 `layout_client::vt`가 줄의 깃발을 보고 만든다.
- 검사와 설치(12-16): `-CheckOnly` 통과(4분 11초), 설치 51초. DLL이 진단판 빌드와 같고 `load_list.ini`에 패키지 8개가 모두 1이다. 실게임 미확인.
- **게임 확인 뒤 볼 로그:** `package_load` 8개 상태 1, `package_row_missing` 0줄, `feature_off` 6번 0줄, `merit_dialog_hook_published`·`merit_lock_hook_published`·`merit_autofill_hook_published` 각 1, 저장 때 `sidecar_write`의 자리 수가 전과 같음, 불러오기 때 `sidecar_load` 논공 자리의 결과 = 복원됨.

### 6.2g s62 회차 (2026-12-16, 브랜치 `refactor/s62-round`, dev main `415bc27f`와 같은 트리 위)

- **s62a(`b71d0277`):** 도시 틱 구동부를 모듈 `domestic-tick`으로, 등용 훅 표를 `native_recruit_links.inl`로 나눔. 둘 다 동작은 그대로다.
- **s62b(`283f7af9`):** 인사·내정·포상 모듈 6개 → `SAN14F_personnel.dll`. 틀은 PACKAGE_RULES 1.15절.
- **s62c(`6c50c156`):** 전법 묶음 모듈 4개 → `SAN14F_tactics.dll`. 틀은 PACKAGE_RULES 1.16절.
- 지문 비교(s61 `b763567c` → s62c): 실패 0. 훅 자리는 하나도 사라지거나 생기지 않았다. 허용 17건은 같은 자리를 쓰는 코드 줄이 합쳐진 것이다(부상 칸 14곳 4줄 → 2줄, 코어 링크 3곳 2줄 → 1줄, `development/fingerprint/allow-refactor-s62.json`).
- 중복 변수(`check_duplicate_globals.py`, 편의 DLL과 패키지 10개): 새 DLL 둘이 편의 DLL하고만 나눠 갖는 쓰기 변수는 0개다. 나머지는 다른 패키지도 갖는 틀의 사본과 이름 붙은 칸이다.
- 검사와 설치(12-16): `-CheckOnly` 통과(212초, dll-split 포함), 설치 55초. DLL 17개가 진단판 빌드와 같고 `load_list.ini`에 패키지 10개가 모두 1이다. 미서명, 실게임 미확인.
- **게임 확인 뒤 볼 로그:** `package_load` 10개 상태 1, `package_rows` 18, `package_row_missing` 0줄, `feature_off` 0줄, `split_publish_step` 2·4~8·16 성공, `corps_domestic_installed`, `trait_hover_installed`, `tactic_priority_installed`, `ambush_ready`, 저장 때 `sidecar_write`와 불러오기 때 `sidecar_load`의 자리 수가 전과 같음. 표 비교 기준은 `build/development/table_s58_-2.json`.

### 6.2h s62d 고침 (2026-12-16, s62 실게임 결과 refactor1214-24)

- **군사 제안·개성·전법 툴팁이 안 나옴:** 원인 확정. 설치 줄 18개 중 17·18번째가 `host_services::list`의 16칸 한도에서 잘렸다(`package_rows army=16`, `package_row_missing` 2줄). 중간 한도를 없애고, 넘친 수를 로그에 남기고, 한도까지 채우는 픽스처와 `gen_module_table.py --check` 비교를 넣었다(MOD_DEV_LESSONS G34).
- **특정 세이브·「마제와 삼영웅」 렉:** **확정(12-16 08:41 실행): 다른 프로그램(삼성 인터넷)의 메모리 경쟁이고 모드 쪽 고침은 없다.** 한 실행 안에서 브라우저가 바쁨 → 조용함 → 바쁨으로 바뀌는 동안 손대지 않은 원작 함수가 15~16us → 10~11us → 15~16us로 따라갔다. 아래는 확정 전의 후보 기록이다. 손대지 않은 원작 함수까지 5초 안에 1.2~1.7배 느려졌다 빨라진다. 후보 둘: ① 다른 프로그램의 메모리 경쟁(게임을 끈 PC에서 브라우저가 바쁠 때 느린 읽기 53%, 조용할 때 0%로 측정함) ② s57 이후 코드(첫 발생이 s57 설치 뒤 첫 실행. 차이를 읽었지만 되풀이해 도는 코드는 없었다). 자세한 근거는 MOD_DEV_LESSONS D12. 게임 중의 원인을 가르려고 `src/pc_speed_probe.h`를 진단판에 넣었다. 동작은 바꾸지 않는다.
- 검사와 설치(12-16): `-CheckOnly` 통과(362초, dll-split 포함), 설치 58초. DLL 17개가 진단판 빌드와 같다. 미서명, 실게임 미확인.
- **게임 확인 뒤 볼 로그:** `package_rows` 18, `package_row_missing`·`package_rows_over` 0줄, `ambush_ready`, `trait_hover_installed`, `pc_speed_probe army=1`, 렉이 있을 때의 `pc_speed`·`pc_load`·`pc_top`.

### 6.2i s63 회차 (2026-12-16, 브랜치 `refactor/s63-round`, dev main `8a61e1b6`과 같은 트리 위)

- **s63a(`82e63791`):** 지형 편집을 엔진(terrain-edit, Convenience에 남음)과 편집 화면(terrain-edit-ui)으로 나눔. 동작은 그대로다.
- **s63b(`da8c0df6`):** 편집 화면 → `SAN14F_advisor.dll`.
- **s63c(`c1c8efc0`, `10f2d1e5`):** 군사의 열흘 보고(advisor-briefing) → `SAN14F_advisor.dll`. 공용 오버레이는 Convenience에 남는다. 틀은 PACKAGE_RULES 1.17절.
- 이것으로 옮길 모듈 29개가 모두 패키지에 있다.
- 동등성: 옮긴 본문의 전처리 출력은 의도한 다섯 곳 말고 같다. 지문 비교 실패 0, 훅 796곳 그대로(허용 2건, `development/fingerprint/allow-refactor-s63.json`). 새 중복 변수는 콜백 틀의 상수 표와 시간 기록 이름표뿐이다.
- 훅 지도(`hook_sites.json`의 `original_field`)가 직접 쓰는 vtable 표의 원작 값도 EXE와 대조한다.
- 검사와 설치(12-16): `-Changed` 37개 경로 통과, `-CheckOnly` 통과(218초, dll-split 포함), 설치 54초. 미서명, 실게임 미확인.
- **s63d(`fb15efc3`):** 설치 뒤 다시 살펴 고침. 군사 묶음이 없을 때 `destruction_ticket`(군사 제안을 따라가는 건물파괴 성공권)만 켜진 채 남던 것을 함께 끈다. `tests/verify_advisor_briefing.py`가 군사의 열흘 보고에 기대는 스위치를 손자까지 따라가며 고정한다. 편의 DLL에 남은 소스의 전처리 출력도 이동 전(`daa7c5a0`)과 비교했다: 진단판·배포판 모두 의도한 줄 말고 같다. `-CheckOnly` 통과(353초), 편의 DLL만 설치(45초), DLL 17개가 진단판 빌드와 같다.
- s63 첫 설치는 준비 단계에서 멈췄다(설치된 것 없음). PowerShell 안에서 따옴표 없이 준 `-Modules a,b,c`가 배열이 되어 빈칸으로 이어진 이름으로 넘어간 것이 원인이다. `local_install.ps1`이 이제 두 모양을 모두 받는다.
- **게임 확인 뒤 볼 로그:** `package_load` 10개 상태 1, `package_rows` 19, `package_row_missing`·`package_rows_over`·`feature_off` 0줄, `advisor_guard_failed` 0줄, 군사보고 활동(`advisor_direction`, `advisor_topic_source`), `.terrain` 저장·불러오기, `terrain_edit_screen_call_failed` 0줄. 표 비교 기준은 `build/development/table_s62d.json`.

### 6.2j s64 회차 (2026-12-16, 브랜치 `refactor/s64-round`, dev main `f2075410`과 같은 트리 위)

- **s64a(`06cc859b`):** 릴레이 일기토를 convenience-misc에서 자기 모듈 `duel-relay`로 나눔. 코드는 그대로다.
- **s64b(`1a045099`):** 그 모듈 → `SAN14F_duel.dll`. 틀은 PACKAGE_RULES 1.18절. 새 서비스나 이름 붙은 칸은 없다.
- 동등성: 옮긴 본문 세 파일과 딸린 헤더의 전처리 출력은 진단판·배포판 모두 차이 0이다(패키지 틀이 바꾸는 이름은 같은 것으로 봄). 편의 DLL에 남은 소스는 등록 줄 말고 같다. 지문 비교 실패 0, 훅 796곳 그대로(허용 2건, `development/fingerprint/allow-refactor-s64.json`). 중복 변수(`check_duplicate_globals.py`): 일기토와 편의 DLL만 나눠 갖는 것은 0개다. 함께 갖는 44개는 패키지 틀의 사본과, advisor·perf도 갖는 호환 기록기의 DLL별 상태 셋이다.
- 검사와 설치(12-16): `-CheckOnly -Gui` 통과(347초, dll-split 포함), 설치 49초. DLL 18개가 진단판 빌드와 같고 `load_list.ini`에 패키지 11개가 모두 1이다. 미서명, 실게임 미확인.
- 모의 검사의 빈칸: `native_duel_multi.inl`과 `native_duel_manual.inl`의 본문을 돌리는 픽스처는 없다(규칙 계산과 그림만 있음). 이번에는 전처리 비교와 지문으로 같음을 보였다. `duel_relay`를 읽는 곳은 설치 줄, 모드 창, 패키지뿐이라 패키지가 없으면 스위치를 끈 것과 같다(소스로 확인. 패키지를 0으로 한 실행은 안 해 봄). FPS120 모드 뒤에 이어 거는 길은 이 PC에 그 모드가 없어 게임으로 확인하지 못한다.
- **실게임 결과(12-16 11:21:54~11:33:37, 사용자 「모두정상」):** 정상 종료, 예외 0. `package_rows` 20, 빠짐 0, `svc_ext` 거절 0, `duel_multi_installed 127/200`(전과 같음). 릴레이 일기토를 11:28:22에 끄고 11:29:59에 켠 뒤 일기토가 다시 릴레이로 돌았다(재시작 없음). 배속 버튼은 11:30:06에 끄고 그대로 끝냈다(다시 켜는 것은 이번에 안 해 봄). 등록 표의 다른 점은 하나다: `package_load`가 10줄이다. 11번째 패키지는 실제로 올라왔다(설치 줄과 덧그림 항목이 있음). Layout이 로그를 이어받기 전에 모으는 버퍼가 64줄(`native_layout_core.inl` `ring`)이라 넘친 줄이 표시 없이 버려졌다. 다음 빌드에서 늘리고 버린 수를 남긴다.
- **게임 확인 때 본 로그 목록:** `package_load` 11개 상태 1, `package_rows` 20, `package_row_missing`·`package_rows_over` 0줄, `svc_ext`의 거절 수 0, `overlay_sub` 35/50, `duel_multi_installed army=127 value=200`, 일기토를 한 판 하면 `duel_multi_entry`·`duel_multi_result`. 표 비교 기준은 `build/development/table_s63d.json`.

### 6.2k s65 회차: 버그 1회차 (2026-12-16, 브랜치 `refactor/s65-round`)

- 내용은 `development/USER_REQUESTS.md` refactor1214-25, 27~38 줄에 있다. 코드 옮기기는 없다.
- 커밋: `9db6a5fc`(군사보고), `3d8775ff`(도시 내정 패널), `07ad9268`(노란 칸, 습득 버튼), `54023454`(설치기 스위치, 시작 로그, 시간 기록), `cf994e3f`(주석).
- 새 공용 헤더 `src/pick_window.h`(shared-overlay 소유, 상태 없음): 원작 무장 선택 창을 우리가 열 때의 규칙. 여러 패키지와 편의 DLL이 함께 쓴다.
- 검사와 설치: `-CheckOnly -Gui` 통과(539초, dll-split 포함), 그 뒤 주석만 고쳐 다시 빌드하고 설치함(323초). 설치본 해시는 생성기가 확인했다. 미서명, 실게임 미확인.
- **게임 확인 때 볼 로그:** `layout_log_lost` 0줄, `package_load` 11줄, `package_rows` 20, `layout_keep_preload` 1줄, `domestic_panel_ms`(부분 1~5), `domestic_panel_officer`, `domestic_pick_window_released`, `corps_domestic_installed`, `turn_report_wait`(1과 2). `turn_report_wait`는 `[diagnostics] cost_profile`이 1일 때만 나온다(사용자 설정은 1).

### 6.2l s66 회차: 버그 2회차 (2026-12-16, 브랜치 `refactor/s66-round`)

- 내용은 `development/USER_REQUESTS.md` refactor1214-40, 41, 42, 44 줄에 있다. 코드 옮기기와 주소표 변경은 없다.
- 경로(40): 원작은 시간만 재고 경로는 늘 모드 답이다(`path_fast_core::measured_beside`, `shadow_beside`). 교훈 MOD_DEV_LESSONS G38.
- 부장모드(41): `SAN14_Deputy.dll`이 있고 9칸이면 관직·명품 개성을 6번째 칸부터 놓는다(`sedit::extra_first_slot`). 「교체한 개성이 안 나옴」은 원인을 아직 모른다. 칸별 기록으로 찾는다.
- 성장(42): 매력만 100 이후 한 단계를 원작의 2배(20,398)로 올리고 나머지는 39,701 그대로 200까지(`src/stat_growth.h`, core 소유: modpack과 stat-exp가 함께 쓰는 상태 없는 헤더).
- **게임 확인 때 볼 로그:** `path_ui_city_check`(본 구간 수가 0이 아니어야 판정할 수 있다), `path_ui_city_cross`(16진 값 맨 위 비트가 0인 줄이 있으면 실패), `path_fast_shadow_differ`(있어도 됨), `scenario_editor_post_trait`(값 비트 17 = 부장모드를 봄), `traits9_deputy_fill/fill2/read/cell/after`, `stats200_growth`(무장|능력<<16, 옛 값|새 값<<8|바닥 저장<<16), `briefing_growth`(능력, 알림 속 수치).
- 부장모드는 리팩토링 뒤 처음 함께 돌린다. [부장개성] 단추가 없으면 이번 수정보다 v18.2.1 호환 길(7F93BF를 부장 DLL이 읽은 뒤 다시 걺)을 먼저 본다: 로더 v4.8은 부장 DLL을 시작 화면 뒤에 읽으므로 `traits9_deputy_unhook` → `traits9_deputy_rehook`(army 1 = 부장 DLL이 읽은 것을 봄) 순서가 정상이다. `traits9_deputy_off`가 있으면 호환 길이 꺼진 것이다.
- 검사와 설치: `-CheckOnly` 통과(첫 번째는 `tests/modpack_fixture.cpp` 컴파일 오류로 멈춤: 이 픽스처는 좁은 검사 경로에 없고 `build_split.ps1 -Both`에서만 컴파일된다), 설치 56초. 미서명, 실게임 미확인.
- 부장모드 파일(`version.dll`, `SAN14Ext` 폴더)은 `build/development/s66/deputy_install.py --write`로 설치 뒤에 복사한다. 지우려면 그 둘을 지운다.
- **게임 확인 결과(2026-12-16 14:59~15:07, 190.1.1 → 190.2.1, 정상 종료):** 경로 확인됨(`path_ui_city_check` 9줄, 구간 128개 이상, 지난 것 0; `path_fast_shadow_differ` 1건). 성장 확인됨(화면과 `stats200_growth` 바닥 저장 2줄). 부장모드는 단추·교체·야전 표시가 되고 출진창 글자만 옛것이 남음 → s67.

### 6.2m s67 회차: 출진창 개성 글자 (2026-12-16, 브랜치 `refactor/s66-round`에 이어서)

- refactor1214-45. `traits9_deputy_*` 기록에서 무장 자료, 232030 값, 화면 칸에 쓴 글자가 모두 새 개성이었다. 그래서 글자 노드를 읽었다: 노드는 뜬 글자와 다음 글자를 따로 들고, 폭이 바뀌면 뜬 글자를 다음 자리에 다시 쓴다(대도서관 `ui_native.md` 「글자 노드의 두 벌」).
- 고침: `src/traits9_screens.h`의 `t9s::unit_before_text`, `src/native_traits9_screens.inl`의 `unit_text`(폭 → 글자 순서, 6번째 칸에서 앞 다섯 칸을 다시 씀). 교훈 MOD_DEV_LESSONS G39. 바뀐 DLL은 `SAN14F_modpack.dll`이다.
- 확실한 정도: 폭 바꾸기가 글자를 되쓰는 것은 원작 코드로 확인했다(조건 +0x36C = 0도 시작 설정 157170에서 확인). 노드 표시 +0x104의 비트 22가 0이어야 하는데, 이 값은 화면 자료가 정해 정적으로는 못 봤다. 새 기록이 이것을 바로 보여 준다.
- 게임 확인 때 볼 로그: `traits9_unit_node`(16진 값 아래 다섯 비트가 1F면 앞 다섯 칸의 다음 글자가 모두 맞음, army의 비트 22), `traits9_deputy_cell`(쓴 개성), `traits9_unit_resize`, `traits9_screen_skip`·`traits9_unit_node_fault`(없어야 함).
- refactor1214-47 이민족 3천 명 출진: 모드는 병력을 바꾸지 않는다(원작 식 2C4D40). 기록 `tribe_departure`만 더했다(army = 세력 | 행동 << 8 | 목표 번호 << 16, value = 병력 | 노린 부대의 병력 << 16, hex = 본성 병력). 그래서 바뀐 DLL은 modpack과 combat 둘이다.

### 6.2n s68 회차: 이민족 출진, 이민족 모드 호환, 편집 시나리오와 세이브 (2026-12-16, 브랜치 `refactor/s68-round`)

- refactor1214-49: 게임 폴더에서 부장모드 파일을 뺐다. 우리 쪽 부장모드 호환 코드는 그 DLL이 있을 때만 움직이므로 그대로 둔다.
- refactor1214-50: `[combat] tribe_full_sortie`(`src/tribe_sortie_policy.h`, `sortie_dispatch`의 이민족 가지). 기록 `tribe_full_sortie`(army = 무장, value = 원래 병력 | 새 병력 << 16, hex = 본성 병력)와 s67의 `tribe_departure`.
- refactor1214-48·51: `src/compat_ijok.h`(감지, core 모듈)와 `src/compat_ijok.inl`(전투 DLL). 이민족 모드 정적 분석과 한 일은 `references/gallery_compat_20261210.md` 「구현 (s68)」. 기록 `compat_ijok_tribe_release`/`_ban`, `compat_ijok_castle`.
- refactor1214-46: `docs/SCENARIO_EDITOR.md` 15절. 기록 `scenario_editor_followed`, `_followed_common`, `scenario_editor_follow_none`, `scenario_editor_markers_renamed`.
- 겪은 일: 감지 헤더를 `#ifndef NO_RUNTIME_LOG` 안에 넣어 배포판만 컴파일되지 않았다. 개발 중 좁은 검사와 진단판 빌드는 모두 통과했고 `build_split.ps1 -Both`에서 나왔다. 공용 헤더를 `native_core.inl`에 더하면 그 구간이 배포판에도 켜지는지 본다.
- 새 설정 키는 그 키를 읽는 코드를 가진 모듈에 등록한다(`module: "ai"`). 별칭 모듈 `sortie`에 넣으면 `switch_independence`가 막는다.
- **실게임 결과(2026-12-16, 세 번 실행, 모두 정상 종료):** 46과 50은 확인됨. 48·51은 이민족 모드 감지와 금지 해제만 되고 공격 출진은 나가지 않았다. 까닭: 이민족 모드가 조건 평가 콜백 칸 `1B98D10`을 먼저 차지해 우리 세력별 매일 검사가 통째로 멈춘다. 근거와 고침안은 `references/gallery_compat_20261210.md` 「실게임에서 찾은 충돌」, 교훈 G41.

### 6.2o s69 회차: 이민족 모드와 겹치는 조건 콜백 칸 (2026-12-16, 브랜치 `refactor/s69-round`)

- refactor1214-54. 커밋 `a4cae859`. 바뀐 소스는 `compat_ijok.h`, `compat_ijok.inl`, `native_ai_nodes.inl`(두 줄과 설치 가지 하나), 픽스처 하나다. 주소표와 설정 키는 그대로다.
- **배포 전 확인(이민족 모드 없음, 데모플레이 한두 달, refactor1214-55):** `ai_max_aggression_installed army=0`, `ai_max_aggression_unexpected_pointer`·`exception_*` 0줄, `officer_rotation_force` 매달.
- **이민족 모드를 다시 넣었을 때 볼 로그(데모플레이, 아직 모의 검사만 통과):** `ai_max_aggression_installed army=1`(이어 걸림), `ai_max_aggression_unexpected_pointer` 0줄, `officer_rotation_force`(매달, 매일 검사가 도는 표시), `compat_ijok_castle`(까닭 번호: 0 = 고름, 6 = 휴전, 7 = 더 가까운 적 성이 있음, 8 = 병력 모자람), `saturated_departed`/`saturated_unavailable`, 못 나가면 `sortie_split_skip`의 까닭.
- 처음으로 우리 매일 검사와 이민족 모드가 함께 도는 판이다. 튕김(`exception_*`)과 이민족 모드 로그의 오류 줄도 본다.
- 공개 배포 준비물: `build/development/s69/`의 `pack84.py`(배포본), `rel.py`(배포 문서), `drafts/notes_v18.4.md`(릴리스 본문), `public_prep.sh`(공개 저장소 사본에 문서 커밋과 `release/v18.4` 브랜치를 만듦, push 안 함).
- 업데이트 화면의 「[없어짐]」 목록에 메뉴에서 빠진 줄 118개가 나오던 것을 `tools/release_features.py`에서 고쳤다(v18.3.5 → v18.4는 2줄). 설치 관리자 창에서는 배포 뒤 `Updates.Fetch()` 확인 때 본다.

- **실게임 결과(2026-12-16):** 이민족 모드를 넣은 판(17:54~17:57)은 `ai_max_aggression_installed army=1`, 산월로 가는 출진 `saturated_departed` 8번, 12월에 산월 점령. 뺀 판(17:58~18:10, 1,085일)은 army=0, `officer_rotation_force` 525줄. 두 판 모두 예외 0, 정상 종료. 그 뒤 v18.4를 공개했다.

### 6.2p s70 회차: 3단계, 옛 내보내기 제거 (2026-12-16, 브랜치 `refactor/s70-legacy-exports`)

- 조건: 패키지와 Host가 든 공개판이 한 번 나간 뒤(6.5절). v18.4가 그 판이다.
- 없앤 것: `host_links.h` 여섯 연결의 대체 경로, `host_services.h`의 `legacy_module`·`legacy_export`, DLL 내보내기 전투 7(진단판만 있던 1 포함)·편의 4·편집기 5·Layout 1. 함수 본문은 그대로이고 서비스 표만 가리킨다.
- 남은 내보내기: 로더나 Host가 부르는 입구뿐(`tests/verify_split_exports.py`의 목록). 내보내기가 다시 늘면 그 검사와 `install_local.py`·`prepare_public_release.py`가 막고, DLL 이름으로 함수를 찾는 곳이 생기면 `coupling_map.py check`가 막는다.
- 달라지는 동작: 보통 설치에서는 없다. s69 실행 기록의 `host_service`·`host_extension` 값(계약 이름의 FNV-1a)을 풀면 `editor.session`, `title.menu`, `item.extra_trait`, `combat.links`, `terrain.marks`, `overlay.first`가 모두 첫 시작에 올라와 있었다. 소비자는 Host를 먼저 보므로 대체 경로는 쓰이지 않았다. `SAN14_Host.dll`이 없는 폴더에서는 시작 메뉴 「시나리오 편집」 줄, 편집기 지형 그리기, 매복, 경로 일수, 모드 창의 전투 키 즉시 적용이 꺼진다(전에는 옛 경로로 이어짐).
- 검사: `dll-split` 16경로 70단계, `build_split -Both`(진단판·배포판과 로더 모의 검사), 소비자 픽스처 153개, 내보내기 목록 검사 통과. `hook_map.py --diff 632b6ab9` 더함 0, 빠짐 0. 지문 도구(`feature_fingerprint`) 비교는 돌리지 않았고, 대신 s69와 s70의 DLL 18개를 진단판·배포판 모두 글자와 내보내기로 비교했다(`build/development/s70/dlldiff.py`): 사라진 것은 옛 내보내기 이름, 대체 경로가 찾던 DLL 이름, 대체 경로 로그 `scenario_editor_link`뿐이고 새로 생긴 이름은 없다. 참고 모드 ZIP 139개(파일 10,677개)에 옛 내보내기 이름을 쓰는 곳은 없다.
- 게임에서 볼 것: 시작 화면 「시나리오 편집」 줄, 편집기에서 지형 칠하기, 아군 이동경로 일수, 모드 창에서 전투 키 끄고 켜기, 저장과 불러오기. 로그 `host_service` 6줄, `settings_live_combat_link army=1 value=1 hex=1`, `ambush_ready`, `wall_age_save_ready`, `route_display_panel_ready`, `ccz_title_editor_link army=1 value=1`, `scenario_editor_terrain_link army=7`.

- **실게임 결과(2026-12-16 18:37:10~18:41:43, 사용자 「돌렸어 모두 정상이야」):** 정상 종료, 예외 0. 편집기 시작(190.1.1)에서 `scenario_editor_services army=131076`(상위 2 = `overlay.first` 부름)과 `scenario_editor_terrain_marks` 5줄, 이어서 세이브(196.6.21 → 196.7.1)에서 `route_display_panel_ready`와 `route_display_edit` 28줄, 저장 2번과 다시 불러오기, 모드 창에서 전투 키 하나 끄고 켜기가 두 DLL에 모두 반영(`settings_live_key` 양쪽 로그, 전투 쪽 `route_hook_relatch` 2줄). `ambush_ready`, `wall_age_save_ready`, `settings_live_combat_link 1/1/1`, `ccz_title_editor_link 1/1`. `runtime_table compare`(s69 17:58 실행 대 s70) 같음: Layout 472, Host 51, 패키지 11.

### 6.3 남은 틀 (묶음을 옮기기 전에 필요한 것)

경계 감사(`python tools/check_package_boundary.py audit`)의 걸림 종류:
- B2: 묶음 사이 코드 호출. 옮기는 커밋에서 Host 서비스로 끊는다(ambush → advisor-briefing 등. trait-hover → modpack-v16은 s57에 끊음).
- B4: 다른 DLL로 갈라지는 설치 순서. `core.module` 줄이 Convenience 표 안에서 원래 순서로 도니 대부분 풀린다. 줄마다 확인.
- B5: save_host sidecar 구독. **틀 2 = 4단계 save.plugin**: sidecar 구독자(ambush, terrain_edit, tactic_priority, merit, awards, auto_commands, multiplay)를 Host 확장점 `save.plugin`으로. 순서 상수를 계약에 넣고, 같은 세이브를 N일 돌려 저장 바이트 비교 + 교차 불러오기 검사를 만든다. s53c에서 merit 실패가 다른 sidecar 저장을 끄지 않게 이미 갈라 놓았다.
- B7: Layout 화이트리스트 칸(`LAYOUT_NEED_WHITELIST`)은 Kind::Ours만 가질 수 있어 패키지가 못 가진다. **틀 3 = 중계 썽크**: 화이트리스트 입구는 Convenience에 두고 패키지 함수로 넘기는 썽크. 첫 대상 speed_buttons `GA_1476FE0`, merit `GA_1416690`.
- 틀 1(패키지 Layout 등록)은 s55a, 틀 3은 s56a, 틀 2는 s56c로 들어갔다. 위 B5·B7 설명은 그 전의 것이다. 남은 B7은 없다(merit `GA_1416690`은 s61b).

### 6.4 묶음 회차 (사용자가 정한 순서에서 s55a만큼 바뀜)

- **묶음은 모두 옮겼다**(s63, PACKAGE_RULES 4.7절). convenience-misc도 다시 나눴다(s64, 6.2j절). 아래 줄은 그 전의 계획이다. 남은 것은 6.5절이다.
- 1회차(사용자 결정 12-15): s54d 경로 가속, quick(배속·위임·2P)은 옮김. diag는 만들지 않음. modpack은 s57 회차에 옮김(6.2b절).
- 2회차: personnel, advisor(나머지: advisor-briefing, terrain-edit 편집 부분. terrain-edit를 엔진과 편집으로 먼저 나눈다), merit, tactics.
- info(route-display, army-label, damage-preview, diplomacy-intel)는 s59a·s60a에 옮김(6.2e절).
- 상태표는 PACKAGE_RULES 4.6절. 묶음을 옮길 때 `development/package_boundary.json`, `package_moves.json`, `features.json`, `module_registry.json`, SplitManage 두 벌, PACKAGE_RULES 2절·4.6절을 같은 커밋에서 고친다.
- 한 모듈 옮기기 요령(s51b~s55a에서 쓴 것): 등록 줄 install을 `package_rows::install("<줄>")`로(실패를 그대로 돌려줘야 하는 줄은 `,true` 없이), unity 슬롯 빼기, `src/package_<묶음>.cpp`에 줄 추가, 패키지가 못 보는 공유 상태는 `core.runtime` 끝에 칸을 덧붙여 빌려주기, 전처리 결과로 본문 같음 확인.
- convenience-misc(옛 851KB 묶음)는 s64에 다시 나눴다.

### 6.5 그 뒤 단계

- 3단계: **끝(s70, 6.2p절).** 패키지와 Host가 든 공개판 v18.4가 나간 뒤 옛 내보내기와 대체 경로를 없앴다.
- **공개판 업데이트 점검(2026-12-16, 임시 게임 폴더, 통과):** s68의 배포판 DLL로 모의 배포본을 만들고 공개판 v18.3.5의 ZIP과 함께 돌렸다. 설치기와 같은 순서(풀기 → 복사 → 새 판의 `관리.ps1`)를 썼다. 설치기 화면의 단추는 누르지 않았고, 게임도 실행하지 않았다.
  - 새로 설치 → 업데이트: DLL 6개 → 18개(Host와 패키지 11개가 더해짐), `load_list.ini` 생성, 파일 해시가 배포본과 같음. 옛 설치기는 DLL 이름을 검사하지 않고 새 판의 관리 스크립트를 실행하므로 걸리지 않는다(업데이트·풀기·복사·실행 함수 여섯 개가 공개판 `0b488ca7`과 지금 소스에서 글자까지 같음).
  - 사용자 설정: 은퇴하지 않은 키 91개(묶음 스위치 5개와 숫자 키 `ccz.band_setting` 포함)를 모두 기본값과 다르게 바꾸고 업데이트했다. 91개 모두 그대로 남았다. 새 키 2개(`combat.tribe_full_sortie`, `game_flow.district_policy`)만 기본값 1로 들어감. 0이 되는 것은 은퇴한 키뿐이다. 공개판에 있다가 은퇴한 줄은 `personnel.ai_search2`, `personnel.officer_first` 둘이다(배포 노트에 적을 것).
  - 다시 적용하면 바뀌는 것이 없고, `load_list.ini`에서 끈 패키지(0)는 그대로 남는다.
  - 되돌리기(v18.3.5): Host·패키지·`load_list.ini`가 모두 없어지고 DLL 6개로 돌아감. 해제: DLL 0개, 화면 색인과 EXE가 처음과 같음.
  - 알아둘 것: 모의 실행 다섯 번 가운데 한 번, 방금 쓴 글꼴 파일(`fonts\NotoSansKR-Bold.ttf`)을 덮어쓰다가 「Permission denied」가 났다. 원인 미확인(설치기 소스는 이 글꼴을 열지 않음). 곧바로 다시 여니 열렸다. 설치기의 복사에는 다시 시도가 없고, 공개판도 같다.
  - 공개 준비 도구는 캐시로 건너뛴 DLL을 「Stale release build」로 거절한다. 배포 빌드는 `-NoCache`로 한다.
- **6·7단계는 보류 확정(사용자 2026-12-16 「6,7단계는 보류하기로 나도 동의했으니까 더이상 말하지말고 나머지 진행하자」). 보고와 진행도에 다시 적지 않는다.**
- 6단계: 설치기 패키지 화면(매니페스트 목록, 의존 자동 켜기, 충돌 차단). **보류 까닭(2026-12-16):** 기능 스위치가 이미 같은 일을 한다(패키지 없음 = 스위치 끔). 패키지마다 켜고 끄는 화면을 더하면 같은 기능에 스위치가 둘이 된다. 다른 모더의 패키지를 받게 될 때 다시 본다.
- 7단계: 개발판 핫 리로드(Host가 `unhook_owner`로 내림). 배포판에는 넣지 않는다. **보류 까닭(2026-12-16):** 패키지 11개마다 훅과 상태를 떼는 코드가 필요하다. 줄어드는 것은 개발 중 게임을 다시 켜는 시간뿐이다.

### 6.6 알려진 빈틈

- face_keep_portrait layout_removed 차이(5절). 원인 미확인.
- runtime_smoke의 활동 창은 타이틀 화면 줄의 날짜부터 센다. 나중 날짜 세이브를 불러오면 「활동 없음」이 많이 나온다(사용자 확인으로 설명됨).
- (s56a에서 해소) 패키지 안의 `COST_SCOPE`가 비용 프로필에 안 잡히던 것. 실게임 CSV로 확인(5.2절).
- (s65에서 해소) Layout 로그 링 64줄 → 256줄, 넘친 수는 `layout_log_lost`로 남긴다. 체인 위치 로그 없음, DLL별 설정 해시 로그 없음.
- (s65에서 해소: 게임 폴더의 기록을 읽음) `CURRENT.md`의 설치 버전이 `v18-local542`에 멈춰 있었다. `generate_handoff.py`가 주 폴더의 `backup/input_state.json`(2026-12-11)을 읽는데, 그 `backup`은 게임 폴더와 이어지지 않은 별도 폴더다. 실제 설치 기록은 게임 폴더 `AI_TacticsMod\backup\input_state.json`이다.
- 배포판은 `NO_RUNTIME_LOG`라 로그가 없다. 경로 표시처럼 사용자 PC에서만 되는 문제는 진단판 로그가 없으면 비교할 수 없다(경로 표시 상태를 늘 한 번 남기는 기록을 제안만 했고 답은 없었다).
- 사용자가 신고한 실게임 버그 5건(refactor1214-10)은 리팩토링과 무관하다고 판단했고 로컬 세션에서 잡기로 했다(「버그는 로컬세션에 서 잡을게」).

## 7. 이 리팩토링에서 지켜 온 것

- 단계마다 작은 브랜치로 커밋. 사용자가 검사·설치·게임 확인 뒤 main에 병합한다. 강제 push 안 함.
- 커밋 작성자·커미터 `t3ferii <188655834+t3ferii@users.noreply.github.com>`(로컬 가드 훅 규칙).
- 생성 파일(MODULES.md, module_catalog.json, module.json, module_table/unity `.inl`, module_flags.h, InstallerGui.cs, FeatureSelect.ps1 두 벌, mod_settings_catalog.h)은 생성기로만. 순서: `gen_module_table.py` → `gen_module_manifests.py --apply`. 설치 항목은 `installer_map.json` → `gen_installer_catalog.py --apply`.
- `.gitattributes`가 `* -text`. 파일마다 줄바꿈과 BOM을 그대로 지킨다(CRLF 파일 많음).
- 사용자 요청은 그 턴에 `development/USER_REQUESTS.md`에 refactor1214-N 줄로(SESSION_RULES §5-1). 마지막은 refactor1214-13.
- 묻지 않기: 역제안과 게임 확인만 묻는다.
- 동등성 6층: 1 지문(DLL 내보내기·문자열·훅·설정·검사, `feature_fingerprint.py`/`package_equivalence.py`), 2 전처리·단위 동치, 3 fixture 검사 경로(`run_checks.py`), 4 실게임 로그 요약(`runtime_smoke.py`), 5 추적 비교(`trace_equivalence.py`), 6 런타임 등록 표(`runtime_table.py`). 끄기 대조는 `off_equivalence.py`.
- 검사 시간이 줄어든다고 약속하지 않는다(사용자가 말한 범위 밖).

## 8. 도구

| 도구 | 쓰는 곳 |
|---|---|
| `tools/package_equivalence.py compare/selftest` | 패키지 이동 지문 비교(`--commits`, `--moves`, `--allow`) |
| `tools/feature_fingerprint.py capture/compare` | 지문 뜨기 |
| `tools/runtime_smoke.py sessions/snapshot/compare` | 실게임 로그 요약 비교 |
| `tools/runtime_table.py extract/compare/selftest` | 런타임 등록 표(Layout 줄, Host 서비스·확장점, 패키지 줄) |
| `tools/log_runs.py selftest` | 로그를 게임 시작 단위로 나누기(s54e) |
| `tools/off_equivalence.py` | 패키지를 끈 설치와 옛 설치 대조 |
| `tools/check_package_boundary.py check/audit/selftest` | 경계표 검사·감사 |
| `tools/coupling_map.py map/check/selftest` | 결합 지도, 직접 연결 래칫(`development/direct_links.json`) |
| `tools/switch_independence.py --check` | 스위치 독립(`development/switch_links.json`) |
| `tools/hook_map.py` | 훅 지도(by_dll로 이동 확인) |
| `tools/feature_deps.py --check` | 기능 의존 규칙(D1/D2/D5) |
| `tools/check_feature.ps1`, `build_split.ps1`, `local_install.ps1` | 윈도 빌드·검사·설치 |

리눅스에서 쓰던 방식(로컬에는 MSVC가 있으니 참고만): mingw-w64 `-fsyntax-only`와 `-c -Wall -Wextra -Werror`로 구문·안 쓰는 함수 확인. `conv_native_adapter`의 mingw 전용 오류 5개(native_injury.inl `0x1E+i` 3개, native_route_display.inl:223 alignas 2개)는 기준에도 있는 것이다. `-fsyntax-only`는 안 쓰는 static 함수를 못 잡으니 `-c`가 필요하다.

## 9. 관련 문서

- `docs/PACKAGE_RULES.md`: 규칙(1절), 경계표(2절), 이동 동등성(3절), 코드 기준 경계·결합 지도·스위치 독립(4절).
- `docs/REFACTOR_EQUIVALENCE.md`, `docs/RUNTIME_SMOKE.md`, `docs/MOD_MANAGER_DESIGN.md`, `docs/MODULARIZATION_PLAN.md`(옛 계획, 배경), `docs/GAME_VIEW.md`, `docs/NAME_LOOKUP.md`.
- `development/USER_REQUESTS.md` refactor1214-1~13: 이 리팩토링의 사용자 말 원문.
- `development/archive/refactor_plan_20261212/`: 처음 계획서(PLAN.md, 다른 모더 규칙 부록 포함), 검토 반영 최종 인계본(FINAL_HANDOFF.md), 목표 정리(GOALS.md). 설계 이유와 검토 판정이 필요할 때 본다. 지금 상태와 다르면 이 문서와 PACKAGE_RULES를 따른다.
