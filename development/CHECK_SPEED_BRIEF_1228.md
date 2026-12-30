# 검사 시간을 줄이는 설계 (읽기 전용 검토 요청)

너는 읽기만 한다. 파일을 고치지 않는다. 작업 폴더는 `AI_TacticsMod_wt_edui/`다. 답은 한국어로 쓴다.

## 문제
한 사람이 쓰는 노트북(논리 코어 16개, 메모리 여유 약 11 GB)에서 C++ 게임 모드를 개발한다. 사용자 말: 「이렇게는 앞으로 못해..」
편집기 소스 몇 줄을 고칠 때마다 공개 전 검사가 40분~1시간 걸린다. 오늘은 고치고 다시 도는 일을 세 번 했다.
한 시간 넘게 쓰고도, 시험 프로그램의 결함(튕김)이 20분 넘게 지난 뒤에야 드러났다.

## 잰 것 (2026-12-28)
- `scenario-editor` 경로 1,657초. 단계는 차례로: `tests/scenario_editor_build.ps1`(209초) → `tests/scenario_editor_panel_harness.ps1`(약 10분) → 같은 것 `-Public`(약 10분) → 나머지 둘.
- 화면 검사는 18부분을 하나씩 돌린다. Windows의 글자 그리기 잠금 때문이다: 한 쪽이 혼자 12.6초, 셋이 함께 85초(12-25). 오늘 다른 부분은 혼자 31초, 넷이 함께 78초.
- 오늘 부분별 끝난 시각의 차이: screen 0~2 각각 약 2분 12초, old 0~2 각각 약 25초, saving 2분 이상.
- 다른 큰 경로: split-module 432초, address-table 294초(혼자 20초), module-manifests 252초(혼자 4초대), terrain-render 160초, awards 136초, merit 120초. 함께 돌 때의 값이라 부풀어 있다.
- address-table의 「주소 찾기 250 ms 안」은 함께 돌면 306~377 ms로 떨어지고, 혼자 돌면 통과한다. 이 실패 하나가 187단계를 건너뛰게 했다.
- 공개 빌드 `tools/build_release.ps1`은 dll-split 경로와 DLL을 캐시 없이 처음부터 다시 돌린다.
- 캐시는 경로 단위다. 경로 안의 한 단계가 떨어지거나 파일 하나가 바뀌면 그 경로를 처음부터 돌린다.

## 볼 파일
`tools/run_checks.py`, `tools/select_checks.py`, `tools/route_inputs.py`, `tools/check_feature.ps1`, `tools/build_release.ps1`,
`development/features.json`(routes; 크니 Grep으로), `tests/scenario_editor_panel_harness.ps1`, `tests/scenario_editor_panel_harness.cpp`,
`tests/scenario_editor_press_checks.inl`, `tests/scenario_editor_walk_checks.inl`, `tests/scenario_editor_storage_checks.inl`,
`src/scenario_editor_dll.cpp`와 `src/scenario_editor_ui.inl`(글자를 그리고 재는 자리만), `docs/CHECKS.md`, `docs/PUBLISH.md` 1절.
큰 파일은 통째로 읽지 말고 Grep한 뒤 필요한 줄만 읽는다.

## 답에 넣을 것
1. 시간이 실제로 어디서 새는지. 코드의 근거(파일:줄)와 함께.
2. 설계안. 항목마다: 무엇을 바꾸나, 줄어드는 시간(어떻게 셈했나), 놓칠 수 있는 결함, 그 결함을 대신 잡는 길, 드는 일의 크기.
   꼭 따져 볼 것: (가) 단계·부분 단위 캐시, (나) 글자 그리기를 잠금 없이(글자 모양 캐시, DirectWrite, 폭 표, 그리지 않고 재기),
   (다) 진단판과 공개판 화면 검사가 겹치는 몫, (라) 고칠 때·합칠 때·공개할 때 세 등급으로 나누기,
   (마) 실패가 먼저 드러나는 차례, (바) 시간을 재는 검사를 따로 떼기, (사) 공개 빌드가 방금 통과한 검사를 다시 도는 것.
3. 지우거나 합쳐도 되는 검사와, 절대 빼면 안 되는 검사. 까닭과 함께.
4. 목표: 편집기 몇 줄을 고쳤을 때 5분 안, 공개 전 전체 15분 안. 닿을 수 있는지, 못 닿으면 얼마까지인지.
5. 하는 차례. 첫날에 할 것(효과가 크고 작은 것)부터.
6. 이 글의 수치나 생각 가운데 틀렸거나 의심되는 것.

근거 없이 짐작한 것은 「짐작」이라고 적는다. 검사를 느슨하게 해서 시간을 줄이는 안과, 같은 것을 더 빨리 보는 안을 나누어 적는다.
