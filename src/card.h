// What this mod shows on the screen: the bet card before the first shot, the scoreboard during the match, the result at the end, and the camera
// buttons while you aim. match.h decides which one.
#pragma once
#include "ink.h"
#include "languages.h"
#include "settings.h"
namespace card {
using namespace ink;
enum Kind { NOTHING, BET, RESULT, SCORE, SHORT };  // SHORT: the result without a bigger bet
struct Content {  // everything a card shows; it is only drawn again when this changes
    int kind = NOTHING, times = 0, turn = -1;  // turn: 0 you, 1 the opponent, -1 unknown
    int group = 0;                             // yours: 0 open table, 1 solids, 2 stripes, -1 unknown
    uint32_t balls = 0;
    bool won = false, dpad = false;
    int64_t stake = 0, extra = 0, worth = -1;  // worth -1: the stake was not seen
    bool operator==(const Content& o) const { return kind == o.kind && times == o.times && turn == o.turn && group == o.group && balls == o.balls && won == o.won && dpad == o.dpad && stake == o.stake && extra == o.extra && worth == o.worth; }
};
std::mutex g_mx;
Content g_face;
ULONGLONG g_when = 0;
std::atomic<ULONGLONG> g_seen{0};  // last time the bet card was really drawn
std::atomic<ULONGLONG> g_hint{0};  // last time LT was held while aiming (camera.h)
std::atomic<ULONGLONG> g_hintSeen{0};  // last time the camera buttons were drawn
void show(const Content& f) { std::lock_guard<std::mutex> lock(g_mx); g_face = f; g_when = GetTickCount64(); }

float widthOf(int kind) { return kind == SCORE ? 420.f : 580.f; }
float heightOf(int kind) { return kind == BET ? 370.f : kind == RESULT ? 288.f : kind == SHORT ? 235.f : 262.f; }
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
void roundButton(Sheet& s, float cx, float cy, const wchar_t* t) { s.disc(cx, cy, 16.5f, WHITE); s.text(t, cx, cy + 24 * .35f, 24, INK, MIDDLE); }
void dpad(Sheet& s, float cx, float cy) { s.box(cx - 18, cy - 7, cx + 18, cy + 7, WHITE); s.box(cx - 7, cy - 18, cx + 7, cy + 18, INK); s.frame(cx - 7, cy - 18, cx + 7, cy + 18, 2, WHITE); s.box(cx - 7, cy - 7, cx + 7, cy + 7, WHITE); }
void ball(Sheet& s, float cx, float cy, int n) {
    static Color colors[] = {{30, 30, 34}, {238, 184, 40}, {38, 78, 176}, {204, 40, 44}, {104, 58, 150}, {232, 112, 36}, {34, 122, 72}, {132, 34, 46}};
    Color& c = colors[n % 8]; s.disc(cx, cy, 18, INK);
    if (n > 8) { s.disc(cx, cy, 16, WHITE); s.disc(cx, cy, 16, c, 255, 16 * .56f); } else s.disc(cx, cy, 16, c);
    s.disc(cx, cy, 9, WHITE); s.text(std::to_wstring(n), cx, cy + 18 * .82f * .35f, 18 * .82f, INK, MIDDLE);
}
// ---- the cards ----
void bet(Sheet& s, const Content& f) {
    top(s, lang::POOL, lang::STAKES); s.middle(96, 302, 580); s.dark(302, 370, 580);
    const std::wstring times = std::to_wstring(settings::kTimes[f.times]) + L"X";
    if (f.dpad) {
        s.text(T(lang::BET, s), 18, 145, 34, LIGHT, FROM, 2, 360); s.slant(398, 562, 145, INK); s.text(times, 480, 144, 34, WHITE, MIDDLE); s.arrow(423, 131.5f, -1, WHITE); s.arrow(542, 131.5f, 1, WHITE);
    } else line(s, 145, lang::BET, times);
    static Color bar = {214, 200, 194}; s.box(17, 152, 562, 169, bar, 120);
    for (int i = 0; i < settings::TIMES; ++i) { const float a = 17 + 109.f * i, b = a + 109; if (i <= f.times) s.box(a, 152, b, 169, WHITE); s.frame(a, 152, b, 169, 2, INK); }
    line(s, 227, lang::TABLE_STAKE, money(f.stake, false)); line(s, 280, lang::PLAYING_FOR, money(f.worth, false));
    const wchar_t *left = T(f.dpad ? lang::CHANGE_BET : lang::IN_MENU, s), *right = T(lang::CONFIRM, s); const float x = f.dpad ? 66.f : 18.f, a = s.width(left, 29), b = s.width(right, 29), k = std::min(1.f, (519 - x - 22) / (a + b));
    if (f.dpad) dpad(s, 38, 336);
    s.text(left, x, 346.5f, 29, LIGHT, FROM, 0, a * k); roundButton(s, 546, 336, L"A"); s.text(right, 519, 346.5f, 29, LIGHT, UNTIL, 0, b * k);
}
void result(Sheet& s, const Content& f) {
    top(s, lang::POOL, f.won ? lang::WON : lang::LOST); const float up = f.kind == SHORT ? 53.f : 0.f; s.middle(96, 220 - up, 580); s.dark(220 - up, 288 - up, 580);
    line(s, 145, lang::TABLE_STAKE, money(f.stake, true)); if (!up) line(s, 198, lang::BIGGER_BET, money(f.extra, true));
    const float w = s.text(money(f.stake + f.extra, true), 562, 267 - up, 40, f.won ? GREEN : RED, UNTIL); s.text(T(lang::TOTAL, s), 18, 267 - up, 36, WHITE, FROM, 0, 562 - w - 40);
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
float hintWidth(Sheet& s) { return std::ceil(std::max(s.width(T(lang::HIGHER, s), 35.7f), s.width(T(lang::ABOVE, s), 35.7f))) + 64; }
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
    static Sheet s; static Content last; static float lastE = 0, lastU = 0, hintW = 0; static int lastL = -1, hintL = -1; const int l = shared_menu::language(); const float vw = d->viewport_width, vh = d->viewport_height;
    if (f.kind != NOTHING) {
        float x, y, e; place(f.kind, vw, vh, x, y, e); const float raster = std::min(e, 1.74f); const bool fresh = !g_card.id || !(f == last) || e != lastE || l != lastL;  // images go up to 1024 pixels
        if (fresh) { s.clear(widthOf(f.kind), heightOf(f.kind), raster, l); f.kind == BET ? bet(s, f) : f.kind == SCORE ? score(s, f) : result(s, f); last = f; lastE = e; lastL = l; }
        if (put(d, g_card, fresh ? &s : nullptr, x, y, e / raster)) { g_failures = 0; if (f.kind == BET) g_seen = GetTickCount64(); } else { ++g_failures; giveBack(d, g_card); }
    }
    if (hint) {  // above the game's own two lines (1313 and 1382.75 on a 1440 line screen), one step above them
        const float u = std::min(vh / 1440, vw / 2560), raster = std::min(u, 1.74f), edge = vw / 2 + core::hudWidth(vw, vh) / 2; const bool fresh = !g_hints.id || u != lastU || l != hintL;
        if (fresh) { s.clear(1, 1, raster, l); hintW = hintWidth(s); s.clear(hintW, 114, raster, l); hints(s, hintW); lastU = u; hintL = l; }
        if (put(d, g_hints, fresh ? &s : nullptr, edge - (71.7f + hintW - 22) * u, vh - 287.5f * u, u / raster)) { g_failures = 0; g_hintSeen = GetTickCount64(); } else { ++g_failures; giveBack(d, g_hints); }
    }
}
bool paintSafely(const vise_draw_api_v1* d) { __try { paint(d); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void draw(const vise_draw_api_v1* d) { if (g_failures <= 60 && !paintSafely(d)) { g_failures = 99; core::log("card: error while drawing, off until the game restarts"); } }
void stop() { g_pen.close(); }
}  // namespace card
