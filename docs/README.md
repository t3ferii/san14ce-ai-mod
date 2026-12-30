# 문서 안내

처음 사용하는 분은 [모드 전체 설명](../README.md)을 읽어 주세요. 설치·설정·해제부터 전투·내정·인사·화면·성능·시험 기능까지 게임에서 달라지는 점을 정리했습니다.

- [기능 스위치 전체와 기본값·종속 관계](FEATURE_SWITCHES.md)
- [전투 AI의 현재 규칙](COMBAT_AI.md)
- [자동 내정](DOMESTIC.md) · [지역담당관](REGION_OFFICERS.md)
- [숙련 공방 설정](EXPERT_SETTINGS.md) · [속도·저장](SPEED_AND_SAVE.md)
- [개성·능력치·연출](EXTENSIONS.md) · [시험 기능: 통합 인사](UNIFIED_PERSONNEL.md)
- [예상 피해량](DAMAGE_PREVIEW.md) · [건물파괴 전체 피해](BUILDING_DESTRUCTION.md)
- [원작과 달라진 동작](MOD_CHANGES_VS_ORIGINAL.md) · [변경 이력](CHANGES_ALL.md)
- [개발: UI 실패 기록과 해결 방식](UI_FAILURES_AND_RECIPES.md) — 버튼 실종·선택 잠김·저장 누락·경계 돌출·외교 퇴장 문제의 재발 방지

패키지의 버전은 `build/input_package/manifest.json`이 기준입니다. 개발 도구·원작 실행 파일·세이브·백업·원시 추적 로그는 배포하지 않습니다.

- [개발: UI 리소스 적용·OFF·해제 기준](UI_RESOURCE_LIFECYCLE.md)
- [개발: 원작과 다른 모드 규칙·훅 지점·UI 자료 기준](MOD_CHANGES_VS_ORIGINAL.md) — 원작 사실은 San14Library/docs/orig, 모드 지침은 여기
- [개발: 시행착오와 재발 방지 규칙](MOD_DEV_LESSONS.md)
- [개발: 같은 결과를 유지하는 계산량 절감 검토](PERFORMANCE_EQUIVALENCE_REVIEW.md) — 전체 모듈 67개 구조 리뷰·원작 32개 함수 대조·안정성 위험 및 최적화 후보 18개 재판정, local315 적용 결과
- **[개발: 새 기능 안내서](NEW_FEATURE_GUIDE.md) — 어느 DLL에 두나, 고칠 파일과 순서, 다른 기능의 코드를 빌려 쓰는 법. 기능을 만들기 전에 먼저 읽는다**
- [개발: 새 기능을 만들 때 지킬 규칙](FEATURE_RULES.md)
- (퇴역 2026-12-04, 기록용) [개발: 2인 네트워크 대전 설계안](MULTIPLAYER_DESIGN.md) — 락스텝·순 시드·세계 해시, 명령 3분류, 1단계 = 플레이어 2세력
- [개발: 시나리오 편집기(문서 지도, 구조, 파일, 규칙)](SCENARIO_EDITOR.md), [화면마다의 연결](SCENARIO_EDITOR_WIRING.md), [파일 공유와 그림](SCENARIO_SHARE_DESIGN.md), [새 거점](EDITOR_BASES.md), [자료실](LIBRARY.md)
- [기록: 시나리오별 도시·관문 ID 확장 설계안(2026-12, 뒤에 구현됨)](../development/archive/docs_20261227/BASE_ID_EXPANSION.md) — 시나리오 에디터 약 100개 확장 검토, `ghidra_full` 599개 함수·3D 모델 풀·UI 고정 배열 범위 정리
- [개발: 능력치 불변 성장·잠재 개성·전술 진화 설계안(조사 단계, 코드 없음)](POTENTIAL_TRAIT_AND_PROGRESSION_DESIGN.md) — 포켓몬 세대별 전략의 삼14 문법 치환, 단일 「잠재」 개성 무장별 발현 기술 조사, 경험치화 가능 원천 전수 목록
- [개발: 개성·전법 칸 확장, 진형 상성표, 무장별 개성(조사, 코드 없음)](TRAIT_TACTIC_FORMATION_RESEARCH.md)
- [개발: 실게임 최소 확인(한 번 실행으로 전과 같은지)](RUNTIME_SMOKE.md)
- [개발: 시나리오 편집기 지형 편집 개편(높이·물가·성 높이·무소속 영역)](TERRAIN_EDIT_V2.md) — 원작 높이 지도·수면 마스크·제어 지도 검증, 1칸부터 지도 전체까지의 설계, 단계와 PC 확인 목록
- [다른 모더용 호환 지침(AI에게 이 저장소를 맡길 때)](MODDER_COMPAT.md)
