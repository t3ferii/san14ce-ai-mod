# 옛 공성 건설기·거점 점령 요새·망루 분기 (전투 DLL)

- 퇴역: 2026-12-09 (빌드에서 제거, 이 폴더에 보관)
- 마지막으로 코드가 들어 있던 커밋: `4436fd5d`
- 하던 일:
  - `try_build`(src/native_ai_build.inl)의 옛 공성 칸(성 3~6칸, local53·263·264 투석대·망루·요새·진·군악대·함정 슬롯)과 일반 순서(6,4,7,3,5,11,12,14,13), 점령 크레딧·작전·출진 줄 건설, 거절 두 번 해제. 10.9(2026-12-06)부터 컴퓨터 부대에서는 실행되지 않았다.
  - `local_facility_pairs`(src/native_facilities.inl): 위 슬롯의 투석대+망루·요새+진 개수.
  - 레이어(src/native_siege_guard.inl)의 거점 점령 요새(`layer_capture_build`, `capture_spent`·`spend_capture`, `Mission::capture_done`·`relay`)와 망루 분기(`tower_member`, `Mission::tower_hex`).
  - `build_kind_banned`의 픽스처 스위치 `tower_ban_always`와 퇴역 키 `siege_no_watchtower` 읽기.
- 퇴역 이유: 사용자 2026-12-09 「거점점령 후 짓는 요새 분기도 삭제해줘 성 가장 가까운 곳에 짓는 요새 하나로 충분해」, 「망루나 투석대 짓는 경로는 모두 지워줘 이제 안쓰는 코드니까 퇴역시키는거야」, 「건설분기를 깔끔하게 사기회복 군악대 + 성가장가까운 요새 + … 이렇게만 정리해줘」. 설계 기록: docs/COMBAT_REDESIGN.md 10.21.
- 남은 것: 사기 회복 군악대(`try_build` preferred 7), 레이어의 목표 가까운 요새, 요새 명령과 같은 날 요새에서 가장 가까운 합법 칸의 군악대. 원작 망루·투석대·함정 거절(`build_kind_banned`)은 그대로다.

## 되살리는 법

1. 저장소 루트에서 `git apply -R development/retired/20261209_build_cleanup/removal.patch`를 실행합니다(제거를 되돌림). 이 패치에는 같은 날의 새 군악대 규칙 변경도 섞여 있으니, 되돌린 뒤 군악대 부분을 확인하세요.
2. 픽스처 기대값(tests/native_fixture.cpp, tests/campaign_priority_fixture.inl, tests/campaign_operation_fixture.inl)도 위 커밋에서 꺼내 맞춥니다.
3. 또는 위 커밋에서 해당 파일을 꺼내 봅니다: `git show 4436fd5d:<경로>`.
