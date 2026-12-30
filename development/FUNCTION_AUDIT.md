# 현재 소스 조사 범위와 함수 색인

기준: v20.2 공개 빌드 소스(2026-12-30).6 공개 무로그 빌드 소스 (2026-11-06). split 빌드 정의·Layout 등록표·주소표·기능 게이트·정책 및 기존 함수 기록을 대조했다.
일반 설명은 [README](../README.md), 원작과 달라진 동작은 [MOD_CHANGES_VS_ORIGINAL](../docs/MOD_CHANGES_VS_ORIGINAL.md), 원작 함수 기록은 [NATIVE_FUNCTIONS](../docs/NATIVE_FUNCTIONS.md)에 있다.

## 근거와 한계

- `FUNCTION_INDEX.csv`: 파일·행·함수 정의 후보·기능 주제·범위·본문 지문. `source_audit.json`: 모든 src 파일 지문과 정의 후보.
- 정의 후보는 정규식과 괄호 대응으로 수집했다. 조건부 컴파일과 fixture 분기를 포함하며 템플릿·연산자·생성자 등을 완전히 파싱하는 컴파일러 색인이 아니다.
- 핵심 실행 함수와 정책 조건을 수동 대조한 설명과, 위치를 자동 추출한 보조함수 색인을 구분한다. 모든 보조함수의 의미·ABI·도달성을 개별 검증 완료했다는 뜻은 아니다.
- 실제 compile_commands.json이 없어 C++ LSP의 교차 참조 완전성을 주장하지 않는다. 원작 전체 EXE를 새로 역분석하거나 게임을 실행한 검사가 아니다.
- 개성·전법 툴팁과 AI 전사 연출은 이 모드의 소스(`src/native_trait_hover.inl`, `src/native_battle_deaths.inl`)로 다시 구현했다. v15.6부터 참고 DLL의 기계어를 포함하지 않는다.

## 수동 대조한 핵심 경로

| 경로 | 확인한 판단·변경 |
|---|---|
| first_army_node / cut_node / city_node / retreat_node | 개별 우선순위·병참·원작 군세 재판정·10일 회군 억제·소규모 임무 유지 |
| sortie_plan* / sortie_dispatch / sortie_departure_from / sortie_movement / sortie_step | 편성·예산·공성8000·지원1000·최저 중립지형 속도·대열과 지역 작업 |
| campaign_proactive_departures / campaign_request_reinforcements / campaign_request_companion | 10일 출진·4000 유보·지역 일꾼·원군·동행 |
| campaign_individual_priority / campaign_forced_siege_priority / campaign_morale_priority | 40일 정지 귀환·실제 성 피해와30일 집단 진군 잠금·사기 회복 |
| district_intercept::judge / restricted_corps / transport_safety | 방침+17(4내정/5지원)·행동별 제한·직할 제외·거점15칸 수송 예외 |
| balanced_development / synchronize_domestic / domestic_command_cost / population_growth | 균형 개발·1군단 옵션·자동 임명 비용·양의 월증가4배 |
| personnel_recruitment_reason / recruit_reason_label / personnel_auto_employ / recruit_ai_* | 관계·충성·금지·가족 예외·사자·명령서·메뉴 알림 |
| injury_* / personnel_healthy_command | 부상 임무·담당관·컴퓨터 시정 본초학 |
| merit_effects / merit_batch / merit_has / merit_list / merit_profile / merit_normalize | 무공3000/3000/0·논공 상호친애·원작 슬롯 추적·열전 스크롤 |
| award_full_synchronize / award_transfer / award_ai_city / award_post_* | 명품 중복·활동 제한·수여·세력단위 배분·관직 한도 |
| native_split_install / native_modpack / native_traits9 | 기능별 게시·모듈 경계·개성/능력·포획·전사·명승지·콜라보 |

## 파일별 탐색표

현재 src 534개 파일, 정의 후보 11320개. 이 수는 검증 통과 수가 아니다.

| 파일 | 정의 후보 | 기능 주제 | 조사 범위 |
|---|---:|---|---|
| [src/adjacency_ramp.h](../src/adjacency_ramp.h) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/adjacency_ramp_bridge.h](../src/adjacency_ramp_bridge.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_ambush_bridge.h](../src/advisor_ambush_bridge.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_briefing.h](../src/advisor_briefing.h) | 150 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_briefing.hlsl](../src/advisor_briefing.hlsl) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_briefing_profile.h](../src/advisor_briefing_profile.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_briefing_stage.h](../src/advisor_briefing_stage.h) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_companion.h](../src/advisor_companion.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_face_files.h](../src/advisor_face_files.h) | 34 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_messages.h](../src/advisor_messages.h) | 15 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_overlay_bridge.h](../src/advisor_overlay_bridge.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_overlay_model.h](../src/advisor_overlay_model.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_ps.h](../src/advisor_ps.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_report_bridge.h](../src/advisor_report_bridge.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_skin_loader.h](../src/advisor_skin_loader.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_skins.h](../src/advisor_skins.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_terrain_bridge.h](../src/advisor_terrain_bridge.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/advisor_vs.h](../src/advisor_vs.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ai_capture.h](../src/ai_capture.h) | 20 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ai_trace_nodes.h](../src/ai_trace_nodes.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ai_trace_turn_hooks.h](../src/ai_trace_turn_hooks.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ambush_hook.h](../src/ambush_hook.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ambush_shared.h](../src/ambush_shared.h) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/appear_batch.h](../src/appear_batch.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/area_ext_model.h](../src/area_ext_model.h) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/area_index.h](../src/area_index.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/area_shape_model.h](../src/area_shape_model.h) | 19 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/army_journal_shared.h](../src/army_journal_shared.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/attack_reach.h](../src/attack_reach.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/auto_commands_policy.h](../src/auto_commands_policy.h) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/award_policy.h](../src/award_policy.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/base_create_model.h](../src/base_create_model.h) | 20 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/base_ext_checks.inl](../src/base_ext_checks.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/base_ext_model.h](../src/base_ext_model.h) | 44 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/base_ext_site.h](../src/base_ext_site.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/base_ext_sites.inl](../src/base_ext_sites.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/base_roster.h](../src/base_roster.h) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/base_void_model.h](../src/base_void_model.h) | 53 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/battle_deaths_profile.h](../src/battle_deaths_profile.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/build_retry.h](../src/build_retry.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/building_destruction_profile.h](../src/building_destruction_profile.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/campaign_policy.h](../src/campaign_policy.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_appearance.h](../src/ccz_appearance.h) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_appearance_io.h](../src/ccz_appearance_io.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_appearance_labels.h](../src/ccz_appearance_labels.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_band_kinds.h](../src/ccz_band_kinds.h) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_bands.inl](../src/ccz_bands.inl) | 121 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_catalog.h](../src/ccz_catalog.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_module.cpp](../src/ccz_module.cpp) | 23 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_module_api.h](../src/ccz_module_api.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_portrait.h](../src/ccz_portrait.h) | 24 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_preview_palette.h](../src/ccz_preview_palette.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_sprites.hlsl](../src/ccz_sprites.hlsl) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_sprites_ps.h](../src/ccz_sprites_ps.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ccz_sprites_vs.h](../src/ccz_sprites_vs.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/combat_v2/hex.h](../src/combat_v2/hex.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 미연결 전투 재구축 후보 |
| [src/combat_v2/legacy_features.cpp](../src/combat_v2/legacy_features.cpp) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 미연결 전투 재구축 후보 |
| [src/combat_v2/legacy_features.h](../src/combat_v2/legacy_features.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 미연결 전투 재구축 후보 |
| [src/combat_v2/movement.cpp](../src/combat_v2/movement.cpp) | 16 | 정책·자료구조·저장 형식·공통 보조 함수 | 미연결 전투 재구축 후보 |
| [src/combat_v2/movement.h](../src/combat_v2/movement.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 미연결 전투 재구축 후보 |
| [src/combat_v2/native_contract.h](../src/combat_v2/native_contract.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 미연결 전투 재구축 후보 |
| [src/combat_v2/sortie.cpp](../src/combat_v2/sortie.cpp) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 미연결 전투 재구축 후보 |
| [src/combat_v2/sortie.h](../src/combat_v2/sortie.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 미연결 전투 재구축 후보 |
| [src/compat_gallery.h](../src/compat_gallery.h) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/compat_ijok.h](../src/compat_ijok.h) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/compat_ijok.inl](../src/compat_ijok.inl) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/compat_report.h](../src/compat_report.h) | 14 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/computer_tactics.h](../src/computer_tactics.h) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/core_ext.h](../src/core_ext.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/core_ext_save.h](../src/core_ext_save.h) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/core_module.h](../src/core_module.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/core_services.h](../src/core_services.h) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/damage_preview.h](../src/damage_preview.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/damage_preview_profile.h](../src/damage_preview_profile.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/delegate_model.h](../src/delegate_model.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/diplomacy_intel.h](../src/diplomacy_intel.h) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/diplomacy_intel_profile.h](../src/diplomacy_intel_profile.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/domestic_shortcut_bridge.h](../src/domestic_shortcut_bridge.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/drawn_field.h](../src/drawn_field.h) | 16 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/duel_art.h](../src/duel_art.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/duel_digits.hlsl](../src/duel_digits.hlsl) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/duel_digits_font.h](../src/duel_digits_font.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/duel_digits_ps.h](../src/duel_digits_ps.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/duel_digits_vs.h](../src/duel_digits_vs.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/duel_manual_script.h](../src/duel_manual_script.h) | 82 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/duel_s11_rules.h](../src/duel_s11_rules.h) | 68 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/duel_window_font.h](../src/duel_window_font.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/editor_save_mark.h](../src/editor_save_mark.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/encircle.hlsl](../src/encircle.hlsl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/encircle_art.h](../src/encircle_art.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/encircle_core.h](../src/encircle_core.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/encircle_ground.h](../src/encircle_ground.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/encircle_outline.h](../src/encircle_outline.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/encircle_panel.h](../src/encircle_panel.h) | 31 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/encircle_ps.h](../src/encircle_ps.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/expert_combat_settings.h](../src/expert_combat_settings.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_tactic_branches.inl](../src/extra_tactic_branches.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_tactic_calls.inl](../src/extra_tactic_calls.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_tactic_limits.inl](../src/extra_tactic_limits.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_tactic_loops.inl](../src/extra_tactic_loops.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_tactic_numbers.inl](../src/extra_tactic_numbers.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_tactic_places.h](../src/extra_tactic_places.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_tactics.h](../src/extra_tactics.h) | 15 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_trait_branches.inl](../src/extra_trait_branches.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_trait_limits.inl](../src/extra_trait_limits.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_trait_numbers.inl](../src/extra_trait_numbers.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_trait_places.h](../src/extra_trait_places.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_trait_seen.h](../src/extra_trait_seen.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/extra_traits.h](../src/extra_traits.h) | 21 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/face_keep.h](../src/face_keep.h) | 21 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/face_reader.inl](../src/face_reader.inl) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/facing_rules.h](../src/facing_rules.h) | 27 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/fail_note.h](../src/fail_note.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/form_marks_data.inl](../src/form_marks_data.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/form_stat_sites.h](../src/form_stat_sites.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/form_window_layout.h](../src/form_window_layout.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/form_window_model.h](../src/form_window_model.h) | 27 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/form_window_picture.h](../src/form_window_picture.h) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/game_addresses.h](../src/game_addresses.h) | 33 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/game_addresses_data.inl](../src/game_addresses_data.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/game_addresses_gates.inl](../src/game_addresses_gates.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/game_view.h](../src/game_view.h) | 21 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/gpu_profile.cpp](../src/gpu_profile.cpp) | 41 | 정책·자료구조·저장 형식·공통 보조 함수 | 진단/조건부 컴파일; 일반 기능과 구분 |
| [src/gpu_profile.h](../src/gpu_profile.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 진단/조건부 컴파일; 일반 기능과 구분 |
| [src/group_board_art.h](../src/group_board_art.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/group_board_panel.h](../src/group_board_panel.h) | 44 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/group_board_route.h](../src/group_board_route.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/hire_model.h](../src/hire_model.h) | 28 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/hire_settings.h](../src/hire_settings.h) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/hire_title_bridge.h](../src/hire_title_bridge.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/host_api.h](../src/host_api.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/host_links.h](../src/host_links.h) | 26 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/host_main.cpp](../src/host_main.cpp) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/host_services.h](../src/host_services.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ic_distance_table.h](../src/ic_distance_table.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ic_gate.h](../src/ic_gate.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/input_proxy.cpp](../src/input_proxy.cpp) | 4 | 원래 입력 DLL 전달 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/intercept_policy.h](../src/intercept_policy.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/layout_api.h](../src/layout_api.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/layout_keep_policy.h](../src/layout_keep_policy.h) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/layout_main.cpp](../src/layout_main.cpp) | 19 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/layout_registry.h](../src/layout_registry.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/load_list.h](../src/load_list.h) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/log_append.h](../src/log_append.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/march_relay.h](../src/march_relay.h) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/merit_bond.h](../src/merit_bond.h) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/merit_parts.h](../src/merit_parts.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/merit_stage.h](../src/merit_stage.h) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/mod_settings_catalog.h](../src/mod_settings_catalog.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/mod_window_model.h](../src/mod_window_model.h) | 30 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/modpack_bridge.h](../src/modpack_bridge.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/modpack_dll.cpp](../src/modpack_dll.cpp) | 28 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/modpack_dll_api.h](../src/modpack_dll_api.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/modpack_parts.h](../src/modpack_parts.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/modpack_stage.h](../src/modpack_stage.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/modpack_tables.h](../src/modpack_tables.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_closure.inl](../src/module_closure.inl) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_flags.h](../src/module_flags.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_loader.cpp](../src/module_loader.cpp) | 12 | 설정별 DLL 로드·ABI·입력 전달 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_overlay_subscriptions.inl](../src/module_overlay_subscriptions.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_pointers.inl](../src/module_pointers.inl) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_table_convenience.inl](../src/module_table_convenience.inl) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_unity.inl](../src/module_unity.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_unity_combat.inl](../src/module_unity_combat.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_unity_convenience.inl](../src/module_unity_convenience.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/module_unity_fixture.inl](../src/module_unity_fixture.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/move_days_core.inl](../src/move_days_core.inl) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/movement_sites.inl](../src/movement_sites.inl) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/multiplay_dll.cpp](../src/multiplay_dll.cpp) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/multiplay_dll_api.h](../src/multiplay_dll_api.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/multiplay_policy.h](../src/multiplay_policy.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/name_lookup.h](../src/name_lookup.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_adapter.cpp](../src/native_adapter.cpp) | 46 | 설정·원작 자료 접근·전투 우선순위·스레드·연결 공통부 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_adjacency.inl](../src/native_adjacency.inl) | 11 | 공방·인접 지역 배율 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_adjacency_ramp.inl](../src/native_adjacency_ramp.inl) | 17 | 공방·인접 지역 배율 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_advisor_briefing.inl](../src/native_advisor_briefing.inl) | 249 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_advisor_companion.inl](../src/native_advisor_companion.inl) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_advisor_overlay.inl](../src/native_advisor_overlay.inl) | 94 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_advisor_overlay_bridge.inl](../src/native_advisor_overlay_bridge.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ai_build.inl](../src/native_ai_build.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ai_core.inl](../src/native_ai_core.inl) | 60 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ai_nodes.inl](../src/native_ai_nodes.inl) | 62 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ai_trace.inl](../src/native_ai_trace.inl) | 143 | 정책·자료구조·저장 형식·공통 보조 함수 | 진단/조건부 컴파일; 일반 기능과 구분 |
| [src/native_ai_wall.inl](../src/native_ai_wall.inl) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ambush.inl](../src/native_ambush.inl) | 51 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ambush_combat.inl](../src/native_ambush_combat.inl) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_appear_batch.inl](../src/native_appear_batch.inl) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_area_index.inl](../src/native_area_index.inl) | 14 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_army_journal.inl](../src/native_army_journal.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_army_label.inl](../src/native_army_label.inl) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_auto_commands.inl](../src/native_auto_commands.inl) | 84 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_awards.inl](../src/native_awards.inl) | 102 | 명품 6슬롯·창고·수여·관직·보조 저장 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_awards_links.inl](../src/native_awards_links.inl) | 4 | 명품 6슬롯·창고·수여·관직·보조 저장 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_awards_save.inl](../src/native_awards_save.inl) | 4 | 명품 6슬롯·창고·수여·관직·보조 저장 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_base_checks.inl](../src/native_base_checks.inl) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_base_create.inl](../src/native_base_create.inl) | 90 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_base_ext.inl](../src/native_base_ext.inl) | 17 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_base_side.inl](../src/native_base_side.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_base_wide.inl](../src/native_base_wide.inl) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_battle_deaths.inl](../src/native_battle_deaths.inl) | 27 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_briefing_sources.inl](../src/native_briefing_sources.inl) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_building_destruction.inl](../src/native_building_destruction.inl) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_campaign.inl](../src/native_campaign.inl) | 121 | 지역 점령·집결·원군 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_campaign_assault.inl](../src/native_campaign_assault.inl) | 5 | 지역 점령·집결·원군 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_campaign_departures.inl](../src/native_campaign_departures.inl) | 7 | 지역 점령·집결·원군 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_campaign_logistics.inl](../src/native_campaign_logistics.inl) | 5 | 지역 점령·집결·원군 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_campaign_operations.inl](../src/native_campaign_operations.inl) | 21 | 지역 점령·집결·원군 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_campaign_reinforcements.inl](../src/native_campaign_reinforcements.inl) | 5 | 지역 점령·집결·원군 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_campaign_routes.inl](../src/native_campaign_routes.inl) | 15 | 지역 점령·집결·원군 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_campaign_support.inl](../src/native_campaign_support.inl) | 17 | 지역 점령·집결·원군 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_caravan_stay.inl](../src/native_caravan_stay.inl) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ccz_bands.inl](../src/native_ccz_bands.inl) | 17 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ccz_bridge.inl](../src/native_ccz_bridge.inl) | 14 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ccz_editor.inl](../src/native_ccz_editor.inl) | 17 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ccz_preview.inl](../src/native_ccz_preview.inl) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ccz_settings.inl](../src/native_ccz_settings.inl) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ccz_sprites.inl](../src/native_ccz_sprites.inl) | 87 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ccz_title.inl](../src/native_ccz_title.inl) | 37 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_combat_standin.inl](../src/native_combat_standin.inl) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_core.inl](../src/native_core.inl) | 39 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_corps_domestic.inl](../src/native_corps_domestic.inl) | 20 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_cost_profile.h](../src/native_cost_profile.h) | 29 | 정책·자료구조·저장 형식·공통 보조 함수 | 진단/조건부 컴파일; 일반 기능과 구분 |
| [src/native_crash_diagnostic.inl](../src/native_crash_diagnostic.inl) | 16 | 정책·자료구조·저장 형식·공통 보조 함수 | 진단/조건부 컴파일; 일반 기능과 구분 |
| [src/native_damage_preview.inl](../src/native_damage_preview.inl) | 16 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_diplomacy_intel.inl](../src/native_diplomacy_intel.inl) | 24 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_dispatch_days.inl](../src/native_dispatch_days.inl) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_district_intercept.inl](../src/native_district_intercept.inl) | 11 | 플레이어 위임 군단 방침별 출진·수송 출발지 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_district_intercept_link.inl](../src/native_district_intercept_link.inl) | 5 | 플레이어 위임 군단 방침별 출진·수송 출발지 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_domestic.inl](../src/native_domestic.inl) | 9 | 균형 개발·담당관 임명·명령서 비용 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_domestic_shortcut.inl](../src/native_domestic_shortcut.inl) | 41 | 균형 개발·담당관 임명·명령서 비용 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_domestic_tick.inl](../src/native_domestic_tick.inl) | 1 | 균형 개발·담당관 임명·명령서 비용 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_drag_learn.inl](../src/native_drag_learn.inl) | 21 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_duel_digits.inl](../src/native_duel_digits.inl) | 82 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_duel_manual.inl](../src/native_duel_manual.inl) | 187 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_duel_multi.inl](../src/native_duel_multi.inl) | 94 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_duel_stage.inl](../src/native_duel_stage.inl) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_encircle.inl](../src/native_encircle.inl) | 73 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_expert_links.inl](../src/native_expert_links.inl) | 19 | 숙련 설정 UI·입력·저장 값·계수 연결 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_expert_settings.inl](../src/native_expert_settings.inl) | 54 | 숙련 설정 UI·입력·저장 값·계수 연결 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_extra_tactics.inl](../src/native_extra_tactics.inl) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_extra_traits.inl](../src/native_extra_traits.inl) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_face_keep.inl](../src/native_face_keep.inl) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_face_timing.inl](../src/native_face_timing.inl) | 45 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_facilities.inl](../src/native_facilities.inl) | 12 | 시설 건설·파괴·병참 임무 복원 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_fast_menu.inl](../src/native_fast_menu.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_form_window.inl](../src/native_form_window.inl) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_group_board.inl](../src/native_group_board.inl) | 97 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_hire.inl](../src/native_hire.inl) | 19 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_hire_picker.inl](../src/native_hire_picker.inl) | 37 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_hire_search.inl](../src/native_hire_search.inl) | 15 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_hire_window.inl](../src/native_hire_window.inl) | 33 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_host_services.inl](../src/native_host_services.inl) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_injury.inl](../src/native_injury.inl) | 39 | 부상 임무 제한·담당관 해제·본초학 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_injury_links.inl](../src/native_injury_links.inl) | 8 | 부상 임무 제한·담당관 해제·본초학 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_layout_client.inl](../src/native_layout_client.inl) | 47 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_layout_core.inl](../src/native_layout_core.inl) | 79 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_layout_input.inl](../src/native_layout_input.inl) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_layout_present.inl](../src/native_layout_present.inl) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_layout_residue.inl](../src/native_layout_residue.inl) | 40 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_layout_ui.inl](../src/native_layout_ui.inl) | 115 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_layout_wait.inl](../src/native_layout_wait.inl) | 15 | 화면자료 유지·선택 진단 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_lord_change.inl](../src/native_lord_change.inl) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_mediation_plus.inl](../src/native_mediation_plus.inl) | 27 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_merit.inl](../src/native_merit.inl) | 46 | 무공 병력·논공 친애·열전·보조 저장 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_merit_links.inl](../src/native_merit_links.inl) | 13 | 무공 병력·논공 친애·열전·보조 저장 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_merit_save.inl](../src/native_merit_save.inl) | 6 | 무공 병력·논공 친애·열전·보조 저장 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_merit_scroll.inl](../src/native_merit_scroll.inl) | 14 | 무공 병력·논공 친애·열전·보조 저장 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_mod_window.inl](../src/native_mod_window.inl) | 24 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_modpack.inl](../src/native_modpack.inl) | 11 | 능력200·성장·툴팁·콜라보·전사·명승지 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_modpack_dll.inl](../src/native_modpack_dll.inl) | 11 | 능력200·성장·툴팁·콜라보·전사·명승지 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_move_outline.inl](../src/native_move_outline.inl) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_multiplay.inl](../src/native_multiplay.inl) | 36 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_name_lookup.inl](../src/native_name_lookup.inl) | 6 | 이름 탐색 가속 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_obstacles.inl](../src/native_obstacles.inl) | 21 | 피해 관찰·중립 방벽 자격 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_occupy_fast.inl](../src/native_occupy_fast.inl) | 5 | 자동점령 카메라·효과 대기 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_officer_filter.inl](../src/native_officer_filter.inl) | 97 | 시험 무장 목록·검색·스냅샷 | 시험 기능; 설치기 기본 꺼짐 |
| [src/native_officer_room.inl](../src/native_officer_room.inl) | 22 | 시험 무장 목록·검색·스냅샷 | 시험 기능; 설치기 기본 꺼짐 |
| [src/native_officer_rotation.inl](../src/native_officer_rotation.inl) | 39 | 시험 무장 목록·검색·스냅샷 | 시험 기능; 설치기 기본 꺼짐 |
| [src/native_patch_core.inl](../src/native_patch_core.inl) | 16 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_path_count.inl](../src/native_path_count.inl) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_path_fast.inl](../src/native_path_fast.inl) | 90 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_personnel.inl](../src/native_personnel.inl) | 23 | 인물 관계·건강 검사·자동등용 실행 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_personnel_batch.inl](../src/native_personnel_batch.inl) | 4 | 인물 관계·건강 검사·자동등용 실행 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_personnel_stage.inl](../src/native_personnel_stage.inl) | 9 | 인물 관계·건강 검사·자동등용 실행 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_population.inl](../src/native_population.inl) | 1 | 원작 월간 양의 인구 증가분 4배 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_profile.h](../src/native_profile.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_progress.inl](../src/native_progress.inl) | 37 | 거리 계산·AI 진입 가속 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_progress_profile.h](../src/native_progress_profile.h) | 0 | 거리 계산·AI 진입 가속 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_rank_fast.inl](../src/native_rank_fast.inl) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_recruit_advice.inl](../src/native_recruit_advice.inl) | 25 | 등용 화면·알림·컴퓨터 등용 제한 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_recruit_ai.inl](../src/native_recruit_ai.inl) | 5 | 등용 화면·알림·컴퓨터 등용 제한 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_recruit_links.inl](../src/native_recruit_links.inl) | 10 | 등용 화면·알림·컴퓨터 등용 제한 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_recruit_ui.inl](../src/native_recruit_ui.inl) | 18 | 등용 화면·알림·컴퓨터 등용 제한 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_region_officer_traits.inl](../src/native_region_officer_traits.inl) | 9 | 담당관·관련개성 표시·분산 생성 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_region_officers.inl](../src/native_region_officers.inl) | 19 | 담당관·관련개성 표시·분산 생성 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_river_castles.inl](../src/native_river_castles.inl) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_route_display.inl](../src/native_route_display.inl) | 73 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_route_hook.inl](../src/native_route_hook.inl) | 81 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_save_codec.inl](../src/native_save_codec.inl) | 4 | 저장 압축 연결·검증·원작 대체 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_save_host.inl](../src/native_save_host.inl) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_save_host_links.inl](../src/native_save_host_links.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_save_limits.inl](../src/native_save_limits.inl) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_season_bake.inl](../src/native_season_bake.inl) | 75 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_season_probe.inl](../src/native_season_probe.inl) | 24 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_siege_guard.inl](../src/native_siege_guard.inl) | 77 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_small_map.inl](../src/native_small_map.inl) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_sortie.inl](../src/native_sortie.inl) | 72 | 출진 명령·편성·대열·역할·이동속도 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_sortie_days.inl](../src/native_sortie_days.inl) | 10 | 출진 명령·편성·대열·역할·이동속도 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_sortie_links.inl](../src/native_sortie_links.inl) | 17 | 출진 명령·편성·대열·역할·이동속도 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_speed_buttons.inl](../src/native_speed_buttons.inl) | 20 | ×4/×8·호버·진행 프레임 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_split_install.inl](../src/native_split_install.inl) | 158 | DLL별 연결 소유권·검사·게시·복구 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_start_backdrop.inl](../src/native_start_backdrop.inl) | 23 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_stat_exp.inl](../src/native_stat_exp.inl) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_stats200.inl](../src/native_stats200.inl) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_tactic_memory_save.inl](../src/native_tactic_memory_save.inl) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_tactic_priority.inl](../src/native_tactic_priority.inl) | 27 | 시험 플레이어 출진 전법 우선순위 | 시험 기능; 설치기 기본 꺼짐 |
| [src/native_tactic_priority_grid.inl](../src/native_tactic_priority_grid.inl) | 81 | 시험 플레이어 출진 전법 우선순위 | 시험 기능; 설치기 기본 꺼짐 |
| [src/native_tactic_rate.inl](../src/native_tactic_rate.inl) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_edit.inl](../src/native_terrain_edit.inl) | 55 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_edit_save.inl](../src/native_terrain_edit_save.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_edit_stage.inl](../src/native_terrain_edit_stage.inl) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_edit_ui.inl](../src/native_terrain_edit_ui.inl) | 20 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_foam.inl](../src/native_terrain_foam.inl) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_known.inl](../src/native_terrain_known.inl) | 34 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_render.inl](../src/native_terrain_render.inl) | 145 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_rocks.inl](../src/native_terrain_rocks.inl) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_shade.inl](../src/native_terrain_shade.inl) | 15 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_shape.inl](../src/native_terrain_shape.inl) | 54 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_terrain_trees.inl](../src/native_terrain_trees.inl) | 36 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_trait_hover.inl](../src/native_trait_hover.inl) | 51 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_traits9.inl](../src/native_traits9.inl) | 21 | 개성9칸·포획 대사 연결 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_traits9_screens.inl](../src/native_traits9_screens.inl) | 52 | 개성9칸·포획 대사 연결 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ui_call_trace.inl](../src/native_ui_call_trace.inl) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ui_callable.inl](../src/native_ui_callable.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_ui_common.inl](../src/native_ui_common.inl) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_unified_dialogs.inl](../src/native_unified_dialogs.inl) | 35 | 시험 통합 인사·검색·일괄 작업 | 시험 기능; 설치기 기본 꺼짐 |
| [src/native_unified_overlay.inl](../src/native_unified_overlay.inl) | 27 | 시험 통합 인사·검색·일괄 작업 | 시험 기능; 설치기 기본 꺼짐 |
| [src/native_wall_age_save.inl](../src/native_wall_age_save.inl) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/native_water_diag.inl](../src/native_water_diag.inl) | 26 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/obstacle_policy.h](../src/obstacle_policy.h) | 32 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/officer_room_asks.inl](../src/officer_room_asks.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/officer_room_sites.inl](../src/officer_room_sites.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/own_face.inl](../src/own_face.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_adjacency.cpp](../src/package_adjacency.cpp) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_advisor.cpp](../src/package_advisor.cpp) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_advisor_overlay.h](../src/package_advisor_overlay.h) | 23 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_api.h](../src/package_api.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_caravan_stay.cpp](../src/package_caravan_stay.cpp) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_core.h](../src/package_core.h) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_duel.cpp](../src/package_duel.cpp) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_encircle.cpp](../src/package_encircle.cpp) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_entry.h](../src/package_entry.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_hire.cpp](../src/package_hire.cpp) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_info.cpp](../src/package_info.cpp) | 16 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_merit.cpp](../src/package_merit.cpp) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_modpack.cpp](../src/package_modpack.cpp) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_name_lookup.cpp](../src/package_name_lookup.cpp) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_names.h](../src/package_names.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_perf.cpp](../src/package_perf.cpp) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_personnel.cpp](../src/package_personnel.cpp) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_quick.cpp](../src/package_quick.cpp) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_rows.h](../src/package_rows.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_save.h](../src/package_save.h) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_tactics.cpp](../src/package_tactics.cpp) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/package_ui_links.h](../src/package_ui_links.h) | 15 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/patch_journal.h](../src/patch_journal.h) | 19 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/path_core.h](../src/path_core.h) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/path_count.h](../src/path_count.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/path_fast.h](../src/path_fast.h) | 32 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/pc_speed_probe.h](../src/pc_speed_probe.h) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/person_list_tables.h](../src/person_list_tables.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/personnel_parts.h](../src/personnel_parts.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/personnel_policy.h](../src/personnel_policy.h) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/personnel_stage.h](../src/personnel_stage.h) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/pick_window.h](../src/pick_window.h) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/place_edit_model.h](../src/place_edit_model.h) | 85 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/preset_places.h](../src/preset_places.h) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/progress_distance_kernel.asm](../src/progress_distance_kernel.asm) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/progress_distance_kernel.h](../src/progress_distance_kernel.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/progress_geometry.h](../src/progress_geometry.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/rank_fast.h](../src/rank_fast.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/recruit_advice.h](../src/recruit_advice.h) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/recruit_advice_bridge.h](../src/recruit_advice_bridge.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/region_officer_profile.h](../src/region_officer_profile.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/river_castles.h](../src/river_castles.h) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/river_castles_table.inl](../src/river_castles_table.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/route_display.hlsl](../src/route_display.hlsl) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/route_display_ps.h](../src/route_display_ps.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/route_display_rules.h](../src/route_display_rules.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/route_display_vs.h](../src/route_display_vs.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/save_binding.h](../src/save_binding.h) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/save_codec.h](../src/save_codec.h) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/save_host.h](../src/save_host.h) | 33 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_body.h](../src/scenario_body.h) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_common_forms.h](../src/scenario_common_forms.h) | 25 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_duel_stage.h](../src/scenario_duel_stage.h) | 20 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_art.h](../src/scenario_editor_art.h) | 35 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_audit.h](../src/scenario_editor_audit.h) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_breath.h](../src/scenario_editor_breath.h) | 24 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_breath_view.inl](../src/scenario_editor_breath_view.inl) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_breathing.inl](../src/scenario_editor_breathing.inl) | 19 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_cards.inl](../src/scenario_editor_cards.inl) | 17 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_common_forms.inl](../src/scenario_editor_common_forms.inl) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_dll.cpp](../src/scenario_editor_dll.cpp) | 436 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_drag.inl](../src/scenario_editor_drag.inl) | 23 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_face_art.h](../src/scenario_editor_face_art.h) | 15 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_face_screens.h](../src/scenario_editor_face_screens.h) | 18 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_face_screens.inl](../src/scenario_editor_face_screens.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_face_view.inl](../src/scenario_editor_face_view.inl) | 34 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_faces.inl](../src/scenario_editor_faces.inl) | 14 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_facing.inl](../src/scenario_editor_facing.inl) | 38 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_force_hooks.inl](../src/scenario_editor_force_hooks.inl) | 32 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_force_page.inl](../src/scenario_editor_force_page.inl) | 62 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_form_give.inl](../src/scenario_editor_form_give.inl) | 16 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_form_hooks.inl](../src/scenario_editor_form_hooks.inl) | 40 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_form_screen.inl](../src/scenario_editor_form_screen.inl) | 60 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_ground.h](../src/scenario_editor_ground.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_ground_page.inl](../src/scenario_editor_ground_page.inl) | 42 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_guest_page.inl](../src/scenario_editor_guest_page.inl) | 37 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_icons.h](../src/scenario_editor_icons.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_import.inl](../src/scenario_editor_import.inl) | 11 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_link.h](../src/scenario_editor_link.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_make.inl](../src/scenario_editor_make.inl) | 21 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_march.h](../src/scenario_editor_march.h) | 17 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_model.h](../src/scenario_editor_model.h) | 389 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_names.h](../src/scenario_editor_names.h) | 53 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_overlay.inl](../src/scenario_editor_overlay.inl) | 28 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_packs.inl](../src/scenario_editor_packs.inl) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_paste.inl](../src/scenario_editor_paste.inl) | 25 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_people.h](../src/scenario_editor_people.h) | 54 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_people_hooks.inl](../src/scenario_editor_people_hooks.inl) | 24 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_people_pages.inl](../src/scenario_editor_people_pages.inl) | 62 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_person_card.inl](../src/scenario_editor_person_card.inl) | 52 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_picture_many.inl](../src/scenario_editor_picture_many.inl) | 24 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_picture_page.inl](../src/scenario_editor_picture_page.inl) | 55 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_pins.h](../src/scenario_editor_pins.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_places_table.inl](../src/scenario_editor_places_table.inl) | 40 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_plates.inl](../src/scenario_editor_plates.inl) | 32 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_preset_places.inl](../src/scenario_editor_preset_places.inl) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_presets.inl](../src/scenario_editor_presets.inl) | 45 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_recent.inl](../src/scenario_editor_recent.inl) | 35 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_rows.cpp](../src/scenario_editor_rows.cpp) | 25 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_rows.h](../src/scenario_editor_rows.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_rules_hooks.inl](../src/scenario_editor_rules_hooks.inl) | 39 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_scenery.inl](../src/scenario_editor_scenery.inl) | 79 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_screen.inl](../src/scenario_editor_screen.inl) | 105 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_search.h](../src/scenario_editor_search.h) | 30 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_seat_page.inl](../src/scenario_editor_seat_page.inl) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_shape.inl](../src/scenario_editor_shape.inl) | 39 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_shapes.h](../src/scenario_editor_shapes.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_share.inl](../src/scenario_editor_share.inl) | 45 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_shelf.inl](../src/scenario_editor_shelf.inl) | 14 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_ship_hooks.inl](../src/scenario_editor_ship_hooks.inl) | 43 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_ship_marks.inl](../src/scenario_editor_ship_marks.inl) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_ship_models.inl](../src/scenario_editor_ship_models.inl) | 15 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_ship_page.inl](../src/scenario_editor_ship_page.inl) | 61 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_small_map.inl](../src/scenario_editor_small_map.inl) | 26 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_table.inl](../src/scenario_editor_table.inl) | 61 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_tactic_art.inl](../src/scenario_editor_tactic_art.inl) | 24 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_terrain.h](../src/scenario_editor_terrain.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_text.h](../src/scenario_editor_text.h) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_troop_hooks.inl](../src/scenario_editor_troop_hooks.inl) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_troop_page.inl](../src/scenario_editor_troop_page.inl) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_editor_ui.inl](../src/scenario_editor_ui.inl) | 347 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_extra_tactics.h](../src/scenario_extra_tactics.h) | 14 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_extra_traits.h](../src/scenario_extra_traits.h) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_force_model.h](../src/scenario_force_model.h) | 43 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_force_rules.h](../src/scenario_force_rules.h) | 23 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_form_art.h](../src/scenario_form_art.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_form_rules.h](../src/scenario_form_rules.h) | 40 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_guests.h](../src/scenario_guests.h) | 13 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_import.h](../src/scenario_import.h) | 15 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_seat.h](../src/scenario_seat.h) | 18 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_share.h](../src/scenario_share.h) | 23 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_ship_model.h](../src/scenario_ship_model.h) | 25 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_ship_rules.h](../src/scenario_ship_rules.h) | 14 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_start_model.h](../src/scenario_start_model.h) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_tactic_pictures.h](../src/scenario_tactic_pictures.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_tribe_model.h](../src/scenario_tribe_model.h) | 16 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenario_troop_rules.h](../src/scenario_troop_rules.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/scenic_model.h](../src/scenic_model.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_bake.hlsl](../src/season/season_bake.hlsl) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_bc.hlsl](../src/season/season_bc.hlsl) | 7 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_cloud_vs.hlsl](../src/season/season_cloud_vs.hlsl) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_engine.c](../src/season/season_engine.c) | 128 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_engine_v26.inc](../src/season/season_engine_v26.inc) | 100 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_rain.hlsl](../src/season/season_rain.hlsl) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_rain_drops.hlsl](../src/season/season_rain_drops.hlsl) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_rain_dropsb.hlsl](../src/season/season_rain_dropsb.hlsl) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_rainb.hlsl](../src/season/season_rainb.hlsl) | 22 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season/season_terrain.hlsl](../src/season/season_terrain.hlsl) | 34 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season_dxbc.h](../src/season_dxbc.h) | 9 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/season_mobility_shared.h](../src/season_mobility_shared.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/service_contracts.h](../src/service_contracts.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/settings_live.h](../src/settings_live.h) | 31 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/settings_live_signal.h](../src/settings_live_signal.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/ship_marks_data.inl](../src/ship_marks_data.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/sidecar_cache.h](../src/sidecar_cache.h) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/siege_guard_policy.h](../src/siege_guard_policy.h) | 28 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/sortie_policy.h](../src/sortie_policy.h) | 20 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/sortie_screen_bridge.h](../src/sortie_screen_bridge.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/split_module_api.h](../src/split_module_api.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/start_picture.h](../src/start_picture.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/start_state.h](../src/start_state.h) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/stat_growth.h](../src/stat_growth.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/stats200_tables.h](../src/stats200_tables.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/strategy_chain.h](../src/strategy_chain.h) | 8 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/sworn_union.h](../src/sworn_union.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tactic_memory_store.h](../src/tactic_memory_store.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tactic_priority_io.h](../src/tactic_priority_io.h) | 4 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tactic_priority_profile.h](../src/tactic_priority_profile.h) | 31 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tactics_policy.c](../src/tactics_policy.c) | 3 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tactics_policy.h](../src/tactics_policy.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/terrain_call_profile.h](../src/terrain_call_profile.h) | 17 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/terrain_core.h](../src/terrain_core.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/terrain_edit_bridge.h](../src/terrain_edit_bridge.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/terrain_edit_policy.h](../src/terrain_edit_policy.h) | 10 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/terrain_edit_stage.h](../src/terrain_edit_stage.h) | 12 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/terrain_rock_sites.h](../src/terrain_rock_sites.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/terrain_shape.h](../src/terrain_shape.h) | 48 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/trait_hover_profile.h](../src/trait_hover_profile.h) | 56 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/trait_hover_stage.h](../src/trait_hover_stage.h) | 5 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/traits9_screens.h](../src/traits9_screens.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/traits9_sites.h](../src/traits9_sites.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tribe_settle_model.h](../src/tribe_settle_model.h) | 1 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tribe_sortie_policy.h](../src/tribe_sortie_policy.h) | 2 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/troop_pictures_data.inl](../src/troop_pictures_data.inl) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tu_convenience_terrain.cpp](../src/tu_convenience_terrain.cpp) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tu_convenience_ui.cpp](../src/tu_convenience_ui.cpp) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tu_terrain_api.h](../src/tu_terrain_api.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/tu_ui_api.h](../src/tu_ui_api.h) | 0 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/unified_overlay_policy.h](../src/unified_overlay_policy.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/void_late_model.h](../src/void_late_model.h) | 18 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
| [src/wall_age_shared.h](../src/wall_age_shared.h) | 6 | 정책·자료구조·저장 형식·공통 보조 함수 | 현재 소스 또는 그 공통 정책/보조부; 연결은 매크로·등록표로 별도 판단 |
