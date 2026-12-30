# GitHub 공개 배포 절차

사용자 지시(2026-11-01): 공개 배포 절차를 한곳에 둔다. 저장소 `t3ferii/san14ce-ai-mod`. 공개는 사용자 요청이 있을 때만 한다. 배포 지시가 공개 승인이므로 다시 묻지 않고, 사전 릴리스로 올리지 않는다. 2026-11-16 정리: 판별 보완 절을 아래 단계에 합쳤다(마지막 실제 배포 v19.3, 2026-12-26).

## 원칙
- 커밋 작성자·커미터는 `t3ferii <188655834+t3ferii@users.noreply.github.com>`만. 실명·gmail 금지. 새 복제본마다 저장소 로컬 `user.name`/`user.email`을 먼저 설정한다.
- 토큰을 직접 다루지 않는다. push는 Git Credential Manager(`credential.helper=manager`)가, 릴리스 생성은 임시 브랜치의 GitHub Actions(`github.token`)가 한다. `gh` CLI는 제보 이슈를 닫을 때 쓴다(2026-12-25: 설치·로그인돼 있음).
- 배포는 **미서명**이라고 적는다.
- 이번 판에 원작 함수를 새로 부르거나 새 모양으로 부르는 변경이 있으면 FEATURE_CHANGE_CHECKLIST 3-1을 확인한다.
- **공개 글에는 플레이어가 얻는 것만 쓴다**(사용자 2026-12-17 「실게임 미확인 이런건 왜넣는거야.. 배포판에 제발 쓸데없는 말좀 적지마」, 「그런 이상한말좀 하지말라고 기운빠지게」; 2026-12-10 지시를 넓힘). 배포 노트·릴리스 본문·README·변경 이력·ZIP 안 문서가 대상이다.
  - 쓰지 않는다: 실게임 확인·미확인, 검증이 남았다는 말, 모의 검사·빌드 통과, 진단판·진단 로그, 장기 안정성 걱정, 로컬 번호. 자신 없어 보이는 단서도 붙이지 않는다.
  - 쓴다: 무엇이 새로 되는지, 무엇이 고쳐졌는지, 어떻게 쓰는지, 꼭 알아야 할 주의점(켜는 법, 되돌리는 법). 「미서명」은 한 번만 적는다.
  - `build_share.py`가 README·배포 노트·변경 이력·읽어주세요에서 이런 문구를 찾으면 포장을 멈춘다. 확인 상태는 USER_REQUESTS와 대화 보고에만 적는다.
- 배포 ZIP(`SAN14_AI_<버전>_integrated.zip`)에는 설치 관리자 EXE(`AI모드_설치관리자.exe`)와 DLL 20개(v18.8부터: 고정 DLL 7개 `dinput8`, `SAN14_Layout`, `SAN14_Host`, `SAN14_CombatAI`, `SAN14_Convenience`, `SAN14_CCZ`, `SAN14_ScenarioEditor`와 기능 패키지 `SAN14F_*.dll` 13개. 패키지를 더하면 그만큼 는다. `build_share.py`는 아직 옛 이름도 허용하므로 manifest가 기준; 편집기 글꼴 `AI_TacticsMod/fonts/` Noto Sans KR·OFL.txt 포함)가 들어간다. `.cmd`·`.bat`는 넣지 않는다(2026-11-09). `_noexe.zip`은 만들지 않는다(2026-11-01). `build_share.py`가 이 구성을 검사한다.
- 릴리스마다 태그 `SAN14_AI_<버전>`과 자산 두 개를 둔다: ZIP(설치 관리자가 GitHub의 SHA-256 digest로 검사)과 `release_features.json`(변경 기능 색 표시). 새 판은 새 태그·새 릴리스로 낸다. 같은 판의 자산 교체만 태그 이동 + 자산 삭제·재업로드로 한다.
- 다른 모더용 선언 `development/t3ferii.ai-mod.san14mod.json`의 버전은 `docs/RELEASE_NOTES.md`의 첫 제목에서 온다. 배포 노트를 쓴 뒤 `python -B -X utf8 tools/gen_module_manifests.py --apply`를 돌리고 함께 공개한다(하지 않으면 `module-manifests` 검사가 멈춘다). 대도서관의 `tools/mod_compat.py`로 이 파일의 양식을 한 번 검사한다.
- 공개하지 않은 판(예: v15.5.1)은 `PUBLISHED`에 넣지 않고, 다음 공개판 노트에 "변경 포함"으로 적는다.
- 로컬 설치는 게임 종료 후 `install_local.py`로만 한다. 공개 패키지 준비는 실행 중인 게임을 건드리지 않는다. 공개 무로그판과 로컬 진단판의 검증 결과를 구분해 보고한다.

## 1. 빌드·패키지 (AI_TacticsMod에서, 게임 종료 상태)
- **먼저 [NEXT_RELEASE](NEXT_RELEASE.md)를 읽는다**(사용자 2026-12-29). 세션들이 넘긴 플레이어 설명, 안 돌린 시험, 같이 고칠 선언, 미완성이 있다. 안 돌린 시험을 전체 검사보다 먼저 돌린다. 공개를 확인한 뒤 비운다.
- **새 작업 폴더에서는 `build_release.ps1` 전에 아래를 한다**(v20.1에서 빠뜨려 세 번 멈춤).
  1. `tools/build_split.ps1 -RuntimeDiagnostics`: `original-bench`와 `hook-shapes`가 진단판 DLL을 읽는다. 없으면 전체 검사가 17분 뒤에 실패한다.
  2. `run_checks.py --routes original-bench`를 먼저 한 번 돌린다(약 4분). 로컬 설치 전 점검에는 이 경로가 없어서 틀린 시험이 공개 때 처음 드러난다.
  3. 화면 자료의 옛 화면이 바뀌었으면 `build/input_package` 연결을 실제 사본으로 바꾸고 `traits9_layout.*`를 새 묶음으로 덮는다(아래 v18.5 줄). 화면이 늘기만 했으면 하지 않아도 된다.
- `installer_report_check`의 「open and close in several frames」는 PC가 바쁠 때 실패한다. 기준을 바꾸지 말고 `build_installer.ps1 -NoCache`를 혼자 다시 돌린다. 전체 검사가 통과한 뒤에 멈췄으면 남은 단계만 아래 명령으로 이어 간다(v20.1).
**한 명령으로 한다**(사용자 2026-12-17 「시간 줄이기」). 문서·`PUBLISHED`를 먼저 고치고 실행한다. 전체 검사 → DLL과 설치기(동시에) → 포장 → ZIP 시험과 직전 판 업데이트·해제 시험(동시에)을 캐시 없이 돌리고 단계별 시간을 찍는다. 전체 검사는 2026-12-28부터 `dll-split`이 아니라 **77개 경로 모두**(`run_checks.py --routes all`, 편집기의 모든 단추 누르기 포함)다(사용자 「공개할때는 전체검사 돌려야지」). 진단판은 만들지 않는다. 기록은 `build/release_logs/`.
```
powershell -File tools/build_release.ps1 -Version <버전> -Previous <직전 공개 버전> [-Layout build/input_package]
```
아래는 그 안에서 도는 명령이다. 한 단계만 다시 돌릴 때 쓴다.
```
powershell -File tools/check_feature.ps1 -Feature dll-split -Build     # 필수 분할 검사 + 공개(무로그) 빌드
powershell -File tools/build_installer.ps1 -NoCache                     # 설치기 + 카탈로그·화면 검사(공개 배포는 캐시 없이)
python -B -X utf8 tools/prepare_public_release.py <버전> --layout build/input_package
python -B -X utf8 tools/build_share.py --payload build/public_<버전_밑줄>_package --report build/share_package_<버전>.json
python -B -X utf8 tests/verify_share.py build/share_package_<버전>.json   # ZIP을 임시 게임 폴더에 설치·고치기·해제(2026-12-17에 v18.1 규칙으로 맞춤)
```
- 작업 트리(`AI_TacticsMod_wt-rules`)에서는 `build/input_package`가 본 폴더로 가는 연결(junction)이라 `prepare_public_release.py`가 경로 검사에서 멈춘다. 작업 트리 안의 실제 폴더(예: `build/layout_v15_11`, 같은 bank 해시)를 `--layout`에 넘긴다.
- 작업 트리에서 배포본을 만들면 두 가지가 주 폴더에만 있다: 옛 배포 ZIP(`dist/`, `release_features.py`가 읽음)과 v15 화면 자료 이력(`build/public_v15*_package/traits9_layout.json`, `updates/v15.3/…`, `enrich_layout`이 읽음). 이력이 없으면 오류 없이 `legacy_bank_sha256`·`legacy_records`가 빈 채로 나간다. 새 ZIP의 `traits9_layout.json`을 직전 공개 ZIP의 것과 견준다(화면 자료가 안 바뀌었으면 같아야 한다, v18.4).
- 화면 자료(`traits9_layout`)가 바뀐 판을 작업 트리에서 만들 때(v18.5): `build/input_package` 연결을 실제 폴더 사본으로 바꾸고 그 안의 `traits9_layout.*`를 새 묶음으로 덮는다. 본 폴더 사본은 옛 화면 자료라서 `prepare_public_release.py`의 「옛 기록을 모두 포함」 검사가 멈춘다. 바꾸기 전에 새 묶음의 ktid가 옛 묶음을 모두 포함하는지 견준다. `dist`는 본 폴더 `dist`로 연결(junction)하고 v15 이력 json을 복사한다. 원본 색인으로 되돌린 `ScreenLayout.rdb`를 둔 임시 폴더에서 직전 공개판 → 새 판 → 해제도 확인한다.
- 화면 자료의 기록(ktid)이 늘었으면 `development/index_entries.json`에 그 번호를 더하고 `gen_module_manifests.py --apply`를 돌린다. 빠지면 `prepare_public_release.py`가 6분 뒤에야 멈춘다. 먼저 `prepare_public_release.check_index_entries(새 json, duel_motion.json)`으로 대조한다(v19: 여러 부대 이동 버튼 3개).
- 바뀐 경로 모두(v19부터. 2026-12-28부터는 `build_release.ps1`이 모든 경로와 `layout-restore`를 스스로 돌리므로 공개 때 따로 돌리지 않는다): 로컬 설치 전에 `check_feature.ps1 -Changed -Base <직전 공개 커밋>`을 한 번 돌린다(v19: 49개 경로, 편집기 경로 25분 + 나머지 16분. v19.1: 12개 경로 22분, 그 가운데 편집기 20분). 설치 직전 검사 dll-split은 그중 일부만 본다. `layout-restore`는 작업 트리의 `build/input_package`가 옛 화면 자료면 「our bank file is removed」로 떨어진다: `powershell -File tests/verify_layout_restore.ps1 -Payload build/public_<버전_밑줄>_package`로 다시 본다(v19·v19.1 모두 이 까닭으로 떨어졌고 이렇게 통과함). 다른 까닭의 실패는 넘기지 않는다.
- **자료를 확정한 뒤에 공개 빌드를 시작한다.** 전장이나 글이 바뀌면 ZIP이 달라지므로 처음부터 다시 한다(v19.1: 빌드 도중 지도가 바뀌어 7분을 버림). v19.3부터 확대전장과 조조전 그림은 ZIP에 없고 자료실에 있다(1-4절). ZIP 안의 `library.json`이 `build/library/library.json`과 같은지 견준다.
- **함께 넣는 시나리오가 바뀐 판**(v19.1부터): ① `number_check.py`로 직전 공개판과 새 무장 번호를 견준다. ② 갱신을 시험한다: 직전 공개 커밋의 `packs::look`으로 만든 exe로 「직전 판의 첫 실행」을 만들고, 새 코드와 자료실에 올릴 파일로 만든 `battles/`로 한 번 더 실행한다. 네 가지를 본다: 안 고친 것은 한 파일로 새 판이 됨, 고친 것은 그대로이고 옆에 「새 …」가 생김, 지운 것은 안 돌아옴, 두 번째 실행에는 바뀌는 것이 없음. 직전 판을 새 코드로 흉내 내지 않는다.
- 일기토 동작 묶기(v18.6부터): `prepare_public_release.py`가 `build/duel_motion`(`tools/motion/duelbind.py`가 만듦, `--motion`으로 다른 폴더)의 `duel_motion.json`과 뱅크 두 개를 ZIP에 넣는다. 없으면 멈춘다. 공개 전에 임시 게임 폴더에서 Apply → Restore 뒤 `0002`의 색인 두 개가 원본 바이트인지 확인한다.
- 결과: `dist/SAN14_AI_<버전>_integrated.zip`, `build/public_<버전_밑줄>_package/release_features.json`.
- 배포 전에 `tools/release_features.py`의 `PUBLISHED`에 직전 공개 버전을 추가한다(그 버전의 dist ZIP이 있어야 한다).
- 문서: `docs/RELEASE_NOTES.md` 맨 위에 새 판(이전 판은 「이전 배포 기록」 아래로), `docs/CHANGES_ALL.md` 표 맨 위 행(사용자 2026-12-05: 공개판 단위로 직전 공개판 → 새 판의 변경만 쓴다. localNNN 행·로컬 번호는 쓰지 않는다. 로컬 설치판 기록은 `development/LOCAL_BUILDS.md`에 두고 배포 때 종합한다), 필요하면 `README.md`(배너·다운로드 링크·항목 수). 출처 줄은 `docs/CREDITS.md`·README·`distribution/읽어주세요.txt`가 같아야 `build_share.py`가 통과한다.
- 설치기의 업데이트·복사 코드나 `Manage.ps1`을 고친 판은 `python -B -X utf8 tests/verify_installer_origin.py dist/SAN14_AI_<버전>_integrated.zip`을 돌린다(약 2분, 설치기 창이 잠깐씩 열림). 옛 판 셋에서 올리기, 첫 설치, 인터넷 없는 첫 설치, ZIP을 게임 폴더에 바로 푼 판, 되돌리기까지 10가지를 본다. 자료실은 시험 안의 작은 서버가 대신한다. 옛 공개판의 진짜 EXE로 업데이트해 내려받은 폴더가 통째로 새 판이 되는지 본다. 새 설치기 코드만 고쳐서는 이미 나간 설치기의 동작이 바뀌지 않는다(v18.8.4를 내린 이유, 2026-12-21).
- `build/input_package`의 `traits9_layout.*`가 직전 공개 ZIP보다 낡았으면 `verify_release_update.py`가 「removal did not restore」로 멈춘다. 직전 설치 묶음(`build/local_stage_<최신>`)의 것으로 맞춘다. `build/duel_motion`이 없을 때도 같은 묶음에서 가져와 직전 ZIP과 바이트를 견준다(v18.8.4).
- 선택: 임시 게임 폴더(EXE·`0002/ScreenLayout.rdb` 복사)에서 이전 판 → 새 판 업데이트와 해제 경로를 확인한다. 2026-12-16에 공개판 v18.3.5 → 패키지 판을 이렇게 확인했다(REFACTOR_HANDOFF 6.5절). 설정은 은퇴하지 않은 키를 모두 바꾼 뒤 견준다.
- 스위치 시험(2026-12-27): 빌드 뒤 `python -X utf8 tools/switch_image_test.py --kind release --all`과 `--block all`(약 10분, 뒤에서). 어긋남과 튕김이 0이어야 한다([SWITCH_RECON_TEST](SWITCH_RECON_TEST.md)).
- 원작 실행대(2026-12-28): 빌드 뒤 `powershell -File tools/build_release_lab.ps1`과 `python -X utf8 tools/original_bench.py --kind lab`(약 3분). 공개판과 같은 조건의 편집기에 시험 창구만 더해, 공개판에서 건너뛰는 9개까지 18개를 모두 돌린다. 이 DLL은 싣지 않는다.
- `build_split.ps1`을 캐시로 돌리면 바뀌지 않은 DLL이 옛 시각으로 남아 `prepare_public_release.py`가 「Stale release build」로 멈춘다. `-NoCache`로 다시 빌드한다.

### 1-1. 배포판에는 진단·측정 코드가 없어야 한다 (사용자 2026-11-07 재확인)
- 공개 DLL은 반드시 `-RuntimeDiagnostics`/`-RuntimeCosts` **없이** 빌드한다(`check_feature.ps1 -Feature dll-split -Build`의 공개 빌드). 이때 `/DNO_RUNTIME_LOG`가 붙고 `RUNTIME_COST_PROFILE`이 없어서 `log_event` 진단, `COST_SCOPE`/`COST_CRUMB` 측정 래퍼, `#ifndef NO_RUNTIME_LOG` 블록(덤프·probe·perf)이 모두 빠진다.
- 로컬 진단판(install_local `--diagnostics-on`)의 DLL을 dist·공유 ZIP에 섞지 않는다. `build_share.py`의 진단 문자열(`day=`) 검사가 실패하면 배포를 멈춘다.
- 로컬 게임 확인은 진단판으로 한 것이다. 배포판에서만 나는 문제(MOD_DEV_LESSONS G47: 로그 인자 안의 동작이 사라짐)는 `tools/check_log_side_effects.py`가 막고, `prepare_public_release.py`가 시작할 때 다시 돌린다. 배포판 게임 확인 여부는 대화 보고에만 적는다.
- **직전 공개판 뒤에 메인에 들어온 커밋을 모두 본다.** 사용자가 공개를 요청하지 않은 다른 세션의 미완성 작업이 섞여 있으면 싣지 않는다. 그 사실을 배포 뒤에 알리는 것으로 끝내지 않는다(사용자 2026-12-17 「이거는 뺴야돼」: 거점 번호 확장 1단계 훅이 v18.7에 실려 v18.7.1에서 뺐다). 시나리오 편집기의 거점·지역 확장(새 성·새 관문·새 화면)은 2026-12-19에 공개하기로 해 잠금을 풀었다(사용자 「이제 배포할꺼니까 그 배포판 lock거는 코드 풀어」). 편집기와 길찾기(`native_path_fast.inl`의 `base_ext_site`)는 늘 같은 판으로 함께 낸다. 편집기의 감시 코드(`watch`·감사·비교 로그)는 여전히 진단판에만 있고 `prepare_public_release.py`가 공개 DLL에서 그 표식을 찾으면 멈춘다.
- 예외: 실패했을 때만 한 줄 남기는 `src/fail_note.h`(`data\fail_notes.txt`, 제보에 첨부, 사용자 2026-12-20)는 공개판에도 들어간다.
- 새 기능의 진단 코드는 `#ifndef NO_RUNTIME_LOG` 또는 `diagnostic_logging` 아래에만 둔다. 공개 빌드에 남는 로그 호출이 있으면 배포 전에 고친다.

### 1-1-1. 토큰·제보·설명 영상 (사용자 2026-12-19)

- 「배포할때 내 깃헙 토큰이 올라가면 안돼 그 가드로 막아야해」: `tools/check_secrets.py`가 저장소 파일·설치기 EXE·배포 ZIP·공개 소스 묶음을 본다(`prepare_public_release.py`·`build_share.py`·`export_source_snapshot.py`가 부른다). 가드 훅 `san14_guard.py`는 커밋·푸시 전에 파일과 아직 올리지 않은 커밋(그 안의 ZIP·EXE 포함), `gh`·`curl`로 올리는 파일을 본다. 제보 서버 소스(`tools/report_server/`)와 설치기 문서(`docs/INSTALLER.md`·`REPORTS.md`·`INSTALLER_SKIN.md`)는 공개 소스에서 뺀다. 걸리면 값을 지우고, 밖에 나간 값이면 새로 발급한다. 검사를 끄고 올리지 않는다.
- 확대전장 파일(`assets/scenarios/battles/*.s14scn`)의 긴 지도 자료 줄(base64)에 우연히 API 키처럼 보이는 글자가 생겨 포장이 멈출 수 있다(v19: 26곳, 대부분 0이 이어진 자리). 규칙은 고치지 않는다. 풀어 낸 자료까지 보는 `check_secrets.py`로 진짜 값이 아닌지 확인하고, `python tools/scenario_packs.py --tidy`로 그 자리에서 줄을 나눈다(편집 내용은 그대로, 도구가 스스로 견줌).
- `-Layout`에는 최신 설치 묶음(`../AI_TacticsMod/build/local_stage_<최신>`)의 `traits9_layout.*`를 작업 트리 `build/` 안의 실제 폴더에 복사해 넘긴다. `build/input_package`의 옛 자료와는 「옛 기록이 새 기록에 모두 있음」만 맞으면 되므로 연결을 바꾸지 않아도 된다(v19.2). 업데이트 시험은 배 자료(`CharacterEditor`·`MaterialEditor`)까지 임시 폴더에서 설치하고 되돌린다.
- 확대전장이 바뀐 판은 `tools/map_mock/number_check.py dist/library`를 돌린다(자료실에 올린 파일의 사본. v19.2와 견줄 때는 그 ZIP을 준다). 새 무장·새 명품의 번호가 직전 판과 다르면 하던 세이브의 무장이 다른 사람이 된다. 엔진의 `S14H_EDIT_FOLLOW`로 직전 판의 판이 새 판 파일을 따라가는지도 본다(전장마다 약 25초). 새 판에서 뺀 새 무장이 있으면 엔진이 「나머지 …개 틀림」이라고 센다. 옛 세이브에 사는 그 무장의 열전을 일부러 남기기 때문이다(imjin1226-36). 「다른 정의」 줄이 그 열전(`text b4`)뿐이면 맞다(v19.2 삼국가야).
- 플레이어 제보를 고친 판을 배포한 뒤 그 이슈를 닫는다(`docs/REPORTS.md` 3-4). 배포 노트에는 제보 번호를 적지 않는다.
- 설명 사진·영상이 바뀌었으면 설치기를 빌드하기 전에 `tools/installer_media.py`를 돌린다(`docs/INSTALLER.md` 3절).
- 로컬 진단판에만 있는 기능의 설명 영상은 공개 설치기에서 뺀다. 지금은 해당하는 것이 없다(`scenario_editor.enabled.2`는 2026-12-19부터 공개).

### 1-2. UI 자료만 바뀌는 배포
- 사용자 요청으로 DLL을 유지하면 네이티브 소스·DLL 해시가 같은지 확인하고 설치기·리소스 검사만 실행한다. DLL 재빌드나 전체 회귀를 했다고 보고하지 않는다.
- [UI 리소스 복원 기준](UI_RESOURCE_LIFECYCLE.md)에 따라 소유 리소스·원본 참조·OFF/해제를 검증한다.

### 1-3. README 스크린샷 (`readme_screenshot/`)
- 사용자가 새 기능 사진·영상을 `AI_TacticsMod/readme_screenshot/`에 넣는다. 배포 때 저장소 `readme_screenshot/`에 그대로 복사해 커밋한다(파일 이름 유지).
- README의 해당 기능 절에 `![설명](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/<URL 인코딩한 파일 이름>)` 줄을 넣는다. 공백·괄호·한글은 퍼센트 인코딩한다.
- README는 짧게 둔다(사용자 2026-12-27 「사람이 알아먹을 수 있는 언어로 최대한 간결하고 필요한 정보만」). 새 사진은 「화면 보기」의 비슷한 사진과 바꾸고, 기능 목록을 늘리지 않는다. 전투 기능의 경고 상자는 남긴다. 파일 이름의 안내(예: 「gif나 webp 둘중하나 쓰시오」)는 따른다.
- 저장소에 올리는 것은 이 폴더의 사진·영상뿐이다. 로컬의 다른 이미지나 개인 경로는 올리지 않는다.

### 1-4. 자료실: 확대전장과 조조전 그림 (사용자 2026-12-26, v19.3부터)
설계와 까닭은 [CCZ_SPLIT_DOWNLOAD](../development/archive/docs_20261227/CCZ_SPLIT_DOWNLOAD.md). 자료실은 태그 `SAN14_LIBRARY`인 릴리스 하나다. 설치 관리자가 거기서 `library.json`(목록)과 파일을 받는다.

- **자료실이 모드 ZIP보다 먼저다.** ZIP에는 목록만 있으므로, 파일이 올라가 있지 않으면 새 사용자가 그림과 전장을 받지 못한다. `build_release.ps1`은 `library_build.py --check`가 실패하면 시작하지 않는다.
- 자료실을 올리는 것도 공개 배포다. 사용자가 올리라고 한 때만 한다.
- 올린 파일은 바꾸거나 지우지 않는다. 내용이 바뀌면 도구가 새 이름(`<이름>_2.zip`)을 준다. 옛 판의 설치 관리자가 옛 목록의 이름으로 받기 때문이다.

순서:
1. `uv run --no-project --with numpy --with pillow python -X utf8 tools/library_build.py [--mod <이 시나리오가 필요한 모드 판>]`. 바뀐 파일만 새로 만들고, 아직 올리지 않은 파일을 말해 준다. 새 시나리오의 `--mod`는 그 파일이 쓰는 편집 기능이 처음 들어간 공개판이다.
2. 임시 가지 `library/<날짜>`에 `release_assets/`(`.gitattributes`의 `* -text`, 올리지 않은 파일들, `library.json`)와 `tools/library_release.yml`을 `.github/workflows/library.yml`로 넣어 push한다(ZIP은 `git add -f`). 이 작업은 새 파일을 먼저 올리고 `library.json`을 맨 나중에 바꾼다. 「Latest」 표시는 가져가지 않는다.
3. `library_build.py --check`: 실제 자료실에서 모두 받아 크기와 SHA-256을 견준다. 올린 직후 「library.json이 다릅니다」가 나오면 GitHub의 받기 서버가 옛 목록의 사본을 준 것일 수 있다(2026-12-26: `curl`은 새것, 파이썬은 41분 된 옛것). 응답의 `Age`와 `Last-Modified`를 보고, 옛것이면 다시 올리지 말고 만료된 뒤 다시 돌린다. 옛 목록의 파일도 남아 있어 그동안 받는 사람에게 문제는 없다.
4. `library_build.py --published`: 원장 `development/library.json`에 올림 표시를 하고 사본을 본 폴더 `dist/library`에 둔다. 원장을 커밋한다.
5. 임시 가지를 지운다. 시나리오만 더할 때는 여기서 끝이다(모드 배포가 필요 없다).

올리기 전에 볼 것(v19.3에서 배움, 2026-12-26). 올린 파일은 바꿀 수 없으므로 먼저 본다:
- 목록의 `older`에 공개판이 준 값이 모두 있는가. 빠지면 그 판의 사용자에게 「새 판」이 보이지 않는다. 올리기 전에 전장이 한 번 더 바뀌면서 v19.2의 값 10개가 빠졌었다. 이제 `library_build.py`가 늘 넣고, 빠지면 `fits()`가 배포와 설치를 멈춘다.
- 옛 세이브가 새 파일을 따라가는가(`S14H_EDIT_FOLLOW`). 엔진은 한 번에 약 3 GB를 쓴다. 여유 메모리가 10 GB 아래면 엔진 대신 `tests/scenario_editor_fixture.cpp`의 모의 세계에 두 판의 진짜 파일을 넣고 `follow_scenario`를 불러, 땅에 묶인 줄은 옛것·나머지는 새것인지 견준다(11개에 몇 초).
- v19.3부터 자료실이 준 값도 `older`에 있는가: `dist/library/*.zip`마다 `packs.check()`를 견준다. `past()`는 v19.2까지의 ZIP만 본다(v20).
- `mod`에 적힌 옛 판이 새 파일을 읽는가: 그 판의 소스를 `git archive`로 꺼내 `parse_scenario`가 `skipped 0`인지 본다(v20).
- 새 세력(`newforce`) 줄마다: 그 앞의 줄을 차례로 따라가 무장의 세력과 자리, 성의 주인, 그 세력 군주의 자리, 남는 성을 본다(`new_force_allowed`의 조건). 정적 검사는 새 세력을 건너뛴다.
- 진짜 자료실에서 받아 보기: 모드 ZIP을 만든 뒤 `ORIGIN_TEST=real python tests/verify_installer_origin.py <ZIP>`. 진짜 설치 관리자가 첫 설치에서 그림과 전장을 GitHub에서 받는다. 설치 관리자의 코드를 PowerShell로 불러 내려받는 스크립트는 Windows 백신이 `PsAttack.B`로 막는다. 피해 가지 말고 이 시험을 쓴다.

## 2. main 문서 갱신
```
git clone https://github.com/t3ferii/san14ce-ai-mod.git repo   # 스크래치 폴더에
git config user.name t3ferii; git config user.email 188655834+t3ferii@users.noreply.github.com
```
- 저장소 README에는 로컬에 없는 「모더용 소스 공개」 절이 맨 아래(출처·개발 자료 뒤)에 있다. 로컬 README를 통째로 덮지 말고 이 절을 유지한다. README는 일반 사용자 글을 위에, 소스 공개 같은 모더용 글은 아래에 둔다(사용자 2026-12-03).
- README 「설치」의 `SAN14_AI_<버전>_integrated.zip`(1곳)을 새 판 이름으로 바꾼다. 스크린샷 `readme_screenshot/다운로드1_최신릴리스.png`·`다운로드2_ZIP받기.png`는 판 번호가 보이므로, 화면 모양이 바뀌면 새로 찍는다. 굵은 글씨는 닫는 `**` 앞이 `)`·`` ` ``·`…` 같은 문장 부호이고 바로 뒤에 조사가 붙으면 GitHub에서 별표가 그대로 보인다(「**모드 해제 (원본 복구)**를」). 조사 앞에 낱말을 넣는다(「**…** 단추를」).
- 소스 스냅샷을 갱신하지 않는 판에서는 README의 상대 링크(`docs/…`)가 저장소에 있는지 확인한다. 없는 문서를 가리키는 링크는 저장소 README에서만 뺀다(v16.6: `MULTI_DUEL.md`(은퇴), 다음 소스 공개 때 다시 붙는다).
- 저장소 `development/public_source_manifest.json`은 README·CHANGES_ALL·RELEASE_NOTES의 해시도 담는다. 문서만 올리는 판도 바뀐 문서의 해시를 스테이징 blob으로 고쳐 같은 커밋에 넣는다(v16.6).
- `README.md`, `docs/CHANGES_ALL.md`, `docs/CREDITS.md`, `docs/RELEASE_NOTES.md`를 LF로 옮겨 `<버전>: 요약` 커밋 후 `git push origin main`. 푸시는 2분을 넘길 수 있으므로 뒤에서 돌리고 끝난 뒤 원격의 커밋을 확인한다(v19.1). 느린 것을 멈춘 것으로 보고 다시 푸시하지 않는다. 소스 공개를 함께 하면 같은 커밋에 넣는다(v16.2~v16.3.1 방식).
- 소스 스냅샷은 사용자 요청 시에만 갱신한다(마지막: v18.8.5 소스, 2026-12-21, 공개 main 87e9c477).

### 2-1. 소스 공개 갱신 (요청 시)
```
python -B -X utf8 tools/export_source_snapshot.py <스크래치>/src_<버전> "<버전> build source ..."   # 개인 경로 <user> 치환·C++ 토큰 동일 검사
python -B -X utf8 <스크래치>/src_<버전>/AI_TacticsMod/tools/audit_current_source.py                 # 스냅샷 안에서 함수 색인 재생성(로컬 development 불변)
```
- 내보내기 범위: git으로 추적하는 텍스트 파일 전부. `.cmd`·`.bat`은 빠진다(사용자 2026-12-03: GitHub 「Source code (zip)」을 받은 사용자가 LF 실행 파일을 눌러 cmd 오류를 냄). 그 밖에 빠지는 것은 저장소 전용 `.github/`·`site/`·`.gitignore`·`.gitattributes`, `development/CURRENT.md`, 참고 모드 목록 `development/reference_inventory.json`, 사용자 요청 기록 `development/USER_REQUESTS.md`와 그 보관본(사용자 말 원문, 2026-11-16 제외), `.bak` 백업이다. v20.2부터 내부 시안·점검 기록(`development/proposals/editor_ux_1227` 등)과 계정 이름이 적힌 인계 문서도 뺀다. `check_secrets.py`는 토큰 무늬만 보므로, 올리기 전에 새로 올라가는 파일의 목록과 계정 이름·메일·서버 주소·덤프 모양을 따로 찾는다(사용자 2026-12-30 「API키나 메모리덤픙 이런건 절대 올리면안돼」). `assets/ccz`는 README·JSON 2개만 들어가고 `.bin`·그림·`data/`는 빠진다. 바뀌지 않은 파일은 BOM·줄바꿈을 그대로 둔다.
- 내보내기는 스냅샷 루트에 `기능설정.ini`(`distribution/기능설정.ini` 사본)를 따로 만든다. manifest 밖이고 v16.5 정리에서 저장소에서 지운 파일이므로 복사 전에 지운다(v16.8).
- 결과를 저장소에 `cp -r` 한 뒤 **README.md는 `git checkout README.md`로 되돌린다**(내보내기가 로컬 README로 「모더용 소스 공개」 절을 지움).
- `FUNCTION_AUDIT.md` 3행·`source_audit.json` basis를 새 버전으로 고친다(생성기 문구가 v12.19로 남아 있음). 내보내기의 AI-CONTRACT 주석 앵커는 `GA()` 주소표 이후의 문자열에 맞춘다. 앵커가 안 맞으면 내보내기가 멈춘다.
- 저장소 전용 파일은 유지한다: `tools/build_public_smoke.ps1`(로컬에 없음, `-Combat -Ccz`로 실행해 통과 확인), `docs/SOURCE_*.md`, `AI_EDITING.md`, `CONTRIBUTING.md`, `THIRD_PARTY.md`, `development/CURRENT.md`, `site/`.
- **빌드에 없는 옛 파일 정리 (사용자 2026-11-20)**: 복사는 덮어쓰기만 하므로 지운 파일이 저장소에 남는다. 커밋 전에 저장소 `git ls-files` 중 manifest에도, 로컬 git에도, 위 저장소 전용 목록(`LICENSE`, `readme_screenshot/`, `.github/`, `.gitignore`, manifest 포함)에도 없는 파일을 `git rm` 한다. 남는 저장소 전용 문서가 지운 파일을 가리키면 같은 커밋에서 고치고, `build_public_smoke.ps1 -Combat -Ccz`를 다시 돌린다(v16.5 뒤 78개 정리, e50d9e5).
- 저장소 `development/public_source_manifest.json`은 내보낸 파일마다 스테이징된 blob의 SHA-256으로 다시 만든다(v16.1: 687개).
- **다른 모더용 호환 지침 (사용자 2026-11-16, 다음 소스 공개부터)**: `docs/MODDER_COMPAT.md`(다른 모더와 그 AI가 함께 쓰기·고치기 전에 읽는 문서)와 `docs/NEW_FEATURE_GUIDE.md`(기능을 어느 DLL에 넣고 어떻게 잇나, 2026-12-16), `docs/FEATURE_RULES.md`는 git 추적 파일이라 자동으로 내보내진다. 내보낸 결과에 세 파일이 있는지 확인하고, 저장소 전용 파일 세 곳을 같이 고친다.
  - README 「모더용 소스 공개」 절의 링크 줄 맨 앞에 「다른 모더용 호환 지침」 링크(대상 docs/MODDER_COMPAT.md)를 넣는다. 본문의 공개 버전·날짜도 이번 판으로 고친다.
  - 저장소 전용 `AI_EDITING.md` 첫 문단 앞에 「작업 전에 다른 모더용 호환 지침(MODDER_COMPAT.md)과 새 기능 규칙(FEATURE_RULES.md)을 읽는다.」를 두 문서 링크와 함께 넣는다.
  - `CONTRIBUTING.md`의 「AI에 맡길 때는 AGENTS.md와 docs/AI_EDITING.md를 읽도록 하고」를 「AI에 맡길 때는 docs/MODDER_COMPAT.md, AGENTS.md, docs/AI_EDITING.md를 읽도록 하고」로 바꾼다.
  - 내보낸 `AGENTS.md` 첫 항목이 외부 작업자를 MODDER_COMPAT으로 보내는지 확인한다(로컬 원본에 있음).
- 커밋 전 `git diff --cached`에서 실명·gmail·`C:\Users\<user> 경로가 없는지 확인한다.

## 3. 임시 브랜치로 릴리스 생성
main 커밋 해시를 `MAIN`으로 기억한 뒤:
```
git checkout -b release/<버전>
mkdir release_assets   # ZIP, release_features.json, notes.md(RELEASE_NOTES의 새 판 본문, 제목줄 제외)
```
- `release_assets/.gitattributes`에 `* -text`를 넣는다. 없으면 Windows `core.autocrlf`가 `release_features.json`의 줄바꿈을 바꿔 해시가 어긋난다.
- **ZIP은 `git add -f`로 넣는다.** 저장소 `.gitignore`가 `*.zip`을 무시한다.

`.github/workflows/release-<버전>.yml` (v16.3.1에서 성공한 형태: 초안 생성 → 자산 2개 업로드 → 크기·SHA-256 digest 대조 → 공개):
```yaml
name: Release <버전>
on:
  push:
    branches: [release/<버전>]
permissions:
  contents: write
jobs:
  release:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - name: Create release
        env:
          TOKEN: ${{ github.token }}
          REPO: ${{ github.repository }}
          TAG: SAN14_AI_<버전>
          TARGET: <MAIN 커밋 해시, 전체 40자>
          TITLE: "<버전> · 삼14CE AI교정 모드"
        run: |
          python3 - <<'PY'
          import hashlib, json, os, traceback, urllib.error, urllib.parse, urllib.request
          def call(url, data=None, ctype='application/json', method=None):
              req = urllib.request.Request(url, data=data, method=method, headers={'Authorization': 'Bearer ' + os.environ['TOKEN'],
                  'Accept': 'application/vnd.github+json', 'Content-Type': ctype, 'User-Agent': 'release'})
              with urllib.request.urlopen(req, timeout=600) as r: return json.load(r)
          try:
              repo = os.environ['REPO']; api = 'https://api.github.com/repos/' + repo
              rel = None
              for r in call(api + '/releases?per_page=50'):
                  if r['tag_name'] == os.environ['TAG']: rel = r; break
              if rel is None:
                  rel = call(api + '/releases', json.dumps({'tag_name': os.environ['TAG'], 'target_commitish': os.environ['TARGET'],
                      'name': os.environ['TITLE'], 'body': open('release_assets/notes.md', encoding='utf-8').read(),
                      'draft': True, 'prerelease': False}).encode())
              have = {a['name']: a for a in rel['assets']}
              up = rel['upload_url'].split('{')[0]
              # 사용자 2026-12-03: 릴리스 화면에 「이것만 받으세요」. 파일 이름은 그대로(설치 관리자는 이름 끝 _integrated.zip으로 찾음).
              label = {'SAN14_AI_<버전>_integrated.zip': 'SAN14_AI_<버전>_integrated.zip ← 이것만 받으세요 (설치용)'}
              for name, ctype in (('SAN14_AI_<버전>_integrated.zip', 'application/zip'), ('release_features.json', 'application/json')):
                  data = open('release_assets/' + name, 'rb').read()
                  want = 'sha256:' + hashlib.sha256(data).hexdigest()
                  a = have.get(name)
                  if a is None:
                      a = call(up + '?name=' + name + ('&label=' + urllib.parse.quote(label[name]) if name in label else ''), data, ctype)
                  elif name in label and a.get('label') != label[name]:
                      a = call(api + '/releases/assets/%d' % a['id'], json.dumps({'name': name, 'label': label[name]}).encode(), method='PATCH')
                  if a.get('size') != len(data) or a.get('digest') != want:
                      raise SystemExit('asset mismatch %s size %s/%s digest %s/%s' % (name, a.get('size'), len(data), a.get('digest'), want))
                  print('::notice::asset %s %s %s' % (name, a.get('size'), a.get('digest')))
              rel = call(api + '/releases/%d' % rel['id'], json.dumps({'draft': False, 'prerelease': False, 'make_latest': 'true'}).encode(), method='PATCH')
              print('::notice::published %s draft=%s %s' % (rel['tag_name'], rel['draft'], rel['html_url']))
          except BaseException as e:
              detail = e.read().decode()[:400] if hasattr(e, 'read') else ''
              print('::error::' + repr(e)[:300] + ' ' + ' '.join(detail.split()))
              print(traceback.format_exc())
              raise SystemExit(1)
          PY
```
커밋 후 `git push origin release/<버전>`. 릴리스 작성자는 `github-actions[bot]`으로 보인다.
- 초안은 `/releases/tags/<tag>`로 보이지 않는다. 워크플로처럼 `/releases` 목록에서 찾는다.
- `gh release create`는 러너에서 실패했다(로그 비공개라 원인 미확인). 위처럼 REST API를 python으로 부른다.
- 실행 결과 확인: `/actions/runs?branch=release/<버전>` → run id → `/actions/runs/<id>/jobs` → job id → `/check-runs/<job id>/annotations`(`::notice::`·`::error::`, 로그인 불필요).
- 자산 올리기가 실패하면 릴리스는 초안으로 남아 공개 페이지에 보이지 않는다. 고쳐서 다시 push하면 빠진 자산만 올리고 공개한다.

## 4. 확인과 정리
- `https://api.github.com/repos/t3ferii/san14ce-ai-mod/releases/tags/SAN14_AI_<버전>`에서 자산 두 개, ZIP의 `digest`가 `sha256:<로컬 ZIP 해시>`인지 확인한다.
- 설치 관리자 쪽 확인: 설치된 EXE를 PowerShell에서 `[Reflection.Assembly]::LoadFile`로 열어 `AiTacticsInstaller.Updates.Fetch()`가 새 버전과 `HistoryUrl`을 돌려주는지 본다.
- 확인 후 임시 브랜치 삭제: `git push origin --delete release/<버전>` (태그·릴리스는 main 커밋을 가리키므로 남는다).
- 로컬 기록: 공개 커밋과 ZIP 해시는 `development/USER_REQUESTS.md` 줄에, `docs/CHANGES_ALL.md` 공개일 칸(날짜만), 필요하면 `tools/generate_handoff.py`(본 폴더에서만. 작업 트리에서 돌리면 설치 기록을 못 읽어 CURRENT.md를 「미설치」로 덮는다. `local_install.ps1`은 설치 때 이미 갱신한다).
- 다음 배포 전에 `tools/release_features.py`의 `PUBLISHED`에 방금 공개한 판을 넣고 ZIP을 주 폴더 `dist/`에 둔다(v16.4에서 빠뜨려 v16.5 때 채움; v18.4는 배포 직후에 넣음).
- 메뉴 항목 수 차이를 노트에 쓰기 전에 확인: `release_features.py`는 v18.4부터 모든 판에서 `Retired=$true` 행을 뺀다(그 전에는 이전 ZIP만 은퇴 행까지 셌다). 빠진 항목은 이전 ZIP의 `FeatureSelect.ps1`에서 보이던 행인지 본다(v16.5: 14개 중 13개가 이미 은퇴). 직전 공개 뒤 개발판에서 생겼다가 이번에 은퇴한 키는 공개 사용자가 본 적이 없으니 노트에 「빠졌다」고 쓰지 않는다(v16.6: 개발용 다중 일기토 두 항목, `git log -S <키> -- development/installer_map.json`으로 생긴 판 확인).
- 릴리스 본문만 고칠 때(이 PC에 gh 없음): 임시 브랜치 `release/<버전>-notes`에 `release_assets/notes.md`와, 태그로 릴리스를 찾아 `{"body": ...}`만 PATCH하는 워크플로를 올리고, 확인 뒤 브랜치를 지운다(v16.5).
- 이미 공개한 자산의 라벨만 붙일 때: 같은 방식으로 임시 브랜치 `release/<버전>-label`에 워크플로를 올린다. 태그로 릴리스를 찾고 `PATCH /releases/assets/<id>`에 `{"name": 원래 이름, "label": ...}`를 보낸 뒤, 다시 읽어 이름·크기·digest가 그대로인지 대조한다. 확인 뒤 브랜치를 지운다(v17, 2026-12-03, run 47114303647).
