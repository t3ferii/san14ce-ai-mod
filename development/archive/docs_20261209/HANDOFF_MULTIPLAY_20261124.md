# 인계: 2P 핫시트(멀티플레이 1단계) — 2026-11-24, local326 설치, 실게임 미확인

아래 「새 세션 프롬프트」를 그대로 붙여 넣으면 된다. 이 파일은 임시 인계 메모다(규칙·설계는 링크한 문서가 원본).

## 새 세션 프롬프트

```text
삼국지14 AI_TacticsMod의 2인 핫시트(멀티플레이 1단계) 작업을 이어받는다. 한국어로 대화한다.

작업 폴더는 워크트리 C:\Program Files (x86)\Steam\steamapps\common\Romance_of_the_Three_Kingdoms_14\AI_TacticsMod_wt_multiplay (브랜치 wt/multiplay)다. 본 폴더 AI_TacticsMod는 설치용으로 그 브랜치 커밋에 detach되어 있다. 설치본은 v1571-plus-local326(7개 모듈 + 설치기, 미서명, 실게임 미확인).

먼저 읽을 것(순서대로): AI_TacticsMod_wt_multiplay/docs/SESSION_RULES.md → AGENTS.md → docs/START.md → development/CURRENT.md → docs/MULTIPLAYER_DESIGN.md(0·2·3·4·5·5.1절) → docs/MOD_DEV_LESSONS.md T절 → development/USER_REQUESTS.md의 2026-11-24 「시작해」 줄 → development/HANDOFF_MULTIPLAY_20261124.md(이 파일).

지금 상태:
- 사용자는 local326을 게임에서 아직 확인하지 않았다. 사용자가 「돌렸어」「로그 봐」라고 하면 san14-log-review 스킬로 SAN14_AITactics.log를 요약하고 multiplay_* 이벤트(아래)를 본다.
- 켜는 법: 설치기 「멀티플레이」 탭 「2P 핫시트」(기본 0 → 켜야 함). 지정은 정보 → 세력 → 세력상세 창 11번째 「2P 지정」. 메인 「2P: 세력이름」은 표시용.
- 실게임에서 볼 것은 MULTIPLAYER_DESIGN.md 5.1절 ①~⑦. 가장 의심되는 곳 둘: (1) 세력상세 창의 「2P 지정」이 창의 포인터 목록 +0x1B0에서 세력을 읽는 부분(틀리면 multiplay_pick_no_force), (2) 메인 「2P」 버튼이 포상위임 노드를 복제해 set_position(872,-1022)로 옮기는 부분(포상위임이 밀리거나 겹치면 레이아웃 노드 추가로 바꿔야 함, research/auto_commands/build_main_buttons.py).
- 로그 이벤트: multiplay_installed, multiplay_guard_rejected, multiplay_dll_missing, multiplay_button_built(a=노드, b=이동 성공, c=guest), multiplay_dialog_built, multiplay_pick(a=세력, b=새 guest, c=host), multiplay_pick_rejected, multiplay_pick_no_force, multiplay_state_created(a=세력, b=active, c=목록 끝), multiplay_active, multiplay_frame(심박 600프레임마다), multiplay_load, multiplay_save_written.

규칙 요약(원본 SESSION_RULES·FEATURE_RULES): DLL 7개 + 설치기만(SAN14_Multiplay.dll은 상태만, 게임 함수 호출 없음). 게임 효과는 원작 함수 훅·게임 스레드 호출로만, 메모리 직접 쓰기 금지(세계 +0x3a 플레이어 세력은 쓰지 않는다). 주소는 GA(...)만. 새 키는 tools/add_setting.py(키 이름 = 플래그 이름). 설치는 게임을 끈 뒤 워크트리에서 tools/local_install.ps1 -Version v1571-plus-localN -Modules <해시가 다른 모듈 전부> [-Gui] -Note "...". 설치 전 tools/local_install.ps1 -CheckOnly [-Gui]. 구현 요청은 조사 → 제안 → 확인 뒤 설치까지(san14-orchestrator 스킬 §1). 다른 세션(wt_flagfix, 성능 측정)이 본 폴더에 설치할 수 있으니 설치 전 CURRENT.md와 git log를 다시 본다. 고정 기대값 네 곳(레지스트리 행 수 392, layout_p3 소유자 표 multiplay 3, 사이드카 10개, 활성화 순서 파일)을 기억한다.

설치본 주의(2026-11-24 저녁): 성능 세션이 wt/multiplay(local326)를 wt/flagfix에 병합(c33dd84)한 위에서 local327(7개 모듈 전부)을 설치했다. 게임 폴더의 현재 설치본은 local327이고 2P 핫시트 코드는 그대로 들어 있다. wt/multiplay에서 다음 설치를 하기 전에 반드시 wt/flagfix(7cd421c 이후 최신)를 먼저 병합한다. 그러지 않으면 local327의 턴 시작 거점 평가 길찾기 재사용(native_path_fast.inl·path_fast.h, GA_B6D08·GA_CF840)이 빠진다. 주소표(game_addresses_data.inl)가 충돌하면 우리 쪽을 받고 `python -X utf8 tools/gen_signatures.py addid B6D08 CF840 --apply`로 두 id를 다시 넣는다.

다음 할 일(사용자 결정 뒤):
1. 실게임 확인 결과에 따라 수정(위 의심 지점 둘 우선).
2. 알려진 한계 정리: player_force()를 직접 쓰는 모드 코드 약 40곳은 둘째 세력 차례가 아닐 때 원래 세력만 본다; 둘째 세력 멸망·전략턴 도중 로드·컴퓨터 세력 전멸 상황 미검증; 둘째 세력의 군사보고 없음.
3. 2단계(MULTIPLAYER_DESIGN 7절): 세계 해시 도구 → 난수 훅(3FDFF0 호출 50곳 분류, UI 7곳 분리, 순 시드 3FDC10) → 단일 PC 재생 일치 테스트.
```

## 이번 세션에서 한 일 (커밋 순, 브랜치 wt/multiplay)

| 커밋 | 내용 |
|---|---|
| f0814ba (main) | docs/MULTIPLAYER_DESIGN.md 설계안(조사 단계) |
| e60c7e7 | SAN14_Multiplay.dll(7번째) + 훅 330B90·235150·2350F0(진입 대체)·CStrategyState 슬롯 5, 2P 버튼, 사이드카, 설정 키 |
| ceb5933 | 보강: unity 슬롯 modules, getter 덮어쓰기를 게임 문맥 인자에만, 상태 생성 전 미리 전환·되돌림, 죽은 세력 건너뜀, 로드 후 라벨, 심박 |
| 4f72b27 | 본 폴더 local325(c8ea1e7) 합치기 |
| 6be5da0 | 모듈 매니페스트, feature_deps D6 기준선 +1 |
| 796be45 | save_host 픽스처 사이드카 10개 |
| 6cb842c | 루트 SplitManage.ps1 동기화 |
| ef5d21b | install_local 진단판 표식 면제(multiplay) |
| 0d6564e | 세력상세 창 「2P 지정」(슬롯 81 제목 11개 대체·슬롯 79 값 10), 설치기 멀티플레이 탭, 180 탭 두 줄 표시 |
| 38a7b61 · d5d6e2c · 32d9714 | 카탈로그 재생성, 설치기 라벨 이스케이프 수정 |
| 1ed816a | CURRENT.md(local326 설치) |
| a1429f9 ~ | USER_REQUESTS, CHANGES_ALL, MOD_DEV_LESSONS T절, 대도서관(functions.md 2.1·2.18, ui_native.md 세력상세) |

## 파일 지도

- 새 DLL: `src/multiplay_dll.cpp`, `src/multiplay_dll_api.h`, `src/multiplay_policy.h`(순수 상태기계), `tests/multiplay_fixture.inl`(tests/native_fixture.cpp에서 호출)
- 편의 DLL 쪽: `src/native_multiplay.inl`(다리·훅 6개·버튼·사이드카·세력상세 창), `src/native_auto_commands.inl`(auto_commands_links extra_* + label_control), `src/native_split_install.inl`(split_bind_links), `src/native_core.inl`(`hotseat` 플래그), `src/layout_registry.h`(multiplay 행 3개)
- 등록: `development/features.json`(모듈 multiplay), `development/module_registry.json`(row·unity·sidecars 100), `development/installer_map.json`(멀티플레이 탭), `development/hook_sites.json`(prepare_entry), `development/feature_deps_policy.json`(d6:multiplay 1), 주소표 +10 id
- 빌드·설치·배포: `tools/build_split.ps1`, `tools/install_local.py`, `distribution/SplitManage.ps1`+루트 사본, `installer/InstallerGui.cs`(OurModules·Tabs·TabLabel), `tests/verify_split_exports.py`, `tools/prepare_public_release.py`, `tools/feature_fingerprint.py`, `tools/build_share.py`
- 문서: `docs/MULTIPLAYER_DESIGN.md`, `docs/SESSION_RULES.md`(7개 DLL), `docs/FEATURE_SWITCHES.md`, `docs/MOD_CHANGES_VS_ORIGINAL.md` 2절, `docs/CHANGES_ALL.md`, `docs/MOD_DEV_LESSONS.md` T절, `San14Library/docs/orig/functions.md`·`ui_native.md`

## 배포 전 남은 것

- 공개 배포(PUBLISH.md) 때 `tools/build_share.py`·`prepare_public_release.py`에 SAN14_Multiplay.dll이 들어가는지 실제로 돈 적 없음. README·읽어주세요·설치기 설명의 크레딧은 이 기능은 차용 없음.
- `check_feature.ps1 -Feature dll-split -NoCache`와 `build_split.ps1 -Both -NoCache`는 공개 직전에.
