# 지침 조정안 — Claude Code 프로젝트 「SAN」용 (2026-12-08, 승인 전 초안)

> **적용됨**: 1~5절은 2026-12-08, 새 규칙과 문서 정리는 2026-12-09(대조표 `RULES_MAP.md`). 기록용.

이 파일은 제안서다. 아래 diff는 아직 적용하지 않았다.

## 왜 바꾸나

1. 새 구조: 한 「프로젝트 채팅」(조정 Claude) + 일마다 「스레드」 1개. 옛 지침은 "여러 채팅 세션이 동시에 고친다, 총괄(전투 AI) 세션에 넘긴다"를 전제로 한다. 지금은 조정 Claude가 스레드를 나눈다.
2. 서로 어긋난 규칙(찾은 것):
   - 루트 `CLAUDE.md`·`AGENTS.md`·`AI_TacticsMod/AGENTS.md`: "간단 작업은 Sonnet/san14-worker에 맡긴다". 메모리 `plan-xhigh-sonnet-impl`(사용자 11-28): "서브에이전트 쓰지 않는다". → 메모리 쪽이 최신.
   - 루트 `CLAUDE.md`: "DLL 정확히 6개 = …ModPack…". `SESSION_RULES.md` §1: "DLL 8개(Multiplay·ScenarioEditor 포함)". 실제 게임 폴더·CURRENT(12-04 이후): 로더·Layout·CombatAI·Convenience·CCZ·ScenarioEditor 6개, ModPack·Multiplay 퇴역.
   - `SESSION_RULES.md` 머리말: "전투 AI(총괄) 세션이 총괄" → 지금은 없음.
3. 맥락 잃음: 메모리가 사실 1개당 파일 1개로 64개. 프로젝트 메모리 규칙은 "주제당 파일 1개". 색인(MEMORY.md)이 길어서 새 스레드가 중요한 규칙을 놓친다.

## 1. 루트 `CLAUDE.md`

```diff
 ## Mod architecture (big picture)
 
-- Exactly six DLLs + one installer; do not add new DLL/EXE/resident tools:
-  `dinput8.dll` (loader only), `SAN14_Layout.dll` (...), `SAN14_CombatAI.dll` (computer AI decisions), `SAN14_Convenience.dll` (...), `SAN14_CCZ.dll` (조조전 tab features), `SAN14_ModPack.dll` (ports of other modders' patches), `AI모드_설치관리자.exe`. CCZ and ModPack are loaded by Convenience, which owns their hook publishing.
+- Six DLLs + one installer (since 2026-12-04; ModPack and Multiplay retired); do not add new DLL/EXE/resident tools:
+  `dinput8.dll` (loader only), `SAN14_Layout.dll` (UI entry/create/destroy hooks, hook management), `SAN14_CombatAI.dll` (computer AI decisions), `SAN14_Convenience.dll` (everything else; ...), `SAN14_CCZ.dll` (조조전 tab, loaded by Convenience), `SAN14_ScenarioEditor.dll` (independent editor, loaded by the loader after Layout; user exception 2026-12-02), `AI모드_설치관리자.exe`.
 
 ## Working constraints
 
-- Simple low-context jobs go to the `san14-worker` subagent per `AI_TacticsMod/docs/AGENT_WORKER.md`; review its diff before commit/install. Codex and external inference are retired.
+- No subagents or extra sessions unless the user asks (user 2026-11-28: usage). Do the work inline; long builds/lift runs go to background shells. Codex and external inference are retired.
+
+## Claude Code project 「SAN」 (since 2026-12-08)
+
+- The user talks to the coordinator in the project chat; each task runs in its own thread. A thread owns its task from research to local install and reports in that thread.
+- Two threads that edit mod code at the same time use separate worktrees (`AI_TacticsMod_wt-*`) and never build/check in the same folder at once (fixture .obj files collide).
+- Project memory = one file per subject (see `MEMORY.md`). Save a new user decision in the turn it is made. Temporary state stays in `START.md`/`CURRENT.md`/`USER_REQUESTS.md`, not in memory.
+- Before a report, re-read `development/USER_REQUESTS.md` rows of the task.
```

## 2. 루트 `AGENTS.md` (2번째·3번째 글머리)

```diff
-- User instruction (2026-11-16): Codex is no longer used ... simple jobs that need little prior context ... go to a Sonnet subagent with a short brief; ...
+- Codex and external inference are not used (2026-11-16). No subagents unless the user asks (2026-11-28). Claude designs, implements and reviews in the thread.
-- Multiple sessions modify this mod together. ... hand common-rule changes to the Battle AI (lead) session.
+- Several project threads may modify this mod. Follow `AI_TacticsMod/docs/SESSION_RULES.md`. If edit scopes overlap, ask the user (via the thread) for the order; common-rule changes are proposed to the user, not to a lead session.
```

## 3. `AI_TacticsMod/AGENTS.md` 역할 분담 줄, `SESSION_RULES.md` 머리말·§1 표

```diff
-- Role split (user, 2026-11-16): ... simple jobs ... go to a Sonnet subagent ...
+- Role split: Claude designs, implements and reviews in the thread; no subagents unless the user asks (2026-11-28). `docs/AGENT_WORKER.md` applies only when the user asks for a worker.
```
```diff
-여러 채팅 세션이 같은 모드를 고친다. ... 전투 AI(총괄) 세션이 편의·성능·설치를 총괄한다. 규칙을 바꿔야 하면 총괄 세션에 넘긴다
+여러 프로젝트 스레드가 같은 모드를 고친다. 모든 스레드는 작업 전에 이 문서를 읽고 따른다. 공통 규칙을 바꿔야 하면 사용자에게 제안한다.
-- 실행 파일은 DLL 8개와 설치기 하나뿐이다.
+- 실행 파일은 DLL 6개와 설치기 하나뿐이다(2026-12-04 ModPack·Multiplay 퇴역).
 (표에서 SAN14_ModPack.dll·SAN14_Multiplay.dll 행 삭제, 퇴역 메모 한 줄)
```

## 4. 메모리 정리 (64개 → 주제 파일 9개)

내용은 지우지 않고 합친다. 옛 파일은 합친 뒤 삭제한다.

| 새 파일 | 합칠 옛 파일(예) |
|---|---|
| `user-working-style.md` | propose-before-implement, plan-xhigh-sonnet-impl, no-session-fanout, document-while-working, progress-updates-and-library-writes, token-reading-habits, clean-session-resources, no-repeat-dlc-privacy-note |
| `mod-hard-rules.md` | player-exclusion-off-original, ui-follows-feature, original-call-shapes, orders-per-sun-rule, no-fps-changes, patch-resilience, steam-latest-only, feedback_no-old-rva |
| `mod-build-install.md` | install-own-changes, local-git-parallel, claude-code-guards, line-endings, ini-utf16-edit, check-ini-before-run, new-source-ownership, shared-repo-atomic-commit |
| `mod-diagnosis.md` | diagnostic-rounds, no-ab-measurement, rollback-scope, mod-dev-lessons |
| `combat-ai-goals.md` | military-takeover-goal, original-ai-elimination-pace |
| `release-publish.md` | code-signing-release, github-publish-identity, release-credits, exe-only-release, installer-updater-release, library-ledger-public-sync |
| `headless-engine.md` | headless-original-goal, headless-standalone-priority, headless-goals-doc, restore-rules-not-fit-recordings, cpp-restoration-pipeline, lift-disk-hygiene, mod-fixed-rng, rule-dup-check, grep-library-per-address, research-*-handoff |
| `library-and-re.md` | orig-knowledge-base, rea-mcp-disabled, ffmpeg-frames |
| `side-projects.md` | scenario-editor-mod, bond-calc, torrent-foam-plan, ccz-fusion-roadmap, scalable-mod-goal, advisor-briefing-native-look, native-ui-buttons, ambitious-feasibility |

퇴역 도구 메모(api-credit-fable, antigravity-gemini-route, opus-worker-split, cross-session-doc-plus-message)는 「쓰지 않음, 사용자가 다시 부를 때만」 한 줄로 `user-working-style.md` 끝에 남긴다.

## 5. `development/USER_REQUESTS.md` 정리 (사용자 12-08 「용량이 엄청나던데 정리해야겠던데」)

지금: 465 KB, 966줄. 끝난 항목 229개, 열린 항목 203개. 2,000자가 넘는 줄이 35개(한 항목에 대화·조사·되돌림이 다 들어 있음). 새 스레드가 이 파일을 읽을 때마다 맥락을 크게 쓴다.

제안(내용은 지우지 않고 옮기기만 한다):

1. 끝난 항목 229개를 원문 그대로 `development/archive/USER_REQUESTS_2026-10_12.md`로 옮긴다.
2. 열린 항목 203개는 본 파일에 남기되 한 항목 = 한 줄(300자 이하): 날짜 · 사용자 말(짧은 인용) · 상태(구현됨·실게임 미확인 / 조사 중 / 결정 대기) · 자세한 기록 위치(커밋, 문서 절). 긴 본문은 보관 파일로 옮긴다.
3. 열린 항목 중 같은 일(예: 12-07 전투 local414~424 연속 항목)은 하나로 묶는다. 묶기 전 목록을 사용자에게 보여 준다.
4. 「실게임 미확인」이 2주 넘은 항목은 사용자에게 한 번 묻고 닫거나 남긴다.
5. 파일 머리에 규칙 한 줄: 「본 파일은 열린 요청만, 한 줄씩. 끝나면 보관 파일로 옮긴다.」

예상 크기: 본 파일 약 40~60 KB.
