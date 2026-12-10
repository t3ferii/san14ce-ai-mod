# 퇴역: 위임 창 그림 영역 (local466~471, 2026-12-09 local472에서 뺌)

- `delegate_region_paint.h`: 위임 창 포상 칸·탐색 탭·고르기 목록을 GDI로 그려 D3D11에 복사하던 코드(`paint_reward`, `paint_search`, `paint_pick`, `render_pixels`).
- `ui_preview_tool.cpp`, `build_ui_preview_tool.ps1`: 위 그림을 게임 밖에서 PNG로 보던 도구.
- 뺀 이유: 사용자 「원작 ui로 하겠다고 했잖아」「안쓰는 코드 확실하게 분리해서 지우고 제대로 겹치는 코드 없이 그려」. 위임 창·고르기 창은 원작 노드만 쓴다(`docs/NATIVE_PANELS.md` 3-6).
- 빌드에 넣지 않는다. `tools/feature_deps.py`가 `src/`에서 이 이름들을 찾으면 실패한다.
