#pragma once
// Part bits of core.stage "modpack" (src/modpack_stage.h asks, src/package_modpack.cpp answers). The result keeps the meaning of the moved
// functions: prepare_modpack and publish_modpack in native_modpack.inl. Stage "traits9" has one part, bit 0.
namespace modpack_parts {
enum : unsigned {kStats=1,kGrowth=2,kCollab=4,kScenery=8};
constexpr unsigned pack(bool stats,bool growth,bool collab,bool scenery) {
    return (stats?kStats:0u)|(growth?kGrowth:0u)|(collab?kCollab:0u)|(scenery?kScenery:0u);
}
}
