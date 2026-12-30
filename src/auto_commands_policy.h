// [game_flow] auto-commands pure policy (2026-11-09, user request): no game addresses, native calls or logging.
// Kept in its own header so the unit-test shell can exercise the decision table without the adapter.
#pragma once
#include <algorithm>
#include <vector>
namespace auto_commands_policy {
// Award decision for one base. 3 = nothing to do (no eligible officer), 2 = stop (no command
// tickets left for the force), 1 = skip this base (not enough gold for its officers), 0 = issue.
inline int reward_decision(int n, int gold, int tokens) {
    if (n <= 0) return 3;
    if (tokens < 1) return 2;
    if (gold < 100 * n) return 1;
    return 0;
}
inline int clamp_threshold(int value) { return value < 0 ? 0 : value > 100 ? 100 : value; }
// user 2026-11-09: one award for the whole force at the ruler's base. No ticket -> nobody; otherwise the lowest
// loyalty first (ties by id) as far as the base gold pays 100 each, at most 300 officers.
// user 2026-12-25 「돈을 항상 태수 포상에 우선해서 쓰도록해」: every eligible 태수 is paid before anyone else, whatever the loyalty.
struct RewardCandidate { unsigned short id; unsigned char loyalty; bool governor = false; };
inline std::vector<unsigned short> reward_pick(std::vector<RewardCandidate> list, int gold, int tokens) {
    std::vector<unsigned short> out;
    if (tokens < 1 || gold < 100) return out;
    std::sort(list.begin(), list.end(), [](const RewardCandidate &a, const RewardCandidate &b) {
        if (a.governor != b.governor) return a.governor;
        return a.loyalty != b.loyalty ? a.loyalty < b.loyalty : a.id < b.id;
    });
    const size_t afford = static_cast<size_t>(gold / 100);
    for (const auto &c : list) {
        if (out.size() >= afford || out.size() >= 300) break;
        out.push_back(c.id);
    }
    return out;
}
// 자동탐색 설정 세 개(2026-11-09, PW24b). 세이브 블록에는 int 세 개로 저장된다: +0x17B0 탐색 범위(0..3),
// +0x17B8 무장 기준, +0x17B4 지역. 화면의 드롭다운 표시 순서가 저장값과 다르고 목록마다 회전이 달라서
// 양방향 매핑을 여기에 명시한다(근거: confirms 734620 저장-back, enter 727000 복원).
// 두 번째 목록: 저장 0->위젯2, 1->0, 2->1 / 위젯 0->저장1, 1->2, 2->0.
// 세 번째 목록: 저장 0,1->위젯0, 2->1 / 위젯 0->저장1, 1->2, 그 밖은 저장값 유지.
struct SearchSettings { int scope; int basis; int region; };   // save form
struct SearchWidgets { int scope; int basis; int region; };    // dropdown index form
inline int clamp_scope(int value) { return value < 0 ? 0 : value > 3 ? 3 : value; }
inline int basis_from_save(int save) { return save == 1 ? 0 : save == 2 ? 1 : 2; }
inline int basis_to_save(int widget) { return widget == 0 ? 1 : widget == 1 ? 2 : 0; }
inline int region_from_save(int save) { return save == 2 ? 1 : 0; }
inline int region_to_save(int widget) { return widget == 1 ? 2 : 1; }
inline SearchWidgets widgets_from_save(SearchSettings save) {
    return SearchWidgets{clamp_scope(save.scope), basis_from_save(save.basis), region_from_save(save.region)};
}
// `current` supplies the third list's unchanged case (the native save-back leaves other widget values alone).
inline SearchSettings save_from_widgets(SearchWidgets widget, SearchSettings current) {
    SearchSettings save;
    save.scope = clamp_scope(widget.scope);
    save.basis = basis_to_save(widget.basis);
    save.region = (widget.region == 0 || widget.region == 1) ? region_to_save(widget.region) : current.region;
    return save;
}
// How many officers one pass may issue: the first min(count, tokens) of the candidate list, 0 when either is empty.
inline int search_take(int count, int tokens) {
    if (count <= 0 || tokens <= 0) return 0;
    return count < tokens ? count : tokens;
}
// Game day (30-day months, day 1 -> multiple of 30) to its 10-day turn; -1 stays -1.
inline int turn_of(int day) { return day < 0 ? -1 : day / 10; }
// True once per turn. A missing date (-1) keeps the per-call behaviour (always true) so no search is lost.
inline bool turn_changed(int turn, int &last) {
    if (turn < 0) return true;
    if (turn == last) return false;
    last = turn;
    return true;
}
// True once for a new game day; a missing date (-1) never runs. The caller keeps `last` in memory.
inline bool date_changed(int day, int &last) {
    if (day < 0 || day == last) return false;
    last = day;
    return true;
}
// ---- 위임 설정 (user 2026-12-08) ----
// 의리: 무장 +0x16C s16 내면값 -20..20 (San14Library structs.md PERSON +0x16A 칸 1). 게임 화면의 ★1..5 = (값+30)/10.
inline int loyalty_stars(int raw) {
    const int v = raw < -20 ? -20 : raw > 20 ? 20 : raw;
    return (v + 30) / 10;
}
// 포상 기준 (user 2026-12-08 「공통 숫자 하나 고르고 … 의리칸 아래에 숫자 하나씩 … 입력 없으면 공통값」, 「태수는 … 내가 선택한 성의
// 태수에 한해서 기준값 이하면 포상」): 의리 단계마다 기준(kCommon = 입력 없음 → 공통 기준), 고른 성·관문의 태수는 의리와 무관하게 태수 기준.
// 충성 100은 포상하지 않는다. 숫자 입력기의 「공통」 버튼(원작 「최대」 자리)은 kInputCommon을 돌려준다.
const int kCommon = 255, kInputCommon = 101;
// 기본 충성 기준 97 (user 2026-12-08 「충성도 기본값은 97로」), 태수만 99 (user 2026-12-25 「태수 포상기준 기본값을 99로 바꾸고」:
// 구호탄랑은 충성 98 이하 태수면 의리와 무관하게 통하고 100이면 막힌다, 원작 1EC1C0). 저장된 세이브의 값은 그대로 읽는다. 단
// 태수 기준이 99가 되기 전 파일([51] = 0)이고 모든 기준이 그때 기본값(97·공통·97) 그대로이면 태수 99로 읽는다(audit1226, 손대지 않은 세이브).
struct RewardRule { int common = 97; int stars[5] = {kCommon, kCommon, kCommon, kCommon, kCommon}; int governor = 99; };
inline int clamp_rule_value(int v) { return v == kCommon || v == kInputCommon ? kCommon : clamp_threshold(v); }
inline int reward_limit(int stars, bool chosen_governor, const RewardRule &rule) {
    if (chosen_governor) return clamp_threshold(rule.governor);
    const int s = stars < 1 ? 1 : stars > 5 ? 5 : stars;
    const int v = rule.stars[s - 1];
    return v == kCommon ? clamp_threshold(rule.common) : clamp_threshold(v);
}
inline bool reward_eligible(int loyalty, int stars, bool chosen_governor, const RewardRule &rule) {
    return loyalty < 100 && loyalty <= reward_limit(stars, chosen_governor, rule);
}
// 탐색 제외 (user 2026-12-08 「제외도시 진류 고르면 소속이 진류인 무장들은 탐색 안하게」): 고른 무장, 또는 소속 거점(무장 +0xE2)이 고른 거점.
inline bool search_excluded(unsigned short id, unsigned base, const std::vector<unsigned short> &officers, const std::vector<unsigned char> &bases) {
    return std::find(officers.begin(), officers.end(), id) != officers.end() ||
           (base && base < 256 && std::find(bases.begin(), bases.end(), static_cast<unsigned char>(base)) != bases.end());
}
// 세이브별 사이드카 .autocmd.
//  v1(44바이트): "ACMD", 1, 패드 3, 바인딩 32, 탐색, 포상, 충성 기준, 패드.
//  v2(local437, 가변): … [42] 충성 기준 [43] 의리★ [44] 태수★ [45] 도시 수 [46..47] 무장 수, 도시들, 무장들.
//  v3(가변): "ACMD", 3, 패드 3, 바인딩 32, [40] 탐색 [41] 포상 [42] 공통 기준 [43..47] 의리 1..5 기준(255 = 공통) [48] 태수 기준
//  [49] 제외 거점 수 [50] 태수 거점 수 [51] 기준 판(1 = 태수 99 뒤, 옛 모드는 0) [52..53] 제외 무장 수(u16 LE), 그다음 제외 거점(u8), 태수 거점(u8), 제외 무장(u16 LE).
//  v1·v2를 읽으면: 충성 기준 → 공통 기준, v2의 도시 → 제외 거점, 무장 → 제외 무장, 의리 기준은 모두 공통, 태수 거점 없음.
struct SideState {
    bool search = false, reward = false;
    RewardRule rule;
    std::vector<unsigned char> bases, governors;
    std::vector<unsigned short> officers;
};
const size_t kSideV1 = 44, kSideV2Head = 48, kSideHead = 54, kSideMax = 54 + 255 + 255 + 2 * 6001;
inline std::vector<unsigned char> side_encode(const SideState &s, const unsigned char binding[32]) {
    const size_t bases = s.bases.size() < 255 ? s.bases.size() : 255, governors = s.governors.size() < 255 ? s.governors.size() : 255;
    const size_t officers = s.officers.size() < 6001 ? s.officers.size() : 6001;
    std::vector<unsigned char> b(kSideHead + bases + governors + 2 * officers, 0);
    b[0] = 'A'; b[1] = 'C'; b[2] = 'M'; b[3] = 'D'; b[4] = 3;
    for (int i = 0; i < 32; ++i) b[8 + i] = binding[i];
    b[40] = s.search ? 1 : 0; b[41] = s.reward ? 1 : 0;
    b[42] = static_cast<unsigned char>(clamp_threshold(s.rule.common));
    for (int i = 0; i < 5; ++i) b[43 + i] = static_cast<unsigned char>(clamp_rule_value(s.rule.stars[i]));
    b[48] = static_cast<unsigned char>(clamp_threshold(s.rule.governor));
    b[49] = static_cast<unsigned char>(bases); b[50] = static_cast<unsigned char>(governors); b[51] = 1;
    b[52] = static_cast<unsigned char>(officers & 0xFF); b[53] = static_cast<unsigned char>(officers >> 8);
    size_t at = kSideHead;
    for (size_t i = 0; i < bases; ++i) b[at++] = s.bases[i];
    for (size_t i = 0; i < governors; ++i) b[at++] = s.governors[i];
    for (size_t i = 0; i < officers; ++i) { b[at++] = static_cast<unsigned char>(s.officers[i] & 0xFF); b[at++] = static_cast<unsigned char>(s.officers[i] >> 8); }
    return b;
}
// false = not ours (magic, version, binding or size wrong); the caller then keeps the defaults.
inline bool side_decode(const unsigned char *b, size_t n, const unsigned char binding[32], SideState &out) {
    if (n < kSideV1 || b[0] != 'A' || b[1] != 'C' || b[2] != 'M' || b[3] != 'D') return false;
    for (int i = 0; i < 32; ++i) if (b[8 + i] != binding[i]) return false;
    SideState s;
    s.search = b[40] != 0; s.reward = b[41] != 0; s.rule.common = clamp_threshold(b[42]); s.rule.governor = s.rule.common;
    if (b[4] == 1) {
        if (n != kSideV1) return false;
    } else if (b[4] == 2) {
        if (n < kSideV2Head) return false;
        const size_t cities = b[45], officers = static_cast<size_t>(b[46]) | (static_cast<size_t>(b[47]) << 8);
        if (n != kSideV2Head + cities + 2 * officers) return false;
        for (size_t i = 0; i < cities; ++i) s.bases.push_back(b[kSideV2Head + i]);
        for (size_t i = 0; i < officers; ++i)
            s.officers.push_back(static_cast<unsigned short>(b[kSideV2Head + cities + 2 * i] | (b[kSideV2Head + cities + 2 * i + 1] << 8)));
    } else if (b[4] == 3) {
        if (n < kSideHead) return false;
        const size_t bases = b[49], governors = b[50], officers = static_cast<size_t>(b[52]) | (static_cast<size_t>(b[53]) << 8);
        if (n != kSideHead + bases + governors + 2 * officers) return false;
        for (int i = 0; i < 5; ++i) s.rule.stars[i] = clamp_rule_value(b[43 + i]);
        s.rule.governor = clamp_threshold(b[48]);
        size_t at = kSideHead;
        for (size_t i = 0; i < bases; ++i) s.bases.push_back(b[at++]);
        for (size_t i = 0; i < governors; ++i) s.governors.push_back(b[at++]);
        for (size_t i = 0; i < officers; ++i) { s.officers.push_back(static_cast<unsigned short>(b[at] | (b[at + 1] << 8))); at += 2; }
    } else return false;
    if (b[4] < 3 || !b[51]) {   // written before the governors' own default
        bool plain = s.rule.common == 97 && s.rule.governor == 97;
        for (int v : s.rule.stars) plain = plain && v == kCommon;
        if (plain) s.rule.governor = RewardRule{}.governor;
    }
    out = s;
    return true;
}
// 목록에서 하나를 넣거나 뺀다. 반환: 이제 들어 있으면 true.
template <class T> inline bool toggle_member(std::vector<T> &list, T value) {
    auto at = std::find(list.begin(), list.end(), value);
    if (at != list.end()) { list.erase(at); return false; }
    list.push_back(value);
    return true;
}
}
