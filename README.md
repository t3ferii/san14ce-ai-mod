# 삼14CE AI교정 모드

삼국지14 PK **한국어 Complete Edition(CE) 64비트**용 모드입니다. 길어지는 「전략중」 대기를 줄이고, 컴퓨터의 전쟁 운영과 손이 많이 가는 등용·내정을 손봤습니다. 설치 관리자에서 원하는 기능만 골라 켭니다.

**[최신판 다운로드](https://github.com/t3ferii/san14ce-ai-mod/releases/latest)** · [소개 홈페이지·영상](https://t3ferii.github.io/san14ce-ai-mod/) · [전체 기능과 설정](docs/FEATURE_SWITCHES.md) · [전체 변경 이력](docs/CHANGES_ALL.md)

## 받기와 설치

### 1단계: 설치 파일 내려받기

받을 파일은 **`SAN14_AI_v19.3_integrated.zip` 하나**입니다. 판이 바뀌면 `v19.3` 숫자만 바뀌고, 이름은 늘 `_integrated.zip`으로 끝납니다.

1. 이 저장소 첫 화면 오른쪽 **Releases** 아래에서 초록색 **Latest** 표시가 붙은 최신판을 누르세요. 바로 가려면 [최신판 다운로드](https://github.com/t3ferii/san14ce-ai-mod/releases/latest)를 누르세요.

   ![저장소 첫 화면 오른쪽 Releases에서 Latest 표시가 붙은 최신판 누르기](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EB%8B%A4%EC%9A%B4%EB%A1%9C%EB%93%9C1_%EC%B5%9C%EC%8B%A0%EB%A6%B4%EB%A6%AC%EC%8A%A4.png)

2. 열린 화면을 아래로 내려 **Assets** 목록에서 **`SAN14_AI_v19.3_integrated.zip`** 파일을 누르세요.

   ![Assets 목록에서 SAN14_AI_v19.3_integrated.zip 하나만 받기](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EB%8B%A4%EC%9A%B4%EB%A1%9C%EB%93%9C2_ZIP%EB%B0%9B%EA%B8%B0.png)

3. **Source code (zip)**, **Source code (tar.gz)** 두 파일은 받지 마세요. 개발자용 소스라서 설치할 수 없습니다. `release_features.json`도 받지 않아도 됩니다.

### 2단계: 설치하기

1. 게임을 끄세요. 받은 ZIP을 **전체 압축 해제**하세요(ZIP을 마우스 오른쪽 단추로 누르고 「압축 풀기」).
2. 압축을 푼 폴더의 `AI모드_설치관리자.exe`를 실행하세요. **게임 폴더 변경**에서 `SAN14CE_KO.exe`가 있는 폴더를 고르세요.
3. 원하는 기능을 고르고 **설치 / 적용**을 누르세요. 그다음 평소처럼 Steam이나 런처로 게임을 시작하세요.

### 설치한 뒤

- **기능 바꾸기**: 설치 관리자에서 기능을 고르고 **설정만 저장**을 누르세요. 그다음 게임을 다시 시작하세요.
- **업데이트**: 새 판이 나오면 설치 관리자 위쪽 버튼이 **● 업데이트가 있어요**로 바뀝니다. 누르면 받아서 설치합니다. 고른 기능은 그대로 남습니다. 문제가 있으면 **버전 되돌리기…** 단추를 눌러 이전 판을 고르세요.
- **원래 게임으로**: **모드 해제 (원본 복구)** 단추를 누르세요. 원본 EXE와 세이브는 바꾸지 않습니다.
- 일반 플레이에서는 **기타(개발용)** 탭을 꺼 두세요.

## 무엇이 달라지나

**원작 그대로, 렉만 줄이고 싶다면 「게임렉제거(성능)」 탭만 켜세요.** 이 탭은 원작의 규칙·AI 판단·수치를 바꾸지 않고, 같은 계산을 더 빨리 끝냅니다. 다른 탭은 필요할 때 하나씩 켜 보세요.

| 분야 | 주요 기능 |
|---|---|
| 기다림 줄이기 | 「전략중」 대기·턴 전환 로딩·「0일」 대기 단축, 경로 탐색·거리 계산 가속, 성 7칸 예상 루트 바로잡기, 빠른 자동저장(모두 「게임 렉 제거」 한 스위치), ×4·×8 배속 버튼 |
| 전쟁 | 컴퓨터 군세 2~7부대 편성, 전투 군세 모드 지휘(지역을 점령하며 진군, 요새·군악대를 지은 뒤 공성, 공성 분견대, 진·요새·군악대만 건설), 컴퓨터 공격성, 중립 방벽 돌파, 장수 전선 배치, 병참선 차단, 사기 회복(군악대), 거점 수복 부대, 조타 장수의 장강 수복, 인접 지역 효과 천천히 채우기(켜는 기능) |
| 군단·내정 | 본성 옆 도시 내정 창(모병·훈련담당 바로 임명·교체), 거점에서 지역담당 바로 임명, 지원·내정 군단 출진 제한, 균형 자동 내정, 자동 담당관 임명 비용 0, 월간 인구 증가 4배, 교역 무장 소재 고정 |
| 장수·인사 | 등용 조언(등용 창의 군사 조언·세작·여러 명 등용), 논공 보상 강화, 명품창고·명품 판(한 화면 수여·해제), 출진 중 명품·관직 수여, 무장 목록 찾기 패널(이름·여러 검색어·능력·내면·관계 조건, 최근 검색어, 연계·개인·내면 탭), 탐색·포상 위임, 3인 의형제, 전법서 다중 습득, 전법 우선순위·출진 기억, 개성 9칸, 능력치 상한 200, 시작 전 군주 변경, 고용무장 편집기(시작 화면에서 개성·확률·능력치 정하기) |
| 정보·연출 | 아군 이동경로·소요일 표시, 여러 부대 이동 클릭 줄이기(초상화 끌어 놓기), 포위점령 도우미, 흰 테두리·출진 소요일 정확히, 예상 피해량, 충성도 숫자, 능력치 경험치, 귀환까지 남은 일수, 담당관 초상화, 개성·전법 툴팁, 컴퓨터 전사 연출, 릴레이 일기토 카메라·타격감, 포획 대사, 명승지·자동점령 연출 단축, 군사의 열흘 보고(배경 스킨 12종) |
| 시나리오 편집기 (맵에디터 탭) | 게임 지도 위에서 성·관문·마을·항구를 세우거나 없애고, 지형·높이·영역·지역·거점(수리 포함)·무장(패널 분리·내면·공로·관계·관직)·관직 효과·세력(색·외교·작위·군단 편제)·개성·전법을 고쳐 새 시나리오로 저장. 새 개성·새 전법·새 무장 만들기(이름·얼굴·목소리·열전·설명·전법 그림, 신무장 1000칸). 명승지·숨은 보물·전법서를 지도에서 끌어 옮기기, 세력·대장마다 배와 진형 바꾸기(판옥선·거북선·안택선·세키부네, 새 육지 진형), 국호·정책·이민족·표시 연도, 진군로 보기, 집중 편집 표, 성·관문까지 옮기는 프리셋. 확대전장 11개는 「자료실」에서 받음, 승리이 님의 커스텀 시나리오 23개(켜는 기능) |
| 따로 켜는 기능 | 조조전 병종·장수 그림과 막기·회심(실험), 건물파괴 지역 전체 피해, [릴레이 일기토](#릴레이-일기토-하는-법-시험-기능)(시험), 숙련 모드 설정2 |

기능별 설명과 기본값은 [전체 기능과 설정](docs/FEATURE_SWITCHES.md)에, 원작과 달라진 동작은 [원작 대비 모드 변경](docs/MOD_CHANGES_VS_ORIGINAL.md)에 있습니다.

## 시나리오 편집기와 시나리오 나누기

땅 타일을 붓으로 칠해 지형을 바꾸고, 무장·세력·외교를 마음대로 고치고, 새 개성·전법·무장을 만들고, 관직과 명품에 개성을 달아 **나만의 시나리오**를 만드세요. 만든 시나리오는 파일 한두 개라서, 모드를 설치한 사람끼리 주고받으면 바로 같이 할 수 있습니다.

**확대전장 11개를 설치 관리자의 「자료실」에서 받습니다**(처음 설치할 때 한꺼번에 받을 수 있습니다): 관도대전, 적벽대전, 반동탁, 1차 북벌, 오장원, 요동정벌, 고구려침공, 삼국가야, 임진왜란, 임진왜란 2(요동·교토까지), 유럽 삼국지. 전장 하나를 지도 전체로 키웠고, 이름난 격전지마다 둘레의 작은 거점을 다투게 했습니다. 바로 해도 되고, 편집기로 열어 고쳐도 됩니다.

시작 화면의 **모드** 버튼에서 **시나리오 편집**을 누르고 시나리오를 고르면, 실제 전략 지도 위에서 편집합니다. 지도에서 마우스 오른쪽 단추를 누르면 그 자리에 성·관문·마을·항구를 세우거나, 있는 거점을 옮기고 없앨 수 있습니다. **시나리오로 저장**을 누르면 원작 시나리오 목록 끝에 새 시나리오가 생깁니다. 원래 시나리오 파일은 바꾸지 않습니다.

- **무장에게 새 개성·전법 주기**: 무장을 누르고 개성이나 전법 칸을 누르세요. 목록 맨 위의 「+ 새 개성 만들어서 주기」로 만들면 그 칸에 바로 들어갑니다.
- **배와 진형 바꾸기**: 「세력 → 배와 수군」에서 주가·몽충·누선 자리에 띄울 배를 고르세요. 「개성」에서 정하면 그 개성을 가진 대장이 언제나 그 배를 이끕니다. 육지 진형은 「진형 → 육지 진형」의 「+ 새 진형」으로 만들고 같은 방법으로 정합니다.
- **보물 옮기기**: 위 막대의 「보물」을 누르고 지도의 이름표를 끌어 옮기세요. 성에 놓으면 그 성의 무장에게 줍니다.

만든 시나리오는 `<게임 폴더>\AI_TacticsMod\시나리오\` 폴더의 `.s14scn` 파일입니다. 새 얼굴이나 전법 그림을 쓰면 같은 이름의 `.s14art` 파일이 하나 더 생깁니다. 이 파일들만 주고받으면 됩니다. 받는 사람의 PC에 그 신무장과 그림이 없어도 똑같이 나옵니다.

1. **보내는 사람**: 「시나리오로 저장」을 누르세요. 그다음 위 폴더의 `.s14scn` 파일을 카페·디스코드·메일 등으로 보내세요. 같은 이름의 `.s14art` 파일이 있으면 함께 보내세요.
2. **받는 사람**: 이 모드 v17.1 이상을 설치하세요(맵에디터 탭 「시나리오 편집기」, 기본 켜짐). 새 성·관문처럼 v18.8에서 생긴 기능을 쓴 시나리오는 v18.8 이상이 필요합니다. v18.10에서 바뀐 지형 편집이나 주인 없는 관문을 쓴 시나리오는 v18.10 이상, 새 개성·전법·무장을 만든 시나리오는 v18.11 이상, v19에서 만든 시나리오는 v19 이상, 새 배나 새 진형을 쓴 시나리오는 v19.2 이상이 필요합니다. 받은 파일을 같은 폴더에 넣으세요. 폴더가 없으면 만드세요. 「새로 시작」의 시나리오 목록 끝에 나옵니다. 게임이 켜져 있었다면 목록을 닫았다가 다시 여세요.

- 받는 사람에게도 원래 시나리오가 있어야 합니다. DLC 시나리오를 고친 파일은 그 DLC가 없으면 보이지 않습니다.
- 한 PC에 89개까지 올릴 수 있습니다(들어 있는 확대전장과 승리이 님의 시나리오를 더한 수). 편집 화면의 「삭제」를 누르면 파일이 `시나리오\삭제됨\` 폴더로 옮겨집니다.
- 이름과 소개문은 메모장으로 `name`, `intro` 줄만 고쳐도 됩니다. UTF-8로 저장하세요.
- 편집한 시나리오의 세이브는 「시나리오 편집기」가 켜져 있어야 지형·영역과 새 거점이 그대로 돌아옵니다.
- 들어 있는 시나리오를 고친 뒤 모드를 업데이트하면, 고친 것은 그대로 남고 새 판이 「새 …」라는 이름으로 따로 생깁니다.
- 시나리오를 다시 고치면 그 시나리오로 하던 세이브도 불러올 때 따라갑니다(v18.4부터). 무장 능력치·개성·전법과 개성·명품·관직의 정의가 대상이고, 소속·병력·외교는 세이브의 것을 씁니다.

## 릴레이 일기토 하는 법 (시험 기능)

내 무장이 나가는 일기토를 **한 합씩 직접 지휘**합니다. 가위바위보처럼 상대의 행동을 읽는 싸움이고, 근처 아군이 난입하면 최대 3:3까지 커집니다.

**켜는 법**: 설치 관리자 「게임성」 탭에서 **릴레이 일기토 (삼11식, 최대 3:3)** 항목을 켜세요. 기본은 꺼져 있습니다. 난입 확률은 같은 줄에서 고르고, 기본은 **100%** 입니다. 끄면 원작 1:1 일기토로 돌아갑니다. 컴퓨터끼리의 일기토는 늘 원작 그대로입니다.

### 다섯 가지 행동

![행동 다섯 가지와 두 칸의 뜻](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%9D%BC%EA%B8%B0%ED%86%A0_%ED%96%89%EB%8F%99.png)

### 무엇이 무엇을 이기나

![일기토 상성표](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%9D%BC%EA%B8%B0%ED%86%A0_%EC%83%81%EC%84%B1%ED%91%9C.png)

| 상대가 이렇게 나올 것 같으면 | 이렇게 받으세요 | 까닭 |
|---|---|---|
| 빠른 공격 | **반격**, 안전하게는 수비 | 피하고 크게 되받아칩니다. 수비는 피해 없이 투지를 얻습니다 |
| 강한 공격 | **빠른 공격** | 힘을 모으는 동안 먼저 찔러 끊습니다 |
| 수비 | **기세**, 체력을 깎고 싶으면 강한 공격 | 수비는 공격하지 않으니 마음 놓고 투지를 모읍니다 |
| 반격 | **강한 공격** | 반격은 빠른 공격만 피합니다. 강한 공격은 그대로 맞습니다 |
| 기세 | **강한 공격**이나 빠른 공격 | 모으는 동안은 막지 못합니다 |

### 투지와 필살기

체력 막대 아래 노란 막대가 **투지**입니다. 맞히거나 막아 내거나 기세로 모으면 찹니다. 같은 편이 함께 쓰고 최대 300입니다.

- **필살기** (투지 100): 상성과 상관없이 맞습니다.
- **급소** (투지 200): 상대를 다치게 할 수 있고, 상대 투지도 100 깎습니다.
- 필살기가 올 것 같으면 **수비**하세요. 피해가 절반으로 줄어듭니다.
- 투지가 차면 단추가 붉어집니다. 누르면 바로 다음 합에 나갑니다.

### 난입·교대·퇴각

- **난입**: 두 칸 안에 있는 같은 세력 무장이 편마다 최대 두 명까지 싸움에 끼어듭니다. 무력이 높은 무장부터 옵니다. 처음부터 나오지는 않고, 합이 쌓이면 사이가 좋은 무장일수록 잘 뛰어듭니다.
- **교대**: 한 판에 한 번, 난입한 동료와 자리를 바꿉니다. 바꾸는 합에는 아무 행동도 못 하니 때를 잘 고르세요.
- **퇴각**: 교대를 쓰고 나면 그 자리가 퇴각으로 바뀝니다. 퇴각하면 일기토는 집니다.

### 얼마나 싸우고, 어떻게 끝나나

- 양쪽을 합쳐 2~3명이면 15합, 4명은 20합, 5명은 25합, 6명은 30합까지 싸웁니다. 그때까지 승부가 안 나면 체력으로 판정합니다. 4명 이상이면 가끔 5합이 더 이어집니다.
- 무력이 높으면 제대로 맞힌 공격이 더 아픕니다. 무력 차이가 크면 약한 쪽은 체력이 조금 깎인 채 시작합니다.
- 전사나 포로는 **필살기나 급소로 쓰러뜨렸을 때만** 나올 수 있습니다. 한 방에 끝나는 원작의 「일격」은 열 번에 한 번꼴로 줄였습니다.
- 싸운 무장은 모두 공적과 경험을 얻습니다. 일기토가 끝나면 체력은 시작할 때보다 많아야 10 줄고, 70 아래로는 내려가지 않습니다.
- **자동**을 누르면 컴퓨터가 대신 골라 줍니다. 오른쪽 아래 원작의 건너뛰기 단추를 누르면 남은 합을 자동과 똑같이(난입·교대·필살기 포함) 한 번에 계산합니다.

## 실제 게임 화면

성능 개선 영상 두 편은 [소개 홈페이지](https://t3ferii.github.io/san14ce-ai-mod/#videos)에서 바로 재생할 수 있습니다.

| 일반 시나리오 | 영웅난무 |
|---|---|
| [![렉 제거 · 일반 시나리오](https://img.youtube.com/vi/nF1PYD4HI1c/hqdefault.jpg)](https://youtu.be/nF1PYD4HI1c) | [![렉 제거 · 영웅난무](https://img.youtube.com/vi/bkl1-_N1kD8/hqdefault.jpg)](https://youtu.be/bkl1-_N1kD8) |

제목을 누르면 화면을 펼쳐 봅니다.

<details>
<summary><strong>조조전 병종·장수 그림</strong> — 필드 부대를 조조전 그림으로 그립니다(조조전 탭, 실험)</summary>

![조조전 병종·장수 그림과 전투 시연](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%A1%B0%EC%A1%B0%EC%A0%84.webp)

</details>

<details>
<summary><strong>조타 요격</strong> — 조타 장수가 장강의 잃은 칸을 되찾고 적 병참을 끊습니다</summary>

![조타 장수가 장강을 수복하는 장면](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%A1%B0%ED%83%80_%EC%9E%A5%EA%B0%95%EC%88%98%EB%B3%B5.png)

</details>

<details>
<summary><strong>군사 제안: 파괴공작·매복기동</strong> — 인접한 성의 건물을 부수거나 적 뒤로 돌아갑니다</summary>

![군사 제안 파괴공작](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EA%B5%B0%EC%82%AC%EC%A0%9C%EC%95%88_%ED%8C%8C%EA%B4%B4%EA%B3%B5%EC%9E%91.png)

![군사 제안 매복기동과 파괴공작](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EA%B5%B0%EC%82%AC%EC%A0%9C%EC%95%88_%EB%A7%A4%EB%B3%B5%EA%B8%B7%EB%8F%99_%ED%8C%8C%EA%B4%B4%EA%B3%B5%EC%9E%91.png)

</details>

<details>
<summary><strong>등용 조언·여러 명 등용</strong> — 군사의 조언을 듣고 여러 대상을 한 번에 등용합니다</summary>

![등용 대상무장 복수 선택](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%9E%90%EB%8F%99%EB%93%B1%EC%9A%A9_%EB%B3%B5%EC%88%98%EC%84%A0%ED%83%9D1.png)

</details>

<details>
<summary><strong>논공 보상 강화</strong> — 무공 1·2단계마다 지휘병력 +3,000명, 3단계에 군주와 상호 친애</summary>

![논공 지휘병력 증가와 군주 상호 친애](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EB%85%BC%EA%B3%B5%20%EC%A7%80%ED%9C%98%EB%B3%91%EB%A0%A5+3000_%EA%B5%B0%EC%A3%BC%EC%83%81%ED%98%B8%EC%B9%9C%EC%95%A0.png)

</details>

<details>
<summary><strong>명품 정리·출진 중 수여</strong> — 겹치는 장비는 창고로, 출진 중인 장수에게도 명품을 줍니다</summary>

![명품 관리와 출진 중 수여](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EB%AA%85%ED%92%88%20%ED%86%B5%EB%AC%B4%EC%A7%80%EC%A0%95%EB%A7%A4%201%EA%B0%9C%EC%94%A9%EB%A7%8C_%EC%B6%9C%EC%A7%84%EC%A4%91%EC%88%98%EC%97%AC.png)

</details>

<details>
<summary><strong>출진 중 관직 수여</strong> — 출진 중에도 지휘병력 한도를 지키거나 늘리는 관직을 줍니다</summary>

![출진 중 지휘병력 한도를 유지하는 관직 수여](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%B6%9C%EC%A7%84%EA%B4%80%EC%A7%81%EC%88%98%EC%97%AC%28%ED%98%84%EA%B4%80%EC%A7%81%EB%B3%B4%EB%8B%A4%20%EC%A7%80%ED%9C%98%EB%B3%91%EB%A0%A5%EC%9D%B4%EC%83%81%EA%B4%80%EC%A7%81%EB%A7%8C%29.png)

</details>

<details>
<summary><strong>귀환까지 남은 일수</strong> — 무장 목록에 「귀환까지 N일」을 표시합니다</summary>

![무장 목록의 귀환 예상 일수](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EA%B7%80%ED%99%98%EC%9D%BC%EB%B3%B4%EC%9D%B4%EA%B2%8C.png)

</details>

<details>
<summary><strong>전법서 다중 습득</strong> — 여러 무장과 여러 전법서를 골라 한 번에 습득합니다</summary>

![전법 화면의 다중 선택](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EB%8B%A4%EC%A4%91%EC%A0%84%EB%B2%95.png)

</details>

<details>
<summary><strong>전법 우선순위·출진 기억</strong> — 공용 순위로 전법을 고르고, 장수별 마지막 진형·전법을 기억합니다</summary>

![공용 규칙과 전법 기억](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EA%B3%B5%EC%9A%A9%EA%B7%9C%EC%B9%99_%EC%A0%84%EB%B2%95%EA%B8%B0%EC%96%B5.png)

![무장별 출진 진형·전법 기억 ON/OFF](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EB%AC%B4%EC%9E%A5%EB%B3%84%20%EC%B6%9C%EC%A7%84%EC%A7%84%ED%98%95_%EC%A0%84%EB%B2%95%EA%B8%B0%EC%96%B5%20ONOFF.png)

</details>

<details>
<summary><strong>지역담당관 초상화</strong> — 지도에 담당관의 얼굴과 내정 개성을 표시합니다</summary>

![지도에 표시된 지역담당관 초상화와 내정 개성](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%A7%80%EC%97%AD%EB%8B%B4%EB%8B%B9%EA%B4%80_%EC%B4%88%EC%83%81%ED%99%94_%EB%82%B4%EC%A0%95%EA%B0%9C%EC%84%B1.png)

</details>

<details>
<summary><strong>예상 피해량</strong> — 현재 능력치로 병사·시설 피해를 숫자로 보여 줍니다</summary>

![현재 능력치 기준 예상 피해량](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%A0%84%ED%88%AC%EB%A0%A5%EB%8C%80%EC%B2%B4_%EC%98%88%EC%83%81%ED%94%BC%ED%95%B4%EB%9F%89_%ED%98%84%EC%9E%AC%EC%8A%A4%ED%83%AF%EA%B8%B0%EC%A4%80.png)

[계산 설명](docs/DAMAGE_PREVIEW.md)

</details>

<details>
<summary><strong>건물파괴 지역 전체 피해</strong> — 성공하면 그 지역의 적 시설·장애물·함정에 피해를 줍니다(기본 꺼짐)</summary>

![계략 건물파괴의 지역 전체 피해](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EA%B3%84%EB%9E%B5%EA%B1%B4%EB%AC%BC%ED%8C%8C%EA%B4%B4%EC%A0%84%EC%B2%B4%EB%8D%B0%EB%AF%B8%EC%A7%80.png)

[자세한 효과](docs/BUILDING_DESTRUCTION.md)

</details>

<details>
<summary><strong>숙련 모드 설정2</strong> — 부대 강화와 인접지역 효과를 조절합니다</summary>

![숙련 모드 설정2 화면](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%88%99%EB%A0%A8%EB%AA%A8%EB%93%9C_%EC%84%A4%EC%A0%952.png)

![숙련 모드 설정2 지역 효과 0 예시](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%88%99%EB%A0%A8%EB%AA%A8%EB%93%9C2%20%EC%A7%80%EC%97%AD%EB%B2%84%ED%94%840%EC%84%A4%EC%A0%95.png)

![숙련 모드 설정2 부대 강화 200 지역 효과 200 예시](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%88%99%EB%A0%A8%EB%AA%A8%EB%93%9C2_%EB%B6%80%EB%8C%80%EA%B0%95%ED%99%94200_%EC%A7%80%EC%97%AD%EB%B2%84%ED%94%84200.png)

</details>

<details>
<summary><strong>시작 전 군주 변경</strong> — 세력 선택 화면의 「반란」 버튼으로 다른 장수를 군주로 삼습니다</summary>

![시작 전 세력 군주 변경 화면](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%84%B8%EB%A0%A5%EA%B5%B0%EC%A3%BC%EB%B3%80%EA%B2%BD%28%EB%B0%98%EB%9E%80%29.png)

![반란 버튼을 이용한 군주 변경 과정](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EB%B0%98%EB%9E%80gif_gif%EB%82%98%20webp%20%EB%91%98%EC%A4%91%ED%95%98%EB%82%98%20%EC%93%B0%EC%8B%9C%EC%98%A4.gif)

</details>

<details>
<summary><strong>×4·×8 배속 버튼</strong> — 진행 메뉴에 배속을 더했습니다(게임 옵션 60fps 권장)</summary>

![진행 메뉴에 추가된 배속 버튼](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EC%A7%84%ED%96%89%EB%B0%B0%EC%86%8D%EB%B2%84%ED%8A%BC%EC%B6%94%EA%B0%80.png)

</details>

<details>
<summary><strong>부동산 계획</strong> — 지역내정에서 도시권 칸의 지형을 바꿉니다</summary>

![지역내정에서 칸 지형을 바꾸는 부동산 계획](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EB%B6%80%EB%8F%99%EC%82%B0%EA%B0%9C%EB%B0%9C.webp)

</details>

<details>
<summary><strong>군사의 열흘 보고</strong> — 진행 중 통지와 대사를 왼쪽 아래 알림함이 모아 줍니다(시험)</summary>

![좌하단 군사 알림함 버블](https://raw.githubusercontent.com/t3ferii/san14ce-ai-mod/main/readme_screenshot/%EA%B5%B0%EC%82%AC%EB%B3%B4%EA%B3%A0%EB%B2%84%EB%B8%94.webp)

</details>

## 알아둘 것

- 배포 파일은 **미서명**입니다.
- 다른 모드와 같은 자리를 쓰는 기능은 게임 시작 때 그 기능만 켜지지 않습니다.
- 논공·명품창고는 세이브와 연결된 보조 자료를 씁니다. 다른 PC로 세이브를 옮길 때 함께 옮기세요.
- 숙련 모드의 공방·인접지역 설정으로 시작한 세이브는 그 기능을 켠 채로 이어서 하세요.
- 문제나 건의는 설치 관리자 왼쪽의 **버그 제보 · 건의** 탭에서 보내세요. 어떤 상황이었는지 자세히 적고 사진을 붙여 주세요.

## 다른 모드에서 가져온 기능 (출처)

아래 기능은 다른 모드에서 가져왔습니다. 만들어 주신 분들께 감사드립니다.

- AI 전사 연출 게임 기록 → 삼갤 통합패치(180.71·175.115 유동)
- 포획대사 → 삼갤 통합패치(180.71·175.115 유동)
- 개성전법 툴팁 콜라보 개성 전법 해금 → 삼갤 통합패치(180.71·175.115 유동)
- 교역 무장 소재 고정 → 삼갤 주딱
- 능력치 경험치 → 삼갤 주딱
- 파견일수 → 삼갤 주딱
- 중개 확장 → 삼갤 주딱
- 전법서 다중 → 삼갤 주딱
- 시작전 군주 변경 → 삼갤 주딱
- 컴퓨터 군단 2차 탐색 생략 → 삼갤 주딱 (SAN14_AISearch v1.1)
- 명승지 연출 → 112.151 유동(삼봉이정도전)의 「11종 선택패치」
- 조조전 병종·장수 그림 → 삼국지 조조전(KOEI) 6.6 · 신조조전 7.0
- 4계절 날씨·재해 규칙·땅 계절 그림 → 4계절 패치 (wprkfdid12-ux)
- 개성 9칸 → 삼갤 통합패치(180.71·175.115 유동)·SAN14CE Editor
- 능력치 상한 200·추가 성장 → 삼갤 통합패치(180.71·175.115 유동)·모음팩 v1.9
- 릴레이 일기토 규칙·글자 → 삼국지11(KOEI) 일기토 · 나눔손글씨 붓·나눔명조(SIL OFL 1.1)
- 시나리오 편집기 무장·세력 항목 위치 → SAN14CE Editor · 글꼴 Noto Sans KR(SIL OFL 1.1)
- 시나리오 편집기의 신무장 1000칸 → 석군(seokgoon, 네이버 카페 「삼국지 도원결의」)의 「CE 신무장 1000칸 확장 패치」를 바탕으로 AI 모드의 DLL·훅 방식으로 다시 설계해 병합
- 커스텀 시나리오 23개 → 승리이 (네이버 카페 「삼국지 도원결의」)

개발 자료: [원작과 달라진 동작](docs/MOD_CHANGES_VS_ORIGINAL.md) · [원작 함수 기록](docs/NATIVE_FUNCTIONS.md)

## 모더용 소스 공개

[다른 모더용 호환 지침](docs/MODDER_COMPAT.md) · [소스 수정·빌드 안내](docs/SOURCE_BUILD.md) · [AI 수정 지침](docs/AI_EDITING.md) · [검증 결과](docs/SOURCE_VALIDATION.md) · [수정·재배포 허용 범위](LICENSE)

`src/`, `tests/`, `tools/`, `installer/`, `distribution/`에서 원하는 기능을 fork하여 수정할 수 있습니다. 핵심 코드의 `AI-CONTRACT` 주석은 AI가 지켜야 할 스레드·ABI·훅 소유권·저장 호환성 제약을 설명합니다. **v18.9 공개 빌드 소스를 옮겼습니다(2026-12-21).** 생성·검사 도구, 설치기 카탈로그(`development/installer_map.json`), 모듈 목록(`development/modules/`), 개발 문서까지 git으로 관리하는 텍스트 파일을 모두 넣었습니다. 설치기(`installer/InstallerGui.cs`), 조조전 DLL(`src/ccz_module.cpp`), 훅 관리 DLL(`src/layout_main.cpp`) 소스도 포함합니다. 개성·전법 툴팁과 AI 전사 연출은 자체 소스로 다시 만들어 다른 모드의 기계어를 포함하지 않습니다. 개인 PC 경로만 `<user>`로 가렸고 C/C++ 실행 토큰은 원본과 같습니다. 전체 빌드에 필요한 원작 자료·외부 모드 payload는 [별도 의존성](docs/SOURCE_DEPENDENCIES.md)을 확인하세요.

릴리스 페이지의 「Source code (zip)」·「Source code (tar.gz)」는 이 소스 코드입니다. 게임에 설치하는 파일이 아니므로, 설치하려면 위 「받기와 설치」의 `_integrated.zip`을 받으세요.
