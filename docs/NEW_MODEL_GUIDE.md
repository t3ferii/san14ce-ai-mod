# 새 3D 모형 안내서 — 만들고, 게임에 넣고, 검사하는 순서

지도에 나오는 새 모형을 만드는 세션이 **설계 전에** 읽는 한 장이다(2026-12-26, 임진왜란 배 네 척 ships1226을 만든 뒤에 씀). 판옥선·거북선·안택선·세키부네가 이 길로 게임에 들어갔고, 사용자가 게임에서 「응 좋아. 잘된거같아」라고 확인했다.

- 원작 자료의 사실(G1M 정점, 물체의 이어짐): 대도서관 `San14Library/docs/orig/data_formats_archives.md` 「배 모형 자료」 절, `flow_graphics_engine.md` 4-1절과 7절.
- 원작 함수: [NATIVE_FUNCTIONS](NATIVE_FUNCTIONS.md) 「수군 진형과 배」. 편집기의 동작: [SCENARIO_EDITOR](SCENARIO_EDITOR.md) 8절, 자세한 경과는 [기록](../development/archive/docs_20261227/SCENARIO_EDITOR.md) 「수군 진형과 배」.
- 실패에서 배운 것: [MOD_DEV_LESSONS](MOD_DEV_LESSONS.md)에서 `ships1226`을 Grep한다.

## 0. 먼저 정할 것

| 하려는 일 | 지금 되는 것 | 새로 해야 하는 것 |
|---|---|---|
| 이미 있는 새 배의 모양·질감만 고친다 | 다 있다. 3절 → 4절 → 6절 → 7절 | 없음. DLL도 묶음 크기 숫자만 확인한다 |
| 새 배를 한 척 더한다 | 모형·질감·동작·묶기 | 원작의 빈 번호는 필요 없다. 부대는 원작 번호(11·12·13)를 그대로 갖고, 우리 표가 그 자리의 배를 바꿔 답한다(`development/archive/docs_20261227/SCENARIO_EDITOR.md` 「진형 바꿔 읽기」, 2026-12-26). 새 번호를 부대나 원작 진형표에 적지 않는다. 다만 지금 코드의 새 배는 15~18 네 척으로 정해져 있다. 다섯째 배는 `scenario_ship_rules.h`의 배 목록, 그림 번호, 모형 묶음에 한 줄씩 더해야 한다. **해 본 적 없음** |
| 배가 아닌 모형(병기, 깃발, 건물) | 자료를 읽고 묶는 도구, 풀을 늘리는 훅 | 본으로 삼을 원작 모형을 고르고 `g1m_ship.py`의 쓰는 쪽을 그 모형에 맞춘다(5-3절). **게임에서 해 본 적 없음** |
| 사람(무장) 모형 | 읽기만 | 뼈 약 120개와 천 물리(`COLL`·`NUNO`·`NUNV`)가 있다. 이 도구로는 못 만든다 |

사용자가 요청한 배의 크기와 모양은 그대로 지킨다. 지금 값은 2절의 표다.

## 1. 전체 길

```
tools/ships/model/*.py        배를 코드로 조립한다 (Blender)
  │  make_textures.py         되풀이 질감 (나무, 단청, 귀갑, 기와 …)
  ▼
tools/ships/bake.py           재질 14~17개를 그림 한 벌로 굽는다 (Blender)
  │                           → tools/ships/data/<이름>.npz, _c.png, _n.png
  ▼
tools/ships/check_ship.py     게임 파일로 만들고 되읽어 검사한다
  ▼
tools/motion/duelbind.py      일기토 동작 묶음과 한 묶음으로 만든다 (shipbind.py · g1m_ship.py를 부른다)
  │                           → build/duel_motion/ : ship_models.bin, ship_textures.bin, duel_motion*.bin, .json
  ▼
local_install.ps1 -Motion     게임 0002의 색인에 항목을 더하고 우리 뱅크 bin30을 놓는다
  ▼
SAN14_ScenarioEditor.dll      모형 풀을 늘리고, 부대마다 맞는 모형을 고른다
```

**원작 뱅크 파일은 고치지 않는다.** 우리 뱅크를 더하고 색인만 바꾼다. 방법은 색인마다 다르다(배 네 척과 일기토 동작을 합친 지금 묶음의 수).

| 색인 | 바꾸는 항목 | 더하는 항목 | 내용 |
|---|---|---|---|
| `KIDSSystemResource` | 5 | 0 | 물체. 원작 묶음 파일의 복사본에 새 물체를 더하고, 있던 항목을 복사본으로 돌린다 |
| `RRPreview` | 0 | 20 | 동작(배 12, 일기토 8) |
| `CharacterEditor` | 0 | 8 | G1M과 질감 표 |
| `MaterialEditor` | 0 | 8 | 질감 |

해제하면 색인은 원본 바이트로 돌아가고 우리 뱅크는 지워진다. 다른 자료 파일까지 건드리려면 먼저 역제안을 한다(메모리 `game-data-index-edit-ok-if-restored`).

### 파일이 있는 곳

| 자리 | 내용 |
|---|---|
| `tools/ships/model/` | **모형 소스의 원본.** 여기서 고친다 |
| `C:\SAN14Dev\임진왜란_배모델\` | 저장소 밖. 원작 배 셋(`원작참고\ship_b` 주가, `ship_a` 몽충, `ship_c` 누선), `질감\`, 전달용 GLB와 `.blend`, 방향 검사 스크립트, 진형 그림 프롬프트, 조사 기록 |
| `C:\SAN14Dev\작업폴더_보관_20261225\AI_TacticsMod_wt_motion\build\motion\` | 원작 무장·말·병기·망루·깃발의 GLB와 `.blend`, 목록은 `blender\목록.md` |

- `ship_lib.py`는 질감을 `C:\SAN14Dev\임진왜란_배모델\질감`에서 읽는다. 다른 자리를 쓰려면 환경 변수 `SHIP_ROOT`를 준다. **이 폴더를 지우면 굽지 못한다.** `make_textures.py`로 다시 만들 수 있다.
- 폴더 안 `scripts\`의 배 파일은 사본이다. 모양을 고치면 `panokseon.py`와 `atakebune.py`만 복사한다. **`ship_lib.py`는 덮어쓰지 않는다.** 두 곳의 `ROOT` 줄이 다르다. 저장소 판을 그대로 덮으면 질감을 못 찾는다. 이 파일을 고쳤으면 `ROOT` 줄은 두고 나머지만 옮긴다. 그 폴더에만 있는 것은 `direction_check.py`, `hole_find.py`, `build_all.py`, `views.py`, `direction_sheet.py`, `check_glb.py`다.
- 원작에서 꺼낸 모형·그림은 저장소에 넣지 않고 공개하지 않는다.

## 2. 모양 정하기

- **원작 배는 배마다 모형이 하나다.** 방향별 모형도, 거리별 모형도 없다. 게임이 모형을 돌린다. 그래서 하나를 앞·뒤·양옆·위에서 모두 채운다.
- 지도에서는 작게, 비스듬히 위에서 본다. **세부보다 윤곽이 먼저다.** 첫 판은 가까이서는 좋았지만 사용자가 「지도에서 시인성이 조금 떨어진다」고 했다. 높이와 폭을 크게 바꾸자 갈렸다. 처음부터 원작 배와 나란히, 지도 크기로 줄여 그려서 견준다. **원작 배는 질감까지 입혀서 견준다.** 점토 색으로만 견준 첫 세키부네는 갈색 선체와 갈색 갑판이 몽충·주가와 같아서 게임에서 구분되지 않았다(ships1227-1). 돛은 옆에서 얇은 선이 되므로, 옆에서 보이는 표시(깃발 줄, 선체 색)를 따로 둔다.
- 크기(m, 게임 단위는 cm). 높이는 물 위의 꼭대기이고, 물 아래로 0.23~0.32 m가 더 있다.

| 배 | 길이 | 폭(노까지) | 높이 | 노 | 삼각형 |
|---|---|---|---|---|---|
| 누선(원작) | 8.1 | 6.1~6.2 | 2.2 | 18 | 1,154 |
| 판옥선 | 9.5 | 5.7(대포까지) | 6.8 | 16 | 1,916 |
| 거북선 | 9.9 | 7.5 | 4.9 | 14 | 1,827 |
| 안택선 | 9.8 | 5.3 | 5.7 | 28 | 1,542 |
| 세키부네 | 9.5 | 5.1 | 5.7 | 24 | 1,483 |

- 2026-12-27에 네 척을 키웠다(사용자 「지금 너무 쪼그매」, ships1227-2). 배율은 `PANOK`·`TURTLE`·`ATAKE`·`SEKI`(폭, 길이, 높이)에 있다. **지도 한 칸의 폭은 8.1 m다.** 그래서 길이는 10 m 안쪽으로 두고 폭과 높이를 키웠다.
- 네 척은 색으로도 갈린다: 판옥선 = 단청·회색 기와·청동 대포, 안택선 = 검은 배·흰 성루·금 용마루, 거북선 = 둥근 돔, 세키부네 = 붉은 옻칠·문장 돛.
- 판옥선과 안택선은 갑판과 지붕 꼭대기의 높이가 같다(`panokseon.py`의 `DECK, RIDGE`). 사용자가 정한 값이다.
- 원작 배 셋은 1,154~1,483 삼각형이다. 부대가 많이 나오므로 2,000 안쪽으로 둔다. 배 넷의 파일은 모두 약 4.2 MB이고, 거의 다 질감이다(한 척에 1024×1024 두 장).

## 3. Blender로 만들기

- 배는 코드로 조립한다(`ship_lib.Ship`: `hull` 선체, `wall` 벽, `roof` 지붕, `tube`, `beam`, `cannon`, `flag`, `sail`, `oar`). 값을 고쳐 다시 만들 수 있고, 다른 배와 높이를 맞추기 쉽다.
- 축: Blender에서 **뱃머리 = -Y, 위 = +Z, 물 높이 = z 0**, 단위 m. 굽기가 게임 축(위 = +Y, 뱃머리 = +Z, cm)으로 바꾼다.
- 면은 한쪽만 보인다. 천과 얇은 판은 `both`로 앞뒤 두 장을 만든다.
- **되도록 좌우를 거울처럼 만든다.** 거울인 면은 그림 자리를 함께 써서 질감이 선명해진다. 글자가 있는 천(`flag`, `nobori`, `sail`, `curtain`으로 시작하는 재질)은 글자가 뒤집히지 않게 따로 굽는다.
- 노는 `oar`로만 만든다. 노마다 뿌리 자리와 쪽이 기록되고, 뒤 단계가 이것으로 뼈를 정한다.
- **빈틈 검사:** `scripts\direction_check.py`가 원작 셋과 새 배를 같은 12방향에서 잰다. 어떤 방향에서 면의 뒤쪽이 먼저 보이는 비율이다. 원작은 0~0.3%다. 새 배는 0.2% 이하로 맞춘다. 첫 판은 1.7%까지 나왔다. 자리는 `hole_find.py`가 찾는다.
- **검사는 저장소 소스가 아니라 `모델\`의 GLB를 잰다.** 그래서 순서를 지킨다. 건너뛰면 옛 모형을 재고 통과한다.
  1. `tools/ships/model/`의 소스를 고친다.
  2. `scripts\`로 옮긴다(1절의 `ship_lib.py` 주의).
  3. `build_all.py`로 GLB를 다시 만든다.
  4. `direction_check.py -- <결과 json>`으로 잰다.
  5. 통과하면 4절의 굽기로 간다.
- 두 스크립트는 화면 없는 Blender로 `C:\SAN14Dev\임진왜란_배모델`에서 돌린다(`blender.exe -b --factory-startup --python scripts/build_all.py`).

## 4. 굽기

```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -t 4 --python-exit-code 1 --python tools/ships/bake.py -- panok
```

- 이름: `panok`, `turtle`, `atake`, `seki`. 이름을 빼면 넷을 모두 굽는다(처음에 44초 걸렸다).
- 나오는 것: 색 그림, 노멀 그림(녹색 = 위), 모형 자료 `npz`.
- 사용자의 Blender(MCP로 이어진 창)를 쓰지 않는다. 화면 없는 새 Blender로 굽는다. 사용자가 게임 중이면 우선순위를 Idle로, 코어를 2개로 낮춘다.

## 5. 게임 파일 만들기 (`g1m_ship.py`)

### 5-1. 방법

처음부터 쓰지 않는다. **원작 누선 G1M을 본으로 삼아 정점, 번호, 조각마다의 개수, 경계 상자만 바꾼다.** 재질, 셰이더 잇기, 뼈대는 누선 바이트 그대로다. 그래서 조각 21개와 재질 3개의 수를 지켜야 한다. 그림은 세 재질이 같은 한 벌을 쓴다.

### 5-2. 틀리기 쉬운 곳

- 접선 칸에는 접선이 아니라 **그림의 위쪽**이 들어 있다. 부호 × 외적(법선, 접선 칸) = 그림 왼쪽이다.
- 정점의 뼈 번호는 뼈가 아니라 **뼈 묶음의 칸 × 3**이다. 칸 안의 첫 값이 역행렬 번호, 셋째 값이 뼈 번호다. 둘은 다르다.
- 노 뼈 4번과 12번은 묶을 때 돌아가 있고, 쉬는 동작이 그 돌림을 없앤다. 그래서 노의 정점은 쉬는 동작 첫 프레임에서 거꾸로 계산해 적는다.
- 동작이 뼈의 **자리까지** 정한다. 노 뿌리가 누선과 다르면, 자리 줄만 옮긴 동작 셋(쉬기, 나아가기, 가라앉기)을 배마다 새로 만들어야 한다.
- 노 뼈는 한쪽에 9개다. 노가 더 많으면 이웃한 둘이 한 뼈를 쓴다.
- 번호는 16비트다. 조각 하나의 정점은 65,535개까지다.

### 5-3. 다른 원작 모형을 본으로 삼을 때

`g1m_ship.py`의 `VERT`(정점 56바이트)와 `write`(조각 21개)는 **누선 전용이다.** 원작 물체 모형 55개를 모두 읽어 보니 정점 폭이 32~120바이트로 여러 가지다. 몽충과 주가도 48·52바이트라 그대로는 안 맞는다. 순서:

1. `chunks` → `sections`로 `G1MG`를 연다. 이 두 함수는 모형 55개에서 모두 된다.
2. `0x10005`(정점 차림표)를 읽어 칸의 자리와 뜻을 안다. 읽는 법은 대도서관 「배 모형 자료」 절에 있다.
3. `COLL`·`NUNO`·`NUNV`가 있으면 천 물리가 있는 모형이다. 피한다.
4. 새 정점 형식과 조각 수에 맞게 쓰는 함수를 만든다.
5. **원작을 그대로 읽고 다시 써서 바이트가 같은지 먼저 본다.** `check_ship.py`의 `same_roundtrip`이 하는 일이다.

### 5-4. 검사

```powershell
uv run --no-project --with numpy --with pillow python -X utf8 tools/ships/check_ship.py
```

네 척 모두 `OK`여야 한다(약 15초). 보는 것: 누선 왕복이 같은가, 되읽은 모양이 같은가(차이 1.5 미만), 면이 바깥을 보는가(98.5% 넘게), 노 뿌리가 뱃전에서 12 cm 넘게 미끄러지지 않는가, 압축한 그림의 오차가 9 미만인가.

## 6. 묶기

```powershell
uv run --no-project --with numpy --with pillow python -X utf8 tools/motion/duelbind.py --out build/duel_motion
```

```powershell
uv run --no-project --with numpy --with pillow python -X utf8 tools/ships/check_ship.py --bind build/duel_motion
```

- 둘째 명령은 게임처럼 따라간다: 동작 묶음 번호 → 물체 → 모형 묶음 → G1M, 질감, 동작.
- 배 한 척에 더해지는 것: 동작 묶음, 물체, 모형 묶음, 질감 표 물체 하나씩, 질감 물체 둘, 동작 마디 셋과 동작 항목 셋. 파일로는 G1M, KTID, G1T 둘, G2A 셋.
- 배와 일기토 동작은 파일 `2082AD97`을 함께 고친다. 그래서 **묶음은 하나다.** 따로 만들면 나중 것이 앞의 것을 지운다.
- 새 번호는 이름표(`ship:<이름>:<종류>`)의 crc32다. 이름을 바꾸지 않으면 번호도 같다.
- **손으로 맞출 숫자:** `src/scenario_ship_rules.h`의 `ship_sets()`, `ship_g1m()`, `ShipSetsRecord`와 `src/duel_manual_script.h`의 `kBindRecord`.
  - 모양과 질감만 고치면 넷 다 그대로다.
  - 배를 더하거나 빼면 `2082AD97`의 크기가 바뀐다. 두 `Record`를 모두 고친다.
  - `duelbind.py`는 `kBindRecord`만 견준다. **배 번호와 `ShipSetsRecord`가 틀린 것은 잡아 주지 않는다.** `scenario_ship_rules.h`의 주석은 `--check`가 견준다고 하지만 틀렸다. `duel_motion.json`의 `ships`와 `set_record`를 눈으로 견준다. 틀리면 오류 없이 누선 모습으로 보인다.
- 예전에 설치한 묶음은 `accept_entries`로 이어받는다. 그래서 새 묶음이 옛 묶음을 바꿔 넣을 수 있다. 다른 작업 폴더에서 처음 만들 때도 게임 폴더의 `duel_motion.json`을 읽으므로 그대로 된다.
- 배 이름은 네 곳에 같은 순서로 있다: `bake.py`의 `SHIPS`, `shipbind.py`의 `SHIPS`, `marks.py`의 `NAMES`, `scenario_ship_rules.h`의 `new_ship_row`.

## 7. 설치와 해제

- `tools/local_install.ps1`에 `-Motion build\duel_motion`을 더한다. 나머지는 [SESSION_RULES](SESSION_RULES.md) 5절 그대로다. 묶음을 바꾸지 않은 설치에서는 빼도 된다. 있던 묶음이 남는다.
- `CharacterEditor`와 `MaterialEditor` 묶음은 「있으면 좋은 것」이다. 다른 모드가 그 색인을 바꿔 두었으면 배만 빠지고 일기토 동작은 들어간다. 이때 새 배는 누선 모습이다.
- `KIDSSystemResource`의 다섯 항목을 게임 패치나 다른 모드가 바꾸었거나, `KIDSSystemResource`·`RRPreview`의 뱅크 `bin30`을 다른 것이 쓰고 있으면 **묶음 전체가 들어가지 않는다.** 배도, 일기토 동작도 빠진다.
- 되돌리기 시험: `tests/verify_layout_restore.ps1`. 색인이 원본 바이트로 돌아가야 한다.

## 8. DLL이 하는 일

원작은 모형 번호 97개마다 물체를 정해진 수만큼 미리 만들어 둔다(풀). 배는 50개씩이다. 표를 98줄로 늘리지 않고 **누선의 풀을 넓혀 새 자리에 새 배를 넣는다.** 모두 `src/scenario_editor_ship_models.inl`에 있다.

1. 풀을 만들 때(`1C4230`) 9번의 수를 50 → 250으로 늘린다.
2. 자리를 채울 때(`1C4F70`) 늘린 자리에는 새 배의 동작 묶음 번호를 준다.
3. 부대가 모형을 집을 때(`1CA380` → `1C7390`) 그 부대의 배에 맞는 자리를 고른다. 새 배의 모형 번호는 `61h`~`64h`다.
4. 자료가 없거나, 읽지 못했거나, 50개를 다 썼으면 누선을 준다.

`1C4230`과 `1C7390`은 새 관문도 쓰는 훅이다. 소유자는 `native_base_create.inl` 하나다. 같은 자리에 훅을 또 걸지 말고 그 안에서 부른다.

## 9. 진형 그림 (부대 깃발, 부대 정보)

모형과 다른 길이다. 모형만 넣으면 깃발에는 누선 그림이 나온다.

1. 프롬프트는 `C:\SAN14Dev\임진왜란_배모델\진형그림\프롬프트.txt`에 있다. 원작 그림(모양 본)과 새 모형의 옆모습을 함께 준다. 검은 바탕에 흰 윤곽, 2×2 한 장이다. 그림 만들기와 내려받기는 사용자가 한다.
2. 받은 그림을 `marks.py`에 준다. 48×48과 검은 테두리 24×24를 만들고 `src/ship_marks_data.inl`을 쓴다.

```powershell
uv run --no-project --with numpy --with pillow --with scipy python -X utf8 tools/ships/marks.py "C:\SAN14Dev\임진왜란_배모델\진형그림\받은그림_네척.webp"
```

3. 게임에서는 그림 번호를 묻는 자리(`8AB6B0`, `8AB5E0`)가 우리 번호를 주고, 그림을 찾는 자리(`8AAFC0`)가 우리 텍스처를 준다. 원작 그림판은 고치지 않는다. 검사는 `tests/ship_marks_fixture.cpp`다.

## 10. 게임에서 확인하기

로그(`SAN14_AITactics.log`)에서 볼 줄:

| 줄 | 뜻 |
|---|---|
| `scenario_editor_ship_archives` | 둘째 값 3 = 배와 부대 모형이 모두 있다, 1 = 배만, 0 = 없다. 0이나 1이면 하나가 빠졌거나 6절의 숫자가 틀렸다 |
| `scenario_editor_ship_places army=946` | 풀이 늘었다(배만이면 250) |
| `scenario_editor_models_filled` | 준비에 걸린 시간과 그때의 메모리. `tools/watch_game.py`가 풀어서 적는다 |
| `scenario_editor_troop_shown` | 땅의 부대가 우리 모형으로 보였다 |
| `scenario_editor_ship_loaded`, `_filled` | 배(`army` 0~3 = 판옥·거북·안택·세키부네)의 첫 모형, 50개 모두를 읽었다 |
| `scenario_editor_ship_missing` | 그 배를 읽지 못했다. 누선으로 보인다 |
| `scenario_editor_ship_taken`, `_none_left` | 부대가 새 모형을 가져갔다, 50개를 다 썼다 |

사용자에게는 눈으로만 알 수 있는 것만 부탁한다: 지도에서 원작 배와 구별되는가, 깃발 그림이 맞는가, 노가 뱃전에 붙어 움직이는가.

## 11. 새 파일을 더하면

`tools/`에 도구나 자료를 더하면 `development/feature_deps_policy.json`에도 적는다. 빠지면 `feature-deps` 검사가 설치를 막는다. 소스와 검사 파일은 `development/features.json`에 적고 manifest와 MODULES를 다시 만든다.

## 12. 아직 모르는 것

- 육지 부대 모형(13절)이 게임에서 보이는 모습. 모의 검사와 원작 기계어 대조까지만 했다.
- 모형 896개를 더 만드는 시간과 메모리. 게임에서 재지 않았다. 기록 `scenario_editor_models_filled`가 알려 준다.
- 안택선과 세키부네가 물 위에서 움직이는 모습. 로그에서는 모형을 읽은 것까지만 확인했다. 판옥선과 거북선은 물 위에 나왔다.
- 가라앉는 동작이 게임에서 보이는 모습. 자료 검사에서도 노 뿌리는 쉬기와 나아가기만 잰다.

## 13. 육지 부대 (2026-12-27, troops1227)

배와 같은 길이다. 다른 점만 적는다. 설치 전에 남은 일과 게임 확인 목록은 [인계 문서](TROOP_MODEL_HANDOFF.md)에 있다.

- 자료: `tools/troops/data/`(모형과 동작 npz, 그림 png). 만드는 스크립트는 `tools/troops/unit_*.py`, `man.py`, `horse.py`, `beast.py`. 게임 파일은 `troopbind.py`가 만들고 `duelbind.py`가 함께 묶는다. 뱅크는 `bin31`이다.
- 모양의 순서는 네 곳이 같다: `troopbind.py`의 `UNITS`, `src/scenario_troop_rules.h`의 표, `thumbs.py`, `tools/watch_game.py`의 `SHAPES`. 저장된 시나리오에 번호가 남으므로 **새 모양은 끝에만 더한다.** 순서를 바꾸거나 빼지 않는다.
- 모양을 더하면 `TroopShapes`, 편집기의 `ActShapeLast`, 두 `Record`(6절), 작은 그림을 함께 고친다. 앞의 둘은 `static_assert`가 견준다.
- 원작에는 땅의 부대를 모형 하나로 보이는 상태가 없다. 그래서 배의 상태(1)를 빌리고, 배로 여기는 다섯 자리를 `src/scenario_editor_troop_hooks.inl`에서 바꾼다. 자리는 [NATIVE_FUNCTIONS](NATIVE_FUNCTIONS.md)에 있다.
- **`G1MS`의 뼈 번호 표 뒤에는 마지막 뼈 번호(뼈 수 - 1)를 적는다.** 0이면 모형이 안 보이고 화면이 깜빡인다(local777, 2026-12-28). `check_g1m.py`와 `check_bind.py`가 본다.
- 새 모양 하나를 더하는 순서(2026-12-28, 조선 기마 셋): 모형을 `data/`에 넣기 → `UNITS` 끝에 더하기 → `duelbind.py --force`가 찍는 번호와 두 `Record`를 소스에 적기 → `thumbs.py -- <폴더> <이름>`으로 그 모형만 찍기 → `thumbs.py <폴더>` → `form_marks.py --add`(있던 그림은 그대로) → `duelbind.py --check`.
- 모양마다 24개를 준비한다(`TroopModels`). 다 쓰면 그 부대는 원작 병사로 보이고, 10초 뒤 다시 살핀다.
- 화살, 신기전, 포탄은 모형의 공격 동작에 있다(사용자 2026-12-27 「투사체 모델에 만든거없애지마 지금좋다」). 이런 모양은 표의 `shoots`가 1이고 원작 화살 그림을 끈다.
- 검사: `check_bind.py`(게임 파일 되읽기), `tests/troop_look_fixture.cpp`(풀과 겉모습), `tests/base_create_hooks_part.h`(풀의 크기), 편집기 화면 `form_shape_*`.

```powershell
uv run --no-project --with numpy --with pillow python -X utf8 tools/troops/check_bind.py --bind build/duel_motion
```
