> 기록용 사본(2026-12-15에 저장소로 옮김). 처음 계획 그대로이고 지금 코드보다 오래됐다. 지금 상태와 다음 할 일은 `docs/REFACTOR_HANDOFF.md`, 규칙은 `docs/PACKAGE_RULES.md`가 기준이다. 둘이 다르면 그쪽을 따른다.

> 원본: 클라우드 세션이 만든 Claude Doc 「SAN14 AI 모드 기능 패키지·모드 관리자 전환 계획」 rev 77(검토 전 판, 본문 1~15절, 부록 A~C 다른 모더 규칙·통합패치 가져오기). 검토를 반영한 최종본은 FINAL_HANDOFF.md.

# SAN14 AI 모드 기능 패키지·모드 관리자 전환 계획

Dec 12, 2026 · @MynameisJ

이 계획은 우리 기능을 기능별 DLL(기능 패키지)로 나누고, 공용 부분을 새 기능 호스트 DLL(SAN14\_Host.dll)에 두는 리팩토링 계획이에요. 다른 모더의 모드를 받는 일은 우리 규칙이 자리 잡은 뒤로 미루고 부록 A\~C에 남겨 두었어요. 규칙 개정안은 rules-and-package-boundary.patch, 동작이 같은지 증명하는 테스트 코드는 package-equivalence-tests.patch, 1·3단계 시제품은 service-broker-editor-links.patch예요. 저장소: t3ferii/san14ce-ai-mod, 기준 커밋 ef42172 (2026-12-11). 저장소는 읽기만 했고, 빌드나 실게임으로 확인한 내용은 아니에요. 확인한 범위는 14절에 적었어요.

## 1. 요약

- 방향: 우리 기능 DLL만 리팩토링하고 쪼개요. 패키지 규칙(PACKAGE\_RULES.md)을 먼저 정해 두면, 다른 모더도 나중에 같은 규칙으로 따라올 수 있어요.
- 새 DLL은 기능 호스트 SAN14\_Host.dll 하나예요. 서비스 창구, 확장점, 패키지 목록과 수명, 개발판 핫 리로드를 맡고 훅은 직접 걸지 않아요. Layout은 지금처럼 훅 관리자와 UI 진입만 맡아요.
- 기능 패키지는 SAN14F\_\<id>.dll이에요. 패키지 하나 = DLL 하나 = module.json의 package 하나 = 설치기 묶음 하나예요. 경계는 6절에 확정했어요.
- 실행 파일은 고정 DLL 7개(로더, Layout, Host, CombatAI, Convenience, CCZ, 편집기) + 기능 패키지 + 설치기가 돼요. 이 규칙 개정은 9절과 rules-and-package-boundary.patch에 있어요.
- 리팩토링 전후로 게임 결과가 같은지 테스트로 증명해요. 옮기기 커밋은 훅 자리·문자열·설정·검사 결과 비교, 모의 검사, 실게임 기록 비교, 같은 세이브 AI 추적 비교를 모두 통과해야 들어가요(8절, package-equivalence-tests.patch).
- 단계는 0\~7단계예요. 지난번 시제품 패치는 1단계와 3단계 일부인데, 그 창구 코드는 Layout이 아니라 Host로 옮겨야 해요.
- 말단 기능 하나를 고쳤을 때 검사 시간은 지금 77\~93초에서 20\~40초로 줄 것으로 추정해요(재 본 값은 아님).

## 2. 지금 상태

### 2.1 DLL과 올리는 순서

- dinput8.dll(로더) → SAN14\_Layout.dll → SAN14\_ScenarioEditor.dll(기능설정.ini \[scenario\_editor\] enabled=1일 때) → SAN14\_CombatAI.dll + SAN14\_Convenience.dll → SAN14\_CCZ.dll(Convenience가 올림). 설치기는 AI모드\_설치관리자.exe 하나예요.
- 로더 코드: src/module\_loader.cpp (79줄). 편집기를 위해 AI 그룹이 모두 꺼져도 Convenience를 올리는 특례가 52\~57줄에 있어요.
- Layout(src/layout\_main.cpp, native\_layout\_core.inl)은 훅 관리자, 주소표(GA), UI 서비스, 오버레이·창 프로시저, 로그를 맡아요. API는 src/layout\_api.h의 San14LayoutApiV1이고, 크기를 확인하며 끝에 덧붙이는 규칙을 써요.
- 각 DLL은 /MT라 CRT가 따로예요. 그래서 DLL 사이에서는 C ABI만 안전해요.

### 2.2 기능 분포 (development/features.json, 71개)

| DLL | 기능 수 |
| --- | --- |
| Convenience | 49 |
| tool(개발 도구) | 9 |
| CombatAI | 7 |
| Layout | 3 |
| loader, CCZ, ScenarioEditor | 각 1 |

src는 약 10만 4천 줄이고, Convenience는 native\_adapter.cpp, tu\_convenience\_ui.cpp, tu\_convenience\_terrain.cpp 세 단위로 빌드돼요(SAN14\_MULTI\_TU).

### 2.3 이미 있는 모드 관리자 기반

- 매니페스트 61개: development/modules/\<id>/module.json (provides·uses 칸은 비어 있음)
- 충돌 검사: tools/mod\_compat.py
- 설치기 항목 94개: development/installer\_map.json → 설치기 카탈로그 생성
- 모듈 표: development/module\_registry.json → module\_table, unity, closure, pointers .inl 생성
- 공용 구독 목록: src/core\_services.h (map\_tick, domestic\_tick, appear\_prefetch, ui\_dialogs, progress\_flush, overlay 순서 상수, duel\_grid, delegate\_panel)
- 저장 사이드카: src/save\_host.h 플러그인

다만 이것들은 모두 빌드할 때 쓰는 논리 모듈이에요. 실제로 켜고 끄는 단위는 DLL 6개와 기능설정.ini예요.

### 2.4 지금 규칙 중 바꿔야 할 것

- SESSION\_RULES.md §1: "DLL 6개 + 설치기, 새 DLL 금지". FEATURE\_RULES.md와 AGENT\_WORKER.md에도 같은 금지가 있어요.
- docs/MOD\_MANAGER\_DESIGN.md: 불변식 I-M1(게임 DLL은 매니페스트를 읽지 않음), I-M4(카탈로그가 DLL 구성을 바꾸지 않음), §10(런타임 매니페스트 로딩과 새 DLL은 목표가 아님).
- 고치는 내용은 9절에 정리했어요.

### 2.5 편집기와 Convenience의 결합 (확장 기능의 대표 사례)

| 방향 | 연결 | 위치 |
| --- | --- | --- |
| 편집기 → Convenience | SAN14TerrainEditorMark / Marks / Sync | native\_terrain\_edit.inl:475\~480, scenario\_editor\_dll.cpp:591 |
| Convenience → 편집기 | SAN14EditorReady / TitleRequest / TitleIdle | native\_ccz\_title.inl:23\~35 |
| Convenience → 편집기 | SAN14EditorSessionActive | scenario\_editor\_link.h:17 |
| Convenience → 편집기 | SAN14EditorExtraTrait | native\_awards.inl:480 |
| 편집기 → 게임 | traits9 패치 바이트 직접 읽기 | scenario\_editor\_dll.cpp:1121 |
| 로더 | 편집기용 Convenience 강제 로드 | module\_loader.cpp:52\~57 |

찾는 방식도 셋이 섞여 있어요. 두 곳은 한 번 실패하면 끝까지 null이고, 한 곳은 2초마다 다시 찾아요. 지금은 로더의 순서 덕에 돌아가요.

### 2.6 검사 시간 (docs/CHECKS.md 실측, 11월)

| 경로 | 시간 |
| --- | --- |
| check\_feature -Changed, 캐시 없음 | 77\~93초 (split-module 약 60초, 호환 실행 23회) |
| 같은 경로, 캐시 있음 | 10\~17초 |
| dll-split -Build | 141\~174초 |
| 늘 도는 4가지 | 5\~9초 |

말씀하신 5분은 설치 전 점검(local\_install -CheckOnly: dll-split과 build\_split -Both)이라고 짐작해요. 0단계에서 직접 재서 확정해요.

## 3. 목표 구조

### 3.1 층

1. 로더(dinput8.dll): 설치기가 만든 목록 파일 AI\_TacticsMod\\load\_list.ini만 읽고 그 순서대로 올려요. 한 DLL이 실패하면 그것만 빠지고 이유가 로그에 남아요.
2. Layout(SAN14\_Layout.dll): 지금 그대로 훅 관리자, 주소표(GA), UI 진입을 맡아요. 서비스 창구나 패키지 관리는 넣지 않아요.
3. 기능 호스트(SAN14\_Host.dll, 새로 만듦): 서비스 창구, 확장점, 패키지 목록과 수명, 개발판 핫 리로드를 맡아요. Layout 공개 API V1만 쓰고 훅을 직접 걸지 않아요. 기능 코드는 없어요.
4. 백엔드: 지형 엔진, save\_host, 오버레이·UI 대화상자, 내정 틱 같은 공용 기능이 Host에 서비스를 내놓아요. 처음에는 SAN14\_Convenience.dll이 그대로 백엔드예요.
5. 기능 패키지: SAN14F\_\<id>.dll. 내보내기 하나로 자신을 설명하고, 경계는 C ABI만 써요. 자기 훅은 Layout API로 직접 걸고, 다른 기능은 Host 창구로만 불러요.

올리는 순서: dinput8 → Layout → Host → 편집기 → CombatAI + Convenience → CCZ → SAN14F\_\* (목록 순서). 로더가 DLL을 올리면 Host가 각 패키지의 설명을 읽고 필요한 계약을 확인한 뒤 install을 불러요.

### 3.2 왜 Layout이 아니라 별도 DLL인가

- Layout은 훅 관리자라 거의 모든 기능이 기대요. 여기에 서비스 등록과 패키지 수명까지 넣으면 그 부분을 고칠 때마다 Layout 전체 검사가 돌아요.
- Host는 훅을 걸지 않아서 안개 모드 화이트리스트나 vtable 경합 규칙과 얽히지 않아요.
- 핫 리로드 때 패키지를 내리고 올리는 주체가 Host라서, Layout은 다시 올릴 일이 없어요.
- 비용은 고정 DLL이 하나 느는 것이에요. build\_split.ps1, install\_local.py, SplitManage.ps1 등 10곳(MOD\_DEV\_LESSONS T)을 한 번 고쳐야 해서, 1단계에서 이 목록을 매니페스트에서 생성하게 바꾸는 일과 같이 해요.

### 3.3 서비스 창구 (기능 호스트가 제공)

```
const San14HostApiV1 *SAN14HostGetApi(uint32_t abi);  // Host의 내보내기 하나

int  svc_provide(owner, name, version, table, size);   // 서비스 하나: 같은 이름·버전 두 번째는 거절(-4)
const void *svc_get(name, version, &size);             // 없으면 nullptr, 나중에 다시 물어도 됨
int  ext_add(owner, point, version, table, size);      // 확장점: 여러 항목, 등록 순서대로
int  ext_list(point, version, out, max);
int  svc_withdraw(handle);
uint32_t svc_generation();                              // 등록이 바뀔 때마다 바뀜(캐시 무효화, 핫 리로드)
```

- San14HostApiV1도 Layout API처럼 첫 칸이 uint32\_t size이고, 칸은 끝에만 덧붙여요. 서비스 표도 같아요. 소비자는 받은 크기를 보고 칸을 읽어요.
- 호환이 깨지는 변경은 버전 번호를 올리고, 두 버전을 나란히 둘 수 있어요.
- 이름과 owner는 1\~31자예요. 넘으면 잘라 쓰지 않고 거절해요.

### 3.4 기능 패키지 계약 (2단계에서 도입)

```
struct San14FeatureDescV1 {
    uint32_t size, abi;
    const char *id;              // module.json id
    const char *const *uses;     // "terrain.marks>=2" 같은 필요 계약, nullptr로 끝
    bool (__cdecl *install)(const San14LayoutApiV1 *layout, const San14HostApiV1 *host);
    void (__cdecl *uninstall)();  // 개발판 핫 리로드용
    void (__cdecl *quiesce)();    // 진행 중 호출이 끝나길 기다림
};
extern "C" const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi);
```

- 패키지의 내보내기는 이것 하나와 C ABI 함수뿐이에요.
- std::string, std::function, 예외는 경계를 넘지 않아요. tu\_ui\_api.h의 number\_pad처럼 안에서 std::function을 쓰는 것은 괜찮아요.
- install이 false를 돌려주면 Host가 그 패키지가 건 훅을 모두 풀고 빼요. 이유는 로그에 남아요.

### 3.5 안개 모드 화이트리스트 (C-1)

안개 모드는 vtable 경합 칸의 포인터가 Convenience, CombatAI, CCZ 안에 있을 때만 체인해요(native\_layout\_core.inl:388, LAYOUT\_NEED\_WHITELIST). 그래서 그런 칸을 쓰는 기능은 Convenience 안의 고정 썽크 표를 거쳐 패키지로 넘어가야 해요. 이 표는 핫 리로드에도 필요해요(7단계).

## 4. 확장 기능 원칙과 계약

원칙: 백엔드가 확장점과 서비스를 정의하고, 확장 기능이 거기에 등록해요. 백엔드 코드에는 확장 기능의 DLL 이름이 나오지 않아요. 매니페스트의 uses에 적힌 계약을 보고 모드 관리자가 필요한 백엔드를 자동으로 켜요.

### 4.1 편집기 연결의 새 모양

| 계약 | 종류 | 제공 | 사용 | 대체하는 것 |
| --- | --- | --- | --- | --- |
| terrain.marks v2 | 서비스 | Convenience 지형 엔진 | 편집기 | SAN14TerrainEditorMark/Marks/Sync |
| editor.session v1 | 서비스 | 편집기 | Convenience 조언 오버레이, 자동 명령 | SAN14EditorSessionActive |
| title.menu v1 | 확장점 | Convenience 시작 화면 | 편집기가 항목 등록 | SAN14EditorReady/TitleRequest/TitleIdle |
| item.extra\_trait v1 | 확장점 | Convenience 명품 게시판 | 편집기가 항목 등록 | SAN14EditorExtraTrait |

- 계약은 src/service\_contracts.h 한 파일에 모아요. 지형 표시 레코드(u32 hex, u8 next, u8 original, i16 height)도 여기서 한 번만 정의해요.
- 개성 칸 수(5 또는 9)는 옮기지 않아요. 통합패치의 Traits9 모드도 같은 바이트를 9로 바꾸므로 게임에서 직접 읽는 지금 방식(scenario\_editor\_dll.cpp:1121)이 맞아요.
- 로더 특례(module\_loader.cpp:52\~57)는 2단계에서 지워요. 편집기 매니페스트에 uses: terrain.marks>=2, title.menu를 적으면 관리자가 Convenience의 해당 백엔드를 켜요.

### 4.2 다음에 계약으로 옮길 공용 기능 (4단계)

- core\_services.h의 구독 목록 8개 → 확장점(순서 상수는 그대로)
- save\_host 사이드카 플러그인 → 확장점
- 지형 엔진의 다른 소비자, 오버레이, ui\_dialogs → 서비스

## 5. 모드 관리자 설계

### 5.1 매니페스트 (module.json에 칸 추가)

| 칸 | 뜻 |
| --- | --- |
| package | 담기는 DLL 파일 이름(없으면 호스트 DLL 안) |
| provides | 내놓는 서비스와 확장점, 버전 포함 |
| uses | 필요한 계약("terrain.marks>=2") |
| extends | 등록하는 확장점 |
| depends, conflicts | 지금처럼 |

### 5.2 동작

- 설치기 카탈로그는 매니페스트에서 생성해요(installer\_map.json은 표시 순서와 묶음만 맡음).
- 켜기: 필요한 계약을 내놓는 패키지를 자동으로 켜고, 무엇이 같이 켜지는지 보여 줘요.
- 충돌: mod\_compat.py 규칙으로 켜기 전에 막아요.
- 끄기: 목록에서 빼기만 해요. 그 기능의 훅이 하나도 안 걸려 원작 동작으로 돌아가요.
- 설정은 계속 기능설정.ini 하나에 두고, 목록 파일 load\_list.ini는 설치기만 써요.

## 6. 패키지 경계 (확정)

49개를 다 나누지 않고 설치기에서 켜고 끄는 단위로 나눠요. 같은 내용이 규칙 개정안의 docs/PACKAGE\_RULES.md에 들어 있어요.

경계 규칙:

- 패키지 하나 = SAN14F\_\<id>.dll 하나 = module.json의 package 값 하나 = 설치기 묶음 하나. 묶음 안의 스위치는 여러 개여도 돼요.
- 서로 직접 부르는 모듈(MODULARIZATION\_PLAN.md의 SCC)은 한 패키지에 둬요. 서비스로 끊기 전에는 쪼개지 않아요.
- 패키지끼리, 패키지와 Convenience 사이는 Host 창구로만 연결해요. DLL 이름 찾기나 GetProcAddress로 남의 내부 함수를 부르지 않아요.
- vtable 경합 칸(LAYOUT\_NEED\_WHITELIST)을 쓰는 기능은 Convenience 안 고정 썽크 표를 거쳐요.
- 세이브에 자료를 남기는 기능은 Host의 save.plugin 확장점으로 등록하고, 세이브 형식은 바꾸지 않아요.
- 크기 하한은 없어요. 패키지 하나만 고쳤을 때 빌드와 검사가 1분을 넘으면 쪼갤 후보로 적어요.
- 패키지를 끄거나 빼면 원작 동작(또는 그 전에 깔린 모드 동작)으로 돌아가야 해요.

| 파일 | 담는 기능(모듈 id) | 옮기는 단계 | 비고 |
| --- | --- | --- | --- |
| SAN14\_Layout.dll | layout, layout-registry, shared-overlay | 그대로 | 고정 |
| SAN14\_Host.dll | host-services, package-registry | 1단계 새로 | 고정, 기능 코드 없음 |
| SAN14\_Convenience.dll | core, ui-common, convenience-misc, progress-native, field-io-revision, wall-age-save, area-index, layout-wait | 남음 | 공용 백엔드. 아직 옮기지 않은 기능도 여기 |
| SAN14\_CombatAI.dll | ai, sortie, combat-rebuild, field-activity, small-army-campaign, campaign-revision, ambush-combat | 그대로 | 고정 |
| SAN14\_CCZ.dll | ccz-sprites | 그대로 | 고정 |
| SAN14\_ScenarioEditor.dll | scenario-editor | 3단계에 연결만 바꿈 | 고정 |
| SAN14F\_caravan\_stay.dll | caravan-stay(79줄) | 2단계 시범 | 말단 |
| SAN14F\_name\_lookup.dll | name-lookup(122줄) | 2단계 시범 | 말단 |
| SAN14F\_info.dll | advisor-briefing, diplomacy-intel, route-display, army-label, damage-preview | 5단계 첫 묶음 | damage-preview는 2단계 시범으로 먼저 나갔다가 여기에 합침 |
| SAN14F\_quick.dll | fast-menu, speed-buttons, rank-fast, drag\_learn, face-keep, trait-hover, auto-commands | 5단계 | trait-hover는 modpack에 약하게 의존 |
| SAN14F\_perf.dll | path-fast, path-count, appear-batch, district-intercept | 5단계 | 설치기 성능 묶음 |
| SAN14F\_modpack.dll | modpack-v16, traits9-captive | 5단계 | 12월 4일 ModPack DLL 퇴역 뒤 Convenience 안에 있음 |
| SAN14F\_multiplay.dll | multiplay | 5단계 | 12월 4일 Multiplay DLL 퇴역 뒤 Convenience 안에 있음 |
| SAN14F\_diag.dll | ai-trace, progress-log | 5단계 | 개발판만, 배포판에서 빠짐 |
| SAN14F\_domestic.dll | merit, awards, domestic, corps-domestic, terrain-edit, tactic-priority, personnel, recruitment, region-officers 등 | 5단계 마지막 | SCC S1이 풀릴 때까지 한 덩어리 |

표에 없는 모듈은 Convenience에 남아요. 옮길 때 이 표와 module.json의 package를 같은 변경에서 고쳐요.

## 7. 단계별 계획

모든 단계의 공통 조건: 끝나면 지금처럼 설치하고 게임이 동작해야 하고, 8절의 동등성 검사 다섯 층을 통과해야 해요. 1단계처럼 기능을 옮기지 않는 단계는 이동표가 비어 있는 채로 같은 검사를 돌려요.

순서는 규칙 → Host → 패키지 틀과 시범 → 편집기 연결 → 공용 서비스 → 묶음 이전 → 설치기 화면 → 핫 리로드예요. 2단계가 끝나면 말단 기능 하나를 고칠 때 그 DLL만 빌드하고 검사하는 흐름을 쓸 수 있어요.

### 0단계: 규칙과 기준값

- 바뀌는 것: rules-and-package-boundary.patch 적용(SESSION\_RULES §1, FEATURE\_RULES, MOD\_MANAGER\_DESIGN I-M1·I-M4·§10, AGENT\_WORKER, 새 PACKAGE\_RULES.md).
- 바뀌는 것: package-equivalence-tests.patch 적용(8절 도구), hook\_map.py가 빈 feature 칸 117곳을 채우게 함.
- 기준값: check\_feature -Changed -List의 last\_s, local\_install -CheckOnly 시간을 기능 3개에 대해 기록.
- 동등성 기준: 이 커밋에서 기능 지문, runtime\_smoke 기준, 같은 세이브 추적 2번(기준과 잡음)을 떠 둬요.
- 끝 기준: 개정된 규칙 문서, 기준값 표, 동등성 기준 파일.

### 1단계: 기능 호스트 DLL과 서비스 창구 (시제품 패치 일부)

- 바뀌는 것: SAN14\_Host.dll을 새로 만들어요(host\_api.h, Host 본체). 시제품 패치에서 Layout에 넣었던 창구 코드(native\_layout\_services.inl, layout\_api.h 끝 6칸)를 Host로 옮기고, 소비자 도우미 layout\_services.h는 host\_services.h로 바꿔요. Layout은 바뀌지 않아요.
- 고정 DLL을 더하는 데 필요한 10곳(build\_split.ps1, install\_local.py, SplitManage.ps1 등)을 이번에 매니페스트에서 생성하게 바꿔요. 그 뒤로는 패키지를 더할 때 module.json만 고쳐요.
- 확인: host\_fixture(창구 검사), dll-split -Build, verify\_split\_exports, 로더 순서 검사.
- 끝 기준: 기존 소비자는 아무것도 바뀌지 않고, Host가 올라와 창구만 생김.

### 2단계: 로더 목록, 패키지 틀, 말단 시범

- 바뀌는 것: 설치기가 load\_list.ini를 쓰고 로더가 그대로 올림. San14FeatureDescV1과 Host의 패키지 설치 도입. caravan-stay, name-lookup, damage-preview를 SAN14F\_ 시범으로 분리. 로더 특례 제거. 로더 실패 로그 추가(리뷰 2번).
- 확인: verify\_loader.py, pure\_loader\_fixture 확장, 시범 패키지 fixture, 설치기에서 끄고 켜기 실게임.
- 끝 기준: 시범 패키지 하나만 고쳤을 때 그 DLL만 빌드되고, 검사 시간이 기준값보다 줄었음을 측정.

### 3단계: 편집기 연결 이전 (시제품 패치 포함)

- 바뀌는 것: 계약 4개(4.1 표)로 연결 이전, 지형 표시 레코드 한 곳 정의, 계약 함수 안의 예외 차단. 옛 내보내기 8개는 한 배포 동안 유지해요. 설치기가 모든 DLL을 함께 깔아서 한 배포면 충분해요.
- 확인: scenario\_editor\_fixture, terrain\_edit\_fixture, build\_native\_panels.py. 실게임에서 시작 메뉴 「시나리오 편집」 줄, 칠한 칸 다시 그리기, 편집 중 조언·탐색 버튼 숨김, 명품 게시판 개성.
- 끝 기준: 편집기와 Convenience 사이에 DLL 이름 찾기가 없음(옛 내보내기는 제공만).

### 4단계: 공용 서비스 창구화

- 바뀌는 것: core\_services.h 구독 목록은 Host 확장점으로, save\_host 플러그인은 Host의 save.plugin 확장점으로. 순서 상수는 그대로.
- 확인: core\_services\_fixture, 저장·불러오기 실게임.

### 5단계: 묶음별 이전 (MODULARIZATION\_PLAN W6 A\~E)

- 순서: info → quick → perf → modpack → multiplay → diag → domestic(마지막).
- 바뀌는 것: 묶음마다 module.json package 칸, 설치기 항목, fixture. 빌드 잡과 설치 목록은 1단계 생성기가 만들어요. 안개 C-1 칸은 Convenience의 고정 썽크 표로.
- 확인: 묶음마다 split-module 한 번, runtime\_smoke, 안개 모드와 같이 켠 실게임.

### 6단계: 설치기 패키지 화면

- 바뀌는 것: 매니페스트에서 생성한 목록, 의존 자동 켜기, 충돌 차단.
- 확인: installer\_gui\_roundtrip.ps1, installer\_atomic\_fixture.ps1.

### 7단계: 개발판 핫 리로드

- Host가 맡아요. 순서: ui\_release → 훅 해제 → 진행 중 호출 0까지 대기(quiesce) → 다른 파일 이름으로 새 DLL 올리기 → install. 옛 이미지는 메모리에 남겨 둬요.
- 개발판에서만 켜요. 배포판에는 넣지 않아요.

## 8. 동작이 같다는 증명 (리팩토링 동등성 검사)

리팩토링만으로 버그가 생기지 않게, 기능을 패키지로 옮기는 커밋은 "옮기기만" 하고 아래 다섯 층을 모두 통과해야 들어가요. 동작을 바꾸는 수정은 다른 커밋으로 나눠요. 저장소에 이미 있는 기능 지문(feature\_fingerprint.py, 훅 606곳·문자열·설정·검사 결과), 단위 동등성(unit\_equivalence.py), 실게임 최소 확인(runtime\_smoke.py)을 그대로 쓰고, 패키지 이동과 게임 결과 비교에 필요한 도구 두 개를 새로 만들었어요.

| 층 | 같아야 하는 것 | 도구 | 게임 실행 |
| --- | --- | --- | --- |
| 1 패키지 이동 지문 | 훅 자리의 주소·길이·소유자·원래 함수·가드. dll만 이동표대로 Convenience → 패키지로 바뀜. 문자열, 옛 내보내기, 설정 키와 기본값, 검사 결과 | package\_equivalence.py (새로) | 없음 |
| 2 옮긴 코드 | 옮긴 모듈의 전처리 결과가 옮기기 전과 같음 | unit\_equivalence.py (있음) | 없음 |
| 3 기능 모의 검사 | 그 기능의 fixture가 같은 입력에서 같은 결과, 검사 수가 줄지 않음 | check\_feature (있음) | 없음 |
| 4 설치 결과 | 시작 기록, 실패 신호, 30일 활동이 기준 실행과 같음 | runtime\_smoke.py (있음) | 진단판 10\~15분 |
| 5 같은 세이브 게임 결과 | 같은 세이브에서 관전으로 돌린 AI 추적 기록이 날마다 같음 | trace\_equivalence.py (새로) | 진단판, 기준 2번 + 새 빌드 1번 |

- 5층의 잡음: 원작 전역 난수가 순 시작 구간 밖에서는 자유롭게 돌아서, 같은 빌드도 두 번 돌리면 어긋날 수 있어요(SIMULATOR\_DESIGN 1.0, 같은 세이브 두 번에 첫 순 판단 276회가 같고 군세 번호만 1 밀린 기록이 있음). 그래서 기준 빌드를 두 번 돌려 잡음을 재고, 새 빌드는 "기준 두 번이 같은 날에는 반드시 같고, 기준 두 번보다 먼저 어긋나면 실패"로 판정해요.
- 끄기 대조: 패키지를 목록에서 뺀 실행은, 옮기기 전 빌드에서 그 기능 스위치를 끈 실행과 4·5층이 같아야 해요.
- 의도한 차이는 기존 규칙처럼 --allow 파일에 이유와 함께 적어야만 통과해요.
- 1층에서 확인한 점: 기준 지문에서 Convenience 훅 117곳은 feature 칸이 비어 있어요. 그래서 이동표는 모듈 id 말고 훅 owner로도 패키지를 정하게 했고, 0단계에서 hook\_map.py가 이 칸을 채우게 하면 모듈 id만으로 충분해져요.
- 테스트 코드: package-equivalence-tests.patch. package\_equivalence.py(자체 검사 17가지), trace\_equivalence.py(자체 검사 10가지), 지문이 SAN14\_Host.dll과 SAN14F\_\*.dll도 담게 한 수정, 빈 이동표 development/package\_moves.json, REFACTOR\_EQUIVALENCE.md 5절, checks-selftest에 t5c·t5d 추가.
- 확인한 것: 깨끗한 클론에 두 패치가 함께 적용되고 자체 검사가 모두 통과했어요. 실제 지문(refactor-ui.json)에서 외교 정보 훅 20곳을 패키지로 옮긴 것처럼 바꾸면 통과하고, 그중 한 곳만 Convenience에 남기면 실패하는 것도 확인했어요. 5층은 진짜 추적 기록으로는 아직 돌려 보지 않았어요.

## 9. 규칙 개정안

파일: rules-and-package-boundary.patch. 깨끗한 클론에서 git apply --check가 통과해요.

| 문서 | 바뀌는 것 |
| --- | --- |
| SESSION\_RULES.md §1 | "DLL 6개 + 설치기, 새 DLL 금지" → 고정 DLL 7개 + SAN14F\_ 기능 패키지 + 설치기. 표에 Host 행, Layout 행에 "서비스·패키지 관리는 넣지 않음", 편집기 행에 "Convenience와는 Host 창구로만". 기능 패키지 규칙, 패키지를 더할 때 손댈 곳(module.json과 생성기), 훅 소유자 규칙 추가 |
| FEATURE\_RULES.md | 새 DLL 금지 → 기능 패키지 SAN14F\_ 허용. DLL 표에 Host와 SAN14F\_ 행 |
| MOD\_MANAGER\_DESIGN.md | I-M1: 로더와 Host는 load\_list.ini만 게임 시작 때 한 번 읽음. I-M4: DLL 구성은 load\_list.ini로만 바뀜. §10: 새 DLL은 SAN14F\_와 Host만, 다른 모더 패키지는 나중 일 |
| AGENT\_WORKER.md | 작업 지시에 있을 때만 SAN14F\_ DLL을 만듦 |
| docs/PACKAGE\_RULES.md (새 문서) | 6절의 경계 규칙과 경계표, 이동 동등성 규칙(옮기기만 하는 커밋, 8절 다섯 층 통과) |

적용: 저장소 루트에서 git apply rules-and-package-boundary.patch. 문서만 바뀌고 코드는 바뀌지 않아요.

## 10. 검사 시간 계획

| 바꾼 곳 | 도는 검사 | 예상 |
| --- | --- | --- |
| 말단 패키지 하나 | 그 DLL 빌드, 그 fixture, 코어 모의 객체 위 계약 검사, 늘 도는 4가지 | 20\~40초(추정) |
| 백엔드나 코어 | 지금 경로(split-module 포함) | 지금과 같음 |
| 설치 직전 | 전체 | 지금과 같음 |

게임 안 확인 시간은 핫 리로드로 줄여요. 막히는 점은 셋이에요.

1. 다른 모드가 체인한 vtable 칸은 훅을 풀어도 기능 DLL 안의 썽크를 계속 가리켜요(native\_layout\_core.inl:632). 고정 썽크 표가 필요해요.
2. 릴레이 풀 256칸과 훅 표 512칸은 다시 쓰지 않아요(:287, :307, :334). 주석상 이미 409칸 정도 쓰고 있어서, 다시 올릴 때마다 칸을 재사용해야 해요.
3. 기능 상태는 save\_host의 encode/decode로 넘겨야 해요.

원작 함수 호출 안전성(MOD\_DEV\_LESSONS Q), 오래 돌리기, 저장·불러오기는 계속 실게임과 runtime\_smoke로 확인해야 해요.

## 11. 코드 리뷰 결과

| 순위 | 내용 | 위치 | 상태 |
| --- | --- | --- | --- |
| 낮음 | 모르는 빌드에서 금지 진입점 목록이 0으로 굳음 | native\_layout\_core.inl:534 | 사용자 판단 반영: 모르는 빌드는 어차피 주소를 다시 조사하므로 낮음. 서명 해석기(game\_addresses.h:519)로 기능이 도는 동안에만 목록이 비고, 고치려면 목록을 쓸 때 주소를 읽게 한 줄 바꾸면 됨 |
| 중간 | 전투 DLL이 없거나 ABI가 안 맞으면 편의 기능 전체가 조용히 꺼짐, start() 반환값 무시, 로더 로그 없음 | module\_loader.cpp:60, :66 | 2단계에서 해결 |
| 중간 | 편집기와 Convenience의 지형 표시 레코드가 두 곳에 따로 정의, 버전 없음 | scenario\_editor\_dll.cpp:580, native\_terrain\_edit.inl:224 | 시제품 패치로 해결 |
| 중간 | DLL 이름으로 함수 찾는 방식 셋(한 번 실패하면 영원히 null, 2초 재시도) | native\_awards.inl:480, native\_ccz\_title.inl:23, scenario\_editor\_link.h:17 | 편집기 부분은 시제품 패치로 해결 |
| 낮음 | 내보내기 함수 안의 std::vector 할당 예외가 DLL 경계를 넘을 수 있음 | native\_terrain\_edit.inl external\_marks | 계약 경로는 시제품 패치에서 막음 |
| 낮음 | install\_call 실패 시 릴레이 칸 미반환 | native\_layout\_core.inl:307 | 7단계 칸 재사용과 함께 |
| 낮음 | owner 이름 31자 잘림 상태로 ALL\_OR\_NONE 묶음 판정 | native\_layout\_core.inl add\_hook | 훅 owner도 창구처럼 길면 거절로 |

리뷰 범위는 로더, Layout 훅 관리자, 편집기 연결, 공용 서비스예요. 10만 줄 전체를 본 것은 아니에요.

## 12. 시제품 패치가 들어가는 자리

- 파일: service-host-editor-links.patch (29개 파일, +667 −94, ef42172 기준). 예전 service-broker-editor-links.patch를 대신하니, 둘 중 이것만 적용해요.
- 1단계 부분: 창구를 새 SAN14\_Host.dll에 넣었어요(host\_api.h, host\_main.cpp, native\_host\_services.inl, host\_services.h, host\_fixture.cpp). Layout 파일은 하나도 바뀌지 않아요. 로더는 Layout이 준비되면 바로 Host를 올리고, 그다음 편집기와 AI 모듈을 올려요. Host가 없거나 실패하면 편집기 연결만 빠지고 나머지는 그대로예요. Host의 로그는 Layout의 log로 host\_service 같은 이름으로 남아요. 빌드와 설치 목록 10곳에도 Host를 넣었어요.
- 3단계 부분: service\_contracts.h 계약 4개, Convenience 쪽(지형 엔진 제공, 시작 화면·조언·명품 게시판 소비), 편집기 쪽(세 가지 등록, 지형 표시 소비), build\_native\_panels.py 문자열 검사 수정.
- 아직 안 한 것: 고정 DLL 목록을 매니페스트에서 생성하게 바꾸기(이번에는 build\_split.ps1, install\_local.py, SplitManage.ps1 두 벌, InstallerGui.cs, 내보내기 검사 2곳, build\_share.py, check\_manifest.py에 손으로 넣음), 로더 특례 제거(2단계), source\_audit.json·public\_source\_manifest.json 재생성, MSVC 빌드, 실게임.
- 적용: 저장소 루트에서 git apply service-host-editor-links.patch 후 tools\\check\_feature.ps1 -Changed. 규칙 패치, 테스트 패치와 어떤 순서로 함께 적용해도 깨끗하게 들어가요.

### 12.1 장수·도시 읽기 창 (game-view-api-prep.patch)

- 파일: game-view-api-prep.patch (16개 파일, +1,662 −10, ef42172 기준). 규칙·테스트·Host 패치와 어떤 순서로도 함께 적용돼요.
- 새 파일: tools/gen\_game\_view.py(생성기), development/game\_view.json(허용 목록), development/grand\_library/의 lock.json과 structs\_extract.json(도서관 한 커밋의 사본), src/game\_view.h(생성물), tests/game\_view\_fixture.cpp(동치 검사), tools/build\_game\_view\_fixture.ps1, docs/GAME\_VIEW.md. 새 검사 경로는 game-view예요.
- 열어 둔 읽기 함수: 무장 13개(게임ID, 성, 성별, 생년, 졸년, 소속 거점, 위치, 신분, 관직, 충성, 기본 능력 5칸, 부상 등급, 옛 군주), 도시 8개(태수, 금, 군량, 병사, 부상병, 사기, 거점번호, 규모), 조회 2개(무장 id, 도시 id).
- 시범으로 옮긴 곳: 무장 찾기 1곳(native\_officer\_filter.inl)과 부상 등급·게임ID 읽기 5곳(native\_personnel.inl). 값과 타입이 원래 읽기와 같다는 것은 동치 검사가 확인해요.
- 적용: git apply game-view-api-prep.patch 후 tools\\check\_feature.ps1 -Changed. game-view 경로가 생성기 검사, 헤더 비교, 동치 검사를 돌려요.

## 13. 정한 것 (2026-12-12)

1. 규칙 개정: 고정 DLL 7개 + 기능 패키지 + 설치기로 바꿔요(9절, rules-and-package-boundary.patch).
2. 패키지 경계: 6절 표로 확정했어요.
3. 옛 내보내기: 한 배포 동안 유지해요. 설치기가 모든 DLL을 함께 깔아서 옛 짝과 새 짝이 섞일 일이 거의 없어요.
4. 개발판 핫 리로드: 마지막 7단계로 가고, Host가 맡아요. 배포판에는 넣지 않아요.
5. 통합패치 작성자에게 요청: 미뤄요. 다른 모드 받기는 부록 A\~C로 옮겼어요.
6. 새 공용 부분의 자리: Layout이 아닌 별도 DLL(SAN14\_Host.dll)이에요.
7. 택1 묶음의 기본값: 지금 양보 규칙(먼저 깔린 쪽)을 유지해요.
8. 다른 모더 패키지 받는 곳: 미뤄요. 할 때는 저장소 mods/ 폴더에 매니페스트만 받아요.
9. 리팩토링 전후 동작 증명: 옮기기 커밋은 8절 다섯 층을 모두 통과해야 들어가요(사용자 요청, package-equivalence-tests.patch).

## 14. 확인한 범위

- 저장소는 읽기만 했고 바꾸거나 올리지 않았어요. 패치 세 개는 따로 만든 복사본에서 확인했어요.
- Host 창구와 host\_fixture는 리눅스에서 윈도 함수를 흉내 낸 틀로 컴파일했고, 32건(옮겨 온 23건과 로그·초기화 9건)이 통과했어요. 실제 module\_loader.cpp도 같은 틀로 컴파일해서 올리는 순서 7가지를 확인했어요. module.json은 features.json에서 다시 만들었고, 매니페스트와 의존성 검사 결과는 원래 저장소와 같아요(원래 있던 오류 1건뿐).
- 규칙 패치와 테스트 패치는 깨끗한 클론에 함께 적용되고, 새 도구 두 개와 기존 지문 도구의 자체 검사가 모두 통과했어요.
- MSVC 빌드, 나머지 fixture, check\_feature, 실게임, 실제 추적 기록으로 5층 비교는 돌리지 않았어요. 검사 시간의 20\~40초는 추정이에요.
- 통합패치(부록 C): 공개 소스 R43.57 zip(1,471개 파일) 중 mod\_api.h, common.h, range.cpp, r39\_record.h, r43\_conflict.h, feature\_table.h, pkg\_rows.json, 05\_소스장부.tsv, 우리자리.tsv, AI모드자리.tsv, 다른모드자리.tsv, 인수인계 문서를 읽었어요. ModCore와 바이너리 DLL은 열어 보지 않았고, 빌드와 실게임 확인도 하지 않았어요.

* 읽기 창(12.1절): 생성기 자체 검사 17건, 헤더 재생성 비교, 동치 검사 11,272건(무작위 객체 200번과 조회 id 전 범위)이 리눅스 g++에서 경고를 오류로 두고, 주소·정의되지 않은 동작 검사기까지 켜서 통과했어요. 오프셋과 폭을 일부러 틀린 헤더는 398건 실패로 잡혔어요. 네 패치를 함께 적용한 상태의 매니페스트, 의존성, 설치 목록 검사 결과는 원래 저장소와 같아요.
* 그 과정에서 테스트 패치가 새 도구 두 개(package\_equivalence.py, trace\_equivalence.py)의 소유 등록을 빠뜨린 것을 찾아 같은 파일 이름으로 고쳐 두었어요.

## 15. API 준비 구조 (도서관 연계)

지금 API를 공개하지는 않아요. 두 번째 사용처가 생기면 등록만 하면 되도록 안쪽을 미리 정리하는 것이 목표예요.

- 기준 빌드가 같아요. 우리 GA\_ 이름과 San14 Grand Library 둘 다 1a4a447d 기준이에요. 우리 주소 6,988개 중 895개가 도서관 함수 목록과 그대로 같고, 그중 400개는 도서관이 직접 정리한 함수예요.
- 층은 셋이에요.
  1. 게임 데이터 읽기(game\_view): 도서관 structs.json의 확정 필드만 생성해요. 읽기만 하므로 스레드 제한이 없어요. 이번 시제품이 이 층이에요.
  2. 원작 함수 호출(다음 단계): 함수마다 감싸는 함수를 한 파일에 모으고 도서관 이름, 확신도, 게임 스레드 검사를 붙여요. 도서관 calling.md 규칙(같은 호출 모양, 사전 호출, 타이밍)을 사람이 확인한 함수만 넣고, 쓰기는 천천히 열어요.
  3. 기능 서비스: 기능 안에서도 자기 기능을 서비스 함수로 불러요. 두 번째 사용처가 생기면 Host에 등록만 해요. 계약 규칙은 3.3절(크기 칸 먼저, 버전, 뒤에만 덧붙임)을 따라요.
- 도서관을 쓰는 규칙
  - 도서관 한 커밋에서 뽑은 사본과 sha256 lock만 읽어요. 검사에 도서관 체크아웃이나 게임이 필요 없어요.
  - 도서관 스크립트(bootstrap, prepare)는 실행하지 않아요. 갱신할 때도 파일만 읽어요.
  - '추정', '미해결', 섞인 확신도는 생성하지 않아요. 충돌 메모가 있는 칸은 이유(conflict\_ack)를 적어야 생성되고, 우리가 이미 쓰는 오프셋은 expect\_off로 고정해요.
  - 도서관 docs는 CC BY 4.0이라 사본 머리에 출처, 커밋, 수정 여부를 적어요.
- 옮기는 순서: 기능별로 한 커밋에 한 종류만 바꾸고 동치 검사와 그 기능의 원래 검사를 같이 돌려요. 무장 찾기 table(0x158,id,6000) 같은 읽기가 약 140곳 남아 있어요.
- 공개할 때: game\_view 함수를 그대로 계약 표(예: San14GameReadV1)에 담아 Host에 등록해요. 알 수 없는 빌드에서는 등록하지 않아요.

## 부록: 다른 모드 받기 (나중에 할 일)

아래 부록 A\~C는 다른 모더의 모드를 우리 설치기로 받는 일을 위해 남겨 둔 내용이에요. 지금 단계 계획(7절)에는 들어가지 않고, 우리 규칙이 자리 잡은 뒤 다시 꺼내요. 쓴 뒤로 바뀐 점은 하나예요. 창구는 Layout이 아니라 기능 호스트(SAN14\_Host.dll)가 열어요.

## 부록 A. 다른 모더 등록 안내 (나중에)

다른 모더는 패키지 하나와 매니페스트 하나를 아래 규칙대로 내면 우리 설치기 목록에 들어와요. 이 절은 그 모더(또는 그 모더가 맡기는 AI)가 읽는 안내서 초안이에요. 확정되면 저장소 docs/MODDER\_PACKAGE.md로 옮길 생각이에요. 지금 저장소의 docs/MODDER\_COMPAT.md는 따로 설치해서 함께 쓰는 법과 fork해서 고치는 법만 다뤄요.

### A.1 등록 방식 세 가지

| 방식 | 그쪽이 낼 것 | 그쪽 코드 수정 | 게임 안에서 훅을 거는 쪽 | 맞는 경우 |
| --- | --- | --- | --- | --- |
| A 원본 그대로 | 파일 목록, 해시, 설치 조건, 고치는 자리 목록 | 없음 | 그 모드 자신의 로더 | 소스가 없거나 스스로 시작하는 DLL |
| B ModCore 호환 모듈 | A + 모듈 등록 ini | 없음 | 우리 기능 호스트의 ModCore 호환 창구 | SAN14\_ModInitV1을 내보내는 모듈 |
| C 기능 패키지 | A + SAN14F\_\<id>.dll (San14FeatureDesc) | 새로 만들 때만 | 우리 Layout과 기능 호스트 (서비스, 확장점까지) | 새 모드, 우리 백엔드를 빌리는 모드 |

A로 들어와도 설치, 해제, 업데이트, 설치 전 충돌 검사는 우리 설치기가 해요. B와 C는 게임 안의 훅 소유, 체인, 되돌리기까지 우리 기능과 같은 표에서 관리돼요.

### A.2 패키지 모양

```text
mods/<id>/
  package.json      매니페스트 (A.3)
  files/...         게임 폴더 기준 상대 경로 그대로
  README.md         사용자용 설명: 무엇이 바뀌고, 끄면 어떻게 되는지
  LICENSE 또는 사용허락.txt
  checks/           (선택) 오프라인 검사 자료
```

id는 소문자, 숫자, 하이픈이고 작성자 접두어를 붙여요(예: ip-range, ip-traits9). 우리 기능은 ai- 접두어를 써요.

### A.3 매니페스트 필드

지금 module.json schema 1을 넓힌 schema 2 초안이에요. 굵은 것이 필수예요.

| 필드 | 뜻 | 예 |
| --- | --- | --- |
| **schema, id, title, version, author** | 기본 정보 | 2, ip-range, 안행·누선 사거리, R43.57 |
| **license** | 재배포 허락 근거 파일 | LICENSE |
| **kind** | original, modcore, feature (A.1의 A, B, C) | modcore |
| **game** | 지원 게임 판: stamp, image\_size | 6ad06f53, 0x2a02000 |
| **files** | path, sha256, (선택) when | SAN14\_Range.dll |
| entry | B: dll, export, core\_abi / C: San14FeatureDesc | SAN14\_ModInitV1, 0x00010000 |
| **hooks** | rva 또는 GA 키, len, kind(jump, call, bytes, vtable), expect, patch, group | 0x2c9109, 7, jump |
| ini | 그 모드가 읽고 쓰는 설정 파일과 키 | SAN14Mods/modules/Range.ini \[Range\] |
| ui | 화면 진입점 소유 이름 | range\_settings |
| provides, uses | 서비스·확장점 이름@버전 | uses: title.menu@1 |
| depends, conflicts, same\_as | 필요 패키지, 함께 못 쓰는 패키지, 같은 기능(택1 묶음) | same\_as: ai-traits9 |
| data | 바꾸는 자료 파일(rdb, s14, bin)과 원본 해시 | 0002/ScreenLayout.rdb |
| save | 세이브 옆 파일 이름 |  |
| installer | 설치기 표시: 탭, 이름, 설명, 기본값 |  |

hooks는 손으로 쓰지 않아도 돼요. 진단판 기록이나 그쪽 자리표(예: 통합패치 교훈\_점검/자료/우리자리.tsv)에서 우리 도구가 뽑아 줄 수 있어요.

### A.4 반드시 지킬 것

1. 게임 코드를 바꾸기 전에 원래 바이트를 확인하고, 다르면 그 기능만 끈다.
2. 한 기능의 자리는 전부 걸리거나 전부 안 걸린다(전부 아니면 전무).
3. 원작 함수는 게임 스레드에서만 부른다. 외부 프로세스에서 게임 메모리를 쓰지 않는다.
4. B와 C는 훅을 창구로만 건다. VirtualProtect로 게임 코드를 직접 쓰지 않는다.
5. 우리 파일을 건드리지 않는다: dinput8.dll, SAN14\_AI\_PreviousInput.dll, 우리 SAN14\_\*.dll 이름, AI\_TacticsMod\\기능설정.ini, 우리 로그 이름, ScreenLayout.rdb bank 24\~31.
6. 자기 설치기로 공유 자료 파일(ScreenLayout.rdb 등)을 통째로 덮어쓰지 않는다. 자료 파일은 data 필드에 적고 우리 설치기가 바꾸고 되돌린다.
7. 지원 게임 판을 game 필드에 적고, 다른 판이면 시작하지 않는다.
8. 스위치를 끄거나 패키지를 빼면 원작 또는 그 전에 깔린 모드의 동작으로 돌아간다.

### A.5 쓸 수 있는 창구

| 창구 | 방식 | 내용 |
| --- | --- | --- |
| S14\_CoreAPI V1 (ABI 0x00010000) | B | Readable, InstallHooks, MakeRelay, FreeRelay, Log, resolved.image와 image\_size. 통합패치 mod\_api.h와 같은 모양 |
| San14LayoutApiV1 | C (B도 GetProcAddress로 가능) | hook\_vtable, hook\_call, hook\_jump, hook\_span, hook\_bytes, unhook, hook\_state, 화면 생성 알림과 UI 부품, overlay와 wndproc 구독, slot\_owner, log |
| 서비스 창구 | C | svc\_get, ext\_list: terrain.marks@2, editor.session@1, 확장점 title.menu@1, item.extra\_trait@1 (4절). 새 계약은 요청을 받아 추가 |

V1 표는 뒤에 덧붙이기만 하고, 쓰는 쪽은 size로 칸이 있는지 확인해요. 쓰면 안 되는 것은 우리 내부 내보내기(SAN14Editor\* 등)와 vtable 교체 허용 목록(LAYOUT\_NEED\_WHITELIST) 칸이에요. 그 칸은 3.5절의 고정 썽크 표로만 써요.

### A.6 충돌 규칙

| 겹치는 것 | 판정 | 설치기 동작 |
| --- | --- | --- |
| 같은 자리, 다른 결과 | 충돌 | 둘 중 하나만 켜게 막음 |
| 같은 자리, 같은 원래 바이트, 같은 결과 바이트 | 공유 (새 규칙) | 둘 다 켬. 먼저 쓴 쪽이 걸고, 마지막으로 빠지는 쪽이 되돌림 |
| 같은 16바이트 블록의 다른 자리 | 경고 | 둘 다 창구 경유면 허용(블록 단위 원자 쓰기), 하나라도 직접 쓰면 충돌 |
| 같은 vtable 칸, 같은 함수 입구 | 체인 허용 자리(CHAIN\_OK)면 체인 | 아니면 충돌 |
| same\_as로 묶인 패키지 | 택1 | 설치기에서 한 묶음으로 보여 주고 하나만 고르게 함 |
| 같은 ini 키, UI 자리, 서비스 이름, 파일 경로 | 충돌 | 설치 막음 |
| 로더 이름 dinput8.dll | A.4의 5번 | 우리 설치기가 그쪽 로더를 앞 차례로 옮김 |

판정은 설치 전에 tools/mod\_compat.py가 매니페스트끼리 비교해서 해요. 게임 안의 양보 규칙(지금 native\_layout\_core.inl의 peer\_rules 27줄)은 같은 매니페스트에서 생성해요. 게임 안에서 원래 바이트가 다르면 그 묶음만 끄는 것은 지금과 같아요.

### A.7 버전

- 패키지 version이 바뀌면 해시와 hooks를 다시 검사해요. 검사 결과는 (id, version, 해시) 단위로 기억해요.
- 게임 판(stamp)이 바뀌면 game 필드가 맞는 패키지만 켜져요. 새 판 주소 조사는 각 작성자 몫이에요.
- 창구 버전은 S14 ABI 0x00010000, Layout V1(size 확인), 서비스 계약 이름@버전으로 따로 매겨요. 깨는 변경은 새 이름이나 새 버전으로만 해요.

### A.8 거절되는 경우

- 필수 필드가 빠졌거나, 해시가 맞지 않거나, 재배포 허락 근거가 없음
- A.6에서 충돌인데 same\_as나 conflicts로 선언하지 않음
- 우리 파일 이름, 설정 파일, 로그 이름, bank 24\~31을 씀
- B나 C인데 VirtualProtect, WriteProcessMemory를 가져옴(설치 전 경고, 게임 안에서는 Layout이 자리 주인을 확인)
- 설치할 때 그 패키지의 실행 파일이나 스크립트를 돌려야 함(우리 설치기는 남의 실행 파일을 돌리지 않음)
- 원작 게임 파일이나 다른 사람 자산을 허락 없이 담음

### A.9 제출 전 검사

```text
python -X utf8 tools/mod_compat.py --manifest mods/<id>/package.json
python -X utf8 tools/package_check.py mods/<id>            (새 도구)
python -X utf8 tools/installer_preflight.py --with mods/<id>   (--with는 새 옵션)
tools/modhost_smoke.ps1 -Package mods/<id>                  (새 도구)
```

mod\_compat과 installer\_preflight는 지금 있는 도구예요. package\_check는 해시, 필수 필드, 파일 이름, 가져오는 함수를 봐요. modhost\_smoke는 B와 C 모듈을 모의 창구에 올려 걸려고 하는 자리 목록만 받고, 매니페스트 hooks와 같은지 봐요. 게임은 켜지 않아요. 마지막으로 진단판으로 게임을 켜서 layout\_refused, layout\_yielded 기록이 없는지 봐요.

제출은 저장소에 mods/\<id>/를 PR로 내거나, 매니페스트와 배포 링크를 이슈로 알려 주는 방식으로 받아요.

## 부록 B. 다른 모드 기능을 패키지로 가져오기 (나중에)

다른 모드를 통째로 받거나 통째로 막는 대신, 기능 하나하나를 패키지로 쪼개서 설치기 목록에 올리는 방식이에요. 사용자는 두 모드에서 원하는 기능만 골라 켜고, 겹치는 자리는 설치기가 미리 알려 줘요.

### B.1 누구에게 무엇이 좋은가

| 대상 | 지금 | 바꾼 뒤 |
| --- | --- | --- |
| 우리 | 양보 규칙 27줄과 AI모드자리.tsv 685줄을 손으로 맞춤. 상대 업데이트마다 다시 확인 | 상대 매니페스트에서 양보 규칙과 충돌표를 생성. 상대가 판을 올리면 해시와 자리만 다시 비교 |
| 상대 모더 | 우리 DLL을 바이너리로 고쳐(.aifix 구역) 충돌을 피한 적이 있음. 우리 자리표를 따로 관리 | 자기 코드를 거의 안 고치고 우리 설치기에 기능별로 올라옴. 충돌은 설치 전에 판정 |
| 사용자 | 두 설치기 중 하나를 고르거나, 겹치는 기능을 직접 끔. 6가지 모드 이상 섞으면 무엇이 무엇을 막는지 모름 | 한 목록에서 기능을 고르고, 같은 기능은 택1 묶음으로 보임. 끄면 원작 동작으로 돌아감 |

### B.2 가져오는 순서

1. 상대 배포본의 파일 목록과 해시를 읽어요. 통합패치는 pkg\_rows.json에 \[설치 경로, 파일, sha256, 조건\]이 이미 있어서 그대로 files 필드가 돼요.
2. 고치는 자리 목록을 모아요. 통합패치는 우리자리.tsv(208자리, ModCore 기록)가 있고, 없으면 우리 진단판으로 게임을 켜서 바이트 변화를 기록해요.
3. 기능 단위로 묶어요. 설치기 번호, 모듈 ini, DLL 하나가 보통 한 패키지예요.
4. 각 묶음을 A.1의 A, B, C 중 하나로 정해요(B.3 표).
5. tools/mod\_compat.py로 우리 기능과 비교해 충돌, 공유, 택1을 정해요.
6. 작성자 표기와 재배포 허락을 확인하고 license 필드에 적어요.
7. 설치기 목록에 "다른 모드" 탭으로 올리고, 업데이트는 B.2의 1, 2번만 다시 돌려요.

1\~5번은 도구가 하고, 사람이 정할 것은 택1 묶음의 기본값과 6번이에요.

### B.3 무엇을 어떤 방식으로 가져오나

| 종류 | 방식 | 통합패치 예 |
| --- | --- | --- |
| 소스가 있고 SAN14\_ModInitV1만 쓰는 모듈 | B (코드 수정 없음) | Range, DragLearn, DragGive, WheelRegion, FastMenu, StatusColor, HiredFace 등 |
| 소스가 있지만 IntegratedConvenience에 기대는 모듈 | A, IC 패키지를 depends로 | ExecuteLock, ModSettings, ICGuard, AutoPersonnelRepair, Patch27 UI |
| 바이너리만 있는 DLL | A | IntegratedConvenience, Traits9, Traits9\_UI, SortiePresets, CityCaps, FPS120 |
| ModCore를 거치지 않는 DLL | A, 자기 로더 순서만 맞춤 | Population, NoExecute, RoninEscape, AISearch |
| 자료 파일 | 자료 패키지(data 필드) | ScreenLayout.rdb 수정분 등 |
| 우리 기능과 같은 기능 | same\_as 택1 또는 공유 | Traits9 ↔ 우리 traits9, Stats200New ↔ 우리 stats200 |

### B.4 통합패치와 우리 기능이 실제로 겹치는 곳

통합패치 ModCore 기록 208자리와 우리 v15.14 자리 685줄을 비교했어요. 정확히 같은 자리가 40곳, 같은 16바이트 블록이 6곳이에요.

| 통합패치 | 우리 기능 | 같은 자리 수 |
| --- | --- | --- |
| Stats200New | stats200 | 13 |
| Patch27 | battle\_deaths | 8 |
| ModSettings | battle\_rules | 5 |
| SceneSkip | advisor\_briefing | 4 |
| SortiePresets | tactic\_priority | 4 |
| PrisonerReturn | merit | 2 |
| SettingsHelpScenic | scenery\_skip | 2 |
| MeritTraits | merit | 1 |
| DomesticTalent | advisor\_briefing | 1 |

이 9쌍이 택1 후보예요. 나머지 통합패치 기능(Range, RegionOfficer, ItemPicture, DragLearn 등)은 우리와 겹치는 자리가 없어서 그대로 함께 켤 수 있어요. Traits9의 바이트 5자리는 우리 traits9와 원래 바이트와 결과 바이트까지 같아서, A.6의 공유 규칙으로 함께 켤 수 있는 첫 사례예요.

### B.5 선례

- 우리 쪽: tools/vendor\_season\_rules.py가 같은 작성자의 4계절 패치를 src/season/season\_engine.c로 들여왔고, SAN14\_ModPack.dll이 ModCore 모양 창구로 그것을 올려요. B 방식의 작은 판이 이미 있는 셈이에요.
- 통합패치 쪽: 제3자 기색 모드(SAN14\_Condition.dll, 58자리)가 CoreABI=65536 모듈 ini로 ModCore에 등록돼요. 다른 모더가 매니저에 등록하는 방식이 이미 그쪽 사용자에게 익숙하다는 뜻이에요.

## 부록 C. 예시: 통합패치를 최소 수정으로 가져오기 (나중에)

통합패치 R43.57(커밋 443cf8f, 2026-12-10)의 소스 zip을 읽고 정리했어요. 빌드나 실행은 하지 않았어요.

### C.1 통합패치 구조에서 중요한 점

- 로더(dinput8, dxgi, version) → SAN14Mods/Core/SAN14\_ModCore.dll(바이너리) → SAN14Mods/modules/<이름>.ini에 적힌 모듈을 차례로 올려요. ini에는 Id, File, Enabled, CoreABI=65536이 있어요.
- 모듈은 SAN14\_ModInitV1(const S14\_CoreAPI\*) 하나만 내보내요. 창구는 src/mod\_api.h 37줄이 전부예요: Readable, InstallHooks(id, hooks, n), MakeRelay(target, dest), FreeRelay, Log, resolved(image, image\_size, symbols, offsets).
- 소스 모듈은 이 중 image, image\_size, Readable, InstallHooks, MakeRelay, FreeRelay, Log만 써요. symbols와 offsets는 쓰지 않아요. 주소는 게임 판 6ad06f53 기준으로 박혀 있어요.
- 훅은 HookPlan이 모아요. 자리마다 원래 바이트(expected)와 E9(또는 E8) + 릴레이 주소 + NOP(replacement)를 만들고, 한 묶음을 InstallHooks로 한 번에 걸어요. 묶음은 전부 걸리거나 전부 안 걸려요.
- 이 모양은 우리 Layout의 hook\_span, hook\_call, hook\_bytes와 ALL\_OR\_NONE에 거의 그대로 대응돼요. 그래서 B 방식이 가능해요.

### C.2 설계에서 바뀌는 것

1. 기능 호스트(SAN14\_Host.dll)가 S14\_CoreAPI를 하나 만들어 제공해요(ModCore 호환 창구). 내부는 Layout 훅 관리자를 그대로 써요.
2. 로더가 우리 mods/ 목록에서 kind=modcore 패키지를 읽어, Host 다음에 DLL을 올리고 SAN14\_ModInitV1을 불러요. 통합패치 ModCore가 같이 깔려 있으면 그 패키지는 ModCore에 맡기고 우리는 올리지 않아요(한 모듈을 두 번 올리지 않기).
3. 충돌 판정에 A.6의 공유 규칙(같은 원래 바이트, 같은 결과 바이트)을 넣어요.
4. 양보 규칙(native\_layout\_core.inl의 표)과 AI모드자리.tsv는 매니페스트에서 생성해요.

### C.3 Range(33번)를 B로: 매니페스트

Range는 안행·누선과 투석의 사거리를 바꾸는 소스 모듈이에요. 14자리를 HookPlan 한 묶음(SAN14CE.Range)으로 걸고, Range.ini \[Range\]의 BowNaval, Catapult, Enabled를 읽어요. 우리 기능과 겹치는 자리가 없어서 첫 시범으로 좋아요.

```json
{
  "schema": 2,
  "id": "ip-range",
  "title": "안행·누선/투석 사거리 (통합패치 33번)",
  "version": "R43.57",
  "author": "wprkfdid12-ux",
  "license": "사용허락.txt",
  "kind": "modcore",
  "game": { "stamp": "6ad06f53", "image_size": "0x2a02000" },
  "files": [
    { "path": "SAN14Mods/modules/SAN14_Range.dll", "sha256": "<pkg_rows.json 값>" },
    { "path": "SAN14Mods/modules/Range.ini", "sha256": "<pkg_rows.json 값>", "keep_user_edits": true }
  ],
  "entry": { "dll": "SAN14Mods/modules/SAN14_Range.dll", "export": "SAN14_ModInitV1", "core_abi": "0x00010000", "owner": "SAN14CE.Range" },
  "hooks": [
    { "rva": "0x2c9109", "len": 7,  "kind": "jump", "expect": "8bc3488b5c2440" },
    { "rva": "0x01f8bc", "len": 15, "kind": "jump", "expect": "bf01000000b90200000085c00f45f9" },
    { "rva": "0x2b76e2", "len": 9,  "kind": "jump", "expect": "41b910bd0000448bc3" }
  ],
  "hooks_note": "14자리 전체는 range.cpp 113~127줄에서 도구가 뽑음. 위는 3자리만 보임",
  "ini": [ { "file": "SAN14Mods/modules/Range.ini", "section": "Range", "keys": ["BowNaval", "Catapult", "Enabled"] } ],
  "installer": { "tab": "다른 모드", "group": "통합패치", "label": "안행·누선/투석 사거리", "default": false }
}
```

### C.4 Range를 B로: 기능 호스트 쪽 어댑터 스케치

Range 코드는 한 줄도 바꾸지 않아요. 아래는 기능 호스트 안에 새로 넣을 부분이에요(파일 이름 예: native\_modcore\_host.inl).

```cpp
// 통합패치 mod_api.h와 같은 모양(값만 같으면 됨, 헤더는 우리가 따로 둠)
struct S14Resolved { U32 size, abi, layout_abi, symbol_count, offset_count, image_size;
                     U8* image; const UPTR* symbols; const U32* offsets;
                     I32 (*ReadLimits)(void*); const char* profile; };
struct S14Hook { U8* target; U32 length; U8 expected[16], replacement[16]; };
struct S14CoreApi { U32 size, abi; const S14Resolved* resolved;
                    I32 (*Readable)(const void*, UPTR);
                    I32 (*InstallHooks)(const char*, const S14Hook*, U32);
                    U8* (*MakeRelay)(const void*, const void*);
                    void (*FreeRelay)(void*);
                    void (*Log)(const char*); };

// 1) MakeRelay: 게임 근처(±2GB)에 "jmp [rip+0]; dq dest" 14바이트 릴레이를 만들고
//    relay→dest 를 기억. 이미 쓰는 근거리 트램펄린 할당기를 재사용.
static U8* mc_make_relay(const void* near_target, const void* dest) {
    U8* r = tramp_alloc_near(near_target, 14);
    if (!r) return nullptr;
    r[0]=0xFF; r[1]=0x25; *(U32*)(r+2)=0; *(const void**)(r+6)=dest;
    relay_map_put(r, dest);
    return r;
}

// 2) InstallHooks: 자리마다 replacement를 읽어 우리 훅으로 옮김
static I32 mc_install(const char* id, const S14Hook* h, U32 n) {
    U32 owner = owner_for_package(id);            // 매니페스트 entry.owner와 맞춰 봄
    if (!owner || !manifest_allows(owner, h, n)) return 0; // 매니페스트에 없는 자리면 거절
    for (U32 i = 0; i < n; i++) {
        const S14Hook& k = h[i];
        U8 op = k.replacement[0];
        const void* relay = (op==0xE9||op==0xE8) ? k.target + 5 + *(I32*)(k.replacement+1) : nullptr;
        const void* dest  = relay ? relay_map_get(relay) : nullptr;
        int rc;
        if (op==0xE9 && dest)      rc = hook_span(owner, k.target, k.length, k.expected, dest, ALL_OR_NONE);
        else if (op==0xE8 && dest) rc = hook_call(owner, k.target, k.expected, dest, ALL_OR_NONE);
        else                       rc = hook_bytes(owner, k.target, k.length, k.expected, k.replacement, ALL_OR_NONE);
        if (rc != LAYOUT_OK) { unhook_owner(owner); return 0; } // 묶음 전체 되돌림
    }
    return hook_owner_state(owner) == LAYOUT_HOOK_ACTIVE ? 1 : 0;
}

// 3) 나머지는 그대로 연결
static const S14Resolved g_res = { sizeof(S14Resolved), 0x00010000u, 1, 0, 0,
                                   0x2a02000, game_image(), nullptr, nullptr, nullptr, "AI-HOST" };
static const S14CoreApi g_core = { sizeof(S14CoreApi), 0x00010000u, &g_res,
                                   layout_readable, mc_install, mc_make_relay,
                                   mc_free_relay, mc_log_to_package_log };
```

요점은 세 가지예요.

- 통합패치 쪽은 HookPlan이 만든 E9와 릴레이 주소를 그대로 넘기고, 우리는 그 릴레이가 우리 MakeRelay가 만든 것인지 확인해서 진짜 목적지를 알아내요. 그래서 우리 훅 표에 "이 자리 주인은 ip-range, 목적지는 SAN14\_Range.dll"이 정확히 남아요.
- 매니페스트에 없는 자리를 걸려고 하면 거절해요. 사용자가 설치 전에 본 자리 목록과 실제로 걸리는 자리가 같아요.
- 게임 판이 다르면 image\_size가 맞지 않아 그쪽 check\_api가 스스로 멈춰요. 지금과 같은 동작이에요.

### C.5 Traits9를 A로: 매니페스트

Traits9는 바이너리(SAN14\_Traits9.dll)이고 IntegratedConvenience가 시작할 때 올려요. 그래서 A로 받아요. 바이트 5자리는 우리 traits9와 완전히 같아서 공유로 판정되고, 화면 쪽(SAN14\_Traits9\_UI.dll)의 vtable 146칸은 우리 traits9\_screens와 같은 칸이라 택1이에요.

```json
{
  "schema": 2,
  "id": "ip-traits9",
  "title": "개성 9칸 (통합패치)",
  "version": "R43.57",
  "author": "wprkfdid12-ux",
  "kind": "original",
  "game": { "stamp": "6ad06f53", "image_size": "0x2a02000" },
  "files": [
    { "path": "SAN14Mods/SAN14_Traits9.dll", "sha256": "<pkg_rows.json 값>" },
    { "path": "SAN14Mods/SAN14_Traits9_UI.dll", "sha256": "<pkg_rows.json 값>" }
  ],
  "depends": ["ip-integrated-convenience"],
  "hooks": [
    { "rva": "0x4a90b3", "len": 8, "kind": "bytes", "from": "05", "to": "09", "ga": "GA_4A90B3" },
    { "rva": "0x4a96d3", "len": 8, "kind": "bytes", "from": "05", "to": "09", "ga": "GA_4A96D3" },
    { "rva": "0x226fbf", "len": 4, "kind": "bytes", "from": "05", "to": "09", "ga": "GA_226FBF" },
    { "rva": "0x2320aa", "len": 3, "kind": "bytes", "from": "05", "to": "09", "ga": "GA_2320AA" },
    { "rva": "0x234737", "len": 4, "kind": "bytes", "from": "05", "to": "09", "ga": "GA_234737" },
    { "vtable_slots": "r43_t9slots.h 146칸", "kind": "vtable", "group": "traits9_ui" },
    { "rva": "0x494431", "kind": "jump", "group": "traits9_ui" }
  ],
  "same_as": [ { "package": "ai-traits9", "sites": "bytes", "rule": "shared" },
               { "package": "ai-traits9-screens", "group": "traits9_ui", "rule": "pick_one" } ],
  "installer": { "tab": "다른 모드", "group": "통합패치", "label": "개성 9칸", "default": false }
}
```

설치기는 "개성 9칸" 한 줄에 "통합패치 화면 / AI 모드 화면" 중 하나를 고르게 해요. 어느 쪽을 골라도 바이트 5자리는 한 번만 걸리고, 마지막 사용자가 빠질 때 되돌려요. 지금처럼 Traits9Check.ini를 보고 우리 쪽이 통째로 양보하던 규칙(native\_layout\_core.inl)은 이 매니페스트에서 생성돼요.

### C.6 통합패치 작성자가 바꿀 것

| 항목 | 필요 여부 | 내용 |
| --- | --- | --- |
| B로 받는 소스 모듈 코드 | 없음 | Range 등은 그대로 |
| 바이너리 DLL | 없음 | A로 받음 |
| 재배포 허락 | 필요 | 소스 zip에서 라이선스나 허락 문구를 찾지 못함. 한 줄이면 충분 |
| 기능 번호별 매니페스트 | 선택 | 우리 도구가 pkg\_rows.json과 우리자리.tsv에서 생성 가능. 작성자가 직접 내면 더 정확 |
| AI모드자리.tsv 손 관리 | 그만둬도 됨 | 우리 매니페스트를 읽으면 같은 정보가 나옴 |
| 우리 DLL 바이너리 수정(.aifix) | 그만둬야 함 | 충돌은 공유·택1 규칙으로 해결 |
| 스스로 시작하는 바이너리(Population 등) | 선택 | ModInitV1로 바꾸면 B로 옮길 수 있음 |

### C.7 우리가 바꿀 것

- 기능 호스트: S14\_CoreAPI 호스트(C.4), 공유 규칙, 매니페스트에 없는 자리 거절
- 로더: mods/ 목록을 읽고 kind=modcore DLL을 올림, ModCore가 있으면 비켜 줌
- 도구: pkg\_rows.json과 우리자리.tsv에서 매니페스트를 뽑는 import\_ip.py, mod\_compat.py에 공유·택1 판정, 양보 규칙 생성
- 설치기: "다른 모드" 탭과 택1 묶음 화면

### C.8 위험과 모르는 것

- ModCore가 바이너리라서 InstallHooks의 세부 동작(실패 코드, 같은 id로 두 번 부를 때)은 소스 모듈이 부르는 쪽만 보고 추정했어요. 시범 전에 ModCore와 우리 호스트로 같은 모듈을 올려 기록을 비교해야 해요.
- IntegratedConvenience는 2,346개 함수 본문을 시작할 때 검사해요. 우리 훅이 그 안에 걸리면 IC가 멈출 수 있어서, IC를 A로 받는 경우 지금처럼 ic\_gate로 기다리는 순서를 지켜야 해요.
- 모듈이 실패했을 때 r43\_conflict.h가 점프 목적지로 주인을 찾는데, 우리 호스트에서는 목적지가 우리 릴레이라서 "FOREIGN"으로 잘못 표시될 수 있어요. 기록만 틀리고 동작은 같아요.
- 그쪽 주소는 6ad06f53 판에 박혀 있어요. 새 판이 나오면 그쪽이 고칠 때까지 그 패키지들은 꺼져요.
- 재배포 허락을 받기 전에는 B 시범을 사용자 배포본에 넣지 않아요. 개발 PC에서 그쪽 배포본을 깔아 놓고 시험하는 것까지만 해요.
