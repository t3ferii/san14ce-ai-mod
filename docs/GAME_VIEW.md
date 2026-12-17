# 게임 데이터 읽기 창 (game_view, 2026-12-12 시제품)

목표: 기능 코드가 무장·도시·세계 데이터를 오프셋 숫자로 직접 읽지 않고, 필드마다 하나뿐인 이름 붙은 접근 함수를 거치게 한다.
접근 함수의 오프셋은 San14 Grand Library(`docs/orig/structs.json`)의 확인된 구조체 표에서 생성한다. 지금은 우리 DLL 안에서만 쓰고,
두 번째 사용처(다른 DLL·다른 모더)가 생기면 같은 함수를 Host 서비스 계약으로 내보낸다(전체 계획서 "API 준비 구조" 절).

## 파일

| 파일 | 역할 |
|---|---|
| `development/game_view.json` | 노출할 조회표·필드 허용 목록. 여기 있는 것만 생성된다 |
| `development/grand_library/structs_extract.json` | 도서관 한 커밋에서 뽑은 구조체 사본(WORLD·PERSON·CITY). 손으로 고치지 않는다 |
| `development/grand_library/lock.json` | 그 커밋, 도서관 파일과 사본의 sha256 |
| `tools/gen_game_view.py` | 생성기. `--check`, `--selftest`, `--refresh --library <도서관 체크아웃> [--commit <sha>]` |
| `src/game_view.h` | 생성물. `native_core.inl`이 포함한다 |
| `tests/game_view_fixture.cpp` | 동치 검사: 접근 함수마다 바꾼 원래 읽기(`word`·`dword`·`p[off]`·`table()`)와 같은 값을 읽는지 |

경로 `game-view`(`tools/build_game_view_fixture.ps1`): 생성기 자체 검사 → 헤더 재생성 비교 → 동치 검사 빌드·실행. 게임 EXE가 필요 없다.
`gen_game_view.py --check`(1초 미만, 컴파일 없음)는 늘 도는 `module-manifests` 경로에도 들어 있어서, 입력 JSON만 바꿔도 헤더가 어긋나면 바로 멈춘다.

## 생성 규칙 (생성기가 검사한다)

1. 도서관 conf가 정확히 `확정`, `확정(코드)`, `확정(덤프)`인 필드만 나온다. `추정`, `미해결`, 섞인 값(`확정(위치)/추정(의미)`)은 나오지 않는다.
2. 도서관 충돌 메모가 그 필드의 바이트 중 하나라도 가리키면(`+0x92`처럼 안쪽 바이트, `0xA1`처럼 `+` 없이 쓴 것 포함) `conflict_ack`에 이유를 써야 생성된다. WORLD 조회표도 같다.
3. 한 필드는 오프셋 하나, 폭 하나. 범위(`+0xEC..+0xF0`)는 원소 수·크기와 맞아야 한다.
4. 모든 필드와 조회표는 `expect_off`로 오프셋을 고정한다. 도서관 갱신으로 값이 바뀌면 생성이 멈춘다. 빠뜨려도 멈춘다.
5. 조회표는 WORLD의 확정된 포인터 표만 쓴다. 도서관이 id 범위를 적어 두었으면(`도시 id 0~0x33`) `last`가 같아야 한다.
6. 도서관 표기 `utf16[N]`의 N은 바이트 수다. utf16 필드는 `chars`(글자 수)를 적어야 하고 `chars*2 == N`이어야 한다. 성(surname)은 7글자다(`scenario_editor_ui.inl`의 `wide_name(p+PersonSurname,7)`).
7. `game_view.json`에 모르는 키가 있으면 멈춘다(`expect_of` 같은 오타가 고정을 조용히 버리지 않게).
8. 도서관 문구를 주석에 넣을 때 백슬래시·줄바꿈·제어 문자를 지운다(줄 끝 `\`가 다음 줄을 주석으로 먹지 않게).

## 스레드 계약

- 게임 스레드 훅 안에서만 부른다.
- 불러오기 훅 안에서는 조회하지 않는다. `+0x158` 표는 불러오기 훅 뒤에야 채워져서, 그 안에서는 빈 포인터나 해제된 포인터가 나올 수 있다.
- 다른 스레드(세력 AI 작업 스레드, Present, WndProc)는 게임 스레드에서 만든 사본만 쓴다(도서관 `docs/orig/modder/calling.md`, MOD_DEV_LESSONS I).
- 접근 함수는 읽기만 하고 게임 함수를 부르지 않는다. 객체가 살아 있는지는 지금처럼 호출하는 쪽이 판단한다.
- 조회 함수는 `table()`과 같은 쓰기 가능 포인터 형을 돌려준다. 호출 지점을 캐스트 없이 그대로 바꾸기 위해서이고, game_view 자신은 쓰지 않는다.

## 필드 추가 순서

1. 코드에서 실제로 읽는 필드인지 확인한다(쓰이지 않는 필드는 넣지 않는다).
2. `development/game_view.json`에 넣고 `python tools/gen_game_view.py`.
3. `tests/game_view_fixture.cpp`에 원래 읽기와 비교하는 줄을 넣는다.
4. 호출 지점을 바꿀 때는 한 커밋에 한 종류만 바꾸고, 동치 검사와 그 기능의 원래 검사를 함께 돌린다.
   첫 패치의 세 종류(무장 찾기 1곳, 부상 등급 4곳, 로그의 게임ID 1곳)도 적용할 때 세 커밋으로 나눈다.
5. 옮기기 전과 후에 `feature_fingerprint.py compare --same-code`로 같은 코드를 만드는지 본다.

## 옮길 때 주의할 자리

- 금(gold): 도서관은 u32인데 `native_ambush.inl`은 `int&`로 읽어 `gold<kCost`로 비교한다. 그 자리를 `city::gold`로 바꾸면 음수 값에서 결과가 달라지므로, 옮길 때는 `static_cast<int>(game_view::city::gold(c))`로 부호를 지킨다.
- 도시 범위: `city_by_id`는 도시 0..0x33까지다. 우리 코드에는 같은 표에서 관문까지 읽는 `table(0xDD38,base,61)`이 있으므로, 그런 자리는 `city_by_id`로 바꾸지 않는다(필요하면 관문용 조회를 따로 만든다).

## 도서관 갱신

`python tools/gen_game_view.py --refresh --library <san14-grand-library 체크아웃> --commit <sha>`는 그 커밋의 파일을
`git show <sha>:docs/orig/structs.json`으로 읽는다(작업 트리가 아니라 커밋). git이 실패하면 멈춘다. 도서관의 스크립트는 실행하지 않는다.
사본과 lock이 바뀌고 헤더를 다시 만든다. 바뀐 필드가 있으면 `expect_off`·동치 검사가 멈춰 알려 준다.
도서관 `docs/`는 CC BY 4.0(San14 Grand Library contributors, https://creativecommons.org/licenses/by/4.0/)이다.
사본 `_source`와 생성 헤더 머리에 기여자·저장소·라이선스 링크·수정 사실을 적는다. `THIRD_PARTY.md`는 공개 저장소 전용 파일(`docs/PUBLISH.md`)이라 이 저장소에는 없으니, 공개 배포 때 거기에 아래 줄을 더한다.

> - `development/grand_library/structs_extract.json`과 그것으로 생성한 `src/game_view.h`의 오프셋·설명은 San14 Grand Library(https://github.com/t3ferii/san14-grand-library, San14 Grand Library contributors)의 `docs/orig/structs.json`에서 가져왔다. 원본 `docs/`는 CC BY 4.0(https://creativecommons.org/licenses/by/4.0/)이다. 우리 쪽은 필요한 구조체만 남기고 형식을 바꿨다(수정본). 가져온 커밋은 `development/grand_library/lock.json`에 있다.

## 아직 하지 않은 것

- 원작 함수 호출 감싸기(쓰기 API). 도서관 `docs/orig/modder/calling.md` 규칙(같은 호출 모양, 사전 호출, 게임 스레드)을 사람이 확인한 함수만 넣는다.
- 나머지 호출 지점 이전(무장 찾기 `table(0x158,id,6000)` 류 약 140곳). 기능별로 나누어 옮긴다.
