# 시나리오 편집기 인계 (2026-12-28, 2026-12-29에 고침. 「시나리오 편집기」 세션을 닫으며)

받는 곳: 편집기를 이어서 고치는 세션. 설계는 `development/proposals/editor_ux_1227/DESIGN.md`(화면)와 `FORMATION.md`(진형)에 있다.

## 1. 지금 상태

- 공개판 v20에 든 것: 새 편집기 화면, 진형 설계(앞·옆·뒤, 상성, 새 진형 100개), 새 개성과 새 전법, 부대 모형 32종, 확대전장 11개의 새 묶음.
- 로컬 설치본: v18.8.7-local786(미서명, 메인 6a677576까지). 그 뒤의 것은 `development/CURRENT.md`를 본다.
- 메인에만 있고 local786과 v20에 없는 코드: `src/scenario_editor_ui.inl`(들어가는 한 줄 글은 말줄임 없이 그림), `src/scenario_editor_share.inl`(쓰는 얼굴 번호를 폴더로 셈), `src/scenario_editor_paste.inl`(시험만). 빨라질 뿐 하는 일은 같다. 다음 설치 때 `editor` 모듈로 들어간다.
- 작업 폴더 `AI_TacticsMod_wt_edui`와 `AI_TacticsMod_wt_formrules`는 지우지 않는다. 사용자가 할 일이 있다고 했다(2026-12-29).
- 확인됨과 설치됨의 구분은 `development/USER_REQUESTS.md`의 edui1227, edui1228, preset1227, model1227, traits1227 줄에 있다.

## 2. 남은 일

1. **땅 엔진(6단계)은 합치지 않는다.** 사용자가 2026-12-29에 「아 합치지마」라고 정했다. 사용자가 다시 말할 때만 합친다.
   - 하는 일: 편의 DLL이 없어도 편집기가 땅을 그리게 한다. 설치기에는 편의 DLL을 빼는 방법이 없어서 플레이어가 느끼는 것은 거의 없다.
   - 있는 곳: 가지 `wt/edassist` 4dbd823e(메인에 없는 커밋 23개). 작업 폴더는 지웠다. 가지 사본과 시험 기록은 `C:\SAN14Dev\작업폴더_보관_20261229\edassist`.
   - 이어서 할 때: 그 가지의 `development/proposals/editor_ux_1227/STANDALONE.md` 5-2절부터 읽는다(메인의 STANDALONE.md에는 5-2절의 뒷부분이 없다). 게임에서 볼 것도 그 절에 있다. 게임 없이 하는 검사는 통과했고 게임에서는 보지 않았다.
2. **확대전장 11개의 게임 확인**: 사용자가 결과를 말하면 `docs/PRESET1227_HANDOFF.md` 5절과 `docs/ROADS1228_HANDOFF.md` 4절의 목록과 견준다. 문서 6절의 것은 사용자가 말하지 않으면 바꾸지 않는다. 고치면 4절의 검사를 다시 돌린다.
3. **그 밖의 게임 확인**: `C:\SAN14Dev\게임확인_v19.1부터.md`의 「지금 볼 것」. 사용자가 결과를 말하면 그 문서와 `USER_REQUESTS.md`의 줄을 같은 턴에 고친다. 감시기는 사용자가 켜라고 할 때까지 켜지 않는다.
4. **나노바나나 3차 그림**: `development/proposals/editor_ux_1227/나노바나나_3차`에 주문서가 있다. 사용자가 그림을 넣으면 별표를 지우고(`clean_star.py`) 쓴다. 지금 아이콘은 코드로 그린 것이라 그림이 없어도 된다.
5. **얼굴 맞추기의 원작 창 표를 다시 만들기**(edui1227-16): 기다리던 UI 탐색기 커밋 d3e53cc0은 메인에 있다. `tools/editor_faces/record.py --write`로 만들면 표가 892줄에서 691줄로 달라진다(2026-12-29에 시험함, 넣지 않음). `tools/editor_faces/compare.py`로 아홉 창의 그림을 견준 뒤에 넣는다.

## 3. 알고 두기로 한 것

- 기동 약 150부터는 길 위에서 테두리가 실제보다 조금 넓다.
- 관문의 주인을 바꾼 뒤에는 관문 땅의 소속 성이 화면과 새 게임에서 다를 수 있다. 같은 세력의 성끼리만 그렇다.
- 도독이 있는 성은 군단을 먼저 바꿔야 지울 수 있다. 지도의 하나 남은 성은 지울 수 없다.
- 새 게임의 개성 차례는 새로 시작할 때만 맞춘다. 이미 있는 세이브의 차례는 그대로다.
- 확대전장 새 묶음을 엔진으로 여러 순 돌리는 시험은 하지 않았다. 새 성은 모드 훅이라 엔진의 그 길에 없다.

## 4. 시험을 돌리는 법

- 화면·입력: `check_feature.ps1 -Feature scenario-editor`.
- 공개판 조건의 원작 시험: `tools/build_release_lab.ps1`을 돌린 뒤 `python -X utf8 tools/original_bench.py --kind lab`.
- 옛 세이브가 새 전장 파일을 따라가는가: `tests/scenario_editor_fixture.cpp`를 `/DFOLLOW_FILES`로 컴파일하고 `<옛 파일> <새 파일>` 짝을 넘긴다.
