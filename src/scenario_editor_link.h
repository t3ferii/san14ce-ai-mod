#pragma once
// Convenience side of the scenario editor session (user 2026-12-02 v4 「원래 UI가 다 나오잖아」): the editor's session is true while its
// edit panel stands (300 ms heartbeat of the edit frame). Convenience hides its own strategy-screen parts while it is true (advisor briefing
// drawing and input, 탐색/포상위임 buttons). Without the editor DLL (or with it disabled) this is always false and nothing changes. Any
// thread: the advisor overlay asks from Present and the window procedure.
// 2026-12-12: the editor offers the session as editor.session v1 on SAN14_Host.dll's service broker (service_contracts.h); the table is
// looked up again whenever the broker changed, so the load order of the two DLLs does not matter (Host logs the registration:
// host_service). Without Host or without the provider: false (host_links.h).
#include "host_links.h"
namespace scenario_editor_link {
inline host_links::Session &session() {static host_links::Session s;return s;}
inline bool active() {return session().active();}
}
