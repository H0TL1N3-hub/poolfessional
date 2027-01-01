// The pool table: where the balls are, and the path of the ball you are about to hit. It only reads the game's own table and draws on top of it;
// it never changes the physics or the shot.
#pragma once
#include "settings.h"
#include "stripe.h"
namespace table {
constexpr float R = 0.0355f, EDGE_X = 0.58f, EDGE_Y = 1.20f;  // radius of a ball; how far its centre can go
constexpr float AT_TABLE = 8;                                  // metres: farther than this from a table, you are not playing there
struct V { float x, y; };
std::mutex g_mx;
stripe::Scene g_scene;
std::atomic<bool> g_above{false};  // the camera above the table is the one in use (camera.h)
float g_aboveNow = 0;               // the same, little by little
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
const uint8_t* withCue() { return find([](const uint8_t* t) { return t[game::CUE_IN_HAND] != 0; }); }
const uint8_t* aiming() { return withCue(); }  // AIMING only says that the balls came to rest: on some PCs it stays 0 with the cue in hand
bool listed(const uint8_t* s) { return s && find([s](const uint8_t* t) { return t == s; }); }
const uint8_t* nearest(float& far_) {  // the table closest to you, and how far it is; none when the game does not say where you are
    core::g_refused = false; const core::Point p = core::point(game::GET_ENTITY_COORDS, {core::g_ped[0], core::g_ped[1], 1}); const bool lost = core::g_refused; core::g_refused = false;
    const uint8_t* best = nullptr; far_ = 1e9f; if (lost) return nullptr;
    find([&](const uint8_t* t) { float o[2]; memcpy(o, t + game::ORIGIN, 8); const float d = std::hypot(p.x - o[0], p.y - o[1]); if (d < far_) { far_ = d; best = t; } return false; });
    return best;
}
const uint8_t* yours() { float d; const uint8_t* const t = nearest(d); return d < AT_TABLE ? t : nullptr; }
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
void path(const Table& m, std::vector<stripe::Leg>& out) {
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
    float left = get(LINE_LENGTH) >= WHOLE_TABLE ? 1e9f : get(LINE_LENGTH) / 100.f, end1 = 1; const float soft = std::min(float(stripe::SOFT), left * 0.35f);
    for (int turn = 0; turn < (on(LINE_AFTER) ? 2 : 1); ++turn) {
        int other = -1; const float hit = firstBall(m, o, d, 1u | 1u << target, other); const bool pocket = toPocket(m, o, d);
        float go = toCushion(o, d); const bool ball = hit >= 0 && hit < go;
        if (ball) go = hit;
        if (turn) go = std::min(go, get(LINE_AFTER_LENGTH) / 100.f);
        const bool cut = left < go;
        if (cut) go = left;
        if (!turn) end1 = cut ? 0 : std::min(1.f, (left - go) / soft);  // hits something close to the chosen length: half way between firm and gone, so it does not blink
        left -= go;
        const V end{o.x + d.x * go, o.y + d.y * go};
        out.push_back({{o.x, o.y}, {end.x, end.y}, turn != 0, turn ? stripe::AFTER_START * end1 : 1, turn ? 0 : end1, turn ? 0 : end1});
        if (cut || ball || pocket) return;
        if (std::fabs(end.x) > EDGE_X - 0.002f) d.x = -d.x;
        if (std::fabs(end.y) > EDGE_Y - 0.002f) d.y = -d.y;
        o = end;
    }
}
void look(const Table& t, stripe::Eye& e) {  // where the game shows a few points around the ball and around the table: that gives the camera in use
    std::vector<stripe::Seen> seen; const V c = t.ball[0];
    for (const float far_ : {0.15f, 0.5f, 1.5f}) for (int i = 0; i < 18; ++i) {
        const double q[3] = {c.x + far_ * (i % 3 - 1), c.y + far_ * (i / 3 % 3 - 1), t.z + 0.6 * far_ * (i / 9)}; float w[3]; stripe::Seen p{{q[0], q[1], q[2]}, 0, 0};
        for (int k = 0; k < 3; ++k) { double v = t.axis[3][k]; for (int a = 0; a < 3; ++a) v += q[a] * t.axis[a][k]; w[k] = float(v); for (int a = 0; a < 3; ++a) p.local[a] += (w[k] - v) * t.axis[a][k]; }  // the game only knows half millimetres this far from its origin
        alignas(16) float x = -1, y = -1; const uint64_t ok = core::call(game::WORLD_TO_SCREEN, {core::two(w[0], w[1]), core::bits(w[2]), uint64_t(&x), uint64_t(&y)});
        if ((ok & 0xFF) && x >= 0 && x <= 1 && y >= 0 && y <= 1) { p.x = x; p.y = y; seen.push_back(p); }
    }
    stripe::solve(seen, e);
}
void step(double dt) {
    const float by = float(dt) / 0.3f, above = std::clamp(g_aboveNow + (g_above ? by : -by), 0.f, 1.f);  // the game takes 0.3 s to change camera
    stripe::Scene s{};
    if (const uint8_t* t = settings::on(settings::LINE) ? aiming() : nullptr) {
        Table m; read(t, m); path(m, s.legs);
        if (!s.legs.empty()) { look(m, s.eye); for (int i = 0; i < 16; ++i) { s.ball[i] = {m.ball[i].x, m.ball[i].y}; s.there[i] = m.there[i]; } s.z = m.z; s.R = R; }
        static bool said = false; static double lost = 0; lost = !s.legs.empty() && !s.eye.ok ? lost + dt : 0;  // a few frames while the camera moves are normal
        if (lost > 2 && !said) { said = true; core::log("line: the camera could not be worked out, no line for now"); }
        static bool noted = false; static double restless = 0; restless = t[game::AIMING] ? 0 : restless + dt;
        if (restless > 1 && !noted) { noted = true; core::log("aim: the game does not say that the balls are at rest; going by the cue in hand"); }
    }
    std::lock_guard<std::mutex> lock(g_mx); std::swap(g_scene, s); g_aboveNow = above; g_when = GetTickCount64();
}
bool stepSafely(double dt) { __try { step(dt); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void tick(double dt) {
    if (g_error) return;
    if (!stepSafely(std::clamp(dt, 0.0, 0.1))) { g_error = true; { std::lock_guard<std::mutex> lock(g_mx); g_scene.legs.clear(); } core::log("line: error while reading the table, off until the game restarts"); }
    core::g_refused = false;
}
void paint(const vise_draw_api_v1* d) {
    stripe::Scene s; float above;
    { std::lock_guard<std::mutex> lock(g_mx); if (g_scene.legs.empty() || GetTickCount64() - g_when > 150) return; s = g_scene; above = g_aboveNow; }
    stripe::draw(d, s, settings::get(settings::LINE_WIDTH) / 100., 1 - settings::get(settings::LINE_CLEAR) / 100., above * above * (3 - 2 * above));
}
bool paintSafely(const vise_draw_api_v1* d) { __try { paint(d); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void draw(const vise_draw_api_v1* d) { static bool error = false; if (!error && !paintSafely(d)) { error = true; core::log("line: error while drawing, off until the game restarts"); } }
}  // namespace table
