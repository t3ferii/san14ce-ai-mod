#pragma once
// Part bits of core.stage "merit" (src/merit_stage.h asks, merit_stage_prepare and merit_stage_publish in native_merit_links.inl answer).
// The result holds the parts that failed. prepare takes the first two, publish the others.
namespace merit_parts {
enum : unsigned {
    kGuards=1,      // prepare: the game's bytes and slots are the known ones (nothing is written)
    kLinks=2,       // prepare: the stub page and the links; publish: the links go in
    kIcPending=4,   // publish, with kLinks: 통합패치's start check is pending, so two links wait for kLate
    kLate=8,        // publish: those two, from the IC late worker
    kRestore=16,    // publish: takes the links back (a start that failed; the mod window's switch replays the journal row instead)
    kScrollStop=32  // publish: the biography's wheel hook ends (the mod window switched merit off)
};
}
