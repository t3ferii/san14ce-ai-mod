# 릴레이 일기토 인계 (2026-12-17, v18.6 뒤)

다음 세션이 이 작업을 이어받을 때 읽는 한 장이다. 규칙과 설계는 [MANUAL_DUEL](MANUAL_DUEL.md) 10절(특히 10-28 ~ 10-32)이 원본이고, 여기는 지금 상태와 남은 일만 적는다.

## 1. 어디서 일하나

- 워크트리 `C:\SAN14Dev\AI_TacticsMod_wt_motion`, 브랜치 `wt/duelpose`. 메인 `C:\SAN14Dev\AI_TacticsMod`는 설치·문서용(detached).
- 설정: `[extensions] duel_relay=11`(가위바위보 구조, `Config::rps`).
- 소스: 엔진 `src/duel_s11_rules.h`(s11::), 장면 `src/native_duel_manual.inl`, 대기 무장 `src/native_duel_multi.inl`, 그리기 `src/native_duel_digits.inl`, 대본·상수 `src/duel_manual_script.h`(sc::).
- 동작 자료 도구: `tools/motion/duelbind.py`(묶기), `g2a.py`·`ops.py`(클립 읽기·시간 변환·잇기). 출력 `build/duel_motion`.
- 검사: `tools/check_feature.ps1 -Feature duel-relay`(duel-manual, duel-s11 픽스처). 자료 대조: `python -X utf8 tools/motion/duelbind.py --check` → `duel_motion_same`.
- 설치: `tools/local_install.ps1 -CheckOnly` 한 번 → `-Version v18.5-localN -Modules duel -Motion C:\SAN14Dev\AI_TacticsMod_wt_motion\build\duel_motion -Note "..."`. 동작 자료를 바꾸면 `-Motion`이 꼭 필요하다(DLL의 `kBindRecord`·동작 길이와 자료가 한 쌍).

## 2. 게임 자료를 다루는 방식 (사용자 승인)

- 원작 뱅크 파일은 고치지 않는다. 새 뱅크 `bin30`에 우리 항목을 두고 `0002\KIDSSystemResource.rdb`(항목 4개 교체)·`0002\RRPreview.rdb`(항목 8개 추가) 색인만 바꾼다. 설치기(`distribution/SplitManage.ps1` `Get-MotionBindPlan`)가 넣고, 해제하면 원본 바이트로 돌아간다(SESSION_RULES 5절).
- 자료 형식은 대도서관 `San14Library/docs/orig/data_formats_archives.md` 5.2.1절, 행동 → 동작 번호와 음성 호출 자리는 `ui_native.md`(`37C0C0` 줄).
- 실게임 확인됨(local619): 게임이 새 색인 항목 클립과 새 동작 번호 16/17·40·44/45를 읽는다.

## 3. 지금 규칙 요약

- 행동 5개(빠른 공격·강한 공격·수비·반격·기세) + 교대(행동 없는 합) + 필살기·급소·퇴각.
- 동작 번호: 빠른 12/14, 강한 16/17(96프레임, 타격 44), 수비 31/33, 반격 34/36(회피 성공·기세 찌르기는 40, 오른쪽 무장 41), 기세 44/45(손 들기 + 모으기 이펙트), 피격 39/43, 승마 자세 9/11.
- 게임은 클립이 끝나면 처음부터 다시 돌린다. DLL이 클립 끝 3프레임 전에 승마 자세를 요청해 한 번만 보이게 한다(`pose_once`, `sc::pose_len`). **클립 길이를 바꾸면 `pose_len`·`pose_time`도 같이 바꾼다**(local621 사고: 길이 55로 적어 긴 계열 강공이 타격 직후 끊김).
- 급소: 피해 + 부상 굴림 + 상대 투지 1칸(100) 소모. 수비는 필살·급소 피해를 절반으로 받는다.
- 난입 문턱: `max(맞은 횟수, 합 수)`가 3/4/6 이상(관계별), 난입 타이머 4~6합.
- 사망·포획: 필살 마무리일 때만 원작 굴림. 그 밖의 마지막 패자는 체력 1로 정산(`sc::spare_loser`).
- 일격: 원작 굴림이 낸 일격 10번 중 1번만 남김(`sc::onehit_keep`). 남은 일격은 원작 장면·원작 카메라·원작 사망/포획 굴림.
- 대기 무장: 난입 전에는 안 보인다(땅 밑·멀리). 합 중에는 달리기만, 합 전과 끝 장면에서는 서기·달리기만(목소리 없음). 승리 장면에서 이긴 편 난입 무장이 승자 양옆에 선다. 교대 목록 동안 카메라 1.3배.

## 4. 설치됨, 실게임 미확인 (local621 ~ local623)

사용자가 local621까지만 돌렸다. 아래는 다음 판에서 확인받을 항목이다.

1. 강한 공격이 끝까지 보이는지, 파란 이펙트가 보이는지, 짧은 계열 무기의 이음새(승마 자세로 6프레임 섞음).
2. 피격 동작이 강공 타격에 맞는지.
3. 급소를 맞으면 투지가 1칸 줄어드는지(`duel_manual_drain`). 수비로 필살을 받을 때 행동 칸에 수비가 보이는지.
4. 난입이 3~6합 뒤부터 나오는지(`duel_manual_join_hold`).
5. 시작 장면에서 대기 무장 목소리가 없는지(`duel_multi_mute`가 찍히는지). 원인은 추정이다: 목소리가 남으면 `duel_multi_mute`의 value(따라 하지 않은 행동 번호)와 상태로 다시 좁힌다.
6. 일격 빈도(`duel_onehit_thin` army 하위 비트 1 = 남김).
7. local622 항목: 일반 공격 마무리에 사망·포로 없음과 끝 장면 모양(`duel_manual_spare`), 승리 장면에 난입 무장이 화면에 드는지(`duel_multi_end_spot`, 값 ±180/−150은 재지 않고 정함), 교대 카메라(`duel_cam_swap`).
8. 필살 장면(상태 0xD)에서 동작 반복이 남았는지(`duel_manual_req`·`duel_manual_once`).

local623 판에서 교대 카메라와 승리 장면에 모이는 것은 확인됐다. local624에서 새로 볼 것(`MANUAL_DUEL.md` 10-33): 필살이 한 번만 재생되는지, 진 무장의 다음 시작 체력이 90·80·70인지(`duel_manual_after`), 필살 합의 내 행동 칸, 승리 장면의 뒤 무장 동작.

## 5. 남은 일

- 2단계: 블렌더로 새 모션 만들기. 사용자가 1단계 확인 뒤 하기로 했다. 지시가 있을 때 시작한다. 지금 방식(원작 클립의 시간 변환·잇기)으로 만든 클립을 게임이 받는 것은 확인됐다.
- 블렌더 확인의 한계: 블렌더는 클립 모양과 길이만 보여 준다. 게임이 클립을 언제 끊고 다시 돌리는지, 이펙트는 못 보여 준다. 시점은 픽스처(`tests/duel_manual_fixture.cpp`의 `pose_plan`·`pose_len` 검사)로 고정한다.
- 반격끼리 만나면 둘 다 회피만 한다(규칙대로). 공격을 넣을지는 사용자가 말하면 한다.
- `native_duel_manual.inl`의 `oh_*`(일격 전용 카메라) 코드는 죽은 경로다. 정리 대상.

## 6. 지킬 것

- 요청은 `development/USER_REQUESTS.md`(메인 체크아웃)에 원문 한 줄씩. 2026-12-17 릴레이 일기토 줄들이 이 작업의 기록이다.
- 사용자 결정: 난입 전 무장은 카메라에 안 보인다(「난입하지 않으면 카메라에도 안보여야지」). 기세는 손 들기 동작(달리기만 하는 기세는 거부됨). 게임 템포는 지금이 적당하다.
- 푸시는 하지 않았다. 푸시·병합·공개 배포는 사용자에게 먼저 묻는다.
