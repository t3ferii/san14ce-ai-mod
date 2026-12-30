# 기능 패키지 경계 (2026-12-12 사용자 결정으로 확정)

> **새 기능을 만들거나 다른 기능의 코드를 쓰려면 [NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md)를 읽는다.** 이 문서는 리팩토링(2026-12-12~16, 끝남)의 근거와 기록이다. 지금도 살아 있는 것은 2절 경계표(검사가 읽음)와 1.1~1.14절의 이유다. 2.1·2.2절, 4절의 보류·대기 숫자와 4.5절의 폴더 구조는 그때의 기록이다.

기능별 DLL 전환의 기준 문서다. 실행 파일 목록은 [SESSION_RULES](SESSION_RULES.md) §1, 계약 모양은 [MOD_MANAGER_DESIGN](MOD_MANAGER_DESIGN.md)을 따른다.

## 1. 경계 규칙

- 패키지 하나 = `SAN14F_<id>.dll` 하나 = `src/package_<id>.cpp` 하나 = `development/package_boundary.json`의 항목 하나. 묶음 안의 스위치는 여러 개여도 된다.
- 서로 직접 부르는 모듈(의존 그래프의 강하게 연결된 묶음)은 한 패키지에 둔다. 묶음을 풀기 전에는 쪼개지 않는다.
- 패키지끼리, 패키지와 Convenience 사이는 `SAN14_Host.dll` 서비스 창구(`svc_get`/`ext_list`)로만 연결한다. DLL 이름 찾기·`GetProcAddress`로 남의 내부 함수를 부르지 않는다.
- vtable 경합 칸(`LAYOUT_NEED_WHITELIST`)을 쓰는 기능은 Convenience 안 고정 썽크 표를 거쳐 패키지로 넘어간다.
- 세이브에 자료를 남기는 기능은 Host의 `save.plugin` 확장점으로 등록한다. 세이브 형식은 바꾸지 않는다.
- 크기 하한은 없다. 패키지 하나만 고쳤을 때 그 DLL 빌드와 검사가 1분을 넘으면 쪼갤 후보로 적는다.
- 패키지를 끄거나 빼면 원작 동작(또는 그 전에 깔린 모드 동작)으로 돌아가야 한다.

### 1.1 공유 상태는 Host 서비스로만 (2026-12-12 검토 C-2)

C++17 `inline` 전역과 `static` 전역은 **DLL 이미지마다 한 벌**이다. 같은 헤더를 패키지가 포함하면 아무도 돌리지 않는 자기 사본이 생긴다.

- 패키지는 `src/core_services.h`의 구독 목록에 직접 등록하지 않는다. 패키지가 포함하면 자기 사본에 등록하게 되어 아무도 부르지 않는다.
- 대신 Host 확장점으로 등록한다(1.5단계, 2026-12-14): `core.map_tick`, `core.domestic_tick`, `core.appear_prefetch`, `core.progress_flush`, `core.overlay`(계약은 `src/service_contracts.h`). Convenience가 준비 단계에서 자기 모듈을 넣은 직후, svc_install 로그 전에 Host에 등록된 항목을 같은 목록에 같은 규칙(order 순, 같은 order면 내장 모듈 먼저, 그다음 등록 순)으로 넣는다(`src/core_ext.h`). 그래서 패키지는 Convenience의 준비 전에 등록해야 하고(2단계 적재 순서), 늦게 등록하거나 빼면 다음 실행부터 반영된다. 실행 중 끄기는 항목의 `active()`로 한다. 등록된 것이 없으면 목록, 해시, 호출이 전과 똑같다(`tests/core_services_fixture.cpp`).
- ui_dialogs, delegate_panel, duel_grid는 아직 확장점이 아니다. 이것을 쓰는 모듈은 옮기기 전에 확장점을 먼저 만든다.
- 패키지는 `mod_features`를 따로 읽지 않는다. Convenience가 실행 중 값(양보 판정, 준비 실패로 끈 기능 반영)을 Host 읽기 서비스 `features.state` v1로 내놓고(1.5단계, `split_publish`에서 제공) 패키지는 그것만 본다. 이름은 `ModFeatures` 멤버 이름(`src/module_flags.h`)이고 1 켜짐, 0 꺼짐, -1 모르는 이름이다.
- 로그 상태, layout_client 핸들, 설정 캐시도 같다. 패키지 로그는 Host를 거쳐 남긴다.
- 이름으로 우리 DLL을 알아보는 곳은 1.5단계에 `SAN14F_*.dll`도 알아보게 했다. 단 같은 폴더에 있을 때만이다(`src/package_names.h`). Layout은 패키지 값이 들어 있는 칸을 "두 번째 주인"으로 보고 거절한다(외부 모드로 보고 뒤에 체인하지 않는다). ai_trace는 패키지 훅도 우리 훅으로 감싸고, path_fast 진단의 호출자 범위는 패키지를 5번부터 15번까지 넣고 `path_caller_dll`(번호, 이름 FNV)로 한 번 남긴다.
- **외부 모드 화이트리스트 칸은 패키지가 가질 수 없다.** 안개 1.7과 육아 모드는 칸에 든 포인터가 `SAN14_Convenience.dll`, `SAN14_CombatAI.dll`, `SAN14_CCZ.dll` 안일 때만 받아들인다(LAYOUT_DLL_COMPAT_DESIGN C-1). 그래서 Layout의 화이트리스트 판정(`Kind::Ours`)에는 패키지를 넣지 않았고, 경계표 검사 B7이 `layout_registry.h`의 `LF_*W` 줄을 가진 패키지 모듈을 잡는다. 그런 기능은 칸의 교체 함수(얇은 입구)를 Convenience에 두고 몸체를 Host 서비스로 부르게 나눠야 옮길 수 있다.
- 검사: `tools/check_duplicate_globals.py`(1.5단계에 만듦). DLL마다 오브젝트 폴더를 주면(`--dll SAN14_Convenience.dll=폴더 --dll SAN14F_x.dll=폴더`) 쓰기 가능한 구역(.data/.bss/쓰기 COMDAT)에 같은 이름으로 정의된 데이터가 두 DLL에 있을 때 실패한다. 외부 기호(inline 변수, extern 정의)와 파일 안 static을 모두 본다. 의도한 사본(DLL마다 따로 드는 주소 캐시 등)은 `--allow` 목록에 이유와 함께 적는다.
  - 리눅스에서 mingw-w64 오브젝트로 시험한 결과, 지금도 Layout·편집기·CCZ가 `game_addresses.h`의 함수 안 static(`ga::state_slow`, `ga::state_cache`, `ga::mcmp_at`의 색인)을 DLL마다 한 벌씩 가진다. 이것은 DLL마다 주소를 따로 푸는 의도한 사본이다. 허용 목록은 MSVC 기호 이름으로 적어야 하므로 2단계 첫 패키지 빌드 때 윈도에서 만든다.
- 알려진 예외: 편의 DLL의 편집기 로드 여부 확인(`native_core.inl`, 이름만 보고 함수는 부르지 않음). 편집기의 overlay 순서는 4.7단계에 `overlay.first`로 옮겼다.

### 1.2 구동 훅은 백엔드에 남긴다 (검토 C-1)

- 공용 구독 목록을 돌리는 훅(예: `map_tick`을 도는 fast_menu 훅), 두 모듈이 함께 쓰는 원작 자리(예: GA_1B4823 = face_keep·face_timing, GA_1EDC30 = district_intercept·sortie·tactic_priority), `module_registry.json`의 `after`·`seq` 관계는 **한 DLL 안에서만** 지켜진다.
- 그런 구동 훅은 Convenience(백엔드)에 남기고, 기능 부분만 패키지로 낸다. 같은 원작 주소를 두 DLL이 걸지 않는다는 SESSION_RULES §1 규칙은 그대로다.
- 5단계(묶음 이전) 전에 "서비스 구동자 감사"로 이런 자리를 모두 적고, 아래 경계표를 그 결과로 다시 짠다.
- 경계표 검사 도구: `tools/check_package_boundary.py`(1.5단계에 만듦). 표는 `development/package_boundary.json`이고, 패키지 사이 `depends`, 공유 원작 자리, 다른 DLL로 갈라지는 `after`, 아직 Host로 옮기지 않은 core_services 구독이 있으면 실패한다. 아직 풀지 않은 것은 표의 `pending`에 이유와 함께 적어야만 통과하고, 더는 맞지 않는 `pending` 줄도 실패한다. 표를 바꾸는 변경은 이 도구를 통과해야 한다.
- `terrain-edit`는 지형 엔진 전체를 소유하므로, s63a(2026-12-16)에 모듈을 둘로 나눴다. 엔진과 `.terrain` 저장은 `terrain-edit`(Convenience에 남음), 편집 화면은 `terrain-edit-ui`(패키지)다. 둘은 `src/terrain_edit_bridge.h`의 표 두 개로만 만난다.

### 1.3 Layout은 V1 끝에 칸만 덧붙인다 (검토 C-2)

패키지 훅을 우리 DLL로 알아보기(`is_our_dll`이 지금 Convenience·CombatAI·CCZ만 앎), owner 단위 해제(`unhook_owner`), overlay·wndproc 구독 해제는 Layout API V1 끝에 칸을 덧붙여서만 한다. 기존 칸의 뜻과 순서는 바꾸지 않는다.
ai_trace의 `mod_module`과 path_fast 호출자 범위도 패키지 DLL을 받게 같은 단계에서 고친다.

### 1.4 게시 시점 (검토 H-6)

패키지 install은 로더의 단일 게시(Convenience start 뒤 한 번) **전에** 끝난다. 실패한 패키지는 자기 묶음만 되돌리고, 다른 DLL의 게시 묶음은 그대로다. 게시가 두 번이 되는 구조는 만들지 않는다. 로더 모의 검사(`tests/layout_loader_mock.cpp`, `verify_layout_loader.py`)에 이 순서 검사를 더한 뒤에 첫 패키지를 낸다.

### 1.5 패키지 틀과 load_list.ini (2단계, 2026-12-14)

- 패키지 DLL은 `SAN14FeatureDescribe(abi)` 하나만 내보내고 `San14FeatureDescV1`(`src/package_api.h`: size, abi, id, start)을 돌려준다. id는 모듈 id(1..31자 인쇄 가능 ASCII)이고 Host owner 이름으로도 쓴다. `start(host)`는 로더 스레드에서 한 번 불리며, Host가 없으면 host가 nullptr다. false면 아무것도 등록하지 않은 것으로 본다.
- 설치기가 `AI_TacticsMod\load_list.ini`의 `[packages]`에 `SAN14F_<id>.dll=1`(켬) 또는 `=0`(설치됐지만 끔)을 적는다. 로더는 게임 시작 때 한 번 파일 순서대로 읽는다(`src/load_list.h`). 이름은 `SAN14F_` + 영문·숫자·밑줄 1~20자 + `.dll`(대소문자 무시, 31자 이하, 폴더 없음)만 받고, 값은 1이나 0만 받는다. 같은 이름의 두 번째 줄, 33번째 줄부터는 거부한다. 파일이나 구역이 없으면 패키지가 없고 로더는 전과 똑같다.
- 순서: Layout → Host → 편집기 → CombatAI·Convenience 적재 → 패키지(목록 순) → Convenience start → Layout 게시. 그래서 1.1의 core.* 등록과 Layout 등록이 같은 게시 묶음에 들어간다. Layout이 준비되지 않았거나 Convenience가 시작하지 않으면 패키지는 올리지 않고 건너뛴 것으로 남긴다.
- 기록: 목록의 줄마다 Layout 로그로 `package_load(위치, 상태)` 한 줄(owner = 파일 이름)을 남긴다. 상태는 1 시작, 2 꺼짐, 음수는 거부·실패 이유다(`load_list::Status`). 실패한 패키지는 다음 패키지를 막지 않는다.
- 검사: `tests/load_list_fixture.cpp`(줄 규칙, 순서, 실패, 건너뜀, 개수 한도. 리눅스 g++와 MSVC 둘 다 돈다), `verify_layout_loader.py`의 패키지 사례 6개(모의 패키지 `PackageMock*.dll`로 순서와 실패를 실제 로더에서 확인. 윈도에서만 돈다).

### 1.6 패키지 실행 틀: 설치 줄과 core.runtime (2단계 시범, 2026-12-14)

시범 caravan-stay를 옮기려고 보니, 기능 코드가 Convenience의 공유 상태 넷에 기대고 있었다. 패키지 DLL에서는 이것들이 아무도 채우지 않는 자기 사본이 된다.
- `mod_features`: 설정 창이 실행 중에 바꾼다.
- 로그: `log_path`, `diagnostic_logging`, `mod_step`.
- 훅 기록부(`patch_journal`): 설정 창이 기능을 끄고 켤 때 이 기록으로 훅을 뺐다 다시 건다.
- 주소 해석(`ga`).

또 Convenience는 설치 줄을 준비·게시 뒤 `split_activate`에서 표 순서대로 돌린다. 패키지는 그보다 먼저 시작한다. 그래서 패키지가 자기 `start`에서 훅을 걸면 순서, 로그, 실행 중 켜고 끄기가 모두 달라진다.

결정:

- **설치는 Convenience의 줄에서 한다.** 패키지의 `start`는 Host 확장점 `core.module` v1에 줄 하나(이름, install)를 더하기만 한다. 생성 표(`module_table_convenience.inl`)의 그 기능 줄은 이름, 순서, `wanted`가 그대로이고, install만 "등록된 패키지 줄을 부른다"로 바뀐다. 그래서 줄 순서, `feature_order` 해시, 기록부 범위(`split_install_row`), 설정 창의 끄고 켜기가 전과 같다. 패키지가 없거나 `load_list.ini`에서 꺼져 있으면, 그 줄은 아무것도 걸지 않고 `package_row_missing`을 한 줄 남긴다.
- **Convenience가 `core.runtime` v1을 내놓는다.** 준비 단계 앞에서 내놓아 패키지 install이 부를 때는 이미 있다. 담는 것:
  - 게임 이미지 주소.
  - `ModFeatures` 읽기 보기: Convenience 것을 가리키는 포인터와 크기. 크기가 다르면 패키지는 시작하지 않는다.
  - 로그 쓰기 `log(kind,a,b,c)`: Convenience의 `write_log_event` 그대로.
  - 훅 기록 `journal_note`: Convenience의 `patch_journal::note` 그대로.
  - 원본 보기 등 주소 해석에 필요한 것.
  - (s54b, 2026-12-15 appear-batch 때 덧붙임) 부대 등장 미리 요청 목록을 돌리는 함수 `appear_prefetch`(1.7절).
  - (s52a, 2026-12-15 name-lookup 때 덧붙임) 진단판 상태 셋: `[diagnostics] enabled` 칸, 로그 날짜 칸(`log_day`), 부대 등장 측정 칸(`appear_probe::current`, 부르는 스레드 것). 옮긴 코드가 `diagnostic_logging`을 읽어 진단 측정을 켜고, 날짜별로 묶고, 등장 단계에 이름 찾기 시간을 더하기 때문이다. 표가 이 칸들보다 짧으면(옛 Convenience) 패키지는 진단 꺼짐, 자기 날짜, 측정 없음으로 둔다. 배포판(로그 없음)에는 셋 다 없다.

  패키지는 이 표를 통해서만 공유 상태를 본다. 사본은 만들지 않는다.
- **옮긴 소스는 글자 그대로 둔다(3절 2층).** 패키지 TU는 `src/package_core.h`를 포함한다. 이 헤더가 `mod_features`, `log_event`, 기록부 기록을 `core.runtime`으로 돌려 준다. 그래서 `native_caravan_stay.inl`은 한 글자도 바뀌지 않는다.
- 진단판 비용 측정(`COST_SCOPE`)은 패키지 안에서는 재지 않는다. 진단 도구의 빈칸일 뿐 동작과 로그에는 영향이 없다. 필요해지면 `core.runtime`에 칸을 덧붙인다.
- `image`, `ga`의 함수 안 static처럼 DLL마다 따로 드는 읽기용 사본은 `check_duplicate_globals.py --allow`에 이유와 함께 적는다.
- 순서: (1) 계약과 Convenience 쪽 통로를 먼저 넣는다. 등록된 패키지가 없으면 동작과 로그가 전과 같다. (2) caravan-stay를 옮기고 `package_moves.json`, 빌드 작업, 설치기의 `load_list.ini`를 함께 고친다. (3) name-lookup도 같은 틀로 옮긴다(s52b).

구현 (2026-12-14, refactor/s51a 통로, s51b caravan-stay):

- 넘겨주기는 `native_core.inl`의 `SPLIT_PACKAGE` 갈래가 한다. 패키지 TU(`src/package_<id>.cpp`)는 `SPLIT_PACKAGE`를 정의하고 `native_core.inl`, `package_core.h`, 옮길 `.inl`을 차례로 포함한다. `mod_features`는 `(*package_features)`, `log_event`는 `core.runtime`의 log, `patch_journal::note`는 `journal_note`로 간다. 패키지에는 지형 엔진(`terrain_core.h`)과 설정 창(`settings_live.h`)이 들어가지 않는다. 쓰지 않는 `replace_call`(GA_D3510)도 빠진다. 그래서 훅 자리 수가 옮기기 전과 같다.
- `core.runtime` v1 끝 칸 `view_miss`: install 중 원본 보기가 어긋난 첫 주소를 Convenience로 돌려준다. `package_core::run`이 install마다 `ga::original_view`를 Convenience 것으로 맞추고, 끝나면 되돌린다.
- `features.json`의 `dll`은 `convenience` 그대로 둔다(설치 줄이 Convenience 표에 있다). 실제 자리는 `development/package_moves.json`(moves, owners)이 정하고, 훅 지도(`hookmap_extract.py`)는 `src/package_*.cpp`를 `SAN14F_<id>` 뿌리로 센다.
- 빌드: `tools/build_split.ps1`이 `src/package_*.cpp`마다 `SAN14F_<id>.dll`을 만든다(kernel32, user32만 링크). `verify_split_exports.py`는 내보내기가 `SAN14FeatureDescribe` 하나인지 본다.
- 설치: 관리.ps1(`SplitManage.ps1`)이 `SAN14F_*.dll`을 선택 모듈로 받고, Apply 때 배포에 든 패키지로 `load_list.ini`를 쓴다(UTF-16, 이미 0으로 꺼 둔 줄은 0 유지). Restore는 이 파일을 지운다. `install_local.py`는 `--modules ...,caravan-stay`로 패키지를 고르고, 되돌리기 때 이 파일도 설치 전으로 돌린다.

구현 (2026-12-15, refactor/s52a 통로, s52b name-lookup):

- name-lookup(`native_name_lookup.inl`, 훅 GA_E0BF80 한 곳)을 `SAN14F_name_lookup.dll`로 옮겼다. 설치 줄(seq 70)은 Convenience 표에 남고 `package_rows::install("name_lookup")`을 부른다. 패키지가 없거나 꺼져 있으면 훅이 걸리지 않고 원작 이름 탐색이 그대로 돈다(스위치를 끈 것과 같다).
- 이 모듈은 진단판에서 `diagnostic_logging`, `log_day`, `appear_probe::current`를 읽는다(일회 측정 name_lookup_shadow, 날짜별 묶음, 부대 등장 단계의 이름 시간). 그래서 s52a에 `core.runtime` 끝에 세 칸을 덧붙였다(위 "담는 것" 마지막 줄). `native_core.inl`과 `native_cost_profile.h`의 `SPLIT_PACKAGE` 갈래가 이 칸을 읽어서 옮긴 글자는 그대로다. 배포판 전처리 결과는 옮기기 전과 같고, 진단판은 넘겨주기 줄만 다르다.
- 진단판 비용 측정 `perf_name_lookup_entry`는 패키지 안이라 재지 않는다(위 `COST_SCOPE` 빈칸). `[diagnostics] cost_profile=1`일 때만 그 줄이 비용 기록에서 빠진다.

### 1.7 5단계 첫 묶음: SAN14F_perf (2026-12-15, s54)

4.6절 감사에서 걸린 것이 없는 묶음은 perf와 diag였다. diag(progress-log)는 줄도 훅도 없는 묶음 모듈이라 옮길 코드가 없어서, perf를 5단계 첫 묶음으로 옮긴다(FINAL_HANDOFF의 info → quick … 순서는 그때 감사 전 순서였고, info는 B2 2건이 아직 걸려 있다).

- 묶음 하나가 DLL 하나다: `src/package_perf.cpp` → `SAN14F_perf.dll`, 설치 id `perf`(`local_install.ps1 -Modules ...,perf`). 시범과 같은 틀(1.6절)이고, `start`가 옮긴 모듈마다 `core.module` 줄을 하나씩 등록한다. 줄의 owner는 그 모듈 id(`rank-fast`, `appear-batch`)다(s54c, `package_core::start_rows`가 줄의 owner로 등록. 시범 둘은 패키지 id가 곧 모듈 id라 전과 같다). 설치 기록 비교(`runtime_table.py`)가 옮긴 모듈마다 `core.module` 항목 하나를 그 모듈 id로 세기 때문이다.
- 모듈을 한 커밋에 하나씩 옮긴다. 각 커밋은 1.6절처럼 옮긴 글자를 그대로 두고, 등록표 install을 `package_rows::install(줄 이름)`으로 바꾸고, unity 칸을 빼고, `package_moves.json`에 모듈 → `SAN14F_perf`를 적는다.
- s54a: rank-fast(훅 GA_505D2, GA_50629, 설치 줄 seq 195). 읽는 공유 상태는 `image`, 주소, 로그, `log_day`(진단판 하루 집계)뿐이라 `core.runtime` v1 그대로 옮긴다.
- s54b: appear-batch(vtable 칸 GA_13DA350, 설치 줄 seq 190). 부대 등장 프레임마다 Convenience의 `appear_prefetch` 목록(face_keep 얼굴 미리 요청과 Host 등록 항목)을 부르고, 진단판에서는 등장 단계 측정 칸(`appear_probe::current`)을 직접 켜고 끈다. 그래서 `core.runtime` 끝에 `appear_prefetch`(그 목록을 돌리는 함수, 모든 빌드)를 덧붙였고, 패키지 쪽 `appear_probe::current`는 읽기에 더해 쓰기도 Convenience 칸으로 간다(`native_cost_profile.h`). 패키지는 목록을 따로 두지 않는다(`package_core.h`의 `services::run_appear_prefetch`는 받은 함수만 부른다). 이 칸이 없는 옛 표면 미리 요청을 하지 않는다(face_prefetch를 끈 것과 같다). 배포판 전처리 결과는 옮기기 전과 같고, 진단판은 넘겨주기 줄만 다르다. 진단판 비용 측정 `appear_batch_frame`은 패키지 안이라 재지 않는다(1.6절 `COST_SCOPE` 빈칸).
- s54d: path-fast(훅 GA_184D60, GA_1857B5, 설치 줄 seq 170)와 path-count(GA_184D60을 나눠 씀, 진단판만, seq 180)를 한 커밋에 옮긴다(같은 자리라 한 덩어리). `native_path_fast.inl`·`native_path_count.inl`의 본문 조건이 `SPLIT_BASE`에서 `SPLIT_PACKAGE`로 바뀐다. Convenience는 `native_path_fast.inl`을 본문 없이 계속 넣어 `path_fast_guards_match`(prepare와 `split_live_path_guard`)만 쓰고, 패키지 안의 `movement()`도 본문과 같은 조건으로 막았다(MSVC /we4505의 안 쓰는 정적 함수 오류). `core.runtime` 끝에 세 칸을 덧붙였다: `leg_sink`(move_days 칸의 주소, 패키지는 `move_days::leg_sink`를 이 칸 읽기로 둔다), `progress_profile`·`progress_scope`(진단판만, 경로 횟수 설치가 읽는 progress_native 상태). 경로 횟수의 하루 집계는 Convenience 표의 `progress_flush` 구독 대신 패키지 `start`가 Host `core.progress_flush` 확장점으로 등록한다(owner `path_count`, order 10, 그 목록의 유일한 항목이라 순서와 `svc_install` 해시가 같다). 그래서 `switch_links.json`의 path_count → progress_flush 줄은 지웠다(옮긴 뒤로 표에 없는 구독). 배포판·진단판 전처리 결과는 넘겨주기 이름(`package_log`, `package_features`)과 비용 칸 번호만 다르다. 달라지는 것 하나: compat_report의 yield 줄에 적히는 부른 DLL 이름이 `SAN14F_perf.dll`이 된다. 호출자 범위(`package_names::beside`)와 `mod_setting`은 패키지 자신의 폴더를 읽어 같은 폴더라 같다.

### 1.8 패키지가 Layout에 훅을 등록하는 틀 (2026-12-15, s55a)

- 패키지도 `native_layout_client.inl`을 넣고(`LAYOUT_ROUTED`), 그 안의 `get`·`remember`·`current_mark`·`rollback_to`는 Convenience의 것으로 넘긴다(`core.runtime` 끝에 덧붙인 `layout_api`·`layout_remember`·`layout_mark`·`layout_rollback`, `package_core.h`의 `package_layout`). 그래서 옮긴 모듈이 등록한 Layout 핸들은 Convenience의 핸들 목록(Transaction, split_rollback의 cancel_all)과 같은 스레드에서 설치 중인 줄의 patch_journal(모드 창 실시간 끄고 켜기)에 옮기기 전과 똑같이 들어간다. 패키지는 Layout 로그 받는 곳(connect_log)을 바꾸지 않는다. 오래된 core.runtime(칸 없음)이면 Layout이 없는 것처럼 등록이 0을 돌려 그 줄의 설치가 실패한다.
- `bridge_cell(name)`: Convenience에 남는 코드가 읽고 옮긴 모듈이 쓰는 함수 포인터 칸의 주소. 첫 이름은 `domestic_shortcut.city_rows`(지형 편집기의 도시 트리 메뉴가 읽는다). 패키지 쪽 `domestic_shortcut_bridge::city_rows`는 이 칸을 읽고 쓰는 작은 객체라 모듈 본문은 그대로다.
- 화이트리스트 칸(`LF_*W`)은 여전히 패키지가 가질 수 없다(1.1절). 그건 3번째 틀(중계 썽크)에서 다룬다.
- s55a: 첫 소비자로 domestic-shortcut(설치 줄 seq 251, Layout 훅 8개, owner `domestic_shortcut`)을 새 묶음 `SAN14F_advisor.dll`(`src/package_advisor.cpp`, 설치 id `advisor`)로 옮긴다. 설치 줄은 `package_rows::install("domestic_shortcut")`의 결과를 그대로 돌려줘서, 등록이 실패하면 옮기기 전처럼 refused(두 스위치 끄기)가 돈다. `native_ui_callable.inl`(게임 std::function 모양, 상태 없음)은 패키지에도 넣는다.

### 1.9 화이트리스트 칸의 중계 입구와 빌려주는 칸 넷 (2026-12-15, s56a)

- 틀 3: `LAYOUT_NEED_WHITELIST` 줄(`LF_CW`·`LF_CYW`)은 다른 모드가 칸의 DLL 이름을 보므로 SAN14_Convenience.dll 안의 함수여야 한다. 패키지의 `native_layout_client.inl`은 이런 줄을 등록할 때 `core.runtime` `layout_entry(칸, 교체 함수)`로 Convenience의 고정 함수(`src/package_entry.h`)를 받아 그 주소를 등록한다. 그 함수가 패키지의 교체 함수를 부른다. 옮긴 글자는 그대로다. 칸 하나에 입구 하나이고, 같은 칸을 다시 등록하면 같은 입구의 대상만 바뀐다. 입구는 레지스터 인자 네 개와 RAX만 넘긴다. 인자가 다섯 개 이상이거나 실수 인자인 칸에는 쓸 수 없다.
- `enabled_flag`: Convenience의 `enabled`. 패키지의 `enabled`는 이 칸을 읽는 객체다(옮긴 모듈 일부가 자기 `enabled`를 따로 가져서 매크로로 하지 않았다). 칸이 없으면 0이라 훅은 원작으로 넘긴다.
- `original_byte`: Convenience의 `patch_journal::original_byte`. 모드 창에서 늦게 켤 때, 우리 다른 훅이 이미 고친 함수의 원본 해시를 같은 값으로 보게 한다.
- `cost`(`San14CostProfileV1`): 패키지의 `COST_*` 측정을 Convenience의 비용 기록으로 보낸다. function_cost·function_stall 줄, 스코프 겹침, 공용 장부, 논리 스레드 표시가 옮기기 전과 같다. 1.6절에 적은 `COST_SCOPE` 빈칸은 이것으로 없어졌다(옮긴 모듈 전부). 배포판에는 없다.
- 충돌 진단기(`native_crash_diagnostic.inl`)는 패키지에 넣지 않는다. 설치하는 쪽은 Convenience뿐이다.
- s56b: 첫 소비자는 speed-buttons(설치 줄 seq 80, Layout 훅 4개, owner `speed_buttons`)다. 새 묶음 `SAN14F_quick.dll`(`src/package_quick.cpp`, 설치 id `quick`)로 옮긴다. 화이트리스트 칸은 `development/package_boundary.json`의 `relay_entries`에 인자 수와 이유를 적는다. 적지 않으면 경계 검사 B7이 막는다.

### 1.10 세이브 확장점 core.save_plugin (2026-12-15, s56c, 4단계 틀)

- 세이브마다 쓰는 모드 파일(`<세이브>.<sha256>.<확장자>`)의 목록은 Convenience 하나뿐이다(`merit_sidecars`, `src/save_host.h`). 패키지는 `core.save_plugin`에 항목(`San14CoreSavePluginV1`)을 등록하고, Convenience가 prepare에서 그 목록에 넣는다(`src/core_ext_save.h`). 자리 번호(order)와 이름(owner)이 전과 같으면 쓰는 순서, 목록 파일(`.sidecars`), 로그의 번호, `svc_install 5` 해시가 전과 같다.
- 패키지 쪽은 옮긴 글자의 `save_host::SidecarPlugin`을 `package_save::entry<&플러그인>(자리)`로 감싼다(`src/package_save.h`). `std::string`과 예외는 DLL을 넘지 않는다. 스냅샷 실패는 false로 돌려주고, Convenience 쪽이 그 세이브의 항목을 FAILED로 적는다.
- 세이브와 불러오기는 그 기능의 설치 줄이 돌기 전에도 온다(스위치가 꺼져 있을 때). 그래서 감싼 함수는 먼저 `package_core::ensure_bound`로 `core.runtime`을 붙인다. 붙지 않으면 OFF로 답한다.
- 패키지 DLL이 없으면: 목록 파일에 그 항목이 없다(OFF가 아니다). 이미 있는 파일은 그대로 두고, 그 사이에 저장한 세이브에는 그 기능의 파일이 없다. 패키지가 돌아오면 전에 쓴 파일을 다시 읽는다. 모의 검사 `tests/save_host_fixture.cpp`가 8가지 경우에 내장 항목과 로그·호출 순서·파일·목록 파일이 같은지 본다.

### 1.11 공용 창 부품 ui_links (2026-12-15, s56c)

- `core.runtime`의 `ui_links`(`San14UiLinksV1`)는 여러 모듈이 함께 쓰는 Convenience의 창 부품을 빌려준다: 군사보고 덧그림의 알림과 입력 막기, 군사보고 카드 줄, 숫자 판, 코드로 그리는 검색칸, 위임 창의 입력 줄. 패키지에서는 `src/package_ui_links.h`가 옛 이름(`briefing_overlay`, `unified_dialogs`, `drawn_field`)을 그대로 준다.
- 상태는 Convenience에 하나만 있다. 검색칸은 무장 찾기(자리 0)와 위임의 제외 고르기 창(자리 1)이 같은 사본을 쓴다.

### 1.12 허브가 직접 준비·게시하는 기능: core.stage (2026-12-16, s57)

- 능력치 200·성장(stage `stats200`, 2026-12-28에 `modpack`에서 나눔), 콜라보 칸·명승 넘김(stage `modpack`), 개성 9칸(stage `traits9`)에는 설치 줄이 없다. 설치 허브(`native_split_install.inl`)가 자기 준비 단계와 게시 단계 한가운데서 직접 불렀다. 옮긴 뒤에도 같은 자리에서 부른다: 패키지가 `core.stage`에 항목(`San14CoreStageV1`: prepare, publish)을 등록하고, 허브 쪽 `src/modpack_stage.h`의 네 함수(옛 이름·옛 결과)가 그것을 부른다. 그래서 등록 순서와 로그 줄 순서가 그대로다.
- Convenience에 남는 것: 스위치, 다른 모드에 양보, 시작 바이트 검사(`stats200_guards_match`, `modpack_guards_match`, `traits9_guards_match`와 자리 표), `feature_off` 번호, `modpack_installed` 로그. `native_modpack.inl`과 `native_traits9.inl`은 검사 부분만 Convenience에서 컴파일하고, 몸체는 `SPLIT_PACKAGE`와 주소 검사 픽스처(`SPLIT_FIXTURE_MODPACK`)에서만 컴파일한다.
- 나눠 쓰는 칸은 Convenience의 것 하나를 `bridge_cell`로 빌린다(`src/modpack_bridge.h`, `src/person_list_tables.h`): 일기토 9칸 표식 연결(`duel_grid`), 개성 일람 표(`person_list_tables.traits9`, 무장 찾기가 읽음), 명승 보고 여부(`scenery_collect_live`, 군사보고가 씀), 콜라보 해금(`collab.bootstrap`, 개성 툴팁의 첫 틱이 부름). 안 붙은 칸은 조용히 틀리므로 진단판은 게시 때 `modpack_bridge`에 붙은 칸의 비트(63 = 모두)를 적는다.
- 패키지 DLL이 없거나 `core.runtime`이 맞지 않으면: 능력치 200·성장·명승 넘김·개성 9칸 스위치를 검사 전에 끈다(`modpack_stage::switch_off_missing`). 그 자리는 원작 그대로다. 개성 툴팁은 Convenience의 것이라 남고, 콜라보 기록 칸과 해금만 빠진다. 로그는 `package_row_missing`(hex 1) 한 줄이고 `feature_off`는 쓰지 않는다. `tests/host_consumers_fixture.cpp`가 다섯 호출 자리 모두 고정한다.

### 1.13 설치 줄 없는 콜백을 패키지로 옮기기 (2026-12-16, s60a)

- army-label은 설치 줄이 없고 공용 구독(`map_tick`, `overlay`)만 있다. 이런 모듈은 `start`에서 `core.map_tick`·`core.overlay` 항목만 등록한다. 항목의 owner(모듈 id의 `-`를 `_`로 바꾼 것)·order·gate_order를 옛 생성 줄과 같게 두면 부르는 순서와 `svc_install` 해시가 그대로다. 설치 줄도 있는 모듈(route-display)은 둘 다 등록한다.
- 항목은 Convenience의 준비 단계에서 목록에 들어가고 스위치가 꺼져 있어도 불린다(옛 줄과 같다). 설치 함수가 돈 적이 없을 수 있으므로 **모든 콜백은 먼저 `package_core::ensure_bound()`를 부른다.** `map_tick`은 UI 스레드, `overlay`는 Present 스레드라 동시에 처음 불릴 수 있다. `bind`는 빌린 칸을 다 채우고 release fence 뒤에 `image`를 쓰고, `ensure_bound`는 `image`를 보고 acquire fence를 지난다.
- 다른 기능이 읽던 「이 자리의 CALL이 우리 것인가」는 표를 빌리지 않고 **함수 칸 하나**로 바꾼다. 군사 보고의 시작 검사가 `services::diplomacy_phase_link(phase_call)`로 묻고, 패키지는 설치 때 `FnCell`로 답 함수를 넣는다. 칸이 비었으면(패키지 없음, 스위치 꺼짐) 답은 「아니오」이고 옛 코드의 「게시한 연결 없음」과 같다.
- 헤더의 `static` 변수는 DLL마다 따로 생긴다. `move_days_core.inl`의 `leg_sink`처럼 **한쪽이 쓰고 다른 쪽이 읽는 변수**는 빌린 칸을 거쳐 쓴다(패키지에서는 `LegSinkCell`; `leg_sink` 자체는 2026-12-22 report1222-3에서 없앰, 예시로만 남김). 그냥 두면 오류 없이 조용히 안 된다.
- `services::FnCell<F>`는 `package_core.h`에 있다(s60a에 `modpack_bridge.h`에서 옮김).
- 도구: `runtime_table.py`는 설치 줄이 없는 옮긴 모듈을 `core.*` 항목의 owner로 인정한다. 패키지 DLL은 `gdi32.lib`도 링크한다.
- 켜짐 스위치를 겸하는 공용 구동(예: `damage-preview`의 프레임 일이 army-label·route-display 스위치도 본다)은 `development/switch_links.json`에 `flag` 줄로 적는다.

### 1.14 논공과 세이브 호스트 나누기, 시작 검사까지 패키지에 묻기 (2026-12-16, s61)

- **세이브 호스트는 새 모듈 `save-host`로 Convenience에 남는다**(s61a, `src/native_save_host.inl`·`src/native_save_host_links.inl`, 스위치 없음). 저장·불러오기 훅, 아카이브 다리, sidecar 목록, 시작 상태 보호가 들어 있고 모든 sidecar의 뒷단이다. 논공에는 `.meritbond` 플러그인과 논공 효과만 남겼다.
- **논공은 `SAN14F_merit.dll`로 옮겼다**(s61b, `src/package_merit.cpp`). 허브는 스위치, 통합패치 선택, 준비·게시 자리, 기록장 줄, `feature_off` 번호만 갖고 `core.stage "merit"`로 묻는다(`src/merit_stage.h`, 비트는 `src/merit_parts.h`).
  - 준비 비트: 시작 검사(`kGuards`), 연결 준비(`kLinks`). **시작 검사도 비트 하나다.** 그래서 허브에는 논공의 주소 표가 남지 않는다.
  - 게시 비트: 연결 게시(`kLinks`), 통합패치 검사를 기다리는 중(`kIcPending`), 나중 두 자리(`kLate`), 되돌리기(`kRestore`), 열전 휠 훅 끄기(`kScrollStop`).
- 논공의 썽크는 허브의 공용 중계 페이지가 아니라 **패키지가 할당한 페이지 하나**에 있다. 쓸 때만 쓰기 권한을 주고 끝나면 실행·읽기로 되돌린다. 모드 창에서 다시 켜면 같은 페이지를 쓴다.
- 화이트리스트 칸 `GA_1416690`은 중계 입구(1.9절)다. `.meritbond`는 `core.save_plugin` 자리 30번이라 쓰는 순서와 파일 바이트가 전과 같다(`tests/merit_save_fixture.inl`이 확인).
- **`SAN14F_merit.dll`이 없거나 0이면** 논공 스위치가 시작 검사 전에 꺼진다(`package_row_missing` 한 줄). 새 저장에는 `.meritbond`가 없고, 그 세이브를 나중에 불러오면 논공 기록이 빈다. 원작의 친애 칸은 `.s14`에 남는다. 다른 sidecar는 그대로 저장된다.
- `package_save.h`: 허브에 묶이지 못한 패키지의 플러그인은 snapshot도 restore도 하지 않는다. 묶이기 전에는 `image`가 없어 게임을 읽을 수 없다.
- 픽스처는 논공 본문을 자기 번역 단위에 컴파일하고 같은 stage 함수를 직접 부른다. `module_registry.json`의 unity 줄은 `!defined(SPLIT_BASE) || defined(SPLIT_MODULE_FIXTURE)`일 때만 들어간다.
- 도구: `hookmap_extract.py`는 패키지의 `ROUTE_VT`를 Layout 경유로 센다. `package_moves.json`에 `renamed`를 더했다(두 지문 사이에 모듈을 나눈 자리. 새 기준을 뜨면 지운다).

### 1.15 인사·내정·포상 묶음과 도시 틱 구동부 (2026-12-16, s62)

- **도시 틱 훅(GA_297070)은 새 모듈 `domestic-tick`으로 Convenience에 남는다**(s62a, `src/native_domestic_tick.inl`, 스위치 없음). 묶음은 구동 훅을 갖지 않고 `core.domestic_tick` 항목 셋(awards 10, injury 20, domestic 30)으로 참여한다. domestic은 원작 처리 앞뒤에 모두 참여한다. 등용 화면·알림의 주소 표는 `native_adapter.cpp`에서 `src/native_recruit_links.inl`로 나눴다.
- **여섯 모듈은 `SAN14F_personnel.dll`로 옮겼다**(s62b, `src/package_personnel.cpp`). 허브는 스위치 14개, 준비·게시 자리, 기록장 줄, `feature_off` 번호, 게시 단계 번호(2, 4~8, 16)만 갖는다. 단계마다 비트 하나(`src/personnel_parts.h`)를 정하고 `core.stage "personnel"`로 묻는다(`src/personnel_stage.h`). 실제 일은 `src/native_personnel_stage.inl`이 한다.
  - 비트 14개: 명령서 비용, 예산, 인구, 내정 AI 노드 둘, 등용 화면, 등용 알림, 컴퓨터 등용, 부상 보호, 약초·시정, 부상과 군단이 나눠 쓰는 칸 둘, 명품, 군단 내정.
  - 순서 비트: `kGuard`(준비 호출에서 시작 검사만), `kRestore`(게시 호출에서 되돌리기).
- **한 단계가 기록장 줄 여러 개에 쓴다.** 부상 보호는 칸마다 줄이 달라야 모드 창에서 따로 끌 수 있다. 그래서 `core.runtime`에 `journal_scope`를 더했다. 패키지 안의 `patch_journal::Scope`도 허브 기록장의 줄을 바꾼다. 묶이지 않으면 허브가 연 줄에 그대로 쓴다.
- `core.runtime`에 칸 둘을 더 붙였다.
  - `phase_slot`: 호출 스레드의 `native_phase` 칸. 패키지의 `NativePhase`가 이 칸을 쓴다. 그래서 튕김 기록의 단계 이름이 전과 같다.
  - `departure_scope`: 전투 DLL의 출진 범위 표시(`SplitCombatApi::departure_scope`). 전투 DLL을 쥔 쪽은 허브라서 허브가 전달한다.
- 명품 창의 휠은 `package_ui_links.h`의 `briefing_overlay::hold_input_mode`로 잡는다. `.warehouse`는 `core.save_plugin` 자리 40번이라 파일 바이트와 쓰는 순서가 전과 같다.
- 실행 표 도구: 여섯 모듈이 단계 줄 하나(owner `personnel`)를 함께 쓴다. `package_moves.json`의 `stage_of`에 그 관계를 적는다. 적지 않으면 `runtime_table.py`가 나머지 모듈의 줄이 빠졌다고 잘못 알린다.
- **`SAN14F_personnel.dll`이 없거나 0이면** 스위치 14개가 시작 검사 전에 꺼진다(`package_row_missing` 한 줄). 새 저장에는 `.warehouse`가 없다.
- **다른 `ModFeatures`로 만든 패키지는 빈 `kGuard` 호출로 먼저 찾는다.** 비용·예산·인구는 코어 단계라 게시 중에 거절되면 편의 DLL 전체가 멈춘다. 그래서 시작 검사 전에 한 번 묻고, 거절하면 없는 것으로 본다.
- **옮긴 파일이 정의하던 매크로를 허브가 `#ifdef`로 읽고 있었다**(`CORPS_DOMESTIC_HOOKS`). 파일이 빠지면 허브의 그 줄은 오류 없이 사라진다. 옮기기 전에 옮길 파일의 `#define` 이름을 모두 grep한다(MOD_DEV_LESSONS G33).

### 1.16 전법 묶음 (2026-12-16, s62c)

- **네 모듈은 `SAN14F_tactics.dll`로 옮겼다**(`src/package_tactics.cpp`): drag_learn(끌어 배우기), trait-hover(개성·전법 툴팁), tactic-priority(출진 화면의 전법 우선순위), ambush(매복기동·파괴공작 제안). 서로 부르는 곳은 같은 DLL 안이라 그대로다.
- 설치 줄 넷은 Convenience 표의 제자리에 남고 설치만 `core.module`로 부른다. 그래서 순서(battle_deaths → trait_hover → traits9_screens, advisor_briefing → ambush)와 모드 창의 켜고 끄기가 전과 같다.
- **툴팁의 시작 검사는 `core.stage "trait_hover"`로 묻는다**(`src/trait_hover_stage.h`). 상대 모드에 양보할지 정하는 값 둘은 허브에 남는다. 패키지는 그 값을 이름 붙은 칸(`trait_hover.yield`, `collab.yield`)으로 읽기만 한다.
- **매복기동이 군사 보고와 건물파괴에 넘기는 것은 이름 붙은 칸이다**: `advisor_bridge.ambush`, `building_destruction.ticket_use`, `building_destruction.ticket_ready`. 헤더의 `inline` 변수를 그대로 쓰면 패키지 쪽 사본에만 값이 들어가고 군사 보고는 계속 비어 보인다. 그래서 `advisor_ambush_bridge.h`는 패키지에서 그 이름을 칸으로 만든다.
- `AmbushHooks`에서 `std::wstring`을 뺐다. 글은 읽는 쪽이 준 함수로 건넨다. 첫 칸은 크기이고, 크기가 다르면 군사 보고는 그 표를 쓰지 않는다.
- `ui_links`에 `briefing_toast_for`(보여 주는 시간 지정)를 더했다. `.tactics`와 `.ambush`는 `core.save_plugin` 자리 20번과 60번이다.
- 한도: 설치 줄 16 → 24, 저장 항목 6 → 8. s62에서는 사이의 도우미 `host_services::list`가 16칸으로 잘라 17·18번째 줄(개성·전법 툴팁, 군사 제안)이 설치되지 않았다. s62d에서 그 중간 한도를 없앴다. 넘친 수는 `package_rows_over`(0 = 설치 줄, 1 = 단계)와 `svc_ext`의 거절 수로 남고, `gen_module_table.py --check`가 옮긴 줄 수와 `kMax`를 비교한다(MOD_DEV_LESSONS G34).
- **`SAN14F_tactics.dll`이 없거나 0이면** 네 기능이 설치되지 않는다. `tooltip_collab`은 켜진 채 남아 콜라보 기록 칸은 그대로지만, 툴팁과 그 첫 틱이 하던 잠금 해제는 없다. 새 저장에는 `.tactics`와 `.ambush`가 없다.

### 1.17 군사 묶음: 지형 편집 화면과 군사의 열흘 보고 (2026-12-16, s63)

- **남은 두 모듈을 `SAN14F_advisor.dll`로 옮겼다**(`src/package_advisor.cpp`): terrain-edit-ui(s63b), advisor-briefing(s63c). 이 묶음으로 5단계에서 옮길 모듈 29개가 모두 패키지에 있다.
- **지형은 엔진과 화면으로 나눴다**(s63a). 칸 지형 엔진, 렌더, 홍수·계절, `.terrain` 저장은 terrain-edit로 Convenience에 남는다. 편집 메뉴와 칸 고르기는 terrain-edit-ui다. 둘은 `src/terrain_edit_bridge.h`의 표 두 개(`terrain_edit.engine`, `terrain_edit.screen`)로만 만난다. 그래서 패키지가 없어도 저장된 지형과 편집기 지형은 그대로 보인다.
- **군사보고를 그리는 공용 오버레이는 Convenience에 남는다**(shared-overlay). 조조전 창과 일기토 창도 같은 오버레이를 쓰기 때문이다. 보고는 `src/advisor_overlay_bridge.h`의 표로 오버레이를 부른다.
  - 화면 모델 `Model`에는 `std::wstring`과 `std::vector`가 있어 그대로 넘기지 않는다. 포인터와 개수만 있는 `ModelView`로 펴서 넘기고, 오버레이 쪽이 자기 사본에 옮겨 적는다.
  - 모델이 바뀌지 않은 프레임에는 사본을 만들지 않는다(`Sender`가 지난 모델과 비교한다).
  - `Model`에 필드를 더하면 `advisor_overlay_model.h`의 `fields()`가 컴파일되지 않는다. 그때 `ModelView`, `flatten`, `rebuild`, 픽스처의 바꾸기 목록을 함께 고친다.
- **허브가 보고를 부르는 곳은 `src/advisor_briefing_stage.h` 하나다**: 시작 검사(`core.stage "advisor_briefing"`), 주 화면 프레임, 보고 줄 추가, 통합패치 뒤 늦은 게시, 바로 적용의 「다 끝났나」. 패키지는 `src/advisor_report_bridge.h`의 표(`advisor_briefing.report`)를 준비 단계에서 건다.
- `ic_gate::late`처럼 헤더에 있는 `inline` 변수는 패키지에서 사본이 된다. 패키지는 이름 붙은 칸 `ic_gate.late`로 Convenience의 값을 읽는다.
- **`SAN14F_advisor.dll`이 없거나 0이거나 표 크기가 다르면** 군사의 열흘 보고 스위치를 끈 것과 같다. 그 스위치에 기대는 것(명승지 연출 생략, 부동산 계획의 지형 변경, 군사 제안과 그 안의 건물파괴 성공권, 합쳐진 briefing16)도 함께 꺼진다. 이 목록은 `tests/verify_advisor_briefing.py`가 손자 스위치까지 따라가며 고정한다. 로그는 `package_row_missing` 한 줄이다. 내정 단축도 이 DLL에 있으므로 함께 없어진다.

### 1.18 릴레이 일기토 (2026-12-16, s64)

- **묶음 밖에서 처음으로 떼어 낸 기능이다**(`src/package_duel.cpp` → `SAN14F_duel.dll`). 4절의 조건 (1) 「설치기에서 사용자가 따로 켜고 끄는 기능」에 맞는다. 모듈 `duel-relay`를 convenience-misc에서 먼저 나누고(s64a), 그 모듈을 옮겼다(s64b).
- **경계:** 밖에서 일기토를 부르는 곳은 둘뿐이다. 설치 줄 `duel_multi`(`core.module`)와 덧그림 줄 `duel_digits`(`core.overlay`, 순서 35, 관문 50)다. 이름 붙은 칸이나 새 서비스는 만들지 않았다.
- **덧그림 자리:** `core_ext.h`의 패키지 덧그림 자리는 4칸(`kOverlaySlots`)이고 이제 3칸을 쓴다(army_label, route_display, duel_digits). 넘치면 그 줄은 거절되고 `svc_ext`의 거절 수에 나온다. 5번째를 옮기기 전에 칸을 늘린다.
- **창:** 명령 창과 아래 체력바는 Layout 창 API(`ui_window`, `ui_duel_gauge` 등)로 만든다. 패키지도 같은 클라이언트(1.8절)로 부르므로 UI 소유자와 해제 순서가 같다.
- **다른 모드와의 순서:** 통합패치의 시작 검사 뒤로 미루는 것과 FPS120 뒤에 이어 거는 것은 허브가 줄 이름(`duel_multi`)으로 정한다. 줄이 Convenience 표에 남아 있어 그대로 동작한다.
- **헤더를 남에게 기대지 않는다:** `drawn_field.h`는 일기토 소스가 넣던 `<d3d11.h>`에 기대고 있었다. 일기토가 빠지자 편의 DLL이 컴파일되지 않았다. 이제 자기가 쓰는 헤더를 직접 넣는다.
- **실측:** 편의 DLL 주 단위 컴파일은 12.1초에서 11.0~11.2초로 줄었다. 일기토만 고칠 때의 컴파일은 패키지 단위 6.6초다.
- **`SAN14F_duel.dll`이 없거나 0이면** 릴레이 일기토 스위치를 끈 것과 같다. 모든 일기토가 원작대로 돈다. 로그는 `package_row_missing` 한 줄이다.

## 2. 경계표

| 파일 | 담는 기능(모듈 id) | 옮기는 단계 | 비고 |
|---|---|---|---|
| `SAN14_Layout.dll` | layout, layout-registry, shared-overlay | 그대로 | 고정 |
| `SAN14_Host.dll` | host | 1단계 새로 | 고정, 기능 코드 없음 |
| `SAN14_Convenience.dll` | core, ui-common, convenience-misc, progress-native, field-io-revision, wall-age-save, area-index, fast-menu, layout-wait, ai-trace, face-keep, district-intercept, region-officers, lord-change, expert-combat 등 묶음에 없는 기능, terrain-edit(지형 엔진과 .terrain 저장, s63a에 편집 화면을 뗌) | 남음 | 공용 백엔드와 구동 훅(1.2). ai-trace·face-keep은 GA_1B4823을, district-intercept는 CombatAI sortie와 GA_1EDC30을 나눠 써서 남김(4.6절). region-officers는 화이트리스트 칸 6곳 때문에 남김. convenience-misc에는 s64에 일기토를 뗀 뒤 작은 기능 둘(거점 자동점령 연출 단축, 자동저장 압축)과 진단 하나만 있다. 더 나누지 않는다 |
| `SAN14_CombatAI.dll` | ai, sortie, combat-rebuild, field-activity, small-army-campaign, campaign-revision, ambush-combat | 그대로 | 고정 |
| `SAN14_CCZ.dll` | ccz-sprites | 그대로 | 고정 |
| `SAN14_ScenarioEditor.dll` | scenario-editor | 1단계에 연결만 바꿈 | 고정 |
| `SAN14F_adjacency.dll` | adjacency-ramp | 새 기능(2026-12-26) | 인접 지역 효과를 지역마다 천천히 채움. 숙련 설정 훅과는 칸 `adjacency_ramp.score` 하나로 잇는다 |
| `SAN14F_caravan_stay.dll` | caravan-stay | 2단계 시범, 옮김(s51b) | 말단. 설치 줄은 Convenience 표에 남고 `core.module`로 부른다(1.6절) |
| `SAN14F_encircle.dll` | encircle-helper | 새로 만듦(2026-12-18, encircle1218) | 포위점령 도우미. 자기 훅 셋(Layout `encircle_button`: 오른쪽 위 버튼 줄의 만들기·없애기, 2026-12-24; `encircle_ground`: 매 프레임 지도 층 정하기 CALL `18D6E9`, 2026-12-26)과 지도 틱(`core.map_tick`), 덧그림·입력(`core.overlay`), 입력 막기(`package_ui_links.h`)만 쓴다. 포위 계산은 상태 없는 공용 헤더 `src/encircle_core.h`라서 다른 DLL은 이 DLL을 부르지 않고 헤더를 포함한다 |
| `SAN14F_hire.dll` | hire-editor | 새로 만듦(2026-12-17, hire1217) | 고용무장 편집기. 규칙 훅 8자리(원작 호출 자리)는 이 DLL 소유. 시작 화면 줄은 Convenience(`native_ccz_title.inl`)가 만들고, 창은 이름 붙은 칸 `hire.title`(`hire_title_bridge.h`)로 부른다 |
| `SAN14F_name_lookup.dll` | name-lookup | 2단계 시범, 옮김(s52b) | 말단. 설치 줄은 Convenience 표에 남고 `core.module`로 부른다(1.6절) |
| `SAN14F_tactics.dll` | tactic-priority, trait-hover, drag_learn, ambush | 5단계, 옮김(s62c, 1.16절) | tactic-priority가 trait-hover(13곳)·drag_learn(6곳)을, ambush가 tactic-priority(4곳)를 부른다. ambush → advisor-briefing은 이름 붙은 칸으로 끊었다. trait-hover → modpack-v16은 s57에 끊었다(1.12절) |
| `SAN14F_advisor.dll` | advisor-briefing, terrain-edit-ui, domestic-shortcut | 5단계, 옮김(s55a domestic-shortcut, s63b terrain-edit-ui, s63c advisor-briefing, 1.17절) | terrain-edit-ui가 advisor-briefing의 도시 기억과 domestic-shortcut의 메뉴 줄을 쓴다. 지형 엔진(terrain-edit)은 Convenience에 남김 |
| `SAN14F_personnel.dll` | personnel, injury, corps-domestic, domestic, awards, recruitment | 5단계, 옮김(s62b, 1.15절) | personnel·injury·corps-domestic은 같은 vtable 칸을 나눠 써서 한 덩어리. 나머지는 personnel을 부른다. 도시 틱 훅은 모듈 domestic-tick으로 Convenience에 남음 |
| `SAN14F_merit.dll` | merit | 5단계, 옮김(s61b, 1.14절) | 화이트리스트 입구(GA_1416690)는 Convenience의 중계 입구. 세이브 호스트는 모듈 save-host로 Convenience에 남음 |
| `SAN14F_info.dll` | route-display, army-label, damage-preview, diplomacy-intel | 5단계, 옮김(s59a damage-preview, s60a 나머지 셋) | damage-preview·diplomacy-intel·route-display 줄은 `core.module`로, army-label·route-display의 구독은 `core.map_tick`·`core.overlay`로 부른다. diplomacy-intel의 시작 바이트 검사는 Convenience에 남는다(1.13절) |
| `SAN14F_info.dll` (추가) | group-board | 새로 만듦(2026-12-24, groupmove1224) | 부대 배치판. 훅 7자리(원작 호출 자리)는 이 DLL 소유. 지도 틱은 `core.map_tick`, 창·초상화는 `core.overlay`(순서 47)로 부른다. route-display의 좌표 변환·카메라 읽기와 같은 DLL 안에서 이어진다. 덧그림 칸은 5칸으로 늘렸다 |
| `SAN14F_perf.dll` | path-fast, path-count, appear-batch, rank-fast | 5단계 첫 묶음, 옮김(s54a rank-fast, s54b appear-batch, s54d path-fast·path-count) | path-fast·path-count는 같은 자리를 나눠 써서 한 덩어리. 모듈을 하나씩 옮기고, 옮긴 줄은 Convenience 표에 남아 `core.module`로 부른다(1.7절) |
| `SAN14F_modpack.dll` | modpack-v16 (능력치 200과 개성 9칸은 2026-12-28에 `SAN14_ScenarioEditor.dll`로 옮김) | 5단계, 옮김(s57) | 2026-12-04 ModPack DLL 퇴역 뒤 Convenience 안에 있던 것. 준비·게시는 허브가 `core.stage`로 부르고 traits9_screens 줄만 `core.module`로 부른다(1.12절) |
| `SAN14F_quick.dll` | auto-commands, speed-buttons, multiplay | 5단계, 옮김(s56b speed-buttons, s56d auto-commands·multiplay) | multiplay는 따로 만들려던 `SAN14F_multiplay.dll`을 이 묶음에 합친 것이다: 위임 훅이 2P 단추를 만들고 2P가 위임의 글자 함수를 불러서, 두 DLL로 나누면 연결만 늘고 얻는 것이 없다. speed-buttons의 화이트리스트 칸(GA_1476FE0)에는 Convenience의 중계 입구가 들어간다(1.9절). fast-menu는 Convenience에 남긴다: 훅 `busy`가 공용 `map_tick` 구동부이고(1.2절) 기능 부분은 그 안의 한 줄뿐이다(s56 결정) |
| `SAN14F_duel.dll` | duel-relay | 추가 작업, 옮김(s64, 1.18절) | 릴레이 일기토. 설치기에서 따로 켜고 끄는 기능이라 자기 DLL로 둔다. 설치 줄은 `core.module`, 합 숫자·투지 바·명령 창 그림은 `core.overlay`로 부른다 |
| `SAN14F_diag.dll` | progress-log(묶음 모듈: 구성 모듈 단위로 옮김) | 5단계 | 만들지 않음(2026-12-15): 옮길 설치 줄과 훅이 없음 |

표의 id는 `development/modules/<id>/module.json`의 실제 id다(별칭 `advisor_briefing`, `sortie` 같은 alias 모듈은 쓰지 않는다). 2026-12-14에 4.7단계 결합 지도로 다시 짰다(4.6절). 그 전의 사람 기준 표(info, quick, perf, domestic 등 7묶음)는 4.6절에 차이만 남긴다.
표에 없는 모듈은 Convenience에 남는다. 옮길 때 이 표와 `development/package_boundary.json`·`package_moves.json`을 같은 변경에서 고친다.

### 2.1 경계표 검사 결과 (2026-12-14, 1.5단계)

위 표(=`package_boundary.json`)를 실제 코드에 대 보니 아직 풀리지 않은 것이 43건이었다. 모두 `pending`에 이유와 함께 적었고, 그중 12건은 아래처럼 같은 단계에 풀었고, 검사를 하나(B7) 더하면서 8건이 새로 나와 지금 보류는 39건이다. 4.5단계 감사에서 3건을 더 풀어 36건이다(2.2절).

- 공유 원작 자리 4곳: 검토 C-1에 나온 GA_1B4823(face_keep·face_timing), GA_1EDC30(district_intercept·sortie) 말고도 **GA_134C580, GA_1355B18**(corps_domestic·injury가 같은 vtable 칸을 씀)이 새로 나왔다. injury는 표에서 domestic 묶음에 없으므로 4.5단계에 injury를 묶음에 넣거나 구동 훅을 Convenience에 남긴다. (4.5단계 감사에서 묶음에 넣어 풀었다, 2.2절)
- core_services 구독 18건: map_tick 3, overlay 5, domestic_tick 2, appear_prefetch 1, progress_flush 1은 같은 1.5단계에 그 목록을 Host 확장점으로 열어서 풀었다(`host_services`, 남은 보류 31건). 옮길 때는 그 모듈의 줄을 `module_registry.json`의 생성 구독에서 빼고 패키지 초기화의 `ext_add`로 바꾼다. merit_sidecars 6건은 4단계 save.plugin에서 풀린다. 표에 없던 구독 owner 8개(governor_lead 등)는 `owners`에 모듈을 적었다. terrain_render는 지형 엔진이므로 4.5단계에 terrain-edit를 나눌 때 엔진 쪽에 남긴다.
- 의존 12건: CombatAI 모듈 의존 3(army-label, route-display → ai, district-intercept → sortie), Convenience에 남는 모듈이 패키지 모듈에 의존 4(ambush, field-io-revision, injury), 패키지 사이 5(multiplay → auto-commands, tactic-priority → trait-hover·drag_learn, terrain-edit → advisor-briefing, trait-hover → modpack-v16).
- 다른 DLL로 갈라지는 `after` 9건(s56d부터 패키지 쪽 줄이 `package_rows::install`로 도는 짝은 B4로 세지 않는다. 줄이 Convenience 표의 제자리에서 돌아 순서가 그대로다): trait_hover·traits9_screens·face_timing·ai_trace·ambush·ccz_bands·multiplay 줄.
- 외부 모드 화이트리스트 칸 8곳(B7, 1.5단계에 검사를 더해서 새로 나옴): speed_buttons 1칸(SAN14F_quick, 육아가 Convenience인지 봄), region_officers 6칸과 merit 1칸(SAN14F_domestic, 안개·육아). 4.5단계 감사에서 입구를 Convenience에 남기고 몸체만 옮기거나 그 모듈을 패키지에서 뺀다.
- 2단계 시범 caravan-stay, name-lookup, damage-preview에는 걸리는 것이 없다.

### 2.2 4.5단계 감사 (2026-12-14)

`python -X utf8 tools/check_package_boundary.py audit`이 패키지마다 아직 걸린 보류 항목을 규칙별로 센다(자체 검사 15가지). 이 날 `hook_map.py --no-exe`로 지금 코드의 훅 자리를 다시 셌고(823자리, 1.5단계와 같음) 공유 자리 판정도 같았다.

- 결정 1: injury를 SAN14F_domestic에 넣었다. corps_domestic과 같은 vtable 칸 두 곳(GA_134C580, GA_1355B18)을 쓰고 personnel에 의존하므로, 같은 묶음이면 세 건이 함께 풀린다. 새로 생긴 걸림은 없다. 보류 39 → 36.
- 결정 2(B7 화이트리스트 칸 8곳): 입구 훅은 Convenience에 남기고 몸체만 패키지로 옮긴다. 다른 모드가 그 칸의 값이 우리 세 DLL 안에 있는지 보기 때문이다. 옮길 때 그 자리를 `package_moves.json`의 `stays`에 이유와 함께 적고, 입구는 Host 확장점으로 패키지 몸체를 부른다. 그 확장점은 해당 묶음(5단계 domestic·quick)을 옮기는 커밋에서 만든다.
- 결정 3(B5 save.plugin 6건): 4단계 save.plugin 계약 전에는 그 구독자를 옮기지 않는다.
- 끝(s63a): terrain-edit를 엔진(Convenience에 남음)과 편집 화면(terrain-edit-ui)으로 module.json에서 나눴다. 설치기 줄 `real_estate.terrain_edit`의 모듈은 편집 화면(terrain-edit-ui)으로 바꿨다. 상위 기능(군사의 열흘 보고)에 기대는 쪽이 편집 화면이기 때문이다. 설치기 생성물은 바뀌지 않았다.

| 패키지 | 단계 | 상태 | 걸린 것 |
|---|---|---|---|
| SAN14F_caravan_stay | 2 | 옮길 수 있음 | 없음 |
| SAN14F_name_lookup | 2 | 옮길 수 있음 | 없음 |
| SAN14F_diag | 5 | 대기 | B3 1, B4 3 |
| SAN14F_domestic | 5 | 대기 | B2 5, B4 2, B5 4, B7 7 |
| SAN14F_info | 5 | 대기 | B2 4, B4 1 |
| SAN14F_modpack | 5 | 대기 | B2 1, B4 1 |
| SAN14F_multiplay | 5 | 대기 | B2 1, B4 1, B5 1 |
| SAN14F_perf | 5 | 대기 | B2 1, B3 1 |
| SAN14F_quick | 5 | 대기 | B2 4, B3 1, B4 5, B5 1, B7 1 |

## 3. 이동 동등성

사용자 결정(2026-12-12): 리팩토링 전후로 게임 결과가 같다는 것을 테스트로 증명한다.

- 기능을 패키지로 옮기는 커밋은 옮기기만 한다. 동작을 바꾸는 수정은 옮기기 전이나 뒤의 다른 커밋에서 한다.
- 옮기기 커밋은 [REFACTOR_EQUIVALENCE](REFACTOR_EQUIVALENCE.md) 5절의 다섯 층(패키지 이동 지문, 옮긴 코드, 기능 모의 검사, 설치 결과, 같은 세이브 게임 결과)을 모두 통과해야 들어간다. 의도한 차이는 `--allow` 파일에 이유와 함께 적어야만 통과한다. 2단계부터는 진단판이 남기는 런타임 등록표(자리, owner, DLL, 체인 위치, 판정, 게시 묶음, Host 제공자, 구독 순서, save.plugin 순서) 비교를 여섯째 층으로 더한다. 도구는 `tools/runtime_table.py`(2026-12-14)이고, 끄기 대조는 `tools/off_equivalence.py`다([REFACTOR_EQUIVALENCE](REFACTOR_EQUIVALENCE.md) 5절, 5.3절).
- 옮길 때 `development/package_moves.json`도 같은 변경에서 고친다.
- 패키지를 끈 실행은 이동 전 빌드에서 그 기능 스위치를 끈 실행과 같아야 한다.

## 4. 코드 기준 경계 (4.7단계, 2026-12-14 사용자 요청)

사용자 결정(2026-12-14, 편의 DLL과 전투 DLL이 서로 직접 부르는 곳을 물은 뒤): 「난 그런식으로 클린하게 코드가 작성되면 좋겠어. 지금 dll 나누는 인간체감기준이라서 코드기준으로 깔끔하진 않다고 보거든 그것도 계획에 넣어줄래?」

2절 경계표는 기능을 사람이 느끼는 묶음(info, quick, perf …)으로 나눴다. 4.7단계는 경계를 코드가 실제로 서로 닿는 곳에 맞춰 다시 긋고, 우리 DLL 사이의 직접 연결을 Host 서비스로 바꾼다. 5단계 묶음 이전은 이 단계가 낸 경계표로 한다. 4.5단계 뒤, 5단계 앞에 한다.

이어서 사용자 결정(2026-12-14): 「dll도 좀 더 코드 기준으로 나눌 수는 없어? 그러니까 뭐 같은 훅을 쓴다거나 하면 host 등록하는건 맞는데 뭐랄까 좀 더 Ai에이전트 친화적으로 나눴으면해 dll 개수가 수십개가 되도 상관없다고 봐」

바로 이어서: 「이득이 있다면 수십개가 되도 상관없단 말이야 이득이 크지 않으면 그럴필요는 없어 네가 판단햅화」

판단(2026-12-14): 에이전트에게 주는 이득은 대부분 **소스 경계**에서 나오고, DLL 경계는 따로 이득이 있을 때만 그을 값어치가 있다. 그래서 두 층으로 나눈다.

- **소스 단위 = 모듈 하나 = 패키지 폴더 하나**(4.5절). 모든 모듈에 적용한다. 2절의 사람 기준 7개 묶음은 버린다.
- **DLL 단위 = 이득이 있을 때만 따로**. 모듈을 자기 DLL로 빼는 조건(하나 이상): (1) 설치기에서 사용자가 따로 켜고 끄는 기능, (2) 0·2단계 실측에서 따로 빌드할 때 줄어드는 시간이 뚜렷함, (3) 다른 모더가 바꿔 끼우거나 따로 배포할 기능. 조건에 안 맞는 모듈은 결합 지도(4.2절)가 묶은 DLL 안의 폴더로 둔다. 그래서 DLL 수는 계획에서 정하지 않고 지도와 실측으로 정한다. 2026-12-14 기준 Convenience 51모듈, CombatAI 6모듈이라 많아도 수십 개다.
- 모듈을 같은 폴더로 합치는 것은 코드가 강제할 때뿐이다(4.2절 3).

### 4.1 바꾸는 것

- 우리 DLL 사이(CombatAI, Convenience, CCZ, ScenarioEditor, Layout과 그 밖의 `SAN14_*.dll`)에서 남의 내부 함수를 DLL 이름으로 찾아(`GetModuleHandleW` + `GetProcAddress`) 부르는 곳을 모두 Host 서비스로 바꾼다. 제공하는 쪽이 계약 표를 `svc_register`로 올리고, 쓰는 쪽은 `src/host_links.h`처럼 `host_services::Ref`로 찾는다.
- CombatAI는 2절에서 "그대로"인 DLL이지만, 다른 DLL이 부르는 함수는 Host 서비스로 올린다. DLL 자체는 나누지 않는다.
- 옛 직접 연결은 한 배포(공개판 v18.4) 동안 대체 경로로 남겼다가 3단계(s70)에서 함께 지웠다. 이제 우리 DLL이 내보내는 함수는 로더나 Host가 부르는 입구뿐이고(`tests/verify_split_exports.py`의 목록), Host가 없으면 그 연결 뒤의 기능은 꺼진다. 새 연결에 옛 내보내기를 만들지 않는다.

### 4.2 지도를 먼저 만든다

1. 연결 목록. 2026-12-14에 대충 센 것: `src`에 `SAN14_*.dll` 이름이 36가지 나온다(CombatAI 13파일, Layout 9, Convenience 7, IntegratedConvenience 6 …). 이것을 (a) 로더·Host 자신, (b) 이름만 보고 판정하는 곳(우리 DLL인지, 옛 설치가 남았는지, 진단 이름표), (c) 실제로 남의 함수를 부르는 곳으로 나눈다. 바꿀 대상은 (c)다.
2. 결합 지도 도구. 모듈마다 훅 자리(`tools/hook_map.py`), 같이 쓰는 원작 자리, 공유 상태, 다른 모듈·DLL 호출, depends를 한 그래프로 모은다.
3. 합치는 조건(이것만): 같은 원작 자리에 서로 다른 교체 함수를 걸어 한쪽만 켤 수 없음, 같은 vtable 칸을 나눠 씀, 쪼개면 공유 상태를 Host 서비스로 옮길 수 없음(매 프레임 호출 등 성능 이유는 측정으로 보일 것). 같은 훅을 쓰는 것만으로는 합치지 않는다: 훅은 백엔드(Convenience·Layout)가 가지고 모듈은 Host 확장점으로 구독한다(1.2절).
4. 지도 도구가 낸 패키지 폴더 목록, 합친 이유, 어느 폴더를 어느 DLL에 둘지(따로 빼는 조건)를 표로 보여 주고 사용자가 고른다. 고른 대로 2절 표와 `development/package_boundary.json`을 고친다.

도구: `tools/coupling_map.py`(4.7단계에 만듦). `tools/feature_deps.py scan`과 `tools/hook_map.py --no-exe`를 먼저 돌리고 실행하면 `build/development/coupling_map.md`·`.json`에 1번 연결 목록과 2번 지도를 쓴다. 연결은 call(같은 함수에서 남의 함수를 이름으로 찾음, 바꿀 대상 (c)), identify(올라와 있는지만 봄, (b)), name(이름만, (b)), host(로더·Host, (a)), self(자기 이름)로 나눈다. 지도 모드는 판정 실패가 아니라서 언제나 0으로 끝난다. 판정은 `check` 모드가 한다(4.4절).

#### 4.2.1 첫 결과 (2026-12-14, 7bb9e59 위)

- 기능 모듈 52개(허브·도구 제외): 따로 떼기 쉬움 23, 다른 기능과 이어짐 20, 같은 자리를 나눠 써 지금은 함께 묶임 9.
- 함께 묶임(같은 vtable 칸·같은 자리에 서로 다른 교체 함수): corps-domestic·injury·personnel, ai·district-intercept(DLL이 다름: CombatAI와 Convenience), ai-trace·face-keep, path-count·path-fast.
- 바꿀 대상 (c) 9곳: Convenience → CombatAI 6(ai-trace, ambush, army-label, terrain-edit, route-display, wall-age-save), Convenience → Layout 1(merit), ScenarioEditor → Layout 1, ScenarioEditor → Convenience 1.
- 기능끼리 심볼로 직접 닿는 곳 24개 중 DLL을 넘는 것은 ambush → ambush-combat 하나뿐이다. 나머지 DLL 사이 연결은 위 (c) 9곳의 이름 찾기다.

#### 4.2.2 바꾼 결과 (2026-12-14, eceb05d 위 refactor/s49a·b·c)

- s49a: Convenience → CombatAI 6곳과 `native_split_install.inl`의 `SAN14CombatLive`(Host 쪽으로 분류되던 1곳)를 `combat.links` v1 서비스 하나로 바꿨다. CombatAI가 `SAN14CombatGetApi`에서 표를 올리고, 쓰는 쪽은 `host_links::combat_fn`으로 찾는다(옛 export 대체 경로는 s70에 없앰).
- s49b: Convenience → Layout 1곳(merit의 `SAN14LayoutSaveWriteSlot`)은 Layout API 표 끝의 `save_write_slot` 칸으로, ScenarioEditor → Convenience 1곳(`SAN14ConvenienceOverlayInstall`)은 `overlay.first` v1 서비스로 바꿨다.
- 남은 1곳: ScenarioEditor → Layout(`scenario_editor_dll.cpp`의 `SAN14LayoutGetApi`). Layout은 훅 백엔드라 Convenience의 layout client, Host, 로더와 같이 API 입구를 찾는 것이다. 기능끼리 부르는 곳이 아니어서 (a)로 보고 허용 목록에 이유와 함께 남긴다.
- 로그: 이벤트와 값은 그대로다. Host가 있으면 `host_service` 줄이 둘 늘어난다(combat.links 주인 combat, overlay.first 주인 overlay). 지문 허용 파일: `development/fingerprint/allow-refactor-s49.json`.

#### 4.2.3 스위치 독립 (2026-12-15, s53, refactor1214-11)

사용자 요청(2026-12-15): 「스위치기능중에 종속이 아닌데도 다른 기능에 의존하는게 있나 찾아봐. 그 문제를 해결하는게 먼저야 backend로 기능을 나누고 서로 다른 스위치가 서로 독립적으로 접근할 수 있는거.」

설치기 스위치 하나가 requires에 적지 않은 다른 스위치에 기대면 안 된다. 기대는 길은 넷이다. `tools/switch_deps.py`가 한 줄 판정 함수로 남의 스위치를 읽는 길을 잡고, `tools/switch_independence.py`가 나머지 셋을 잡는다.

- depends: 스위치 모듈의 module.json `depends`가 다른 스위치 모듈을 부르는데 그쪽 키가 requires 닫힘에 없다.
- flag: 모듈이 가진 소스가 남의 스위치(`mod_features.G`)를 읽는다.
- service: 구독자는 자기 스위치로 켜지는데, 서비스를 돌리는 훅(호스트 줄)은 다른 스위치로만 설치된다. 호스트가 백엔드이려면 wanted가 `true`이거나 `services::<서비스>.any()`를 담거나 구독자가 읽는 스위치를 모두 읽어야 한다.

찾은 곳은 `development/switch_links.json`에 분류와 이유를 적어야 통과한다(helper 순수 도우미, backend 어느 스위치가 켜져도 설치되고 각 스위치는 제 효과만 내는 공용 코드(open을 고친 결과), part 그 스위치의 의도된 부품, log 진단 기록만, declared 설치기에 적은 필요, open 고칠 것). 표에 없는 새 연결은 실패, 더 안 맞는 줄은 경고다. 레지스트리 줄이 아닌 호스트(코어 연결, 포인터 칸, 구독자마다 설치, 세이브 호스트)는 `service_hosts`에 그 설치 방식을 보여 주는 소스 문자열과 함께 적고, 그 문자열이 사라지면 실패한다. 퇴역 키(사용자에게 늘 꺼짐)는 depends·flag에서 빼고 service에서는 센다.

첫 결과(c0dd560 위): 19곳 = 도우미 9, 부품 4, 로그 2, 고칠 것 4. s53b~d 뒤: 19곳 = 도우미 8, 백엔드 4, 부품 4, 로그 3, 고칠 것 0. s53e: 일수 훅의 구독 판단을 허브(native_core.inl sortie_days_wanted)로 옮겨 ai 모듈이 route_display 플래그를 읽지 않음(feature_deps D1·D5) → 18곳 = 도우미 8, 백엔드 3, 부품 4, 로그 3, 고칠 것 0.

- 경로 표시의 편집 소요일은 이동 예상의 일수 훅이 채운다(`combat.links` route_panel). 이동 예상을 끄면 글자가 비었다 → s53b: 일수 훅을 경로 표시·이동 예상 둘의 백엔드로 바꿨다(`wanted()` = 둘 중 하나). 이동 예상이 꺼져 있으면 패널만 채우고 출진 화면 일수는 원작 그대로 둔다. 메뉴 칸(지형 편집·무장 바로가기)도 같은 꼴이라 backend로 다시 적었다.
- 공적 저장 호스트는 공적 스위치와 따로 늘 게시되지만, 공적 자기 연결이 실패하면 호스트까지 되돌려 지형 편집·전법 기억·자동 명령·매복 등 다른 세이브 8개가 로그 없이 빠졌다 → s53c: 공적 자기 연결(0-7, 10-12, 프로필 칸 셋)만 되돌리고 공적만 끈다(`restore_merit_gameplay`, 단계 17, `merit_save_host_kept`). 저장 부분(8/9, 저장·불러오기 호스트)은 그대로라 포상과 다른 세이브는 계속 저장된다. 준비 단계 실패도 같다. 검사: `split_module_fixture --opt-merit-gameplay`.
- 얼굴 미리 요청은 부대 등장 묶음 훅이, 경로 탐색 횟수(진단)는 거리 가속의 AI 뿌리 훅이 있어야 돈다. 둘 다 호스트 키가 퇴역이라 늘 안 돈다 → s53d: 퇴역 자식 키는 모두 `fast`(「게임 렉 제거」) 한 값에서 켜지므로 같은 스위치다. 도구가 `f.a = fast;`·`f.b = f.a;`처럼 한 값에서 켜지는 플래그를 한 스위치로 세게 고쳤고(얼굴 미리 요청은 연결 아님), 경로 탐색 횟수는 개발자 진단이라 log로 적었다. 남은 고칠 것 0.

### 4.3 지키는 것

- 외부 모드 화이트리스트 칸(1.2절, B7)의 입구는 Convenience·CombatAI·CCZ 안에 그대로 둔다. 코드 기준으로 묶어도 이 입구는 옮기지 않는다.
- 동작은 바꾸지 않는다. 연결을 바꾸는 커밋은 연결만 바꾸고, 3절 동치 층(6층 포함)과 실게임 확인을 통과해야 들어간다. CombatAI 쪽은 같은 세이브 추적 비교로 전투 결과가 같음을 보인다.

### 4.4 검사와 끝 기준

- 직접 연결 규칙: `python tools/coupling_map.py check`(features.json 검사 단계 t5k). `src`에서 우리 DLL 이름으로 함수를 찾는 곳(call)은 `development/direct_links.json` 허용 목록(이유 필수)에 있어야 한다. 목록에 없으면 D1, 이유·파일·대상이 빠졌거나 두 번 적히면 D0, 더는 없는 항목이 남으면 D2로 실패한다. 그래서 목록은 줄기만 한다. (a)(b)는 이유와 함께 목록에 남는다. 2026-12-14 기준 목록은 1건(4.2.2절)이다.
- 끝 기준: 허용 목록에 (c)가 0건, 새 경계표가 경계표 검사를 통과, 모든 동치 층 통과.

### 4.5 에이전트가 다루기 쉬운 패키지 모양 (만들지 않은 계획)

> 이 절의 `src/packages/<id>/` 폴더, `AGENT.md`, 패키지별 생성 검사 경로는 만들지 않았다. 실제 모양은 `src/package_<id>.cpp` + `src/native_*.inl`이다([NEW_FEATURE_GUIDE](NEW_FEATURE_GUIDE.md) 3·4절).

목표: AI 에이전트가 패키지 폴더 하나와 공용 계약만 읽고 그 기능을 고치고 검사할 수 있어야 한다.

- 패키지마다 폴더 하나(`src/packages/<id>/`): `module.json`, 자기 소스, 남에게 내놓는 계약 헤더 하나, 자기 fixture, 한 쪽짜리 `AGENT.md`(무엇을 하나, 어떤 Host 서비스를 쓰고 내놓나, 어떤 훅 확장점에 구독하나, 검사 명령 한 줄).
- 패키지 소스가 include할 수 있는 것: 자기 폴더, `src/host_api.h`·`src/host_services.h`·`src/service_contracts.h`, `src/game_view.h`, 공용 계약 헤더. 다른 패키지 폴더나 Convenience 내부 `.inl`은 include하지 않는다. 경계표 검사가 include 경계를 실패로 잡는다.
- 검사는 패키지 폴더 단위: 폴더 하나의 검사 경로(features.json)를 생성기가 만든다. 빌드는 그 폴더가 든 DLL 단위다.
- DLL 이름이 박힌 고정 목록(로더 목록, Layout 판정, 진단 이름표, 설치기)은 모두 매니페스트에서 생성한다. 손으로 고치는 목록을 두지 않는다.
- 남는 백엔드: Layout(훅 관리), Host(서비스 중개), Convenience(구동 훅, 화이트리스트 입구, 지형 엔진 등 공용 엔진), CombatAI·CCZ(그대로, 남이 부르는 것만 서비스로).
- 비용(사실대로): 옮기는 커밋마다 동치 층을 다 돌리므로 옮기는 횟수만큼 검증이 는다. DLL마다 정적 런타임 사본이 붙어 메모리와 적재 시간이 조금 는다(0단계 기준값과 비교해 적는다).

### 4.6 코드 기준 경계표 결정 (2026-12-14)

`tools/coupling_map.py`의 결합 지도(f55a37f 위, 기능 모듈 52개)로 2절 표를 다시 짰다. 세 안을 보였고 사용자가 고른 것: 「추천안」(묶음 9개 + 시범 2개, 배포판 DLL 8개 → 약 19개). 다른 두 안은 설치기 항목마다 DLL 하나(약 35개, Host 서비스 13곳과 공유 훅 정리 4쌍이 먼저 필요)와 5묶음(약 15개)이었다.

- 묶는 기준: 같은 원작 자리·vtable 칸을 나눠 쓰는 모듈(4.2절 3)은 한 묶음, 서로 심볼로 많이 부르는 모듈은 같은 묶음. 묶음 사이에 남는 코드 연결은 ambush → advisor-briefing(3곳), trait-hover → modpack-v16(2곳) 두 곳뿐이고, 옮기는 커밋에서 Host 서비스로 끊는다. multiplay와 auto-commands는 서로 부른다(2P 단추를 위임 훅이 만들고, 2P가 위임의 글자 함수를 씀. 그때는 허브의 연결 변수에 가려 순서만 걸린다고 잘못 셌다). 그래서 s56d에서 한 묶음(quick)으로 합쳤다.
- 2절 옛 표와 다른 점: tactic-priority가 domestic에서 나와 trait-hover·drag_learn·ambush와 묶임(tactics). terrain-edit가 advisor-briefing·domestic-shortcut과 묶임(advisor). domestic 묶음은 personnel과 merit로 갈림. face-keep(quick)과 ai-trace(diag)는 GA_1B4823을 나눠 써서, district-intercept(perf)는 CombatAI sortie와 GA_1EDC30을 나눠 써서 Convenience에 남김. region-officers는 화이트리스트 칸 6곳 때문에 남김.
- 경계표 검사: 보류 36건 → 24건. 공유 자리(B3) 2건, 화이트리스트 칸(B7) 6건, 묶음 사이 의존·순서 7건이 풀렸고, 새로 3건이 생겼다: ambush → ambush-combat(s49a에 combat.links로 바꾼 호출. depends 선언만 남음), awards → merit(코드 호출 0곳, 둘 다 merit sidecar 구독자), ambush의 sidecars 구독(4단계 save.plugin). army-label·route-display → ai도 같은 이유(combat.links)로 depends 선언만 남았다.
- 감사 결과(`check_package_boundary.py audit`): 지금 옮길 수 있는 것은 caravan_stay, name_lookup, perf, diag(2026-12-14 기준. 지금 상태는 아래 표). 나머지는 save.plugin(B5), 화이트리스트 입구(B7), Host 서비스로 끊을 의존(B2), 다른 DLL로 갈라지는 순서(B4)를 기다린다.

| 패키지 | 상태 | 걸린 것 |
|---|---|---|
| SAN14F_caravan_stay | 옮김(s51b, 1.6절) | 없음 |
| SAN14F_name_lookup | 옮김(s52b, 1.6절) | 없음 |
| SAN14F_perf | 옮김(s54a~d, 1.7절) | 없음 |
| SAN14F_diag | 안 만듦(2026-12-15) | progress-log에는 옮길 설치 줄도 훅도 없다. 빈 DLL이 되므로 Convenience에 둔다 |
| SAN14F_info | 옮김(s59a, s60a, 1.13절) | 없음 |
| SAN14F_personnel | 옮김(s62b, 1.15절) | 없음 |
| SAN14F_modpack | 옮김(s57, 1.12절) | 없음(traits9_screens → trait_hover 순서는 s62c에 둘 다 패키지 줄이 되어 없어졌다) |
| SAN14F_advisor | 옮김(s55a domestic-shortcut 1.8절, s63 나머지 1.17절) | B2 1. 위 tactics 줄과 같은 기록상 관계다(ambush가 advisor-briefing에 기댐). 부르는 곳은 이름 붙은 칸과 단계 줄이다 |
| SAN14F_merit | 옮김(s61b, 1.14절) | 없음 |
| SAN14F_quick | 옮김(s56b·s56d, 1.9~1.11절) | 없음 |
| SAN14F_duel | 옮김(s64, 1.18절) | 없음 |
| SAN14F_tactics | 옮김(s62c, 1.16절) | B2 2. 모두 ambush의 기록상 관계다(advisor-briefing, ambush-combat). 부르는 곳은 이름 붙은 칸과 Host 서비스로 바꿨다 |

- convenience-misc(옛 851KB 묶음)는 s64에 다시 나눴다. 큰 부분이던 일기토가 `SAN14F_duel.dll`로 갔고, 남은 것은 작아서 그대로 둔다. terrain-edit를 엔진과 편집 화면으로 나누는 것은 s63a에 끝냈다(2.2절).

### 4.7 남은 묶음을 옮기는 순서 (2026-12-16, refactor1214-22)

s59에서 이 절에 「여기서 닫음」이라고 적었던 것은 사용자 말을 잘못 읽은 것이다. 「쉬운것만 마무리하고」는 모드 창의 바로 적용 일을 가리켰다. 사용자: 「그 모드탭 다시켜기는 이제 그만하고 dll 옮기기랑 우리 리팩토링 문서 얼른 진행하자 갈길이 멀다」. 묶음 이전은 끝까지 한다.

- **결합 지도의 `free`는 「옮기기 쉽다」가 아니다.** 지도는 허브가 부르는 시작 검사와 다른 모듈이 읽는 표를 놓칠 수 있다. 옮기기 전에 이름공간과 전역 함수 이름으로 직접 grep한다(`diplomacy-intel`: 허브 두 곳과 군사 보고).

| 순서 | 묶음 | 남은 모듈 | 먼저 할 일 |
|---|---|---|---|
| 1 | info | 없음 | **끝(s60a, 1.13절).** |
| 2 | merit | 없음 | **끝(s61b, 1.14절).** 세이브 호스트는 모듈 save-host로 나눠 Convenience에 남겼다 |
| 3 | personnel | 없음 | **끝(s62b, 1.15절).** 도시 틱 구동부는 모듈 domestic-tick으로 나눠 Convenience에 남겼다 |
| 4 | tactics | 없음 | **끝(s62c, 1.16절).** ambush의 바깥 연결은 이름 붙은 칸으로 바꿨다 |
| 5 | advisor | 없음 | **끝(s63a~c, 1.17절).** 지형 엔진과 공용 오버레이는 Convenience에 남겼다 |
| 추가 | duel | 없음 | **끝(s64, 1.18절).** convenience-misc를 다시 나눈 것 |

그 뒤 단계 가운데 3단계(옛 내보내기 제거)는 s70에 끝났다. 나머지는 REFACTOR_HANDOFF 6.5절을 본다.
