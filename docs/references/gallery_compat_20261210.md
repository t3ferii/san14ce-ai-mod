# 갤 모드 4종 호환 (compat1210, 2026-12-10)

요청: `development/USER_REQUESTS.md` compat1210·compat1210b(원문 그대로). 이 문서는 조사 결과와 설계, 진행 상태를 적는다. 작업 폴더 `AI_TacticsMod_wt_compat`(브랜치 `wt/compat`).

## 1. 사용자 결정 (원문 인용)

- 「설치순서에 관계없이 갤에서 만든 모드 … 깔려있으면 그 모드들 감지해서 우리가 호환불가능한 (같은기능을 쓴다거나 그러면 우리기능이나 상대모드중하나 선택하게)건 제외하고 상대 모드를 감지하면 우리가 코드를 바꿔서 상대 모드를 우리와 같이 작동하도록 하는거야」
- 「상대모드에 훅을 걸어서 우리 모드랑 같이 호환가능한 코드를 짜는거지 … 일단 SAM14 모드쪽은 우리랑 기능겹치는게 없긴해.. 중개 이혼 이런건 그모드한테 완전히 줘도 상관없어. 정상작동ㅇ한다면 말이야」
- 「조건은 감지하면이야. 통합패치는 이제 더이상 패치를 안한다고 선언하기도했고 우리가 같이 걸어서 쓸 수 있으면 좋을거같은데 우린 계속 패치를 할거거든」
- 「메모리에서 수정이라기보다 훅을 걸고 호환코드를 짜는거지 충돌부분만 동시에 돌아가게」

정리:
1. 상대 모드를 감지했을 때만 호환 코드를 켠다. 감지 못 하면 지금과 같다.
2. 방법 순서: ① 우리 코드만 고침(늦게 걸기·이어 붙이기·자리 옮기기) ② 상대가 공개한 연결 ③ 상대 DLL 함수에 훅(정확한 SHA-256일 때만). 상대 파일과 메모리 바이트를 고쳐 쓰지 않는다.
3. 같은 기능이라 두 효과를 함께 낼 수 없을 때만 「우리/상대」 선택 줄을 둔다.
4. 중개·이혼은 sam14(발탁·육아)에 자동 양보한다.

## 2. 대상 판과 원본

| 모드 | 판 | 원본(받은 그대로) | 분석 사본 |
|---|---|---|---|
| 통합패치(wprkfdid12) | R43.57, 통합편의 9차 `47a62d84…` | `reference_mod/gallery_mods_20261210/san14ce-integrated-patch/san14ce-integrated-patch-main.zip` (sha256 `269419c0…279ef`) | `research/compat_gallery_20261210/ip_r43_57/{pkg,src}` |
| 기색(wprkfdid12) | v1.2.11 | `…/san14ce-condition-mod/san14ce-condition-mod-main.zip` (`9f9010f0…2b74f3`) | `research/compat_gallery_20261210/condition_v1_2_11` |
| 계절 맵(wprkfdid12) | v26k58 | `…/san14ce-season-map/san14ce-season-map-main.zip` (`141269d2…d58992`) | `research/compat_gallery_20261210/season_v26k58` |
| sam14 모드 모음(sam123123) | 3.4 (발탁 1.9, 대화 1.1, 안개 1.8, 이족 0.4 시험, 미니맵, 초상화, 육아 1.2) | `…/sam14_sam123123/SAN14CE_ModPack_3.4.zip` (`39fa7768…34693`), `sam14-main.zip` (`ff98b6dd…7db36`) | `research/compat_gallery_20261210/sam14_v3_4` |

모두 게임 빌드 `6ad06f53`(우리 기준 `1a4a447d`)을 대상으로 한다. 분석 사본은 실행하지 않는다.

## 3. 상대 모드의 거는 방식 (근거)

- **통합패치 모듈:** 공용 로더(ModCore)가 모듈의 `S14_ModInit`을 부르고, 모듈은 `InstallHooks(이름, {target, length, expected[16], replacement[16]})`로 건다. 자리 바이트가 `expected`와 다르면 걸지 않고 「다른 모드와 충돌」 창에 그 자리 주인 DLL을 띄운다(`src/mod_api.h`, `src/r43_conflict.h`). 그래서 **우리가 먼저 쓰면 상대 기능이 꺼지고 창이 뜬다. 상대가 먼저 쓰면 우리가 그 위에 이어 붙일 수 있다.**
- **통합편의(IC):** 시작 때 원본 함수 2,346개와 전역 확인표 174구간, 6번 진행 배속 준비표를 한 번 비교한다(최대 약 3분). 그 사이 다른 모드가 그 구간을 바꾸면 해당 기능(1~7번)을 조용히 끈다. 끝나면 `SAN14_WaitConvenienceV1`이 0이 아닌 값을 돌려준다. 우리 `src/ic_gate.h`가 이것을 쓴다.
- **계절 맵:** 「그 자리 바이트가 예상한 순정 바이트와 똑같을 때만 겁니다」(소스안내 2절). 다른 모드가 바꾼 바이트는 덮어쓰지 않는다. 예외는 이동 속도 함수 입구의 다른 모드 jmp 앞에 끼우는 것(S2). 길찾기 빠르게는 다섯 자리 중 하나라도 다르면 통째로 안 건다. 공개 연결: `SeasonRules_RouteCostGen`(비용이 바뀌는 동안 홀수), `SeasonRules_RouteCost_UnitOnly`.
- **sam14:** 소스 없음. 로더 `D3DCOMPILER_43.dll` → `SAN14_Loader.dll`(v3·v4·v5). 모듈 DLL 7개: `SAN14_Batteki`, `SAN14_Chat`, `SAN14_FogEngine121`, `SAN14_FogTrial`, `SAN14_Ijok`, `SAN14_Portrait`, `SAN14_Yuga`.

## 4. 겹치는 자리 (현재 빌드, 도구로 다시 만듦)

도구: `python -X utf8 tools/hook_map.py --no-exe` 다음 `python -I -X utf8 tools/compat/gallery_sites.py --md build/development/gallery_overlaps.md`. 2026-12-10 결과: 우리 활성 자리 730곳 × 상대 3,103줄 → 겹침 63건(통합패치 42, 통합편의 확인 구간 18, 계절 3). 기색은 바이트 겹침 0건.

| 우리 owner | 상대 | 자리 | 같은 기능? | 처리(설계) |
|---|---|---|---|---|
| expert_links | IP 1번 ModSettings | vt 141ED58·141F250·141F270 | 아님(같은 설정 화면) | 상대 뒤 이어 붙이기 |
| advisor_briefing | IP 22번 DomesticTalent | vt 13D9458 | 아님 | 상대 뒤 이어 붙이기 |
| advisor_briefing | IP 4번 SceneSkip(재해 진행·등용·보물) | CALL 29A31B·29A323·29A715·29A71D, 입구 JMP 6C6B10·6C6DD0 | 아님(장면 생략 vs 보고 수집) | CALL은 상대 뒤 이어 붙이기; 입구 JMP는 상대 jmp를 따라가는 이어 붙이기(새 방식) |
| merit_prisoner | IP 21번 PrisonerReturn | vt 13A9BF0 | 아님 | 상대 뒤 이어 붙이기 |
| tactic_priority | IP 16번 SortiePresets | vt 145B8C0·145B8D8 | 아님 | 상대 뒤 이어 붙이기 |
| duel_multi | IP 19번 FPS120(일기토 60) + IC 6번 준비표 | CALL 44DF40 | 아님 | IC 확인 뒤 + FPS120Late 뒤 이어 붙이기 |
| merit | IP 13번 MeritTraits | CALL 3FA342 | 아님 | 그대로(우리가 먼저, 상대가 우리 위에 이어 붙임 — IP 설계) |
| battle_deaths | IP 25번 Patch27 전사 | CALL 25B022·25B0EB·27F716·27F7A9, 스팬 297B6F | 같음(전사 연출) | 선택 줄 |
| drag_learn | IP 30번 DragLearn | JMP 74A574·74A5E9·74C5E8·74C62A, CALL 7423B5 | 같음(전법서 끌어 배우기) | 선택 줄 |
| scenery | IP 4번 SettingsHelpScenic | vt 13D5F90·144A278 | 같음(명승 생략) | 선택 줄 |
| speed_buttons | IC 6번 진행 배속 | JMP 89ABF7 | 같음(배속) | 선택 줄 |
| stats200 | IP 17번 Stats200New | 바이트 15곳 | 같음(능력치 200) | 선택 줄(우리 키가 은퇴했으면 생략) |
| layout_input | IC 전역 확인 1번 | CALL 3F6704 | — | IC 확인 뒤 걸기(새로 찾음, IP 표에 없음) |
| layout_keep_wrap | IC 전역 확인 65번 | CALL 87049C | — | 지금 양보 유지 → IC 확인 뒤 걸기로 바꿀지 확인 |
| path_fast·path_count | 계절 길찾기 빠르게 + IC 전역 101·102번 | 184D60·1857B5 | 같음(결과 같은 A* 가속) | 먼저 건 쪽이 돈다. 효과 손실 없음 → 선택 줄 없음. 계절 비용 변경(`RouteCostGen`)에 우리 캐시를 맞춤 |
| sortie·route_hook·ccz_bands·advisor 9332B0 | IC 전역 확인 | 기존 IC 게이트 | — | 그대로 |
| modpack_dll | 계절 T 44E7D0 | — | — | `SAN14_ModPack.dll`이 없으면 안 걸림(은퇴 모듈) |

통합패치가 11-09에 직접 정리한 우리 모드와의 충돌(`STATUS_R43.md` 「AI 모드 v15.9 호환 분석」)도 위 표와 같다. 그 밖에 화면 자료 충돌(툴팁·콜라보 ↔ 14·9번 화면 298칸, 개성 9칸 ↔ 9번)과 기능만 겹침(자동 내정 ↔ 22번, 인구 배율 ↔ 28번, 명품창고·수여 ↔ 30번, 지역담당관 ↔ 34번, 지도 메뉴 대기 ↔ 30번 FastMenu)이 있다. 통합패치 호환판(v15.14 기준)은 우리 자리 446곳을 강제로 껐다(`교훈_점검/자료/AI모드자리.tsv`). 이번 작업은 그 강제 끄기를 우리 쪽 감지·이어 붙이기로 바꾼다.

## 5. 설계: 「상대 뒤 이어 붙이기」(chain-after)

- **조건:** 상대 모듈이 켜짐(그 모듈 ini `[Mod] Enabled`, 또는 DLL 파일)이고, 우리 owner에 chain-after 규칙이 있음.
- **동작:** 그 owner의 훅을 바로 걸지 않고 기다린다. 상대 DLL이 올라오고, 겹치는 자리 값이 원본에서 상대 값으로 바뀌면 건다. 이때 Layout은 이미 있는 `CHAIN_OK` 경로로 상대 값을 next로 저장하고 상대 위에 건다(`LAYOUT_STATE_CHAINED`).
- **기한:** 상대 DLL이 60초 안에 안 올라오거나, 올라온 뒤 자리 값이 정해진 시간 안에 안 바뀌면(상대가 그 기능을 끔) 원래대로 건다. IC 확인 뒤에 거는 상대는 IC 게이트가 끝난 뒤부터 잰다.
- **기록:** 기다림 시작·이어 붙임·기한 초과를 `ai행동교정모드호환성.log`와 `log_event`에 남긴다. 모드 창 「호환」 탭이 이것을 보여 준다.
- **끔:** 호환 스위치가 꺼져 있거나 상대를 감지하지 못하면 기다리지 않는다(지금과 같음).

## 6. 진행 상태

- [x] 원본 받아 두기, 분석 사본 풀기
- [x] 겹침 도구(`tools/compat/gallery_sites.py`)와 첫 충돌표
- [x] chain-after 구현(Layout + 직접 훅), IC 게이트 보강 — 아래 7절
- [x] 같은 기능 선택 줄(`[compat]`), 「우리」 선택 시 상대 공개 끄기 키 기록·변경 — 7절 5항(설치기 편의성 탭 └ 줄; 모드 창 「호환」 탭은 다음 빌드)
- [x] sam14 정적 자리 후보(`tools/compat/foreign_expect_scan.py`), 중개·이혼 자동 양보 — 7절 4항
- [x] 계절 맵 비용 변경 맞춤 — 7절 6항
- [ ] `development/foreign_hooks.json` 자리·관계 채우기(hook_map R7 회귀 방지)
- [x] 게임 안 모드 창·시작 화면 「모드」 줄·「호환」 탭 — 7절 8항(빌드·모의 검사, 실게임 미확인)

## 7. 구현 내용 (2026-12-10, 워크트리 `AI_TacticsMod_wt_compat`, 실게임 미확인)

조건은 모두 「감지하면」(사용자 2026-12-10)이다. 상대 파일이 없거나 상대 스위치가 꺼져 있으면 예전과 같다.

1. **Layout 이어 붙이기(`chain_rules`, `native_layout_core.inl`).** 상대 모듈 ini가 켜져 있으면 그 owner의 훅을 바로 걸지 않는다. 일꾼 스레드가 250 ms마다 본다.
   - 상대 DLL이 올라오고 겹치는 자리가 모두 상대 값으로 바뀌면 그 위에 건다(`LAYOUT_STATE_CHAINED`).
   - 올라온 뒤 15초 안에 안 바뀌면(상대가 그 기능을 끔) 원래대로 건다. 90초 안에 안 올라오면 원래대로 건다.
   - 대상: expert_links × ModSettings, advisor_briefing(13D9458) × DomesticTalent, tactic_priority × SortiePresets, merit_prisoner × PrisonerReturn.
   - 상대 모듈 없이 IC 시작 확인만 기다리는 줄(module nullptr): layout_input(3F6704, IC 전역 확인 1번), layout_keep_wrap(87049C, 65번). layout_keep_wrap은 SAN14Mods 폴더만 있어도 양보하던 것을 IC 확인 뒤 걸기로 바꿨다.
2. **일기토 이어 달리기 × FPS120(`native_duel_multi.inl`).** FPS120.ini가 켜져 있으면 duel_multi 줄을 늦게 건다(IC가 있으면 IC 확인 뒤, 없으면 자체 일꾼). 15초까지 FPS120Late가 44DF40에 쓴 대상을 기다리고, 그 대상이 FPS120 DLL 안이면 tick이 그 대상을 부른다. FPS120 60프레임 제한과 우리 이어 달리기가 함께 돈다.
3. **군사 보고 장면 × 장면 건너뛰기(`native_advisor_briefing.inl` `scene_chain`).** SceneSkip을 감지하면 6자리(입구 6C6B10·6C6DD0, CALL 29A31B·29A323·29A715·29A71D)를 비워 두고 기다린다. SceneSkip이 건 자리는 우리 훅을 위에 얹고 SceneSkip 브리지를 「원래 함수」로 부른다(보고 수집 + 장면 생략·기록 줄 둘 다). 15초(올라온 뒤)·90초(안 올라옴) 뒤에도 원작 그대로인 자리는 우리 훅을 원래대로 건다. 다른 모듈이 건 자리는 양보한다.
4. **중개 확장 × sam14(`native_mediation_plus.inl`).** 사용자 「중개 이혼 이런건 그모드한테 완전히 줘도 상관없어」. `SAN14_Batteki.dll`([Batteki] Mediation, 없으면 1) 또는 `SAN14_Yuga.dll`([Yuga] Enable 그리고 Mediation 또는 Divorce, 없으면 1)이 있으면 mediation_plus 전체를 켜지 않는다(peer 규칙 `mediation_plus`).
5. **같은 기능 선택(`[compat]`, Layout `apply_compat_choices`, `initialize()` 첫머리에서 한 번).** 기본 0 = 상대 우선(지금처럼 우리 양보). 1 = 우리: 우리 기능과 편의 묶음이 켜져 있고 상대 기능이 감지될 때(그 owner의 peer 규칙이 맞을 때)만 상대 공개 키를 0으로 바꾸고 원래 글자를 `[compat] <키>_prev`에 적는다. 다시 0이 되면(또는 우리 기능을 끄면) 되돌린다.
   - 통합패치는 dxgi·version·dinput8 로더가 있어 우리보다 먼저 파일을 읽었을 수 있다. 바꿀 때 `SAN14_ModCore.dll`이나 그 모듈이 이미 올라와 있으면 이번 시작은 예전 나눔을 지키고(`compat_hold`), 다음 시작부터 바뀐다. 호환성 기록에 「다음 시작부터」가 붙는다.
   - 설치기·FeatureSelect는 모르는 키를 지우지 않으므로 `_prev` 기록이 남는다. 우리 모드를 지우면 상대 키는 0으로 남는다(되돌리려면 먼저 선택을 0으로 하고 게임을 한 번 켠다).
   - battle_deaths → `SAN14Mods\Patch27\Options.ini [Features] Patch27Features`
   - drag_learn → `SAN14Mods\modules\DragLearn.ini [Mod] Enabled`
   - speed_buttons → `San14ModSettings.ini [Convenience] ProgressSpeedModule`
   - scenery(명승 생략)와 stats200은 우리 키가 은퇴해서 선택 줄이 없다. (compat1210d: stats200은 편집기 키로 선택 줄을 더함, §9)
6. **길찾기 × 계절 맵(`native_path_fast.inl`).** 계절 맵의 칸 비용 훅(187880, 2B2550)은 우리 path_fast 검색에서도 그대로 불린다. 다만 계절 비용이 지형 기본값(BF1B0)보다 싸질 수 있어서, `SAN14_SeasonRules.dll`이 있으면 지형 하한 길찾기(path_alt)를 끈다. turn_reuse는 `SeasonRules_RouteCostGen`이 짝수이고 CF840 시작 때와 같을 때만 저장한 길을 다시 쓴다.
7. **기록.** 모든 결정은 `ai행동교정모드호환성.log`에 한 줄씩 남는다: 「이어붙임」, 「기다림끝」, 「양보」, 「선택」, 「되돌림」.
8. **게임 안 모드 창(`native_mod_window.inl`, 시작 화면 「모드」 줄).** 사용자 「우리 모드 설정을 게임 안으로」 「시작화면에 모드 버튼」 「호환성 체크는 게임 안에서」.
   - 시작 화면: 「모드」 줄은 늘 있다(Convenience가 올라오면; 원작만 추적 모드 제외). 있는 줄을 아래부터 37·39·41 자리에 채운다(조조전 → 시나리오 편집 → 모드). 화면 자료 E7A28866 43노드.
   - 창: list_re 복사 `11_01_01_00_info_seiryoku0_en`(5B813344), 1280×872, 탭 8개(전투·게임성·편의성·성능·조조전·맵에디터·호환·개발용), 줄 11개 휠 넘김, 저장·닫기. 줄 목록은 `installer_map.json`에서 `gen_installer_catalog.py --apply`가 `src/mod_settings_catalog.h`로 만든다.
   - 저장은 바꾼 키만 `기능설정.ini`에 쓰고 다음 실행부터 적용된다. 숫자 키(무공 병력·인구·일기토 난입·지형 진단·경로 비교, 0 = 끔)는 끔과 저장된 값 사이를 오가고 숫자 그대로 쓴다.
   - 창에서 읽기만 하는 줄(「설치기에서 변경」): 화면 자료가 걸린 키 11개(`LAYOUT_KEYS`, 키와 화면 자료가 함께 바뀌어야 함)와 끔이 없는 값 목록(의용병 사기 7/8/9). 「끄고 적용」(게임 종료 뒤 설치기 자동 적용)은 이번 빌드에 없다.
   - 호환 탭: `[compat]` 선택 3줄 + 실행 중인 갤러리 모드(모듈 이름으로 감지) + 이번 실행의 호환 기록 줄(로그 머리줄 시각 ≥ 이 프로세스 시작).
   - 창이 떠 있는 동안 시작 메뉴 줄은 숨기고(비트 0, 875720 — 인트로 단계와 같은 방법) 게임 키는 Layout `input_block`으로 막는다. 오른쪽 클릭·Esc = 닫기.
9. **진행 속도 화면 자료 × 통합편의.** 통합패치 f31 묶음이 진행 속도 기록(301526D7)을 자기 것으로 바꾼다. `SplitManage.ps1`은 통합편의 ProgressSpeedModule이 켜져 있고 `[compat] speed_buttons`가 1이 아니면 우리 진행 속도 기록 4개를 넣지 않는다.
- [ ] 계절 `RouteCostGen` 연결
- [x] 모드 창·시작 화면 「모드」 줄·호환 탭(실게임 미확인)
- [ ] 검사·로컬 설치·게임 확인

## 8. local534 첫 판 뒤 고침 (compat1210c, 2026-12-10, 실게임 미확인)

사용자 결정(원문): 「상대모드에 우리가 훅걸어서 우리 모드 랑 동시에 켜는 그런 호환 코드 짜기로 했잖아 우리 모드 호출 위치 바꿔도 정상작동해? 저번에 데인적 있어서」 → 우리 훅 자리는 하나도 옮기지 않는다. 고친 것은 「언제 거는지」와 「몇 바이트를 쓰는지」뿐이다.

1. **논공 1ED8F0·6C6810 × IC 2번·3번 (`native_merit_links.inl`).** 두 함수는 IC 원본 비교표(0x9cba0·0xa06d0)에 있다. IC가 있으면 이 두 입구만 IC 시작 확인 뒤(`ic_late_publish` → `split_merit_publish_late`)에 건다. 나머지 논공 훅은 예전처럼 바로 건다. 늦은 쪽이 거부되면 그 입구만 원래대로 남는다(`merit_batch_late_rejected`).
2. **논공 입구 5바이트만 쓰기 × 13번 MeritTraits.** MeritTraits `function_guards_ok`는 남의 입구 점프를 `E9 rel32`(또는 FF25)이고 그 뒤 16바이트까지 원본일 때만 받는다. 예전에는 6·7바이트 입구 뒤를 0x90으로 채워서 F_COMMIT(1ED8F0)에서 거부됐다. 이제 모든 논공 입구와 6C6810은 점프 5바이트만 쓴다(뒤 바이트는 실행되지 않음, 게이트가 원래 길이만큼 복사해 둠). 저장 CALL 3FA342는 이미 `E8 rel32 + 90 90`(R40이 받아 주는 모양)이다. MeritTraits가 우리 다리를 함수로 부를 때 다리 끝의 `cmp [rbx+18h],10h`는 MeritTraits 쪽 rbx(게임 rbx 또는 obj)를 읽으니 안전하다(SAN14_MeritTraits.dll 0x6e60 확인).
3. **전투력 2AAF30 × 11번 FieldLeader3D (`native_expert_links.inl`, `native_split_install.inl`).** 3D 런타임(별도 프로그램)은 필드가 준비되면 177곳을 한 번 비교하고 `FieldLeader3D_PoC.dll`을 넣는다. 그 뒤로는 비교하지 않는다. `ModPackBridge.ini` [Mod] Enabled·[ModPack] Field3D가 켜져 있으면 2AAF30 입구만 그 DLL이 들어온 뒤에 건다(`expert_power_late`). 첫 지도 화면(`services::first_map_ms`) 뒤 10분, 지도를 한 번도 못 봤으면 시작 뒤 60분 안에 안 들어오면 그래도 건다(값 2). 그동안은 원작 전투력(전문가 계수 꺼짐)이다. 3D의 29개 쓰기 자리 중 [2AAF30,2AAF40)는 없다. 따라서 늦게 걸 때 다시 스냅숏을 뜨지 않는다(CAS가 실패하면 기록만 남김).
   - 남는 위험: 2AAF30의 7바이트는 명령 2개(3+4)다. `replace_code16`은 스레드를 세우지 않으므로, AI 스레드가 정확히 2AAF33에 멈춰 있는 순간에 쓰면 그 스레드가 깨진 명령을 읽는다. 다른 늦은 게시(IC 늦은 줄들)와 같은 성질의 아주 작은 위험이다.
   - 3D 검사 후보로 보였던 16E4C0·5726B0·1C9B70·2435D0·932940·16C740·1C8240은 모두 부르기만 하거나, 꺼진 추적 기능(ai_trace)의 표다. 우리가 쓰는 자리는 2AAF30과 16B86C뿐이다.
   - 의용병 무리(조조전) 교환 피해 CALL 16B86C는 3D가 같은 CALL에 자기 E8을 쓴다(`fl_patch_specs`). 3D가 켜져 있으면 이 한 부분만 끈다(`band_exchange_rejected` 값 4). 3D 함수 위에 이어 붙이기는 다음 일이다.
4. **군사보고 9332B0 × 14번 TraitHover·4번 StatusColor·22번 Condition (`native_advisor_briefing.inl`).**
   - 가드: 9332B0+0x30 줄은 StatusColor(9332C5, 11바이트)·Condition(9332D0, 5바이트)이 뒤쪽을 고친다. 230950+0x30 줄은 StatusColor가 230978(14바이트)을 고친다. 전체 해시가 다르면 앞부분(0x15 / 0x28) 해시로 통과시킨다(`guard_prefixes`, `advisor_guard_prefix_tolerated`). 우리 9332B0 훅은 앞 5바이트만 쓴다.
   - TraitHover는 9332B0 앞 16바이트를 두 번 본다: 시작할 때(표 0x69C0의 0x3E번, 성공하면 +0xA7208=1)와 UI 칸 첫 호출 때의 InitOnce(+0xA7210, 콜백 0x3720; 다르면 스스로 내림). 그래서 TraitHover가 켜져 있으면 9332B0 훅은 그 InitOnce가 끝난 뒤(`(+0xA7210 & 3)==2`)에 건다(`trait_gate`). 이 두 오프셋은 파일 FNV-1a `1DB191CBEAC8E687`(30,208바이트, R43.57) 판에만 맞으므로, 다른 판이면 걸지 않는다(상대 우선, `advisor_text_traithover_yield` 값 4). 90초 안에 안 올라오면(값 1) 또는 올라와서 30초 동안 시작 표시가 0이면(값 3) 건다.
   - 그래서 TraitHover가 켜진 판에서는 개성 UI가 한 번 쓰이기 전까지 군사보고 글 잡기(9332B0)가 비어 있다. 그동안 수입 보고는 「숫자를 못 읽음」으로 원작 보고 화면을 그대로 보여 준다(`report_state` 경로의 fallback). 사용자가 승인한 「상대 점프 뒤 이어 붙이기」는 TraitHover가 9332B0에 점프를 쓰지 않아서(검사만 함) 할 수 없었다 — 보고 때 역제안으로 알린다.
5. **13D9458 × sam14 안개 CORE31 (`native_layout_core.inl` `chain_rules`).** FogTrial은 FogLoader가 첫 DirectInput8Create에서 올린다. CORE31은 올라온 직후 한 번 13D9458 == 44ED30을 본다(표 0x178dd0/0x178f90). C48은 나중에 같은 칸을 쓰고 우리 Layout 값은 받아 준다(「C48 chained the AI mod's main-map update」). 그래서 `scenario_editor`·`advisor_briefing`의 13D9458 훅만 FogTrial이 그 칸을 자기 값(자기 이미지 안)으로 바꾸거나 올라온 뒤 30초가 지날 때까지 기다린다.
   - 두 훅이 같은 걸음에 풀리면 등록 순서로 건다: 편집기(먼저 등록)가 FogTrial 값 위에, 군사보고가 편집기 값 위에 이어 붙는다. 규칙 순서로 걸면 편집기가 OtherOwn으로 거절된다. FogTrial을 기다리는 동안에도 편집기 owner 상태는 「걸림」이라 타이틀의 「시나리오 편집」 줄은 그대로 나온다(`hook_owner_state`는 PENDING을 가장 뒤로 둔다).
   - `chain_rules`에 `site_id`(GA id, 0 = owner 전체)·`grace_ms`·`load_ms`·`in_module`을 더했다. 한 훅을 여러 규칙이 잡을 수 있고(비트), 모든 규칙이 놓아야 건다. 예전 `chain_wait_step`은 owner 이름만 보고 첫 규칙을 골랐다(조건을 안 봄). advisor × DomesticTalent도 13D9458 한 칸만 잡게 좁혔다.
   - **남는 문제(설치 뒤 확인, local535에 안 고쳐짐): 통패 22번 DomesticTalent도 같은 칸을 먼저 잡는다.** CORE31 검사 코드(FogTrial 0x1315a0 고리)는 칸 값이 원래 44ED30이거나 안개 자기 값일 때만 통과하고 다른 모듈 예외가 없다. 22번(`domestic_talent.cpp` `SAN14_ModInitV1`)은 `SAN14_FogTrial.dll`과 `SAN14Mods\Fog121\SAN14_FogEngine121.dll`이 둘 다 있을 때만 안개를 기다리고, 아니면 ModCore 시작 때 바로 칸을 잡는다. 사용자 폴더에는 Fog121 엔진이 없다(sam14 1.8은 FogTrial만). local534에서 편집기가 16:56:05에 이미 남의 값 위에 이어 붙은(`layout_chained`) 것도 이것으로 보인다. 그래서 우리 두 훅이 기다려도 CORE31은 22번 값을 보고 꺼질 가능성이 크다. sam14 C48은 「22번이 나중에 걸리면 그 뒤에 이어 붙기」를 이미 갖고 있으므로, 22번 시작을 CORE31 뒤로 미루면 셋이 이어진다(compat1210d 역제안).
6. **전투 AI 시작 검사 기록 (`split_guards_match`·`split_publish`, 전투 DLL).** 조용히 돌아가던 `!prepared || attempted`도 `split_publish_skipped`로 남긴다.
   - **찾은 원인(로그로 추정, 실게임 미확인):** 사용자 설정은 `[diagnostics] cost_profile=1`이다. 진단 빌드에서 이 값이 켜지면 `ai_trace` 줄이 AI 노드 칸 13개를 측정용 함수로 바꾼다(`ai_trace::install(false,true)`). 이 줄은 표의 마지막 줄이라 원래는 전투 AI 게시 뒤에 돌았다. IC가 있으면 전투 AI 게시는 IC 검사 뒤로 미뤄지는데 `ai_trace`는 미뤄지지 않아 먼저 칸을 바꿨다. 그래서 전투 AI의 노드 칸 검사(kind 1)가 실패했다(local534 `combat_installed 0, 1`; IC 없던 13:50 판들은 1). 이제 IC가 있으면 `ai_trace`도 늦은 줄(`split_ic_late_row`)로 전투 AI 게시 뒤에 돈다. local534에서 전투 AI가 안 걸렸는데 어느 검사인지 기록이 없었다. 이제 첫 실패 검사(노드 칸·끊기 CALL·피해 입구·건설 허가 입구·출진 계획 CALL)와 거기 있던 값의 모듈 이름을 `ai행동교정모드호환성.log`(배포판에도)와 전투 로그 `combat_guard_failed`에 남긴다.

게임에서 볼 것: 통합패치 진단 문제 0건, 3D 적용 성공, 개성 UI를 한 번 쓴 뒤 군사보고 글, 안개 적용, 전투 AI가 걸렸는지(안 걸렸으면 호환성 기록의 「전투 AI」 줄), 논공 화면.

## 9. 같은 기능 선택 줄 확대 (compat1210d, 2026-12-10, 실게임 미확인)

사용자: 「그런데 통패 기능중에 우리 모드랑 비슷한게 많아.. 그것들 우리가 더 제대로 구현한게 많은데 (9개성이라던지 복귀라던지) 그리고 군사보고랑 통패 스킵은 우리가 호환 코드만 잘짜면 둘다 살릴수있다고 봐」 → 역제안(기본값 A 우리 우선 / B 상대 우선)에 「추천안대로」.

선택 줄은 세 조건이 모두 맞아야 돈다: ① 상대에게 공개 스위치(ini 키)가 있다, ② 우리 양보 규칙(peer rule)이 바로 그 키를 읽는다, ③ 그 키를 끄면 상대가 우리 자리를 비운다. 줄마다 R43.57 소스로 확인했다.

| 줄 ([compat] 키, 기본 1) | 상대 스위치 | 확인 |
|---|---|---|
| drag_learn·speed_buttons | (compat1210 그대로) | 기본값만 0 → 1 |
| battle_deaths | `Patch27\Options.ini [Features] Patch27Features` | **기본 0 그대로.** 이 키는 25번 전체 스위치라 끄면 타 세력 재야 등용·행동 중 관직 수여·이름 4자도 꺼진다(patch27.cpp 97줄). 전사만 끄는 `BattleDeathNotices`는 실행 때만 보고 25B022/27F716/25B0EB/27F7A9/297B6F 훅은 그대로 둔다 → 우리 훅을 그 위에 이어 붙이는 일이 따로 필요(후속) |
| collab | `ModPackBridge.ini [ModPack] Collab` | 9번 SAN14_Collab.dll은 13AA260/13A9E28 두 칸만 건다(upd_tools/DLL칸_학습.tsv). TraitHover는 그대로 둔다(아래) |
| stats200 | `Stats200New.ini [Mod] Enabled` | 우리 기능은 편집기 스위치(scenario_editor.enabled)만 본다. 선택 줄은 설치기 묶음 규칙(묶음 없는 줄 = 묶음 스위치)에 따라 편의성 묶음(groups.convenience)도 켜져 있어야 돈다 |
| domestic_selection | `DomesticAI.ini [DomesticAI] AiRotate` | 22번은 7B0B0 안의 7B17B CALL을 건다. AiRotate=0이면 원래 호출이 그대로 지나간다(domestic_ai.cpp 101줄). 양보 규칙에 AiRotate 조건을 더했다. 22번의 세 훅(7B17B CALL, 9FA17, 3E9C6)은 AiRotate와 상관없이 걸리지만(domestic_ai.cpp 139~146줄) 우리 자리는 가상 함수 표 1349E98·134F918 두 칸뿐이라 바이트가 겹치지 않는다 |
| fast_menu (+layout_keep) | `ExtBridge.ini [Ext] FastMenu` | 30번 SAN14_FastMenu.dll을 ExtBridge가 이 키로 올린다. 두 양보 규칙이 모두 이 키를 읽으므로 한 줄로 둘 다 푼다(also). 렉 제거의 키는 여전히 groups.performance 하나 |
| scene_summary | `SceneSkip.ini [SceneSkip] Summary` | 턴 끝 결과 창만 끈다. Summary는 시작 때 한 번 읽고(scene_skip.cpp 440줄), 결과 창 훅은 설치된 채 실행 때 Summary를 본다. 이력 필터(936980)도 Summary=0이면 아무것도 모으지 않고 게임 이력 줄은 그대로 남는다(238줄). 재해 장면 생략(scene_yield)은 그대로 |

만들지 않은 줄과 까닭:
- **9칸**: 통합편의(IC)가 시작 함수에서 `SAN14_Traits9.dll`을 조건 없이 불러 `SAN14_ApplyTraits9`를 부른다(IC 0x4bc59~0x4bd1b 기계어, 앞에 ini 검사 없음; Engine.cs 514줄 「있기만 하면 불러서」). 13번 MeritTraits도 `ensure_nine()`으로 5자리를 9로 바꾸고 `SAN14_Traits9_UI.dll`을 스스로 올린다(merit_runtime.c 479~493줄). 끄는 키가 없다. 사용자 폴더는 13번이 켜져 있어 `Traits9Module=0`인데도 9칸 파일이 올라온다.
- **개성 툴팁(trait_hover)**: 14번 TraitHover 키는 있지만, 우리 trait_hover가 거는 vtable 칸 146곳이 `SAN14_Traits9_UI.dll`의 개성 설명 칸 146곳(r43_t9slots.h)과 모두 같다. TraitHover만 끄면 우리 훅이 9칸 화면 부품 위에 이어 붙어 설명이 두 번 돌 수 있다. 9칸과 같은 이유로 뺐다.
- **명승 연출**: SettingsHelpScenic는 모듈 스위치뿐이라 끄면 설정 창 도움말도 같이 꺼진다. 그 모듈도 13D5F90/144A278에서 영상·대화를 건너뛰고 결과·이력을 남겨 우리 일과 같다 → 상대 것을 그대로 쓴다.
- **고용무장 얼굴**: 32번 HiredFace는 331416/33149a/336a0e/339729에 거는 다른 기능이다. 우리 face_keep_portrait의 양보는 `SAN14Mods` 폴더만 보는 넓은 규칙이라 이 스위치로 풀리지 않는다. 통패 소스에는 892234/85AE70을 거는 곳이 없다(통합편의 바이너리는 미확인) → 따로 볼 일.
- **지역담당관**: 34번은 이제 이름 색만 바꾸고(Face=0) 우리 초상화와 같은 기능이 아니다. local534의 거절은 다른 원인이라, 이번 판부터 다른 구간 번호와 주소를 `region_officers_guard_rejected army=<번호> value=<rva> hex=<크기>`로 남긴다. 같은 판에서 거절된 배속 버튼(`speed_buttons_guard_rejected army=<검사 비트>`)과 피해 미리보기(`damage_preview_guard_rejected army=<번호> value=<rva>`)도 같이 남긴다.
- **안개 × 22번 내정 인재 배치**: 22번은 ModCore 시작 때(적용확인.log 16:56:02) 13D9458을 잡고, 우리 DLL은 16:56:05에 올라온다. 우리가 22번 시작을 늦출 수 없다. 22번을 자동으로 끄지는 않는다(우리에게 같은 기능이 없음).
- **「복귀」**: 우리 기능에서 맞는 것을 찾지 못했다.

설치 뒤: 사용자 기능설정.ini의 [compat] 일곱 키(battle_deaths 빼고)를 1로 맞췄다(설치는 기존 값을 바꾸지 않고, 없는 키는 코드 기본 0 = 상대 우선이라 그대로 두면 「우리 우선」이 안 보인다). ModCore가 우리보다 먼저 올라오므로 첫 시작에는 상대 스위치만 바꾸고 이번 판은 양보를 유지한다 → 두 번째 시작부터 우리 기능이 돈다.

## 10. 충돌 전수 목록 (compat1210e, 2026-12-10, local536 기준)

사용자: 「툴팁은 우리가 나아 다른거 충돌 전수 리스트 줘봐」. 출처 네 가지를 합쳤다: ① 바이트 겹침 도구(`hook_map.py --no-exe` → `tools/compat/gallery_sites.py`, 우리 활성 736곳 × 상대 5,060줄 → 69건: 통패 42, 통합편의 확인 구간 18, sam14 6, 계절 3) ② Layout 양보·이어 붙이기 규칙(`peer_rules`·`chain_rules`) ③ local534 바이트 거절 기록 ④ 통패가 11-09에 직접 정리한 「AI 모드 v15.9 호환 분석」(`STATUS_R43.md` 357줄, 옛 판 기준이라 현재 바이트로 다시 확인).

**A. 같은 기능, 선택 줄 있음 (호환 탭)**

| # | 우리 | 상대 | 기본 | 비고 |
|---|---|---|---|---|
| A1 | 전사 연출·기록 | 통패 25번 Patch27 | 0 상대 | 상대 키가 25번 전체를 끔. 둘 다 살리려면 상대 훅 5곳 뒤 이어 붙이기 |
| A2 | 전법서 끌어 배우기 | 통패 30번 DragLearn | 1 우리 | |
| A3 | 진행 배속 버튼 | 통합편의 6번 | 1 우리 | local534 우리 바이트 거절(원인 기록 `speed_buttons_guard_rejected`) |
| A4 | 콜라보 개성·전법 해금 | 통패 9번 Collab | 1 우리 | |
| A5 | 능력치 상한 200 | 통패 17번 Stats200New | 1 우리 | 편의성 묶음 필요 |
| A6 | AI 내정 개발 순서 | 통패 22번 DomesticAI(AiRotate) | 1 우리 | 바이트 겹침 없음 |
| A7 | 지도 메뉴 대기 줄이기(렉 제거) | 통패 30번 FastMenu | 1 우리 | layout_keep도 함께 |
| A8 | 군사보고(턴 끝 결과 창) | 통패 4번 SceneSkip 결과 창 | 1 우리 | 연출 생략은 함께 돎 |

**B. 같은 기능, 선택 줄 없음 (지금 상대 우선 = 우리 양보)**

| # | 우리 | 상대 | 막는 것 |
|---|---|---|---|
| B1 | 개성·전법 툴팁 | 통패 14번 TraitHover(152칸) + 9칸 화면 Traits9_UI(146칸) | 상대 소스 없음, 14번 키를 꺼도 Traits9_UI가 같은 146칸을 쥠. **사용자 결정: 우리가 나음** → 상대 DLL 훅(정확한 해시) 필요 |
| B2 | 개성 9칸 본체 | 통패 9번 Traits9 | 통합편의가 ini 없이 늘 불러옴(소스 없음), 13번 가챠가 씀 |
| B3 | 9칸 화면들 | 통패 9번 Traits9_UI | 13번이 스스로 올림 |
| B4 | 명승 연출 생략 | 통패 4번 SettingsHelpScenic | 모듈을 끄면 설정 도움말도 꺼짐 |
| B5 | 게임 안 숙련 공방 설정 줄(expert_ingame) | 통패 1번 모드 설정 창 칸 141F250·141F270 | 같은 설정 화면 칸 |
| B6 | 중개 확장 | sam14 발탁·육아 | 사용자 결정(sam14에 줌) |
| B7 | 렉 제거 「초상화 유지」(face_keep_portrait, 892234·670AF1·670B53·670BA2) | SAN14Mods 폴더만 있어도 양보 | 통패 소스·sam14 사본·통합편의 확인 구간 어디에도 이 자리가 없음 → **불필요한 양보로 보임**(U35 때 보수적으로 넣은 규칙) |

**C. 다른 기능, 같은 자리 → 함께 돌게 이어 붙임 (compat1210/c, 실게임 미확인)**

| # | 우리 | 상대 | 처리 |
|---|---|---|---|
| C1 | 숙련 공방 설정 화면 vt 3칸 | 통패 1번 모드 설정 창 | 상대 뒤 이어 붙이기 |
| C2 | 군사보고 13D9458 | 통패 22번 내정 인재 배치 | 상대 뒤 이어 붙이기 |
| C3 | 군사보고·편집기 13D9458 | sam14 안개 CORE31 | 안개가 칸을 쓰거나 30초 뒤 |
| C4 | 군사보고 6자리(재해·등용·보물) | 통패 4번 연출 생략 | 상대 브리지를 원래 함수로 부름 |
| C5 | 군사보고 글 잡기 9332B0 | 통패 14번 TraitHover·29번 항장색·기색 DetailPlace | TraitHover 검사 끝난 뒤(그동안 원작 보고 화면) |
| C6 | 전법 우선순위 vt 2칸 | 통패 16번 출진 프리셋 | 상대 뒤 이어 붙이기 |
| C7 | 포로 논공 저장칸 13A9BF0 | 통패 21번 포로 귀환 | 상대 뒤 이어 붙이기 |
| C8 | 일기토 이어 달리기 44DF40 | 통패 19번 FPS120 + 통합편의 6번 준비표 | 통합편의 확인 + FPS120 뒤 |
| C9 | 논공 연결 3FA342 / 1ED8F0·6C6810 | 통패 13번 가챠 / 통합편의 2·3번 | 입구 5바이트만, 통합편의 확인 뒤 |
| C10 | 전투력 계수 2AAF30 | 통패 11번 3D 조형 | 3D DLL이 들어온 뒤 |
| C11 | 의용병 무리 교환 피해 16B86C | 통패 11번 3D 조형 | **3D가 켜지면 이 부분만 끔**(이어 붙이기는 후속) |
| C12 | 길찾기 가속 184D60·1857B5 | 계절 맵 길찾기 + 통합편의 101·102번 | 먼저 건 쪽이 돎, 결과 같음 |
| C13 | 출진 4곳·조조전 띠 4곳·경로·UI 입력·레이아웃 유지 | 통합편의 시작 확인 구간 | 통합편의 확인 뒤 걸기 |

**D. 바이트 거절, 원인 모름 (local536에 원인 기록 추가)**: D1 배속 버튼(A3) · D2 지역담당관 초상화(사용자 34번 Face=0이라 양보 규칙도 안 맞음) · D3 피해 미리보기. 셋 다 통패 소스·겹침 도구에 그 자리를 쓰는 상대가 없다 → 소스 없는 DLL(통합편의·Traits9·TraitHover·sam14) 후보. 기록: `speed_buttons_guard_rejected`(mask)·`region_officers_guard_rejected`(index, rva, size)·`damage_preview_guard_rejected`(index, rva).

**E. 기능만 겹침, 바이트 겹침 없음 (둘 다 돎)**

| # | 우리 | 상대 | 결과 |
|---|---|---|---|
| E1 | 인구 월간 증가 배율 | 통패 28번 분기 인구 보너스(+3,000/+5,000) | 효과가 쌓임(충돌 아님) |
| E2 | 명품창고·명품/관직 수여 | 통패 30번 DragGive 명품 다중 수여 | 수여 방법이 둘 |
| E3 | 컴퓨터 자동 내정 | 통패 22번 DomesticCE(명령서 99장·최소 인구 1만·명승 투자 금 제한) | 다른 부분, 함께 돎 |
| E4 | 지역담당관 초상화 | 통패 34번 공석 경고 | 다른 일. Face=1이면 같은 일 → 양보 |
| E5 | 파견 남은 일수 | 통패 25번 원격 등용 이동 일수(232F70) | 현재 빌드는 그 자리를 안 씀 |
| E6 | 능력치 경험치 표시 | 통패 29번 항장·부상 색 | 현재 빌드 겹침 없음 |
| E7 | (같은 기능 없음) | 통패 32번 HiredFace 고용무장 원본 얼굴(331416 등) | 다른 자리 |

**F. sam14(소스 없음): 상대 DLL 안에 우리 자리의 원본 바이트 사본 = 그 자리를 거는 것으로 추정, 미확인**: F1 군사보고 그림 닫기 4421F0 ↔ 육아(Yuga) · F2 논공 F_COMMIT 1ED8F0 ↔ 육아 · F3 논공 저장 CALL 3FA342·3FCAC4 ↔ 안개(FogTrial). (multiplay 330B50·modpack_dll 44E7D0 행은 은퇴 모듈이라 해당 없음.)

**G. 상대끼리 충돌 (우리 밖)**: G1 sam14 안개 ↔ 통패 22번 내정 인재 배치(13D9458, 22번이 3초 먼저 잡아 안개 CORE31 검사 실패, 해결 = 22번 「내정 인재 배치」 끄기) · G2 통합편의 6번 ↔ 통패 19번 FPS120(44DF40 순서 경쟁, 통패 기록).

**H. 겹침 없음**: 기색 v1.2.11은 현재 빌드 바이트 겹침 0건(통패 11-09 표의 기색 3건은 옛 v15.9 기준, 기색 저장 571C60도 안 씀). 계절 맵은 C12 길찾기뿐.

## 11. 통패 설치기 34개를 기능별로 맞댐 (compat1210f, 2026-12-10, 추천 분류 초안)

사용자(설치기 화면 2장과 함께): 「이걸로 번호말고 기능으로 우리모드랑 비교해보자 굳이 호환 안시켜도 되는거 선택해도 되는거 아니면 훅걸어서 호환코드 짜야하는거 리스트업해줄게」. 아래는 사용자가 줄 단위로 바꿀 수 있는 **초안**이다(결정 아님).

출처: 통패 설치기 설명(`ip_r43_57/src/installer101/Spec.cs` 30~69줄), 기능 대장(`upd_tools/기능_대장.tsv`), 우리 `development/installer_map.json`, §10, 게임 폴더 기록. 화면의 「게임 적용」 칸은 16:56 판(local534, `SAN14_기록/적용확인.log` 16:56:32) 기준이다. local535·536은 아직 돌리지 않았다.

갈래: **가** = 호환 안 해도 됨 · **나** = 한쪽만 고르면 됨 · **다** = 훅·호환 코드로 둘 다 살림.
근거: [소스] 통패 또는 우리 소스 · [표] 통패 자리표(`우리자리*.tsv`)·겹침 도구 · [로그] 게임 기록 · [미확인] 바이트를 보지 못함. 겹침 도구 입력에 없는 통패 DLL: AISearch, NoExecute, RoninEscape, Population, AutoPersonnelRepair, FieldLeader3D 런타임, TraitHover, Traits9, Collab(소스 없음, 자리표에도 없음).

**다 — 아직 안 함**

| 통패 기능 (번호) | 우리 대응 | 할 일 | 근거 |
|---|---|---|---|
| 개성·전법 마우스 설명 (14, 9칸 화면) | 개성·전법 툴팁 | 사용자 결정 「툴팁은 우리가 나아」. 두 DLL 소스 없음 → 정확한 해시일 때만 상대 DLL 훅 | [소스 없음] |
| 개성 9칸 (9·13 공용 부품) | 개성 9칸 | 통합편의가 ini와 상관없이 불러오고 13번 가챠가 그 칸을 씀. 우리 우선이면 상대 DLL 훅 + 13번 가챠가 우리 9칸에서 도는지 확인. 위험 큼 | [소스 없음] |
| 주메뉴·버튼 그래픽 (31) | 우리 UI 그림 색인(ScreenLayout 레코드 22개) | 통패 설치기 16:39 기록 「같은 레코드를 다른 모드가 바꿔 둠 → 그래픽은 설치하지 않았습니다」. 31번 레코드 9개 중 **301526D7** 하나가 우리 진행 속도 버튼 그림 공용 아틀라스(옛 설계 `LAYOUT_DLL_COMPAT_DESIGN.md` S1). 현재 색인에 31번 레코드 0/9, 오늘 백업 6개 모두 남의 레코드 0. 우리 설치가 지운 것이 아니라 통패가 건너뜀. 해결: 우리 301526D7 수정을 런타임으로 옮기거나 합친 레코드 → 사용자가 통패 설치기 다시 실행. 훅 아님(설치 파일) | [바이트] 통패 f31 페이로드 대조 |
| 전사 알림 (25) | 전사 연출·기록 | 지금 선택 줄(기본 통패). 둘 다 살리려면 Patch27 훅 5곳 뒤 이어 붙임(Patch27 소스 있음) | [소스] |
| 모드 설정 창 (1) | 게임 안 숙련 공방 설정 줄 | 설정 칸 141F250·141F270이 같음, 지금 우리 줄 양보 → 칸 이어 붙이기 | [표] |
| 3D 조형 (11)의 교환 피해 자리 | 의용병 무리 교환 피해 16B86C | 지금 3D가 켜지면 우리 부분 끔 → 이어 붙임 | [소스] |

**다 — local535·536에서 이어 붙임 (실게임 미확인)**

| 통패 기능 (번호) | 우리 대응 | 처리 |
|---|---|---|
| 논공 개성 가챠 (13) | 논공 확장 | 논공 입구 5바이트만, 통합편의 확인 뒤. 화면의 「13번 시작 실패」는 local534 판 |
| 출진 프리셋 (16) | 출진 화면 전법 우선순위·출진 기억 | 상대 뒤 이어 붙임 |
| 포로 관직 유지·귀환 (21) | 같은 기능 없음(논공 인물 읽기 13A9BF0만 같은 칸) | 상대 뒤 이어 붙임 |
| 내정 인재 배치 (22) | 군사보고 13D9458 | 상대 뒤 이어 붙임. sam14 안개와는 상대끼리 충돌(22번 이 기능 끄면 풀림) |
| 재해·등용 결과·보물 발견 생략 (4) | 군사보고 6곳 | 상대 브리지를 원래 함수로 부름 |
| 항장·부상 색 (29) | 군사보고 글 잡기 9332B0 | TraitHover 검사 뒤 |
| 120프레임 (19) | 릴레이 일기토 44DF40 | FPS120 뒤 |
| 3D 조형 (11) | 숙련 공방 전투력 계수 2AAF30 | 3D DLL이 들어온 뒤 |
| 함께 이동·수행 (5) 등 통합편의 시작 확인 구간 | 출진·조조전 띠·경로·입력·레이아웃 유지 | 통합편의 확인 뒤 걸기 |

**나 — 선택 줄 있음 (local536 「호환」 탭)**: 콜라보 해금 (9) 우리 · 능력치 상한 200 (17) 우리(편의성 묶음 필요) · AI 내정 순환 (22-⑤) 우리 · 메뉴 빠르게 (30) 우리 렉 제거 · 전법서 다중 습득 (30) 우리 · 턴 끝 결과 창 (4) 우리 군사보고 · 전사 알림 (25) 통패 · 진행 배속 (6) 우리(단 local534에서 우리 훅 바이트 거절, 원인 기록 대기. 둘 다 살리려면 통합편의 훅 = 다).

**나 — 선택 줄 없음 (이번에 새로 찾음)**

| 통패 기능 (번호) | 우리 대응 | 지금 | 고르는 법 | 근거 |
|---|---|---|---|---|
| 필드 3D 조형 (11) | 조조전 병종 그림 | 둘 다 필드 부대 그림을 바꿈. 사용자 ini `groups.ccz=0`이라 지금은 안 겹침. 함께 켠 결과 미확인 | 선택 줄 필요(통패 11번 키 확인 필요) | [미확인] |
| 2차 탐색 제한 (26-③) | 컴퓨터 군단 2차 탐색 생략 | 같은 원본(SAN14_AISearch v1.1)에서 옴. 우리 것은 남는 명령서로 전법을 배움. 16:56 판 `ai_search2_skipped` 0번(앞 판 300번), 설치 줄은 정상(`corps_domestic_installed` 1) → 통패 것이 먼저 막는 것으로 추정 | 선택 줄 가능: 통패 키 `SAN14Mods/modules/ExtBridge.ini [Ext] AISearch` | [로그][소스] |
| 안행·누선/투석 사거리 (33) | 숙련 공방 설정의 안행 사거리(2~3) | 둘 다 지금 2(원작). 둘 다 바꾼 결과 미확인(통패는 사용처 7곳+명령 판정, 우리는 2A9680 호출·2C9080) | 한쪽만 바꾸기, 또는 `Range.ini [Range] BowNaval`로 선택 줄 | [소스] |
| 인구 증가 보너스 (28) | 인구 월간 증가 배율 | 효과가 쌓임. 통패 기본 표준(꺼짐) | 한쪽만 켜기 | [소스] |
| 자동 포상·자동인사 탐색 (2) | 포상 위임·탐색 위임 | 사용자 ini에서 우리 두 키 1. 둘 다 켜면 두 번 처리될 수 있음 | 게임 안 버튼으로 한쪽만 | [바이트 미확인] |
| 명승 연출 생략 (4) | 명승 연출 생략 | 같은 효과. 지금 우리 양보(통패 모듈을 끄면 설정 도움말도 꺼짐) | 그대로 둠 추천 | [표] |
| 지역담당관 공석 경고 (34) | 지역담당관 초상화 | 기능 다름(Face=1이면 같은 일 → 양보). 우리 훅 바이트 거절 원인 기록 대기(§10 D2) | 원인 확인 뒤 | [로그] |
| (통패 기능 아님) | 렉 제거 「초상화 유지」 | SAN14Mods 폴더만 있어도 양보, 그 자리를 쓰는 상대 없음(§10 B7) | 양보 풀기 추천 | [표] |

**가 — 호환 안 해도 됨**: 사신 자동 거절 (3) · BGM (8) · 고유 무장·추가 3D 모델 149개 (10) · 연계 탭 (15) · 경험치 성장 억제 (18, 우리 경험치 표시는 그 값을 보여 줄 뿐) · 글씨체 (20, RRPreview.rdb는 우리가 안 건드림) · 도시 자원·병력 상한 (23) · 수여 능력치 미적용 (24) · 독립 미니맵 (27, 지금 설정으로 꺼짐) · 고용무장 원본 얼굴 (32) · 카메라 이동 끄기·반복 보고 넘김 (4) · 인재·포로 편의 (7, 우리 등용 보조와 다른 일) · 내정 ①내 지역 중점 자동(우리 자동 내정은 위임 군단·컴퓨터만, 직할 제외)·②AI 명령서 99장·③최소 인구 1만·④저돌 수정·⑥AI 명승 투자 금 제한 (22) · 타 세력 재야 등용·행동 중 관직·이름 4자 (25) · 처단불가·재야 갇힘 해소 (26) · 휠클릭 지역내정 (30) · 명품 다중 수여·명품 그림 칸 (30, 우리 명품창고와 수여 방법이 둘). 바이트 미확인: 3·5·7(통합편의 소스 없음, 시작 확인 구간만 앎), 26 처단불가·재야(소스 없음).

**참고**: 12번(필드 안개)은 통패 R41에서 삭제돼 목록에 없다. 사용자가 말한 「복귀」가 21번이면 우리 쪽에 같은 기능은 없다(우리 귀환 기능은 「교역 무장 소재 고정」, 대상이 교역 무장). 사용자 화면의 13번 빨간 줄·14번 부분 적용·31번 미적용은 위 줄에 반영했다.

## 12. 사용자 분류 확정과 코드 (compat1210g, 2026-12-11, 코드만·설치 안 함·실게임 미확인)

사용자 원문은 `development/USER_REQUESTS.md` compat1210g-01…-20. 「로컬설치하지말고 코드」에 따라 빌드 검사까지만 했다. 감지는 모두 게임 실행 중에 한다(사용자 「호환 훅코드는 게임켜서 상대코드를 감지하면 우리가 작동시키는거야 / 설치만으로는 모르니까 설치순서도 있고」).

### 12-1. 이번에 넣은 코드

| 줄 | 사용자 결정 | 코드 |
|---|---|---|
| -05 모드 설정 창 (1) | 훅으로 함께 | `expert_ingame` 양보 규칙 삭제. 통패 창은 숙련 설정 모드 2(`state+0x490==2`, `mod_settings.cpp` ModEnter), 우리 줄은 모드 1에서만 만든다(`expert_ingame_build`). 칸 141F250·141F270은 `expert_links` 이어 붙이기 규칙 그대로 |
| -06 3D 조형 ↔ 교환 피해 (11) | 훅으로 함께 | `native_ccz_bands.inl` `exchange_field3d_worker`: FieldLeader3D가 CALL 16B86C를 쓰면 그 값(모듈 안 또는 FF25 중계) 뒤에 `call_prepare`/`call_publish`로 이어 붙인다. 3D는 표시 기록만 하고 피해는 16B180 그대로(`combat_r20.h` 「gameplay_damage_unchanged」). DLL은 왔는데 30초 동안 CALL이 원래 값이면 우리만(how=3), DLL이 첫 맵 뒤 10분(맵 없으면 60분) 안 오면 우리만(how=2). 로그 `band_exchange_chain` |
| -07 콜라보·능력치 200·전법서 다중 | 우리 고정 | 선택 줄 3개 퇴역, `compat_choices` 고정 줄(fixed). 능력치 200은 편의성 묶음 없이 편집기만 켜져 있으면 우리 |
| -09 2차 탐색 제한 (26) | 우리 고정 | 고정 줄 `ai_search2`: ExtBridge [Ext] AISearch=0. 양보 규칙 `ai_search2`(그 키가 1일 때만) |
| -10 안행 사거리 (33) | 선택 | `compat.range_wedge`(기본 1). Range는 값과 상관없이 우리 7곳 CALL 바로 뒤(+5)에 점프를 쓴다(`range.cpp` C1~C7). 기록상 우리 훅이 먼저 걸린다(00:20:03 `range_rules_installed` → 00:20:08 Range OK). 우리 stub은 그 바이트를 건너뛰므로 우리가 먼저면 7곳은 우리 것. 「우리」 = Range [Range] BowNaval=2(표준, 투석 그대로). 「상대」(BowNaval>2) = `wedge_yield`: 우리 7곳을 걸지 않아 Range 점프가 돌고, 숙련 설정 안행 줄은 2에 고정 |
| -11 인구 보너스 (28) | 선택 | `compat.population`(기본 1): ExtBridge [Population] Bonus=0(WarLoss 그대로). 상대 쪽이면 우리 인구 배율이 쉰다 |
| -12 자동 포상·자동인사 (2) | 선택 | `compat.auto_personnel`(기본 1). 2번은 통합편의 DLL 자기 메모리·저장에 있다(`mod_settings.cpp` S_IC/S_IC_REWARD_ON, AutoPersonnelRepair는 그 보정). 밖에서 쓸 스위치가 없어 이 줄은 아무것도 쓰지 않는다(`name=nullptr`). 「상대」 = 통합편의가 있으면 우리 포상·탐색 위임 양보, 「우리」 = 양보 안 함(통합편의 쪽은 사용자가 그 설정 창에서 끔) |
| -13 명승 연출 생략 | 우리 | `scenery` 양보 → SettingsHelpScenic 뒤 이어 붙이기(LF_C) |
| -14 초상화 유지 | 우리 | SAN14Mods 폴더 양보 규칙 삭제 |
| -19 이민족 모드 | 자동 해제 | `no_tribe_target_on()`: SAN14_Ijok.dll이 올라와 있고 [Ijok] Enable·AiAttackTribes가 켜져 있으면 처음 쓸 때 금지를 푼다. 기능설정.ini 값은 안 바꾼다. 로그 `compat_ijok_tribe_release` |

선택 줄은 이제 12개다(고정 4 + 선택 8). 선택 줄의 「끔」 값은 줄마다 다를 수 있다(`off`, Range는 "2"). 쓸 스위치가 없는 줄(`name=nullptr`)은 「우리」일 때 이번 시작의 양보만 멈춘다.

**확인한 것 / 미확인**: 모듈 파일 이름(`SAN14Mods/Ext/SAN14_AISearch.dll`·`SAN14_Population.dll`, 게임 폴더 `SAN14_Range.dll`·`SAN14_IntegratedConvenience.dll`)과 적용확인.log 순서는 확인. 인구 보너스 값은 0 표준·1 +3,000·2 +5,000(분기마다, `mod_settings.cpp` 92줄). Population DLL은 소스가 없어 Bonus=0일 때 우리 304D70 자리를 놓는지 미확인. Range가 우리보다 먼저 걸리면 우리 7곳 가드가 거절한다(`range_rules_skipped`) — 「우리」도 안 됨, 지금까지 기록에는 없음. Range Catapult>1이면 우리 7곳이 투석 사거리도 2로 덮는다(사용자 설정은 Catapult=1). 2차 탐색(26)·자동 포상(통합편의)이 우리 자리를 쥐는 바이트는 미확인. 이민족 해제(-19)는 빌드만 되고 검사로 돌려 본 적 없음.

### 12-2. 미룬 것 (이유와 설계)

- **-04/-08 전사 알림 (25):** Patch27은 BattleDeathNotices=0이어도 297B6F 점프(8바이트, 우리 구간과 같은 바이트)와 CALL 4곳을 그대로 둔다. 우리 297B6F 구간은 남의 바이트를 거절하고(REFUSE_IF_FOREIGN), 가드는 원래 CALL을 요구한다. 그래서 「우리」를 고를 수 없다. 설계: battle_deaths에 `SAN14_Patch27.dll` 이어 붙이기 규칙 → 규칙이 맞으면 구간이 Patch27의 E9 위에 쓰기 허용(우리 중계가 그 자리를 건너뜀) → 해제 때 Patch27 바이트 복원 → 선택 줄은 BattleDeathNotices=0을 쓴다. Layout에 「남의 구간 덮어쓰기」 지원이 새로 필요하다.
- **-03/-08 주메뉴 그래픽 (31):** 31번 레코드 9개 중 301526D7이 우리 배속 버튼 공용 아틀라스다. 선택하려면 `SplitManage.ps1`이 통패 쪽 선택 때 301526D7을 건너뛰고, 실행 중에는 그 레코드가 우리 것이 아니면 배속 ×4·×8 버튼을 끈다. 그다음 사용자가 통패 설치기를 다시 돌린다.
- **-01/-02 툴팁·9칸·13번 가챠:** 한 설계로 한다. IC/13번이 Traits9_UI 없이도 support_ui·bind_shared_hover·prepare_hover_x를 통과하게 정확한 해시 훅, X 칸은 `SAN14_MeritSlotDisplayV1`로 우리 9칸에 그림, ensure_nine 5곳 바이트를 우리 traits9와 대조. TraitHover는 이것과 함께만 끈다(따로 끄면 설명이 두 번 나올 수 있음).
- **-20 안개 × 편집기:** local534 기록 「CORE31 DISABLED … SAN14_ScenarioEditor.dll+0x4140」이 실제 충돌이었다. local535의 이어 붙이기 규칙(§8-5)이 고침이다: 편집기·군사보고는 FogTrial이 13D9458을 쓰거나 30초가 지날 때까지 기다린다. 실게임 미확인. 통패 22번이 같은 칸을 먼저 잡는 문제(§10 G1)는 상대끼리 충돌이다.

### 12-3. 사용자 질문 답 (보고와 같은 내용)

- 31번 = 통패 「CE 주메뉴·버튼 그래픽」. 왼쪽 주메뉴와 버튼 그림을 바꾸는 화면 자료(레코드 9개 + 새 그림 묶음).
- 그림 찌꺼기: 우리 UI는 세 곳에서 온다. ① 설치기가 디스크에 쓴 화면 자료(RDB 레코드) — 게임이 시작 때 읽고 DLL과 상관없이 남는다. 실행 중 숨김은 아직 없다(UI_RESOURCE_LIFECYCLE 8). ② (추정) Layout이 실행 중 만든 노드 — 원작 창이 닫힐 때만 장부로 지운다. ③ (추정) 코드로 그린 덧그림 — 그리기 목록 구독이 기능 양보와 따로 남으면 계속 그린다. 선택이 바뀌어 훅이 양보해도 ①은 그대로라서 빈 틀이 남는다. 사용자 화면이 어느 것인지는 아직 못 봤다.
- 모드 창 즉시 적용: 지금은 DLL이 시작 때 한 번 읽고 그때 훅을 건다(`native_mod_window.inl` 머리 주석, 확인). (추정) 타이틀 화면에서만은 다시 읽고 켜는 쪽 훅을 거는 것이 가능해 보인다(게임 자료가 아직 없음). 화면 자료(RDB)와 상대 모드 ini는 다음 시작부터다.

**설치 전 확인(local540 전)**: 사용자 기능설정.ini에 `compat.range_wedge`·`population`·`auto_personnel`이 아직 없다. Layout과 모드 창은 빈 키를 0(상대 우선)으로 읽는다. 설치가 설치기 기본값 1을 써 주지 않으면 통패 인구 보너스(Bonus=1)와 함께 우리 인구 배율이 새로 꺼진다. 설치 때 키가 써지는지 먼저 본다.
→ compat1210h에서 해결: 빈 [compat] 키는 설치기 기본값 1(우리)로 읽는다(Layout·모드 창·SplitManage 모두).

## 14. compat1212-13 (2026-12-12, 통패 호환 재개)

- 31번 주메뉴 그래픽: 통패 설치기는 설치 때 레코드 9개를 한 번 비교한다(Engine.cs ModelPlan). 우리와 겹친 것은 301526D7 하나였다. 우리 설치기는 301526D7·FEA5F28C를 넣지 않고 배속 ×4·×8은 원작 >>> 그림으로 둔다(SPEED_AND_SAVE). 우리 모드를 먼저 깔았던 게임은 우리 설치 뒤 통패 설치기를 한 번 더 돌려야 31번이 들어간다.
- 통패 진행 배속 모듈(ProgressSpeedModule)과의 선택 줄 `[compat] speed_buttons`는 그대로다(같은 898957 꼬리 점프).
- 출진 무장선택 개성 6~9칸(native_traits9.inl `traits9_sortie_extend`, CALL 7D791F): 통패 9칸 peer가 있으면 traits9 owner와 함께 양보.
- **local565 + 통패 R43.57 실게임(compat1212-14):**
  - 군사보고: `advisor_guard_failed` part 2 row 65 = 44ED30(0x5B4바이트 해시). 통패 DLL 안 주소 상수로 본 쓰기 자리는 FPS120 44F00D, 통합편의 44F24D·44F281, 안개 44F026·44F038. 앞 0x2D0바이트(44F000 전) 접두 가드를 더함(`advisor_briefing_profile.h` guard_prefixes).
  - 등용가능성: 통패 연계 탭(RelatedOfficersTab RC2.4)이 먼저 config +8/+16을 자기 힙 복사본으로 바꾸고, 열 번호를 213부터 쓰며, 나중에 목록의 표 포인터를 비교한다. 우리 `recruit_selector_init`은 포인터가 원작이 아니면 손을 뗐다. 이제 상대 복사본 안에서 원작 탭 3개의 번호 목록과 빈 원작 열 칸(18~212 중 가장 큰 번호)만 고친다(`recruit_foreign_tabs`, army = 이유 0 붙임).
  - 13번 MeritTraits 「prerequisite/hook verification failed」: F_BONUS 2ABDE0·F_STATUS 6DBAA0 입구의 남의 점프는 우리 `native_merit_links.inl`이다(「used as is」로 받음). 실패한 검사 이름은 상대 로그에 없다. 미해결(12-2 툴팁·9칸·13번 설계와 함께).
  - 11번 FieldLeader3D R24 `PATCH_NOT_COMMITTED Win32=87`: 결과 ZIP에 자리 정보 없음. 미해결.
- **local566 실게임(compat1212-15):** 군사보고는 접두 가드를 지나 part 3 slot 17(13D9458)에서 멈춤 — 22번 DomesticTalent가 칸을 먼저 씀. 칸 값이 DomesticTalent·FogTrial 안이면 받게 함(`slot_held_by_chained_peer`, 로그 `advisor_slot_peer_tolerated`; 이어 걸기는 chain_rules). 등용가능성 연계 탭 수정은 사용자 「등용가능성은 고치지마 그냥 군사보고 말풍선으로 합칠계획이야」로 되돌림(첫 시도 로그 `recruit_foreign_tabs` army=2 = 원작 탭 목록이 아님). 14번 TraitHover 「required code bytes differ (first site 0x00232030)」: 우리 traits9가 232030 안 2320AA(cmp ebx,5→9)를 씀 — 12-2 툴팁·9칸 설계 몫.
- **compat1212-16 (사용자 「논공은 우리꺼랑 통패꺼랑 하나만 선택가능해야해」, 「개성 마우스전법은 그거 끄고 우리꺼 쓰면 되잖아」):** `[compat] merit_gacha`(기본 1 = 우리) 선택 줄 — 1은 MeritTraits.ini [Mod] Enabled=0, 0은 원래 값을 돌려주고 우리 논공 확장이 양보(owner `merit_gacha`, `split_layout_yield`, feature_off 6 이유 9). 14번 툴팁은 키 없는 고정 줄 `trait_hover`(ModPackBridge [ModPack] TraitHover=0, 우리 tooltip_collab 켜짐일 때). 논공을 통패로 고르면 13번이 Traits9_UI를 올려 같은 툴팁 칸을 잡을 수 있음(미확인).
- **compat1212-18 (local567 판 + CPU 기록 lag1212):** ① 13번이 「prerequisite/hook verification failed」로 꺼진 원인 = `rules_prepare_native`(merit_runtime.c/native_rules.inc)가 F_BONUS `2ABDE0` 몸통 0x176바이트 전체를 SHA-256으로 비교한다. 입구 점프는 `native_guard_check`가 받아 주지만 이 해시는 못 넘는다. 개성 9칸 5자리(4A90B3·4A96D3·226FBF·2320AA·234737)는 우리 바이트와 13번 기대값이 같다. → `[compat] merit_gacha` 기본 0(13번 우선, 사용자 「호환원하는 사람들 대부분이 논공의 개성가챠 기능을 쓸려고」). 우리 선택 판정은 ModCore가 13번을 올리기 전에 돈다(`layout_compat_choice` loaded=0), 그래서 같은 시작에 13번이 깨끗한 2ABDE0를 본다(실게임 미확인). ② 4번 SceneSkip 고정 끔(군사 보고 켜짐일 때). ③ 렉: 큰 멈춤 2.58초·2.44초 두 번 모두 IC(44F281 진행) → `2AEC00` → 거리 표(142147F38) 없음 → `2B0CB0` 길찾기. IC는 2AEC00 몸통(0x16A)을 시작 비교표에 둔다 → IC 늦은 게시(`ic_late_publish`)에서 `ic_distance::install`, 돌아갈 주소가 IC 안일 때만 표 값.
- **compat1212-22 (사용자 「호환코드 짜는거 멈추고 논공 가챠 코드만 호환시키고 남은건 우리쪽에서 기능포기하는걸로 가자. 통합패치랑 호환 못해먹겠다」):** 통합패치 호환 작업을 멈춘다. `compat_choices` 가운데 `merit_gacha`(13번 논공 개성 가챠, 기본 0 = 13번 우선)만 사용자 선택을 따른다. 나머지 14줄은 모두 「상대 우선」: 예전에 우리가 쓴 상대 값은 다음 시작 때 `_prev`로 되돌리고(DragLearn.ini 등 → 통패 설치기 「다른 프로그램이 바꾼 파일」 거부도 풀림), 우리 기능은 peer_rules로 양보한다. 설치기의 선택 줄 8개는 퇴역. 이미 있는 훅 이어 걸기(chain)·ic_distance는 그대로 둔다(둘 다 도는 경우라 양보할 것이 없음). 통패가 없으면 이 줄들은 상대 파일이 없어 아무 일도 하지 않는다(단독 실행 그대로).
- **compat1212-24 (사용자 「군사보고가 왜 켜지지..? 군사보고 꺼도 렉걸리네 논공가챠 말고는 겹치는 코드 싹다 우리가 포기하게 만들어줘」):** 이어 걸기(chain_rules: 1번 설정 화면·22번 프레임 칸·27번 안개·16번 전법 칸·4번 경치 칸·21번 포로 저장 칸·통합편의 입력/keep 감싸기)도 포기한다. 규칙이 성립하면 기다렸다 위에 걸지 않고 그 훅이 양보한다(`force_peer`, 로그 `layout_chain_given_up`; ALL_OR_NONE 소유자는 통째로 양보). 4번 SceneSkip이 켜져 있으면 군사 보고 전체가 그 시작 동안 꺼진다(split_layout_yield). 통합편의 거리 표 답(ic_distance)도 걸지 않는다. 남는 것: 논공 가챠 선택, 통합편의 시작 검사 뒤 늦게 걸기(ic_gate, 우리 기능끼리의 순서일 뿐 상대 기능을 대신하지 않음).
- **compat1213-expert (사용자 2026-12-13 「이거하나만 살려줄래? 숙련 모드 공방 설정 + 인접지역 효과」, 제보 「18.1까지만 해도 … 잘 작동했거든요. 18.2버전부터 호환되지 않는것 같습니다」):** compat1212-24가 expert_links 규칙(1번 ModSettings, site 0 = 그 owner 훅 약 30곳 전부)까지 포기해 ModSettings.ini가 켜져 있으면 숙련 설정 화면 전체가 양보됐다(겹치는 칸은 141ED58·141F250·141F270뿐; 공방 16AEF4·인접 2B2A90은 통패와 안 겹침). ip_chain_kept()로 이 규칙만 포기 목록에서 빼 v18.1처럼 ModSettings 뒤에 이어 건다. 안행 사거리(33번 Range)는 통패 우선 그대로. 픽스처 layout_p3_fixture compat1213-expert.

## 13. compat1210h (2026-12-11, 사용자 「역제안대로 진행」 → 「로컬설치해서 확인해봐야지」)

### 13-1. 넣은 코드
| 항목 | 한 일 | 근거·검사 |
|---|---|---|
| 4·8 전사 알림 | 선택 줄 `[compat] battle_deaths`, 설치기 기본 1(우리). 「우리」는 25번 `BattleDeathNotices=0`만 쓴다(재야 등용·관직 수여·이름 4자는 그대로). 25번이 켜져 있으면(Patch27.ini Enabled + `Patch27Features` + `SAN14_Patch27.dll`) 우리 전사 훅은 25번 훅 5곳(368360 CALL 2, 295AA0 CALL 2, 295C5F 구간)이 다 걸릴 때까지 기다린 뒤 그 뒤에 이어 건다: CALL은 25번 중계를 `next`로, 구간은 25번 E9 8바이트를 덮고 우리 중계의 「아니오」를 25번 DeathBridge 중계로 보낸다. 25번 DLL이 올라왔는데 60초 동안 자리가 원래대로면 혼자 건다. 다른 바이트가 있으면 걸지 않는다. 옛 선택(25번 전체 끔, `battle_deaths_prev`)은 한 번 되돌린다 | `patch27.cpp`(우리가 먼저 쓰면 25번 계획 전체가 실패 창), ModCore runtime.log의 25번 7자리(298082·2982E3은 우리 훅 밖). layout_p3 고정 검사(중계 잇기·E9 덮기·해제 때 상대 바이트 복원·거절 4가지, 선택·되돌림) |
| Layout | `LAYOUT_CHAIN_RELAY`(64): CHAIN_OK와 함께일 때만 상대 14바이트 FF25 중계로 가는 CALL을 잇고, 상대 E9 구간을 정확한 바이트일 때만 덮는다. 다른 훅의 C-4 거절은 그대로 | layout_p3 |
| 31 주메뉴 그래픽 | 새 키 없이 `[compat] speed_buttons`에 합쳤다(우리 ×4·×8 버튼과 31번이 같은 아틀라스 301526D7을 써서 동시에 못 씀). 0 + 통합패치 설치(ModCore) → 설치기가 우리 배속 그림 4개를 뺀다(통패 설치기를 다시 돌리면 31번이 들어감). 301526D7을 다른 모드가 쓰고 있으면 4개를 모두 뺀다. 실행 중에는 우리 팝업 레코드(노드 8..11)가 없으면 회색 바꾸기·×4·×8 버튼 없이 원작 팝업 | 통패 Engine.cs ModelPlan(레코드 하나라도 남의 것이면 31번 전체 건너뜀). `tests/verify_ccz_layout_switch.ps1` I·J(아래 미확인) |
| 빈 [compat] 키 | Layout·모드 창·SplitManage가 빈 키를 설치기 기본값 1로 읽음. 설치 Apply는 빠진 키를 기본값으로 써 넣는다(local540에서 range_wedge·auto_personnel·population=1 확인). 읽기 규칙은 Apply를 거치지 않은 ini(손으로 고친 것·옛 사본)를 위한 것 | installer-gui, mod_window_model |

### 13-2. 미룬 것
- 1·2 툴팁·9칸·13번 가챠: 통패 14번·Traits9_UI는 소스가 없다. 정확한 해시 훅 설계는 그대로(12-2), 코드는 다음 빌드.
- 15 찌꺼기 숨김·16 즉시 적용: 원인 ②③이 추정이라 사용자 화면을 본 뒤 한 빌드로.

### 13-3. 확인 못 한 것
- 25번 중계 모양: 게임 폴더 `SAN14_Patch27.dll`(110592바이트) 기계어에서 정적으로 확인했다. 파일 오프셋 0xC574가 `FF 25 00 00 00 00` 6바이트를 쓰고 이어서 8바이트 주소를 쓴다(0xB059·0xB8E0은 14바이트 한 번에). 우리 `relay_far` 해석과 같다. 훅 엔진은 ModCore(10 KB 로더)가 아니라 Patch27 DLL 안에 있다. 실제 실행 바이트는 `battle_deaths_patch27_bytes` 로그(자리 0 = 첫 컷인 CALL, 4 = 구간)로 확인한다.
- ModCore가 자기 훅 바이트를 나중에 다시 검사하는지 모른다(소스 없음).
- `verify_ccz_layout_switch.ps1`는 검사 경로에 없고, 단독 실행은 D 단계(v15.3 자료 없음)에서 멈춘다. D만 뺀 임시 사본으로 돌려 I·J 포함 494개가 통과했다(2026-12-11).
- 작업 스레드 등록: 25번을 기다리는 스레드는 모듈 활성화(`enabled=1`) 뒤에만 등록하고, 등록 실패 때는 자기 핸들만 되돌린다. `layout_client` 핸들 목록에 등록 스레드를 함께 적어 다른 기능의 `rollback_to`가 이 핸들을 가져가지 않는다. 이 부분의 고정 검사는 없다(빌드·전체 회귀만).
- 처음 설치 때 실제 기능설정.ini의 `[compat] battle_deaths`는 옛 기본값 0이었다. 사용자 「우리코드써」에 맞춰 1로 바꿨다(나머지 줄은 그대로). 첫 시작에 ModCore가 이미 올라와 있으면 Layout이 「다음 시작부터」로 이번 시작은 양보하므로 두 번째 시작에서 이어 걸기가 돈다.

## 14. sam14 v3.5 편집기 끄기 조사 (compat1211-11, 2026-12-11, 기드라 RefExport `SAN14_Chat_3770095a156a4c0f`·`SAN14_FogTrial_d7e12626488e86ab`)

### 14-1. 채팅(SAN14_Chat.dll v3.5) 내보낸 변수의 뜻
- `ch_mod_on`(.data 0x204058) = ini `[Chat] Moderation`. `ch_start_core`(51B70)가 시작 때 한 번 쓰고 `ch_live_tick`이 한 번 읽는다. **채팅 켜짐 스위치가 아니다**(이름 추측 오류, 페이블 2차 답의 1순위 전제가 틀림).
- `ch_host_on` = ini `HostChat`(플레이어 입력 쪽 설정). 켜짐 스위치 아님.
- 진짜 켜짐 설정은 `San14ModSettings.ini [Chat] Enable`(`ch_set_enable`) — 시작 때만 읽음.
- `ch_visible`(0x44E174): `ch_tick_body`(57D70, 50 ms 작업 스레드 `SAN14_ChatStart` 고리)가 매 틱 `in_game && hooked_present && !cm_d3d_failed && (ui_ok==0 || (!ui_title && ui_in_game))`로 다시 계산. 읽는 곳 = Present 쪽 `cm_draw`(88F30, 0이면 바로 return), 마우스 `ch_input`(50AF0), `ch_msg_decide`. 0이면 틱이 `ch_inp_on`도 끔, 틱의 그리기(`ch_render` 41E90 호출 59BDA)도 건너뜀. → 「기록」이므로 밖에서 쓰면 50 ms마다 덮임(경합).
- `ch_ui_title`/`ch_ui_in_game`: 쓰는 곳은 `ch_read_ui`(4820, 내보냄)뿐, 호출은 `ch_engine_tick`(1C440) 한 곳(틱 스레드). 게임 UI 스택 맨 위 이름(`ch_top_name`)을 ReadProcessMemory로 읽어 타이틀·게임 밖이면 채팅이 스스로 숨는 길.
- `ch_closed`: 사용자 저장 설정(SAN14_Chat.ini `[Panel] Closed`, 지금 사용자 값 1). 닫혀도 칩을 그리고 칩 클릭 → `ch_closed=0`+`ch_save_req=1` → ini 저장. 임시로 쓰면 사용자 설정을 바꿀 수 있음.
- 결론: 「내보낸 변수 쓰기」만으로 채팅을 깨끗이 끌 자리는 없다. 깨끗한 길 = `ch_read_ui` 입구 훅(이름+바이트 패턴)으로 편집기 동안 「게임 밖」 보고 → 채팅이 자기 숨김 길(그리기·마우스·키 입력 함께)을 탐.

### 14-2. 안개·미니맵(SAN14_FogTrial.dll v3.5)
- 내보낸 것은 함수 4개뿐(`SAN14_ApplyFog`, `SAN14_FogCompat48`, `SAN14_FogPointVisible`, `SAN14_FogUnitVisible`). 보임 함수 둘은 2D 모드 질의용(14.0 검증결과의 FogEngine121 별칭)이라 지도 칠하기를 끄지 못한다.
- 켜짐류 이름(`cm_on`, `cm_on_btn`, `w160_enabled`, `f41_front_enabled` …)은 모두 내보내지 않은 내부 변수 → 12-11 규칙상 쓰기 금지.
- 칠하기 길은 게임 함수 훅 여러 갈래(`army_visible`, `terrain_colors_*`, `site_draw_*`, `label_*`, `draw_trial`)라 한 곳으로 끌 수 없다. 끄려면 내부 함수 여러 개에 패턴 훅(새 기반·큰 조사).
- 다른 모드 DLL 안쪽 코드를 고치는 기반은 우리 저장소에 아직 없다(Patch27 25번은 게임 EXE 자리에서 상대 대상만 판별).

## refactor1214-48 이민족 모드를 켰는데 컴퓨터가 이민족을 치지 않는다 (2026-12-16 조사, 역제안, 구현 안 함)

읽은 교훈: MOD_DEV_LESSONS AB(규칙을 한 입구에만 걸어 다른 길을 놓침), BI(상대가 언제 보는지에 맞춘다).

확인한 것(공개판 v18.3.5 = `0b488ca7`, 이 PC 로그, 이민족 0.4 글과 로그):

- 자동 해제 `no_tribe_target_on()`은 처음 넣은 판(`1158889e`)·공개판·지금이 같은 코드다. 이 PC에서 12-11 네 번, 12-12 두 번 `compat_ijok_tribe_release`가 남았다.
- 제보한 이용자는 금지를 꺼 두었고 AI 모드를 지워도 같다고 했다. 그러므로 해제 고장은 원인이 아니다.
- 이민족 모드가 푸는 원작 자리는 전선 분류 `CFEB0` 안의 두 곳(`D01B6` 이민족 제외, `D01EE` 친밀 제외)과 공성 피해 다섯 자리다. 출진을 명령하지는 않는다(그 모드 안내에도 「실제로 출진할지는 AI가 정한다」고 적혀 있다).
- 두 모드를 함께 켠 이 PC 실행 6번(게임 안 272일): 컴퓨터의 성 공격 명령(`dispatch_native_command`, 행동 4) 71건 중 이민족 성(47~51) 0건. 짧은 실행이라 「원작은 절대 안 한다」는 근거는 아니다. 원작이 왜 고르지 않는지(병력 비교로 추정)는 확인하지 않았다.
  - 판독 주의: 행동 7의 hex는 성이 아니라 부대 번호다. 47~51이 나와도 이민족 성이 아니다.

우리 모드에서 감지와 상관없이 이민족을 빼는 자리(공개판에서 모두 늘 켜져 있음). 위 272일에는 이민족 성으로 간 명령이 우리 훅까지 온 적이 없다(거절 기록 `layer_unowned` 7번·`sortie_big_refused`도 0). 그러므로 이 자리들은 측정된 원인이 아니고, 모드가 스스로 이민족을 치지 않는 까닭일 뿐이다:

| 자리 | 하는 일 | 이민족 모드와 함께일 때 |
|---|---|---|
| `native_campaign_departures.inl` `campaign_saturated_departures` | 병력 7만 이상인 성이 가장 가까운 적 성으로 출진 | 이민족 성은 후보에서 빠짐. 모드가 스스로 이민족을 치는 길이 없음 |
| `native_siege_guard.inl` `military_layer::owned` refuse(7) | 공격 군세를 모드가 지휘 | 이민족 성으로 간 군세는 원작 판단표가 맡음 |
| `native_officer_rotation.inl` `front_cities`, `native_ai_nodes.inl` `front_city` | 세력 1~45와 맞닿은 도시만 전선 | 이민족과만 맞닿은 도시는 후방이라 싸울 장수가 다른 전선으로 감 |

이민족 모드가 못 건 자리(이 PC 로그):

- `22FFC0`(도시 병사 상한): 시나리오 편집기 DLL이 그 안의 CALL `22FFDD`를 늘 바꾼다(`caps::install`). 공개판도 같다. 이민족 성의 최대 병력이 30만으로 남는다.
- `431820`(정산 단계): 우리 시간 측정 `face_timing`이 `431824`를 바꾼다. `[diagnostics] cost_profile=1`일 때만이라 보통 이용자에게는 없다.

역제안(모두 이민족 모드가 실행 중이고 AiAttackTribes가 켜져 있을 때만, 독립한 이민족만). 1~3은 고장 수리가 아니라 새 동작이다(모드가 컴퓨터에게 이민족 공격을 시킴). 4는 실제 충돌의 수리, 5는 진단이다:

1. 포화 출진이 이민족 성도 목표로 고른다. 보낼 병력 + 5,000이 그 성의 병력 이상일 때만 고른다(`campaign::siege_departure`의 2만 명 줄과 같은 식).
2. 이민족 성으로 간 공격 군세도 모드가 보통 적 성처럼 지휘한다.
3. 장수 배치와 고용에서 이민족과 맞닿은 도시를 전선으로 본다.
4. 편집기의 병력 상한 훅은 자리를 옮기지 않고, 이민족 모드가 검사를 마친 뒤에 건다. 설계 전에 확인할 것: 이민족 모드가 검사를 통과한 뒤 `22FFC0`에 무엇을 쓰는지(함수를 통째로 바꾸면 편집기 상한이 그 자리에서 돌지 않는다).
5. 진단판에 이민족 성을 고른 기록과 뺀 까닭을 남긴다.

이민족 모드가 없으면 지금과 같다.

### 구현 (s68, 2026-12-16 승인 「이민족모드 켜져있을때 새동작으로 하자. 충돌도 고치고」, 방식 「이민족 모드 dll 감지하면 실행하는 호환코드로 작성해 우리 모드에는 넣지마」)

정적 분석(기드라 RefExport `SAN14_Ijok_7d140083b0f593e5`, 이민족 0.4):

- 이름이 모두 내보내기다. `ij_status`(0·7 = 아직, 1 = 됨, 2·3·4·6 = 거절), `ij_on`, `ij_ai_on`(0 = 안 함, 1 = 친밀 빼고, 2 = 독립 이민족 모두). 우리는 이 셋만 읽는다.
- `22FFC0`·`22FF50`·`431820`은 바이트를 **한 번 견주기만** 한다. 실제로 바꾸는 것은 가상표 칸(`0x13A9798`, `0x1A64188`)이고 원래 함수를 이어 부른다(`tr_put`). 그래서 검사 뒤에 우리가 함수 안의 CALL을 걸면 둘 다 돈다. 이민족 성의 최대 병력은 그쪽 값이 마지막에 남는다.
- 이민족 성의 현재 병력도 따로 낮춘다(`TribeTroops 100000`, 로그 「병력 300000 → 100000」). 우리 출진 조건 「보낼 병력 + 5,000 ≥ 성 병력」이 실제로 성립할 수 있는 까닭이다.
- 이민족 세력의 출진 병력은 바꾸지 않는다(`1EDC92`는 자기 확인용으로 바이트만 봄). `tribe_full_sortie`와 겹치지 않는다.

한 일:

1. `src/compat_ijok.h`(감지, 위 세 값. 이름이 없는 판이면 그 모드의 ini)와 `src/compat_ijok.inl`(전투 DLL). `no_tribe_target` 자동 해제도 이 감지를 쓴다. 예전에는 처음 쓸 때 ini만 보고 정해서, 그 모드가 스스로 거절해도 금지를 풀었다.
2. 우리 자리 네 곳은 물음 하나씩만 한다: `campaign_saturated_departures`(`nearer_castle`), `military_layer::owned`, `officer_rotation::front_cities`, `trade_hire::front_city`(`open`). 감지가 없으면 늘 「아니오」다. 병력이 모자란 이민족 성은 후보에서 빠지므로 보통 적 성으로 가는 출진을 막지 않는다.
3. 편집기의 상한 훅 네 자리는 그대로 두고, 상한 편집을 처음 쓸 때 건다(`limits::write`). 상한 편집이 없는 게임에서는 걸지 않는다. 시간이나 설치 순서로 판정하지 않는다.
4. 시간 측정(`face_timing`, 진단판)은 그 모드가 있는 PC에서 `431824`를 건드리지 않는다.
5. 기록: `compat_ijok_tribe_release`/`compat_ijok_tribe_ban`(army = 방식, value = `ij_status`, hex = `ij_ai_on`), `compat_ijok_castle`(army = 출발 도시 | 이민족 성 << 8 | 까닭 << 16, value = 성 병력, hex = 보낼 병력. 까닭 0 고름, 4 종속, 5 친밀, 6 휴전, 7 멂, 8 병력 모자람), `scenario_editor_limits_installed`.

모의 검사만 했다(`tests/sortie_fixture.inl`). 실게임 결과는 다음 절이다.

### 실게임에서 찾은 충돌 (2026-12-16, s68, refactor1214-52)

사용자 시험: 이민족 모드를 켠 데모플레이 두 판(196년 6월 하순 세이브, 196년 6월 새 시나리오). 손책 성의 병력을 늘렸는데 산월을 치지 않았다.

확인된 것:

- 이민족 모드는 시작할 때 원작의 조건 평가 콜백 칸 `1B98D10`(원래 값 `C36A0`)에 자기 함수 `ij_ail_cond_hook`(RVA `653B0`)을 넣는다. 조건 `0x4C`·`0x4D`만 자기가 보고 나머지는 원래 값을 이어 부른다. 인자는 우리 `bt_condition`과 같은 여섯 개다.
- 우리 전투 DLL은 첫 부대 판단 때 같은 칸을 건다(`ensure_bt_condition`). `patch_pointer`는 원작 값일 때만 쓰므로 거절했고, 다시 시도하지 않는다. 기록: `ai_max_aggression_unexpected_pointer`(16:56:32, 값의 끝자리 `53B0`이 상대 함수와 맞음).
- 세력별 매일 검사 `retake_adjacent_tick`은 이 훅 위에서만 돈다. 그래서 이민족 모드가 있으면 포화 출진, 이민족 공격, 무장 순환, 수복, 관문·조타 요격, 교역, 공성 분견대가 모두 멈춘다. 같은 세이브를 이민족 모드 없이 불러온 16:52 실행에서는 돌았다(`officer_rotation_force` 등).
- s68 전부터 있던 충돌이다. 공개판 v18.3.5(`0b488ca7`)의 `ensure_bt_condition`도 같은 코드다. 다른 훅은 빠진 것이 없다(두 실행의 설치 기록을 대조함).
- 상대는 이 칸을 한 번만 쓴다(`ij_try_install` → `ij_ail_install` → `tr_put`, 끝에 `ij_status = 1`). 남의 DLL 함수가 들어 있으면 그 뒤에 이어 붙인다. 그래서 우리가 그 위에 이어 붙여도 서로를 부르는 고리가 생기지 않는다.
- 편집기 기록 `scenario_editor_verify_bad` 40줄은 오류가 아니다. 전법 진형 칸(`+0x6C`)을 이민족 모드가 `0x7E` → `0x407E`로 바꾼 것이다.

확인하지 못한 것: 훅을 고친 뒤 손책이 실제로 산월로 떠나는지, 원작 AI가 산월을 후보로 넣은 뒤 전력 비교에서 뺐는지(우리 기록에 없음).

고침안(1번은 2026-12-16 승인 「충돌ㄷ 먼저 고치고 공개 배포해」, s69 구현. 실게임 확인됨: 196년 6월 하순 세이브에서 이민족 모드를 켜고 6개월, `ai_max_aggression_installed army=1`, 손책의 성 25·26·27이 산월(성 50)로 8번 출진, 같은 해 12월에 점령, 예외 0):

1. 칸의 값이 `SAN14_Ijok.dll` 안의 함수이면 그것을 다음 함수로 삼아 이어 건다. `bt_condition`은 원작 대신 그 다음 함수를 부른다. 모르는 주인이면 지금처럼 걸지 않고 기록만 남긴다. 검사는 상대 있음·없음·모르는 주인·빈 칸 네 경우(`tests/sortie_fixture.inl`: 같은 인자가 상대 함수에 한 번 가고, 매일 검사가 도는지까지 본다). 코드는 `compat_ijok::owns`(`compat_ijok.h`)와 `chain_slot`(`compat_ijok.inl`). 상대가 우리보다 늦게 오면 상대가 스스로 우리 함수 뒤에 잇는다(`tr_put`). 기록: `ai_max_aggression_installed` army 1 = 이민족 모드 앞에 이어 걸림, 0 = 원작 칸에 바로 걸림.
   - 이민족 모드가 쓰는 칸 24개(`tr_put`)를 우리 소스의 주소와 모두 대조했다. 함께 쓰는 칸은 `134C288`·`1353E70`·`139C9F8`·`1447540`·`14ABD78`·`1B98D10`이고, 앞의 다섯은 s68 실행 기록에서 상대가 우리 뒤에 이어 붙었다. 늦게 거는 칸은 `1B98D10`뿐이다.
2. (보류: 1번을 고친 판의 게임 결과를 본 뒤 정한다) 병력 조건을 성 하나가 아니라 가까운 성들의 합으로 본다. 산월 본성은 이민족 모드에서 10만이라 성 하나에 99,000명이 있어야 하는데, 원작 병력 상한은 성 규모 1~4가 5만·7만·10만·15만이다. 보통 크기의 성으로는 이룰 수 없다. 이민족 모드가 있을 때의 이민족 목표에만 쓴다.

거리(시나리오 27, 성 칸 사이): 산월까지 건업 39, 오 35, 회계 21. 가장 가까운 적 성 여강까지는 24, 44, 53. 거리만 보면 오와 회계는 산월이, 건업은 여강이 더 가깝다. 여강이 그때 손책의 적인지는 확인하지 않았다.

## refactor1214-60 통합패치 다시 조사 (2026-12-17, 읽기만, 역제안, 구현 안 함)

사용자: 「통합패치랑 정적분석 한건데 한번 살펴봐 너도 통합패치 기드라로 풀어서 갖고 있는거 있나? 우리 리팩토링도 했으니까 통패도 능력치 200이나 9개성같은 겹치는 기능 말고 다른 기능들 모듈화해서 호환성코드로 적용할 수 있는거 찾아보자」. 2026-12-12의 포기 결정(compat1212-22·24)을 사용자가 다시 여는 요청이다. 읽은 교훈: MOD_DEV_LESSONS G26, G43, 호환 절, BN, BO.

### 가진 자료

- 기드라 추출본 약 50개 `C:\SAN14Dev\ghidra\SAN14_refs\out\`(통합편의 `SAN14_IntegratedConvenience_ae365eab73195e23`, Population, SortiePresets 등). 통합편의 추출본은 옛 판이다. 함께 돌린 판(R43.57)의 DLL은 `47a62d84a81a66b7`이고, 아래 자리는 바이트로 다시 맞춰 봤다.
- 공개 소스 R43.57 `research/compat_gallery_20261210/ip_r43_57/`, 원본 ZIP `reference_mod/gallery_mods_20261210/san14ce-integrated-patch/`.
- 함께 돌린 기록 2026-12-12 `C:\SAN14Dev\removed_mods_20261212\game_root\SAN14_기록\`와 게임 폴더 `ai행동교정모드호환성.log`.
- 겹침 표 다시 계산(`tools/compat/gallery_sites.py`): 우리 자리 771, 상대 행 3,103, 겹침 63(통패 소스 42, 통합편의 18, 계절 맵 3). 통패 기능을 우리가 새로 막는 자리는 없다.

### 사용자가 준 정적 분석 문서와 다른 점

| 문서의 위험 | 확인한 것 | 근거 |
|---|---|---|
| 301526D7 화면 레코드 | compat1212-13에서 이미 해결(우리 설치기가 넣지 않음) | [소스] |
| 44E7D0(계절 날씨)을 먼저 걺 | 걸리지 않는다. 그 기능은 2026-12-04에 은퇴한 `SAN14_ModPack.dll` 파일이 있어야 돈다 | [소스] |
| 89ABF7(진행 배속) | 통패 6번이 꺼져 있을 때만 우리가 건다. 통합편의 안에서 그 자리를 보는 함수는 진행 배속용이다 | [소스] + [옛 추출본, 추정] |
| v18.4에 인구 양보가 없음 | 있다(`peer_rules` population, `split_layout_yield`) | [소스] |

### 새로 찾은 것 1: 고르지 않은 번호에도 우리 기능이 쉰다

- `manifest101.xml`에서 통합편의(`IntegratedConvenience_GreenlandCompat.ini`)와 `ExtBridge.ini`는 `when="base"`다. 18·20·24·31 말고 아무 번호나 하나 고르면 깔린다.
- `auto_reward`·`auto_search` 규칙은 통합편의 ini 하나만 본다. 그래서 2번(자동 포상·자동인사)을 안 골라도 우리 포상 위임·탐색 위임이 꺼진다.
- `population` 규칙은 `ExtBridge.ini`의 `[Ext] Population`과 `[Population] Bonus`를 본다. 두 값 모두 배포 기본값이 1이다. 그래서 28번을 안 골라도 우리 인구 증가 배율이 꺼진다. 28번을 고르면 깔리는 파일은 `SAN14Mods\Ext\SAN14_Population.dll`(`when="28"`)이다.
- 2번을 골랐는지는 `San14ModSettings.ini [Convenience] AutoPersonnelModule`(Spec.cs IniKeys 2번, 안 고르면 0)과 `AutoPersonnelRepair.ini`(`when="2"`)로 알 수 있다.

### 새로 찾은 것 2: 위임 버튼은 양보 조건만 고쳐서는 돌아오지 않는다

- 기록: 2026-12-12 12:09:01 `거부 auto_buttons 0x0044F281 힙 주소`(2026-12-11 compat1210h-03과 같은 거부). `auto_buttons` 6곳은 한 묶음이라 함께 되돌아간다.
- 쓰는 쪽: 통합편의다. 탐색 함수 안의 71776F·717AEB를 함께 쓰므로 자동인사 부분으로 보인다(추정). 표 `.data 106830`에 CALL 8곳(894E26, 44FA32, 30651E, **44F281**, 71776F, 717AEB, 1DBC25, 894E3A)과 원래 5바이트가 있다. `53A90`이 `FF 25 00000000 + 주소` 14바이트 중계를 만들고 `3E490`이 쓴다.
- 통합편의 시작 함수 `4B4C0`은 이 준비를 설정 키를 보지 않고 부른다(새 판도 같은 자리에서 부름). 따라서 2번을 안 골라도 44F281은 바뀐다(추정. 키가 꺼진 판의 기록은 없음).
- 우리 탐색 위임은 그 탐색 함수를 부르므로 71776F·717AEB의 상대 코드도 지나간다. 2번을 안 고른 판에서 상대 코드가 그냥 지나가는지는 첫 판 기록으로 본다.
- 고치는 법: `auto_buttons`를 통합편의 시작 확인 뒤에 걸고, 44F281 행에 `LAYOUT_CHAIN_RELAY`를 준다. 중계 모양은 이미 받는 모양이다(`relay_into_foreign`).

### 새로 찾은 것 3: 이어 걸기 규칙의 판정이 틀린 줄

- `tactic_priority` 규칙은 `site_id`가 0이라 그 기능의 5곳 모두를 기다린다. 16번 SortiePresets가 쓰는 곳은 145B8B8·145B8C0·145B8D0·145B8D8과 7C79FF뿐이다. 나머지 3곳은 바뀌지 않으므로 판정은 늘 실패하고 15초 뒤에 풀린다.
- 그래서 기록의 `기다림끝 tactic_priority … 상대 모듈이 이 자리를 안 걸어`(10회)는 「상대가 안 걸었다」는 뜻이 아니다. 같은 판의 `거부 tactic_priority`는 0회다. 두 기능이 화면에서 함께 돈 확인 기록은 없다.
- 되살릴 때는 145B8C0·145B8D8에 `site_id`를 준 두 줄로 바꾼다.
- 군사 제안(`ambush`)은 `tactic_priority::screen_hooks_ready()`만 본다. 이 값은 훅 등록이 되면 바로 참이라, 이어 걸기를 기다리는 동안에도 군사 제안은 설치된다(12-12의 대기 10회에 `기능 91` 줄 없음). 지금의 양보(`force_peer`)에서도 등록은 성공하므로 `ambush_screen_missing`은 찍히지 않고 출진 화면 콜백만 오지 않는다.

### 기록의 이름 없는 거부

| 줄 | 기능 | 지금 |
|---|---|---|
| 기능 26 원본 바이트 다름(3회) | 군사 보고 | compat1212-14 접두 가드 뒤에는 안 나옴 |
| 기능 23 원본 바이트 다름(1회, 12-12 14:02) | 경로 계산 빠르게(`path_fast`) | 한 번뿐. 누가 바꿨는지 기록이 없음 |
| 기능 35 | 진행 속도 버튼 | 6번과 같은 기능 |
| 기능 6 | 논공 확장 | 13번 가챠에 양보(사용자 결정) |
| 기능 18 | 전사 연출 | 25번에 양보 |
| 기능 91·102 | 군사 제안 · 지역 명령 바로가기 | 통패와 관계가 있는지 확인 못 함 |

### 번호별 정리

근거: [기록] 함께 돌린 판의 기록, [정적] 소스·바이트, [추정] 확인 못 함.

| 통패 번호 | 우리 쪽 | 지금 생기는 일 | 판단 |
|---|---|---|---|
| 아무 번호나 | 입력 중 꾹 누른 키 막기(3F6704), 화면 자료 다시 읽기 줄이기(87049C) | 상대가 안 쓰는 자리인데 우리가 쉼 [기록: 양보] | **되살림**. 통합편의 확인 뒤에 걸기. 함께 돈 기록 없음(모의 검사만) |
| 1 모드 설정 창 | 숙련 설정 화면 | 함께 돎(2026-12-13) | 그대로 |
| 2 자동 포상·인사 | 포상 위임·탐색 위임 | 안 골라도 우리가 쉼 | **안 골랐을 때만 되살림**. 골랐으면 지금처럼 양보 |
| 3 · 5 · 7 · 8 · 10 · 11 | 같은 자리를 쓰는 기능 없음(겹침 표 기준) | 문제 없음. 11번 3D는 교환 피해와 함께 돎 | 그대로 |
| 12 | - | 통패 R41에서 삭제된 번호 | - |
| 4 연출 생략 | 군사 보고 | 군사 보고 전체가 꺼짐 | 선택(사용자가 12-12에 포기한 부분) |
| 6 진행 배속 | 진행 속도 버튼 | 같은 기능, 양보 | 그대로 |
| 9 · 14 · 17 | 개성 9칸·콜라보·툴팁·능력치 200 | 같은 기능, 양보 | 사용자가 뺌 |
| 13 논공 가챠 | 논공 확장 | 선택 줄 | 그대로 |
| 15 · 18 · 20 · 23 · 24 · 27 · 29 · 31 · 32 | 겹침 없음(29는 검사 뒤 걸기, 31은 해결됨) | 문제 없음 | 그대로 |
| 16 출진 프리셋 | 출진 화면 전법 우선순위·출진 기억, 같은 화면을 쓰는 군사 제안(매복기동·파괴공작) | 앞의 둘이 꺼짐. 군사 제안은 설치는 되지만 출진 화면 처리를 못 받아 준비한 작전을 쓸 수 없음 [정적] | **되살림** |
| 19 120프레임 | 릴레이 일기토 | 함께 돎 | 그대로 |
| 21 포로 관직 유지·귀환 | 논공 화면의 인물 읽기(13A9BF0) | 우리 쪽이 꺼짐 [기록: 12-12 이어붙임 4회] | **되살림** |
| 22 내정 | 컴퓨터 시설 개발 순서 / 군사 보고 13D9458 | 같은 기능 양보 / 군사 보고 쪽은 이어 걸기 기록 6회 | 앞은 그대로, 뒤는 4번과 함께 |
| 25 전사 알림 | 전사 연출 | 같은 기능, 양보 | 그대로 |
| 26 기능확장 | 2차 탐색 제한 | 같은 기능, 양보 | 그대로 |
| 28 인구 보너스 | 인구 증가 배율 | 안 골라도 우리가 쉼 | **안 골랐을 때만 되살림** |
| 30 메뉴 빠르게·전법서 다중 | 같은 기능 | 양보 | 그대로 |
| 33 사거리 | 안행 사거리 | 표준(2칸)이면 양보 안 함 | 그대로 |
| 34 담당관 경고 | 지역 담당관 초상화 | 얼굴 표시를 켠 때만 양보 | 그대로 |

### 역제안

1. 1묶음: 안 고른 번호(2·28)에 양보하지 않기 + 위임 버튼을 통합편의 뒤에 이어 걸기 + 입력·화면 자료 두 자리를 통합편의 확인 뒤에 걸기.
2. 2묶음: 16번·21번과 이어 걸기.
3. 선택: 4번과 군사 보고. 겹치는 장면 6곳(29A31B·29A323·29A715·29A71D·6C6B10·6C6DD0)만 양보하고 나머지를 살린다. 이어 걸기 코드(`scene_chain`)와 22번 규칙은 남아 있다. 사용자가 2026-12-12에 「군사보고 꺼도 렉걸리네 … 겹치는 코드 싹다 우리가 포기하게」라고 했으므로 먼저 하지 않는다.
4. 구조: 새 설정 키 없음. 조건은 게임이 켜진 뒤 읽는 상대 ini·모듈로만 정한다. 통패 번호마다 규칙 한 묶음(양보 조건, 이어 걸 자리, 켜는 조건)을 Layout 규칙 표에 두고, 우리 기능 코드에는 넣지 않는다. 통패 파일과 DLL은 고치지 않는다.
5. 통패 기능을 우리 패키지로 옮기는 일은 하지 않는다. 공개 저장소에 라이선스 표시가 없고 1~7번은 소스가 없다.

### 첫 확인 판에서 볼 것

- `layout_input`·`layout_keep_wrap`의 `통합편의 시작 확인 뒤에 걸음` 줄. 지금까지의 기록에는 한 번도 없다(포기 결정 전 판에도 없음).
- `auto_buttons`의 이어 붙음, 145B8C0·145B8D8과 13A9BF0의 이어 붙음, 통패 `적용확인.log`의 문제 0건.
- `diagnostics.cost_profile`은 켜 둔 채로 돌려도 된다(refactor1214-61). 측정용 훅(`face_timing`)은 이제 통합편의의 시작 비교가 끝난 뒤에 건다.

### 확인 못 한 것

- 제보 ①(인구 보너스가 안 들음)은 28번을 고른 조합이라 1묶음으로 고쳐지지 않는다. `적용확인.log`의 달 기록이 있어야 원인을 안다.
- 제보 ②(위임 창 아래쪽 깨짐)는 20번 글꼴을 넣고 뺀 화면을 비교해야 안다.
- 렉: 통패를 함께 켠 판의 멈춤 원인은 다 확인되지 않았다. 되살리는 자리 가운데 매 프레임 도는 것은 위임 버튼의 화면 처리(44EDD1) 하나다. 첫 판 기록으로 잰다.
- 통패 R43.58은 17번 경험치 보정, R43.59는 설치기 변경이다. 위 자리의 바이트는 R43.57에서 봤다.

## refactor1214-61 구현: 1묶음 + 2묶음 + 군사 보고 (2026-12-17, 모의 검사 통과, 실게임 미확인)

사용자: 「시킨대로 돌렸고 군사보고까지 해봐」. 위 역제안의 1·2·3번을 한 빌드에 넣었다. 새 설정 키는 없다. 통합패치 파일과 DLL은 고치지 않는다.

### 바뀐 것

| 무엇 | 어떻게 | 자리 |
|---|---|---|
| 포상 위임·탐색 위임 | 2번 스위치(`San14ModSettings.ini [Convenience] AutoPersonnelModule`, 없으면 켜짐)가 켜져 있을 때만 양보 | `peer_rules` |
| 인구 증가 배율 | `SAN14Mods\Ext\SAN14_Population.dll`(28번을 골랐을 때만 있음)이 있을 때만 양보 | `peer_rules` |
| 위임 버튼 6곳 | 통합편의의 시작 확인이 끝난 뒤 한 번에 건다. 44F281은 상대 중계 위에 이어 건다 | `chain_rules`, `layout_registry.h` `LAYOUT_CHAIN_RELAY` |
| 입력 중 꾹 누른 키 막기, 화면 자료 다시 읽기 줄이기 | 통합편의의 시작 확인 뒤에 건다 | `ip_chain_kept` |
| 전법 우선순위·출진 기억·군사 제안 | 16번이 쓴 두 칸(145B8D8·145B8C0)에만 기다렸다가 이어 건다. 나머지 3곳은 바로 건다 | `chain_rules` 두 줄 |
| 논공 화면 인물 읽기 | 21번 위에 이어 건다(13A9BF0) | `ip_chain_kept` |
| 군사 보고 | 4번이 있어도 끄지 않는다. 장면 6곳은 4번 위에, 13D9458은 22번 위에 이어 건다 | `split_layout_yield`, `scene_chain` |

명승 연출 생략(`scenery`)만 지금처럼 4번에 양보한다(같은 기능). 13번 논공 가챠 선택 줄은 그대로다.

### 원인을 새로 확정한 것

1. **2번 스위치는 실제로 기능을 끈다.** 통합편의는 시작할 때 표 `0xE4EE0`(이름·섹션·키·기본값, 16줄)을 읽어 `+0x105000`부터 한 바이트씩 둔다. `AutoPersonnelModule`은 10번(`+0x10500A`)이고, 2번의 실행 함수 `63D60`이 이 값을 본다. 값이 정확히 `0`이면 꺼짐, 글자가 없으면 표의 기본값 1이다.
2. **2026-12-12에 군사 보고가 4번의 6곳에 이어 걸지 못한 까닭.** ModCore는 게임 점프를 모듈로 바로 보내지 않고 14바이트 중계(`FF 25 00000000 + 주소`)로 보낸다. `sceneskip_code`는 점프 목적지가 SceneSkip 안인지만 봐서 여섯 곳 모두 「다른 모드가 걸어 두어 양보」가 됐다. 이제 중계를 한 번 따라가 그 먼 주소로 판정한다. 모의 검사가 통과했던 것은 견본이 중계 없이 바로 뛰는 모양이었기 때문이다.
3. **`통합편의 시작 확인 뒤에 걸음`이 한 번도 안 찍힌 까닭.** 기다리는 훅을 풀어 주는 일꾼 스레드는 기다리는 것이 없으면 끝난다. 그런데 「일꾼이 있다」는 표시는 남았다. `layout_input`은 입력칸을 처음 열 때(시작 35~50초 뒤) 등록되므로, 새 일꾼이 뜨지 않아 끝까지 기다리기만 했다. 모드 탭에서 껐다 켠 훅도 같은 길이다. 이제 일꾼이 끝날 때 같은 잠금 안에서 표시를 지운다.
   - `layout_keep_wrap`은 다르다. 30번 「메뉴 빠르게」를 고르면 우리 쪽이 등록 자체를 하지 않으므로 줄이 없는 것이 정상이다.

### 4번의 재해 창 두 쌍은 기록만 한다

4번의 세 함수(소리 `SsDisSound`, 창 `SsDisPush`, 기다림 `SsDisWait`)는 횟수를 서로 넘긴다. 우리가 창 함수를 부르지 않으면 횟수가 남고, 사용자가 4번의 재해 생략을 끈 뒤 창이 그 횟수만큼 사라진다. 그래서 이 두 쌍에서는 군사 보고에 적은 뒤에도 상대 함수를 부른다(`scene_next_theirs`). 4번의 재해 생략이 켜져 있으면 4번이 창을 생략하고, 꺼져 있으면 창이 뜬다.

### 검사 도구

`tools/compat/gallery_sites.py`에 2번 자동 인사의 확인 표 6개와 자체 후크 8곳(`0x106830`)을 더했다. 이 표가 빠져 있어서 44F281 겹침이 도구에 나오지 않았다. 새로 나온 겹침은 세 곳이다: 44F281(위에서 처리), 330B50(함께하기 `hotseat=1`일 때만 걸림, 기본 꺼짐), 2AEC00(우리 `ic_distance::install`을 compat1212-24부터 부르지 않아 걸리지 않음).

시간 측정(`face_timing`)의 60곳도 대 봤다. 통합편의의 시작 비교 구간과 자체 후크 네 곳(44E3F7·2DBA6D·2DBA75·2DBA85)하고만 겹친다. 자체 후크 네 곳은 원본 확인에서 저절로 빠진다.

### 상대가 설치한 뒤에 자기 자리를 다시 보는가

보지 않는다(R43.57 소스와 통합편의 추출본을 읽음, 실게임 미확인).

- `SceneSkip`에는 되풀이하는 코드가 없다. 자리는 설치할 때 한 번만 본다.
- 2번의 확인 함수 `6E700`은 준비 `53A90`과 설치 `3E490`에서만 불린다. 둘 다 시작할 때다. 2번이 쓰는 8곳을 나중에 비교하는 코드는 없다.
- 진단 모듈 `SAN14_Diag.dll`은 30초와 90초에 기록 파일만 읽는다. 실패 기록이 이미 있을 때만 누가 바꿨는지 찾으려고 게임 자리를 본다.
- `ICGuard`가 2초마다 도는 일은 통합편의 안의 값과 상대 DLL을 보는 것이다.

### 첫 확인 판에서 볼 것

- `layout_chain_ic`의 첫 칸이 1(통합편의 완료 신호를 받음)인지. 2나 4이면 우리가 먼저 걸었을 수 있다.
- 우리 기록(`ai행동교정모드호환성.log`): `auto_buttons`·`layout_input`의 `통합편의 시작 확인 뒤에 걸음`, 145B8D8·145B8C0·13A9BF0·13D9458의 `상대 훅 위에 이어 붙임`, 장면 6곳의 `장면 건너뛰기 훅 위에 이어 붙임`. `layout_input`은 게임에서 입력칸(검색칸이나 위임 창)을 한 번 열어야 나온다.
- 통합패치 `SAN14_기록\적용확인.log`의 문제 0건.
- 2번을 안 고른 조합에서 포상이 두 번 나가지 않는지, 28번을 안 고른 조합에서 인구가 우리 배율대로만 느는지.
- 4번의 「턴 끝 결과 창」은 그대로 뜬다. 같은 소식이 두 번 보이면 통합패치 설정 창에서 그 창을 끈다.

## refactor1214-62 첫 확인 판 두 개와 2번 자동인사 렉 (2026-12-17, 기록으로 확인, 2번 호환은 안 하기로 함)

사용자: 「판1은 정상인거같은데 판2에서는 뭐지? 진행 버튼누르면 렉이 뜨고 아래 로그가 뜨네 / 자동인사 켰는지 껐는지 모르겠어」. 판 1 = 1·4·16·21·22번(02:02~02:09), 판 2 = 여기에 2·28번(02:09~02:11). 통합패치 R43.57.

### 이어 걸기 결과

두 판 모두 장면 6곳, 13D9458, 145B8D8, 145B8C0, 13A9BF0이 `이어 붙임`이고 `layout_chain_ic`의 첫 칸은 1이다. 판 1에서 `auto_buttons`·`layout_keep_wrap`·`layout_input`이 `통합편의 시작 확인 뒤에 걸음`으로 나왔다(`layout_input`은 이 줄이 처음 나온 판이다). 판 2에서는 `auto_buttons`가 2번에 양보해 줄이 없다. 판 1의 첫 켜짐에 우리 Layout의 접근 위반 한 건이 통합패치 CrashLog에 적혔다. 상대가 같은 코드 쪽의 보호를 되돌린 순간이고, compat1212-22의 다시 쓰기가 한 번에 성공했다(`layout_write_retry` 1건, 거부 없음).

### 진단 창 「1번 모드 설정 창: 시작 기록이 없음」은 잘못된 알림

`적용확인.log`의 그 줄은 `R39 22 SAN14_ICGuard.dll … -R39 1 SAN14_ModSettings.dll 2026-12-17 02:09:30 OK 13/13 …`이다. 상대의 `r39_record.h`는 글과 줄바꿈을 따로 두 번 쓴다. 두 스레드가 같은 순간에 쓰면 줄이 붙고, `SAN14_Diag.dll`은 줄 첫머리만 보므로 「없음」으로 읽는다. 2번을 고르면 `SAN14_AutoPersonnelRepair.dll`이 통합편의를 먼저 끝내 두 모듈이 같은 순간에 시작하므로 다시 나올 수 있다. 우리 모드와 관계없고 기능에도 영향이 없다.

### 진행 버튼 렉

- 판 2에서 멈춤 네 번: 2361·2364·2215·2141ms. 모두 10일 턴의 진행 버튼 직후다. 판 1의 최대 멈춤은 535ms이고 같은 자리에서는 600ms를 넘지 않았다.
- 상대 기록 `SAN14CE_11Patch.log`: `자동인사 성능 v9: 전체 2115.3 ms / 탐색 준비 2110.8 ms / 도시표 2073.0 ms / 후보 31.3 ms / 거리 요청 204, 재사용 44, 원본 계산 160`. 네 번 모두 같은 모양(도시표 1955~2081ms)이다.
- 멈춘 동안의 화면 스레드 표본 20개가 모두 통합편의 `+66C25`(`669E0`) → `+66871`(`666D0`) → 원작 `2AEC00` → `2B0CB0` 경로 탐색 안이다. 실행 중인 자리는 원작 19개, 통합편의 1개, 우리 DLL 0개다.
- 부르는 길: 44F281 → 통합편의 `6D0B0` → `63D60`(끝까지 기다림) → 원작 453310. 그래서 턴이 시작되기 전에 화면이 선다.
- 원작 `2AEC00`은 거리 표 `142147F38`이 있으면 바로 읽고, 없으면 경로를 새로 찾는다. 원작은 탐색 화면을 열 때만 표를 만든다(72F2D0·730C50 → `2CF820`). 우리 탐색 위임은 2026-11-09부터 이 표를 만들고 같은 계산(`7161D0`)을 부른다. 판 1에서 그 계산은 통합편의의 호출 바꿈이 걸린 채로 32~34ms였다(같은 세이브의 날짜 75300~75360, 6회).

### 결정: 2번은 호환하지 않는다

사용자: 「그럼 통합패치 2번만 빼면 괜찮은거야? 그건 원작의 느린방식으로 돌아가기 싫기떄문에 호환하기싫네」. 2번 자동인사의 렉은 고치지 않는다. 2번은 우리 포상 위임·탐색 위임과 같은 일을 하므로, 우리 것을 쓰려면 2번을 뺀다. 2번을 고른 사람에게는 지금처럼 우리 두 기능이 양보한다.

2번을 빼면 상대 설치기(`Engine.cs` `SettingsIni`)가 `AutoPersonnelModule`·`AutoPersonnel`·`AutoScenery`·`AutoCredit`을 0으로 적는다. 우리 양보 조건이 같은 값을 보므로 다음 실행부터 우리 기능이 켜진다. 판 1이 이 상태였다. 2번만 빼고 28번을 남긴 조합은 돌려 본 기록이 없다.

### 보냈던 안 (구현 안 함, 다시 꺼내지 않음)

- `src/native_progress.inl`의 `ic_distance`(compat1212-18, 지금은 `kIcDistanceGivenUp`으로 꺼 둠)를 되살린다. `2AEC00`을 통합편의가 부른 때에만 원작 거리 표의 값으로 답한다. 다른 호출(컴퓨터 세력의 AI 포함)은 원작 그대로다. 위 표본에서 `2AEC00`을 부른 자리가 통합편의 안(`+66871`)이므로 조건이 맞는다. compat1212-19 판에서 답이 0건이었던 것은 그 판에 이 호출이 없었기 때문이다(추정).
- 44F281에서 표를 만들었다가 지우는 방법은 쓰지 않는다. 통합편의의 처리 함수가 원작 453310까지 이어서 부르므로, 표를 지우기 전에 턴이 시작되어 컴퓨터 세력의 스레드가 같은 표를 읽을 수 있다.
- 진단판에서 모든 호출을 재던 부분은 컴퓨터 세력의 호출까지 재므로 통합편의 호출만 재게 줄인다.
- 예상: 도시표 약 2.0초가 없어지고 나머지 약 0.04초가 남는다(추정).

## refactor1214-64: 상대 모드가 우리 DLL을 알아보는 방법 (2026-12-17, 정적 분석)

우리 DLL을 `AI_TacticsMod\dll\`로 옮길 수 있는지 보려고 조사했다. 결론: 옮기지 않는다(교훈 G46).

| 상대 DLL | 보는 것 | 옮기면 |
|---|---|---|
| sam14 안개 `SAN14_FogTrial.dll` 1.8·1.9 (0x59A80) | 칸 값이 든 모듈의 폴더가 EXE 폴더인지 + 이름 셋(`SAN14_Convenience`·`SAN14_CombatAI`·`SAN14_CCZ`) | 이어 걸지 않고 그 칸을 포기함. 2026-12-16 기록의 8칸: 139CA08·139D378·139CA20·139C9F8·139D390·139D368·13E9188·13E9A30 |
| sam14 육아 `SAN14_Yuga.dll` 1.2 (2CBCB·44BB6·57CF3) | `GetModuleHandleW(이름)`으로 찾은 뒤 그 모듈의 주소와 견줌(0x114060은 앞부분만 읽음, 폴더를 보는 곳은 찾지 못함) | 그대로일 것으로 추정 |
| 통합패치 `SAN14_Traits9Check.dll` (0x5C90) | 맨 위 `SAN14_CombatAI.dll` 파일, 없으면 `input_state.json` 앞 2,047바이트의 `"installed"` | 안내 문구가 틀려짐 |
| 통합패치 `SAN14_Diag.dll`, 부장모드 `SAN14_Deputy.dll` | `GetModuleHandleW`만 | 그대로 |

같은 안개 기록에 `LOG: DISABLED vtable conflict, slot_RVA=0x1430230`이 있다. 이 칸은 군사 보고(`advisor_briefing` 10번 칸)와 겹친다. 이번 조사 전부터 있던 일이고 고치지 않았다.
