# 건설 성향 군주 채우기 / 1ms 타이머

- 퇴역: 2026-12-07 (빌드에서 제거, 이 폴더에 보관)
- 마지막으로 코드가 들어 있던 커밋: `0a86bf5`
- 하던 일: 건설 성향 군주 채우기(combat.builder_ruler_fill): 내정 건설 5 군주의 부대가 공성 거리 제한 없이 지역 시설 용량을 채움(옛 try_build 경로). 1ms 타이머(performance.timer_1ms): 프로세스 타이머 해상도를 1ms로 요청.
- 퇴역 이유: 건설 성향은 10.9 1단계(2026-12-06)에 컴퓨터 건설이 모드 건설 장부로만 가게 되며 퇴역. 1ms 타이머는 2026-11-03 측정으로 레이아웃 로딩에 효과가 없어 퇴역. 둘 다 꺼진 채 빌드에 남아 있었다.
- 사용자 결정: 「퇴역한 코드는 따로 보관하는게 맞지 않아? 쓸모 없이 있는것보다」 → 「진행해줘」(2026-12-07)

## 되살리는 법

1. 저장소 루트에서 `git apply -R development/retired/20261207_builder_timer/removal.patch`를 실행합니다(제거를 되돌림).
2. 설치기 키를 되살리려면 `development/installer_map.json`에서 해당 항목의 `"retired": true`를 지우고 생성기를 돌립니다(tools/add_setting.py 안내 참고).
3. 또는 위 커밋에서 해당 파일을 꺼내 봅니다: `git show 0a86bf5:<경로>`.

참고: 전투 설치 진단 로그 combat_features_enabled의 비트 7(builder_ruler_fill) 자리는 로그 해석을 위해 늘 0으로 남겼다.
