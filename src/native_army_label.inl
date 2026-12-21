// [diagnostics] army_mod_label, the convenience side (user 2026-12-07 「부대 깃발 우측에다가 이 부대가 뭐때문에 출진했고 무슨기능으로
// 움직이는지 로그처럼 보였으면 좋겠어 네모칸으로」, docs/COMBAT_REDESIGN.md 10.10). Like the original's hover panel, only for the army
// under the mouse: a box right of its flag with the text of SAN14CombatDescribeArmy (combat DLL, army_journal_shared.h).
// UI thread (map tick, 5 Hz): the hovered object 18E70()+0x110 (as damage_preview), an army (kind 27, vtable checked, display +0x148),
// its display position (+0x90) and the text. Present thread (overlay service): the camera ViewProj (as duel_multi / ccz_sprites), the
// flag point above the army, and a GDI-drawn box copied into the back buffer (as the unified overlay's button). Reads only; no game
// write, no new hook. Off, combat DLL absent or no text = nothing is drawn.
#include "host_links.h"   // combat.links (refactor stage 4.7)
#include <d3d11.h>
#include <cmath>
#include "army_journal_shared.h"
namespace army_label {
static constexpr float kFlagLift = 230.0f;   // world units above the army's display position where its flag stands (tune in game)
static constexpr unsigned kTextMax = 2048;
static SRWLOCK lock = SRWLOCK_INIT;
static wchar_t shown_text[kTextMax];
static float shown_pos[3];
static volatile LONG shown, generation;
static ULONGLONG next_read;
static DescribeArmy describe_fn;
static bool looked;
static DescribeArmy describe() {
    if (describe_fn || looked) return describe_fn;
    const auto combat_link = host_links::combat_fn(&San14CombatLinksV1::describe_army);   // combat.links (stage 4.7)
    if (!combat_link.loaded) return nullptr;   // not loaded yet: ask again next time
    looked = true;
    describe_fn = combat_link.fn;
    log_event(describe_fn ? "army_label_ready" : "army_label_missing", 0, 0, 0);
    return describe_fn;
}
static void hide() { InterlockedExchange(&shown, 0); }
// The hovered army, its position and its text, at most five times a second. The UI thread's map tick runs it while the map waits for
// the player; during the turn's progress and in demo play that tick stops, so the Present thread runs it instead (2026-12-07, user
// 「데모플레이 돌렸을때도 부대위에 마우스 올리면 (턴진행중에도) 볼 수 있게」). 18E70 returns a static singleton; the reads are guarded.
static SRWLOCK refresh_lock = SRWLOCK_INIT;
static volatile LONG64 last_map_tick;
static void refresh() {
    if (!mod_features.army_mod_label) { hide(); return; }
    if (!TryAcquireSRWLockExclusive(&refresh_lock)) return;   // the other thread is at it
    const ULONGLONG now = GetTickCount64();
    if (now < next_read) { ReleaseSRWLockExclusive(&refresh_lock); return; }
    next_read = now + 200;
    wchar_t text[kTextMax];
    float position[3];
    bool ok = false;
    Obj map = fn<Obj(__fastcall *)()>(GA(GA_18E70))();
    Obj hovered = map ? pointer(map, 0x110) : nullptr;
    if (valid(hovered) && pointer(hovered, 0) == image + GA(GA_1345458)) {   // an army record only
        Obj display = pointer(hovered, 0x148);
        if (display) {
            memcpy(position, display + 0x90, sizeof(position));
            if (std::isfinite(position[0]) && std::isfinite(position[1]) && std::isfinite(position[2])) {
                const unsigned id = fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F4A0))(hovered);
                DescribeArmy get = describe();
                ok = id && id <= 500 && table(0x7E838, id, 500) == hovered && get && get(kArmyJournalVersion, id, text, kTextMax);
            }
        }
    }
    if (ok) {
        AcquireSRWLockExclusive(&lock);
        if (wcscmp(text, shown_text)) { wcsncpy_s(shown_text, text, _TRUNCATE); InterlockedIncrement(&generation); }
        memcpy(shown_pos, position, sizeof(position));
        ReleaseSRWLockExclusive(&lock);
        InterlockedExchange(&shown, 1);
    } else hide();
    ReleaseSRWLockExclusive(&refresh_lock);
}
static void map_tick() {
    InterlockedExchange64(&last_map_tick, static_cast<LONG64>(GetTickCount64()));
    refresh();
}
static void refresh_guarded() {   // Present thread
    __try { refresh(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { hide(); }
}
static bool gate() { return mod_features.army_mod_label; }   // 2026-12-07: the Present thread may read the hover itself
// The camera (duel_multi read_cam_raw): ViewProj at +0x1340 + 60 floats of the scene camera.
static bool read_camera(float c[80]) {
    if (!GA(GA_27D4258) || !GA(GA_16B62E0)) return false;
    Obj root = pointer(image, GA(GA_27D4258)), p = root ? pointer(root, 0x78) : nullptr, cam = p ? pointer(p, 0x20) : nullptr;
    if (!cam || static_cast<unsigned>(pointer(cam, 0) - image) != GA(GA_16B62E0)) return false;
    memcpy(c, cam + 0x1340, sizeof(float) * 80);
    return c[44] > 0 && c[49] > 0 && std::fabs(std::fabs(c[55]) - 1) < 1e-3f && c[59] == 0;
}
static ID3D11Texture2D *texture;
static ID3D11Device *texture_device;
static unsigned texture_w, texture_h, texture_generation;
static DXGI_FORMAT texture_format;
static std::vector<unsigned> pixels;
// The box in the military report colours (먹갈색 background, gold border, light text); size from the text.
static bool raster(const wchar_t *text, unsigned screen_h, unsigned &w, unsigned &h) {
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return false;
    const int font_px = (std::max)(13, static_cast<int>(screen_h / 72));
    HFONT font = CreateFontW(-font_px, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, DEFAULT_PITCH, L"맑은 고딕");
    HGDIOBJ old_font = SelectObject(dc, font);
    RECT measure = {0, 0, 2000, 0};
    DrawTextW(dc, text, -1, &measure, DT_CALCRECT | DT_LEFT | DT_NOPREFIX | DT_EXPANDTABS);
    const int pad = font_px / 2 + 4;
    w = static_cast<unsigned>((std::min)(1400L, measure.right + pad * 2));
    h = static_cast<unsigned>((std::min)(900L, measure.bottom + pad * 2));
    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); info.bmiHeader.biWidth = static_cast<LONG>(w);
    info.bmiHeader.biHeight = -static_cast<LONG>(h); info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
    void *bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bitmap || !bits) {
        if (bitmap) DeleteObject(bitmap);
        SelectObject(dc, old_font); DeleteObject(font); DeleteDC(dc); return false;
    }
    HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
    auto data = static_cast<unsigned *>(bits);
    for (unsigned i = 0; i < w * h; ++i) data[i] = 0xff000000u | (34u << 16) | (27u << 8) | 21u;
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(196, 160, 84));
    HGDIOBJ old_pen = SelectObject(dc, pen), old_brush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Rectangle(dc, 0, 0, static_cast<int>(w), static_cast<int>(h));
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(236, 226, 204));
    RECT area = {pad, pad, static_cast<LONG>(w) - pad, static_cast<LONG>(h) - pad};
    DrawTextW(dc, text, -1, &area, DT_LEFT | DT_NOPREFIX | DT_EXPANDTABS);
    GdiFlush();
    pixels.assign(data, data + static_cast<size_t>(w) * h);
    for (auto &p : pixels) p |= 0xff000000u;   // GDI text leaves alpha 0
    SelectObject(dc, old_brush); SelectObject(dc, old_pen); SelectObject(dc, old_bitmap); SelectObject(dc, old_font);
    DeleteObject(pen); DeleteObject(bitmap); DeleteObject(font); DeleteDC(dc);
    return true;
}
static void release() {
    if (texture) { texture->Release(); texture = nullptr; }
    texture_device = nullptr; texture_w = texture_h = 0;
}
static bool draw_raw(ID3D11Device *device, ID3D11DeviceContext *context, ID3D11Texture2D *back, const D3D11_TEXTURE2D_DESC &desc, bool rgba) {
    static wchar_t text[kTextMax];
    float position[3];
    AcquireSRWLockShared(&lock);
    wcsncpy_s(text, shown_text, _TRUNCATE); memcpy(position, shown_pos, sizeof(position));
    ReleaseSRWLockShared(&lock);
    const unsigned now_generation = static_cast<unsigned>(InterlockedCompareExchange(&generation, 0, 0));
    if (!text[0]) return false;
    float c[80];
    if (!read_camera(c)) return false;
    const float *m = c + 60, x = position[0], y = position[1] + kFlagLift, z = position[2];
    const float cx = x * m[0] + y * m[4] + z * m[8] + m[12], cy = x * m[1] + y * m[5] + z * m[9] + m[13], cw = x * m[3] + y * m[7] + z * m[11] + m[15];
    if (cw <= 1e-3f) return false;
    const float nx = cx / cw, ny = cy / cw;
    if (nx < -1.2f || nx > 1.2f || ny < -1.2f || ny > 1.2f) return false;
    if (texture_device != device || texture_generation != now_generation || !texture || texture_format != desc.Format) {
        release();
        unsigned w = 0, h = 0;
        if (!raster(text, desc.Height, w, h)) return false;
        if (rgba) for (auto &p : pixels) p = (p & 0xff00ff00u) | ((p & 255u) << 16) | ((p >> 16) & 255u);
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = w; td.Height = h; td.MipLevels = 1; td.ArraySize = 1; td.Format = desc.Format; td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        D3D11_SUBRESOURCE_DATA init = {pixels.data(), w * 4, 0};
        if (FAILED(device->CreateTexture2D(&td, &init, &texture))) { texture = nullptr; return false; }
        texture_device = device; texture_w = w; texture_h = h; texture_generation = now_generation; texture_format = desc.Format;
    }
    // right of the flag, its top a little above the flag point; kept inside the screen
    const int px = static_cast<int>((nx * 0.5f + 0.5f) * desc.Width) + 24, py = static_cast<int>((0.5f - ny * 0.5f) * desc.Height) - 12;
    if (texture_w > desc.Width || texture_h > desc.Height) return false;
    const int bx = (std::max)(0, (std::min)(px, static_cast<int>(desc.Width - texture_w)));
    const int by = (std::max)(0, (std::min)(py, static_cast<int>(desc.Height - texture_h)));
    context->CopySubresourceRegion(back, 0, static_cast<UINT>(bx), static_cast<UINT>(by), 0, texture, 0, nullptr);
    return true;
}
static volatile LONG broken;
static void draw(ID3D11Device *device, ID3D11DeviceContext *context, ID3D11Texture2D *back, const D3D11_TEXTURE2D_DESC &desc, bool rgba) {
    if (broken || !gate()) return;
    if (GetTickCount64() - static_cast<ULONGLONG>(InterlockedCompareExchange64(&last_map_tick, 0, 0)) > 300) refresh_guarded();   // turn / demo
    if (!InterlockedCompareExchange(&shown, 0, 0)) return;
    __try { draw_raw(device, context, back, desc, rgba); }
    __except (fail_note::fault("army_label", GetExceptionInformation())) { InterlockedExchange(&broken, 1); log_event("army_label_broken", 0, 0, 0); }
}
}   // namespace army_label
