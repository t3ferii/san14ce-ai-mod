# 원작 군단 판단 트리 100% 해석을 위한 조사 목록

> **기록용(2026-12-09 표시)**: 2026-11-25 조사 목록. 확정된 원작 사실은 `San14Library/docs/orig/`, 전투 재설계는 `docs/COMBAT_REDESIGN.md`가 기준이다.

작성 2026-11-25. 기준 빌드: Steam buildid 25953386 `1a4a447d…`. 주소는 모두 현재 빌드 RVA다.
목적: 새 전투 DLL을 설계하기 전에 원작의 세력 → 군단 → 군세 → 부대 판단표와 판단표 밖 명령 작성자를 빠짐없이 해석한다. 기준점은 대도서관 `San14Library/docs/orig/`이고, 이 목록은 거기서 역할이 확정되지 않은 것(가설·미확인·이름만 있음)만 모은 것이다.
관련 문서: 설계안 `AI_TacticsMod/development/HETERO_FIELD_COMMAND_DESIGN.md`, 호출자 전수표 `San14Library/docs/orig/functions.md` 3.6절.

## 1. 작업자 공통 절차

### 1.1 먼저 읽을 것

1. 게임 루트 `AGENTS.md`, `AI_TacticsMod/docs/SESSION_RULES.md` 7절(원작 근거 찾기), `AI_TacticsMod/docs/AGENT_WORKER.md`.
2. `San14Library/docs/orig/README.md`(쓰는 순서), `ai_behavior.md`, 맡은 묶음의 기록 위치 문서.
3. `San14Library/docs/orig/functions.md` 3.5·3.6절(부대 명령 쓰기 경로와 호출자 전수).
4. `AI_TacticsMod/docs/MOD_DEV_LESSONS.md` A절(원작 구조를 잘못 짚은 사례)과 Q절.

### 1.2 하지 않는 것

- 게임 EXE(복사본 포함)에 REA를 쓰지 않는다.
- 옛 San14Sim은 2026-11-25 삭제됐다. 원작 데이터는 읽기 전용 리더 `San14Library/origlib`만 쓴다.
- 모드 코드·설정을 고치지 않는다. 빌드·설치·게임 실행을 하지 않는다. 커밋하지 않는다.
- 모드 설명(훅 자리, 모드 규칙)을 대도서관에 적지 않는다. 원작 사실만 적는다.
- 옛 빌드 주소를 적지 않는다. 옛 문서의 주소는 옛→현재 대조표 `functions.tsv`(위치는 `docs/HISTORY.md` 옛 빌드 자료 위치표)로 바꿔 확인한 뒤 현재 주소만 적는다.

### 1.3 도구 (게임 루트에서)

```
python -X utf8 AI_TacticsMod/tools/decomp_cache.py get <RVA>          # 이미 뽑아 둔 디컴파일
python -X utf8 AI_TacticsMod/tools/ghidra_full.py func <RVA>          # 함수 본문
python -X utf8 AI_TacticsMod/tools/ghidra_full.py callers <RVA>       # 직접 호출자 (함수, 호출 자리, 대상)
python -X utf8 AI_TacticsMod/tools/ghidra_full.py callees <RVA>
python -X utf8 AI_TacticsMod/tools/ghidra_full.py xref <RVA>          # vtable·자료 참조
python -X utf8 AI_TacticsMod/tools/ghidra_full.py vtable <RVA>
python -X utf8 AI_TacticsMod/tools/ghidra_full.py str <글자>
python -X utf8 AI_TacticsMod/tools/ghidra_full.py grep <패턴>
(San14Library 폴더에서) python -X utf8 -m origlib bt ...                  # 판단표 읽기, 사용법 origlib/README.md
```

- 큰 함수는 통째로 화면에 쏟지 말고 필요한 줄 범위만 본다. 출력은 줄 수를 제한한다.
- `ghidra_full.py`의 함수 시작이 틀린 곳이 있다(`functions.md` 1절). 그때는 `callers`의 둘째 열이 호출 자리다.
- 원작 바이트가 필요하면 해제본 `AI_TacticsMod/build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe`를 `AI_TacticsMod/tools/pelib.py`로 읽는다(설치된 EXE는 암호화돼 있다).

### 1.4 확정 기준

| 표시 | 조건 |
|---|---|
| 가설 | 디컴파일만 읽음 |
| 코드 | 디컴파일 + 호출자에서 인수 모양(개수·값) 확인 |
| 확정 | 위 + 호출 자리 바이트(E8 대상) 또는 필드 오프셋을 다른 함수 둘 이상에서 교차 확인. 값·빈도에 관한 주장은 실게임 로그(3절)까지 |
| 미해결 | 시도한 경로를 적고 남김 |

- 디컴파일 표기의 반환형(`void`, `undefined1`)과 인수 개수는 믿지 않는다. 호출자가 쓰는 대로 적는다.
- 기존 대도서관 서술과 어긋나면 기존 글을 지우지 말고, 본문을 고친 뒤 옛 해석을 그 문서의 「정정 기록」에 남긴다. 판단이 서지 않으면 「충돌」로 둘 다 적고 보고한다.
- 답을 못 찾았으면 「미해결 + 시도한 명령」으로 적는다. 추측으로 칸을 채우지 않는다.

### 1.5 결과 기록 형식

- 대도서관: 항목의 「기록 위치」 문서·절에 그 문서의 기존 표·문체대로 추가한다. 줄마다 확신도와 근거(`ghidra_full.py func <RVA>`, 날짜)를 단다.
- 이 문서: 항목의 「상태」 칸을 `완료(날짜)`, `일부(남은 것)`, `미해결(이유)` 중 하나로 바꾼다. 그 밖의 칸은 고치지 않는다. 조사 중 새로 나온 미상 함수는 4절 「추가 항목」에 한 줄로 더한다.
- 보고: 항목 ID별로 「답 한두 줄 / 확신도 / 기록한 파일·절 / 남은 질문」.

### 1.6 묶음과 병렬 작업

한 세션은 한 묶음만 맡고, 한 번에 3~5항목씩 끝낸다(P0부터). 같은 파일을 고치는 묶음은 동시에 돌리지 않는다.

| 묶음 | 항목 | 주로 고치는 대도서관 파일 | 동시에 돌려도 되는 묶음 |
|---|---|---|---|
| A | T | `ai/schedule.md`, `functions.md` 2.15 | F, G, H |
| B | D | `ai/roles.md` 2절·6-3절, `ai/rulebase.md` 3절 | F, G, H (C·D와는 차례로) |
| C | G | `ai/roles.md` 6절, `ai/rulebase.md` 4·6절 | F, G, H (B·D와는 차례로) |
| D | U | `ai/roles.md` 7절 | F, G, H (B·C와는 차례로) |
| E | W | `functions.md` 3.5·3.6, `rules_movement.md` 9절 | G (A와는 차례로: 둘 다 `functions.md`) |
| F | S | `structs.md` | A~E, G, H |
| G | N | `ai/node_kinds.md`, `ai/unresolved.md`, `ai/conditions.md` | A~F, H |
| H | R | `rules_movement.md` 10절, `rules_combat.md` | A~D, F, G (E와는 차례로) |

- 권장 순서: 1차 = A + F + G(N06) + H(R01) 동시, 2차 = B, 3차 = C, 4차 = D와 E. B·C·D는 `ai/roles.md` 하나를 나눠 쓰므로 차례로 돌린다.
- 구조체(F)는 다른 묶음의 답이 모이는 곳이다. 다른 묶음은 새로 확인한 필드를 보고에만 적고, `structs.md` 반영은 F 세션이 한다.
- `functions.md` 3.6절 표의 「호출자」 칸은 고치지 않는다. 역할이 밝혀진 함수는 2.15절 표에 줄을 더한다.

## 2. 조사 항목

우선순위: **P0** = 새 DLL 설계에 필수, **P1** = 임무 구현 전에 필요, **P2** = 완전성. 난이도: **S** = 함수 하나 디컴파일과 호출자 확인으로 끝남, **M** = 여러 함수·vtable·판단표 자료 대조, **L** = 동적 분석(실게임 로그)이 필요하거나 함수가 커서 검증 단계가 필요. `(+Xnn)`은 정적 조사 뒤 3절의 로그로 확인할 것이 남는다는 뜻이다.
도구 칸의 `func X`는 `ghidra_full.py func X`의 줄임이다. 기록 위치는 `San14Library/docs/orig/` 아래 경로다.

### T. 판단 구동·엔진 (묶음 A)

| ID | 주소 | 지금 아는 것 (근거) | 모르는 것 (질문) | 우선 | 난이도 | 권장 도구 | 완료 조건 | 기록 위치 | 상태 |
|---|---|---|---|---|---|---|---|---|---|
| T01 | `B6730` | 군단 판단표 실행. 뿌리 실행 1회, `군단+0x2A`가 켜지면 반복(functions.md 2.15) | 블랙보드 키 `0x6FF4E238` 목록, 끝에서 정리하는 `"CAUTION_TROOPS_LIST"` 목록, world `+0x80BA8..+0x81B50` 표가 각각 무엇인가(군세? 경계군세?). 두 목록은 같은 것인가. `군단+0x2A`를 켜는 곳은? `C21A0`·`235150`의 역할은? | P0 | M | func B6730, callees B6730, func C21A0/BB2E0/235150/37DF00 | 목록에 들어가는 객체 종류와 `+0x2A` 작성자를 주소로 답함 | functions.md 2.15, ai/schedule.md 2절 | 완료(2026-11-25) |
| T02 | `44DD30`, `43C1A0`, `4590C0` | 세력마다 작업 큐에 `4403E0` 제출, 순당 1회 관측(ai/schedule.md 3절) | 제출 조건(상태 번호, 세력 종류, 날짜)을 코드로. 컴퓨터 세력에 `440B30`이 불리는 경우가 있는가. 같은 날 두 번 도는 경로가 있는가 | P0 | M (+X01) | func 44DD30, func 43C1A0, func 4590C0, xref 13DB940 | 제출 조건을 분기 단위로 적고 X01 로그와 일치 | ai/schedule.md 3절 | 완료(정적 조건 + X01 실측: 순마다 세력마다 1번, 플레이어 세력은 안 돎, `440B30`은 194년 판만 — roles 6-7 1·11항) |
| T03 | `243930`, `243890`, `2BDC40`, `22BB50`, `D41C0`, `C1740`, `D4C40`, `D4C80`, `D4CC0`, `B2D30` | `4403E0`이 군단 판단 앞뒤로 부름(이름만, ai/schedule.md 2절) | 각 함수가 무엇을 하는가. 군단·군세 상태를 바꾸는 것이 있는가(판단표 밖 작성자인가) | P0 | M | func 4403E0(전체), 각 func | 함수별 한 줄 역할 + 상태 변경 여부 | functions.md 2.15 | 완료(2026-11-25; B2D30 흐름은 지휘 세션 검토로 코드 확정, functions.md 2.15 정정 행. 남음: 294F60·B3EE0 내부 무장 재배정). 실측(3차 기록 11-25, roles 6-7 2항): 조조군 군단 해산 + 관전으로 209-01-01 `B2D30` 발동, 도시 20곳을 7·7·6으로 3묶음(번호 2·3·1), 군단 13→15. 정적 흐름과 일치 |
| T04 | `B2EB30`, `B2E960`, `B2EA50`, `B27D70`, `B28300` | 선택/순서/전체검토 상태기계, 노드별 블랙보드, 문맥 정리(ai/schedule.md 2절, ai/roles.md 6-1절) | 결과 3(실행 중)일 때 어디에 무엇을 저장하고 다음 순에 어디서 이어 도는가. `B27D70` 노드 상태는 순을 넘어 남는가, 세이브에 들어가는가, `B28300`이 무엇을 지우는가 | P0 | M (+X04) | func 각각, callers B28300, callers B27D70 | 노드 상태의 수명(만들기·지우기 자리)을 주소로 답함 | ai/schedule.md 2절, ai/node_kinds.md | 완료(2026-11-25) |
| T05 | `BB2E0`, `C1790`, `C1840`, `C1740`, `DAT_141B9D4F0` | AI 관리자: `+0x18` 군단 실행기, `+0x20` 군세 실행기, `+0x28` 부대 계획 객체, `+0x30` 활성, `+0xC0` 지역 비용 표(문서 여러 곳에 흩어짐) | 관리자 객체 필드 지도를 한 표로. `+0xC0`이 「1,000,000바이트 판단 문맥」(관리자 getter `B6F90` 쪽)과 같은 객체인가 다른 객체인가 | P1 | M | func B6F90, func C11E0, xref 141B9D4F0 | 필드표 완성, 두 객체 구분 | structs.md, ai/schedule.md 1절 | 완료(2026-11-25; 필드표는 schedule.md 1절, structs.md 반영은 묶음 F) |
| T08 | `B6A40`(세력), `B6B00`(군세), `B65D0`(부대), `4403E0` 안 군세·부대 건너뛰기 조건 | 세 판단표 진입 함수 이름과 군세의 10회 반복은 확인(ai/schedule.md 2절). `4403E0`이 군세 판단 앞에서 하는 「연결 부대·임무·소속·수동 상태 검사」는 내용 미상 | `B6730`과 같은 수준으로 세 함수 본문을 적는다. `4403E0`이 어떤 군세·부대의 판단을 건너뛰는가(조건 전부), `234DE0`·`2CB6C0` 밖의 필터가 있는가 | P0 | M | func B6A40, func B65D0, func B6B00, func 4403E0(군세 순회 구간) | 진입 함수 3개 요약 + 건너뛰기 조건표 | functions.md 2.15, ai/schedule.md 2절 | 완료(2026-11-25) |
| T06 | `334C30` | 0이면 플레이어 직할 군단·군세 판단을 건너뜀(functions.md 2.15 `D4D70`) | 무엇을 읽는 함수인가(자동 진행? 데모? 위임?) | P0 | S | func 334C30, callers 334C30 | 반환값의 뜻을 설정·상태 이름으로 답함 | functions.md 2.15 | 완료(2026-11-25) |
| T07 | 군단 판단표 N1 이하 | 번호 순 구간은 ai/roles.md 2절 | 「전체검토」 뿌리에서 실제 실행 순서가 번호 순인가. 행동설정 분기 안에서 출진 묶음(N1318~N2210)과 내정 묶음(N2412~)의 부모·형제 관계와 실행 순서 | P0 | M (+X06) | origlib 판단표 읽기(`python -X utf8 -m origlib bt`, 사용법 origlib/README.md), ai/pseudo_군단_01 | 분기 0의 최상위 자식 목록과 각 자식의 역할을 순서대로 적음 | ai/roles.md 2-3절 | 정적 완료·X06 로그 대기 |

### D. 출진 (묶음 B)

| ID | 주소 | 지금 아는 것 (근거) | 모르는 것 (질문) | 우선 | 난이도 | 권장 도구 | 완료 조건 | 기록 위치 | 상태 |
|---|---|---|---|---|---|---|---|---|---|
| D01 | `1EDC30` | 출진 실행. 끝에서 `185710`으로 성 밖 첫 칸 계산(ai/roles.md 6-3절). 호출 자리 27곳(functions.md 3.6) | null을 돌려주는 조건 전부, 둘째 인수(비용 차감)의 뜻, 병력·금·무장 상태를 바꾸는 자리, `2D4C80` 호출 전후 순서 | P0 | M | func 1EDC30, callees 1EDC30 | 반환 null 조건표 + 상태 변경 자리 목록 | functions.md 2.15/3.6, ai/roles.md 6-3절 | 완료(2026-11-25, 지휘 세션) — roles.md 6-3a |
| D02 | `45790`·`478A0`·`49900`·`4B830`·`4C6A0`·`2AB90`·`27A00`·`28030`의 `1EDC30` 호출 자리 | `35A70`만 null이면 판단표 실패 2를 낸다고 기록됨(모드 문서) | 각 호출 자리에서 `1EDC30`이 null일 때의 처리: 임시 군세(`9F860`) 정리 여부, 이미 차감한 자원, 노드 반환값 | P0 | M | func 각각(호출 자리 주변), functions.md 3.6의 자리 주소 | 호출 자리 13곳 각각의 null 처리 한 줄 | ai/roles.md 6-3절 | 완료(2026-11-25, 지휘 세션) — roles.md 6-3a. 남음: 9F860·228290 환급 여부 |
| D03 | `27A00`, `28030` | `1EDC30`·`2ECEA0`·`2ECF00`을 부르는 함수. 정체 미상 | 어느 노드 클래스의 실행 함수인가(또는 보조 함수인가). 어떤 출진인가 | P0 | S | xref 27A00, xref 28030, vtable, ai/node_kinds.md 대조 | 클래스 이름과 출진 종류 | ai/node_kinds.md, functions.md 2.15 | 완료(2026-11-25) |
| D04 | `43A50`, `A2C60` | 출진 명령 26칸 중 기본값 [17..20]=1,0,0,2 확인(ai/roles.md 6-3절) | 나머지 칸을 채우는 규칙(행동·목표 종류·경유점·병력). `A2C60`의 역할. `43A50`을 거치지 않는 출진(`35A70`, `27A00`, `28030`, `2AB90`)은 `cmd[17..20]`(접근 옵션·사후명령)을 어디서 채우는가(functions.md 4절 충돌). `43A50` 호출 자리가 6곳인지 8곳인지 | P0 | M | func 43A50, func A2C60, callers A2C60 | 26칸 표 완성(칸마다 출처) | ai/roles.md 6-3절 | 완료(정적, 2026-11-25 2차: `433C0` 병력식·`43020` 진형 순서·편성 4함수 `[2]`·`[3]` 덮어쓰기·`2AB90` `[18]` = 지역 안 적 건축물 수 — roles.md 6-3b 「D04 보강 2」) |
| D05 | `D1120` | (무장, 진형, cmd). 호출자만 확정 | 진형·수상 진형·비용 칸을 어떻게 쓰는가 | P1 | S | func D1120 | 쓰는 칸 목록 | functions.md 2.15 | 완료(2026-11-25) |
| D06 | `35A70` CDepartureNode | 요격 출진: 행동 7, 목표 종류 0x1B(ai/roles.md 6-4절). 병력 비율식은 미확인 | 노드 인수(+0x38…)와 본문. 출진 명령의 접근 옵션 칸에 무엇을 넣는가. 요격을 낼지 정하는 비율·문턱은 이 노드인가 앞 조건 노드인가 | P0 | M (+X09) | func 35A70, 판단표 N1318~N1846 읽기(ai/pseudo_군단_01) | 요격 출진 조건을 식으로 | ai/roles.md 6-4절 1항, ai/rulebase.md 3절 | 완료(정적+실측, 2026-11-25 2차: 인수 가설 A 실측 확정(출진 노드 부대 42개), `보조값0360` = 한 군단 판단에서 거점당 요격 1회, 비율·문턱은 앞 조건 노드 N1585·N1587 — roles.md 6-4절) |
| D07 | `365A0` CDepartureTroopsCreateNode | 군세 생성(`2DB610` 호출자) | 군세 종류(+0x14)·목표(+0x16)를 어떻게 쓰는가(전용 함수가 있는가, 직접 쓰는가). 인수 | P0 | S | func 365A0, callees 365A0 | 쓰는 자리 주소와 방식 | ai/roles.md 6-2절, structs.md | 완료(2026-11-25) |
| D08 | `2FE10` CCommandFootholdAttackDepatureNode | node+0x60 최종 목표, +0x78 도시 목록, +0x88 잔류 병력, +0x98 결과(모드 문서, 옛 빌드 기록) | 현재 빌드에서 오프셋 재확인. 방식(8/9/10/11/22) 선택 분기와 편성 함수 호출 자리 5곳의 대응. 취소(`9F860`) 조건 | P0 | M | func 2FE10, callers 478A0/4C6A0/45790 | 방식↔편성 함수↔호출 자리 표 | ai/roles.md 2-3절 | 완료(2026-11-25) — roles.md 2-3-3. 방식 선택은 노드가 아니라 판단표 조건(2-3-2·functions.md 365행과 충돌 병기) |
| D09 | 편성 함수 `49900`·`478A0`·`4C6A0`·`4B830`·`45790` | 방식 8/9/10/11/22. 세 함수는 입력 계획 객체 +0x60도 바꿈(functions.md 호출 계약 보강) | 다섯 함수의 차이(목표·병력·부대 수·경로). 무장·진형·병력 선택 순서 | P0 | L(정적이지만 함수당 4KB 이상) | func 각각, decomp_cache get | 함수별 차이표. 판독 못 한 분기는 「미판독」으로 남김 | ai/roles.md 2-3절, ai/rulebase.md 3절 | 완료(2026-11-25, 지휘 세션) — roles.md 2-3-2. 49900 세부 분기 미판독 |
| D10 | `29BA0` CCommandAreaOccupyDepatureNode | 적이 가까우면 안 나가는 4겹 관문 확인. 풀어도 출진 안 나옴(ai/roles.md 6-4절 2항) | 뒤에 남은 관문(병력·자원·경로 비용·지휘관 선택)의 위치와 조건 | P1 | M | func 29BA0, func 410F0, func 44B60 | 관문 전체 목록(자리 주소) | ai/rulebase.md 「지역 점령 출진」 | 완료(정적, 2026-11-25 3차: `3F060` 종류별 (군세, 무장, 지역) 수, `40930` 정렬 키, `410F0` 중간 가지 = 보통 진형 무장이 없으면 인접 지역으로 제한, `BB630` 위험 0~3(독늪 지형 7·적 유무), 지역 잇기 규칙(첫 지역 거점 50칸, 다음 지역 그래프 거리 2·첫 지역 20칸) — rulebase.md 「지역 점령 출진 D10 3차」) |
| D11 | `2AB90`, `2CBC0` | 지역 확보 시도 출진, 자동 칠하기 방어 출진(이름만) | 각 출진의 조건·목표·군세 종류 | P1 | M | func 2AB90, func 2CBC0 | 출진 종류별 한 단락 | ai/roles.md 2절 | 완료(정적, 2026-11-25 3·4차: `2AB90` 2단계·건설 칸, `3FDAF0` = 결정적 난수, `+0x1C` 신설허가건물 거름(플레이어 위임 군단만), 보조 `276C0`·`27920`(`2CBC0`이 부름: 그 지역을 이미 맡았거나 지나가는 군세 확인)·`B19B0`(도시 쌍 13개 지도 예외표, 쌍별 표 roles.md 2-3-5) — roles.md 2-3-5. 남음: `B19B0` (32,13) 갈래 소유 조건 세부) |
| D12 | `32D90`, `30EF0`, `362D0` | 수송 출진 노드. `1EDC30`을 직접 부르지 않음(ai/node_kinds.md 보강) | 수송 부대는 어느 함수로 만들어지는가. `362D0`은 쓰이는가 | P1 | M | callees 32D90, callees 30EF0, xref 1349BC8 | 수송 출진 호출 사슬 | ai/roles.md 2-3절, rules_movement.md 11.2 | 완료(정적, 2026-11-25 3차: `32D90` = 도착 후보 `25BF0` → `25CE0`(군량 20000 미만 우선) 정렬, 공급 거점 거리 순(`216E0`·`25B10`), `30EF0` = 전선 거점 균등 수송 — roles.md 2-3-6) |
| D13 | 경계 자료 노드 14종: `28CC0`, `28D20`, `29190`, `29390`, `29990`, `29A90`, `29B40`, `831A0`, `816D0`, `84BC0`, `6EFD0`, `85F70`, `882E0`, `88140` | 이름만(RTTI). 「위험평가 > 거점 병력이면 경계거점」은 옛 문서 재사용 | 경계군세 레코드 구조, 위험평가 값 계산식, 가상 목표 거점(`85F70`), 상태 갱신(`29B40`) | P0 | M | func 각각, ai/pseudo_군단_00 | 레코드 필드표 + 위험평가 식 | ai/roles.md 2-3절, structs.md | 완료(2026-11-25) — roles.md 2-3-4(structs.md는 규칙상 미기록, 보고에 구조체 발견). `29A90` 정렬 헬퍼 ⑤~⑦은 미판독 |
| D14 | `7EF50` CGetHexAroundFightingStrengthNode, `7EBA0`, `B6F50` | 칸 주변 전투력 조회(18노드). `B6F50` = 부대 전투력(모드가 사용) | 반경·합산 대상·`B6F50` 식(통솔·병력·진형·사기 중 무엇이 들어가는가) | P0 | S | func 7EF50, func B6F50, func 7EBA0 | 식과 반경 | functions.md 2.15, rules_combat.md | 완료(2026-11-25) |
| D15 | `7EEE0` CGetFormation, `85BE0` CSelectPersonTactics, `7F5E0` CGetPersonFormationParam, `85810` CRemoveNoInterceptPerson, `80560`, `7FC10`, `7BA50` | 이름만 | 출진 무장·진형·전법 고르는 기준 | P1 | M | func 각각 | 노드별 한 단락 | ai/roles.md 2-3절 | 완료(2026-11-25) — roles.md 2-3-7(node_kinds.md 429행 `85810`과 충돌 병기) |

### G. 군세 운용 (묶음 C)

| ID | 주소 | 지금 아는 것 (근거) | 모르는 것 (질문) | 우선 | 난이도 | 권장 도구 | 완료 조건 | 기록 위치 | 상태 |
|---|---|---|---|---|---|---|---|---|---|
| G01 | `6F070` CSpecifiedTroopsSetPurposeNode | 군단 N10484~ 19노드, 군세 트리 23노드. `26E260`을 부름(functions.md 3.6) | 인수와 본문: 군세 종류·목표를 어떻게 쓰는가, 구성원 명령도 바꾸는가, 왜 `26E260`을 부르는가 | P0 | S | func 6F070, callees 6F070 | 쓰는 필드와 조건 | ai/roles.md 6절, ai/rulebase.md 6절 | 완료(2026-11-25) |
| G02 | 군세 `+0x14`/`+0x16` 작성자 | `61F10`·`69AB0`은 직접 씀(종류 7). 전용 setter 미확인 | setter 함수가 있는가. 이 필드를 쓰는 함수 전수 | P0 | M | grep(ghidra_full.py grep) `+ 0x14) =` 패턴을 군세 노드 함수 범위(`61000`~`74000`, `365A0`, `6F070`)에서 | 작성자 목록(주소) + setter 유무 결론 | structs.md 군세, functions.md 3.6 | 완료(정적, 2026-11-25 3차: 세이브 로드 = 군세 저장 `23CA60`(vtable `+0x28`)이 `+0x14`·`+0x16`·`+0x18..`을 그대로 옮김 — structs.md 3.12) |
| G03 | 군세 작업 목록 `+0x18 u16[10]` | 비우기 `A33B0`, 지우기 `A33E0`, `C0390`이 길찾기 결과를 씀. `61F10`은 직접 밀어 넣음(ai/roles.md 6-1·6-2절) | 넣는 전용 함수가 있는가. `C0390`의 인수와 호출자 | P0 | M | func C0390, callers C0390, callers A33B0 | 넣는 경로 전수 | ai/roles.md 6-2절 | 완료(정적, 2026-11-25 2차: 출진 편성 5개가 `C0390` 목록으로 `+0x18`을 직접 채움(`72CE0`과 같은 자르기; 쓰는 포인터는 3개에서 확인, 2개는 같은 모양) — roles.md 6-2절. 세이브 로드 제외) |
| G04 | `61F10` 노드 상태 `+0x1C..+0x2C` | 단계 바이트 뜻은 호출 전후 값에서 읽은 것, 상수 전체 미확인(ai/roles.md 6-1절) | 단계 값 전부와 전이 조건, 위협 목록(노드상태[10])을 채우는 곳, 「전력 판정」 식 | P0 | M | func 61F10(전체, 약 13KB), decomp_cache get 61F10 | 상태 전이표 | ai/roles.md 6-1절 | 완료(2026-11-25, 지휘 세션) — roles.md 6-1a. 남음: +0x08 목록 정체, 판정 괄호 X 로그 확인 |
| G05 | 단계 함수 `73E60`, `72960`, `704A0`, `72D30`, `720E0`, `738A0` | 호출 수·쓰는 명령은 확정(ai/roles.md 6-1절) | `738A0`이 어떤 적을 고르는가(범위·우선순위), `73E60`의 칸 고르기, `704A0`의 `C0390` 사용 | P0 | M | func 각각 | 함수별 대상 선정 규칙 | ai/roles.md 6-1절 | 완료(2026-11-25, 지휘 세션) — roles.md 6-1a. 704A0 적대 지역 처리 가설 |
| G06 | `6AA10` CExecuteIntercept | 요격 군세가 매 순 이동/공격을 다시 씀, 풀리면 퇴각(ai/roles.md 6-2절) | 대상 재지정 규칙, 해제 조건, 종류 7 또는 0으로 가는 조건 | P0 | M | func 6AA10 | 분기표 | ai/roles.md 6-4절 | 완료(정적+실측, 2026-11-25 3차: 위상 1·칸 5개 분기는 죽은 코드(`6AA10` 안 쓰기 없음 + 노드 상태 덤프 69건 모두 0). `+0x1A` = 가상 목표 거점 — roles.md 6-4b) |
| G07 | 군세 판단표 종류 7 분기 N131~N279 | 목적 다시 정하기(이름만) | 어떤 순서로 무엇을 검사해 새 종류를 주는가. `CSetFootholdAttackRelayHex`, `6EE30` CSetRelayHexList의 역할 | P0 | M | origlib 판단표 읽기, ai/pseudo_군세.txt, func 6EE30 | 분기 의사코드 요약 + 두 노드 본문 | ai/roles.md 6절 | 완료(2026-11-25, roles.md 6-0a; 정보 조회 노드 속·빈도는 가설/로그 대기) |
| G08 | `69AB0`, `65A60`, `66AE0`, `69740`, `69420`, `69240` | 명령 쓰는 형태는 확정, 단계 분기 일부 추정(ai/roles.md 6-2절) | 대기(0xD/0xFF) 조건, `CCDF0`·`CAA60` 선택 조건, `69240` 본문 | P1 | M | func 각각 | 노드별 분기표 | ai/roles.md 6-2절 | 완료(2026-11-25, roles.md 6-2c; `69AB0` 끝 공격·거점 vtable `+0x68`/`+0xB0` 뜻은 가설) |
| G09 | 군세 판단표 종류 12·20·6·17/18·23 분기 | 분기 번호만(ai/roles.md 6절 표) | 각 종류의 뜻과 실행 내용 | P1 | M | origlib 판단표 읽기, ai/pseudo_군세.txt | 종류표 완성 | ai/rulebase.md 4절 | 완료(2026-11-25, rulebase.md 4절 보강; 이름은 가설, 12의 소멸 경로·20의 구성원 명령은 미확인) |
| G10 | `B6B00`, `군세+0x38` | 경유점을 비우고 최대 10회 반복(ai/roles.md 6-2절) | `+0x38`을 켜는 노드, 계획 객체 `+0x30` 조건 | P1 | S | func B6B00, grep `+ 0x38) = 1` | 작성자 목록 | ai/roles.md 6-2절 | 완료(2026-11-25) |
| G11 | 경유점 작성자 `C70F0`, `C7E50`, `C9F90`, `C0500`, `D09B0`, `B0EA0` | `2F05A0` 호출자(functions.md 3.6). 역할 미상 | 각 함수의 역할과 호출자(어느 노드가 부르는가) | P1 | M | func, callers 각각 | 한 줄 역할표 | functions.md 3.6 | 골격(2026-11-25 3차: `C70F0` 골격 functions.md. `C7E50` 세부 미판독 — 부대 단위, 낮은 우선) |
| G12 | 부대 명령을 쓰는 노드·보조: 판단표에 없는 클래스 `61B70` CArmySetRelay, `678D0` CExecuteAttackAreaBuilding, `68080` CExecuteAttackBuilding, `68600` CExecuteAttract, `6FFC0` CTroopsSetTargetTroops, `6FE00` CTroopsSetPurpose, `651E0` CDecideAreaOccupyRoute, `2ECE0` CCommandExecutionMove + 판단표에 있는 `6F5F0` + 이름 없는 `717D0`, `71B00`, `733C0`, `61B10`, `61D30`, `CE7E0`, `CEE20` | 부대 행동·목표를 쓰는 함수(functions.md 3.6). 앞의 8개는 현재 판단표가 쓰지 않는 클래스(ai/node_kinds.md 끝 절) | 안 쓰는 클래스가 정말 호출되지 않는가(vtable 밖 직접 호출자 유무). 이름 없는 함수는 어느 노드의 보조인가, 쓰는 행동/목표 쌍 | P0 | M | callers, func 각각 | 한 줄 역할표 + 쓰는 (행동, 목표 종류) | functions.md 3.6, ai/roles.md 6-2절 | 완료(2026-11-25, functions.md 3.6a; `2ECE0`은 부대 명령 아님·`717D0`/`733C0`는 미사용 `66AE0` 전용) |
| G13 | `27D490` | 적 시설 공격 넘김(조사 필요로 기록됨) | 조건과 쓰는 명령 | P1 | S | func 27D490 | 한 단락 | ai/roles.md 6-1절 | 완료(2026-11-25) |
| G14 | `61C90` CArmySetRetreat | 종류 0 분기 | 퇴각 목적지 선택, `2EC570` 인수 4개의 뜻 | P1 | S | func 61C90, func 2EC570 | 인수표 | functions.md 3.5 | 완료(2026-11-25) |

### U. 부대 판단 (묶음 D)

| ID | 주소 | 지금 아는 것 (근거) | 모르는 것 (질문) | 우선 | 난이도 | 권장 도구 | 완료 조건 | 기록 위치 | 상태 |
|---|---|---|---|---|---|---|---|---|---|
| U01 | `1F100`, `1FF40`/`CD5F0`, `1FFC0`, `1FE80`/`C5AC0`, `1FEE0`/`C9680`, `1F760`/`B6230`, `200A0`, `1F2A0`, `1F1A0` | 부대 판단표 10노드. 비트 `+0x1F0` 대응만 확정(ai/roles.md 7절) | 각 계획 함수의 대상 선정 규칙(「유리한 위치」의 기준, 인접 명승·지역 중심 점령 조건, 수리 조건) | P0 | M | func 각각 | 노드별 조건·결과 한 단락 | ai/roles.md 7절 | 완료(정적, 2026-11-25 3차: `C5AC0` 3단계 정렬 = 거리 오름차순 → 가중치 내림차순(안정 정렬 `96DE0`·`96F30`), 칸은 `23EF0`로 내 칸에서 가까운 순. `9C170`은 늘 1을 돌려줌 — roles.md 7-1절) |
| U02 | `D1760`, `C1D10` | 병참 절단: 감지 반경, 후보 조건, 「사슬이 가장 짧아지는 대상」(ai/roles.md 7절) | `C1D10`의 평가식 전체, 차단 칸을 고르는 식, 경유점 5등분 규칙의 정확한 코드 | P0 | M | func D1760, func C1D10 | 식 전체 | ai/roles.md 7절 | 완료(2026-11-25, 지휘 세션) — C1D10 전체(작업자)+D1760 비교 기준·마무리 바이트 확정. 7-3절 |
| U03 | `20040`/`CED10` | 병참 회복: 회복 칸으로 이동 | 회복 칸 선정 규칙 | P0 | S | func CED10 | 식 | ai/roles.md 7절 | 완료(2026-11-25, 지휘 세션) — CED10 식·BE260 구조(작업자)+185710 인수 모양 바이트 확정. 7-2절 |
| U04 | 부대 `+0x1F0`, `+0x1F4`, `+0x1F8` | 행동 표시 비트, 병참 절단 대상 | 지우는 시점, `+0x1F8`의 뜻, 읽는 곳 전수 | P1 | S | grep `0x1f0`, func 1F160 | 수명 표 | structs.md 부대 | 정적 완료(2026-11-25: 수명 표는 ai/roles.md 7-4절에 기록, structs.md 반영은 묶음 F) |
| U05 | 화계·위보 노드(`CCommandExecutionFireStrategy`, `FakeNews`, 해소) | 조건 137 등 일부(functions.md 2.15) | 실행 조건과 대상 선정 | P2 | M | ai/node_kinds.md에서 RVA, func | 한 단락씩 | ai/roles.md 7절 | 완료(정적, 2026-11-25 3·4차: `CF150` 위보 해소 = 위보에 걸린 같은 세력 부대(N27 반경 7·조건 138 sel 3, 4차 확인)가 함정 칸으로 갈 때 더 빠른 부대가 길목으로 감, `BB3C0` = 함정 효과 범위, 화염 회피 `99140`·`9AFB0` 골격 — roles.md 7-5. 임계 통과 빈도는 X09) |
| U06 | 전투 중 전법 사용 판단 | 부대 트리 밖 EXE 코드, 미해결(ai/roles.md 7절) | 어느 함수가 언제 전법을 고르는가 | P2 | L | callers 176300, rules_combat.md 전법 절 | 진입 함수 확정 | rules_combat.md | 완료(정적, 2026-11-25: 교전 6단계 `170D80` → `17E690` 자동 허가(컴퓨터 세력은 항상) → `173DD0` 선택. 플레이어 지시는 `17ACB0` → `17B920` → `173D00` → `174F40` — roles.md 984행) |

### W. 판단표 밖 명령 작성자 (묶음 E)

| ID | 주소 | 지금 아는 것 (근거) | 모르는 것 (질문) | 우선 | 난이도 | 권장 도구 | 완료 조건 | 기록 위치 | 상태 |
|---|---|---|---|---|---|---|---|---|---|
| W01 | `273AC0` (약 10KB) | 목표 검증·정정, 접근 옵션 2일 때 3칸 자동 교전, 사후명령(ai/roles.md 6-4절 5항) | 목표를 정정·취소하는 조건 전부, 퇴각으로 바꾸는 조건, `2ECF00` 4자리·`303EA0` 6자리·`2EC570` 1자리 각각의 분기 조건 | P0 | L(정적이지만 큼. 검증 단계 필요) | decomp_cache get 273AC0, func 273AC0 | 「이 (행동, 목표 종류) 쌍이면 건드리지 않는다」 표 | functions.md 3.5, ai/roles.md 6-4절 | 완료(정적, 2026-11-25 2차: 행동 10·0x10 분기, `232D80` = 상태 게이지 상한·임시 목표 해제, `+0x13C` = `84BC8` 표 색인 — ai/roles.md 6-4a. 빈도는 X02 로그) |
| W02 | `273100`, `276250` | `273AC0` 호출자. `276250`은 날짜 처리에서 불림(`44E736`) | 호출 주기와 대상 부대 범위. `273100`은 언제 불리는가 | P0 | S | func 273100, func 276250, callers 273100 | 주기표 | functions.md 3.1/3.5 | 완료(정적, 2026-11-25 2차: `273100` 인수 p3 거점·p4 관계 감소 생략·p5 옛 세력 처리 생략·p6 안 씀·p7 플레이어 알림 — functions.md W02 줄) |
| W03 | `2A2C90`, `2A3470`, `2A2F60` | 명령 끝 처리 → `2EC570`·`2FFB00`·`306AF0`(functions.md 3.5) | 「명령이 끝났다」 판정 조건과 사후명령별 분기 | P0 | M | func 각각, callers | 분기표 | functions.md 3.5 | 완료(정적; 「끝났다」 판정 조건은 W01 6-4a로 닫힘, 빈도는 X02 로그) |
| W04 | `2FFB00`, `304090`, `2E56C0`, `2EF910`, `306AF0` | 부대 목표·경유점을 쓰는 함수(functions.md 3.6). 일부 역할 미상 | 각 함수의 역할, 호출자, 컴퓨터 부대에도 적용되는가 | P0 | M | func, callers 각각 | 한 줄 역할표 | functions.md 3.5/3.6 | 완료(정적, 2026-11-25 3차: `304090` 진입 조건 전부와 `2B39E0` = 같은 지역 안 점유 가능·적대 칸을 고리 1~6겹으로 최대 5개 모아 가장 가까운 칸, 없으면 지역 전체에서 거리→경로→번호 순. 행동 0xE = 점령(공식 이름) — functions.md W04 줄) |
| W05 | `2903E0`, `2B76B0` | 자동 교전: 주변 적 모으기 → 교전(추격 목표 `+0x3C` 직접 씀) | 대상 우선순위, 반경, 추격 해제 조건 | P1 | S | func 2903E0, func 2B76B0 | 식 | functions.md 3.5 | 정적 완료(2026-11-25; 정렬 규칙 4~7 가설, 추격 해제 일부는 W01, X02 로그 대기) |
| W06 | `303EA0`, `303590` | 순 도중 다음 경유점까지 길 다시 찾기. 호출자 15곳 | 다시 찾는 조건(막힘·도착·매일?), 인수 2·3의 뜻 | P1 | S | func 303EA0, func 303590 | 조건표 | rules_movement.md 9절 | 완료(2026-11-25; 303EA0 작업자 + 303590 (a)·(c) 지휘 세션 검토, rules_movement.md 9절) |
| W07 | `258EF0`, `48DB90`, `734CE0`, `4AAE90`, `7F7380`, `5F3D0` | 퇴각·행동을 쓰는 함수. 역할 미상(UI·이벤트로 추정) | 분류만: AI / UI / 이벤트 / 규칙 | P1 | S(묶음) | callers, xref 각각 | 분류표 | functions.md 3.6 | 완료(2026-11-25; 48DB90·4AAE90·734CE0 분류는 가설) |
| W08 | `99A40`, `99140`, `9AFB0`, `9C170`, `9CC90`, `A0E40`, `A1930`, `A1EE0`, `A3D90`, `9FAD0`, `98290` | `2ECEA0`/`2F05A0`/`185710`/`2B2550` 호출자. 9xxxx~Axxxx대 계획 함수로 보임 | 각 함수의 역할과 호출 노드 | P1 | M | func, callers 각각 | 한 줄 역할표 | functions.md 3.6 | 일부(2026-11-25 3차: `99A40` 골격(위협 `A0E40`, 차단 반경 2·투석대 3, 길 없으면 거점 퇴각 0xB/0xC), `99140`·`9AFB0` 화염 회피 골격(roles.md 7-5). 남음: `9CC90`·`A1930`·`A1EE0` 본문 — 부대 단위 회피, 낮은 우선) |
| W09 | `2F03D0` | (부대, 종류, 값): 0 = 접근 옵션, 1 = 자주 퇴각, 3 = 사후명령(디컴파일 추정) | 종류 전체와 호출자(출진 뒤 옵션을 바꾸는 원작 경로가 있는가) | P1 | S | func 2F03D0, callers 2F03D0 | 종류표 | functions.md 3.5 | 완료(정적, 2026-11-25 3차: 개성 id 1 저돌·2 소심·3 공명 확정, `2F03D0` 종류 4 = 수송 뒤 무장 귀환(읽는 곳 `2A0CF0` → `2ECA90`) — functions.md·roles.md) |

### S. 구조체 (묶음 F)

| ID | 주소 | 지금 아는 것 (근거) | 모르는 것 (질문) | 우선 | 난이도 | 권장 도구 | 완료 조건 | 기록 위치 | 상태 |
|---|---|---|---|---|---|---|---|---|---|
| S01 | 부대 구조체 명령 필드 | `+0x37` 행동, `+0x38/+0x3A` 목표, `+0x2C..+0x34` 경유점, `+0x40`, `+0x41`, `+0x140..` 보류 명령 확인. `+0x25`, `+0x26` 비트, `+0x3C/+0x3E`, `+0x42/+0x44/+0x46`, `+0x48`, `+0x56`, `+0x13E`는 부분 해석 | 미확정 필드의 뜻과 작성자. 행동 값 0~0x11 전체표, 목표 종류 값 전체표 | P0 | M | structs.md 부대 절 대조, grep 필드 오프셋, func 611C0 | 필드표·값표 완성(각 칸에 근거 주소) | structs.md 부대 | 완료(정적, 2026-11-25 3차: 행동 0~0x11 공식 이름 `30CE20`(msgdata_exce 259~276) — 9 보수, 10 철거, 0xD 대기, 0xE 점령, 0xF 강행, 0x10 화계로 정정. 사후명령 `30CEA0`. structs.md 3.11) |
| S02 | 군세 구조체 `+0x10..+0x8F` | `+0x14` 종류, `+0x16` 목표, `+0x18` 작업 목록, `+0x38` 재판단 | 나머지 필드. 종류 값 0~23 전체표 | P0 | M | structs.md 대조, func 365A0/6F070/2DB610 | 필드표·종류표 | structs.md 군세, ai/rulebase.md 4절 | 완료(정적, 2026-11-25 3차: `+0x2E` 추가, `+0x10`·`+0x12`·`+0x2E`는 초기화·저장만 하고 판단 경로에서 안 씀(의미 미해결, 우선순위 낮음). 군세 소속 군단 = 첫 구성원 무장 `+0xE0`(`22D6F0`), vtable `13A9958` — structs.md 3.12) |
| S03 | 군단 구조체 | `+0x10` 세력, `+0x15` 행동설정, `+0x17` 위임방침, `+0x18/+0x19` 위임 목표, `+0x1B` 비트(0x10 수송, 0x08 공격), `+0x2A` 다시 돌리기 | `+0x1B` 비트 전체, `+0x2A` 작성자, 그 밖의 판단 관련 필드 | P0 | S | func 36D00, grep `+ 0x2a) =` | 필드표 | structs.md 군단 | 완료(정적, 2026-11-25 3차: 화면 이름 대조 — `+0x1A` 중시항목, `+0x20..22` 물자사용(0 표준·1 적음·2 많음), `+0x24` 군단군정, `+0x28` bit8 군정사용·bit0~7 사용허가임무, `+0x1B` 항목 1 자발적 공격·2 물자수송·3 등용(판단표 근거), `+0x1C` 신설허가건물(코드 확정: `2AB90` 건설 단계, 2026-11-25 3차). 남음: 사용허가임무 비트별 이름·중시 값별 이름 — structs.md 3.10) |
| S04 | 출진 명령 `unsigned[26]` | 칸 대부분 확인(ai/roles.md 6-3절). [1], [5..7] 미기재 | 빈 칸의 뜻 | P1 | S | func 2D4C80 | 26칸 표 | ai/roles.md 6-3절 | 완료(2026-11-25, 기록은 지휘 세션 지시로 structs.md 3.26절. [22] +0x44 읽기만 미해결) |

### N. 노드 종류 묶음 (묶음 G)

| ID | 주소 | 지금 아는 것 (근거) | 모르는 것 (질문) | 우선 | 난이도 | 권장 도구 | 완료 조건 | 기록 위치 | 상태 |
|---|---|---|---|---|---|---|---|---|---|
| N01 | 이름만 있는 군사 관련 노드(부록 A의 「군사」 표시, 위 D·G·U 항목에서 안 다룬 것) | RTTI 이름과 실행 RVA만(ai/node_kinds.md) | 노드마다 인수와 하는 일 한 줄 | P1 | M | func 각각, ai/pseudo_*에서 쓰임새 확인 | 부록 A의 「군사」 표시 전부 한 줄 설명 | ai/node_kinds.md 비고 칸 | 완료(2026-11-25 3차: 가설 5종 정리 — `3A200` 골격(위협 거점 기점 규칙), `7AC40` = 플레이어 대상 동맹 공격 요청의 대가 검사, `32D90`은 D12로, `6D310` 전 항목, `29A90` 정렬 키 7개 — node_kinds.md N01 절. 남음: `3A200` 경로 뒤 고르기) |
| N02 | 정보 조회 항목 2차 판독분 61쌍 397노드 | 문맥 해석(ai/unresolved.md 3-2절) | getter switch case와 필드 오프셋으로 확정 | P1 | M | func 8F810/8B190/88780/8CAE0/871D0/86720 | 항목마다 확정/추정 재표시 | ai/unresolved.md 3절 | 완료(2026-11-25 3차: 거점정보 2·40·41·43, 군단정보 19·20, 세력정보 38, 하위 함수 `2D9530`·`2A26B0`·`6D9C90`, `26D660` 모드별 가중치(4차: 관계 거름 = 세력1 군주 **혐오** 목록 `22D280`; 무장정보 28·29·조건 47·48의 친애·혐오 이름 뒤바뀜 정정) — ai/unresolved.md 3-4절. 남음: 세력 26 오프셋·무장 36 이름·명승 6 곱 세부(군사 밖)) |
| N03 | 순수 추정 조건 16종 | ai/conditions.md | 조건 함수 본문으로 확정 | P1 | M | ai/conditions.md의 RVA, func | 추정 → 확정 또는 미해결 | ai/conditions.md | 완료(2026-11-25 3차: 충돌 6종(80·112·124·126·132·134) 표 행 정정, 78 판독, 4 원소 = 경계군세, 64 사용처 7곳(새 공격 목표 요구 전투력 차감), 133 v = 거점, 132 반환 확인 — ai/conditions.md. 남음: 32·81·131·140 표 행 확신도 표기, 4차 조건 47·48 이름 정정(친애·혐오) 뒤 사용처 N6977·N7042·N8526 문맥 재판독) |
| N04 | 세력 판단표 246노드 | 공략·친선 대상 선정, 방침(ai/roles.md 1절). `56A40` CForceSetPurpose | 공략 대상 점수식, 방침이 군단 판단에 전달되는 경로 | P1 | M | origlib 판단표 읽기, ai/pseudo_세력.txt, func 56A40 | 선정 식 한 단락 | ai/roles.md 1절 | 완료(2026-11-25; 코드 수준, 항목5·항목8·성향14 누적은 unresolved.md와 충돌/가설로 roles.md 1-1절에 표시) |
| N05 | 이름만 있는 내정·인사·외교 노드(부록 A의 「내정·기타」 표시 전부) | RTTI 이름과 실행 RVA만 | 노드마다 한 줄 | P2 | M | func 각각 | 한 줄 설명 | ai/node_kinds.md 비고 칸 | 이름 수준(본문 미판독, 2026-11-25: 99종 한 줄 — node_kinds.md N05 절. 범용·내정·인사·외교·계략 노드라 군사 판단 밖. 예외로 `5D760` CCallScriptNode(param_s.bin 수식 n번 계산)·`7C680` 위임목표조회는 4차에 코드 확정) |
| N06 | 판단표에 없는 RTTI 클래스 51개 | 목록은 있음(ai/node_kinds.md 끝 절). 본문 미판독 | 기본판 `bt.bin`에서 쓰이는가. 직접 호출자가 있는가(있으면 판단표 밖 경로로 쓰임) | P1 | S | origlib 판단표 읽기(기본판), callers 각각 | 클래스별 사용 여부 표 | ai/node_kinds.md | 완료(2026-11-25; 50개 미사용·CLoopListElementNode는 반복 노드로 사용 중(51→50 정정), CJuicyLeafNode는 추상 기반) |

### R. 규칙 (묶음 H)

| ID | 주소 | 지금 아는 것 (근거) | 모르는 것 (질문) | 우선 | 난이도 | 권장 도구 | 완료 조건 | 기록 위치 | 상태 |
|---|---|---|---|---|---|---|---|---|---|
| R01 | 포위점령 | 대도서관에 규칙 절 없음. 칠하기 단일 입구 `186E60`, 호출자 표는 functions.md 3.4 | 한 번에 여러 칸 소유가 바뀌는 경로와 조건(둘러싸임 판정, 대상 칸, 설정 옵션 위치) | P0 | M (+X05) | functions.md 3.4의 호출자 각각 func, str 「포위」 관련 설정 문자열, 설정 객체 `3EC1A0` 옵션 표 | 규칙을 조건·효과로 적고 X05 로그와 일치 | rules_movement.md 10절 | 정적 완료(2026-11-25; 작업자 구조 + 지휘 세션 42C0F0·42D1D0 극성 확정, 10.1절). 남음: +0x38 bit 0x40 뜻·local_170 정체, X05 로그 대기 |
| R02 | 인접 지역 효과 `2B2A90` | 배수 = 1 + 점령률 합 x 4 / 10000. 특정 개성이면 1.0(개성 종류 미확인) | 예외 개성 번호, 「이웃 지역」의 정확한 범위 | P1 | S | func 2B2A90 | 개성 번호와 범위 | rules_combat.md | 완료(2026-11-25) |
| R03 | 저지 상태의 이동 정지 | 추정(rules_movement.md 7절) | 코드로 확정 | P1 | S | func 2DB9A0, grep `+ 0x24)` | 확정/기각 | rules_movement.md 7절 | 완료(2026-11-25) |
| R04 | `2AE3E0` | 건축물 최대 내구 계산(세력, 종류 정의) | 식 | P2 | S | func 2AE3E0 | 식 | rules_domestic.md 시설 절 | 완료(정적, 2026-11-25 3차: `1911C0` 벡터 분기 = 진형 `2B3860`과 같은 객체별 덮어쓰기 표 꼴(필드 9 = 내구). 채움 여부는 X11) |

## 3. 실게임 로그가 필요한 항목 (구현은 이 목록의 범위 밖)

정적 조사로 답을 만든 뒤, 지휘 세션이 진단 빌드 한 판에 아래 로그 포인트를 모아 넣고 사용자가 데모를 돌린다. 작업자는 「무엇을 찍어야 답이 나오는가」까지만 정리한다.

| ID | 주제 | 필요한 로그 포인트 | 관련 항목 | 상태 |
|---|---|---|---|---|
| X01 | 판단 주기 | 세력·날짜별 `4403E0`·`440B30`·`B6730`·`D4E20`·`D4D00` 호출 수, 스레드 id | T02 | 실측 완료(2026-11-25 기록, roles.md 6-7 1항): 4403E0 순마다 세력마다 새 스레드, 한 스레드 안 순서 4403E0→B6730(군단마다)→군세마다 D4E20·CE7E0·B0EA0→부대마다 D4D00·C7E50(·C70F0)→B2D30 |
| X02 | 판단표 밖 작성자 | 순 시작/판단 직후/다음 순 시작의 부대 (행동, 목표 종류, 목표, 경유점 5칸) 비교. 기존 ai_trace의 `between` 행을 호출자 주소(복귀 주소)와 함께 | W01~W08, G12 | 1차 완료(2026-11-25, 지휘 세션, 기존 11-10 원작만 기록 결정일 46순≈15개월, 플레이어 명령 0회인 관전·위임 기록 — roles.md 6-6 표: 행동 쓰기 판단표 밖 0, 목표·퇴각·경유점의 판단표 밖 작성자와 횟수, 꼬리 점프 주의). 남음: 직접 쓰기 필드·감싸지 않은 함수·플레이어 명령이 있는 기록(새 관찰). 2차: 2차 실측(roles.md 6-7 3·4항): 행동 쓰기 판단표 밖은 플레이어 UI뿐, 경유점은 B6B00이 판단표 밖에서 4,265회, CE7E0·9FAD0 미발동(플레이어 부대 근접 저장 필요) |
| X03 | 출진 거절 뒤 흐름 | `1EDC30`이 null을 돌려준 호출 자리와 그 뒤 같은 군단 판단에서 실행된 명령 노드 목록 | D02 | 1차(2026-11-25, 기존 11-10 기록 46순: 1EDC30 종료 465회 중 null 0회 — 그 기간 출진 거절 없음). 거절 뒤 흐름은 거절이 나는 저장으로 새 관찰 필요. 2차: 2차: 1EDC30 270회 중 거절 0 — 거절 나는 저장 필요. 3차(11-25, `trace_original_20261125_122836`): 150회 중 null 0회 — 여전히 미관찰 |
| X04 | 노드 상태 수명 | `B27D70`이 돌려준 주소와 내용이 순을 넘어 같은지, 불러오기 뒤 값 | T04 | 정적 답(2026-11-25 3차): 군세 저장 `23CA60`이 판단표 데이터 번호가 같으면 노드 상태를 `223F20`으로 되살림 → 요격 도중 저장·불러오기도 상태가 이어짐. 실측(6-7 6항)은 요격 중 저장 사례 없음 |
| X05 | 포위점령 | 한 호출에서 소유가 바뀐 칸 수가 많은 `186E60` 호출 묶음의 복귀 주소, 날짜, 지역 | R01 | 실측(6-7 7항): 포위점령 사슬 42E5A0←42A450←42FDC0←44ECD0(복귀 42F574) 확정, 한 번에 최대 570칸 |
| X06 | 실행 순서 | 군단 판단 한 번 안에서 명령 노드(출진·내정) 실행 순서 | T07 | 실측(6-7 8항): 출진 계열 순서 Departure→FrontFootholdTransport→Transport→FootholdAttack→AreaOccupy/AutoPaintDefense |
| X07 | 요격 비율 | 요격 출진이 나간/안 나간 순의 적·아군 병력과 거리 | D06 | 1차 실측(6-7 9항): 결과 3이 순을 넘어 이어지다 1/2로 끝남. 병력·거리 비율은 상태 필드 미판독으로 미정. 3차(194년 유도 시험, roles 6-7 11항): 관우가 새 요격 군세로 출진해 플레이어 하후연 1부대를 처치. 같은 군세의 `CE7E0`은 0(`9FAD0` 전에서 탈락) — 외톨이 기습은 미발동 |
| X08 | 재현성 | 같은 세이브를 두 번 불러 첫 순의 명령 노드 목록이 같은지 | (설계 문서 A.6) | 실측(6-7 10항): 첫 순 판단·컴퓨터 쓰기 276회가 순서까지 같고 군세 번호만 1 밀림. 둘째 순 차이는 A에서만 플레이어가 6부대씩 출진한 영향 |
| X09 | 화계·위보·위보 해소 빈도 | 부대 판단표 N15·N34·N69·N92 노드 결과(1/2)와 성공 확률 변수·대상 칸, `1F2A0`·`1F1D0`·`20100` 실행 수 | U05 | 대기 |
| X10 | 실행 중 읽히는 상수 | 게임 시작 1회 덤프: `141A4B9B4`·`9C0`·`9C8`·`9D4`(군단 군정 등급), `141A4B3B8`~`3D8`(세력 등급별 군정 상한), `141A4AFD8`·`AFE4`·`AFFC`·`B008`(군세·세력 정보 성향 보정), `BB3C0()`(위보 해소 거리), `232D80(2)`(상태 게이지 상한), 경계 성향 상수 150 | N01·N02·U05·W01 | 정적 값 확보(2026-11-25 4차: EXE 초기값 — 군정 등급 `141A4B9B4`=100·문턱 `9C0`/`9C8`/`9D4`=25/50/75, 상한 `141A4B3B8`~`3D8`=5만/10만/15만/20만, 성향 보정 `141A4AFD8`·`AFE4`·`AFFC`·`B008`=150, 상태 게이지 상한 `141A4B0BC`=120. 직접 쓰기 xref 없음(12바이트 간격 표 모양이라 일괄 로더 가능성은 남음). `BB3C0`은 상수가 아니라 시설 효과 범위(코드). 남음: 실게임 1회 덤프로 값 일치 확인(필수)) |
| X11 | 정의 덮어쓰기 표 | 시설 정의(`world+0x73958`) `+0x50..+0x58`·진형 `+0xA8..+0xB0` 벡터 길이(0이면 원작은 기본값만 씀) | R04 | 대기 |
| X12 | 도시 위협 평가 | 순 시작 `CF840` 뒤 도시별 `+0xA8`(위협 거점)·`+0xB0`(진입 지역)과 같은 순 토석벽·시설 건설 칸(`7CB80`·`3A200` 출력) | N01·N02 | 대기 |
| X13 | 우방 판정 | `26D660` 모드 0~3 결과(세력 쌍별)와 군단정보 19 결과 목록 | N02 | 대기(세이브의 군주 적성·동맹 바이트로 정적 계산도 가능) |

- 기존 도구: 원작 AI 추적 `[diagnostics] ai_trace`(노드 284개 호출 전후의 부대·군세 필드 변화, 판단표 밖 변화는 `between`). 설명 `AI_TacticsMod/docs/AI_TRACE.md`. X02·X06은 이 기록에 호출자 주소만 더하면 된다.
- 과거 기록: `AI_TacticsMod/data/ai_trace/trace_original_20261110_172820.csv`(원작 데모 47순). 새 로그 없이 답할 수 있는 항목(X06 일부, G05 호출 수)은 이 파일을 먼저 본다.

## 4. 추가 항목 (조사 중 발견)

| ID | 주소 | 발견한 곳 | 질문 | 우선 | 난이도 | 상태 |
|---|---|---|---|---|---|---|
| (없음) | | | | | | |

## 부록 A. 실행 함수가 대도서관 본문에 설명되지 않은 노드 종류 (이름만 있음)

`ai/node_kinds.md`의 232종 가운데, 실행 RVA가 `ai/node_kinds.md`·판단표 의사코드 밖의 대도서관 문서에 한 번도 나오지 않는 것을 기계적으로 뽑았다(2026-11-25, 158종). 숫자는 세력/군단/군세/부대 판단표에서 쓰인 노드 수. 「군사」 표시는 이름으로 고른 것이라 빠짐·넘침이 있을 수 있다.

| 클래스 | 실행 RVA | 세력 | 군단 | 군세 | 부대 | 구분 |
|---|---|---|---|---|---|---|
| CListAddFootholdUniqueNode | `81D30` | 0 | 32 | 0 | 0 | 군사 |
| CListAddFootholdNode | `81BF0` | 1 | 30 | 0 | 0 | 군사 |
| CMiscSetFootholdEvaluationNode | `6EFD0` | 0 | 29 | 0 | 0 | 군사 |
| CListAddArmyUniqueNode | `81550` | 0 | 23 | 0 | 0 | 군사 |
| CGetHexAroundFightingStrengthNode | `7EF50` | 0 | 14 | 1 | 3 | 군사 |
| CListAddArmyNode | `81420` | 0 | 15 | 0 | 2 | 군사 |
| CSetFormationEvaluationNode | `6EFD0` | 0 | 14 | 0 | 0 | 군사 |
| CSelectPersonTacticsNode | `85BE0` | 0 | 14 | 0 | 0 | 군사 |
| CCommandExecutionBuildingDestructionNode | `52EC0` | 0 | 12 | 0 | 0 | 군사 |
| CVariableGetCautionArmyInfoNode | `88140` | 0 | 11 | 0 | 0 | 군사 |
| CListAddHexNode | `82170` | 0 | 9 | 0 | 2 | 군사 |
| CListAddUniqueCautionTroopsNode | `831A0` | 0 | 9 | 0 | 0 | 군사 |
| CSetCautionTroopsEvaluationNode | `6EFD0` | 0 | 9 | 0 | 0 | 군사 |
| CArmySetArmyActionNode | `61B10` | 0 | 0 | 8 | 0 | 군사 |
| CGetMyselfTroopsNode | `6E760` | 0 | 0 | 7 | 0 | 군사 |
| CCautionArmyAddUniqueNode | `283F0` | 0 | 6 | 0 | 0 | 군사 |
| CCommandTransportDepatureNode | `32D90` | 0 | 6 | 0 | 0 | 군사 |
| CGetPersonFormationParamNode | `7F5E0` | 0 | 6 | 0 | 0 | 군사 |
| CGetArroundEnemyListNode | `7BA50` | 0 | 3 | 0 | 3 | 군사 |
| CGetMyselfTroopsInfoNode | `6D310` | 0 | 0 | 5 | 0 | 군사 |
| CGetBuildingDestructionDataNode | `370D0` | 0 | 4 | 0 | 0 | 군사 |
| CListAddHexUniqueNode | `822B0` | 0 | 3 | 1 | 0 | 군사 |
| CGetAllFootholdNeedFoodNode | `7B450` | 0 | 3 | 0 | 0 | 군사 |
| CCGetAllFootholdNeedMoneyNode | `7B590` | 0 | 3 | 0 | 0 | 군사 |
| CCautionTroopsListAddUniqueNode | `29190` | 0 | 3 | 0 | 0 | 군사 |
| CGetSpecifedStrategyDistrictTroopsNode | `3DDB0` | 0 | 3 | 0 | 0 | 군사 |
| CListAddTroopsUniqueNode | `83020` | 0 | 3 | 0 | 0 | 군사 |
| CRemoveNoInterceptPersonNode | `85810` | 0 | 3 | 0 | 0 | 군사 |
| CGetFormationNode | `7EEE0` | 0 | 3 | 0 | 0 | 군사 |
| CCautionTroopsUpdateStatusNode | `29B40` | 0 | 3 | 0 | 0 | 군사 |
| CGetTransportSoldierNode | `804F0` | 0 | 3 | 0 | 0 | 군사 |
| CGetUserArmyListNode | `80560` | 0 | 3 | 0 | 0 | 군사 |
| CCommandAutoPaintDefenseDepartureNode | `2CBC0` | 0 | 3 | 0 | 0 | 군사 |
| CGetSpecifiedArmyFlagArmyListNode | `7FC10` | 0 | 3 | 0 | 0 | 군사 |
| CCautionTroopsListRemoveNullUnit | `29390` | 0 | 2 | 0 | 0 | 군사 |
| CListAddCautionTroopsNode | `816D0` | 0 | 2 | 0 | 0 | 군사 |
| CListRemoveCautionTroopsNode | `84BC0` | 0 | 2 | 0 | 0 | 군사 |
| CCautionTroopsClearNode | `28CC0` | 0 | 2 | 0 | 0 | 군사 |
| CCautionTroopsSortNode | `29A90` | 0 | 2 | 0 | 0 | 군사 |
| CAttackRequestSuccessConditionNode | `7AC40` | 0 | 2 | 0 | 0 | 군사 |
| CCommandExecutionAttackRequestNode | `52CA0` | 0 | 2 | 0 | 0 | 군사 |
| CGetFacilityCandidateHexListNode | `3A200` | 0 | 2 | 0 | 0 | 군사 |
| CListAddPossibleFacilityNode | `828A0` | 0 | 2 | 0 | 0 | 군사 |
| CCommandExecutionDualDestructionNode | `53270` | 0 | 2 | 0 | 0 | 군사 |
| CSetRelayHexListNode | `6EE30` | 0 | 0 | 2 | 0 | 군사 |
| CMiscSetHexEvaluationNode | `85580` | 0 | 0 | 0 | 2 | 군사 |
| CListAddTacticsBookNode | `82C70` | 1 | 0 | 0 | 0 | 군사 |
| CSetTacticsBookEvaluationNode | `6EFD0` | 1 | 0 | 0 | 0 | 군사 |
| CCautionTroopsRemoveNode | `29990` | 0 | 1 | 0 | 0 | 군사 |
| CSetCautionTroopsVirtualTargetFootholdNode | `85F70` | 0 | 1 | 0 | 0 | 군사 |
| CCautionTroopsListAddNode | `28D20` | 0 | 1 | 0 | 0 | 군사 |
| CGetAdvantageOwnFootholdNode | `7B1B0` | 0 | 1 | 0 | 0 | 군사 |
| CListRemoveFootholdNode | `84BC0` | 0 | 1 | 0 | 0 | 군사 |
| CExecuteAutoPaintDefenseNode | `69240` | 0 | 0 | 1 | 0 | 군사 |
| CTroopsOrderDesutructionFacilityNode | `6F5F0` | 0 | 0 | 1 | 0 | 군사 |
| CArmySetRetreatNode | `61C90` | 0 | 0 | 1 | 0 | 군사 |
| CGetMyselfArmyNode | `1FE00` | 0 | 0 | 0 | 1 | 군사 |
| CClearRelayHexNode | `1F1A0` | 0 | 0 | 0 | 1 | 군사 |
| CGetAttackTargetFootholdNode | `1FAA0` | 0 | 0 | 0 | 1 | 군사 |
| CVariableMultiValueNode | `92130` | 4 | 228 | 0 | 1 | 내정·기타 |
| CListGetItemByIndex | `83DE0` | 4 | 215 | 0 | 4 | 내정·기타 |
| CListSortEvaluationNode | `84CB0` | 4 | 214 | 0 | 2 | 내정·기타 |
| CVariableDivideValueNode | `86540` | 3 | 212 | 0 | 1 | 내정·기타 |
| CVariablePlusVariableNode | `922F0` | 1 | 157 | 1 | 1 | 내정·기타 |
| CListAddPersonNode | `825F0` | 1 | 141 | 0 | 0 | 내정·기타 |
| CVariableGetListLengthNode | `8EF60` | 3 | 121 | 2 | 4 | 내정·기타 |
| CGetMyselfDistrictNode | `3DB40` | 0 | 124 | 0 | 0 | 내정·기타 |
| CVariableMinusVariableNode | `92080` | 4 | 117 | 0 | 0 | 내정·기타 |
| CMiscSetPersonEvaluationNode | `6EFD0` | 1 | 119 | 0 | 0 | 내정·기타 |
| CGetMyselfDistrictInfoNode | `3C330` | 0 | 107 | 3 | 0 | 내정·기타 |
| CVariableSetVariableSpecifiedTypeNode | `92990` | 2 | 103 | 4 | 0 | 내정·기타 |
| CVariableSetRandomNumberNode | `92870` | 1 | 98 | 0 | 0 | 내정·기타 |
| CListRemovePersonNode | `84BC0` | 0 | 96 | 0 | 0 | 내정·기타 |
| CVariableClearNode | `86480` | 0 | 78 | 1 | 0 | 내정·기타 |
| CGetMyselfForceInfoNode | `56BD0` | 12 | 62 | 0 | 0 | 내정·기타 |
| CVariableMultiVariableNode | `921C0` | 1 | 67 | 0 | 0 | 내정·기타 |
| CMiscBreakNode | `850D0` | 0 | 60 | 5 | 0 | 내정·기타 |
| CMiscLogNode | `85110` | 4 | 56 | 0 | 0 | 내정·기타 |
| CSetForceEvaluationNode | `85580` | 2 | 37 | 0 | 0 | 내정·기타 |
| CListAddForceNode | `81EB0` | 8 | 28 | 0 | 0 | 내정·기타 |
| CSpyHomeOfficerRemoveNode | `3EAA0` | 0 | 36 | 0 | 0 | 내정·기타 |
| CVariableMinusValueNode | `92000` | 1 | 33 | 0 | 0 | 내정·기타 |
| CListAddAreaUniqueNode | `812A0` | 0 | 31 | 2 | 0 | 내정·기타 |
| CGetMyselfForceNode | `58B40` | 5 | 23 | 0 | 0 | 내정·기타 |
| CVariableDivideVariableNode | `865D0` | 2 | 26 | 0 | 0 | 내정·기타 |
| CVariableGetDistanceNode | `886F0` | 0 | 24 | 1 | 1 | 내정·기타 |
| CMiscDummyNode | `85100` | 0 | 23 | 3 | 0 | 내정·기타 |
| CListAddAreaNode | `81160` | 0 | 24 | 0 | 0 | 내정·기타 |
| CGetForceFriendshipNode | `56AC0` | 0 | 24 | 0 | 0 | 내정·기타 |
| CVariableMinVariableNode | `91F40` | 0 | 23 | 0 | 0 | 내정·기타 |
| CVariableMaxValueNode | `91B50` | 0 | 21 | 0 | 0 | 내정·기타 |
| CSpyHomeOfficerSetNode | `3EBC0` | 0 | 18 | 0 | 0 | 내정·기타 |
| CListRemoveForceNode | `84BC0` | 0 | 18 | 0 | 0 | 내정·기타 |
| CCallScriptNode | `5D760` | 3 | 12 | 0 | 0 | 내정·기타 |
| CVariableMinValueNode | `91DF0` | 0 | 15 | 0 | 0 | 내정·기타 |
| CMiscSetAreaEvaluationNode | `85580` | 0 | 10 | 0 | 0 | 내정·기타 |
| CVariableGetForceFriendshipNode | `8CA00` | 0 | 10 | 0 | 0 | 내정·기타 |
| CGetDelegationTargetNode | `7C680` | 0 | 7 | 1 | 0 | 내정·기타 |
| CVariableMaxVariableNode | `91CA0` | 0 | 8 | 0 | 0 | 내정·기타 |
| CGetCompatibilityNode | `7C5B0` | 1 | 6 | 0 | 0 | 내정·기타 |
| CVariableCreateSpecifiedTypeNode | `864E0` | 0 | 5 | 2 | 0 | 내정·기타 |
| CGetSearchAreaNode | `7F990` | 0 | 6 | 0 | 0 | 내정·기타 |
| CGetSearchDataNode | `3DCD0` | 0 | 6 | 0 | 0 | 내정·기타 |
| CCommandExecutionSearchNode | `54AD0` | 0 | 6 | 0 | 0 | 내정·기타 |
| CGetTargetForcePrisonerListNode | `801D0` | 0 | 6 | 0 | 0 | 내정·기타 |
| CCommandExecutionMerchantNode | `2E410` | 0 | 6 | 0 | 0 | 내정·기타 |
| CGetExchangeConditionsNode | `7E930` | 0 | 6 | 0 | 0 | 내정·기타 |
| CRecruitOfficerRemoveNode | `3E6B0` | 0 | 6 | 0 | 0 | 내정·기타 |
| CListAddPersonUniqueNode | `82720` | 0 | 6 | 0 | 0 | 내정·기타 |
| CDomesticPriorityDevelopmentSelectNode | `7B0B0` | 0 | 6 | 0 | 0 | 내정·기타 |
| CDomesticOfficerSetNode | `36E80` | 0 | 6 | 0 | 0 | 내정·기타 |
| CDiplomacyPriorityConditionSelectNode | `7AFA0` | 0 | 6 | 0 | 0 | 내정·기타 |
| CGetDiplomacyConditionAreaNode | `7C850` | 0 | 5 | 0 | 0 | 내정·기타 |
| CGetAreaDistanceNode | `7B6D0` | 0 | 4 | 0 | 0 | 내정·기타 |
| CGetRemainAlliancePeriodNode | `7F780` | 0 | 4 | 0 | 0 | 내정·기타 |
| CAllianceSuccessConditionNode | `525C0` | 0 | 4 | 0 | 0 | 내정·기타 |
| CCommandExecutionAllianceNode | `52990` | 0 | 4 | 0 | 0 | 내정·기타 |
| CListAddForceUniqueNode | `81FF0` | 2 | 1 | 0 | 0 | 내정·기타 |
| CGetPlayerForceNode | `7F720` | 0 | 3 | 0 | 0 | 내정·기타 |
| CGetEmployDataNode | `39FF0` | 0 | 3 | 0 | 0 | 내정·기타 |
| CPrisonerReturnSuccessConditionNode | `85610` | 0 | 3 | 0 | 0 | 내정·기타 |
| CCCommandExecutionPrisonerReturnNode | `548D0` | 0 | 3 | 0 | 0 | 내정·기타 |
| CVariableMinVariableCalculationNode | `91E80` | 0 | 3 | 0 | 0 | 내정·기타 |
| CItemSelectNode | `80A10` | 0 | 3 | 0 | 0 | 내정·기타 |
| CGetTransactionDataNode | `3DF60` | 0 | 3 | 0 | 0 | 내정·기타 |
| CCommandExecutionAnnulNode | `52B60` | 0 | 3 | 0 | 0 | 내정·기타 |
| CGetAroundLandTypeNode | `7B7B0` | 0 | 3 | 0 | 0 | 내정·기타 |
| CGetOfficerCandidateNode | `7F4F0` | 0 | 3 | 0 | 0 | 내정·기타 |
| CTrainingOfficerRemoveNode | `3EEB0` | 0 | 3 | 0 | 0 | 내정·기타 |
| CCommandExecutionSpyAwayNode | `54BC0` | 0 | 3 | 0 | 0 | 내정·기타 |
| CCommandExecutionInspectNode | `2DCD0` | 0 | 3 | 0 | 0 | 내정·기타 |
| CTradePriorityCountrySelectNode | `860C0` | 0 | 3 | 0 | 0 | 내정·기타 |
| CGetTradeNeedFoodNode | `803D0` | 0 | 3 | 0 | 0 | 내정·기타 |
| CSetBehaviortreeRestartFlagNode | `85EC0` | 0 | 0 | 3 | 0 | 내정·기타 |
| CGoodwillSuccessConditionNode | `80730` | 0 | 2 | 0 | 0 | 내정·기타 |
| CCommandExecutionGoodwillNode | `53930` | 0 | 2 | 0 | 0 | 내정·기타 |
| CGetHiddenPoisonDataNode | `3C1F0` | 0 | 2 | 0 | 0 | 내정·기타 |
| CCCommandExecutionHiddenPoisonNode | `54110` | 0 | 2 | 0 | 0 | 내정·기타 |
| CGetEstrangeDataNode | `3A0C0` | 0 | 2 | 0 | 0 | 내정·기타 |
| CCCommandExecutionEstrangeNode | `533F0` | 0 | 2 | 0 | 0 | 내정·기타 |
| CGetPlacationDataNode | `3DB90` | 0 | 2 | 0 | 0 | 내정·기타 |
| CCCommandExecutionPlacationNode | `545D0` | 0 | 2 | 0 | 0 | 내정·기타 |
| CCommandExecutionRumorNode | `2F080` | 0 | 2 | 0 | 0 | 내정·기타 |
| CGetUnattendedhomeDataNode | `3E400` | 0 | 2 | 0 | 0 | 내정·기타 |
| CCommandExecutionUnattendedHomeNode | `54F50` | 0 | 2 | 0 | 0 | 내정·기타 |
| CGetFireStrategySuccessFireStrategyNode | `7EAC0` | 0 | 0 | 0 | 2 | 내정·기타 |
| CCommandExecutionFireStrategyNode | `1F2A0` | 0 | 0 | 0 | 2 | 내정·기타 |
| CCommandExecutionExpansionNode | `53790` | 1 | 0 | 0 | 0 | 내정·기타 |
| CCommandExecutionPostAutoNode | `54710` | 1 | 0 | 0 | 0 | 내정·기타 |
| CDistributeSpyPointNode | `550B0` | 1 | 0 | 0 | 0 | 내정·기타 |
| CCommandExecutionLearnNode | `54330` | 1 | 0 | 0 | 0 | 내정·기타 |
| CVariableGetFindItemIndexNode | `89FB0` | 0 | 1 | 0 | 0 | 내정·기타 |
| CGetNearCapitalNode | `1FE50` | 0 | 0 | 0 | 1 | 내정·기타 |
| CResolutionFakeNewsNode | `20100` | 0 | 0 | 0 | 1 | 내정·기타 |
| CGetFakeNewsSuccessProbabilityNode | `7E9E0` | 0 | 0 | 0 | 1 | 내정·기타 |
| CGetSpecifiedRangeTrapListNode | `80090` | 0 | 0 | 0 | 1 | 내정·기타 |
| CCommandExecutionFakeNewsNode | `1F1D0` | 0 | 0 | 0 | 1 | 내정·기타 |
| CRepairNeigoborObjectNode | `200A0` | 0 | 0 | 0 | 1 | 내정·기타 |

