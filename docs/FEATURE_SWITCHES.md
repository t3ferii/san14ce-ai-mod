# 기능별 켜기/끄기

개발 설치기 목록은 아래 표와 기능 카탈로그를 따른다. 설치·배포본의 기능 수는 CURRENT를 따른다. 기준은 `distribution/FeatureSelect.ps1`의 `$taskFeatureCatalog`, DLL 해석은 `src/native_core.inl::load_mod_features`, 로더 해석은 `src/module_loader.cpp`다. 배포 기본값과 현재 사용자 INI 값은 다르다.

설치기에서 바꾼 값은 다음 게임 실행부터 적용된다. 시작 화면 「모드」 탭에서 바꾸면 「바로」 줄은 곧바로, 「다시 시작 후」 줄은 다음 실행부터 적용된다([SETTINGS_LIVE](SETTINGS_LIVE.md)). `AI모드_설치관리자.exe`의 설정만 저장을 사용한다. 설치기는 `관리.ps1 -NonInteractive`에 적용/복구를 위임한다. 메뉴 밖 설정은 보존한다.

## 전체 목록

조조전 부대 UI 배치는 디스크의 화면 자료도 사용한다. INI를 직접 바꾸면 게임 종료 후 ‘설치 / 적용’을 실행한다. GUI의 설정만 저장은 설치된 동일 패키지·게임 종료 상태에서 배치도 동기화한다. [OFF·해제 복원 및 구형 INI 키 정리](CCZ_LAYOUT_SWITCH.md)를 참고한다.

| 탭 | 섹션.키 | 기본값 | 묶음 / 필요 기능 | 기능 |
|---|---|---:|---|---|
| 편의성 | game_flow.advisor_briefing | 1 | groups.convenience | 군사의 열흘 보고(시험, v14부터 기본 ON). 통지·보고를 알림함에 모음. 선택 창 유지, 다음 진행 때 초기화. 설명 |
| 편의성 | compat.scene_summary | 1 | groups.convenience + game_flow.advisor_briefing | 통합패치 4번 연출 생략의 턴 끝 결과 창 대신 군사 보고: SceneSkip.ini [SceneSkip] Summary=0(없으면 1로 기록). 장면 생략·카메라 고정·게임 이력 줄은 그대로 (compat1210d, 기본 1 = 우리 우선, 사용자 2026-12-10 「추천안대로」; 상대 모드가 이미 올라와 있으면 다음 시작부터) |
| 편의성 | game_flow.ambush | 0 | groups.convenience + game_flow.advisor_briefing | 매복기동: 매달 상순 군사 제안(5%+잃은 지역×10%) → 금 1000으로 티켓. 출진 화면 「군사제안수행」 토글(티켓 수만큼) → 60일 동안 컴퓨터 군단이 퇴각중으로 보고 무시, 기동력 절반. 근접 교전은 원작. 자세히는 docs/AMBUSH.md |
| 편의성 | real_estate.terrain_edit | 1 | groups.convenience + game_flow.advisor_briefing | 부동산 개발: 군사의 열흘 보고 창의 「부동산 개발」 버튼 → 보유 성 목록 → 성 선택 → 그 성의 지역내정에서 땅을 클릭해 지형 변경(무료·무제한). 일반 지역내정의 땅클릭은 원작 그대로. 바닥 재질·높이·부대 높이·나무·절벽·수면 즉시 반영, `.terrain` 보조 저장. 격류 흰 물살 미반영, 급류 이동불가 테두리는 재로드 후 표시 |
| 숨김·사용 중지 | diplomacy.diplomacy_overinvest | 0 | groups.convenience | v15.3: 원작 한도·표식 복원. 이전 값 1도 적용하지 않음 |
| 게임성 | diplomacy.diplomacy_counterturn | 1 | groups.convenience | 컴퓨터의 마지막 응답 뒤 플레이어 추가 군정 대응 1회 |
| 게임성 | stratagem.building_destruction_all | 0 | groups.convenience | 건물파괴 성공 시 선택 지역의 모든 적 군사시설·장애물·함정에 원래 피해량을 각각 적용. 성·관문·아군·동맹·중립 제외. 실패는 원작 처리, 플레이어·컴퓨터 공통. [설명](BUILDING_DESTRUCTION.md) |
| 게임성 | combat.district_intercept_block | 1 | 은퇴(2026-12-07). 2026-12-16부터 game_flow.district_policy가 대신함(옛 파일의 값은 읽지 않음) | 지원·내정 군단 출진 제한 (플레이어 2군단~): 지원=수송만, 내정=요격·점령·공격 출진 금지. 컴퓨터·직할·공격 방침·직접 명령·기존 야전부대 제외. 전투 DLL이 있으면 그 1EC890 훅이, 없으면 편의 DLL이 판정 |
| 전투 | groups.combat | 1 | — | 전투 AI 교정 전체 (SAN14_CombatAI.dll) |
| 전투 | combat.sortie_formation | 1 | 은퇴(2026-12-07, 모드 전투 지휘에 늘 켬) | 군세 출진 편성 (병력별 2~7부대·공성 진형·1,000명 지원) |
| 전투 | combat.departures | 0 | groups.combat | 정기 선제 출진 검토 (10일마다) — 사용 중지(2026-10-28) |
| 전투 | combat.group_advance | 0 | groups.combat | 집결 후 30일 정지 군세의 집단 진군 — 사용 중지(2026-10-28) |
| 전투 | combat.stationary_retreat | 1 | 은퇴(2026-11-30) | 같은 자리 40일 정지 부대 퇴각 → 전투 AI 재설계 1단계부터 늘 켬(스위치 없음, 주소 관문 83은 그대로) |
| 전투 | combat.morale | 1 | groups.combat | 사기 회복 우선 |
| 전투 | combat.tribe_full_sortie | 1 | groups.combat | 이민족 2만 명 출진: 이민족 세력이 영토에 들어온 부대를 막으러 낼 때 대장의 지휘 병력(최대 2만)까지 채움. 본성 2만은 남김. 다른 세력·도적은 원작 값. 게임 안 「모드」 창에서 바로 적용 (2026-12-16, s68) |
| 전투 | combat.support | 0 | groups.combat | 호위·동행 지원 요청 — 사용 중지(2026-10-28) |
| 전투 | combat.mission_v2 | 1 | 은퇴(2026-12-06, 항상 켬) | 전투 DLL 통합(COMBAT_REDESIGN 10.9 4단계)으로 항상 켬. 자식 키(거점 수복·관문 요격·조타 요격·성 병사 회수)는 부모 없는 전투 키 |
| 전투 | combat.ai_max_aggression | 1 | 은퇴(2026-12-07 → combat.aggression) | AI 호전성 최대 (궁극과 같은 공격 검토) |
| 전투 | combat.ai_wall_block | 1 | 은퇴(2026-12-07, 모드 전투 지휘에 늘 켬) | 컴퓨터 세력 방벽 건설 금지 |
| 전투 | combat.ai_build_control | 1 | 은퇴(2026-12-06, 항상 켬) | 전투 DLL 통합 1단계: 항상 켬. 컴퓨터 세력의 군사시설·함정은 모드 건설 장부(campaign_build_order가 쓴 명령)에 있는 것만 27AAC0이 허가한다. 원작 건설 명령은 계획·날마다 재확인(273AC0)·착공(28A200)에서 거절된다 |
| 전투 | combat.military_layer | 1 | 은퇴(2026-12-06, 항상 켬) | 전투 군세 모드 지휘(재설계 10절)는 전투 DLL 통합 4단계부터 항상 켬. 주소가 풀리지 않으면(feature_off 93) 원작 판단표 |
| 전투 | combat.siege_detachments | 1 | groups.combat | 공성 분견대(local367, 재설계 10.8): 레이어가 새 공성 군세를 맡으면 그 군세가 나온 성에서 통솔이 낮은 장수부터 1,000명 부대(추행·봉시·장사 중 가진 것, 산지 거점이면 장사 먼저)를 하나 보내(2026-12-28 전에는 3개) 목표 성 지역에 붙은 적·빈 거점(항구·성 지역 제외, 2칸 안 적 없음)을 점령한다. 점령하면 다음 빈 인접 거점, 남은 곳이 없거나 목표가 적대가 아니면 귀환. 성 병력 5,000 이상일 때만(4,000 이상 남김). 수복형 작업 부대(retake_adjacent 스위치와 무관). 플레이어 직할·위임 군단·이민족 제외 |
| 전투 | combat.officer_rotation | 1 | groups.combat | 안행·통솔 장수를 전선으로(전투 DLL 통합 3단계, [personnel] officer_rotation을 옮김): 컴퓨터 세력 하루 AI 차례에서 매월 상순(새 게임은 첫 달) 전선 도시의 공성군 편성 점수(sortie::power_roster)가 커지도록 맞교환, 안행 장수 먼저 |
| 전투 | combat.saturated_departures | 1 | 은퇴(2026-12-07, 모드 전투 지휘에 늘 켬) | 포화 출진(local351): 컴퓨터 성 병력이 70,000 이상이면 전선·후방을 가리지 않고 100칸 안에서 가장 가까운 적 성(이민족 성 제외)으로 성에 4,000만 남기고 모드 대열(최대 7부대, 공성 진형 8,000 상한)을 보낸다. 10,000 이상 더 보낼 수 있으면 같은 날 최대 3대열. 같은 성은 30일에 한 번(못 보냈으면 10일 뒤 다시). 출진한 군세는 다음 날부터 combat.military_layer가 지휘. 플레이어 직할·위임 군단·이민족 제외 |
| 전투 | combat.ai_catapult_block | 0 | 은퇴(2026-11-30) | 플레이어 성·관문 인접 지역 투석대 건설 금지 → combat.ai_build_control의 투석대 전면 금지로 대체 |
| 전투 | combat.siege_no_catapult | 0 | 은퇴(2026-11-30) | 컴퓨터 투석대 건설 금지 → combat.ai_build_control로 대체(지세연구 시정 멈춤 ai_policy_cap은 끔, 6단계에서 정리) |
| 전투 | combat.siege_no_watchtower | 0 | 은퇴(2026-12-07, 망루·투석대 늘 금지) | 컴퓨터 세력의 망루 건설 금지(원작·모드 모든 건설, local340부터 mission_v2와 무관) |
| 전투 | combat.siege_no_trap | 0 | 은퇴(2026-11-30) | 컴퓨터 함정 건설 금지 → combat.ai_build_control로 대체 |
| 전투 | combat.siege_no_build | 0 | 은퇴(2026-11-30) | 공성군세 시설 건설 끄기 → combat.ai_build_control(원작 군세 건설 출진·성 앞 진 거절, 모드 군악대는 유지)로 대체 |
| 전투 | combat.combat_cut | 1 | 은퇴(2026-12-07, 모드 전투 지휘에 늘 켬) | 컴퓨터 군세의 플레이어 병참선 차단 |
| 전투 | combat.hit_response | 1 | 은퇴(2026-12-07, 모드 전투 지휘에 늘 켬) | 피격 대응 (적 성·관문 피격 시 공성 고정, 피격 부대 보호) |
| 전투 | combat.obstacle | 1 | 은퇴(2026-12-07 → combat.neutral_wall) | 중립 장애물 파괴 판단 |
| 전투 | combat.wall_age_pick | 1 | 은퇴(2026-12-07 → combat.neutral_wall) | 중립건물 나이·대상 횟수로 부술 벽 고르기 (6칸 안, 사이드카 wallage) |
| 전투 | combat.wall_hold_chase | 1 | 은퇴(2026-12-07 → combat.neutral_wall) | 모드가 맡긴 중립 방벽 공격 중 추격 억제 (그 밖에는 저돌·교전 원작) |
| 전투 | combat.path_wall_siege | 1 | 은퇴(2026-12-07 → combat.neutral_wall) | 5번째 부대 중립 방벽 파괴에 소속 성의 충차 1·투석 1 동행 (건물당 2·세력 10부대, 1칸 연쇄, 사기 70 이하 군악대 회복; local316) |
| 전투 | combat.wall_age_siege | 사용 중지 | 없음 | local316에서 path_wall_siege로 바뀜 (예전: 3년 넘은 방벽에 매달 상순 공성병기 출진) |
| 전투 | combat.recall_veto | 1 | 은퇴(2026-12-07, 모드 전투 지휘에 늘 켬) | 갓 출진한 공격 군단의 회군 방지 |
| 전투 | combat.aggression | 1 | groups.combat | 컴퓨터 공격성(2026-12-07): 호전성 최대·공격 검토 70%·야전 퇴각 60%·원거리 시설 파괴·공성군 호위 요격(거리 2 고정)을 한 번에 켬 |
| 전투 | combat.neutral_wall | 1 | groups.combat | 중립 방벽 돌파(2026-12-07): 장애물 판단·방벽 돌파·방벽 나이 선택·충차·투석 동행·추격 억제를 한 번에 켬 |
| 편의성 | groups.convenience | 1 | — | 편의·게임성 기능 전체 (SAN14_Convenience.dll) |
| 편의성 | battle_rules.battle_rules | 1 | groups.convenience | 숙련 모드 공방 설정 + 인접지역 효과 |
| 게임성 | battle_rules.adjacency_ramp | 0 | groups.convenience | 인접 지역 효과 천천히 채우기: 0 끔, 1 지역마다 30일, 2 20일, 3 10일, 4 40일. battle_rules와 독립. SAN14F_adjacency.dll. 근거·원작 위치: src/native_adjacency_ramp.inl |
| 게임성 | battle_rules.facing | 0 | 은퇴(2026-12-28, scenario_editor.enabled를 따라감. 값은 시나리오가 정하고 정하지 않은 진형은 원작) | 진형 방향 전투: 진형마다 앞·옆·뒤, 공격할 수 있는 칸, 옆·뒤에서 맞을 때의 피해. 조조전·편집기·battle_rules와 독립. SAN14F_facing.dll. 근거·원작 위치: src/native_facing.inl, 값: src/facing_rules.h |
| 편의성 | compat.range_wedge | 1 | groups.convenience + battle_rules.battle_rules | 통합패치 33번(사거리)과 겹치면 우리 안행 사거리 쓰기: Range.ini [Range] BowNaval=2(표준, 투석은 그대로). 0이면 BowNaval>2일 때 우리 안행 7곳을 걸지 않고 설정 줄을 2에 고정 (compat1210g-10) |
| 편의성 | personnel.awards | 1 | groups.convenience | 명품창고·6슬롯·명품/관직 수여 |
| 편의성 | personnel.recruit | 1 | game_flow.advisor_briefing | 등용 조언 (등용 창의 군사 조언·세작 힌트·여러 명 등용, hireadv1218) |
| 편의성 | domestic.region_officers | 1 | groups.convenience | 월드맵 지역담당관 초상화 |
| 편의성 | domestic.region_officer_traits | 1 | (퇴역 12-07, v18.1부터 아래 키) | 지역담당관 이름 옆 내정 관련 개성 표시 |
| 편의성 | domestic.region_officer_trait_text | 1 | groups.convenience + domestic.region_officers | 내정 관련 개성 표시 (v18.1 pub1210-3) |
| 편의성 | domestic.area_direct | - | - | 은퇴(2026-12-27, march1227-1): `domestic.officer_quick`을 따라감. 거점 지역내정의 카메라 고정만 남음 |
| 편의성 | domestic.officer_quick | 1 | groups.convenience | 본성 내정 메뉴 모병·훈련담당 바로 임명·해임, 거점 지역내정 카메라 고정 (ui1213-2, ui1213-11 담당관 창, march1227-1, 바로 적용) |
| 편의성 | extensions.battle_deaths | 1 | groups.convenience | AI 전사 연출·게임 기록 |
| 편의성 | compat.battle_deaths | 1 | groups.convenience + extensions.battle_deaths | 통합패치 25번 전사와 겹치면 우리 것 쓰기(compat1210h 기본 1): 1이면 Layout이 시작 때 25번 BattleDeathNotices를 0으로 바꾸고 원래 값을 [compat] battle_deaths_prev에 적음(25번 나머지 유지), 0이면 되돌림. 25번 훅이 켜져 있으면 우리 전사 훅은 그 5곳 뒤에 이어 걸림(LAYOUT_CHAIN_RELAY). 옛 Patch27Features=0 기록은 한 번 되돌림. 빈 키 = 1 |
| 편의성 | officer_ui.loyalty | 1 | groups.convenience | 숨겨진 충성도 숫자 표시 |
| 편의성 | officer_ui.damage_preview | 1 | groups.convenience | 전투력대체 예상 피해량 |
| 편의성 | extensions.tooltip_collab | 1 | groups.convenience | 개성·전법 툴팁 + 콜라보 개성/전법 해금 |
| 편의성 | compat.collab | 퇴역 | — | 2026-12-11 compat1210g-07 「우리껄로해」: 고정 줄(우리 tooltip_collab이 켜져 있으면 늘 ModPackBridge [ModPack] Collab=0), [compat] 키 없음 |
| 편의성 | game_flow.speed_buttons | 1 | groups.convenience | 진행 속도 버튼 >>>>(×4)·>>>>>(×8) |
| 편의성 | compat.speed_buttons | 1 | groups.convenience + game_flow.speed_buttons | 통합편의 진행 배속·통합패치 31번 주메뉴 그래픽과 겹치면 우리 배속 버튼 쓰기: San14ModSettings.ini ProgressSpeedModule을 바꿈/되돌림(compat1210), 0 + 통합패치 설치면 설치기가 우리 배속 그림 4개를 뺌(compat1210h, 31번 자리). 빈 키 = 1 |
| 편의성 | compat.auto_personnel | 1 | groups.convenience + game_flow.auto_reward | 통합편의 2번(자동 포상·자동인사)과 겹칠 때: 상대 파일을 쓰지 않음(통합편의 자기 저장). 1 = 우리 포상·탐색 위임 돎, 0 = 통합편의가 있으면 우리 위임이 양보 (compat1210g-12) |
| 맵에디터 | scenario_editor.enabled | 1 (코드 0) | 없음 (groups와 무관, SAN14_ScenarioEditor.dll + SAN14_Layout.dll; 2026-12-04 「맵에디터」 탭 마스터, 그 전에는 편의성 탭) | 시나리오 편집기 4판(2026-12-02): 시작 메뉴 「시나리오 편집」(조조전 위, Convenience ccz_title이 이 키가 1이면 설치) → 원작 시나리오 목록 → 설정 화면 4개를 원작 결정으로 자동으로 넘김 → 실제 게임 지도 위 편집(편집기가 그린 군사보고풍 패널, 원작·모드 전략 화면 표시 숨김, 지도 클릭은 편집기만 받음, 시간 정지). 지형·영역·거점·무장(능력·충성·상성·개성·전법·이동·재야·사망·신세력)·세력 편집, 저장할 때 이름 바꾸기. 칠한 땅 그림은 편의성 묶음·부동산 개발과 관계없이 바뀜(2026-12-04, 편집기가 지형 엔진 사용자; AI 묶음이 모두 0이어도 로더가 편의 모듈을 불러옴). 「시나리오로 저장」 = 원작 목록 105~198(150~154 제외)에 새 항목, 공유 = `AI_TacticsMod\시나리오\*.s14scn`. 0이면 로더가 DLL을 불러오지 않고 메뉴 줄도 없음. `docs/SCENARIO_EDITOR.md` |
| 맵에디터 | scenario_editor.pack_seungrii | 0 (코드 0) | scenario_editor.enabled | 승리이 님의 커스텀 시나리오 23개를 시나리오 목록에 넣음(map1224-57). 훅 없음: 편집기가 목록을 읽을 때마다 키를 봄. 끄면 목록에서만 숨김. 확대전장 10개는 키 없이 늘 들어감 |
| 맵에디터 | scenario_editor.extra_traits | 퇴역 | 은퇴(2026-12-30, scenario_editor.enabled를 따라감) | 개성 356~1355를 추가 표로 씀(traits1227, SAN14_ScenarioEditor.dll). 원작 표와 세이브는 원작 번호만 가짐. 끄면 훅이 모두 빠지고, 추가 개성을 가진 무장은 그 개성의 바탕이 된 원작 개성으로(바탕이 없으면 개성 없음) 나온다. 바로 적용 |
| 맵에디터 | scenario_editor.extra_tactics | 퇴역 | 은퇴(2026-12-30, scenario_editor.enabled를 따라감) | 전법 256~1255를 추가 표로 씀(traits1227-6, 같은 DLL의 둘째 줄). 원작 표와 세이브는 원작 번호만 가짐. 끄면 훅이 모두 빠지고, 추가 전법을 가진 무장과 부대는 바탕이 된 원작 전법을 쓴다. 바로 적용. 편집기의 전법 화면에서 만든다(traits1227-9). 거점 전법과 전법서에는 원작 번호(빈 22칸 포함)만 들어간다 |
| 맵에디터 | compat.stats200 | 퇴역 | — | 2026-12-11 compat1210g-07 「시나리오에디터는 확실히 우리가 제어해야해」: 고정 줄(편집기가 켜져 있으면 늘 Stats200New [Mod] Enabled=0, 편의성 묶음 필요 없음) |
| 멀티플레이(퇴역) | multiplay.hotseat | 0 (2026-12-04 퇴역: 숨김, DLL이 읽지 않음, SAN14_Multiplay.dll 배포 안 함, 코드 유지) | groups.convenience (+ 탐색위임/포상위임 버튼 자리, SAN14_Multiplay.dll) | 2P 핫시트(시제품, 2026-11-24): 정보 → 세력 → 세력상세 창의 「2P 지정」 버튼(11번째)으로 고른 둘째 세력이 컴퓨터 대신 플레이어 차례로 들어온다. 메인 화면 「2P: 세력이름」은 표시용. 내 전략턴 뒤 그 세력의 전략턴이 열리고, 진행을 누르면 컴퓨터 턴·10일 진행. 선택은 세이브마다 사이드카 `.multiplay`에 저장. 세이브의 플레이어 세력은 바꾸지 않는다. 둘째 세력의 군사보고·턴 보고 없음. `docs/MULTIPLAYER_DESIGN.md` |
| 편의성 | game_flow.occupy_fast | 1 | groups.convenience | 거점 자동점령 연출 단축 (원작의 약 1/4) |
| 편의성 | game_flow.caravan_stay | 1 | groups.convenience | 교역 무장 소재 고정 (원래 도시에 남고 각자 도시로 귀환). 근거·원작 위치: src/native_caravan_stay.inl |
| 게임성 | game_flow.hire_editor | 1 | groups.convenience | 고용무장 편집기 (시작 화면 단추). 값은 `[hire_editor]` 절의 글 키 6개(count, traits_on, traits_off, traits_prob, stats, resign)에 있고 비어 있으면 원작값. 근거·원작 위치: src/native_hire.inl |
| 편의성 | game_flow.district_policy | 1 | groups.convenience | 지원·내정 군단 출진 제한 (플레이어 2군단~, 2026-12-16 s65에 새 키로 되살림): 지원 = 수송만, 내정 = 수송·건설만. 컴퓨터·직할·공격 방침·직접 명령·이미 나간 부대 제외. 전투 DLL이 올라와 있으면 그 1EC890 훅이, 아니면 편의 DLL이 판정. 코드 기본값 켬(옛 동작 유지), 모드 창에서 바로 적용 |
| 성능 | performance.fast_menu | 0 | groups.performance | 지도 메뉴 클릭 대기 감소 (메뉴를 닫은 뒤 바로 다음 클릭). 근거·원작 위치: src/native_fast_menu.inl **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.appear_batch | 0 | groups.performance | 부대 등장 묶음 처리 (전략중 뒤 0일 대기 단축) (2026-10-25) **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.area_index | 0 | groups.performance | 지역 칸 목록 캐시 (AI 건설 검사 가속): 원작 2C9E30과 같은 시설 수 판정, 맵 고정 지역 목록만 캐시 (2026-10-25) **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.rank_fast | 0 | groups.performance | 무장 이동 순위 비교 가속 (2026-12-03, local382): 세력단위무장이동 정렬의 비교 함수 97700이 비교마다 두 거점 무장 전원과 상성 등급을 다시 계산하지만, 두 무장에 같은 값을 더해 순서는 바뀌지 않는다. 그 계산을 빼고 같은 답을 낸다(local381 조조 한 턴 상성 목록 호출 162만 회·3.5초). 근거·원작 위치: src/native_rank_fast.inl, src/rank_fast.h **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.face_keep | 0 | groups.performance | 작은 무장 얼굴 상주 (깃발·선택·전략 화면). 최대 256명(약 600MB 이하), 상한이면 오래 안 쓴 얼굴부터 교체, 메모리가 부족하면(남은 램 1.5GB 미만; local336부터 사용률 85% 조건 없음) 절반을 해제하고 새로 붙잡지 않음. 적재 대기 중인 얼굴 제외, 메모리 확인 최대 10초 1회(사용자 결정 2026-10-25, 다른 PC 약 10턴 튕김 보고·원인 미확정, 상한 256 유지) **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.face_prefetch | 0 | groups.performance | 출진 지휘관 얼굴 미리 요청 (0일 대기 단축) (2026-10-25) **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.path_alt | 0 | groups.performance | 길찾기 지표 칸 가속, 컴퓨터 세력만 (2026-12-08). 아래 「길찾기 지표 칸 가속」 **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.sort_cache | 0 | groups.performance | 부대 정렬 통솔 기억 (2026-12-08). 아래 「부대 정렬 통솔 기억」 **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.path_city_ring | 0 | groups.performance | 성 7칸 우회 길찾기 (2026-12-09). 아래 「성 7칸 우회 길찾기」 **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 편의성 | officer_ui.stat_exp | 1 | groups.convenience | 능력치 경험치 표시 (오각형 그래프 숫자 뒤 /N%). 근거·원작 위치: src/native_stat_exp.inl |
| 편의성 | officer_ui.dispatch_days | 1 | groups.convenience | 파견 남은 일수 표시 (파견 목록에 귀환까지 N일). 근거·원작 위치: src/native_dispatch_days.inl |
| 편의성 | officer_ui.move_estimate | 1 | groups.convenience | 이동 예상 정확히 (2026-12-10 hl1210-4·hl1209-4; 흰 테두리는 indep1222-3부터 「모드 전투 지휘」 없이도 됨, 소요일은 report1222-3부터 SAN14F_info.dll이라 필요 없음): 흰 테두리 B7D0을 하루 이동 2DB9A0처럼 한 틱씩 120틱 걸어 셈(move1229-1, SAN14F_info: 26AB00은 서 있는 칸의 진형, 남은 점수 포함; 이 자리가 거절되면 기동력 두 호출 B8EF·B95A만 셋째 인수 1로), 출진 화면 소요일 267D90을 26AB00으로 한 틱씩 걸어 셈(ZOC·지금 칸 진형·남은 점수; 컴퓨터 호출자 CF150·267B80은 원작). 끄면 원작. 근거: src/native_move_outline.inl, src/native_sortie_links.inl, src/native_sortie_days.inl |
| 편의성 | officer_ui.route_display | 1 | groups.convenience | 아군 이동경로·소요일 표시 (2026-12-10 hl1210-12·13, 편의성 DLL, native_route_display.inl): (report1222-9부터 평소 지도에는 마우스를 올린 부대의 선과 이름표만, 목표 선택 화면은 전과 같음; report1222-12부터 자기 본거점 칸에 아직 서 있는 출진 부대(`2CB6C0`)는 마우스 없이도 회색 선과 「이름 N일」, 판단은 `route_display_rules.h`) 전략턴 동안 이동 명령을 받은 아군 부대(플레이어 세력)의 헥스 경로를 계산해 두고, 마우스를 올린 부대는 원작 두 번째 재질로 그리며 중계점마다 「N일」을 붙인다. 2026-12-10 hl1210-19·21부터 선은 원작 경로선 객체 `1944B0`(다리마다 하나, `78F3E0`과 같은 생성: 3F90E0 0xB0, 9A20, +0xA0=0, 굵기 `188E20(EAF0())`, 재질 `140C0`)이고 지도 틱이 매 프레임 `1969F0`으로 제출한다(원작 `CGameState` 슬롯 5 `44D210`·편집기 `7E1990`과 같음; 지도 틱을 부르는 바쁨 순회 `550830`이 `44D210` 안에서 원작 선 제출 `1887C0`·`188780` 바로 앞에 돌아 같은 단계다; 4 ms 안 두 번째 제출은 건너뜀). 3D 장면 안이라 메뉴·창이 가린다. 색은 원작 함수에 입력이 없어 원작 재질 그대로다. 선 객체는 `CUserStrategyState`가 맨 위이고 모달(`572480`)이 없을 때만 만든다. 다른 상태(편집기·창)나 모달이 보이면 다음 틱에 `196AD0`·`3F9170`으로 지운다(끝 칸 표시 참조 개수를 짝 맞춰 돌려줌). 순 끝에 사용자 상태가 빠지면 틱이 돌지 않아, 객체는 제출 없이 다음 플레이어 순에 다시 만들 때까지 남는다(`route_display_gap`). 지도에서 원작 `1887C0`이 마우스 올린 부대의 직선을 그리는 동안 `12CA0`이 끝 칸 표시를 모두 그리므로, 우리 선 끝 칸 표시(종류 0)도 함께 보일 수 있다. 확대가 150 ms 멈추면 새 굵기로 다시 만든다(틱마다 2 ms 예산). 마지막 칸에 「주장 이름 N일」. 경로는 `303EA0`과 같은 모양(244D0 경로 객체, 9580 사본, `185710` 개수 1, 행동 0xF면 2 아니면 1, 슬롯 0)으로 다리마다 찾고, 칸 위치는 `189A40`(높이 캐시 `*1BB6D50`, UI `4A2CC0`과 같음). 일수는 출진 소요일과 같은 걸음(move_days_core.inl)으로 int(틱/12). 경로 편집 중(편집기 = `CStrategyUnitTargetState`)에는 출진 패널이 부대마다 센 값(`sortie_days::days`, 같은 DLL의 native_sortie_days.inl; report1222-3부터 다른 스위치가 필요 없음)으로 중계점마다 「N일」, 목적지에 패널과 같은 일수를 쓴다. 부대마다 다르면 「10~15일」처럼 범위. 중계점 = 편집기가 찾은 구간(`7C5000`)이 끝나고 다음 구간이 시작하는 칸. 이름표는 메뉴가 없을 때만 보인다: 지도 이름표는 250 ms 안의 지도 틱이 `CUserStrategyState`를 맨 위에서 모달 없이 봤을 때, 편집 이름표는 편집기 상태를 맨 위에서 모달 없이 봤을 때. 진단: `route_display_refresh`(경로 있는 부대, 탐색, 실패, 10초마다), `route_display_army`·`route_display_stops`·`route_display_targets`·`route_display_walk`(hl1210-20, 부대 명령 서명(행동·목표·중계점·`2B7450` 두 답·다리·성공; 칸·날짜 빼고)이 바뀐 재구성마다 4줄, 처음 400줄: 칸·행동·목표 종류와 번호·중계점 5개·`2B7450` 두 답·찾은 다리·칸 수·마지막 일수·걸음 실패·총 틱·마지막 걸음 점수와 비용), `route_display_edit`(부대|중계 이름표<<8|구간<<16, 패널 최소|최대<<16, 칸|다른 경로 부대<<16, 이름표가 바뀔 때), `route_display_native`(원작 선이 그려질 조건 비트·선 객체 수·경로 있는 부대, 비트가 바뀔 때), `route_display_line`(첫 20번 생성: 부대|다리<<16, 칸|구간 수<<16, µs), `route_display_width`(굵기×1000, 다시 만든 객체, 산 객체), `route_display_submit`(틱|제출<<16, Present|4 ms 건너뜀<<16, 객체|상한<<12|최대 µs<<16, 10초마다; Present 수는 그리기 확인 호출 수라 프레임 수가 아님 — local518 판 2032·1584 대 제출 495·730), `route_display_gap`(틱 공백 ms, 남은 객체, 날짜: 1초 넘게 틱이 없다가 돌아왔을 때), `route_display_panel_ready`/`_missing`, `route_display_draw`(이름표 그리기: 프레임, 평균 µs, 최대 µs|정점<<12, 30초마다), `route_display_broken`(1 편집 구간, 2 맵 틱, 3 장치, 4 그리기). 끄면 탐색·그리기 없음. (2026-12-10 hl1210-22·23) 모든 지도 선은 원작 편집기가 쓰는 재질 1(`140C0`=1)로 그린다(재질 0은 산에 묻힘); 마우스 올린 부대는 1.5배 굵게. 중계점 고리: 매 프레임 제출 뒤 `1887C0`의 목록(`441FE0` +0x20~+0x28)이 비고 표시 단일체(`189C30`)의 +0x20 목록(재질 1 표시)이 비었을 때만 `12CA0`을 부른다(`route_display_rings`). 이름표는 칸마다 하나: 목적지와 두 경로가 처음 만나는 칸에 「이름 N일」을 도착 빠른 순 셋까지(외 N명), 같은 칸에서 함께 떠난 경로는 처음 함께 지나는 중계점. 편집 「N일」은 패널 셈이 40 ms 멈춘 뒤 바꾼다. 진단 `route_display_material`(편집기 선과 우리 선의 재질·종류·높이). (hl1210-29·31·32) 마우스 올린 부대 선은 굵게 대신 노란색: `12DB0`의 `BD3F50` 호출 3곳(+0xE3·+0x341·+0x361)이 넘기는 색(ARGB, 원래 늘 0xFFFFFFFF)을 우리가 그 부대를 제출하는 동안만 0xFFFFD040으로. 원작 마우스 직선(`187E90`의 `18B750` 호출 +0x450·+0x46C, 성을 가로지르는 노란 별·짧은 선)은 우리가 경로를 그리는 아군 부대만 건너뜀. 이름표는 부대마다 상자 하나, 빠른 부대가 아래(넷 넘으면 셋 + 외 N명). 로그 `route_display_links`·`route_display_straight_skip`. (hl1210-33·34) 재질 1은 색을 곱하지 않아(local521) 마우스 올린 부대 선은 원작이 객체별 색과 함께 쓰는 재질 +0x428로 바꿔 노란색. 지도에서 중계점 고리(12CA0) 그리기 없앰. 지도 이름표 = 목적지만; 겹치는 칸 상자는 한 부대의 목표선택(경로 편집) 화면에서 그 부대 편집 경로와 다른 부대 경로가 처음 만나는 칸에만. (hl1210-36·37) 마우스 올린 부대 선은 재질만 0(노랑)으로 바꿈 — 원작 경로 편집기가 선택 부대 선을 노랗게 하는 방식(7E8440 모드 0·2 → 7CDE00 → 196AA0 = 140C0, 같은 1944B0 객체·인자). 12DB0 색 칸 연결(local521·522)은 없앰. (hl1210-43·45) 모든 부대 선 끝·중계에 원작 큰 동그라미(1944B0 끝 표식): 평소 회색(p4=1), 마우스 올린 부대는 선·동그라미를 노란색(p4=0)으로 다시 만든다; [0]은 900. (hl1210-44) 목표선택 화면에서는 겹침 상자에 나온 부대들의 선만 회색으로. (hl1210-46) 동그라미는 우리 전용 표식 목록(98A0)에 넣고 매 프레임 12CA0로 그린다(원작 목록은 원작이 비움). (hl1210-50) 라벨 그림판은 1024×1024 하나에 그린 상자를 모두 남기고(모양+글자 열쇠), 처음 나오는 글자만 GDI로 그려 넣는다; 로그 `route_display_atlas`. (hl1210-51~53) 원작 줌 단계(EAF0, 0 가장 가까움~6) 5 이상이면 선·동그라미·라벨을 숨기고 줌인하면 다시 보인다(선 객체는 그대로 둠); 로그 `route_display_zoom`. (hl1210-40·42) 선 제출은 원작처럼 44D210의 1887C0 호출 바로 뒤(같은 스레드)에서 한다(호출 자리 연결 `44D210+0x516`, 지도 틱과 잠금 하나). 로그 `route_display_threads`, 진단 빌드만 `route_display_probe_*`. |
| 편의성 | officer_ui.encircle_helper | 1 | groups.convenience | 포위점령 도우미 (encircle1218, SAN14F_encircle.dll): 전략턴 대기 지도, 군주 중랑장 이상에서 오른쪽 위 버튼 줄의 포위점령 버튼으로 열고 닫음(처음 줌아웃해도 열림), 창은 우측 하단(encirclebtn1224), 시나리오 편집기 화면에서는 숨김; 창과 지역 테두리. 훅 = 버튼 줄의 만들기·없애기(Layout `encircle_button`), 땅 칠하기 `18D6E9`(`encircle_ground`). 계산은 공용 헤더 src/encircle_core.h. 근거: src/native_encircle.inl |
| 편의성 | officer_ui.group_board | 1 | groups.convenience | 여러 부대 이동 클릭 줄이기 (groupmove1224, SAN14F_info.dll; 대열 유지 기능이 아님, 이동은 원작대로): 부대 2개 이상을 고르면 왼쪽 목록과 12시 초상화가 뜨고, 초상화를 칸에 끌어 놓아 무장마다 원작 명령 메뉴로 명령을 정함. 훅 7자리 7E5B22·7EA109·7E577B·7E1D64·7E1D06·7EE991·7EEB13. 근거: src/native_group_board.inl, docs/GROUP_BOARD.md |
| 편의성 | officer_ui.board_routes | 1 | officer_ui.group_board | 여러 부대 이동의 자리 바꾸기·길 나누기 (명령 결정 때 한 번 계산, 훅 없음). 근거: src/group_board_route.h |
| 편의성 | officer_ui.mediation_plus | 1 | groups.convenience | 중개 확장 (의형제 3인, 일부다처, 이혼). 근거·원작 위치: src/native_mediation_plus.inl |
| 편의성 | officer_ui.drag_learn | 1 | groups.convenience | 전법서 습득 다중 선택 (여러 무장 × 여러 전법서 한 번에). 근거·원작 위치: src/native_drag_learn.inl |
| 편의성 | compat.drag_learn | 퇴역 | — | 2026-12-11 compat1210g-07: 고정 줄(우리 drag_learn이 켜져 있으면 늘 DragLearn [Mod] Enabled=0) |
| 편의성 | officer_ui.lord_change | 1 | groups.convenience | 시작 전 군주 변경 (세력 선택 하단 「반란」 버튼). 근거·원작 위치: src/native_lord_change.inl |
| 편의성 | officer_ui.officer_filter | 1 | groups.convenience | 무장 목록 찾기 패널 (무장 고르는 목록 오른쪽, 원작 화면 자료로 만든 창: 검색어·찾는 곳·능력 80·충성·부상 조건). 화면에 보이는 줄만 거른다. 화면 자료 KTID A3B4A82E·A8EDFDA8도 이 키를 따른다(SplitManage). 근거: docs/NATIVE_PANELS.md, src/native_officer_filter.inl |
| 편의성 | officer_ui.tactic_priority | 1 | groups.convenience | 출진 화면 전법 우선순위·출진 기억 (그리드 팝업으로 순위 지정, 무장별 「출진 기억」 토글은 세이브별). 칸 마우스오버 전법 설명은 `extensions.tooltip_collab`(trait-hover)가 켜져 있을 때만 나오며, 꺼져도 순위·기억은 동작한다(소프트 의존, Requires 아님). 원시값 `[tactic_priority] profile=`(v2). 근거: docs/TACTIC_PRIORITY.md, src/native_tactic_priority.inl, src/native_tactic_priority_grid.inl |
| 편의성 | extensions.scenery_skip | 1 | groups.convenience | 명승지 연출 생략 |
| 편의성 | officer_ui.unified | 0 (사용 중지) | — | 통합 인사·무장 검색·출진 전법 자동 선택 — 2026-11-03 개발 중지로 제거, 이전 설정이 1이어도 꺼짐 |
| 성능 | groups.performance | 1 | — | 게임 렉 제거(2026-12-09 사용자 「스위치 다 퇴역시키고 렉제거 하나로」): 이 키 하나가 아래 가속을 모두 켜고 끈다 — 길찾기 가속(지표 칸·성 7칸 바로잡기·부대 정렬 통솔 기억 포함), 무장 이동 순위, 이름 탐색, 거리, 지역 칸 목록, 화면 레이아웃 보관, 지도 메뉴 대기, 부대 등장 묶음, 얼굴 상주·미리 요청, 빠른 자동저장, 전략중 세력 사이 대기 줄이기(2026-12-09 perf1209-2, 키 없음, 근거 src/native_progress.inl·src/strategy_chain.h). 끄면 모두 원작 |
| 성능 | compat.fast_menu | 1 | groups.performance | 통합패치 30번(메뉴 빠르게)과 겹치면 우리 렉 제거 쓰기: ExtBridge.ini [Ext] FastMenu=0(메뉴 대기 fast_menu·화면 붙잡기 layout_keep 둘 다 양보 해제). 렉 제거 자체의 키는 여전히 groups.performance 하나 (compat1210d, 기본 1 = 우리 우선, 사용자 2026-12-10 「추천안대로」; 상대 모드가 이미 올라와 있으면 다음 시작부터) |
| 성능 | performance.distance | 0 | groups.performance | 거리·AI 진입 계산 가속 **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.name_lookup | 0 | groups.performance | 원작 이름 탐색 가속 **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | performance.layout_keep | 0 | groups.performance | 화면 레이아웃 보관 (턴 전환 로딩 단축) **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | game_flow.fast_save | 0 | groups.performance | 빠른 자동저장 압축 **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 성능 | progress_native.geometry | 0 | groups.performance | 거리 계산 세부 가속 **2026-12-09 은퇴: 「게임 렉 제거」(groups.performance)에 합침, 키를 읽지 않음.** |
| 게임성 | stratagem.building_destruction_all | 0 | groups.convenience | 건물파괴 지역 전체 피해 |
| 게임성 | combat.district_intercept_block | 1 | 은퇴(2026-12-07). 2026-12-16부터 game_flow.district_policy | 지원·내정 군단 출진 제한 (플레이어 2군단~) |
| 게임성 | personnel.merit | 1 | groups.convenience | 논공 친애 확장 |
| 게임성 | personnel.awards_ai | 1 | groups.convenience | 컴퓨터 명품 자동 배분 (2026-12-07 명품창고와 분리: 창고를 꺼도 컴퓨터 세력만 창고 계산·배분) |
| 게임성 | personnel.recruit_ai | 1 | groups.convenience | 컴퓨터·위임 군단 등용 시도 제한 |
| 게임성 | personnel.injury | 1 | groups.convenience | 부상 무장 보호 |
| 게임성 | personnel.injury_herbal | 1 | groups.convenience | 컴퓨터 세력 본초학 시정 자동 배치 |
| 게임성 | personnel.governor_lead | 1 | groups.convenience | 컴퓨터 도시마다 통솔 50 이상 상위 3명에게만 【태수우선】(날마다, AI 턴 날 제외, 출진 중 유지), 태수는 원작이 원작 때·규칙으로 정함, 태수는 탐색 안 함 (local362, local363) |
| 게임성 | domestic.domestic | 1 | groups.convenience | 자동 내정 — 상업·농업·병영 중 낮은 개발부터 균형 개발 |
| 게임성 | compat.domestic_selection | 1 | groups.convenience + domestic.domestic | 통합패치 22번 AI 내정 순환과 겹치면 우리 자동 내정 쓰기: DomesticAI.ini [DomesticAI] AiRotate=0(모듈은 남고 원래 호출이 그대로 지나감) (compat1210d, 기본 1 = 우리 우선, 사용자 2026-12-10 「추천안대로」; 상대 모드가 이미 올라와 있으면 다음 시작부터) |
| 게임성 | domestic.domestic_direct | 0 | groups.convenience + domestic.domestic | 1군단(군주 직할) 자동 내정 |
| 게임성 | domestic.domestic_free | 1 | groups.convenience + domestic.domestic | 지역담당관 자동 임명 명령서 비용 0 |
| 게임성 | domestic.population | 1 | groups.convenience | 인구 월간 증가 4배 |
| 게임성 | compat.population | 1 | groups.convenience + domestic.population | 통합패치 28번(인구 보너스)과 겹치면 우리 인구 배율 쓰기: ExtBridge.ini [Population] Bonus=0(WarLoss 그대로). 0이면 Bonus가 켜져 있을 때 우리 배율이 쉼 (compat1210g-11) |
| - | (메모) compat1212-22 | - | - | 통합패치 호환 작업 중지: [compat] 줄은 merit_gacha 하나만 남고 나머지 선택 줄(range_wedge·battle_deaths·speed_buttons·scene_summary·auto_personnel·fast_menu·domestic_selection·population)은 퇴역. 고정 줄(우리 고정)도 모두 통합패치 우선으로 바뀌어 우리 기능이 양보한다. 예전에 쓴 상대 값은 다음 시작 때 되돌린다. |
| 게임성 | compat.merit_gacha | 0 | groups.convenience + personnel.merit | 통합패치 13번(논공 개성 가챠)과 겹치면 우리 논공 쓰기: MeritTraits.ini [Mod] Enabled=0(원래 값은 [compat] merit_gacha_prev). 0(기본, compat1212-18 「대부분이 논공의 개성가챠 기능을 쓸려고」)이면 원래 값을 돌려주고 13번이 있으면 우리 논공 확장이 쉰다(compat1212-16). 14번 개성·전법 마우스 설명은 키 없이 우리 툴팁이 켜져 있으면 늘 끈다(ModPackBridge [ModPack] TraitHover=0). |
| - | (키 없음) 4번 연출 생략 고정 끔 | - | game_flow.advisor_briefing | compat1212-18: 군사 보고가 켜져 있으면 SceneSkip.ini [Mod] Enabled=0(원래 값은 [compat] scene_skip_prev). 재해·등용·보물 장면은 우리 군사 보고가 맡는다. |
| - | (키 없음) 통합편의 거리 표 답 | - | groups.performance | compat1212-18: 통합편의 2번 자동 인사가 부르는 도시 거리(2AEC00)를 원작 거리 표 값으로 답한다(통합편의 시작 비교 뒤에 건다). 다른 호출은 원작 그대로. |
| (퇴역) | extensions.traits9 | - | scenario_editor.enabled | 개성 9칸: 2026-12-06 맵에디터에 통합, 편집기가 켜지면 늘 켜짐 |
| (퇴역) | extensions.stats200 | - | scenario_editor.enabled | 능력치 상한 200: 2026-12-06 맵에디터에 통합, 편집기가 켜지면 늘 켜짐 |
| 게임성 | extensions.stats200_growth | 1 | 은퇴(2026-12-07, 시나리오 편집기에 포함) | 능력치 100 이후 자연 성장 — 편집기를 켜면 늘 켬 |
| 게임성 | extensions.duel_multi | 0 | 은퇴(2026-11-22) | 다중 일기토 — 시험(v16.6~local297: 인접 아군 최대 2명씩, 뒤 짝 동시 1:1, 5합마다 교대) → 사용자 「다중일기토 삭제」로 삭제. DLL은 읽지 않고 일기토는 원작 1:1. 대기 무장 장면·대기 체력바·결과 훅·줌은 릴레이 일기토(diagnostics.duel_manual_test)가 씀. 근거: 옛 MULTI_DUEL.md(은퇴, 마지막 커밋은 HISTORY.md) |
| 게임성 | extensions.duel_relay | 0 | groups.convenience | 릴레이 일기토 (삼11식, 최대 3:3) — 시험(v16.7~, local298~309 진단판 `diagnostics.duel_manual_test`): 플레이어가 낀 일기토에 양쪽 2칸 안 같은 세력 지휘 무장 최대 2명씩이 대기 무장으로 나오고, 1합씩 반실시간으로(합 사이 짧은 대기, 시작·필살·교대·난입 때 확정 대기) 삼11 규칙 엔진이 최대 30합 진행. 값 1 = 난입 50%, 2~6 = 0~40%, 7~10 = 60~90%, 11 = 100%(v18.6부터 처음 켤 때의 값). 자동 = 컴퓨터가 고름(짧은 대기 없이 이어짐). 결과는 싸운 무장 모두가 편의 사기·공적·부상(패자 체력 ≤ 60, 승자 ≤ 30), 포획·사망은 마지막 패자만. duel_multi 모듈은 이 키만으로 설치. 근거: docs/MANUAL_DUEL.md 10절 |
| 게임성 | extensions.duel_relay_gap | 0 | groups.convenience / extensions.duel_relay | 릴레이 일기토 짧은 대기 길이(v16.7~): 0~5 = 0.25 / 0.5 / 0.75 / 1.0 / 1.25 / 1.5초, 6 = 없음(local312, 바로 다음 합·난입 때만 확정 대기)(설치기 드롭다운, 기본·키 없음 = 0.25초). 근거: docs/MANUAL_DUEL.md 10-14·10-15·10-18 |
| 게임성 | extensions.duel_relay_join | 5 | groups.convenience / extensions.duel_relay | 릴레이 일기토 난입 확률(local313~): 0~10 = 0~100%(10% 단위, 설치기 드롭다운, 기본 50%). 편마다 2칸 안 무력 순 최대 2명에게 장면 시작 때 한 번씩 묻고, 거절하면 그 자리는 비고 다시 묻지 않음. 릴레이 일기토가 꺼지면 읽지 않음 |
| 게임성 | extensions.duel_relay_cam | 1 | groups.convenience / extensions.duel_relay | 릴레이 일기토 전투 카메라·타격감(local447~): 첫 대기부터 일기토 끝까지 플레이어 쪽 옆 카메라 하나(1:1 1200·여럿 1800, 0.3초 스프링, 화면 밖 무장이 있으면 다음 합 경계에서 한 번 1.25배), 맞는 순간 50~83ms 멈춤·흔들림, 회심·반격·필살·무쌍·마지막 합은 −15% 당김. 코드 기본 0. 근거: docs/MANUAL_DUEL.md 10-20 |
| 기타(개발용) | groups.diagnostics | 1 | — | 개발용 기능 전체 |
| 기타(개발용) | diagnostics.enabled | 0 | groups.diagnostics | 진단 로그 기록 (SAN14_*.log) |
| 기타(개발용) | diagnostics.reuse_handle | 1 | groups.diagnostics | 로그 파일 핸들 재사용 |
| 기타(개발용) | diagnostics.ai_trace | 0 | groups.diagnostics | 원작 AI 행동 추적 (CSV) |
| 기타(개발용) | diagnostics.ai_trace_original | 0 | groups.diagnostics + diagnostics.ai_trace | 원작만 추적 (모드 훅 연결 안 함) |
| 기타(개발용) | diagnostics.ai_trace_capture | 0 | diagnostics.ai_trace_original | 처음 실행된 원작 함수의 턴 포착 (INT3·메모리 복제, 진단 빌드만, local343) |
| 기타(개발용) | diagnostics.ai_trace_seed | 0 | diagnostics.ai_trace_original | 난수 고정: 새 게임 씨앗·CRT srand·새 무장 능력치 굴림의 남는 스택 값을 정한 수로 둠 (0 = 끔, 1 = 내장 씨앗, 그 밖의 수 = 그 씨앗, local371) |
| 기타(개발용) | diagnostics.duel_multi_test | 0 | 은퇴(v16.6) | 다중 일기토 관문 실험(local274~288, 진단 빌드 전용) → v16.6에서 extensions.duel_multi로 옮겼고 그 기능도 2026-11-22 삭제 |
| 기타(개발용) | diagnostics.duel_multi_motion | 0 | 은퇴(v16.6) | 세운 무장이 같은 편 대표의 동작을 따라 함 → v16.6부터 늘 켬 |
| 기타(개발용) | diagnostics.duel_manual_test | 0 | 은퇴(v16.7) | 삼11식 릴레이 일기토(local298~309, 진단 빌드 전용) → v16.7에서 extensions.duel_relay로 옮김(이 값은 읽지 않음) |
| 기타(개발용) | diagnostics.duel_manual_gap | 4 | 은퇴(v16.7) | 릴레이 일기토 짧은 대기(local308~309) → v16.7에서 extensions.duel_relay_gap으로 옮김(이 값은 읽지 않음) |
| 기타(개발용) | diagnostics.layout_wait | 0 | groups.diagnostics | 화면 레이아웃 대기 기록 |
| 기타(개발용) | diagnostics.native_panel_test | 0 | groups.diagnostics, officer_ui.officer_filter | 원작식 시험 창: 지도 화면에서 Ctrl+Shift+F11 → 원작 틀 820x600 창(탭 2·버튼 2, 화면 자료 KTID 52337EC8 `06_07_03_item_en`). 새 이름 불러오기·틀 늘이기 확인용(docs/NATIVE_PANELS.md 4절) |
| 기타(개발용) | diagnostics.day_stage | 0 | groups.diagnostics | 하루 처리 단계 기록: 하루 처리 단계별 머문 시간·계산 시간(day_stage), 진단판·진행 속도 버튼 필요 (2026-10-25) |
| 기타(개발용) | diagnostics.cost_profile | 0 | groups.diagnostics | 함수 시간 측정 (CSV): 공유 비용 장부 cost_ledger_*.csv(2026-11-24: 모든 DLL 한 스택, 자기 시간을 모드 자체·원작 단독·모드 경유 원작·모드가 추가한 원작·대기로 한 칸씩, 측정비용=호출×pair_ns, 요약 `tools/cost_ledger_report.py`; local322: 원작을 감싸는 모드 구간 안의 원작 호출은 `<이름>:original`(물 효과 시간·그리기, AI 조건, 레이아웃 로드, 메시지 창=플레이어 대기, 나무, 텍스처 생성, 지역 무장 화면, Present), 원작 판단 노드는 원작 단독(모드 훅이 먼저 있던 칸만 모드), 길찾기는 `path_fast:unit/cell_found/none`(부대 탐색/칸 비용 조회 × 경로 있음/없음); local323: 길찾기 호출자 `pc:<u|c>:<x|w|m>:<자리>`, 모드 경로 재계산 `mod_repath:<파일>`, 화면·날짜 스레드 대기 집계 wait_census_*.csv(20ms마다 읽기, 10초 창)), function_cost_*.csv(모드 함수), node_cost_*.csv(원작 판단 노드), 부대 깃발 얼굴 지정 1B91E0 호출 지점 7곳(face_1B91E0_*, 2026-10-25), 원작 하루 진행 44DEE0의 단계 호출 33곳·순/월 처리 7곳(day_c*/xun_*/month_*, local159), 50ms 이상 걸린 최상위 범위의 자식별 시간(function_stall_*.csv, local159), 화면 멈춤(Present 간격 80ms 이상) 때 렌더·하루 진행·창·바쁜 스레드의 호출 스택 표본(render_stall_*.csv, local203, 읽기만 함, 요약 `tools/render_stall_report.py`), 진단판에서만 동작 local325: 멈춤 표본기 스레드 목록 2초 선갱신·30ms 간격·게임 프레임 있는 모든 스레드·사이클 기준 바쁨·#gaps 길이 분포. |
| 기타(개발용) | diagnostics.area_index_verify | 0 | groups.diagnostics | 진단판 매 호출 원작 결과 대조, 불일치 기록 후 원작 결과 반환 (2026-10-25) |
| 기타(개발용) | diagnostics.scenario_editor_verify | 0 | groups.diagnostics (+ diagnostics.enabled로 로그 기록, SAN14_ScenarioEditor.dll) | 시나리오 편집기 검증(local377, 2026-12-03): 편집 시나리오 새로시작 = 저장 때 만든 기대값 표(`AI_TacticsMod\data\scenario_editor\verify\<파일>.check`)와 비교, 편집 세이브 불러오기 = 고정 편집 값과 비교, 편집하지 않은 게임 = 원래 값으로 돌아왔는지 비교, 매 플레이어 턴 무결성 규칙 8개. 배포판(NO_RUNTIME_LOG)에서는 코드가 빠짐. `docs/SCENARIO_EDITOR.md` 검증 절 |
| 기타(개발용) | diagnostics.path_count | 0 | groups.diagnostics | 경로 탐색 호출 횟수 기록: 진단 로그 ON 및 기존 세력 AI 시간 래퍼 필요(cost_profile=1), 원작 경로·결과 변경 없음 (2026-10-25) |
| 기타(개발용) | diagnostics.gpu_profile | 0 | groups.diagnostics | GPU 시간 기록 |
| 기타(개발용) | progress_native.profile | 0 | groups.diagnostics | AI 진행 함수 시간 기록 |
| 기타(개발용) | diagnostics.army_mod_label | 0 | groups.diagnostics | 부대 깃발 옆 모드 지휘 기록(2026-12-07, COMBAT_REDESIGN 10.10): 마우스를 올린 부대의 출진 이유·지휘 임무·지금 명령의 주인(모드/원작)·중계점·최근 모드 판단 6줄 |

## 해석과 종속 관계

2026-12-07 편의성·게임성 정리: 논공 친애(`personnel.merit_friendship`)·군주 가족(`personnel.merit_bond16`)은 은퇴(아무도 안 씀, 코드는 보관 폴더로). 능력치 100 이후 성장(`extensions.stats200_growth`)은 시나리오 편집기에 포함(편집기를 켜면 늘 켬). 컴퓨터 명품 자동 배분은 명품창고와 분리(창고를 꺼도 컴퓨터 세력만 창고 계산·배분, 플레이어 명품은 건드리지 않음). 안 될 등용 생략·본초학 시정은 상속 표시를 없앤 독립 항목. 게임성 탭은 전투 규칙 → 인사 → 내정 → 컴퓨터 세력 AI 순.

2026-12-07 전투 탭 정리(사용자 「하나로 묶어」): `groups.combat`은 「모드 전투 지휘」다. 플레이어가 고르는 하위 스위치는 사기 회복, 거점 수복, 공성 분견대, 관문 요격, 조타 요격, 장수 전선 배치, 전법 우선순위(종속: 전법 발동률 균형 `combat.ai_tactic_rate` — 스위치 + 목록 1 플레이어를 컴퓨터 수준 / 2 컴퓨터를 플레이어 수준, 기본 꺼짐), 컴퓨터 교역, 이민족 성 공격 금지, 중립 방벽 돌파(`combat.neutral_wall`), 컴퓨터 공격성(`combat.aggression`)이다. 출진 편성·병참선 차단·피격 대응·병참 잇기·포화 출진·성 병사 회수·회군 방지·고용무장 선별·방벽 건설 금지·장사·사이 숲·산 경로·위임 군단 방침 지키기는 모드 전투 지휘에 늘 켜진다(키 은퇴, 읽지 않음). 묶인 옛 키도 은퇴했다. 새 두 키의 코드 기본값은 끔(안전 값), 설치기 기본값은 켬이다.

- 키 우선순위: `[해당 섹션] 키` → 이전 `[features] 키` → 상속값/기본값. `recruit_ai`, `injury_herbal`는 키가 없는 옛 파일에서 각각 recruit/injury 값을 상속한다(`captive_dialog`는 2026-11-06 삭제, 옛 키는 무시). **상속은 필수 종속과 다르다.**
- 필수 종속은 DLL에서 부모와 AND한다: region_officer_trait_text→region_officers, domestic_free/direct→domestic, stats200_growth→stats200, ai_trace_original→ai_trace, ai_trace_capture→ai_trace_original. 설치기는 체크할 때 필요한 묶음/부모도 켠다. **상속은 필수 종속과 다르다.**
- combat=0이면 전투 DLL을 로드하지 않는다. 세 묶음이 모두 0이면 기능 모듈을 로드하지 않는다. 성능만 켜도 편의 DLL을 로드한다. convenience=0이면 그 DLL은 편의 기능을 게시하지 않고 필요한 조정·성능 경로만 맡는다.
- 내정 틱은 자동 내정·명품 배분·본초학이 공유한다. 내부에서 각각 스위치를 판정한다. 논공/명품 보조 저장 연결은 보존한다.
- 숙련 공방/인접효과와 툴팁/콜라보 해금은 각각 같은 코드 경로라 한 항목이다. 자료 설치와 기능 훅 선택은 별도이며 개성9·속도 레이아웃 자료가 남는 것만으로 기능이 켜지지는 않는다.
- `extensions.tooltip_collab`의 hover 툴팁은 자체 구현(`src/native_trait_hover.inl`, Layout owner `trait_hover`)이다. ModPack v1.6 TraitHover 블롭은 쓰지 않으며이다. 전법 툴팁은 `SAN14_전법설명.txt` 없이 원작 전법 '특징' 탭의 서식 함수(게임 데이터)로 나온다(`docs/TRAIT_HOVER_TACTIC_TEXT.md`).
- 숨은 `performance.timer_1ms`는 메뉴에 포함하지 않으며 기본 꺼짐이다. 2026-12-09부터 성능 탭의 자식 키(위 표에서 은퇴로 적은 14개)와 `progress_native.geometry`는 읽지 않는다. `groups.performance`(게임 렉 제거) 하나가 정한다. 따로 꺼 두었던 자식 기능도 렉 제거가 켜져 있으면 켜진다. `face_prefetch`는 `appear_batch`의 프레임 안에서만 돈다(`native_appear_batch.inl`, `services::run_appear_prefetch`).
- `officer_ui.unified`는 2026-11-03 제거되어 DLL이 더 읽지 않는다. 위 표는 **설치기 기본값**이다.

## 검사와 확인 범위

`tests/verify_feature_switches.py`, `tests/verify_installer_gui.py`, `tests/installer_gui_roundtrip.ps1`, `tests/verify_loader.py` 및 `check_feature.ps1 -Feature dll-split` 경로가 관련 검사다. 실제 게임의 모든 조합은 확인하지 않았다. 파일/fixture의 과거 통과 수치는 CURRENT와 후보 기록에서 구분한다.

[문서 목차](README.md) · [자동 내정](DOMESTIC.md) · [사용안내](../사용안내.md)

## 기타(개발용) 탭 (2026-10-22)

경로 탐색 가속(사용자/Claude 2026-10-25): 성능 탭 `performance.path_fast`는 2026-12-09부터 자기 키 없이 `groups.performance`(게임 렉 제거)를 따른다. 편의 DLL은 `183A30` 입구를 교체하고 모든 경유 구간을 깨끗한 세대 번호 저장소에서 탐색한다. 원작 `1843E0`과 전투 래퍼가 구간을 연결한다. 경유지 하나는 원작과 같아야 하며, 다중 경유지는 원작의 두 번째 구간부터 앞 1,210노드(0xBD10바이트)만 지우던 잔존 상태를 제거하므로 결과 차이를 사용자가 승인했다. 내부 goal_count!=1·null 버퍼·clear_bytes!=0xBD10·칸 범위 오류·디버그 표시·재진입·저장소 확보 실패는 원작 위임이다. 끄면 원작이다.

길찾기 지표 칸 가속(2026-12-08, 사용자 「이동비용 길찾기 게임렉제거 모드에 통합 → 실게임 → 엔진도 같은 바탕」, 컴퓨터 세력만·코드 기본 0·설치기 기본 1은 조율 결정): `performance.path_alt`는 `path_fast` 안에서 돈다(2026-12-09부터 키 없이 게임 렉 제거에 포함). 컴퓨터 세력의 지형 비용 탐색(flags & 5)에서 원작 추정값(거리 × 배율)과 지표 칸(landmark) 8곳 하한 중 큰 값을 쓴다. 하한은 `src/path_core.h`(헤드리스 엔진과 같은 코드)가 칸마다 지형 종류의 BF1B0 값(0 = 들어갈 수 없음)으로 만든 표에서 계산한다. 부대 탐색 flags 1은 187880이 비용을 지형별 기동력으로 나누므로 배율 = 지형별 trunc(R/기동력)/R의 최솟값, 그 밖은 1이다. 표는 비용 해시가 바뀌면(새 날 또는 512번째 탐색마다 확인) 다시 만들고, 쓰는 탐색이 없는 칸에만 쓴다. 플레이어 세력(직할·위임 군단)·이민족·종군 중립군 부대·`path_fast_verify`/`path_count=2` 진단 실행은 원작 추정값 그대로다(`progress_native.profile` 시간 표본과는 함께 돌며, 그때 `path_fast_shadow_diff`에 path_alt가 바꾼 길도 들어간다). 길이 원작과 다를 수 있다(사용자 승인). 진단판은 64번 중 1번 같은 탐색을 하한 없이 먼저 돌려 비교한다: `path_alt_day`(표본 수, 더 비싼 길 수 | 더 싼 길 수<<16, 최대 초과 ‰ | 찾음 여부 차이<<16), `path_alt_time_day`(하한 없음 µs, 하한 µs), `path_alt_cells_day`(이웃 칸 천 단위 둘), 앞 8건 `path_alt_worse`(출발|목표<<16, 원작 g, 새 g|flags<<24), 표를 만들면 `path_alt_built`(칸 번호|지표 수<<8, µs, 해시). 끄면 원작 추정값이다.

부대 정렬 통솔 기억(2026-12-08, slow1208 CPU 기록: 큰 전쟁 세이브에서 순 진행 시작 멈춤 0.5→1.5초가 순마다 커짐): `performance.sort_cache`는 `path_fast` 모듈이 설치한다(2026-12-09부터 키 없이 게임 렉 제거에 포함). 순 시작 평가(CF840 → 2DEE10)와 순 끝 도시 처리(305390)가 부르는 2FEE70의 유일한 정렬 호출(2FF05A → 목록 삽입 정렬 24D230, 비교 254FA0)이 비교마다 두 지휘관의 `231770(무장, 0, 0xFFF)`(통솔, 명품 포함)를 다시 계산한다(O(n²), 한 순에 120만~250만 번). 정렬은 목록 연결만 바꾸므로 정렬 한 번 동안 지휘관의 값은 변하지 않는다. 모드는 그 정렬 동안 그 스레드에서만 지휘관마다 첫 값을 기억해 다시 쓴다(순서·결과 원작과 같음, 3/4이 차면 그대로 원작 호출). 진단판은 `path_fast_verify != 0`이면 기억한 값마다 원작도 불러 다르면 센다. 하루 기록 `sort_cache_day`(정렬 수, 기억 사용 수, 새 계산 수 | 불일치<<20), 설치 `sort_cache_installed`/`sort_cache_rejected`. 같은 날 명품 반복 훅(`award_iterator`)의 측정 장부 칸 둘을 뺐다(호출이 수백만 번이라 측정만으로 멈춤이 두 배였음). 끄면 원작 호출이다.

ZOC 한 번 훑기(2026-12-10, 사용자 「ZOC부터 진행」, local501: 부대 이동 64 ms/일 중 ZOC `2B7BC0` 35 ms, 한 번 17.7 µs): 키 없이 `path_fast`가 설치한다. 원작은 한 번 부를 때 목록 7개(26D240 반경 1·2·3마다 부대 2AA0A0·시설 2A9E30, 적 칸 2A9C90)를 게임 목록 잠금 아래 만든다. 같은 답은 반경 3 안 36칸을 한 번 훑으면 나온다(`path_core::ZocTally`: 반경 r 안 적 부대 수 + 칸이 r 안에 하나라도 있는 서로 다른 적 시설 수, 반경 3 안 적 세력 칸 수, 원작 식과 같은 32비트 계산). 판정은 모두 원작 함수 그대로 부른다(331780·231FD0 특성 0x33·2C63D0·22E690·2CC630·232F60·234DE0·2315A0·233FF0·234570·234F30, 고리 칸은 2A9A80). 아무것도 기억하지 않는다(부대 이동·칸 색칠이 한 틱 안에서도 바뀜). local502는 그림자다: 진단판이 매일 이동 호출(26AB61) 한 곳에서 원작과 함께 돌리고 **원작 값을 쓴다**. 불일치는 한 번 더 돌려 같은 값이면 논리(`zoc_fast_day` value 하위), 바뀌면 다른 스레드 경합(상위)으로 센다. 8번 중 1번은 n1·n2·n3을 원작 26D240과 비교한다. 시간은 `zoc_fast_time_day`(원작·빠른 kcycles)와 원가 장부 `move_zoc_2B7BC0`·`move_zoc_fast`. 이 호출 자리는 이 래퍼가 맡으므로 원가 장부의 날짜 자리 50은 건너뛴다. 일반판은 아무것도 설치하지 않는다(불일치 0 확인 뒤 다음 판에서 켬). AI 호출(B7D0·CDE60)은 그대로다. **local506부터 켬**(local503~505 다섯 번 실행 193일: 336,232번 불일치·경합·대체 0, n1·n2·n3 표본 41,735번 불일치 0, 원작 약 56,600 사이클/번 vs 빠른 계산 약 10,700): 일반판·진단판 모두 매일 이동 호출에서 빠른 값을 쓴다(칸 번호가 표 밖이면 원작 호출). 진단판은 8번 중 1번만 원작을 함께 돌려 비교하고, 의심되면 원작 값을 쓴다. `zoc_fast_time_day` army는 표본 호출의 원작 kcycles뿐이고, `zoc_fast_cover`(army 값이 0 아닌 호출, value 하위 적 시설 있는 호출·상위 특성/2C63D0로 바로 0, hex 원작 표본 수)를 더했다.

경로 편집기 구간(2026-12-10 hl1210-12, 2026-12-22 report1222-3): route_display가 경로 편집기 `7C5000` 안의 `185710` 호출(+0x1DE)을 직접 잡아(`leg_site`), 새로 찾은 구간을 부대 사본이 살아 있는 동안 적는다. 예전에는 path_fast가 이 자리를 가져서 「게임 렉 제거」가 꺼지면 「N일」이 안 나왔다. 길찾기 자체는 평소대로다. local510~512는 이 길찾기를 원작 `184D60`으로 돌리고 둘을 비교했다: 190번 모두 같은 답이어서, 마우스를 올릴 때의 직선은 길찾기 탓이 아니었다. 그 경로와 `path_ui_*`·`path_frame_*` 진단은 지웠다.

표시 기동력 기억(2026-12-10 hl1210-5, 「게임 렉 제거」, 키 없음): 지도 부대의 프레임마다 갱신 `1CB940`이 `1CBA11`에서 묻는 `2B2550`(영웅난무 local506 판에서 전체 호출 4,008만 번 중 80.4%, 걷는 모습 속도에만 씀)을 같은 부대·진형·인수·칸·게임 날짜 동안 스레드마다 기억한다. 진단 `sortie_display_memo_day`(기억한 답, 원작 호출).

성 7칸 우회 길찾기(2026-12-09, 사용자 「예상 루트가 성 인접헥스를 가로질러가는것처럼보여 (실제 이동은 우회)」): `performance.path_city_ring`은 `path_fast` 안에서 돈다(2026-12-09부터 키 없이 게임 렉 제거에 포함, 사용자 「원래 규칙인데 … 잘못계산하고있어서 바로잡은거니까」). 원작 `18B410`은 성 공격·점령(행동 0xE·0x10 또는 목표가 그 도시) 부대에게, 부대 칸이 성 중심에서 3칸 이상이면 성 7칸(지형 16)을 통과로 답하고 2칸 이내면 막는다(San14Library `docs/orig/functions.md` 18B410). 켜면 원작이 통과로 답한 성 칸을 막는다(`path_core::city_ring_refused`, 엔진과 공용). 2026-12-10부터 자기 세력 성도 막는다(사용자 「아군성도 둘레를 돌아가야지.. 성은 원래 가로질러서 못가 실제 이동경로를 보고 싶은거야」). 열리는 것: 목표 칸, 목표가 성 중심일 때 그 성, 탐색이 시작한 성(성 중심에서 출발해 둘레로 나감). 매일 이동은 지금 칸에서 다시 찾으므로 실제 걸음과 같은 규칙이다. 플레이어 부대에도 적용(사용자 12-09). 효과: 예상 루트가 처음부터 성 둘레를 돈다. 성 칸을 지나야만 닿는 곳은 처음부터 길 없음. 끄면 원작.

일반 모드 및 표본 비교(N>1)에서는 `184485`의 노드 버퍼 0x1D8A80바이트 지우기만 2바이트 NOP로 건너뛴다. 결과 버퍼 0x14A0바이트 지우기와 전투 DLL 소유 `1843E0` 입구는 유지한다. 새 구현은 원작 노드 슬롯에 결과 체인의 40바이트 레코드만 기록한다. 지우기 생략 후 원작에 위임할 때에는 알려진 슬롯 전체를 먼저 지운다. 임의의 외부 포인터를 슬롯으로 가정하지 않는다. 함수 지문·패치 지점 가드가 다르면 이 기능만 ID23으로 끈다.

기타(개발용)의 `diagnostics.path_fast_verify`는 **0=끔, 1=매번, N=N번에 한 번**(사용자 결정 2026-10-25). 기본 0, `groups.diagnostics` 종속인 진단판 전용이며 N은 기능설정.ini에서 지정한다. GUI·관리 스크립트 저장은 정수 N을 보존한다. 전역 64비트 호출 순번은 원작 위임·재진입도 포함하며, 지원되는 호출 중 순번이 N의 배수인 호출만 비교한다. 따라서 위임 조건에 걸린 N번째 호출은 비교 수에 포함되지 않는다. 음수는 끔으로 처리한다.
- local327: `path_fast_verify`가 0이 아니면 턴 재사용(path_fast turn_reuse)도 다시 쓸 자리에서 실제로 찾아 비교한다. 턴마다 `path_reuse_turn`(army 다시 쓴 수, value 기억한 수, hex 비교 수 | 불일치<<20)과 `turn_eval_us`(CF840 µs). 진단 로깅이 켜져 있을 때만.

- N=1: 지우기 생략 패치를 설치하지 않는다. 기존대로 원작을 원래 버퍼에서 먼저 실행하여 원작 포인터를 그대로 반환한다. 직전 48,400개 상태 바이트가 모두 0이면 정확 비교, 잔존 상태가 있으면 다중 경유 분류를 유지한다.
- N>1: 지우기 생략 패치를 설치한다. 비표본 호출은 일반 가속과 같고, 표본 호출은 슬롯 **전체 0x1D8A80바이트**를 먼저 지운 뒤 원작을 원래 버퍼에서, 새 구현을 모드 저장소에서 실행한다. 모든 경유 구간을 깨끗하게 시작하는 같은 조건이므로 표본은 전부 정확 비교이다. 성공 여부·체인 칸 순서·각 노드 g가 같으면 새 체인을 원래 버퍼에 기록하여 반환하고, 다르면 원작 결과·버퍼를 보존한다.

진단 로그(모두 공용 `log_event`, 숫자는 순서대로 army/value/hex 필드):

- 기존 `path_fast_mismatch`(순번, 원작 길이, 새 길이)는 깨끗한 불일치 하루 최대 64줄. `path_fast_verify_day`는 정확 비교 수·불일치 수·N=1 잔존 상태 차이 수, `path_fast_day`는 새 탐색 수·원작 위임 수·0이다.
- 불일치 상세는 분류와 관계없이 하루 최대 **16건**이다. `path_fast_mm`=순번/출발/목적, `_flags`=flags/ctx+10/ctx+28, `_ctx`=ctx+2C/army 유효 여부/새 탐색 Native.force, `_cost`=원작 머리 g/새 머리 g/(원작길이<<16)|새길이, `_diff`=첫 차이 인덱스/원작칸/새칸. 인덱스는 원작 1843E0의 머리→parent 소비 순서이며 g만 다른 칸도 차이이다. ctx 값은 원작 실행 직전, 유효 여부·force는 새 탐색에서 이미 얻은 값을 사용한다.
- `path_fast_mm_orig`·`path_fast_mm_new`는 각각 최대 64칸의 인덱스/칸/g. 두 첫 차이 칸마다 방향 1~6의 `path_fast_mm_nb`=이웃칸/(원작상태<<24)|(g&FFFFFF)/(새상태<<24)|(g&FFFFFF). 새 저장소의 이전 세대는 논리적 0으로 읽고, 없는 체인·지도 밖 이웃은 BD10, 해당 이웃의 상태·비용은 0이다. 진단 때문에 비용 도우미를 다시 실행하지 않는다. g의 음수도 기존 기록기의 unsigned 비트값으로 남긴다.
- `path_fast_time_day`는 **새 구현만 실행한 호출 수/그 호출들의 합 µs/비교 호출 수**이다. QPC로 탐색 준비·탐색·체인 기록만 재며 위임·비교·로그 기록은 시간 합에서 제외한다. 합친 tick을 µs로 변환하며 UINT32_MAX를 넘으면 해당 값으로 포화한다. 기존 `COST_SCOPE("path_fast")`는 비교와 진단을 포함하고 비용 키 수는 늘리지 않는다.

하루 합계는 다음 관측일의 첫 호출에서 직전 관측일 값으로 출력된다(`day=`는 경계일). 마지막 날은 다음 호출이 없으면 기록되지 않을 수 있다.

`path_count`도 `183A30`을 쓰므로 `path_fast` 설치가 성공하면 `path_count_skipped_path_fast`만 남기고 진단 훅을 설치하지 않는다. 이번 구현에서는 path_fast 내부에 path_count 집계를 연결하지 않았다. path_fast 설치가 실패하거나 꺼져 있으면 기존 path_count 설치 경로를 유지한다. 원작 비교는 느려지며 실게임 동등성·성능 확인은 모의 검사와 별개다.


모든 설정은 `기능설정.ini` 하나에서 읽는다(키가 없을 때만 예전 `diagnostics.ini`/`progress_native.ini`). 묶음 `groups.diagnostics`(기본 1) 아래: `diagnostics.enabled`(진단 로그, 기본 0), `diagnostics.reuse_handle`(1), `diagnostics.ai_trace`(0), `diagnostics.ai_trace_original`(0), `diagnostics.layout_wait`(0), `diagnostics.gpu_profile`(0), `progress_native.profile`(0). 성능 탭에 `progress_native.geometry`(1). 묶음이 꺼지면 DLL이 아래 값을 모두 끈 것으로 읽는다.

한 판 원작 대조 시간(local346, U51, 사용자 2026-11-30 「A/B 측정은 제일 싫다」): 진단판에서 `progress_native.profile=1`이고 개발 묶음이 켜져 있으면, 새 키 없이 같은 판 안에서 원작과 모드 시간을 함께 잰다. 길찾기는 64번 중 1번(`path_fast_verify`가 켜져 있으면 끔), 비용 한도 질의와 이름 찾기는 스레드마다 64번 중 1번, 거리는 하루 한 번 2,048쌍 묶음이다. 원작이 나중에 돈 표본은 원작 답을 돌려준다. 세력 AI 시작·끝은 QPC µs(`progress_ai_span_us`)로 남는다. 요약: `python -B -X utf8 tools/log_summary.py --shadow --log tactics`. 줄 형식은 `docs/PERFORMANCE_EQUIVALENCE_REVIEW.md`의 U51 절에 있다.

## 함께 쓸 수 없는 기능 (2026-10-22)

`combat.mission_v2`가 켜져 있으면 `combat.departures`(정기 선제 출진), `combat.group_advance`(집결 후 집단 진군), `combat.support`(호위·동행 지원)는 설치기에서 회색으로 막히고 DLL도 꺼진 것으로 읽는다(설치기 `Catalog.ExcludedBy`, DLL `load_mod_features`). 이유: 모드 자체 출진·원작 군세 재조종·1,000명 호위는 "출진은 원작 판단, 출발 후 이동은 원작" 원칙과 3천 이하 원작 퇴각에 충돌한다.

경로 탐색 진단(`diagnostics.path_count`, 2026-10-25): 편의 DLL 진단판에서만 설치한다. `groups.diagnostics=1`, 진단 로그 ON, `path_count=1`이 모두 필요하고, 기존 `43E030` 시간 래퍼가 설치되어 있어야 한다(`performance.distance` 및 `progress_native.enabled` ON, `diagnostics.cost_profile=1` 또는 `progress_native.profile=1`). 래퍼가 없으면 `path_count_root_unavailable`을 남기고 설치하지 않는다. TLS 소멸자에서 로그를 쓰면 Windows loader lock 안에서 파일·잠금을 다룰 수 있어, 원작 반환 직후의 명시적 flush를 선택했다. 입력·결과는 해시로만 비교하며 게임 캐시·명령·탐색은 바꾸지 않는다.

- `path_force`: army=호출 수, value=같은 입력 반복 수, hex=반복 호출의 원작 실행 µs 합.
- `path_force_result`: army=같은 입력·같은 결과 수, value=같은 입력·다른 결과 수, hex=전체 원작 실행 µs 합. 각 입력의 첫 결과를 기준으로 비교한다. 결과 키는 경로 칸 번호만 포함하며 `g/f` 비용 값 자체의 일치까지 입증하지 않는다.
- `path_force_overflow`: army=키 4,096개 초과 또는 읽지 못한 관측 수. 기존 키는 계속 비교하고, 저장하지 못한 키의 반복은 세지 못한다. 숫자는 공용 로그의 unsigned 범위에서 포화한다.
- `path_day`: army=AI·UI 전체 호출 수, value=세력 실행 안에서 확인된 반복 수, hex=전체 원작 실행 ms 합. 비AI 호출은 하루 합계에만 넣는다. 날짜 변경을 다음 경로 호출/세력 종료에서 감지하여 직전 관측일 합계를 기록하므로 로그 `day=`는 경계일이다. 다음 관측 없는 마지막 날·호출 없는 날의 기록은 보장하지 않는다.

입력 키는 ctx 앞 0x30바이트·출발 칸·목적 칸 배열·개수·flags의 FNV64다. 목적 개수가 0..64 밖이면 배열을 읽지 않고 개수만 반영한다. 결과는 부모(+0x10)를 따라 칸 번호(+0x18)를 최대 2,000개 읽으며 고리·잘림을 구분한다. 실패 포인터는 결과 키 0이다. ctx 포인터 뒤 객체·세계 상태와 해시 충돌까지 동일성을 보장하는 것은 아니다. 원작 예외는 그대로 전파하고 진단 읽기 실패만 격리한다. 훅 바이트가 다르면 `path_count_guard_rejected`로 이 진단만 건너뛴다.
