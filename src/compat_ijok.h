#pragma once
// Compatibility with sam14's 이민족 모드 (SAN14_Ijok.dll, 0.4; docs/references/gallery_compat_20261210.md refactor1214-48). NOT a feature of
// this mod (user 2026-12-16 「이민족 모드 dll 감지하면 실행하는 호환코드로 작성해 우리 모드에는 넣지마」): no settings key, and every question
// below answers "no" while that DLL is not in the process, so nothing else in the mod changes without it.
// That mod lets the computer forces 1..45 take the castles of the independent tribes (46..50). It decides in the running game, some
// seconds after the start (its own thread waits for the world), and it exports what it decided, which is what is read here:
//   ij_status  0 / 7 = not decided yet, 1 = works, others = refused itself (another build of the game, a changed byte)
//   ij_on      1 = working
//   ij_ai_on   0 = the computer attacks no tribe, 1 = independent tribes except close friends (2AF940 = 5), 2 = every independent tribe
// A build without these names is judged by its own San14ModSettings.ini [Ijok] Enable (missing = 1) / AiAttackTribes (missing = 2).
#include <windows.h>
namespace compat_ijok {
enum State : unsigned { kAbsent = 0, kWaiting = 1, kRefused = 2, kRunning = 3 };
struct Seen { bool loaded, named; int status, on, ai, ini; };
inline State state_of(const Seen &s) {
    if (!s.loaded) return kAbsent;
    if (!s.named) return s.ini > 0 ? kRunning : kRefused;
    if (s.status == 0 || s.status == 7) return kWaiting;
    return s.status == 1 && s.on ? kRunning : kRefused;
}
// 0 = the computer attacks no tribe castle, 1 = the independent ones but close friends, 2 = every independent one.
inline unsigned mode_of(const Seen &s) {
    if (state_of(s) != kRunning) return 0;
    const int mode = s.named ? s.ai : s.ini;
    return mode <= 0 ? 0u : mode == 1 ? 1u : 2u;
}
// What a force sends (+5,000) must reach the castle's garrison (approved 2026-12-16 「보낼 병력 + 5,000 ≥ 이민족 성 병력」).
inline bool enough(unsigned sendable, unsigned garrison) { return static_cast<unsigned long long>(sendable) + 5000ull >= garrison; }
#ifdef TACTICS_FIXTURE
inline const Seen *seam;   // the fixtures' running mod
#endif
inline int ini_mode() {
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return 0;
    wchar_t *slash = wcsrchr(path, L'\\');
    if (!slash) return 0;
    *slash = 0;
    if (wcscat_s(path, L"\\San14ModSettings.ini")) return 0;
    if (!GetPrivateProfileIntW(L"Ijok", L"Enable", 1, path)) return 0;
    return static_cast<int>(GetPrivateProfileIntW(L"Ijok", L"AiAttackTribes", 2, path));
}
// The DLL is loaded or lies in the game folder (it may load after us). Only for our own diagnostics that must keep their hands off.
inline bool on_this_pc() {
    if (GetModuleHandleW(L"SAN14_Ijok.dll")) return true;
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return false;
    wchar_t *slash = wcsrchr(path, L'\\');
    if (!slash) return false;
    *slash = 0;
    return !wcscat_s(path, L"\\SAN14_Ijok.dll") && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}
inline Seen see() {
#ifdef TACTICS_FIXTURE
    return seam ? *seam : Seen{};
#else
    // Absent is asked again once a second (that mod's loader may bring it later); once seen it stays loaded for the whole run.
    static volatile LONG64 again;
    static volatile LONG loaded;
    static const volatile int *status, *on, *ai;
    static int from_ini;
    if (!InterlockedCompareExchange(&loaded, 0, 0)) {
        const LONG64 now = static_cast<LONG64>(GetTickCount64());
        if (now < InterlockedCompareExchange64(&again, 0, 0)) return Seen{};
        InterlockedExchange64(&again, now + 1000);
        const HMODULE peer = GetModuleHandleW(L"SAN14_Ijok.dll");
        if (!peer) return Seen{};
        status = reinterpret_cast<const volatile int *>(GetProcAddress(peer, "ij_status"));
        on = reinterpret_cast<const volatile int *>(GetProcAddress(peer, "ij_on"));
        ai = reinterpret_cast<const volatile int *>(GetProcAddress(peer, "ij_ai_on"));
        from_ini = ini_mode();
        InterlockedExchange(&loaded, 1);
    }
    Seen s{true, status && on && ai, 0, 0, 0, from_ini};
    if (s.named) { s.status = *status; s.on = *on; s.ai = *ai; }
    return s;
#endif
}
inline unsigned attack_mode() { return mode_of(see()); }
// `address` is code of that DLL (chain_slot in compat_ijok.inl): whatever else took a slot is not ours to follow.
#ifdef TACTICS_FIXTURE
inline const void *seam_code;   // the fixtures' function of the running mod
#endif
inline bool owns(const void *address) {
#ifdef TACTICS_FIXTURE
    return address && address == seam_code;
#else
    const HMODULE peer = GetModuleHandleW(L"SAN14_Ijok.dll");
    HMODULE holder = nullptr;
    return peer && address && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                                 static_cast<const wchar_t *>(address), &holder) && holder == peer;
#endif
}
}
