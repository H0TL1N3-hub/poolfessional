// What this mod shows on the screen: the scoreboard during the match, the result at the end, and the camera buttons while you aim. match.h decides which one.
#pragma once
#include "ink.h"
#include "languages.h"
#include "settings.h"
namespace card {
using namespace ink;
enum Kind { NOTHING, RESULT, SCORE };
struct Content {  // everything a card shows; it is only drawn again when this changes
    int kind = NOTHING, turn = -1;             // turn: 0 you, 1 the opponent, -1 unknown
    int group = 0;                             // yours: 0 open table, 1 solids, 2 stripes, -1 unknown
    uint32_t balls = 0;
    bool won = false;
    int64_t worth = -1;                        // what the match is worth, or what it brought; -1: the stake was not seen
    bool operator==(const Content& o) const { return kind == o.kind && turn == o.turn && group == o.group && balls == o.balls && won == o.won && worth == o.worth; }
};
std::mutex g_mx;
Content g_face;
ULONGLONG g_when = 0;
std::atomic<ULONGLONG> g_hint{0};  // last time LT was held while aiming (camera.h)
std::atomic<bool> g_hintKeys{false};  // no controller: show the keys instead
std::atomic<ULONGLONG> g_hintSeen{0};  // last time the camera buttons were drawn
void show(const Content& f) { std::lock_guard<std::mutex> lock(g_mx); g_face = f; g_when = GetTickCount64(); }

float widthOf(int kind) { return kind == SCORE ? 420.f : 580.f; }
float heightOf(int kind) { return kind == RESULT ? 235.f : 262.f; }
std::wstring money(int64_t v, bool sign) { wchar_t t[32]; swprintf_s(t, L"%s$%lld", !sign || !v ? L"" : v < 0 ? L"-" : L"+", static_cast<long long>(v < 0 ? -v : v)); return t; }
const wchar_t* T(int t, const Sheet& s) { return lang::text(t, s.language); }

// ---- the pieces ----
float label(Sheet& s, float y, const std::wstring& t, float right) { const float w = s.width(t, 34) + 21; s.slant(right - w, right, y, INK); s.text(t, right - 9, y - 1, 34, LIGHT, UNTIL); return w; }
void line(Sheet& s, float y, int name, const std::wstring& value) { const float w = label(s, y, value, 562); s.text(T(name, s), 18, y, 34, LIGHT, FROM, 2, 562 - w - 18 - 14); }
void top(Sheet& s, int small_, int large) {
    static Color ring = {86, 82, 98}, ball = {48, 45, 60};
    s.dark(0, 96, 580); s.disc(514, 48, 58, ring, 170, 1e9f, 96); s.disc(514, 48, 58 * .93f, ball, 255, 1e9f, 96); s.disc(514, 48, 58 * .52f, ring); s.text(L"8", 514, 48 + 58 * .86f * .35f, 58 * .86f, ball, MIDDLE);
    s.text(T(small_, s), 18, 42, 34, GREY, FROM, 0, 420); s.text(T(large, s), 18, 81, 36, WHITE, FROM, 0, 420);
}
void ball(Sheet& s, float cx, float cy, int n) {
    static Color colors[] = {{30, 30, 34}, {238, 184, 40}, {38, 78, 176}, {204, 40, 44}, {104, 58, 150}, {232, 112, 36}, {34, 122, 72}, {132, 34, 46}};
    Color& c = colors[n % 8]; s.disc(cx, cy, 18, INK);
    if (n > 8) { s.disc(cx, cy, 16, WHITE); s.disc(cx, cy, 16, c, 255, 16 * .56f); } else s.disc(cx, cy, 16, c);
    s.disc(cx, cy, 9, WHITE); s.text(std::to_wstring(n), cx, cy + 18 * .82f * .35f, 18 * .82f, INK, MIDDLE);
}
// ---- the cards ----
void result(Sheet& s, const Content& f) {
    top(s, lang::POOL, f.won ? lang::WON : lang::LOST); s.middle(96, 167, 580); s.dark(167, 235, 580); const std::wstring total = money(f.worth, true);
    line(s, 145, lang::TABLE_STAKE, total); const float w = s.text(total, 562, 214, 40, f.won ? GREEN : RED, UNTIL); s.text(T(lang::TOTAL, s), 18, 214, 36, WHITE, FROM, 0, 562 - w - 40);
}
void score(Sheet& s, const Content& f) {
    s.dark(0, 54, 420); s.middle(54, 262, 420); float w = 0;
    if (f.worth >= 0) w = s.text(money(f.worth, false), 402, 39, 34, WHITE, UNTIL);
    s.text(T(f.worth >= 0 ? lang::PLAYING_FOR : lang::POOL, s), 18, 39, 32, LIGHT, FROM, 0, 370 - w);
    for (int i = 0; i < 2; ++i) {  // 0 the upper row, 1 the lower one
        const float y = 54 + i * 104.f; const bool known = f.group >= 0, turn = known && f.turn == i, solids = known ? (f.group == 1) == (i == 0) : i == 0;
        const uint32_t mine = f.balls & (solids ? 0x00FEu : 0xFE00u);
        if (turn) s.box(0, y + 4, 6, y + 100, WHITE);
        const wchar_t* const name = T(known ? (i ? lang::OPPONENT : lang::YOU) : solids ? lang::SOLIDS : lang::STRIPES, s);
        if (f.group == 0) { s.text(name, 18, y + 40, 32, turn ? WHITE : LIGHT, FROM, 2, 384); s.text(T(lang::OPEN_TABLE, s), 18, y + 82, 26, SOFT, FROM, 2, 384); continue; }
        int n = 0; for (int b = solids ? 1 : 9, e = b + 7; b < e; ++b) if (mine >> b & 1) ball(s, 36 + 44.f * n++, y + 74, b);  // only the ones left, close together
        if (known && !n && f.balls >> 8 & 1) { ball(s, 36, y + 74, 8); n = 1; }
        const float tag = label(s, y + 41, std::to_wstring(n), 402), room = 402 - tag - 18 - 12; const wchar_t* const type = known ? T(!mine ? lang::ON_EIGHT : solids ? lang::SOLIDS : lang::STRIPES, s) : L"";
        const float a = s.width(name, 32), b = known ? s.width(type, 26) + 12 : 0, k = std::min(1.f, room / (a + b));
        const float end = s.text(name, 18, y + 40, 32, turn ? WHITE : LIGHT, FROM, 2, a * k); if (known) s.text(type, 18 + end + 12 * k, y + 40, 26, SOFT, FROM, 2, (b - 12) * k);
    }
}
// What opens each camera: 0 the round B and X, 1 LB and RB, 2 the keys
std::wstring name(int how, int i) { return how == 2 ? settings::g_keyName[i] : i ? L"LB" : L"RB"; }  // on the same side as X and B
constexpr float SHOULDER = 50.7f;  // how wide LB and RB are
void shoulder(Sheet& s, float x, float cy, bool left, const std::wstring& t) {  // the outline of a shoulder button, like the one the game shows, drawn by code
    static const float k[][2] = {{0, 28}, {3.9f, 7.8f}, {6.5f, 5.2f}, {14.3f, 1.9f}, {23.4f, 0}, {42.9f, 0}, {45.5f, 1.3f}, {50.7f, 13.6f}, {49.1f, 28}}; constexpr int N = 9;
    const float y = cy - 14;
    for (int pass = 0; pass < 2; ++pass) { Color& c = pass ? WHITE : BLACK; const float grow = pass ? 0 : 2.2f;
        s.rows(x - 3, y - 3, x + SHOULDER + 3, y + 31, [&](int px, int py, float) {
            float u = (px + .5f) / s.scale - x, v = (py + .5f) / s.scale - y, far_ = -1e9f; if (!left) u = SHOULDER - u;
            for (int i = 0; i < N; ++i) { const float *a = k[i], *b = k[(i + 1) % N], dx = b[0] - a[0], dy = b[1] - a[1]; far_ = std::max(far_, ((u - a[0]) * dy - (v - a[1]) * dx) / std::hypot(dx, dy)); }  // how far outside the nearest side
            s.dot(px, py, c, 255 * std::clamp((grow - far_) * s.scale + .5f, 0.f, 1.f)); }); }
    s.text(t, x + SHOULDER / 2 + (left ? .6f : -.6f), cy + 11.6f, 28, BLACK, MIDDLE);
}
float keyWidth(Sheet& s, int how, int i) { if (how == 1) return SHOULDER; return std::max(40.f, s.width(name(how, i), 23.5f) + 22); }
float hintWidth(Sheet& s, int how) {
    const float a = s.width(T(lang::HIGHER, s), 35.7f), b = s.width(T(lang::ABOVE, s), 35.7f);
    return std::ceil(how ? std::max(a + keyWidth(s, how, 0), b + keyWidth(s, how, 1)) + 24 : std::max(a, b) + 64);
}
void keyHints(Sheet& s, float width, int how) {  // the same two lines, each with its key
    for (int i = 0; i < 2; ++i) {
        if (how == 2 && !settings::g_key[i]) continue;
        const float cy = 22 + 69.5f * i, w = keyWidth(s, how, i), x = width - 2 - w;
        if (how == 1) shoulder(s, x - 1, cy, i == 1, name(how, i));
        else {
        s.box(x, cy - 20, x + w, cy + 20, BLACK); s.box(x + 2, cy - 18, x + w - 2, cy + 18, WHITE);
        const std::wstring n = name(how, i); const bool sign = n.size() == 1; const float size = sign ? 48 : 23.5f;
        s.text(n, x + w / 2, sign ? cy + 7 : cy + size * .35f, size, BLACK, MIDDLE);
        }
        s.text(T(i ? lang::ABOVE : lang::HIGHER, s), x - 14, cy + 12.5f, 35.7f, WHITE, UNTIL, 2.4f, 1e9f, &BLACK);
    }
}
void hints(Sheet& s, float width) {  // like the game's own list of buttons, 69.5 from one to the next
    for (int i = 0; i < 2; ++i) {
        const float cx = width - 22, cy = 22 + 69.5f * i; s.disc(cx, cy, 20.4f, BLACK); s.disc(cx, cy, 18.2f, WHITE); s.text(i ? L"X" : L"B", cx, cy + 23.5f * .35f, 23.5f, BLACK, MIDDLE);
        s.text(T(i ? lang::ABOVE : lang::HIGHER, s), cx - 35.5f, cy + 12.5f, 35.7f, WHITE, UNTIL, 2.4f, 1e9f, &BLACK);
    }
}
// ---- where, and how large. The scale is always the same across and down, so nothing is flattened or stretched. ----
constexpr float CLOTH = 1902, BALL = 53;  // seen from above on a 1440 line screen: the length of the cloth and the size of a ball
void place(int kind, float vw, float vh, float& x, float& y, float& e) {
    const float u = vh / 1440, w = widthOf(kind), margin = kind == SCORE ? 100.f : 40.f, side = (vw / u - CLOTH) / 2;  // side: what is free next to the cloth
    x = margin; e = 1;
    if (!core::wideHud()) x = std::max(x, side - (769 - margin));      // very wide screen with the HUD in the middle: stay with it
    if (x + w > side - 8) {                                            // 16:9 and 16:10: against the edge
        x = 12;
        if (kind == SCORE) e = std::clamp((side + BALL - x) / w, .85f, 1.f);  // always there: covers the cloth by a ball at most, but never gets too small to read
    }
    e = std::min(e, vw / u * .6f / w);                                 // narrower than any screen the game was made for
    y = kind == SCORE ? (1440 - heightOf(kind) * e) / 2 : 60;
    x *= u; y *= u; e *= u;
}
struct Image { uint32_t id = 0; int w = 0, h = 0; } g_card, g_hints;
int g_failures = 0;
void giveBack(const vise_draw_api_v1* d, Image& i) { if (i.id && d->destroy_canvas) d->destroy_canvas(d->ctx, i.id); i = {}; }
bool put(const vise_draw_api_v1* d, Image& i, const Sheet* fresh, float x, float y, float grow) {
    if (fresh) {
        if (i.id && (i.w != fresh->w || i.h != fresh->h)) giveBack(d, i);
        if (!i.id) { i.id = d->create_canvas(d->ctx, fresh->w, fresh->h); if (!i.id) return false; i.w = fresh->w; i.h = fresh->h; }
        if (d->update_canvas(d->ctx, i.id, fresh->px.data(), fresh->px.size(), fresh->w * 4) <= 0) { giveBack(d, i); return false; }
    }
    return d->draw_canvas(d->ctx, i.id, std::round(x), std::round(y), i.w * grow, i.h * grow, 1, 1, 1, 1) > 0;
}
void paint(const vise_draw_api_v1* d) {
    if (d->size < offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*) || !d->create_canvas || !d->update_canvas || !d->draw_canvas || g_failures > 60) return;
    Content f; { std::lock_guard<std::mutex> lock(g_mx); if (GetTickCount64() - g_when < 300) f = g_face; }  // the game is paused: nobody refreshes it
    bool hint = GetTickCount64() - g_hint < 200;
    if (shared_menu::g_open) { f.kind = NOTHING; hint = false; }
    if (f.kind == NOTHING) giveBack(d, g_card);
    if (!hint) giveBack(d, g_hints);
    static Sheet s; static Content last; static float lastE = 0, lastU = 0, hintW = 0; static int lastL = -1, hintL = -1; static int hintK = 0; const int how = g_hintKeys ? 2 : settings::on(settings::CAMERA_BUTTONS) ? 1 : 0; const int l = shared_menu::language(); const float vw = d->viewport_width, vh = d->viewport_height;
    if (f.kind != NOTHING) {
        float x, y, e; place(f.kind, vw, vh, x, y, e); const float raster = std::min(e, 1.74f); const bool fresh = !g_card.id || !(f == last) || e != lastE || l != lastL;  // images go up to 1024 pixels
        if (fresh) { s.clear(widthOf(f.kind), heightOf(f.kind), raster, l); f.kind == SCORE ? score(s, f) : result(s, f); last = f; lastE = e; lastL = l; }
        if (put(d, g_card, fresh ? &s : nullptr, x, y, e / raster)) g_failures = 0; else { ++g_failures; giveBack(d, g_card); }
    }
    if (hint) {  // above the game's own two lines (1313 and 1382.75 on a 1440 line screen), one step above them
        const float u = std::min(vh / 1440, vw / 2560), raster = std::min(u, 1.74f), edge = vw / 2 + core::hudWidth(vw, vh) / 2; const bool fresh = !g_hints.id || u != lastU || l != hintL || how != hintK;
        if (fresh) { s.clear(1, 1, raster, l); hintW = hintWidth(s, how); s.clear(hintW, 114, raster, l); if (how) keyHints(s, hintW, how); else hints(s, hintW); lastU = u; hintL = l; hintK = how; }
        if (put(d, g_hints, fresh ? &s : nullptr, edge - (71.7f + hintW - 22) * u, vh - 287.5f * u, u / raster)) { g_failures = 0; g_hintSeen = GetTickCount64(); } else { ++g_failures; giveBack(d, g_hints); }
    }
}
bool paintSafely(const vise_draw_api_v1* d) { __try { paint(d); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void draw(const vise_draw_api_v1* d) { if (g_failures <= 60 && !paintSafely(d)) { g_failures = 99; core::log("card: error while drawing, off until the game restarts"); } }
void stop() { g_pen.close(); }
}  // namespace card
