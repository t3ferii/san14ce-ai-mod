// [diagnostics] army_mod_label, the combat side (user 2026-12-07, docs/COMBAT_REDESIGN.md 10.10): the label text of one army from
// the journal (army_journal, native_ai_core.inl), the mission table (military_layer::mission_of), the layer stage, the order layer's
// owner this 순 and the army's current order. Called by the convenience DLL on its UI thread through SAN14CombatDescribeArmy; it only
// reads (no game call but the name / goal getters, no write).
#include "base_roster.h"
#include "army_journal_shared.h"
namespace army_journal {
static const wchar_t *family_name(unsigned f) {
    static const wchar_t *const names[] = {L"없음", L"귀환", L"공성 레이어", L"조타", L"지역 수복", L"원정", L"시설 작업", L"규칙 취소", L"병참 중계점", L"긴급 사기"};
    return f < sizeof(names) / sizeof(*names) ? names[f] : L"?";
}
// order_layer write sites (docs/COMBAT_REDESIGN.md 10.7 point 3)
static const wchar_t *site_name(unsigned s) {
    switch (s) {
    case 1: return L"건설 대기"; case 2: return L"성벽 건설 취소"; case 3: return L"금지 건설 취소"; case 4: return L"성 공격";
    case 5: return L"수복 이동"; case 6: return L"조타 이동"; case 7: case 8: case 9: return L"조타 대기"; case 10: return L"요격 대기";
    case 11: return L"귀환"; case 12: return L"강제 공성"; case 13: return L"행군 전 건설 취소"; case 14: return L"작전 대기";
    case 16: return L"원정 이동"; case 17: return L"건설 명령"; case 18: return L"병참 차단 다시 쓰기"; case 19: return L"시설 파괴";
    case 20: return L"파괴 취소"; case 21: return L"중립 성벽 취소"; case 22: return L"방벽 해제"; case 23: return L"관문 공격";
    case 24: return L"대열 이동"; case 25: return L"대열 연쇄"; case 26: case 27: return L"경로 보정"; case 28: return L"레이어 이동";
    case 29: return L"레이어 대기"; case 30: return L"레이어 공격"; case 31: return L"레이어 적 공격"; case 33: return L"중계점 다시 쓰기";
    case 34: return L"중계점 점령"; case 35: return L"중계점 시작"; case 40: return L"조타 시작"; case 41: return L"수복 시작";
    case 42: return L"요격 시작"; case 44: return L"레이어 구성원";
    default: return L"쓰기";
    }
}
static const wchar_t *action_name(unsigned a) {
    switch (a) {
    case 0: return L"없음"; case 1: return L"이동"; case 2: return L"입성"; case 4: return L"성 공격"; case 5: return L"관문 공격";
    case 6: return L"시설 공격"; case 7: return L"부대 공격"; case 8: return L"건설"; case 9: return L"건설 계속"; case 11: case 12: return L"퇴각";
    case 13: return L"대기"; case 14: return L"칸 이동";
    default: return nullptr;
    }
}
static const wchar_t *mission_name(unsigned k) {
    static const wchar_t *const names[] = {L"없음", L"공성 군세", L"지역 수복", L"조타 요격", L"관문 요격", L"공성 분견대", L"방벽 동행"};
    return k < sizeof(names) / sizeof(*names) ? names[k] : L"?";
}
static void put_date(wchar_t *out, size_t cap, int day) {   // day = year * 360 + (month - 1) * 30 + (day - 1)
    if (day < 0) { wcsncpy_s(out, cap, L"?", _TRUNCATE); return; }
    swprintf_s(out, cap, L"%d.%d.%d", day / 360, day % 360 / 30 + 1, day % 30 + 1);
}
static void put_hex(wchar_t *out, size_t cap, unsigned hex);
// A region's name (region +0x10, as the military report's city_name: the castle's hex -> its region).
static const wchar_t *region_name(unsigned area) {
    Obj place = area && area <= 500 ? table(0x6CAF0, area, 500) : nullptr;
    return valid(place) ? reinterpret_cast<const wchar_t *>(place + 0x10) : L"?";
}
static const wchar_t *city_name(unsigned id) {
    if (!base_roster::base(id) || !world()) return L"?";
    Obj city = fn<Obj(__fastcall *)(Obj, unsigned)>(GA(GA_32E3B0))(world(), id);
    if (!valid(city)) return L"?";
    const unsigned hex = fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F190))(city);
    Obj tile = hex < 48400 ? table(0xE270, hex, 48399) : nullptr;
    return valid(tile) ? region_name(word(tile, 0x12)) : L"?";
}
// Group kind (+0x14) and how its target (+0x16) reads (KB ai/roles.md 6-2: 1/19 a caution-troops id, 3/13/14/15/16/21/23 a region,
// 5 a hex, 7 the representative's hex, 0x15 a region centre hex, 0x17 a key region, 2/8/9/10/11/22 a castle / gate).
static void group_text(unsigned mode, unsigned target, wchar_t *out, size_t cap) {
    wchar_t where[64];
    switch (mode) {
    case 1: case 19: swprintf_s(out, cap, L"요격 · 경계군세 %u(적 부대 묶음)", target); return;
    case 4: case 20: swprintf_s(out, cap, L"시설 공격 · 대상 %u", target); return;
    case 5: put_hex(where, 64, target); swprintf_s(out, cap, L"건설 · %s", where); return;
    case 7: put_hex(where, 64, target); swprintf_s(out, cap, L"신규·대기 · %s", where); return;
    // 2026-12-07 (KB rulebase.md 4절: 0 일반, 6 이동(칸), 12 수송, 17 귀환(도시), 18 귀환(관문); target = a building number / hex)
    case 0: swprintf_s(out, cap, L"일반(종류 0) · %s", base_roster::base(target) ? city_name(target) : L"-"); return;
    case 6: put_hex(where, 64, target); swprintf_s(out, cap, L"이동·집결 · %s", where); return;
    case 12: swprintf_s(out, cap, L"수송 · 목표 %s", base_roster::base(target) ? city_name(target) : L"-"); return;
    case 17: swprintf_s(out, cap, L"귀환(도시) · %s", base_roster::base(target) ? city_name(target) : L"-"); return;
    case 18: swprintf_s(out, cap, L"귀환(관문) · %s", base_roster::base(target) ? city_name(target) : L"-"); return;
    case 3: case 13: case 14: case 15: case 16: case 21: case 23:   // a region number (365A0), or the 2AB90 / 28030 region centre hex
        if (target > 500) { put_hex(where, 64, target); swprintf_s(out, cap, L"지역 행동(종류 %u) · %s", mode, where); }
        else swprintf_s(out, cap, L"지역 행동(종류 %u) · %s", mode, region_name(target));
        return;
    case 2: case 8: case 9: case 10: case 11: case 22:
        swprintf_s(out, cap, L"공격(방식 %u) · 목표 %s", mode, base_roster::base(target) ? city_name(target) : L"-"); return;
    default: swprintf_s(out, cap, L"종류 %u · 값 %u", mode, target); return;
    }
}
static void put_hex(wchar_t *out, size_t cap, unsigned hex) {
    if (hex >= 48400) { wcsncpy_s(out, cap, L"-", _TRUNCATE); return; }
    swprintf_s(out, cap, L"(%u,%u)", hex % 220, hex / 220);
}
// The order now: action, target, relays; and whether the mod wrote it (snapshot) or the original changed it since.
static unsigned describe(unsigned id, wchar_t *out, unsigned cap) {
    if (!on() || !out || cap < 64 || !id || id > 500 || !world()) return 0;
    Obj a = table(0x7E838, id, 500);
    if (!valid(a)) return 0;
    std::wstring text;
    wchar_t line[256], tmp[64];
    const unsigned force = army_force(a), player = player_force();
    const bool computer = computer_side_army(a);
#ifdef SORTIE_FORMATION
    const unsigned mission = computer ? military_layer::mission_of(a) : 0u;
#else
    const unsigned mission = 0;
#endif
    // 1. who commands it
    if (force && force == player) text += L"[플레이어 부대] 모드 지휘 없음";
    else if (tribe_force_id(force)) text += L"[이민족] 원작 지휘";
    else if (a[0x10] == 2) text += L"[원작 지휘] 수송대 (모드 대상 아님: 사용자 결정 「원작의 수송이나 그런거 빼고」)";
    else if (!computer) text += L"[원작 지휘] 모드 대상 아님";
    else if (mission) { swprintf_s(line, L"[모드 지휘] %s", mission_name(mission)); text += line; }
    else text += L"[원작 지휘] 모드 임무 없음";
    Obj troops = table(0x7F8D8, word(a, 0x58), 500);
    if (valid(troops)) {
        wchar_t group[128];group_text(word(troops, 0x14), word(troops, 0x16), group, 128);
        swprintf_s(line, L"\n군세: %s", group);
        text += line;
    }
#ifdef SORTIE_FORMATION
    if (mission == military_layer::kSiegeMission && valid(troops)) {
        const unsigned gid = word(a, 0x58);
        if (gid && gid <= 500) {
            static const wchar_t *const stages[] = {L"진군", L"건설", L"대기(요새 버프)", L"공격"};
            const unsigned s = military_layer::missions[gid].stage;
            swprintf_s(line, L"\n지금: 레이어 %s 단계", s < 4 ? stages[s] : L"?");
            text += line;
        }
    }
#endif
    // 2. departure
    Entry e;
    AcquireSRWLockShared(&lock);
    const Entry &live = entries[id];
    const bool same = live.root == world() && live.army == a && live.commander == word(a, 0x12);
    if (same) e = live;
    ReleaseSRWLockShared(&lock);
    if (same && e.origin_day >= 0) { put_date(tmp, 64, e.origin_day); swprintf_s(line, L"\n출진: %s · %s", e.origin, tmp); }
    else swprintf_s(line, L"\n출진: 불러오기 전 출진(이유 모름)");
    text += line;
    // 3. the order now and who wrote it
    const unsigned act = a[0x37], kind = a[0x38], target = word(a, 0x3A);
    const wchar_t *an = action_name(act);
    wchar_t act_text[32];
    if (an) wcsncpy_s(act_text, an, _TRUNCATE); else swprintf_s(act_text, L"행동 %u", act);
    if (kind == 9) put_hex(tmp, 64, target);
    else if (kind == 5) swprintf_s(tmp, L"%s", city_name(target));
    else if (kind == 6) swprintf_s(tmp, L"%s", city_name(target + 51));
    else if (kind == 0x1B) swprintf_s(tmp, L"부대 %u", target);
    else if (kind == 0xB) swprintf_s(tmp, L"시설 %u", target);
    else swprintf_s(tmp, L"%u:%u", kind, target);
    bool mod_now = false;
    if (same && e.write_day >= 0) {
        mod_now = e.act == act && e.kind == kind && e.target == target;
        for (unsigned r = 0; r < 5 && mod_now; ++r) mod_now = e.relay[r] == word(a, 0x2C + r * 2);
    }
    if (mod_now) {
        wchar_t when[32]; put_date(when, 32, e.write_day);
        swprintf_s(line, L"\n명령: %s → %s · 모드(%s · %s, %s)", act_text, tmp, family_name(e.family), site_name(e.site), when);
    } else if (same && e.write_day >= 0) {
        wchar_t when[32]; put_date(when, 32, e.write_day);
        swprintf_s(line, L"\n명령: %s → %s · 원작이 다시 씀 (모드 마지막: %s · %s, %s)", act_text, tmp, family_name(e.family),
                   site_name(e.site), when);
    } else swprintf_s(line, L"\n명령: %s → %s · 원작", act_text, tmp);
    text += line;
    // 4. relays
    text += L"\n중계점:";
    bool any = false;
    for (unsigned r = 0; r < 5; ++r) {
        const unsigned h = word(a, 0x2C + r * 2);
        if (h >= 48400) continue;
        put_hex(tmp, 64, h); text += L" "; text += tmp; any = true;
    }
    if (!any) text += L" 없음";
    // 5. the family that holds the army this 순
    if (computer) {
        const unsigned own = order_layer::owner(id, game_day());
        swprintf_s(line, L"\n이번 순 담당: %s", own ? family_name(own) : L"없음(원작)");
        text += line;
    }
    // 6. the last decisions
    if (same && e.count) {
        text += L"\n최근:";
        for (unsigned k = 0; k < e.count; ++k) {
            const unsigned at = (e.head + kLines - e.count + k) % kLines;
            put_date(tmp, 64, e.line_day[at]);
            swprintf_s(line, L"\n %s %s", tmp, e.line[at]);
            text += line;
        }
    }
    const size_t n = (std::min)(text.size(), static_cast<size_t>(cap - 1));
    wmemcpy(out, text.c_str(), n); out[n] = 0;
    return static_cast<unsigned>(n);
}
}   // namespace army_journal
static unsigned __cdecl SAN14CombatDescribeArmy(unsigned version, unsigned army, wchar_t *out, unsigned capacity) {
    COST_SCOPE("SAN14CombatDescribeArmy");
    if (version != kArmyJournalVersion || !enabled) return 0;
    return army_journal::describe(army, out, capacity);
}
