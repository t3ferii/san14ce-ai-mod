# 부대 모양 고르기 — 인계 (2026-12-27, model1227-21·22, troops1227)

**2026-12-28 상태:** 편집기 세션이 `wt/edui` 45dad85b에 병합했다. 3절의 1~3번은 7e1b447f, `match_b` 넓힘은 5eb3c5e4에서 끝났다. 남은 것은 설치, 3절 5번의 스레드 확인(첫 게임 판의 기록), 게임 확인, 공개 배포 전의 모형 나눠 받기(`docs/LIBRARY.md` 7절)다. 아래는 넘길 때의 글이다.

받는 세션: 「시나리오 편집기」. 가지 `wt/troops`(작업 폴더 `C:\SAN14Dev\AI_TacticsMod_wt_troops`). 코드의 마지막 커밋 `6b6a3f7b`, 등록과 문서 `f09baa1c`, `SplitManage.ps1` 사본 맞춤 `a1888845`. 병합은 가지의 끝으로 한다.
상태: **게임 미설치, 실게임 미확인, 미서명.** 설치가 끝나고 확인된 사실이 다른 문서로 옮겨지면 이 문서는 `development/archive/`로 보낸다.

## 1. 사용자가 한 말 (원문)

- 「우리 누선대신 수상진형 연결하거나 개성에 연결 한것처람 시나리오 에디터에서 새진형고르고 대체할 진형이나 개성에 골라서 모델링 고를 수 있으면 좋겠는데」
- 「그렇게 해 그런데 원작의 부대를 대체하는 방법인데 진형수에 제한이 있어?」
- 「크기는 투석대 정란 충차 정도면 눈에 띄거든 실게임에서 그정도로 해주고 높이좀 높여주고」
- 「근데 모델링 이렇게 만들어서 원작방식으로 집어넣으면 렉같은거 안걸리겠지? 모델링 다만들고 검토해봐」
- 「병기같은건 1개로하자 세명은 좀그러네」, 「조총병은 7명정도 할까」
- 「투사체 모델에 만든거없애지마 지금좋다」
- 「어라 편집기 세션으로 넘겨봐 지금 옛날 편집기에서 테스트 하고 있는거 같네」

승인된 안의 요점: 진형 쪽에서 새 육지 진형을 고르면 「부대 모양」 칸이 있다. 29종을 작은 그림과 이름으로 고르고, 맨 위는 「원작 그대로」다. 전법과 지형 보너스는 대신한 원작 진형을 따른다. 물 위와 수송 부대는 원작 모습이다. 모드 없이 세이브를 열면 원작 진형이다. 모형은 필요할 때만 내려받는다(아직 안 함, 3절 6번).

## 2. 만든 것

| 부분 | 파일 | 하는 일 |
|---|---|---|
| 규칙 | `src/scenario_form_rules.h`, `src/scenario_troop_rules.h`, `src/scenario_editor_model.h` | 새 진형 번호 21~120(전에는 32까지). 저장 줄 `formbase <진형> 1 <모양 0..29>`(0 = 원작 그대로). `formbase <진형> 0 <바탕>`은 전과 같고, 바탕 0이 진형 삭제다 |
| 화면 | `src/scenario_editor_troop_page.inl`, `src/scenario_editor_ship_page.inl`의 `body_land`, `src/scenario_editor_ui.inl` | 새 진형 목록(`LOwnForms`), 「부대 모양」 칸, 그림 격자(`shape_page`, 3열, `LShapeGrid`) |
| 그림 | `src/troop_pictures_data.inl` | 우리 모형을 그린 작은 그림. `tools/troops/thumbs.py`가 만든다 |
| 게임 | `src/scenario_editor_troop_hooks.inl` | 땅의 부대를 우리 모형 하나로 보이기. 훅 여섯 자리 |
| 모형 준비 | `src/scenario_editor_ship_models.inl`, `src/native_base_create.inl` | 누선 풀 50칸을 946칸까지 늘림(배 200 + 부대 29종 × 24) |
| 게임 파일 | `tools/troops/troopbind.py`, `tools/motion/duelbind.py`, `distribution/SplitManage.ps1`, `tools/install_local.py` | 새 뱅크 `bin31`과 색인 항목. 해제하면 원본 바이트로 돌아간다 |
| 판정 | `tools/watch_game.py` | 새 기록을 풀어 판정 |

구조와 까닭: [새 모형 안내서](NEW_MODEL_GUIDE.md) 13절. 원작 자리: [NATIVE_FUNCTIONS](NATIVE_FUNCTIONS.md) 「땅의 부대를 모형 하나로 보이기」. 원작과 다른 점: [MOD_CHANGES_VS_ORIGINAL](MOD_CHANGES_VS_ORIGINAL.md).

임진왜란 배 네 척의 새 모형(전 가지 `wt/sekibune`)도 이 가지에 들어 있다.

지킬 것:
- 모양 번호는 시나리오에 저장된다. 새 모양은 끝에만 더하고, 순서를 바꾸거나 빼지 않는다.
- 모형에 든 화살, 신기전, 포탄을 빼지 않는다. 겹치면 원작 화살 그림을 끈다.
- 원작에서 꺼낸 모형과 그림은 저장소에 넣지 않는다.

## 3. 남은 일

### 설치하기 전에

1. **새 편집기 화면을 그림으로 보기.** 그림으로 본 것은 옛 패널(`old 0 form`)뿐이다. 누르기 검사는 새 화면에서 돌았지만(`press_checks`가 `new_ui=true`) 모습은 보지 않는다. 볼 것: `form_land`, `form_own`, 새 진형이 100개일 때, `form_shape`의 처음과 끝, 모양을 정한 뒤의 진형 쪽. 가장 작은 화면 크기까지 본다. 자리와 모양은 새 화면에 맞게 자유롭게 바꿔도 된다.
2. **다른 시나리오에서 세력을 데려올 때 모양이 함께 오는지 검사 더하기.** `tests/scenario_editor_ship_checks.inl`의 `fit_ops` 검사에 `{FormBase,21,1,5}`와 `{FormBase,21,1,0}`이 없다. 0이 진형 삭제로 읽히지 않는지도 본다.
3. **「고친 곳」의 군더더기 줄.** `src/scenario_editor_presets.inl`의 `FormBase`는 b=1이면 모양이 0이어도 「부대 모양 · 원작 그대로」 줄을 보인다. `new_form`이 새 진형마다 이 줄을 쓰므로, 0이면 숨기는 편이 낫다.
4. **`wt/traits`(확인한 커밋 `a157dcea`)와 함께 설치하기 전에 진형 상성의 번호 칸 넓히기.** 그쪽 `src/scenario_form_rules.h`는 `match_b = defender|(kind<<6)`이고 읽을 때 `o.b&63u`, `o.b>>6`이다. 진형 번호 64부터 틀린다. 글자가 겹치지 않으면 병합이 조용히 지나간다. 저장 형식이 바뀌는 일이니 공개 전에 `kind<<8`로 넓힌다. 그쪽 세션에 알렸고 답은 받지 못했다. `match` 표는 121×121×3칸(약 86 KB)이 된다.
5. **겉모습을 다시 고르는 스레드.** 원작은 `1CA4F0`을 부대 생성, 땅과 물 이동, 전법 시작과 끝에서만 부른다. 우리는 프레임마다 도는 `1CB940` 안(`look_again`)에서도 부른다.
   - 근거: 2026-12-27 게임 한 판의 기록에서 `scenario_editor_ship_shown`(1CA4F0 쪽) 12줄과 `scenario_editor_ship_taken`(모형 꺼내기) 12줄이 모두 스레드 37376이다.
   - 남은 의심: 같은 판에서 다른 모형(0·1·3·8번)의 첫 꺼내기는 스레드 45508에서도 나왔다. 부대 화면이 늘 한 스레드에서만 도는지는 정적으로 확인하지 못했다. `1CB940`을 부르는 곳은 직접 호출로는 찾지 못했다(가상 함수로 보인다).
   - 첫 게임 판에서 `scenario_editor_troop_shown`과 `scenario_editor_ship_taken`의 스레드를 견준다. 다르면 표시만 남기고 원작이 부르는 스레드에서 바꾸게 고친다.

### 공개 배포 전에

6. ~~부대 모형을 필요한 사람만 내려받게 나누기.~~ 취소(사용자 2026-12-28 「모델링은 선택해서 받는게 아니라 다운받기 누르면 전체 다받는식으로해줘」). 모형은 배포 ZIP에 모두 넣는다. [LIBRARY](LIBRARY.md) 7절.

## 4. 병합과 설치

1. `wt/troops`를 병합한다. 메인 `39d865ee`까지 들어 있다(local771 `b04b6eba` 포함). 설치 번호는 설치 직전에 `CURRENT.md`를 보고 정한다(local772 이후). 이 병합 뒤에는 `scenario_editor_build.ps1`(2,291,849건, `troop_look` 3,469건), `module-manifests`, `gen_module_table --check`, `gen_installer_catalog --check`만 다시 돌려 통과했다. 5절의 나머지는 이 병합 전의 결과다. `wt/edui` `5817c5a9`와는 `docs/MOD_DEV_LESSONS.md`의 끝만 겹친다(양쪽 모두 살린다).
2. `python -B -X utf8 tools/gen_module_manifests.py --apply`와 `tools/gen_module_table.py --apply`를 다시 돌린다.
3. `powershell -File tools/local_install.ps1 -CheckOnly -Gui`. PC가 한가할 때 돌린다. 바쁘면 시간을 재는 검사 둘(`address-table`의 찾기 속도, 설치 관리자 `report1`)이 실패할 수 있다. 한도를 늘리지 말고 그 검사만 따로 돌려 가린다. 모듈은 이 명령이 찍는 목록 그대로 쓴다(주소표가 바뀌었다).
4. 설치 인자에 두 가지를 꼭 넣는다.
   - `-Gui`: `SplitManage.ps1`을 고쳤고 설치 관리자가 이 파일을 품는다. 옛 설치 관리자는 `bin31`을 모른다.
   - `-Motion C:\SAN14Dev\AI_TacticsMod_wt_troops\build\duel_motion`: 새 게임 파일. `build/`는 git에 없다. 다시 만들기: `uv run --no-project --with numpy --with pillow python -X utf8 tools/motion/duelbind.py --out build/duel_motion`.
   - `-Motion`을 빼면 DLL만 들어가고, 부대는 원작 병사로 보인다.

## 5. 검사 결과

| 검사 | 결과 | 언제 |
|---|---|---|
| `scenario_editor_fixture` | 2,291,849건, 실패 0 | 메인 병합 뒤 |
| 화면 누르기 `-Press -Page form`(새 화면) | 227자리, 잘못 0 | 메인 병합 뒤 |
| 등록, 주소, 훅 정합성 경로 | 통과 | `f09baa1c` |
| `troop_look_fixture`(풀, 겉모습, 기계어) | 3,469건, 실패 0 | 병합 전 |
| `build_base_ext_fixture.ps1` | 통과 | 병합 전 |
| 게임 파일 되읽기 `check_bind.py`, `check_ship.py --bind` | 어긋남 0 | 묶음을 만든 뒤 |
| 설치와 해제 되돌리기 `verify_layout_restore.ps1`(69개), `verify_local_install_rollback.py`(40개) | 통과 | 병합 전 |
| 훅 여섯 자리의 원작 기계어 대조 | 맞음 | 병합 전 |
| `-CheckOnly -Gui`의 정합성 경로, `dll-split` | 통과 | `a1888845` |
| `build_split -Both`(DLL 빌드와 로더 검사) | 통과 | `a1888845` |
| 설치 관리자 빌드와 검사 | 창 검사 하나(`report1`, 닫는 장면 수 3개 이상)만 빼고 통과. 그 검사는 넷이 나란히 돌 때 2개가 나와 두 번 실패했고, 혼자 돌리면 두 번 모두 통과(422건). 그때 PC 사용률이 100%였다. 이 가지는 설치 관리자 소스를 바꾸지 않았다. 그래서 `-CheckOnly -Gui`는 **한 번에 끝까지 간 적이 없고**, `modules to install` 목록도 찍히지 않았다 | `a1888845` |

모두 모의 검사와 정적 확인이다. 게임에서 본 것은 없다.

## 6. 게임에서 확인할 것

`tools/watch_game.py`를 켜고 한다. 편집기에서 새 진형에 모양을 정하고, 세력의 진형 자리나 대장 개성에 연결한 뒤 새 게임을 시작한다.

사용자가 눈으로 볼 것:
1. 고른 모양으로 보이고, 크기와 높이가 맞는가. 땅에 묻히거나 뜨지 않는가.
2. 걷기, 공격, 무너짐이 제때 나오는가. 방향이 맞는가.
3. 물에 들어가면 배로, 나오면 다시 우리 모형으로 바뀌는가.
4. 부대가 많을 때 렉이 없는가.

기록으로 볼 것:

| 기록 | 좋은 값 |
|---|---|
| `scenario_editor_ship_archives` | 둘째 값 3(배와 부대 모형이 모두 있음). 1 = 배만, 0 = 없음 |
| `scenario_editor_ship_places` | 946 |
| `scenario_editor_models_begin`, `_filled` | 준비 시간과 메모리. 배 200개는 같은 1초 안에 끝났다. 부대까지의 시간은 재지 않았다. 몇 초가 넘으면 `src/scenario_troop_rules.h`의 `TroopModels`(24)를 줄인다. `watch_game.py`의 문턱 20초는 임시 값이다 |
| `scenario_editor_troop_shown` | 부대가 우리 모형으로 보일 때마다(12줄까지) |
| `scenario_editor_ship_none_left` | 없어야 한다. 있으면 한 모양이 24부대를 넘었다 |

알고 있는 작은 흠: 호랑이 뒷다리 안쪽과 원융노병 수레 윗면의 밝은 조각, 목우유마 짐 자루 아랫단.

## 7. 누가 무엇을 하나

- 편집기 화면, 병합, 설치: 「시나리오 편집기」 세션.
- 모형, 동작, 그림, 게임 파일 묶기: 이 작업을 한 세션(`local_bc6f9261-73a0-46be-a76d-ef851a51ef7d`).
- 설치 뒤 게임 확인 목록(6절): 「v19.1이후확인」 세션에 넘긴다.

## 설치와 자료의 자리 (2026-12-28)

- v18.8.7-local774에 설치됨(메인 `5141f3ea`, 미서명, 실게임 미확인). 3절 1~4번은 끝났고 5번(스레드)은 첫 게임 판의 기록을 기다린다.
- 작업 폴더 `wt_troops`와 `wt_sekibune`은 지웠다. 앞으로 `-Motion`에 줄 폴더는 `C:\SAN14Dev\작업폴더_보관_20261228\troops\build\duel_motion`이다. `sekibune` 쪽의 같은 이름 폴더는 부대 모형이 없는 옛것이다.
