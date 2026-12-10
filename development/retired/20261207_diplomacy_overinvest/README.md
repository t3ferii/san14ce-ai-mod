# 외교 과투자 (컴퓨터가 건 교섭에 100% 넘게 군정 투입)

- 퇴역: 2026-12-07 (빌드에서 제거, 이 폴더에 보관)
- 마지막으로 코드가 들어 있던 커밋: `8912ab6`
- 하던 일: 컴퓨터가 시작한 친선·동맹·포로반환·공격요청에 플레이어가 응답할 때 보유 군정까지 투입해 100%를 넘긴 방어 여유를 남김(diplomacy.diplomacy_overinvest). 비율 계산(324BC0) 4곳, 컴퓨터 응답(806DA0), 투입 화면 4종 갱신·다시 그리기 8개 훅과 계수 계산을 썼다.
- 퇴역 이유: 2026-11-03에 퇴역(원작 상한·표시 복원, 키를 읽지 않음)했고 코드만 꺼진 채 남아 있었다. 같은 훅 묶음의 「외교 군정 마지막 추가 대응」(diplomacy_counterturn)은 남긴다(훅 frame·enter·leave·event, 호출 resolve·final_phase).
- 사용자 결정: 「보관 대상이고 나머지도 진행해줘」(2026-12-07)

## 되살리는 법

1. 저장소 루트에서 `git apply -R development/retired/20261207_diplomacy_overinvest/removal.patch`를 실행합니다(제거를 되돌림).
2. 설치기 키를 되살리려면 `development/installer_map.json`에서 해당 항목의 `"retired": true`를 지우고 생성기를 돌립니다(tools/add_setting.py 안내 참고).
3. 또는 위 커밋에서 해당 파일을 꺼내 봅니다: `git show 8912ab6:<경로>`.
