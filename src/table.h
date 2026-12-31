// The pool table: where the balls are, and the path of the ball you are about to hit. It only reads the game's own table and draws on top of it;
// it never changes the physics or the shot.
#pragma once
#include "settings.h"
namespace table {
constexpr float R = 0.0355f, EDGE_X = 0.58f, EDGE_Y = 1.20f;  // radius of a ball; how far its centre can go
struct V { float x, y; };
struct Leg { V a, b; bool after; float from, to, dot; };       // on the table, in metres. from, to, dot: strength at the start, at the end and of the mark, 0 to 1
struct Stripe { float x1, y1, x2, y2, rx, ry; bool after; float from, to, dot, mid; };  // on the screen, 0 to 1; rx, ry: radius of the ball there; mid: see band
std::mutex g_mx;
std::vector<Stripe> g_stripes;
ULONGLONG g_when = 0;
bool g_error = false;

struct Table { V ball[16]; bool there[16]; V pocket[6]; float cue, z; float axis[4][3]; };

template <class F> const uint8_t* find(F good) {
    const auto* l = *reinterpret_cast<const uint8_t* const*>(core::g_base + game::kTables);
    if (!l) return nullptr;
    const auto* const* v = *reinterpret_cast<const uint8_t* const* const*>(l);
    const int n = *reinterpret_cast<const uint16_t*>(l + 8);
    for (int i = 0; v && i < n && i < 64; ++i) if (v[i] && good(v[i])) return v[i];
    return nullptr;
}
const uint8_t* aiming() { return find([](const uint8_t* t) { return t[game::CUE_IN_HAND] && t[game::AIMING]; }); }
const uint8_t* withCue() { return find([](const uint8_t* t) { return t[game::CUE_IN_HAND] != 0; }); }
bool listed(const uint8_t* s) { return s && find([s](const uint8_t* t) { return t == s; }); }
void ball(const uint8_t* s, int i, float (&p)[3]) { memcpy(p, s + game::BALL + i * game::BALL_STEP, 12); }
uint32_t onTable(const uint8_t* s) {  // one bit for each ball
    uint32_t r = 0; float p[3];
    for (int i = 0; i < 16; ++i) { ball(s, i, p); if (p[2] > -0.08f && p[2] < 1 && std::fabs(p[0]) < 0.683f && std::fabs(p[1]) < 1.293f) r |= 1u << i; }
    return r;
}
bool racked(const uint8_t* s) {  // the 15 balls are still together in the triangle: nobody has broken yet
    if ((onTable(s) & 0xFFFE) != 0xFFFE) return false;
    float p[16][3], x = 0, y = 0;
    for (int i = 1; i < 16; ++i) { ball(s, i, p[i]); x += p[i][0] / 15; y += p[i][1] / 15; }
    for (int i = 1; i < 16; ++i) if (std::hypot(p[i][0] - x, p[i][1] - y) > 0.19f) return false;
    return true;
}
float sum(const uint8_t* s) {  // changes when any ball moves
    float t = 0, p[3];
    for (int i = 0; i < 16; ++i) { ball(s, i, p); for (int k = 0; k < 2; ++k) t += p[k] * (i * 2 + k + 1); }
    return t;
}
int32_t clock(const uint8_t* s) { int32_t c; memcpy(&c, s + game::SHOT_CLOCK, 4); return c; }

void read(const uint8_t* s, Table& t) {
    const auto f = [s](size_t o) { return *reinterpret_cast<const float*>(s + o); };
    t.z = f(game::BALL + 8); t.cue = f(game::CUE_HEADING);
    for (int i = 0; i < 16; ++i) {
        float p[3]; ball(s, i, p); t.ball[i] = {p[0], p[1]};
        t.there[i] = std::fabs(p[2] - t.z) < 0.03f && std::fabs(p[0]) < 0.63f && std::fabs(p[1]) < 1.25f;
    }
    for (int i = 0; i < 6; ++i) t.pocket[i] = {f(game::POCKET + i * game::POCKET_STEP), f(game::POCKET + 4 + i * game::POCKET_STEP)};
    for (int i = 0; i < 4; ++i) for (int k = 0; k < 3; ++k) t.axis[i][k] = f(game::AXES + i * 16 + k * 4);
}
core::Point world(const Table& t, V p) {
    float w[3]; for (int k = 0; k < 3; ++k) w[k] = t.axis[3][k] + p.x * t.axis[0][k] + p.y * t.axis[1][k] + t.z * t.axis[2][k];
    return {w[0], w[1], w[2]};
}
// ---- drawing: strong at the ball, gone at the end ----
constexpr float FADE = 2, AFTER_START = 0.8f, SOFT = 0.20f, DOT = 0.55f / 0.24f;  // strength = start x (1 - t)^FADE. The path after the cushion starts at 80%.
                                                                               // SOFT: metres in which the end goes from gone to firm. DOT: the mark, against the stripe
struct Corner { float dx, dy, half; };  // the stripe that ends where this one starts
// VISE only draws lines of a single shade, so a fading one is made of pieces that touch and never overlap, one for each shade the screen can show.
// mid: where the middle of the path falls on the screen (0.5 seen from above); far away the same distance takes less room.
void band(const vise_draw_api_v1* d, float x1, float y1, float x2, float y2, float half, float mid, float a0, float a1, const Corner* c) {
    const float len = std::hypot(x2 - x1, y2 - y1); if (!(len > 1)) return;
    const float ux = (x2 - x1) / len, uy = (y2 - y1) / len, k = mid / (1 - mid); const int top = int(a0 * 255 + 0.5f);
    const auto edge = [&](int i) { const float v = (top - i + 0.5f) / 255; if (v <= a1) return len; const float t = 1 - std::pow((v - a1) / (a0 - a1), 1 / FADE); return len * k * t / (1 - t + k * t); };  // where shade i starts
    int i = 0; float next = 0;
    for (float s = 0, e; s < len; s = e) {
        while (next < len && next < s + 1) next = edge(++i);
        e = len - next < 1 ? len : next; if (c) e = std::min(e, s + 1);
        const float m = (s + e) / 2 / len, a = a1 + (a0 - a1) * std::pow(1 - m / (m + k * (1 - m)), FADE); float lo = half, hi = half;  // what the other stripe covers: from lo to hi
        if (c) {
            const float p = m * len, A = ux * c->dx + uy * c->dy, B = ux * c->dy - uy * c->dx; lo = -half; bool none = false;
            const auto keep = [&](float q, float r) { if (q > 1e-5f) hi = std::min(hi, r / q); else if (q < -1e-5f) lo = std::max(lo, r / q); else none |= r < 0; };
            keep(B, -p * A); keep(A, c->half + p * B); keep(-A, c->half - p * B);
            if (none || lo >= hi) { lo = hi = half; if (p > 1) c = nullptr; }
        }
        if (a < 0.5f / 255) continue;
        const auto piece = [&](float from, float to) {
            if (to - from < 0.3f) return;
            const float l = (from + to) / 2, ox = x1 - uy * l, oy = y1 + ux * l; d->draw_line(d->ctx, ox + ux * s, oy + uy * s, ox + ux * e, oy + uy * e, 1.f, 0.9f, 0.7f, a, to - from);
        };
        piece(-half, lo); piece(hi, half);
    }
}
// ---- the path ----
float firstBall(const Table& m, V o, V d, uint32_t skip, int& which) {  // distance until it touches a ball, or -1
    float best = 1e9f;
    for (int i = 0; i < 16; ++i) {
        if (!m.there[i] || (skip >> i & 1)) continue;
        const float x = m.ball[i].x - o.x, y = m.ball[i].y - o.y, t = x * d.x + y * d.y, r = x * x + y * y - t * t;
        if (t <= 0 || r >= 4 * R * R) continue;
        const float s = std::max(0.f, t - std::sqrt(4 * R * R - r));
        if (s < best) { best = s; which = i; }
    }
    return best < 1e8f ? best : -1;
}
float toCushion(V o, V d) {
    const float tx = std::fabs(d.x) > 1e-5f ? (std::copysign(EDGE_X, d.x) - o.x) / d.x : 1e9f, ty = std::fabs(d.y) > 1e-5f ? (std::copysign(EDGE_Y, d.y) - o.y) / d.y : 1e9f;
    return std::max(0.f, std::min(tx, ty));
}
bool toPocket(const Table& m, V o, V d) {  // at the mouth of a pocket the cushion does not send the ball back in a way that can be told
    const float t = toCushion(o, d); const V p{o.x + d.x * t, o.y + d.y * t};
    for (const V c : m.pocket) {
        if ((c.x - o.x) * d.x + (c.y - o.y) * d.y <= 0) continue;
        if (std::fabs(c.y) < 0.3f) { if (std::fabs(p.x) > EDGE_X - 0.01f && p.x * c.x > 0 && std::fabs(p.y - c.y) < 0.09f) return true; }
        else if (std::hypot(p.x - c.x, p.y - c.y) < 0.14f) return true;
    }
    return false;
}
void path(const Table& m, std::vector<Leg>& out) {
    using namespace settings;
    if (!m.there[0]) return;
    const float a = m.cue * 0.01745329252f; V d{-std::cos(a), -std::sin(a)}, o = m.ball[0];
    int target = -1; const float t = firstBall(m, o, d, 1, target);
    if (t < 0) return;
    const V cue{o.x + d.x * t, o.y + d.y * t};
    if (std::fabs(cue.x) > EDGE_X + 0.015f || std::fabs(cue.y) > EDGE_Y + 0.015f) return;  // it meets the cushion first
    o = m.ball[target]; d = {(o.x - cue.x) / (2 * R), (o.y - cue.y) / (2 * R)};
    const float n = std::hypot(d.x, d.y);
    if (n < 0.5f) return;
    d.x /= n; d.y /= n;
    float left = get(LINE_LENGTH) >= WHOLE_TABLE ? 1e9f : get(LINE_LENGTH) / 100.f, end1 = 1; const float soft = std::min(SOFT, left * 0.35f);
    for (int turn = 0; turn < (on(LINE_AFTER) ? 2 : 1); ++turn) {
        int other = -1; const float hit = firstBall(m, o, d, 1u | 1u << target, other); const bool pocket = toPocket(m, o, d);
        float go = toCushion(o, d); const bool ball = hit >= 0 && hit < go;
        if (ball) go = hit;
        if (turn) go = std::min(go, get(LINE_AFTER_LENGTH) / 100.f);
        const bool cut = left < go;
        if (cut) go = left;
        if (!turn) end1 = cut ? 0 : std::min(1.f, (left - go) / soft);  // hits something close to the chosen length: half way between firm and gone, so it does not blink
        left -= go;
        const V end{o.x + d.x * go, o.y + d.y * go}; const float skip = turn ? 0 : std::min(R, go);  // starts at the edge of the ball
        out.push_back({{o.x + d.x * skip, o.y + d.y * skip}, end, turn != 0, turn ? AFTER_START * end1 : 1, turn ? 0 : end1, turn ? 0 : end1});
        if (cut || ball || pocket) return;
        if (std::fabs(end.x) > EDGE_X - 0.002f) d.x = -d.x;
        if (std::fabs(end.y) > EDGE_Y - 0.002f) d.y = -d.y;
        o = end;
    }
}
bool onScreen(const Table& t, V p, float& x, float& y) {
    const core::Point w = world(t, p); alignas(16) float sx = -1, sy = -1;
    const uint64_t ok = core::call(game::WORLD_TO_SCREEN, {core::two(w.x, w.y), core::bits(w.z), uint64_t(&sx), uint64_t(&sy)});
    x = sx; y = sy; return (ok & 0xFF) && sx >= 0 && sx <= 1 && sy >= 0 && sy <= 1;
}
void step() {
    std::vector<Stripe> now;
    if (const uint8_t* s = settings::on(settings::LINE) ? aiming() : nullptr) {
        Table m; read(s, m); std::vector<Leg> legs; path(m, legs);
        for (const auto& k : legs) {
            Stripe t{0, 0, 0, 0, 0, 0, k.after, k.from, k.to, k.dot, 0.5f}; const float dx = k.b.x - k.a.x, dy = k.b.y - k.a.y, n = std::hypot(dx, dy);
            const V side = n > 0.001f ? V{k.b.x - dy / n * R, k.b.y + dx / n * R} : V{k.b.x + R, k.b.y};
            if (!onScreen(m, k.a, t.x1, t.y1) || !onScreen(m, k.b, t.x2, t.y2) || !onScreen(m, side, t.rx, t.ry)) continue;
            t.rx -= t.x2; t.ry -= t.y2;
            float x, y; const float w = t.x2 - t.x1, h = t.y2 - t.y1, q = w * w + h * h;
            if (q > 0 && onScreen(m, {(k.a.x + k.b.x) / 2, (k.a.y + k.b.y) / 2}, x, y)) t.mid = std::clamp(((x - t.x1) * w + (y - t.y1) * h) / q, 0.02f, 0.98f);
            now.push_back(t);
        }
    }
    std::lock_guard<std::mutex> lock(g_mx); g_stripes.swap(now); g_when = GetTickCount64();
}
bool stepSafely() { __try { step(); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void tick() {
    if (g_error) return;
    if (!stepSafely()) { g_error = true; { std::lock_guard<std::mutex> lock(g_mx); g_stripes.clear(); } core::log("line: error while reading the table, off until the game restarts"); }
    core::g_refused = false;
}
void draw(const vise_draw_api_v1* d) {
    std::vector<Stripe> all;
    { std::lock_guard<std::mutex> lock(g_mx); if (g_stripes.empty() || GetTickCount64() - g_when > 150) return; all = g_stripes; }
    const float w = d->viewport_width, h = d->viewport_height, wide = settings::get(settings::LINE_WIDTH) / 100.f, alpha = 1 - settings::get(settings::LINE_CLEAR) / 100.f;
    Corner corner{}; bool turned = false;
    for (const auto& k : all) {  // a wide, see-through stripe like the game's own
        const float x1 = k.x1 * w, y1 = k.y1 * h, x2 = k.x2 * w, y2 = k.y2 * h, half = std::max(8.f, 2 * std::hypot(k.rx * w, k.ry * h)) * wide / 4, len = std::hypot(x2 - x1, y2 - y1);
        band(d, x1, y1, x2, y2, half, k.mid, alpha * k.from, alpha * k.to, k.after && turned ? &corner : nullptr);
        if (k.after) continue;
        if (len > 1) { corner = {(x2 - x1) / len, (y2 - y1) / len, half}; turned = true; }
        if (k.dot > 0) d->draw_rect(d->ctx, x2 - half, y2 - half, 2 * half, 2 * half, 1.f, 0.9f, 0.7f, std::min(1.f, alpha * DOT) * k.dot, half);  // where it lands
    }
}
}  // namespace table
