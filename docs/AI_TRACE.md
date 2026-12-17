# 원작 AI 출진·야전 행동 추적 (v12.15, 2026-10-20)

목적: 원작 컴퓨터 군단이 **어떤 목적으로 출진했는지**와, 야전에서 **누가 언제 행동·목표·중계를 바꾸는지**를 같은 시간축에 기록해 출진 목적과 야전 행동의 불일치 패턴을 찾는다. 사용자 요청으로 모드 편의 DLL에 통합했다(나중에 모드가 바꾼 함수도 같은 방식으로 조사).

## 켜기·끄기 (`AI_TacticsMod\기능설정.ini`, 게임 재시작 필요)

```ini
[diagnostics]
ai_trace=1            ; 0 = 끔(기본). 1 = 기록
ai_trace_original=1   ; 1 = 모드 훅을 하나도 연결하지 않고 원작 AI만 기록 (ai_trace=1일 때만)
                      ; 진단판 local341: 2 = 1에서 입구 훅 4,272개만 뺌, 3 = local338 기록(판단 기록·블랙보드·트리 훅·입구 훅 없음)
                      ; 2·3은 진단 전용: 설치기 카탈로그는 켬/끔(0/1)만 알아서, 2·3인 채 설치하면 보호 적용이 1로 바꾸고 install_local.py가 롤백한다(2026-11-26 local340). 설치 전 1로 되돌린다.
```

- `ai_trace=1, ai_trace_original=0`: 모드 기능은 평소대로 동작하고, 모드가 이미 연결한 노드는 그 위에 한 겹 더 감싸 기록한다(기록의 `meta ... chained_mod_hook`).
- `ai_trace_original=1`: 전투 DLL도 준비·연결하지 않는다. `[groups] combat=0` 권장.
- **주의:** 원본 모드에서는 논공·명품창고 저장 보조 파일도 연결하지 않는다. 이 상태에서 기존 세이브에 덮어 저장하지 말고 별도 슬롯을 쓴다.

## 기록 방식

- 대상: 현재 EXE의 RTTI에서 찾은 행동 트리 노드 284개 전부(`src/ai_trace_nodes.h`, `tools/gen_ai_trace_nodes.py`). Execute는 vtable 16번(기존 훅 9개로 확인).
- 각 노드의 vtable 슬롯 포인터만 바꾼다. 원작 코드 바이트 변경·새 스레드·원격 호출 없음. 원래 함수에 같은 인자를 넘기고 결과를 그대로 돌려준다. 원작 호출 중에는 잠금을 잡지 않는다.
- 군사 관련 126개 노드: 호출 전후로 부대 500(world+7E838, +10..+6F)·군세 500(world+7F8D8, +10..+8F)을 비교해 바뀐 필드를 그 노드(`node`)에, 두 노드 사이에 바뀐 것은 `between`(행동 트리 밖: 일일 처리·전투·플레이어 명령)으로 기록한다. 나머지 노드는 호출 수만 센다.
- 핵심 노드 57개(출진·목적·목표·중계·퇴각·실행·경계)는 매 호출을 기록하고, `CCommandFootholdAttackDepatureNode`는 node+60의 최종 목표 도시/관문 ID도 남긴다.
- 다른 AI 스레드와 겹친 기록은 `conc=1`로 표시한다(분석 기본값은 제외).
- 파일: `AI_TacticsMod\data\ai_trace\trace_original_YYYYMMDD_HHMMSS.csv` 또는 `trace_mod_...`. 용량 제한 없음(2026-11-10). 로그가 있는 드라이브 여유가 5GiB 미만이면 `disk_low_stop` 한 줄을 남기고 멈춘다.

열: `seq,day,thread,cause,node,next,result,conc,kind,id,commander,force,hex,troops,field,old,new`. 부대 필드: commander(+12), flags(+26), relay1~5(+2C~+34), action(+37), target_kind(+38), target_id(+3A), target_hex(+42), facility(+46), troops(+58). 이동력(+14)·병력(+16)·사기(+1A)·위치(+2A)는 변화 기준에서 빼고 맥락으로만 기록한다. 이름 없는 바이트는 `u8@0xNN`. 군세는 mode(+14)·goal(+16)·`u16@`.

## 분석

```
python -X utf8 AI_TacticsMod\tools\analyze_ai_trace.py <trace.csv> --out AI_TacticsMod\data\ai_trace\report_<이름>
```

`report.md`: 출진시킨 노드, 출진 목표가 처음 바뀐 곳(목적 불일치)과 경과 일수, 필드별로 쓴 곳, 변경이 많은 부대 예시. `summary.json`: 같은 내용 전체. 행동·목표 코드 해석(4 성 공격, 7 부대 공격, 11/12 퇴각 등)은 기존 조사 기준이며 일부는 미확정이다.

## 검증 상태

`tools/check_feature.ps1 -Feature ai-trace`: 노드 표 재생성(알려진 9개 슬롯 대조), 실제 `native_ai_trace.inl`을 가짜 이미지에 올린 모의 검사 605개(인자·결과 그대로, 게임 데이터 무변경, 노드/BT 밖 귀속, 중첩 호출, 예외 전파, 모드 훅 연쇄·외부 훅 거부, 부분 게시 원복), 분석기 실행. 정식 빌드 회귀(dll-split)·ZIP 적용/복원 130개 통과. **실제 게임 실행·기록량·진행 속도 영향은 미확인.**

## 게임 용어 기록 (v12.13~, 부대상세 옵션은 v12.15)

모든 부대 줄 끝에 `context` 열: `무장|세력|병력|사기|위치|명령 목표|잠정목표|적접근시|자주퇴각|추격|사후명령`. 예: `장비|유비군|병3000|사기80|위치 소패|진군 태산|적접근시 공격`. 하루 한 번 성·관문 61곳의 소유·수비병 변화를 `city` 줄로 기록한다(첫날 전체).

실행 중 게임을 읽기 전용(PROCESS_VM_READ)으로 대조해 확인한 위치(2026-10-20, 장비·미축 부대상세 화면):
- 무장 +34 = 성명+자, 자 +2E (이름 = 앞부분) / 세력 +10 = 군주 무장
- 지역 +10 이름, 타일(world+E270) +12 지역 / +14 소유, 건물(world+6DA98, 도시1~51·관문52~61) +10 중심 칸 / +13 소유
- 부대 +3C/+3E 잠정목표(0xFF 없음), **+40 적 접근 시(1 무시, 2 공격; 창을 닫을 때 저장)**, **+26 비트 0x04 자주퇴각 / 0x08 추격**, **+41 사후명령(1 퇴각, 2 대기; 퇴각 선택 시 자주퇴각 자동 해제)**. 사용자 부대 동도나에서 설정을 하나씩 바꿔 확정(`tools/army_option_probe.py`).
- 수비병은 원작 도시 조회 32C130으로 얻은 City+3C(AI 스레드, 하루 61회)

분석 보고서에 "부대 이야기"(출진 → 변경마다 그 시점 상태 → 결말)와 "성·관문 소유 변화"가 추가됐다. 날짜는 원작 달력(연×360+월×30+일)으로 환산한다.

## 전투 DLL 결정과 합치기 (2026-10-20)

진단판(`tools/build_split.ps1 -Both`가 배포판과 함께 만든다, `diagnostics.ini enabled=1`)의 `SAN14_CombatAI.log`는 줄마다 `day=`(AI 스레드가 마지막으로 읽은 게임일)를 남긴다. 부대 번호는 추적 CSV의 `id`와 같은 슬롯(22DA10)이다.

```
python -X utf8 AI_TacticsMod\tools\merge_combat_trace.py <trace_mod.csv> <SAN14_CombatAI.log> --out <폴더>
python -X utf8 AI_TacticsMod\tools\merge_combat_trace.py <trace_mod.csv> <log> --out x --story <슬롯> <출진일>
```

모드가 덮어쓴 노드(`CSetRelayHexEvadeFlameHexNode`=first_army_node, `CCutLogisticsNode`, `CExecuteFootholdOccupyNode`=city_node, `CArmySetRetreatNode`)의 변경은 같은 날 같은 부대의 모드 이벤트가 있으면 `mod:<이벤트>`로, 없으면 "원작/모드 미구분"으로 표시한다.

첫 실행(게임일 75150~77810, `data/ai_trace/run1_20261020`, 요약 `data/ai_trace/merge_20261020`): 40일 정지 퇴각 576건 중 328건은 직전 40일에 `build_skip_native_check`가 반복됐다. 점령 크레딧 유지 → 원작 건설 검사 거부 → apply_priority의 로그 없는 대기 유지가 원작 이동 명령을 10일마다 덮어썼다. 수정: 두 번 연속 거부(10일 간격)되면 크레딧·건설 연쇄 해제(`build_released_after_rejections`), 대기 유지 시 `build_hold_wait` 기록. 실게임 효과 미확인.

## 임무 장부와 모드 판단 이름표 (2026-10-20)

- 진단 빌드 전투 DLL은 `combat.links` trace_step(`SAN14CombatTraceStep`, 배포 빌드에는 없음)을 내준다. 추적기가 노드 호출마다 그 호출 중 모드가 거친 판단 단계(`army_node:mod;ap:build`, 로그 이벤트명 포함)를 받아 node/call 행의 `next` 열에 쓴다. 비어 있으면 원작만 작성했거나 이름표 없는 경로다.
- `tools/mission_ledger.py <trace> --out <폴더>`: 군세 mode가 0이 아닌 동안을 임무 하나로 묶어 임무 종류별 첫·끝 단계, 단계 전환, 작성자, 임무 변경 작성자를 낸다. `--mission <군세ID> <시작일>`은 임무 하나의 단계·중계 기록.
- 중계: 원작 부대 생성(2D28D0)은 출진 명령 [8..12]의 다섯 칸을 2EE1E0으로 중계1~5에 등록한다. 원작만 돌린 320일 기록에서 원작 노드는 중계1 하나(현재 위치에서 중앙값 9칸)만 쓰고 최종 칸은 +42가 갖는다. 2~5칸을 연속으로 채우는 것은 주로 모드 대열 경로다. 한 턴 이동 범위(부대 마우스오버 흰 테두리) 함수는 아직 확인하지 않음.

두 번째 실행(게임일 75150~82060, `trace_mod_20261020_211105.csv`, 결과 `data/ai_trace/run2_20261020`): 40일 정지 퇴각이 1,000일당 216.5→116.4건, 그중 직전 건설 거부 반복 비율이 57%→31%(시기·길이가 달라 직접 비교는 참고용). 크레딧 해제 416건. 임무 장부(이름표 포함): 성공략 656건 중 415건이 퇴각으로 끝남. 성공략 단계 작성 원작48%·모드36%·BT밖15%, 모드 쪽은 ap:group_step·ap:individual(강제 귀환·정지 퇴각)·campaign_native_direct_target·cohesive_sortie_column·건설 순.

## 함수 호출 기록·야전 부대 일일 결과 (local30, 2026-11-10, 진단판 전용)

사용자 요청: "출진부터 야전지휘까지 관여하는 모든 원작함수에 호출기", "원인을 모르던 함수들까지 추적", "야전에 출진중인 부대들 결과를 기록". 진단판(`build_split.ps1 -RuntimeDiagnostics`)에서 `ai_trace_original=1`일 때만 켜진다. 정식판에는 코드가 없다.

- **fn_trace**: 아래 원작 함수 입구 5~9바이트를 JMP로 바꿔 감싼다(노드 슬롯 방식과 달리 **원작 코드 바이트를 프로세스 안에서 바꾼다**). 디코드한 입구 바이트(`tools/pelib.py`)가 다르면 그 함수만 건너뛰고 `meta,fn_trace,<이름>,<RVA>,0`을 남긴다. 결과 `meta ... hooked,n,전체`. 정수 인자 8개를 그대로 넘기고 반환값을 그대로 돌려준다.
- 행: `cause`=`fn_in`(진입, 결정 함수만) / `fn`(복귀), `node`=그 스레드에서 실행 중인 가장 안쪽 BT 노드, `next`=함수 이름, `result`=반환값, `field`=`args`, `old`=호출한 곳 RVA, `new`=중첩 깊이, `context`=해석한 인자 + 복귀 후 부대 상태(`army_context`, 경유, 목표칸, 행동비트) + 군세 임무·목록.
- 인자 표기: 부대N, 군세N, 지역(중심칸), 칸, 정수, `out`/결과부대, rec[13개 정수](출진 명령), 상태[현재/다음 중계 지역, 단계 바이트](61F10 상태), 노드 RTTI 이름, `x`=자동 판별(부대/군세 슬롯이면 번호, 아니면 16진).
- 명령 쓰기: 2ECEA0 행동, 2ECF00 목표, 2F05A0 중계, CF570 중계 앞에 넣기, A3370 중계 비우기, 2EC570 퇴각, A33B0/A33E0 군세 목록 비우기/한 칸 지우기.
- 결정: CC160 군세 부대 경로 배정, B7DC0 지역까지 경로, D1760 병참단절 계획, C5AC0 유리위치, CD5F0 인접거점, CED10 병참회복, C0390 경로→목록, 27D490 시설 넘김, 43A50/1EDC30 출진 명령 작성/실행.
- 기능 미확정(이번 기록으로 확정할 대상): 61F10 단계 함수 720E0·73E60·738A0·72D30·704A0·72960, 부대 노드 1F760(비트 0x20)·1FEE0(비트 0x40), 65A60 보조 CCDF0·CAA60, 일일 2E6E00.
- **field status**(매일, 그날 첫 BT 노드 직전 = 전날 명령·이동의 결과): 지도 위 모든 부대 한 줄. `old`/`new` = 어제/오늘 위치 칸, context = 무장|세력|병|사기|위치|명령|`이동 N칸`|`병력변화 ±N`|경유 지역|목표칸|행동비트·대상부대|군세 임무·목표|목록.
- 부대 상태에 +0x1F0 행동비트(`ai_bits`)·+0x1F4 대상 부대(`ai_target_army`), 군세 목록(`work_list`, +18 u16[10]) 변경 줄이 추가됐다.
- 시험: `[groups] combat=0`, `[diagnostics] ai_trace=1, ai_trace_original=1, cost_profile=0`. 세이브는 별도 슬롯. **실게임 미검증**(함수 입구 패치의 안정성 포함).

## 두 번째 관찰 빌드 (local337, 2026-11-25, 진단판 전용)

사용자 요청: "한 빌드로 진행"(원작 군단 판단 트리 100% 해석의 동적 분석, `development/CORPS_AI_RESEARCH_LIST.md` X01~X08, 정적 결과는 `San14Library/docs/orig/ai/roles.md` 6-4a·6-5·6-6). fn_trace 대상이 29개에서 49개가 됐다(근처 한 페이지 64칸 한도를 `static_assert`로 고정). 켜는 방법은 위와 같다: `[groups] combat=0`, `convenience=1`(기록기는 편의 DLL 안에 있다), `diagnostics=1`, `[diagnostics] ai_trace=1`, `ai_trace_original=1`. 끝나면 두 키를 0으로 되돌리고, 이 상태로 기존 세이브에 덮어 저장하지 않는다.

- 판단표 밖 작성자(X02): `273AC0` 일일 명령 검사, `2A2C90` 명령 끝 처리, `2A3470` 사후명령, `2FFB00` 가까운 거점 목표, `CE7E0` 외톨이 군세 기습(군세 판단표 뒤), `9FAD0` 플레이어 부대의 병참 차단 판정, `B0EA0` 지역 공격 재경로, `C7E50`/`C70F0` 부대 판단 입구의 경유점 재작성.
- 판단 입구(X01·X06, 스레드·날짜·순서): `4403E0`·`440B30` 군단 판단, `B6730` 군단 판단표, `D4E20` 군세 판단 입구, `D4D00` 부대 판단 입구.
- 요격(X07): `6AA10`은 복귀 때 노드 자신의 상태 12워드를 남긴다(`|상태 주소 [+08=… +34=…]`).
- 노드 상태 수명(X04): `B27D70`은 행동 노드 9곳(`59CD0 5D5C0 61F10 65A60 66AE0 678D0 68600 69740 6AA10`)이 부른 것만 본다(나머지는 매 틱 도는 복합 노드 기계). (문맥, 노드)마다 처음 본 상태와 바뀐 상태, 그리고 재개 경로(문맥 `+38` 대기 / `+30` 재개목록)는 매번 한 줄(`|경로`, `|상태`). `B27D70`은 문맥 `+38`/`+30`을 꺼내는(pop) 함수라 모드는 절대 부르지 않는다.
- 포위점령(X05): `186E60` 칸 소유는 소유가 실제로 바뀐 호출(반환값)만 남긴다. 인자 `T` = 칸 객체(칸 번호 = (객체 − 칸표[0]) >> 5, 소유 `+14`). 한 걸음 칠하기는 늘 `187450`을 거치므로 복귀 주소 사슬(`|사슬`, 게임 안이면 RVA 16진, 밖이면 `dll`)로 경로를 나눈다.
- 1월 군단 재편: `B2D30` 앞뒤로 성·관문 61곳의 군단 칸(City `+30`)을 비교해 바뀐 곳마다 `city` 행(field `corps`, old → new). `294F60` 군단 합치기, `B3EE0` 군단 배정도 감싼다.
- 줄이기: `273AC0`(부대마다 하루 12번)은 결정 필드·보류 명령·행동비트가 바뀐 호출만 `|바뀜 이름 옛>새`로 남긴다.
- 꼬리 점프: `2A3470`은 끝에서 `JMP 2EC570`이라 감싸면 `2EC570` 행의 복귀 주소가 게임 밖(감싼 함수 안)이 된다. 이때 `old`는 감싸고 있던 추적 함수의 RVA(`2A3470`)다.
- 부대 스냅숏(node/between 행)에 `+13E` 위보 유인 칸과 `+140..+142` 보류 명령이 추가됐다(`lure_hex`, `pending_action`, `pending_kind`, `pending_target`).
- 입구 바이트: 49개 모두 현재 EXE와 일치함을 확인했다(`tools/current_image.py`). `186E60`은 San14Sim 관찰기·종군 중립군과 입구를 같이 쓰므로, 먼저 걸린 쪽이 있으면 이 대상만 건너뛴다(`meta ... 0`, `tools/check_observer_hooks.py` 허용 목록).
- 검증: 모의 검사(`ai-trace`)는 fn_trace를 컴파일하지 않는다. fn_trace는 진단판 빌드(`build_split.ps1 -Both`)로만 컴파일이 확인된다. 실게임 기록량·진행 속도 영향은 미확인.

## 전체 메모리 스냅숏 (local342, 2026-11-26, 진단판 전용)

사용자 요청: "진행"(C++ 복원 검증용 전체 메모리 기록, `development/USER_REQUESTS.md` U43). 게임을 켜지 않고 원작 함수를 Ghidra 에뮬레이터와 C++ 복원(`San14Library/recon`)으로 대조할 때, 기존 replay 덤프(골라 담은 블록 약 4.7MB)에 없는 메모리를 읽는 경우가 검증 불가로 남았다(2A8090 특성 분기 1,190건). 이를 채우는 기록이다.

- 언제: 추적 실행(`ai_trace=1`, `ai_trace_original>=1`, replay 기록기가 열린 상태)마다 프로세스당 한 번, 날짜가 바뀐 첫 전략턴 시작의 `turn_state` 덤프 바로 뒤(불러온 날의 턴은 날짜가 같아 건너뛴다. local341 기록에서는 1순 진행 뒤 day 10). 그 턴을 연 스레드에서 쓰는 동안 게임이 멈춘다(시험 프로그램 513 MiB = 281 ms, 실게임은 사설 메모리 크기에 비례, 미측정).
- 짝: 스냅샷과 같은 순간의 replay 프레임은 csv `snapshot,full` 줄 바로 앞의 `dump` 줄(같은 day)이다.
- 파일: replay 파일과 같은 폴더의 `snap_<시각>_d<day>.bin`과 영역 목록 `snap_<시각>_d<day>.csv`(모든 영역의 base·size·state·protect·type·alloc_base·taken, 에뮬레이터 결함 주소 분류용). 새로 쓰기 전에 옛 `snap_*`를 지운다. 쓰기 전에 영역 합계 + 5 GiB 여유를 확인하고, 모자라면 쓰지 않는다.
- 형식: 48바이트 머리말 `S14SNAP1`, u32 version(1), u32 EXE TimeDateStamp, u64 이미지 기준주소, u32 day, u32 스레드 id, u64 TEB(에뮬레이터 GS 기준), 0 8바이트. 그다음 replay와 같은 레코드 (u64 주소, u32 길이 ≤ 1 MiB, 바이트).
- 담는 것: `VirtualQuery`로 돈 committed 영역 중 MEM_PRIVATE 전부와 게임 EXE 이미지. 빼는 것: 다른 DLL 이미지, MEM_MAPPED, PAGE_GUARD/NOACCESS, GPU 매핑(NOCACHE/WRITECOMBINE). 복사 실패 청크는 건너뛴다(`skipped`). `MiniDumpWriteDump`는 쓰지 않는다(프로세스 안에서 스레드를 멈춰 교착 위험).
- 기록: `log_event("ai_trace_snapshot", 값, day, n)` — 값 1 성공 / 2 쓰기 실패(n = MiB), 0 디스크 부족(n = 필요 MiB), 3 경로 오류, 4 파일 생성 실패(n = GetLastError). 성공·쓰기 실패면 replay csv에 `snapshot,full` 한 줄(a0 = 영역 수, a1 = MiB, extra = 파일 이름·ms·skipped).
- 매핑 메모리(MEM_MAPPED)를 빼는 근거: 원작 EXE는 `CreateFileMapping`/`MapViewOfFile`을 가져오지 않는다(언팩 EXE 문자열 검사). 다른 DLL이 만든 매핑은 영역 목록으로 확인한다.
- 작성 코드 시험: 함수 본문을 그대로 떼어 넣은 시험 프로그램이 자기 자신을 스냅샷 → `s14_mem_load_snap`으로 .data 전역 → 힙 값과 이미지 포인터 재배치 확인, EmuState 머리말·색인 해석 확인(2026-11-26). 실게임 실행은 미확인.
- 읽기: `San14Library/tools/materials/emu/emu_call.py`의 `run_state(None, cases, snap_path)`(EmuState.java 4번째 인자, 쓰기 가능 블록은 미리 쓰고 나머지는 페이지 단위로 지연 공급, 런타임 이미지 포인터는 0x140000000 기준으로 다시 맞춤), C++은 `s14_mem_load_snap`. 자가 시험: `snap_selftest.py`(게임 없이 replay 30일 기록으로 만든 가짜 스냅샷).
- 실게임 결과(local342, 2026-11-26, 쌍둥이 세이브, 진행 버튼 직접): day 10 전략턴 시작에 6,001 MiB(영역 4,038개, 건너뛴 청크 0)를 9.86초에 썼다. 담음: 사설 5,960 MiB + EXE 42 MiB. 뺌: GPU 쓰기 결합(0x404) 573.5 MiB, 매핑 294 MiB, 다른 DLL 이미지 373 MiB, 접근 금지·가드 약 12 MiB. 같은 순간의 replay 프레임 블록 4,707개가 스냅숏과 바이트 단위로 모두 같았다. 2A8090 검증 3,250건 전부 결함 없이 같음(대도서관 rules_people 1.2).

## 처음 실행된 원작 함수의 턴 포착 (local343, 2026-11-27, 진단판 전용)

사용자 요청: 「데모플레이(20년)로 그 함수가 실행될 때 훅이 발동해서 분석」·「원작만 조사하는데 미포착함수가 있으면 안돼지」·「INT3 승인」(`development/USER_REQUESTS.md` U48). 리프트 변이 시험이 61.7%에서 멈춰, 아직 안 돈 원작 코드를 실게임 한 판에서 모두 잡는다.

- 켜기: `[diagnostics] ai_trace=1`, `ai_trace_original=1`, `ai_trace_capture=1`(새 키, 기본 0, 설치기 「기타(개발용)」). `[ccz] bands=0`으로 둔다(켜면 원작이 아닌 연결 7개가 생긴다. `capture.txt`의 `ccz_bands`로 확인). 이 키가 켜지면 local342의 전체 스냅숏(`snap_*`)은 만들지 않고 옛 파일도 지우지 않는다.
- INT3: 날짜가 바뀐 첫 전략턴 시작(fn `kTurn`)에 한 번, 게임 EXE의 예외 목록(.pdata) 일반 항목 시작 주소 전부와 .pdata 없는 리프 17개(GA 표 전용 id)에 0xCC를 쓴다. 바뀐 바이트는 이것뿐이다. 처음 실행되면 벡터 예외 처리기가 원래 바이트를 되돌리고(WriteProcessMemory, 실패 시 VirtualProtect), 그 순간을 한 번 기록한 뒤 같은 명령을 다시 실행한다. 추적의 5바이트 입구 패치 안쪽에 떨어지는 시작 주소는 빠진다(`skipped_patch`). chained 조각(26,127개)은 local345부터 넣지 않는다(`skipped_chained`): 조각은 이미 INT3가 있는 함수의 일부이고, 시작이 명령이 아니라 데이터일 수 있다. local344 첫 시험판은 조각 `A3ECA4`(함수 `A3E840` 바로 뒤 switch 점프표 첫 칸)에 쓴 0xCC 때문에 case 1 목적지 `A3E8F0`이 `A3E8CC`(명령 중간)로 바뀌어 3초 만에 접근 위반으로 꺼졌다. Ghidra 함수 목록과 대조하면 조각 11개가 함수 본문 끝(점프표 시작)에, 22개가 어느 함수 본문 밖에 있다. 일반 항목 49,083개는 48,889개가 Ghidra 함수 시작이고, 함수 본문 안쪽은 0개다. 나머지 194개는 Ghidra가 함수로 만들지 않은 조각(예외 처리 funclet 등)이다: 모두 `.text`, 첫 바이트가 함수 머리(`40` 13개, `48` 181개; 예: `FFC32C` = push rbx; sub rsp,20; mov rbx,rcx). 코드가 데이터로 읽는 자리(Ghidra `datarefs.tsv`에서 LEA가 아닌 명령이 참조하는 자리, 대조군 `A3ECA4`)는 일반·추가 항목 0개, chained 21개였다. 정적 EXE에서 해석이 안 되는 8개(`429C70` `429C80` `42A300` `17A09B0` `17A0B70` `17A14F0` `17A1658` `17A16D0`)는 넣지 않았다. 이들을 부르는 함수에는 INT3가 있다.
- 턴 복제: 매 전략턴 시작(`turn_state` 덤프 2 바로 뒤)에 `PssCaptureSnapshot(PSS_CAPTURE_VA_CLONE)`으로 주소 공간을 쓸 때 복사(copy-on-write)로 복제한다. 그 턴에 처음 실행된 함수가 하나라도 있으면 쓰기 스레드가 바로 저장을 시작하고, 없으면 다음 턴 시작에 버린다. 첫 턴은 항상 저장한다(기준). 저장 대기 복제가 2개면 턴 시작이 기다린다(건너뛰지 않음, `wait_ms`). 복제가 실패하면(대개 다른 복제가 살아 있어 커밋 한도 1455) 쓰기 스레드가 복제를 모두 끝낼 때까지 기다린 뒤 한 번 더 뜬다(`caps.csv` err = 첫 오류 코드). 복제가 커밋을 사설 메모리만큼 더 잡는지는 미확인이다(2026-11-27 이 PC: 커밋 한도 48 GB, 게임 끈 상태 여유 19 GB). 시험판 `caps.csv`의 err로 확인한다.
- 저장: 담는 범위는 local342 스냅숏과 같다(MEM_PRIVATE 전부 + 게임 EXE 이미지). 4 KiB 페이지마다 해시를 내어, 같은 주소의 마지막 저장본과 같으면 다시 쓰지 않는다. 0만 있는 페이지는 쓰지 않는다. EXE 페이지의 INT3 자리는 원래 바이트로 되돌려 저장한다. 디스크 여유가 5 GiB 아래로 내려가면 그 복제는 `disk_low`로 실패한다.
- 폴더: 추적 파일 옆 `cap_<시각>/`
  - `store.bin`: 페이지 원본(i번 페이지 = i×4096).
  - `cap_<id>_d<day>.idx`: 96바이트 머리말 `S14CAP1`(version 1, EXE stamp, 이미지 기준, TEB, day, 스레드, RNG 상태 단어, id, tick, date, 줄 수, 페이지 수, 새 페이지, 0 페이지, store 페이지 수, flags 1 = 첫 턴) + 줄 (u64 주소, u32 페이지 수, u32 store 첫 페이지 번호, 0xFFFFFFFF = 0 페이지). 형식은 `src/ai_capture.h`.
  - `cap_<id>_d<day>.csv`: 복제의 모든 영역(리프트 결함 주소 분류용).
  - `capture.txt`: EXE stamp, 자리 수(.pdata/skipped_chained/extra), 건너뛴 수, 쓴 INT3 수, 추적 모드, bands, 설정 148 단어(`3EC1A0` 싱글턴 +E58/+404/+10C).
  - `sites.csv`(rva,kind), `hits.csv`(rva,kind,day,cap,tid,caller,flags; flags 1 턴 창 2 컴퓨터 판단 중 4 턴 스레드 8 호출자 없음), `caps.csv`(복제마다 상태·복제 ms·대기 ms·쓰기 ms·페이지 수·새 페이지·store MiB).
  - `hits.csv`의 cap 0 = 그때 열린 복제가 없었다(불러오기 뒤 다음 턴 시작 전, 복제를 뜨는 중, 복제 실패 뒤).
- 장부: `python -B -X utf8 tools/capture_ledger.py <cap 폴더> [--known San14Library/materials/cycle_functions.tsv]` — 본 것 / 못 본 것 / 봤지만 저장된 턴이 없는 것(이유). 성공 기준: 턴 스레드·컴퓨터 판단 중 실행인데 저장된 턴이 없는 것 = 0.
- 기록: `log_event("ai_trace_capture_armed", 쓴 INT3, 자리 수, bands)`, `log_event("ai_trace_capture", 상태, day, 저장 MiB)`(상태 1 written 2 disk_low 3 store_error 4 no_memory 5 idx_error), `log_event("ai_trace_capture_fail", 단계, day, 오류)`(1~5 준비 실패, 6 복제 실패 = n2 오류 코드). replay csv에 `capture,armed` 한 줄.
- 검사: `tests/ai_capture_fixture.cpp`(`ai-trace` 경로)가 시험 프로그램 자신의 .pdata로 자리를 만들고, INT3 → 처리기(스레드 4개 동시, 읽기 전용으로 되돌린 페이지 포함) → 결과값 그대로·기록 한 번·바이트 복원, 복제 2번 → 복제 시점의 페이지·0 페이지 줄·안 바뀐 페이지 재사용·INT3 자리 원래 바이트를 확인한다. 실게임 실행은 미확인: 복제 ms, 첫 저장 크기·시간, 턴당 저장량, 처리기 비용, 게임이 INT3를 견디는지는 시험판(몇 달)에서 잰다.
- 리프트 쪽: `San14Library/recon`의 포착본 읽기(`s14_mem_load_cap`)는 별도 작업.
