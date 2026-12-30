#pragma once
// core.runtime bridge_cell "adjacency_ramp.score" (2026-12-26): SAN14F_adjacency.dll puts its function here, the 2B2A90 hook of 숙련 설정
// (native_adjacency.inl) asks it with the original's score. Null (no DLL, refused) = the original's score.
namespace adjacency_ramp_bridge {inline int (*score)(int native);}
