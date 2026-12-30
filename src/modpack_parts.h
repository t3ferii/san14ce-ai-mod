#pragma once
// Part bits of core.stage "stats200" (kStats, kGrowth: what the scenario editor needs too) and "modpack" (kCollab, kScenery), edui1228-16
// (src/modpack_stage.h asks, src/package_modpack.cpp and src/scenario_editor_rows.cpp answer). The result keeps the meaning of the moved
// functions: prepare_… and publish_… in native_stats200.inl and native_modpack.inl. Stage "traits9" has one part, bit 0.
namespace modpack_parts {
enum : unsigned {kStats=1,kGrowth=2,kCollab=4,kScenery=8};
constexpr unsigned pack(bool stats,bool growth,bool collab,bool scenery) {
    return (stats?kStats:0u)|(growth?kGrowth:0u)|(collab?kCollab:0u)|(scenery?kScenery:0u);
}
constexpr unsigned kStatsStage=kStats|kGrowth,kModpackStage=kCollab|kScenery;
}
