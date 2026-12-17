> 기록용 사본(2026-12-15에 저장소로 옮김). 처음 계획 그대로이고 지금 코드보다 오래됐다. 지금 상태와 다음 할 일은 `docs/REFACTOR_HANDOFF.md`, 규칙은 `docs/PACKAGE_RULES.md`가 기준이다. 둘이 다르면 그쪽을 따른다.

> 원본: 외부 검토를 반영한 최종 인계본(2026-12-12, 12-14 v18.3 갱신). 4·5절 패치는 그 뒤 s0~s1 브랜치로 모두 적용·병합됐다.

# SAN14 AI 모드 기능 패키지 리팩토링: 로컬 세션 인계 최종본 (2026-12-12)

이 문서 하나만 읽고 작업할 수 있게 썼다. 로컬 Claude Code 세션에 이 문서와 패치 파일 4개를 함께 넘긴다.
독립 검토(REVIEW.md)를 받은 뒤 그 지적을 하나씩 코드와 대조해 반영한 판이다. 계획서 Doc(rev 77)과 다르면 이 문서를 따른다.

- 모드 저장소: https://github.com/t3ferii/san14ce-ai-mod, 기준 커밋 `ef42172` ("v18.1")
- 원작 함수 도서관: https://github.com/t3ferii/san14-grand-library, 기준 커밋 `d1dfbaf2f04741191b4e361bbb2d87079fa8b159`
- 패치는 모두 저장소에 아직 적용하지 않았다. 이 문서를 만든 쪽은 두 저장소를 읽기만 했다.

### 0. 새 기준 메모 (2026-12-14 갱신, v18.3)

- 이 문서를 쓴 뒤 v18.2(`dc9e367`), v18.2.1(`5b14488`), v18.3(`e793637`, `96cc755`)이 공개됐다. 공개 저장소에서 ef42172 이후 바뀐 파일은 README.md, development/public_source_manifest.json, docs/CHANGES_ALL.md, docs/RELEASE_NOTES.md 네 개뿐이고 소스는 그대로다.
- 네 패치를 정해진 순서로 공개 `96cc755`(v18.3)에 적용하면 충돌 없이 들어가고, 게임 없는 검사 결과도 ef42172 때와 같다(check_manifest 오류 1·경고 9, 매니페스트 73개 문제 0, game_view --check ok, 동치 도구 자체 검사 36·20·12).
- 그러나 v18.2~v18.3의 코드 변경(릴리스 노트에 적힌 안개모드·부장모드와 함께 쓰기, 모드 창 바로 적용 확대, v18.3의 본성 옆 도시 내정 창·거점 지역담당 임명·컴퓨터 시정 수정 등)은 공개 저장소에 아직 없다. 로컬 main에만 있으므로 그 트리에 패치가 들어가는지는 이 문서를 만든 쪽에서 확인하지 못했다.
- 그래서 로컬 세션은 5절대로 **현재 로컬 main 위에서** 네 패치를 순서대로 `git apply --check` 한다. 하나라도 막히면 적용을 멈추고, 막힌 파일과 hunk를 사용자에게 알린다. Host 패치의 로더·Layout 쪽 hunk가 가장 걸리기 쉽다.
- 0단계 기준값(지문 capture, runtime_smoke, 추적 기준)은 ef42172가 아니라 **패치 적용 전 로컬 main 빌드**로 뜬다.
- 로컬에 새로 생긴 `tests/mod_window_fixture.cpp`가 8건 실패한다는 보고가 있다. 이 fixture가 옮길 기능의 `check_feature` 경로에 들어 있으면 3층(기능 모의 검사, 실패하면 막힘)에 걸린다. 리팩토링 전 기준이 실패를 품으면 리팩토링이 만든 실패와 구분할 수 없으므로, 0단계 기준값을 뜨기 전에 먼저 고치거나 원래 실패로 기록해 둔다.

---

## 1. 목표 (사용자 말 그대로, 서울 시간 2026-12-11~12)

1. **기능별 DLL과 모드 관리자식 설치기** (23:59): "설치관리자를 다른게임의 모드관리자처럼 관리하면서 dll을 기능마다 만들어서 등록 해제 하는 방식으로 가고 싶어.. 그런데 이게 기능을 만들다 보니까 backend에서 공용으로 쓰는 그 기능을 빌려다가 추가 확장하는 방식 (시나리오 편집기등) 이 있더라고. 이걸 어떻게 설계하고 리팩토링해야할까? 지금은 새 기능 검사만 5분정도 걸리는데 이 방식으로 바꾸면 더 빨리 하나씩 체크하면서 만들 수 있나?"
2. **코드 리뷰도 함께** (00:02)
3. **모르는 빌드는 위험으로 보지 않는다** (00:10): "새빌드가 나오면 어차피 알게 되거든."
4. **다른 모더 안내, 통합패치 가져오기** (00:37~00:38): 방향 전환 뒤 "나중에 할 일"로 내렸다.
5. **방향 전환** (01:03): "그냥 우리 기능 dll만 리팩토링하고 쪼개는걸로 … 우리 규칙이 정규화되면 다른 모더가 따라오겠지.. 그리고 Layout 말고 다른 dll 만드는게 좋을거같아. 규칙도 계정하고 패키지경계나 … 좋아보이는거 다해줘"
6. **전후 결과가 같다는 증명** (01:10): "리팩토링 했을떄 그 이전과 게임에서 결과가 같다는걸 증명할 테스트 코드로 확인해야해. 그렇지 않으면 리팩토링만으로 버그가 생기는건 원치 않으니까"
7. **공용 창구를 새 Host DLL로** (01:27): "그렇게하세요."
8. **API화하기 유리한 구조, 도서관 연계** (01:47~01:49): "나도물론 두번째로 쓰는 모듈이 있을때 API화 할생각이야 그런데 API화 하기 유리한 구조로 리팩토링이 되면 좋잖아"
9. **한 번 더 검수** (01:52): "내가 중간에 뭘 많이 추가해서 적절한지 한번 더 검수받으려는거야."

검사 시간에 대한 답(목표 1): 2단계가 끝나면 **개발 중 루프**는 바꾼 패키지 하나만 빌드·검사하므로 빨라진다. **설치 직전 전체 검사**(`check_feature.ps1 -Feature dll-split`, `build_split.ps1 -Both`, `local_install.ps1 -CheckOnly`)는 지금과 같은 범위라 줄지 않는다. "5분"이 어느 경로인지는 0단계에서 실측한다.

---

## 2. 최종 구조

| 파일 | 맡는 일 | 바뀌는 점 |
|---|---|---|
| `dinput8.dll` (로더) | 정해진 순서로 DLL을 올림 | 1단계: Host 추가. 2단계: 설치기가 만든 `load_list.ini` 순서로 |
| `SAN14_Layout.dll` | 훅 관리자, 주소표, UI 진입 | **V1 끝에 칸만 덧붙인다**(1.5단계): 패키지 DLL을 우리 것으로 알아보기, `unhook_owner`, overlay·wndproc 구독 해제. 기존 칸은 그대로 |
| `SAN14_Host.dll` (새) | 서비스 창구(`svc_*`), 확장점(`ext_*`), 패키지 목록·수명, 개발판 핫 리로드 | 훅을 걸지 않고 기능 코드도 없다. kernel32만 가져온다 |
| `SAN14_Convenience.dll` | 공용 백엔드(지형 엔진, save_host, 오버레이·UI 대화상자, 내정 틱)와 **구동 훅**, 아직 옮기지 않은 기능 | 공유 상태를 Host 서비스로 내놓음 |
| `SAN14_CombatAI.dll`, `SAN14_CCZ.dll` | 그대로 | |
| `SAN14_ScenarioEditor.dll` | 편집기 | Convenience와는 Host 계약 4개로만 연결(알려진 예외 2곳은 아래) |
| `SAN14F_<id>.dll` | 기능 패키지 | 내보내기는 `SAN14FeatureDescribe` 하나. C ABI만. 다른 기능은 Host 창구로만 |

올리는 순서: dinput8 → Layout → Host(Layout이 준비됐을 때) → 편집기 → CombatAI + Convenience → CCZ → SAN14F_*(목록 순서). **패키지 install은 로더의 단일 게시 전에 끝나고, 실패한 패키지는 자기 묶음만 되돌린다.**

### 2.1 핵심 규칙 (규칙 패치의 PACKAGE_RULES.md에 들어 있음)

- 패키지 하나 = `SAN14F_<id>.dll` 하나 = `module.json`의 `package` 하나 = 설치기 묶음 하나.
- 서로 직접 부르는 모듈은 한 패키지에 둔다.
- **공유 상태는 Host 서비스로만.** `inline`/`static` 전역은 DLL마다 한 벌이다. 패키지는 `core_services.h` 구독 목록, `mod_features`, 로그 상태, layout_client 핸들, 설정 캐시를 자기 사본으로 쓰지 않는다. `mod_features`는 Convenience가 실행 중 값(양보 판정, 준비 실패로 끈 기능)을 Host 읽기 서비스로 내놓는다.
- **구동 훅은 백엔드에 남긴다.** 공용 구독 목록을 돌리는 훅, 두 모듈이 함께 쓰는 원작 자리, `module_registry.json`의 `after`·`seq` 관계는 한 DLL 안에서만 지켜지므로 Convenience에 남기고 기능 부분만 패키지로 낸다.
- 알려진 예외: 편집기의 `SAN14ConvenienceOverlayInstall` 호출(overlay 순서), 편의 DLL의 편집기 로드 여부 확인(`native_core.inl`). overlay 순서 계약이 생기면 옮긴다.
- 옮기는 커밋은 옮기기만 한다. 동작 수정은 다른 커밋. 패키지를 끈 실행 = 옮기기 전 빌드에서 그 스위치를 끈 실행.

### 2.2 API 준비 구조 (목표 8)

- `src/game_view.h`: 도서관 `docs/orig/structs.json`의 **확정** 필드만으로 생성한 읽기 전용 접근 함수(무장 13, 도시 8, 조회 2). 오프셋 숫자를 한 곳에만 둔다.
- 지금은 우리 DLL 안에서만 쓴다. **두 번째 사용처가 생기면** 같은 함수를 Host 서비스 계약으로 내보낸다(사용자 말 그대로).
- 스레드 계약: 게임 스레드 훅 안에서만 부른다. 불러오기 훅 안에서는 조회하지 않는다(+0x158 표가 그 뒤에 채워짐). 다른 스레드(세력 AI 작업, Present, WndProc)는 게임 스레드에서 만든 사본만 쓴다.
- 원작 함수 호출 감싸기(쓰기 API)는 아직 하지 않는다.

---

## 3. 단계

모든 단계 공통: 끝나면 지금처럼 설치하고 게임이 돌아야 하며, 8절 동치 검사 층을 통과해야 한다.

| 단계 | 내용 | 끝 기준 |
|---|---|---|
| **0** | 규칙 패치, 동치 도구 패치 적용. 기준값 실측(`check_feature.ps1 -Changed -List`의 last_s, `local_install.ps1 -CheckOnly` 시간, 기능 3개). ef42172 빌드로 기준 지문 capture, runtime_smoke 기준, 같은 세이브 추적 기준 2번 이상(잡음 측정). `hook_owners` 채우기는 기준 지문을 다시 뜨는 **독립 커밋** | 기준 파일과 실측 표 |
| **0.5** | game_view 패치(4커밋으로 나눔, 5절) | 커밋마다 `compare --same-code`가 `fingerprint_equal` |
| **1** | Host 패치: Host DLL, 편집기 연결 계약 4개(원래 3단계를 여기서 함께), 옛 내보내기 대체 경로 한 배포 동안 | 실게임 4가지 + Host 없는 설치·옛 편집기 설치도 같음 |
| **1.5 (새)** | 공유 상태 이전: `mod_features` 읽기 서비스, `core_services` 구독 목록을 Host 확장점으로(원래 4단계에서 당김). DLL 사이 중복 쓰기 전역 검사 도구. Layout V1 덧붙임 + ai_trace `mod_module` + path_fast 호출자 범위. 시범 모듈(caravan-stay)을 `convenience-misc`에서 자기 module.json으로 떼기(옮기기 없음). 경계표 검사 도구(패키지 사이 depends·공유 원작 자리·갈라지는 `after`/`seq` = 실패) | 동작 변화 없음(지문·추적 같음) |
| **2** | `load_list.ini`, 패키지 틀(`San14FeatureDescV1`), 게시 시점 규칙과 로더 모의 검사, **런타임 등록 표 층(6층)** 구현, 끄기 대조 도구. 시범 패키지 caravan-stay, name-lookup, damage-preview. 첫 이동에서 모든 층을 끝까지 돌려 도구 자체를 검증 | 시범 하나만 고쳤을 때 그 DLL만 빌드되고 시간이 줄었음을 실측 |
| **3** | 한 배포가 지난 뒤 편집기·Convenience 옛 내보내기 대체 경로(`LEGACY-EXPORTS` 표시) 제거 | DLL 이름 찾기는 알려진 예외 2곳만 |
| **4** | save_host 플러그인을 Host `save.plugin` 확장점으로. 순서 상수를 계약에 넣고, 같은 세이브를 N일 돌린 뒤 저장한 바이트 비교와 교차 불러오기 검사 추가 | 세이브 바이트 같음 |
| **4.5 (새)** | 서비스 구동자 감사: 구독 목록·공유 원작 자리·`after` 관계를 모두 적고 경계표를 다시 짠다. `terrain-edit`를 엔진(백엔드)과 편집 기능으로 나눔 | 경계표 검사 도구 통과 |
| **4.7 (새, 12-14)** | 코드 기준 경계: 우리 DLL 사이에서 이름으로 찾아 부르는 곳(편의↔전투 등)을 모두 Host 서비스로 바꿈(옛 경로는 한 배포 동안 `LEGACY-EXPORTS`). 결합 지도 도구로 경계표를 코드가 닿는 곳에 맞춰 다시 그음(사용자가 고름). 직접 연결 래칫 검사. 모듈마다 패키지 폴더(에이전트 단위), 자기 DLL은 따로 켜고 끔·실측 빌드 이득·바꿔 끼움일 때만. 자세한 것은 dev 저장소 `docs/PACKAGE_RULES.md` 4절 | 허용 목록에 실제 호출 0건, 새 경계표 검사 통과, 모든 동치 층 통과 |
| **5** | 패키지 이전(4.7단계 경계표로, 옛 묶음 초안 대신): info → quick → perf → modpack → multiplay → diag → domestic | 묶음마다 모든 층 통과, 안개 모드와 함께 켠 실게임 |
| **6** | 설치기 패키지 화면(매니페스트 목록, 의존 자동 켜기, 충돌 차단) | 설치기 왕복 검사 |
| **7** | 개발판 핫 리로드(Host가 `unhook_owner`로 내림). 배포판에는 넣지 않음 | |

5단계 경계표 초안(실제 module.json id, 4.5단계에서 다시 짬): Layout = layout, layout-registry, shared-overlay / Host = host / Convenience = core, ui-common, convenience-misc, progress-native, field-io-revision, wall-age-save, area-index, layout-wait, 지형 엔진 / info = advisor-briefing, diplomacy-intel, route-display, army-label, damage-preview / quick = fast-menu(기능 부분만), speed-buttons, rank-fast, drag_learn, face-keep(감사 뒤), trait-hover, auto-commands / perf = path-fast, path-count, appear-batch, district-intercept(감사 뒤) / modpack = modpack-v16, traits9-captive / multiplay = multiplay / diag = ai-trace, progress-log 구성 모듈(개발판만) / domestic = merit, awards, domestic, corps-domestic, terrain-edit(편집만), tactic-priority, personnel, recruitment, region-officers 등.

---

## 4. 패치 (적용 순서 고정)

**순서: 규칙 → 동치 도구 → Host → game_view.** 각 패치는 혼자서는 검사가 완결되지 않는다(예: Host가 지문 DLL 목록에 들어가는 것은 도구 패치에, 새 DLL 허용은 규칙 패치에 있음). game_view 패치는 Host 패치 위에서 만들었다. 네 개를 이 순서로 ef42172, 공개 5b14488(v18.2.1), 공개 96cc755(v18.3)에 적용하는 것을 확인했다. 로컬 main(공개 안 된 v18.2~v18.3 코드 포함)에는 확인하지 못했다.

| # | 파일 | sha256 | 규모 | 바꾸는 것 |
|---|---|---|---|---|
| 1 | `rules-and-package-boundary.patch` | `d18f325211d17506ea729825f9a89b3de691679518f1760dba9174bb0e7ce389` | 5파일 +96 −16 | SESSION_RULES §1(고정 DLL 7개 + 패키지), §5(설치 모듈에 host, "일곱 모듈"), FEATURE_RULES 소유 DLL, MOD_MANAGER_DESIGN I-M1·I-M4, AGENT_WORKER, 새 PACKAGE_RULES.md(경계 규칙, 공유 상태·구동 훅·Layout 덧붙임·게시 시점 규칙, 실제 id 경계표, 이동 동등성) |
| 2 | `package-equivalence-tests.patch` | `a09ba994d272cc0d384c8e134b7bcd54ac0f91f97f70ac10f796d4cab2ac47e1` | 7파일 +763 −6 | 새 `tools/package_equivalence.py`(1층: DLL별 내보내기, 패키지는 `SAN14FeatureDescribe`만, 훅은 개수까지, variant도 함께 이동, `--allow` 전 종류 적용·이유 필수, 배포판 diag 패키지 실패, `--built`로 남은 패키지 파일 실패), 새 `tools/trace_equivalence.py`(5층: `--days` 필수, 빠진 날은 차이, 기준끼리 첫날부터 어긋나면 종료 코드 2, 번호 정규화, meta mode=mod 필수, `proven_through`), `feature_fingerprint.py` 훅 개수 비교·패키지 DLL, `development/package_moves.json`(`stays`/`converted`), REFACTOR_EQUIVALENCE 5절(6층 설계 포함, 숫자 756·124로 갱신) |
| 3 | `service-host-editor-links.patch` | `edb2492ddd5b75f13d809a1c69023e4d09019446709c58be6b3869b34674450c` | 42파일 +1253 −114 | 새 `SAN14_Host.dll`(`host_api.h`, `host_main.cpp`, `native_host_services.inl`), 소비자 도우미 `host_services.h`·`host_links.h`, 계약 표 `service_contracts.h`, 편집기 연결 4가지(시작 메뉴 줄, 편집 세션, 명품 게시판 개성, 지형 표시), 로더 순서, 고정 DLL 목록 10곳, **옛 내보내기 대체 경로**(`LEGACY-EXPORTS`, Host·제공자가 없으면 예전과 같은 재시도·로그), `HOST_SERVICES_TEST` 틈과 새 `tests/host_consumers_fixture.cpp`, `development/fingerprint/allow-service-host.json`(의도한 로그 문자열 변화와 이유), MODULES.md 재생성, `generate_handoff.py`에 host |
| 4 | `game-view-api-prep.patch` | `80e09810061ffe6bbc6ff705cb14405689707d1c35f48c99b828b9215f33bd5c` | 18파일 +1823 −14 | 새 `tools/gen_game_view.py`, `development/game_view.json`, `development/grand_library/{lock,structs_extract}.json`, 생성물 `src/game_view.h`, `tests/game_view_fixture.cpp`, `tools/build_game_view_fixture.ps1`, `docs/GAME_VIEW.md`, game-view 모듈(입력 파일까지 owns), 늘 도는 `module-manifests` 경로에 `gen_game_view.py --check`, THIRD_PARTY.md 출처, 호출 지점 6곳 이전(아래 5절) |

**적용하지 말 것:** `service-broker-editor-links.patch`(창구를 Layout 안에 두던 옛 시제품). 폴더에서 보관 처리했다.

---

## 5. 적용과 커밋 나누기

```
git checkout -b refactor/packages main    # 패치 적용 전 로컬 main. 공개 기준이면 96cc755
# 각 패치를 적용하기 전에 git apply --check 를 먼저 돌리고, 막히면 거기서 멈춘다
git apply --check rules-and-package-boundary.patch && git apply rules-and-package-boundary.patch
git add -A && git commit -m "규칙: 기능 패키지 경계와 Host DLL"
git apply package-equivalence-tests.patch && git add -A && git commit -m "검사: 패키지 이동 동치 도구"
git apply service-host-editor-links.patch && git add -A && git commit -m "Host DLL과 편집기 연결 계약"
git apply game-view-api-prep.patch
```

game_view는 "한 커밋에 한 종류"(GAME_VIEW.md) 규칙대로 네 커밋으로 나눈다.

1. 생성기·헤더·사본·fixture·문서·매니페스트·`native_core.inl`의 `#include "game_view.h"`: `src/native_officer_filter.inl`, `src/native_personnel.inl`을 뺀 전부.
2. `native_officer_filter.inl`: 무장 찾기 `table(0x158,id,6000)` → `game_view::world::person_by_id` (1곳).
3. `native_personnel.inl`: 부상 등급 `[0x161]` → `game_view::person::injury_grade` (4곳).
4. `native_personnel.inl`: 로그의 게임 ID → `game_view::person::game_id` (1곳).

`git add -p`로 나누고, 커밋마다 지문을 떠서 직전 커밋과 `compare --same-code`로 비교한다(같은 코드여야 함).

---

## 6. 확인 방법

### 6.1 게임 없이 (리눅스·윈도 공통, 여기서 모두 통과 확인함)

```
python -B -X utf8 tools/gen_game_view.py --selftest          # 31건 PASS
python -B -X utf8 tools/gen_game_view.py --check             # game_view: ok
python -B -X utf8 tools/package_equivalence.py selftest      # 36건
python -B -X utf8 tools/trace_equivalence.py selftest        # 20건
python -B -X utf8 tools/feature_fingerprint.py selftest      # 12건
python -B -X utf8 tools/feature_fingerprint.py selftest-strings  # 10건
python -B -X utf8 tools/gen_module_manifests.py --check      # 73 modules, 0 problem
python -B -X utf8 tools/gen_installer_catalog.py --check     # 193 items, 0 problem
python -B -X utf8 tools/check_manifest.py                    # 기준과 같음: 1 error, 9 warnings
python -B -X utf8 tools/feature_deps.py --check              # 기준과 같음: 6건
python -B -X utf8 tools/select_checks.py plan --paths development/game_view.json --no-cache   # game-view 경로가 골라짐
```

기준 커밋 ef42172에 원래 있던 실패(새 문제 아님): `check_manifest` 오류 1건(`tools/build_public_smoke.ps1` 소유 없음), `feature_deps` 6건(ga_expand_files 33→34, missing_doc_refs 4→46, old_build mentions 70→78, old_image_path_files 4→5, tools_unreachable 0→1, build_public_smoke unreachable), `gen_module_table --check`의 `src/module_pointers.inl is stale`. 새 파일을 `git add` 하기 전에 돌리면 "owns path is not tracked" 경고가 더 나온다.

g++로 돌린 것: game_view fixture 12,672건(`-Wall -Wextra -Werror -fsanitize=address,undefined`), 성씨 길이·부상 등급 오프셋을 일부러 틀린 헤더는 각각 200건 실패로 잡힘. Host fixture 34건, Host 소비자 fixture 47건(windows.h 흉내).

### 6.2 윈도에서 로컬 세션이 할 것 (여기서 못 함)

1. 빌드와 저장소 검사
   ```
   tools\check_feature.ps1 -Changed
   tools\check_feature.ps1 -Feature game-view
   tools\check_feature.ps1 -Feature dll-split
   tools\build_split.ps1 -Both
   ```
   MSVC `/W4 /WX`, 여러 번역 단위 링크가 통과해야 한다.
2. 기능 지문
   ```
   python -B -X utf8 tools/run_checks.py --routes <전체> --keep-going --results build/development/<이름>.jsonl
   python -B -X utf8 tools/feature_fingerprint.py capture --name <이름> --results build/development/<이름>.jsonl --note <커밋>
   python -B -X utf8 tools/feature_fingerprint.py compare development/fingerprint/<기준>.json development/fingerprint/<이름>.json [--same-code | --allow development/fingerprint/allow-service-host.json]
   ```
   - 규칙·도구 커밋: 직전과 `--same-code`.
   - Host 커밋: `--allow development/fingerprint/allow-service-host.json`. 허용 목록 밖의 차이가 나오면 멈추고 원인을 본다.
   - game_view 네 커밋: 각각 `--same-code`.
3. 실게임 (Host 커밋 뒤)
   - 시작 메뉴에 「시나리오 편집」 줄이 나오고 들어가진다.
   - 편집기에서 칠한 칸이 바로 다시 그려진다.
   - 편집 중 조언·자동 명령·탐색 버튼이 숨겨진다.
   - 명품 게시판에 추가 개성이 보인다.
   - **같은 네 가지를 세 가지 설치에서 본다:** 전부 새 판 / `SAN14_Host.dll`을 뺀 설치 / 편집기만 옛 판. 뒤의 둘은 옛 내보내기 대체 경로로 똑같이 되어야 한다.
4. 0단계 실측: `check_feature -Changed -List`의 last_s와 `local_install.ps1 -CheckOnly` 시간을 기능 3개에 대해 적어 둔다.
5. 설치: `python -B -X utf8 tools/install_local.py prepare <버전> --modules <...,host,...> --note "..."` (편집기·편의 연결을 바꿨으므로 host 포함).

---

## 7. 확인하지 못한 것

- MSVC 빌드, 윈도에서 fixture 실행, `check_feature.ps1`, `build_split.ps1`.
- 실게임, runtime_smoke, 실제 추적 기록으로 5층 비교, 실제 DLL로 `feature_fingerprint capture`.
- 로컬 main(v18.2~v18.3 코드 포함, 공개 저장소에 없음)에 네 패치가 들어가는지와, 그 위의 검사 결과.
- `tests/mod_window_fixture.cpp` 8건 실패: 공개 저장소에 없는 파일이라 원인과 어느 기능 경로에 속하는지 보지 못했다.
- 로더 모의 검사(7가지 순서)는 Host 패치를 고친 작업 사본에서만 돌렸고, 네 패치를 합친 트리에서는 다시 돌리지 않았다.
- 서비스 구동자 감사는 하지 않았다. C-1에 나온 예(fast_menu의 map_tick, GA_1B4823, GA_1EDC30, terrain-edit의 엔진 소유)만 코드에서 직접 확인했다. 다른 공유 자리가 더 있을 수 있다.
- 6층(런타임 등록 표), 끄기 대조 도구, 중복 전역 검사 도구, 경계표 검사 도구는 설계만 있다.
- 배포 때 할 일: `public_source_manifest.json`·`source_audit.json`에 Host 추가(배포 때 재생성), `tools/build_public_smoke.ps1`이 Host를 빌드하게, USER_REQUESTS.md 갱신.
- 도서관의 성씨 표기(`utf16[14]`가 바이트 수)는 도서관 쪽에 정정 제안할 만하다(우리는 저장소에 아무것도 올리지 않았다).

---

## 8. 검토 지적별 판정

판정: **반영**(패치나 계획을 고침), **조정**(다른 방법으로 반영), **거절**(이유와 함께 그대로 둠). 치명·높음 항목 중 C-1, C-2, H-5는 코드에서 직접 확인했다.

| 지적 | 판정 | 무엇을 했나 / 이유 |
|---|---|---|
| C-1 경계표가 공용 백엔드를 패키지로 내보냄 | 반영(계획·규칙) | 확인: fast_menu 훅이 `run_map_tick`을 돌림(`native_fast_menu.inl:51`), GA_1B4823을 face_keep·face_timing이 함께 씀, GA_1EDC30을 district_intercept·sortie·tactic_priority가 씀, terrain-edit가 지형 엔진 전체를 소유. 규칙 "구동 훅은 백엔드에", 4.5단계 감사, 경계표 검사 도구, terrain-edit 분리 |
| C-2 DLL마다 생기는 전역 사본 | 반영(계획·규칙) | 확인: `core_services.h` 목록과 `mod_features`가 `inline` 전역, `is_our_dll`이 세 DLL만 앎, Layout V1에 owner 해제 없음. 규칙 "공유 상태는 Host 서비스로만", 1.5단계(읽기 서비스, 확장점, 중복 전역 검사, Layout V1 덧붙임) |
| C-3 1층이 실제 이동을 막고 틀린 이동을 통과시킴 | 반영(도구) | variant 함께 이동, 훅 개수 비교, DLL별 내보내기, 패키지 내보내기 하나, allow 전 종류·이유 필수, `stays`/`converted`, diag 배포 실패 |
| C-3 중 체인 순서·런타임 등록 | 조정 | 정적 지문으로는 볼 수 없어서 6층(런타임 등록 표)으로 설계하고 2단계에 구현 |
| C-3 중 남은 SAN14F_ 파일 | 조정 | `--built` 목록을 줄 때만 실패로(목록 없이는 어느 파일이 남은 것인지 알 수 없음) |
| C-4 5층이 아무거나 통과시킴 | 반영(도구) | `--days` 필수, 끝까지 도달, 빠진 날 차이, 판정 불가 종료 코드 2, 번호 정규화, meta mode=mod, `proven_through` |
| C-4 중 결정적 시드 | 조정 | `ai_trace_seed`를 우리 모드에서도 듣게 하는 것은 동작 변경이라 별도 커밋으로 계획에만 |
| H-1 없는 모듈 id | 반영(규칙) | 경계표를 실제 id로(host, caravan-stay는 1.5단계에 떼는 새 id로 표시), alias 사용 금지 명시 |
| H-2 새 소비자가 옛 내보내기로 돌아가지 않음 | 반영(Host 패치) | 대체 경로를 택함(Host 필수화보다 사용자 설치 습관과 SplitManage의 선택 모듈 처리에 맞음). 한 배포 뒤 3단계에서 제거. 로더 주석 고침 |
| H-3 Host 패치의 동치 증명 없음 | 반영(Host 패치) | 시험 틈, 소비자 fixture 47건, allow 파일 |
| H-4 4층이 개수·순서 변화를 실패로 안 봄 | 조정 | 지금 runtime_smoke는 자체 검사가 없고 패키지 이동 때 svc_install 개수는 정당하게 바뀐다. 6층 등록 표에서 기준과 비교해 실패로 만들고 의도한 차이는 allow로 |
| H-5 surname 길이 두 배 | 반영(game_view) | 우리 코드가 7글자로 읽음을 확인. `chars: 7`, 생성기가 `chars` 없는 utf16을 거절하고 `chars*2==N` 검사, fixture가 7글자를 기존 읽기와 비교 |
| H-6 패키지 게시 시점 | 반영(규칙·계획) | "단일 게시 전에 install, 실패는 자기 묶음만", 로더 모의 검사에 순서 검사 추가는 2단계 |
| M-1 Ref 경합 | 반영(Host 패치) | 작은 잠금 안에서 표와 세대를 함께, 세대 그대로일 때만 저장. 세대 읽기는 acquire |
| M-2 MODULES.md 낡음 | 반영 | 재생성, 머리말 7개 DLL |
| M-3 sources 누락 | 반영(Host 패치) | 계약 헤더를 5개 모듈 sources에 |
| M-4 생성기 규칙 구멍 | 반영(game_view) | 바이트 범위 충돌, `+` 없는 메모, WORLD 충돌, 모르는 키 거절, 모든 필드·조회표 `expect_off`, 도서관이 적은 id 범위와 `last` 비교, 주석 문구 정리. 자체 검사 31건 |
| M-5 스레드 계약 틀림 | 반영(game_view) | 헤더와 GAME_VIEW.md에 게임 스레드 전용, 불러오기 훅 안 조회 금지, 다른 스레드는 사본만 |
| M-6 입력만 바꾸면 검사 안 돔 | 반영(game_view) | 입력 파일을 owns에 넣고, 늘 도는 경로에 `--check` |
| M-7 이름 찾기 두 곳 남음 | 조정 | overlay 순서 계약이 생길 때까지 알려진 예외로 규칙에 적음 |
| M-8 save.plugin 순서 | 반영(계획) | 4단계에 순서 상수 계약, 세이브 바이트 비교·교차 불러오기 |
| M-9 1층 문서 숫자 | 반영(도구 패치) | 756자리, 빈 feature 124곳. hook_owners 채우기는 독립 커밋으로 |
| 낮음: Host 주석·try/catch·AI-CONTRACT·이름 검사·DLL 고정 | 반영(Host 패치) | 모두 고침 |
| 낮음: 라이선스 표기 | 반영(game_view) | 기여자·저장소·라이선스 링크·수정 사실을 사본·헤더·THIRD_PARTY.md에 |
| 낮음: `--refresh`가 작업 트리를 읽음 | 반영(game_view) | `--commit`, `git show <sha>:docs/orig/structs.json`, git 실패면 멈춤 |
| 낮음: gold 부호, 도시 범위 | 반영(문서) | GAME_VIEW.md에 옮길 때 주의(부호 유지 캐스트, 관문까지 읽는 자리는 `city_by_id`로 바꾸지 않음) |
| 낮음: 한 커밋에 세 종류 | 반영(인계) | 5절대로 네 커밋으로 나눔 |
| 낮음: 조회 함수가 쓰기 가능 포인터를 돌려줌 | **거절** | `table()`의 `Obj`와 같은 형이어야 호출 지점을 캐스트 없이 바꾸고 `--same-code`가 성립한다. game_view 자신은 쓰지 않는다는 점을 헤더에 적음 |
| 낮음: SAN14F_ 접두 대소문자 | 반영(도구) | 대소문자 무시 |
| 낮음: 배포 시점 파일 | 조정 | 저장소 교훈 G3대로 배포 때 재생성. 7절에 적음 |
| 낮음: 패치가 단독으로 완결 안 됨 | 반영 | 적용 순서를 규칙 → 도구 → Host → game_view로 고정 |
| 3절-1 계획서 머리말이 폐기 패치를 가리킴 | 반영 | 이 문서가 최종. 계획서 머리말도 고침 |
| 3절-2 단계와 패치 순서 다름 | 반영 | 편집기 연결을 1단계에 합치고 3단계는 옛 경로 제거로 |
| 3절-3 game_view 단계 없음 | 반영 | 0.5단계, `--same-code`로 증명 |
| 3절-4·7 공용 서비스 구동 위치, 경계표 자기 규칙 위반 | 반영 | C-1과 같음. terrain-edit의 advisor-briefing 의존도 경계표 비고에 |
| 3절-5 "Layout은 그대로" | 반영 | "V1 끝에 칸만 덧붙인다" |
| 3절-6 SESSION_RULES §5 | 반영(규칙 패치) | host 추가, 일곱 모듈 |
| 6절-7 검사 시간 기대 | 반영 | 1절 끝: 개발 루프만 빨라지고 설치 전 전체 검사는 같음 |
| 2층(옮긴 코드)을 패키지에 그대로 못 씀 | 반영(계획) | 2층은 커밋을 넘는 비교 대신 중복 전역 검사와 6층으로 보완. 끄기 대조 도구는 2단계 |

---

## 9. 로컬 세션에 같이 전할 것

- 패치 적용은 사용자가 시킨 브랜치에서만 한다. 원격 push·PR은 사용자가 따로 말할 때만.
- 저장소 규칙: 파일의 원래 줄바꿈·BOM을 지킨다(MOD_DEV_LESSONS U). 설치는 `install_local.py`로만, 게임을 끈 상태에서.
- 도서관 저장소의 `bootstrap.ps1`·`prepare.ps1`은 실행할 필요 없다. game_view 갱신은 `gen_game_view.py --refresh --library <체크아웃> --commit <sha>`가 git으로 파일만 읽는다.
- 모의 검사 통과는 실게임 확인이 아니다. 보고할 때 구분한다.
