// What the combat DLL does while sam14's 이민족 모드 runs and lets the computer take tribe castles (compat_ijok.h; approved 2026-12-16,
// refactor1214-48). Three rules of ours leave the tribes out; each asks one question here and stays exactly as it was when the answer is no
// (that DLL is not loaded, refused itself, or has AiAttackTribes 0):
//   campaign_saturated_departures  a city of 70,000+ may pick a tribe castle nearer than the nearest enemy castle (nearer_castle)
//   military_layer::owned          an attack group on a tribe castle is led by the mod like one on any hostile castle (open)
//   officer_rotation::front_cities, trade_hire::front_city   a city next to such a tribe's land counts as a front (open)
// "Such a tribe" is that mod's own rule: independent (force +0x194 = 0) and, in its mode 1, no close friend. Computer forces 1..45 only.
//
// And one slot both mods need (refactor1214-52, in game 2026-12-16): the condition callback 1B98D10, on which our daily tick of every computer
// force rides (bt_condition -> retake_adjacent_tick). That mod puts its function there some seconds after the start, we only at the first
// army decision, and patch_pointer refuses a slot that no longer holds the original: the saturated sorties, the tribe attack, the officer
// rotation, the retakes, the intercepts and the trade all stood still for the whole run. chain_slot puts ours in front and keeps theirs as
// the next one. It answers two conditions (4C, 4D) itself and hands every other one on with the same arguments, it writes the slot only
// once, and when it comes after us it chains onto ours by itself, so neither order makes a loop.
namespace compat_ijok {
// `next` is set before the slot shows our function: another thread may run it at once.
template <class F> static bool chain_slot(unsigned rva, F replacement, F *next) {
    auto slot = reinterpret_cast<void **>(patch_journal::cell(image + rva));
    void *theirs = *slot, *ours = reinterpret_cast<void *>(replacement);
    DWORD old = 0, restored = 0;
    if (!owns(theirs) || !VirtualProtect(slot, 8, PAGE_READWRITE, &old)) return false;
    *next = reinterpret_cast<F>(theirs);
    const bool done = InterlockedCompareExchangePointer(slot, ours, theirs) == theirs;
    VirtualProtect(slot, 8, old, &restored);
    if (done) patch_journal::note(patch_journal::kPointer, image + rva, &theirs, &ours);
    return done;
}
enum Why : unsigned { kOpen = 0, kOff = 1, kNotTribe = 2, kNotComputer = 3, kDependent = 4, kFriend = 5, kPeace = 6, kTooFar = 7, kTooStrong = 8 };
static Why judge(unsigned own, unsigned owner) {
    if (!tribe_force_id(owner)) return kNotTribe;
    const unsigned mode = attack_mode();
    if (!mode) return kOff;
    if (!own || own > 45 || !computer_side_force(own)) return kNotComputer;
    Obj force = table(0xDF30, own, 51), tribe = table(0xDF30, owner, 51);
    if (!valid(force) || !valid(tribe)) return kNotComputer;
    if (tribe[0x194]) return kDependent;
    if (mode == 1 && fn<unsigned char(__fastcall *)(Obj, Obj)>(GA(GA_2AF940))(force, tribe) == 5) return kFriend;
    return kOpen;
}
static bool open(unsigned own, unsigned owner) { return judge(own, owner) == kOpen; }
// A tribe castle nearer to `source` than `best` hexes whose garrison the soldiers that can leave reach, or null = the caller's own pick
// stands. The soldiers are part of the choice: a castle that is too strong never takes the place of an ordinary target.
[[maybe_unused]] static Obj nearer_castle(unsigned own, unsigned source, unsigned source_hex, unsigned sendable, int best) {
    if (!attack_mode() || source_hex >= 48400) return nullptr;
    Obj picked = nullptr;
    for (unsigned city = 47; city <= 51; ++city) {   // the five tribes' own castles
        Obj castle = city == source ? nullptr : campaign_goal(city);
        if (!castle) continue;
        const unsigned owner = intercept_base_owner(castle), garrison = dword(castle, 0x3C);
        const unsigned hex = fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F190))(castle);
        int range = 0;
        Why why = judge(own, owner);
        if (why == kNotTribe) continue;   // taken: an ordinary castle now, the caller's own loop has seen it
        if (why == kOpen && !fn<int(__fastcall *)(unsigned, unsigned)>(GA(GA_2CC630))(own, owner)) why = kPeace;
        if (why == kOpen) {
            range = hex < 48400 ? distance(source_hex, hex) : best;
            why = range >= best ? kTooFar : !enough(sendable, garrison) ? kTooStrong : kOpen;
        }
        // army = source city | castle << 8 | why << 16, value = the castle's soldiers, hex = soldiers that can leave
        log_event("compat_ijok_castle", source | (city << 8) | (static_cast<unsigned>(why) << 16), garrison, sendable);
        if (why == kOpen) { best = range; picked = castle; }
    }
    return picked;
}
}
