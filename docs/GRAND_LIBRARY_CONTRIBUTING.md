# 이 PC의 대도서관 조사와 GitHub 문서 기여

사용자 요청(2026-11-25): 다른 로컬 세션도 기존 대도서관으로 조사하고, 공유할 원작 지식을 GitHub에 보완할 수 있도록 절차를 연결한다. 원작 조사·대도서관 갱신을 맡은 세션은 조사 내용을 적는 데서 끝내지 말고 해당 요청 범위의 공개 문서 반영까지 맡는다. 이미 요청받은 같은 문서 기여는 승인 질문을 반복하지 않는다. 무관한 자료·다른 사람의 자산 공개나 도구 기능·배포 정책 변경까지 허용하는 지시로 확대하지 않는다.

## 1. 이 PC에서는 기존 자료부터 쓴다

공개 대도서관: <https://github.com/t3ferii/san14-grand-library>

이 PC는 기존 조사 환경이 이미 있다. GitHub에 기여하려고 공개 `bootstrap.ps1`을 실행하거나 Ghidra·Java·Steamless를 다시 받거나 원작 전체를 분석하지 않는다. 기존 문서와 캐시로 답을 찾고, 부족한 주소만 SESSION_RULES §7 순서로 조사한다. 원작 EXE에 REA를 쓰지 않는다.

| 용도 | 기존 자료 위치 |
|---|---|
| 원작 지식의 로컬 통합본 | 게임 루트의 `San14Library/docs/orig/README.md` → 분야 문서·SOURCES |
| 원본 데이터 읽기 | 게임 루트의 `San14Library/origlib/` |
| 전체 함수·호출자 조회 | `AI_TacticsMod/tools/ghidra_full.py`, `AI_TacticsMod/research/ghidra_full/1a4a447d14e68c40/` |
| 주소별 추가 추출 | `AI_TacticsMod/tools/decomp_cache.py`, `AI_TacticsMod/research/decomp_cache/` |
| 현재 기준 원작 바이트 | `AI_TacticsMod/build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe` |
| 저장 Ghidra 프로젝트 | `C:\Users\<user>\Documents\Codex\analysis\SAN14CE_KO\1a4a447d14e68c40\SAN14CE_KO.gpr` 및 같은 위치의 `.rep` |

주소와 도구의 현행 기준은 [SESSION_RULES §7](SESSION_RULES.md)과 [GHIDRA_PERSISTENT](GHIDRA_PERSISTENT.md)다. 새 게임 패치·도구 변경이 있으면 실제 소유 소스와 해시를 확인하고 위 과거 경로만으로 성공을 가정하지 않는다. 설치된 EXE와 분석 사본의 해시는 구분한다.

아래 조회 명령은 **게임 루트**에서 실행한다. 작업 트리에서 실행할 때는 경로를 게임 루트 기준으로 맞춘다.

```powershell
python -B -X utf8 AI_TacticsMod/tools/decomp_cache.py get 862030
python -B -X utf8 AI_TacticsMod/tools/ghidra_full.py func 862030 --limit 80
python -B -X utf8 AI_TacticsMod/tools/ghidra_full.py callers 862010 --limit 20
powershell -NoProfile -File AI_TacticsMod/tools/ghidra_persistent.ps1 -Action Status
```

문서·캐시 조회는 Ghidra를 다시 열지 않아도 된다. `Status`는 저장된 메타데이터만 읽는다. `analysis_complete:true`나 파일 존재가 현재 DB 재열기 성공의 증거는 아니다. 바이트·asm이 더 필요할 때만 주소를 모아 기존 wrapper의 `Export`로 읽는다. 실제 호출자 인수 모양·ABI·스레드·공유 임시 버퍼를 확인하며, 의사코드를 검증된 함수 원형으로 취급하지 않는다.

## 2. 로컬 문서와 공개 문서는 선택적으로 연결한다

1. 새로 확인한 원작 사실은 `San14Library/docs/orig/`의 해당 기존 절에 보완한다. 정정이면 이전 해석과 정정 이유를 남긴다. 모드의 변경·설계·구현·설치 기록은 `AI_TacticsMod/docs`에 둔다.
2. 빌드·분석 EXE 해시, 함수 RVA 또는 데이터 위치, 조회 명령, 확신도, 정적/실측/실게임 여부와 미확인을 정리한다. 근거가 부족한 것을 확정으로 올리지 않는다.
3. 공개 저장소의 최신 `AGENTS.md`, `CONTRIBUTING.md`, `docs` 폴더의 `LIBRARY_RULES.md`와 해당 분야 문서·열린 PR을 확인한다. 이미 반영됐으면 중복 제출하지 않는다. 내용이 충돌하면 실제 근거로 비교하고 차이를 설명한다.
4. 공개 checkout의 **해당 절에 필요한 변경만** 옮긴다. 로컬 파일 전체·폴더 전체·색인 전체를 덮어써 공개하지 않는다. 공개본은 역사 출처·시뮬레이터 비교·대량 추출물을 선택적으로 제외한 판이라 로컬과 파일 내용이 달라도 정상이다. `functions.json`·`structs.json` 등 관련 색인이 해당 주장을 담고 있으면 함께 고친다.
5. 다른 세션의 작업 중 파일·미공개 조사·다른 브랜치 변경은 본인 기여에 섞지 않는다. 겹치는 절을 다른 세션이 편집 중이면 사용자에게 순서를 확인한다. 로컬과 GitHub는 자동 양방향 동기화하지 않으며 최신이라는 이유만으로 한쪽을 무조건 덮어쓰지 않는다.

## 3. GitHub에 반영하는 순서

공개 저장소가 이미 로컬에 있으면 `remote`와 사용자 변경부터 확인한다. 없으면 필요한 세션에서 별도 문서 작업용 checkout을 만든다. 게임·모드 저장소를 공개 대도서관 저장소로 바꾸거나 그쪽에서 push하지 않는다.

```powershell
git clone https://github.com/t3ferii/san14-grand-library.git C:/Users/<user>/source/san14-grand-library
# 이후 명령은 위 공개 저장소 checkout 안에서 실행한다.
git remote -v
git status --short
```

- 원격이 **`t3ferii/san14-grand-library`**인지 확인한다. `san14ce-ai-mod`나 San14Sim의 원격에 잘못 올리지 않는다. 기존 clone에 변경이 있으면 reset·강제 checkout·clean으로 밀지 않는다. 별도 작업 트리/브랜치에서 필요한 변경만 준비한다.
- 사용자 요청 범위의 원작 문서 수정을 로컬에서 검토하고 `python tools/check_repository.py`를 실행한다. 문서 기여 때문에 게임 DLL 빌드·설치·원작 캐시 재생성을 하지 않는다. 공개 도구 코드까지 바꿀 때만 해당 구현 절차와 테스트를 적용한다.
- 게임 파일·해제본·Ghidra DB·코드/asm 전수 덤프·SQLite·세이브·개인 로그·개인 절대 경로·토큰을 포함하지 않는다. 원작 사실의 근거는 로컬에서 재현할 조회 명령과 RVA/파일 위치로 제시한다. `git add .` 대신 실제 변경 파일을 지정한다.
- 우리 관리자 계정(`t3ferii`)의 문서 유지보수는 공개 저장소 CONTRIBUTING의 관리자 예외 범위에서 **diff 검토·문서 검사 후 commit/push**할 수 있다. 다른 기여자/계정은 fork·작업 브랜치·PR 절차를 따른다. 자기 PR을 스스로 승인했다고 가장하지 않는다. 불확실한 조사나 검토가 필요한 변경은 미확인을 명시한 PR로 제안하고 반영 완료와 구분한다.
- 커밋 작성자는 기존 프로젝트 규칙의 `t3ferii` + noreply 이메일을 사용한다. 이 PC의 push 승인 훅이 적용되는 셸에서는 사용자 요청을 받은 작업에만 `SAN14_ALLOW_PUSH` 표시를 사용한다. 훅·검사·브랜치 보호를 끄거나 우회하지 않는다. 인증 정보는 출력하지 않는다. 기존 Git 인증/허용된 CLI·REST 도구를 사용하고, 문서 갱신만 하려고 외부 추론 서비스·Codex 실행·Bridge를 쓰지 않는다.
- push 후 해당 commit의 GitHub CI를 확인한다. 실패하면 원인을 고치고, 성공한 것처럼 보고하지 않는다. 같은 PR의 검토 요청은 같은 브랜치의 후속 commit으로 반영한다. 결과에 commit/PR URL, 변경 주제, 검사, 미확인을 적는다.

외부 기여 절차와 PR 양식은 [공개 CONTRIBUTING](https://github.com/t3ferii/san14-grand-library/blob/main/CONTRIBUTING.md)을 따른다. 모드 호환·체이닝은 [호환 규약](https://github.com/t3ferii/san14-grand-library/blob/main/docs/MOD_COMPATIBILITY.md)과 [호출·입출력 변경 계약](https://github.com/t3ferii/san14-grand-library/blob/main/examples/HOOK_CONTRACT.md)을 사용한다. 원작의 입출력·호출자를 아는 것과 다른 모드의 실제 변경을 아는 것은 다르다. 계약·실제 코드·체인 순서·실게임 확인을 구분한다.

## 4. 기존 환경 보존과 분석 오류 구분

공개 문서의 설치 후 갱신은 [업데이트 안내](https://github.com/t3ferii/san14-grand-library/blob/main/docs/UPDATING.md)를 따른다. Git clone은 fetch 후 원격 커밋 차이로 감지하고, 자동 설치 ZIP판은 최초 bootstrap 명령을 다시 실행해 최신 소스 경로를 받는다. 현재 ZIP판에는 설치 commit 자동 기록·전용 업데이트 감지·알림 기능이 없다. 캐시 status를 문서 최신 증거로 쓰지 않는다. 문서만 고쳐졌다면 원작 캐시는 다시 만들지 않는다. 기존 개인 대도서관을 공개본으로 덮어쓰지 않고 필요한 공개 정정만 검토해 수동 반영한다.

`%LOCALAPPDATA%\San14GrandLibrary`는 공개 자동 준비 도구의 별도 작업 공간이다. 초기 공개 작업에서 만들었던 검증 사본은 정리했지만, 위 기존 대도서관·원작 추출·분석 프로젝트·원래 Ghidra/Java는 정리 대상이 아니었다. 이 경로가 없다고 기존 대도서관 자료가 없어졌다고 판단하지 않는다.

Ghidra 실행이 막히면 실제 오류와 참조 경로를 확인한다. 저장 DB·추출본·분석 사본의 존재, wrapper가 지정한 `GhidraHome`/`JavaHome`, 사용 중인 프로젝트 잠금을 구분한다. 새 공개 도구의 삭제된 임시 경로를 참조하고 있다면 기존 도구의 실제 경로를 확인한다. 원작 문서·캐시 조회가 정상인지 먼저 확인하고, 오류 원인을 확인하지 않은 채 DB·캐시를 지우거나 `Initialize`·전체 분석으로 다시 시작하지 않는다. 다른 세션의 Ghidra 프로세스를 종료하거나 잠금 파일을 강제로 지우지 않는다.

이 PC의 원래 도구 기본 경로는 `AI_TacticsMod/tools/ghidra_persistent.ps1`의 매개변수에서 확인한다. 현재 기본값은 Ghidra 12.1.4의 기존 `recovery_tools` 경로와 기존 Adoptium JDK 21 경로다. 기본값 존재만으로 실제 실행 성공을 단정하지 않는다. 공개 코드의 새 빌드 도구 자동 정리는 자기 소유 기록에만 적용되며 기존 도구를 제거하는 지시가 아니다.

문서 기여를 위해 새로 만든 임시 checkout은 원격 반영·CI 확인 후 다른 사용자 변경이나 사용 세션이 없을 때만 정리할 수 있다. 기존 clone·기존 도구·원작 프로젝트는 남긴다. 원격 저장소나 원작 자료는 로컬 임시 작업본 정리와 별개다.
