# 규칙 대조표 — 기존 규칙이 어디로 갔는가 (2026-12-09)

사용자 2026-12-09 「기존 규칙 안읽어봤어? … md파일 수십개 만들라고해서 잘되고 있었는데 그거 정리해서 적용하라고 했는데」, 「다시한번 프로젝트내 문서 다 검토해서 문서 정리해 오래된내용도 많으니까」.
원칙: 규칙은 지우지 않고 합치거나 옮기기만 한다. 옛 글은 원문 그대로 보관 위치에 남는다.

## 1. 지침 파일

| 기존 규칙 (옛 위치) | 지금 위치 | 바뀐 점 |
|---|---|---|
| DLL 정확히 6개(ModPack 포함) — 루트 CLAUDE.md / DLL 8개 — SESSION_RULES §1 | 루트 CLAUDE.md 「Mod architecture」, SESSION_RULES §1 표 | 실제(2026-12-04~) 6개로 통일: 로더·Layout·전투·편의·조조전·시나리오 편집기. ModPack·Multiplay 퇴역(옛 행은 SESSION_RULES git 기록) |
| 간단 작업은 Sonnet/san14-worker에 — 루트 CLAUDE.md·루트 AGENTS·모드 AGENTS·AGENT_WORKER·스킬 san14-orchestrator | 같은 파일들 | 메모리(사용자 11-28 「사용량」)가 최신 → 「사용자가 요청할 때만」. AGENT_WORKER 본문은 그대로, 머리에 적용 조건 |
| 전투 AI(총괄) 세션이 규칙·설치 총괄 — SESSION_RULES 머리말·모드 AGENTS·WORKFLOW·CHECKS·CCZ_COMBAT·CCZ_SPRITES | 같은 자리 | 「사용자에게 제안」으로. SAN 프로젝트 조정 세션 지시 = 사용자 지시(SESSION_RULES §5 끝) |
| 문서화하며 작업, USER_REQUESTS에 기록·상태 갱신 — SESSION_RULES·메모리 request-checklist·document-while-working | SESSION_RULES §5-1, 루트 CLAUDE.md, START §3, 메모리 user-working-style | 강화: 그 턴에 원문 인용 한 줄, 사진·여러 항목은 항목마다, 보고 전 대조 |
| (새) 사용자 말 원문 그대로 다음 세션에 | SESSION_RULES §5-1, 루트 CLAUDE.md·AGENTS, 프로젝트 지침 | 새 규칙(사용자 12-08) |
| (새) 설치됨 ≠ 확인됨, 잘 되던 동작은 회귀 검사로 고정 | SESSION_RULES §5-1, 루트 CLAUDE.md | 새 규칙(사용자 12-08). 옛 「fixture ≠ 실게임」 규칙(모드 AGENTS·START)은 그대로 |
| (새) 묻지 않기: 역제안과 게임 확인 요청만 | SESSION_RULES §5-1, 루트 CLAUDE.md·AGENTS, 스킬 san14-orchestrator, 메모리 | 새 규칙(사용자 12-09). 제안 관문(11-20)은 「역제안」으로 그대로 |
| 읽기 순서 SESSION_RULES → AGENTS → START → CURRENT — 루트 CLAUDE.md·루트 AGENTS | 같은 자리 + `docs/START.md` 한 장 | USER_REQUESTS·MOD_DEV_LESSONS·메모리 추가. START.md를 「시작 한 장」으로 다시 씀 |
| START 「현재 유지할 결정」 6줄 | `docs/START.md` §4 그대로 | `combat.mission_v2`가 살아 있어 전투 2줄도 남김 + COMBAT_REDESIGN과 대조하라는 주석. 옛 START 전문은 HISTORY 끝에 원문 사본 |
| 설치 모듈 목록 …ccz,modpack — SESSION_RULES §5, 스킬 san14-handoff | 같은 자리 | modpack → editor (install_local.py RETIRED 목록과 맞춤) |
| 소스 작업은 wt-rules(v1571-plus) — 스킬 san14-orchestrator | 같은 자리 | 스레드마다 자기 워크트리 |

### 1-1. 바뀌지 않고 그대로 유효한 규칙 문서

| 규칙 | 위치 |
|---|---|
| 실행 파일·훅 소유·게임 스레드·설정 키·로그·검사 범위·설치 순서·동시 작업·원작 근거 순서 | `docs/SESSION_RULES.md` §1~7 |
| 새 기능 설계 규칙, 기능 추가·수정·삭제 체크리스트 | `docs/FEATURE_RULES.md`, `docs/FEATURE_CHANGE_CHECKLIST.md` |
| 시행착오·재발 방지(UI 크기 고정·키 막기 등) | `docs/MOD_DEV_LESSONS.md` |
| UI 실패 증상표·추가 방법·원작식 창·리소스 해제 | `docs/UI_FAILURES_AND_RECIPES.md`, `docs/UI_ADD_GUIDE.md`, `docs/NATIVE_PANELS.md`, `docs/UI_RESOURCE_LIFECYCLE.md` |
| 원작과 다른 모드 규칙 | `docs/MOD_CHANGES_VS_ORIGINAL.md` |
| 검사·배포·공개 | `docs/WORKFLOW.md`, `docs/CHECKS.md`, `docs/PUBLISH.md` |
| 제안 관문(조사 → 쉬운 말 제안 → 확인 후 설치까지) | 루트 CLAUDE.md, 루트·모드 AGENTS.md, 스킬 `san14-orchestrator` §1 |
| 설치 직전 점검·설치 | 스킬 `san14-handoff`, `tools/local_install.ps1` |
| 설정 키 추가 | 스킬 `san14-add-setting` |
| 로그 분석 | 스킬 `san14-log-review` |
| 대도서관은 원작 사실만, 조회 순서 | `San14Library/README.md`, 모드 AGENTS.md, SESSION_RULES §7 |
| 가드 훅(이름 종료·무단 push·커밋 신원·참고 자료 수정 차단) | SESSION_RULES §6, 루트 CLAUDE.md |

## 2. 메모리 64개 → 주제 파일 9개 (옛 파일 사본: `memory_backup_2026-12-08`)

「대조」 = 옛 파일의 내용 줄(25자 넘는 줄) 중 새 파일에 그대로 있는 줄 수. 모두 그대로 있다. 12-08 정리 때 한 줄 요약만 남았던 퇴역 메모 4개(api-credit-fable, antigravity-gemini-route, opus-worker-split, cross-session-doc-plus-message)는 12-09에 원문을 `user-working-style.md` 끝에 되살렸다.

| 옛 메모리 | 설명 | 지금 파일 | 대조 |
|---|---|---|---|
| `advisor-briefing-native-look` | User wish (2026-11-07, low priority): advisor briefing window should look closer to the original game UI, less | `side-projects.md` | 3/3 |
| `ambitious-feasibility` | Don't rule out hard mod features (e.g. city/gate ID expansion) as \"not recommended\" when other modders have  | `side-projects.md` | 3/3 |
| `antigravity-gemini-route` | Gemini via the user's Antigravity desktop app works (2026-11-25) — skill antigravity-gemini (ag_prep.py builds | `user-working-style.md` | 8/8 |
| `api-credit-fable` | Max plan monthly $100 API credit (refill 2026-12-06) for Fable on the headless design; any session calls Fable | `user-working-style.md` | 23/23 |
| `bond-calc` | 의형제·편성 계산기 (AI_TacticsMod/tools/bond_calc) — web first, in-game port later; score = mock battle vs 통솔 100 dumm | `side-projects.md` | 5/5 |
| `ccz-fusion-roadmap` | Final mod goal (2026-10-31): fuse San14 with 조조전 — port block/critical, add CCZ unit classes as bandit-like ne | `side-projects.md` | 5/5 |
| `check-ini-before-run` | Before asking the user to run the game, read the shared 기능설정.ini and set the keys that run needs (trace/captur | `mod-build-install.md` | 3/3 |
| `claude-code-guards` | user-level Claude Code setup for the San14 mod (2026-11-18) - PreToolUse guard hook, san14-worker agent, san14 | `mod-build-install.md` | 6/6 |
| `clean-session-resources` | sessions must delete resources they no longer use as they go (task outputs, old logs, superseded bundles); use | `user-working-style.md` | 5/5 |
| `code-signing-release` | Release signing for the ROTK14 mod — unsigned releases are allowed; say \"unsigned\" in reports | `release-publish.md` | 3/3 |
| `cpp-restoration-pipeline` | user goal 11-26 — restore the whole player-turn→progress→AI turns→10-day cycle from machine code to C++ in San | `headless-engine.md` | 17/17 |
| `cross-session-doc-plus-message` | Talking with another Claude session (e.g. Fable engine session): content goes in documents, but every finished | `user-working-style.md` | 3/3 |
| `diagnostic-rounds` | unknown causes → put diagnostic log points in the fix build; predict failure modes and cover them in ONE build | `mod-diagnosis.md` | 3/3 |
| `document-while-working` | Long research/engine work — write goals, attempts, failures and findings into the project docs as the work goe | `user-working-style.md` | 3/3 |
| `exe-only-release` | since v15.9 releases ship only the installer EXE as entry point; no .cmd launchers in the ZIP | `release-publish.md` | 4/4 |
| `feedback_no-old-rva` | functions.md 항목에 옛 RVA를 기록하지 않는다 — 현재 Steam 빌드 기준만 | `mod-hard-rules.md` | 3/3 |
| `ffmpeg-frames` | ffmpeg for reading user gameplay videos (webm/mp4) lives in a separate uv venv; extract frames, then Read the  | `library-and-re.md` | 3/3 |
| `github-publish-identity` | GitHub publishing for the ROTK14 mod — commit only as nickname t3ferii with the noreply email, never the real  | `release-publish.md` | 3/3 |
| `grep-library-per-address` | 쓸 수 있는 자료(대도서관·디컴파일 캐시·엔진·읽기 좋은 CPP·리프트·전수 목록)를 다 먼저 쓴다. 주소에 이름 붙이기 전 docs/orig grep, 멈춤은 전수 목록+리프트로, 하나씩 손으로  | `headless-engine.md` | 9/9 |
| `headless-goals-doc` | 헤드리스 작업의 기준 문서는 San14Headless/docs/GOALS.md — 네 수치(완주·일치·속도·학습 연결)로 보고하고, 수치를 안 움직이는 일은 하지 않는다 (사용자 2026-12-02 | `headless-engine.md` | 4/4 |
| `headless-original-goal` | headless project (San14Headless): goal = natively restored game rules running far faster than the game, NOT a  | `headless-engine.md` | 20/20 |
| `headless-rl-scale` | 12-08 headless RL goal — Liu Bei-only learned corps AI (지재천리·마제와 삼영웅), 30 yrs/1 min; SpireNet scale vs this la | `headless-engine.md` | 8/8 |
| `headless-standalone-priority` | 헤드리스 엔진의 우선순위(사용자 2026-12-02) — 덤프 없이 시나리오에서 게임을 세워 돌리기, 속도 먼저 재기, 작은 함수 채우기에 매달리지 않기 | `headless-engine.md` | 5/5 |
| `ini-utf16-edit` | AI_TacticsMod/기능설정.ini 는 UTF-16LE(BOM) 파일 — PowerShell/스크립트로 UTF-8 로 읽고 쓰면 깨진다. Edit 도구나 utf-16 로만 고칠 것 | `mod-build-install.md` | 4/4 |
| `install-own-changes` | each session installs its own committed change itself (local_install, every module whose hash differs); no han | `mod-build-install.md` | 3/3 |
| `installer-updater-release` | From v15 the installer self-updates from GitHub releases; every release must attach the integrated zip + relea | `release-publish.md` | 6/6 |
| `library-ledger-public-sync` | Local San14Library is the master (원장) of the public GitHub san14-grand-library; edit local first, then 3-way m | `release-publish.md` | 12/12 |
| `lift-disk-hygiene` | lift runs fill C: — DLL copies are ~0.5 GB each, mutation trials can blow RAM into the pagefile; delete copies | `headless-engine.md` | 9/9 |
| `line-endings` | AI_TacticsMod files mix LF/CRLF per file; never sed -i, python newline='' both ways, compare diff --stat with  | `mod-build-install.md` | 8/8 |
| `local-git-parallel` | AI_TacticsMod has a local-only git (source dirs only); parallelize independent work in sibling worktrees with  | `mod-build-install.md` | 5/5 |
| `military-takeover-goal` | Combat DLL redesign goal (user 2026-12-01) — the mod takes over all computer military action; combat armies so | `combat-ai-goals.md` | 8/8 |
| `mod-dev-lessons` | User wants mod-dev trial and error documented so it is not repeated — docs/MOD_DEV_LESSONS.md is the place; re | `mod-diagnosis.md` | 3/3 |
| `mod-fixed-rng` | User direction 12-02 — the mod fixes the game's RNG seeds and isolates screen-only rolls so original recording | `headless-engine.md` | 4/4 |
| `native-ui-buttons` | New in-game buttons must be native game UI cloned from a neighbouring native button; follow docs/UI_ADD_GUIDE. | `side-projects.md` | 12/12 |
| `new-source-ownership` | a new src/ file must be added to development/features.json owns+sources; feature-only checks miss it, dll-spli | `mod-build-install.md` | 4/4 |
| `no-ab-measurement` | User hates A/B measurement runs (toggle a switch, play twice); measure cost in ONE run with CPU trace + precis | `mod-diagnosis.md` | 3/3 |
| `no-fps-changes` | Since 2026-11-17 the mod must not change the game's FPS (no 120 fps, no present uncap); the user's laptop can' | `mod-hard-rules.md` | 3/3 |
| `no-repeat-dlc-privacy-note` | 대도서관 633a2bb·769ba68(보유 DLC 무장 정보) 개인정보 주의를 보고마다 되풀이하지 말 것 — 사용자가 이미 앎(12-03) | `user-working-style.md` | 3/3 |
| `no-session-fanout` | don't fan out multiple Claude sessions/agents for investigations or bug lists; usage melts — work inline, one  | `user-working-style.md` | 3/3 |
| `opus-worker-split` | With the Opus worker running, Claude also does part of the work itself in parallel (about 2 of every 5 jobs),  | `user-working-style.md` | 3/3 |
| `orders-per-sun-rule` | Mod-led armies may get new orders only once per 순 (10 days, the AI turn); enemy detection range must scale wit | `mod-hard-rules.md` | 4/4 |
| `orig-knowledge-base` | 대도서관 = San14Library (docs/orig + origlib, own local git), split from the retired San14Sim on 2026-11-25 (San14 | `library-and-re.md` | 8/8 |
| `original-ai-elimination-pace` | 원작 AI끼리는 보통 4~6년 지나야 첫 멸망; 단 지재천리(시나리오 57)는 조조가 압도적이라 원작도 약 7년에 통일(사용자 12-02·12-03) — 헤드리스 긴 실행의 상식 검사 기준 | `combat-ai-goals.md` | 4/4 |
| `original-call-shapes` | Call original game functions only in the shapes the game itself uses; stability first where the mod touches or | `mod-hard-rules.md` | 3/3 |
| `patch-resilience` | San14 Steam patches shift all RVAs; mod moves to central address table + runtime signature/RTTI resolution (do | `mod-hard-rules.md` | 3/3 |
| `plan-xhigh-sonnet-impl` | Agent rule — since 2026-11-28 do the work inline, no Sonnet/san14-worker subagents (they drain usage fast); ki | `user-working-style.md` | 9/9 |
| `player-exclusion-off-original` | computer-only rules must never touch player direct or player-delegated corps; any feature off/DLL absent must  | `mod-hard-rules.md` | 5/5 |
| `progress-updates-and-library-writes` | headless conductor work — post short progress notes to the user between steps; record confirmed original-game  | `user-working-style.md` | 3/3 |
| `propose-before-implement` | Work flow — implementation request → read-only research → plain-language proposal → wait for confirm; then bat | `user-working-style.md` | 7/7 |
| `rea-mcp-disabled` | REA on the unpacked original EXE allowed since user 2026-11-26, but it re-runs the same Ghidra 12.1.4 analysis | `library-and-re.md` | 4/4 |
| `release-credits` | Every release must credit features borrowed from other mods (삼갤 통합모드/삼갤 주딱) in README, 읽어주세요.txt and installer | `release-publish.md` | 5/5 |
| `request-checklist` | keep AI_TacticsMod/development/USER_REQUESTS.md as the live checklist of user requests; update on every new re | `user-working-style.md` | 3/3 |
| `research-session-handoff-1201` | San14Library research session (rules/grading for headless engine) stopped 2026-12-01 by user (usage); state an | `headless-engine.md` | 12/12 |
| `research-session-role` | 조사 세션은 지휘 세션 질문에 답만 한다; 모드 변경 제안·결정 질문을 사용자에게 되풀이하지 말 것 (12-03) | `headless-engine.md` | 3/3 |
| `restore-rules-not-fit-recordings` | headless direction = discover game rules and how the original decides, restore them fast; turn grading vs reco | `headless-engine.md` | 5/5 |
| `rollback-scope` | When the user says \"지워/되돌려\" after a failed attempt, remove only the improvements Claude proposed; keep resea | `mod-diagnosis.md` | 3/3 |
| `rule-dup-check` | Before writing a San14Library rule, check existing definitions in rules/*.cpp AND recon/gen_tier0.cpp AND reco | `headless-engine.md` | 3/3 |
| `scalable-mod-goal` | North-star (2026-11-07): each feature = independent mod with manifest; installer = mod manager; new mod only n | `side-projects.md` | 4/4 |
| `scenario-editor-mod` | 시나리오 편집기(맵 에디터) = AI 모드와 독립된 모드, 같은 dinput8 로더, 원작 파일 보존·덧붙여 읽기, 실제 3D 지도 위 편집 (사용자 2026-11-30) | `side-projects.md` | 11/11 |
| `shared-repo-atomic-commit` | In San14Library (several sessions commit at once), stage and commit in ONE command with explicit paths; a stag | `mod-build-install.md` | 4/4 |
| `steam-latest-only` | Since 2026-11-06 the mod targets only the latest Steam build; old build 1fbe6be7 support is no longer required | `mod-hard-rules.md` | 4/4 |
| `token-reading-habits` | token-saving reading habits — Grep then ranged Read, no shell file dumps, capped command output (user 2026-11- | `user-working-style.md` | 10/10 |
| `torrent-foam-plan` | 격류 foam shipped in v14.1 (2026-10-30) using the 35 original effects; reserve pool abandoned — the KIDS foam li | `side-projects.md` | 3/3 |
| `ui-follows-feature` | A feature's UI must move with the feature — if the feature/DLL isn't installed at runtime, its UI must fall ba | `mod-hard-rules.md` | 5/5 |

## 3. 저장소 문서 정리 (2026-12-09)

| 문서 | 한 일 |
|---|---|
| `development/HANDOFF_MULTIPLAY_20261124.md` | 끝난 인계 메모 → `development/archive/docs_20261209/` |
| `development/BACKEND_DESIGN_BRIEF.md` | 퇴역한 Fable 설계 지시서 초안 → `development/archive/docs_20261209/` |
| `development/proposals/2026-12-08_guidance_for_SAN_project.md` | 적용 끝난 정리안 → `development/archive/docs_20261209/` |
| `docs/MULTIPLAYER_DESIGN.md` | 퇴역 표시(features.json이 가리켜 자리 유지) |
| `development/SIMULATOR_DESIGN.md`, `REPLAY_TRACE_PROPOSAL.md`, `HETERO_FIELD_COMMAND_DESIGN.md`, `CORPS_AI_RESEARCH_LIST.md` | 기록용 표시 + 지금 기준 문서 링크(소스·도구가 가리켜 자리 유지) |
| `development/FUNCTION_AUDIT.md`, `docs/MODULARIZATION_PLAN.md`, `docs/LAYOUT_DLL_COMPAT_DESIGN.md` | 옛 기준 표시 |
| `docs/FEATURE_RULES.md`, `MODDER_COMPAT.md`, `RUNTIME_SMOKE.md`, `PUBLISH.md`, `README.md` | 퇴역 DLL·옛 기능 수를 지금 사실로 고침 |
| `docs/WORKFLOW.md`, `CHECKS.md`, `CCZ_COMBAT.md`, `CCZ_SPRITES.md`, `AGENT_WORKER.md` | 옛 총괄 세션·작업자 규칙을 지금 규칙으로 |
| `development/USER_REQUESTS.md` | 12-08 정리(465 KB·906줄 → 22.8 KB, 원문 보관 `archive/USER_REQUESTS_2026-10_12.md`; 12-09에 옛 906줄이 보관 파일에 빠짐없이 있음을 줄 단위로 대조) 유지. 12-09 UI 요청 10줄·운영 줄 추가, 전투 절에 잘못 들어간 원작식 UI 줄을 UI 절로 이동 |

손대지 않은 것: 기능 설계 문서 본문(MANUAL_DUEL·COMBAT_REDESIGN·SCENARIO_EDITOR 등, 지금 작업 중), 생성 문서(MODULES·FEATURE_SWITCHES·CURRENT — 생성기가 다시 씀), 변경 이력(CHANGES_ALL·RELEASE_NOTES·LOCAL_BUILDS — 그때 사실 기록), MOD_DEV_LESSONS(교훈은 옛 사례도 근거).
