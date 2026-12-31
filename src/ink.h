// Shapes and text on a transparent image, drawn at the size they will have on the screen. Latin text uses the Barlow Condensed inside the plugin
// (SIL Open Font License); the other scripts use the fonts of Windows, through GDI.
#pragma once
#include "core.h"
#include "shared_menu.h"
namespace ink {
using Color = const uint8_t[3];
inline Color INK = {31, 30, 44}, WHITE = {250, 250, 251}, LIGHT = {232, 232, 234}, GREY = {160, 158, 164}, SOFT = {214, 210, 216}, GREEN = {110, 214, 130}, RED = {255, 120, 120}, BLACK = {8, 8, 10};
enum Align { FROM, MIDDLE, UNTIL };
enum Face { LATIN, CYRILLIC, JAPANESE, KOREAN, SIMPLIFIED, TRADITIONAL, FACES };
Face faceOf(const std::wstring& s, int language) {
    bool cyrillic = false;
    for (wchar_t c : s) { if (c >= 0x2E80 || (c >= 0x1100 && c < 0x1200)) return language == shared_menu::JA ? JAPANESE : language == shared_menu::KO ? KOREAN : language == shared_menu::ZH_TW ? TRADITIONAL : SIMPLIFIED; cyrillic |= c >= 0x400 && c < 0x530; }
    return cyrillic ? CYRILLIC : LATIN;
}
float g_smallest = 1;  // how much the text that fitted worst was reduced (for the tests)

struct Pen {  // draws one line of text as coverage, a few times larger than needed
    static constexpr int W = 3200, H = 420;
    HDC dc = nullptr; HBITMAP bmp = nullptr; HGDIOBJ old = nullptr; uint32_t* px = nullptr; HANDLE font = nullptr;
    struct Font { int face, size; HFONT f; }; std::vector<Font> fonts;
    bool open() {
        if (dc) return px != nullptr;
        if (const HRSRC r = FindResourceW(core::g_module, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10))) { DWORD n = 0; font = AddFontMemResourceEx(LockResource(LoadResource(core::g_module, r)), SizeofResource(core::g_module, r), nullptr, &n); }
        dc = CreateCompatibleDC(nullptr);
        if (!dc) return false;
        BITMAPINFO b{}; b.bmiHeader = {sizeof b.bmiHeader, W, -H, 1, 32, BI_RGB}; void* p = nullptr;
        bmp = CreateDIBSection(dc, &b, DIB_RGB_COLORS, &p, nullptr, 0);
        if (!bmp) return false;
        px = static_cast<uint32_t*>(p); old = SelectObject(dc, bmp); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255)); SetTextAlign(dc, TA_LEFT | TA_BASELINE | TA_NOUPDATECP);
        return true;
    }
    void close() {
        if (dc) { if (old) SelectObject(dc, old); SelectObject(dc, GetStockObject(SYSTEM_FONT)); for (auto& f : fonts) DeleteObject(f.f); fonts.clear(); if (bmp) DeleteObject(bmp); DeleteDC(dc); }
        if (font) RemoveFontMemResourceEx(font);
        dc = nullptr; bmp = nullptr; old = nullptr; px = nullptr; font = nullptr;
    }
    void use(Face face, int size, int space) {
        static const wchar_t* const names[FACES] = {L"Barlow Condensed", L"Bahnschrift SemiBold Condensed", L"Yu Gothic UI", L"Malgun Gothic", L"Microsoft YaHei UI", L"Microsoft JhengHei UI"};
        HFONT f = nullptr; for (auto& x : fonts) if (x.face == face && x.size == size) f = x.f;
        if (!f) {
            if (fonts.size() > 60) { SelectObject(dc, GetStockObject(SYSTEM_FONT)); for (auto& x : fonts) DeleteObject(x.f); fonts.clear(); }  // the resolution changed a few times
            f = CreateFontW(-size, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, names[face]); fonts.push_back({face, size, f});
        }
        SelectObject(dc, f); SetTextCharacterExtra(dc, space);
    }
};
inline Pen g_pen;

struct Sheet {  // everything is given in units of a 1440 line screen; "scale" turns them into pixels
    int w = 0, h = 0, language = 0; float scale = 1; std::vector<uint8_t> px;
    void clear(float width, float height, float s, int lang) { scale = s; w = int(std::lround(width * s)); h = int(std::lround(height * s)); language = lang; px.assign(size_t(w) * h * 4, 0); }
    void dot(int x, int y, const uint8_t* c, float a) {
        if (a <= 0 || x < 0 || y < 0 || x >= w || y >= h) return;
        uint8_t* p = &px[(size_t(y) * w + x) * 4]; const int f = int(std::min(255.f, a) + .5f), back = p[3] * (255 - f) / 255, t = f + back;
        if (!t) return;
        for (int k = 0; k < 3; ++k) p[k] = uint8_t((c[k] * f + p[k] * back) / t);
        p[3] = uint8_t(t);
    }
    static float cover(float a, float b, float at) { return std::max(0.f, std::min(b, at + 1) - std::max(a, at)); }  // how much of the pixel "at" is between a and b
    template <class F> void rows(float x0, float y0, float x1, float y1, F f) {
        x0 *= scale; x1 *= scale; y0 *= scale; y1 *= scale;
        for (int y = std::max(0, int(y0)); y < std::min(float(h), y1); ++y) for (int x = std::max(0, int(x0)); x < std::min(float(w), x1); ++x) f(x, y, cover(x0, x1, float(x)) * cover(y0, y1, float(y)));
    }
    void box(float x0, float y0, float x1, float y1, Color& c, int a = 255) { rows(x0, y0, x1, y1, [&](int x, int y, float k) { dot(x, y, c, k * a); }); }
    void frame(float x0, float y0, float x1, float y1, float t, Color& c) { box(x0, y0, x1, y0 + t, c); box(x0, y1 - t, x1, y1, c); box(x0, y0 + t, x0 + t, y1 - t, c); box(x1 - t, y0 + t, x1, y1 - t, c); }
    void dark(float y0, float y1, float width) {  // the dark band of the game's cards, lighter on the left
        rows(0, y0, width, y1, [&](int x, int y, float k) { const float t = std::min(1.f, x / (width * scale * .6f)); const uint8_t c[3] = {uint8_t(66 - 33 * t), uint8_t(59 - 27 * t), uint8_t(64 - 18 * t)}; dot(x, y, c, 240 * k); });
    }
    void middle(float y0, float y1, float width) { static Color c = {122, 110, 108}; box(0, y0, width, y1, c, 165); }
    void disc(float cx, float cy, float r, Color& c, int a = 255, float band = 1e9f, float bottom = 1e9f) {  // band: only this far from the middle line; bottom: only above this
        cx *= scale; cy *= scale; r *= scale; band *= scale; bottom *= scale;
        for (int y = int(cy - r) - 1; y <= cy + r + 1 && y < bottom; ++y) for (int x = int(cx - r) - 1; x <= cx + r + 1; ++x) {
            const float dy = y + .5f - cy, k = std::clamp(r + .5f - std::hypot(x + .5f - cx, dy), 0.f, 1.f), b = std::clamp(band + .5f - std::fabs(dy), 0.f, 1.f); dot(x, y, c, std::min(k, b) * a);
        }
    }
    void slant(float x0, float x1, float y, Color& c) {  // the leaning label of the game's cards; y: the line of its text
        const float top = (y - 34) * scale, end = (y + 7) * scale, right = x1 * scale;
        for (int j = std::max(0, int(top)); j < std::min(float(h), end); ++j) { const float b = x0 * scale + 5 * scale * (end - j - .5f) / (end - top), v = cover(top, end, float(j)); for (int x = std::max(0, int(b)); x < std::min(float(w), right); ++x) dot(x, j, c, 255 * v * cover(b, right, float(x))); }
    }
    void arrow(float cx, float cy, int side, Color& c) {  // side: -1 points left, 1 right
        const float tip = (cx + side * 8) * scale, foot = (cx - side * 6) * scale, y = cy * scale, half = 10 * scale;
        for (int j = int(y - half) - 1; j <= y + half; ++j) for (int x = int(std::min(tip, foot)) - 1; x <= std::max(tip, foot); ++x) {
            int n = 0; for (int k = 0; k < 16; ++k) { const float t = (x + (k % 4 + .5f) / 4 - foot) / (tip - foot); n += t >= 0 && t <= 1 && std::fabs(j + (k / 4 + .5f) / 4 - y) <= half * (1 - t); }
            dot(x, j, c, 255.f * n / 16);
        }
    }
    int fine() const { return scale > 1.2f ? 3 : 4; }  // text is drawn this many times larger
    struct Line { std::wstring s; Face face; int px, space; float width; };
    Line shape(const std::wstring& s, float size) {
        const int k = fine(); Line l{s, faceOf(s, language), 0, 0, 0};
        if (l.face >= JAPANESE) size *= .88f; else if (l.face == CYRILLIC) size *= .95f;  // these are drawn larger at the same size
        l.px = int(size * scale * k); l.space = l.face >= JAPANESE ? 0 : int(std::lround(scale * k)); g_pen.use(l.face, l.px, l.space);
        SIZE z{}; GetTextExtentPoint32W(g_pen.dc, s.c_str(), int(s.size()), &z); l.width = (z.cx - l.space) / (scale * k); return l;
    }
    float width(const std::wstring& s, float size) { return g_pen.open() ? shape(s, size).width : 0; }
    // y is the line the letters stand on. Too wide for "limit": drawn smaller. Returns the width.
    float text(const std::wstring& s, float x, float y, float size, Color& c, Align align = FROM, float outline = 0, float limit = 1e9f, Color* edge = nullptr) {
        if (s.empty() || !g_pen.open()) return 0;
        Line l = shape(s, size);
        if (l.width > limit) { const float k = limit / l.width; g_smallest = std::min(g_smallest, k); l = shape(s, size * k * .995f); }
        x -= align == UNTIL ? l.width : align == MIDDLE ? l.width / 2 : 0;
        const int k = fine(), pad = int(8 * scale * k) / k * k, base = int(l.px * 1.15f) / k * k + pad;
        const int X = int(std::lround(x * scale * k)), Y = int(std::lround(y * scale * k)), ox = (X % k + k) % k, oy = (Y % k + k) % k, left = (X - ox) / k - pad / k, top = (Y - oy) / k - base / k;
        const int cw = std::min(Pen::W, int(l.width * scale * k) + 2 * pad + k), ch = std::min(Pen::H, base + int(l.px * .45f) + pad);
        for (int pass = outline > 0 ? 0 : 1; pass < 2; ++pass) {
            for (int j = 0; j < ch; ++j) memset(g_pen.px + size_t(j) * Pen::W, 0, size_t(cw) * 4);
            if (!pass) {
                BeginPath(g_pen.dc); TextOutW(g_pen.dc, pad + ox, base + oy, l.s.c_str(), int(l.s.size())); EndPath(g_pen.dc);
                const LOGBRUSH white{BS_SOLID, RGB(255, 255, 255), 0}; const HPEN p = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_JOIN_ROUND | PS_ENDCAP_ROUND, DWORD(std::max(1L, std::lround(outline * 2 * scale * k))), &white, 0, nullptr);
                const HGDIOBJ was = SelectObject(g_pen.dc, p), brush = SelectObject(g_pen.dc, GetStockObject(WHITE_BRUSH)); SetPolyFillMode(g_pen.dc, WINDING); StrokeAndFillPath(g_pen.dc); SelectObject(g_pen.dc, was); SelectObject(g_pen.dc, brush); DeleteObject(p);
            } else TextOutW(g_pen.dc, pad + ox, base + oy, l.s.c_str(), int(l.s.size()));
            GdiFlush();
            for (int j = 0; j < ch / k; ++j) for (int i = 0; i < cw / k; ++i) {
                int n = 0; for (int b = 0; b < k; ++b) for (int a = 0; a < k; ++a) n += g_pen.px[size_t(j * k + b) * Pen::W + i * k + a] >> 8 & 255;
                if (n) dot(left + i, top + j, pass ? c : edge ? *edge : INK, float(n) / (k * k));
            }
        }
        return l.width;
    }
};
}  // namespace ink
