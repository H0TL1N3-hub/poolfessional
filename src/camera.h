// Two more cameras while you aim with LT held: B puts one a little higher than the game's, X one above the table. The same button again, letting go
// of LT or taking the shot goes back to the game's camera. A key for each one does the same without a controller; then it stays until the key again or the shot. The height, lens and near clip of the one above follow Pool+ (see THIRD_PARTY.md).
#pragma once
#include "card.h"
#include "table.h"
namespace camera {
using namespace settings; using core::bits; using core::call; using core::Point;
constexpr float STEADY = 0.3f;  // LT only just pressed: the game's camera may still be on its way
enum View { NONE = -1, HIGHER, ABOVE };
int g_wanted = NONE, g_made = HIGHER;
bool g_held[2] = {}, g_keyHeld[2] = {}, g_byKey = false, g_measured = false, g_error = false;
float g_aimed = 0, g_ready = 0, g_fovNow = 0, g_back = 1.4f, g_up = 0.8f, g_ahead = 0.5f, g_fov = 50;
uint64_t g_cam = 0;
ULONGLONG g_released = 0;

void release() {
    if (!g_cam) return;
    call(game::RENDER_SCRIPT_CAMS, {0, 1, 300, 1, 0, 0});
    if (call(game::DOES_CAM_EXIST, {g_cam}) & 0xFF) { call(game::SET_CAM_ACTIVE, {g_cam, 0}); call(game::DESTROY_CAM, {g_cam, 0}); }
    g_cam = 0; g_released = GetTickCount64();
}
void measure(Point b, float dx, float dy) {  // the game's camera, seen from the cue ball
    const Point c = core::point(game::GET_FINAL_CAM_COORD, {}), r = core::point(game::GET_FINAL_CAM_ROT, {2});
    const float fov = core::real(call(game::GET_FINAL_CAM_FOV, {})), back = -((c.x - b.x) * dx + (c.y - b.y) * dy), up = c.z - b.z;
    const bool ok = back > 0.3f && back < 4 && up > 0.1f && up < 2;
    if (ok) {
        g_back = back; g_up = up; const float t = std::tan(-r.x);  // where it looks at the cloth
        g_ahead = std::clamp((t > 0.05f ? up / t : 9.f) - back, 0.f, 1.5f);
    }
    if (fov > 20 && fov < 90) g_fov = fov;
    g_measured = true;
    core::log("camera: the game's is %.2f m behind, %.2f m up, lens %.1f%s", back, up, fov, ok ? "" : " (not what was expected, using the usual one)");
}
void show(int view, uint64_t at, uint64_t z, uint64_t pitch, uint64_t yaw, float fov) {
    if (g_cam && !(call(game::DOES_CAM_EXIST, {g_cam}) & 0xFF)) g_cam = 0;
    if (g_cam && g_made != view) { call(game::SET_CAM_ACTIVE, {g_cam, 0}); call(game::DESTROY_CAM, {g_cam, 0}); g_cam = 0; }
    if (g_cam) {
        call(game::SET_CAM_COORD, {g_cam, at, z, 0}); call(game::SET_CAM_ROT, {g_cam, pitch, yaw, 2, 0});
        if (fov != g_fovNow) { call(game::SET_CAM_FOV, {g_cam, bits(fov)}); g_fovNow = fov; }
        return;
    }
    g_cam = uint32_t(call(game::CREATE_CAM, {shared_menu::hash("DEFAULT_SCRIPTED_CAMERA"), at, z, pitch, yaw, bits(fov), 1, 2}));
    if (!g_cam) { g_wanted = NONE; core::log("camera: the game did not make the camera"); return; }
    g_made = view; g_fovNow = fov;
    if (view == ABOVE) call(game::SET_CAM_NEAR_CLIP, {g_cam, bits(1.85f)});  // starts to draw 40 cm above the cloth, below the lamp (some hang low)
    call(game::SET_CAM_ACTIVE, {g_cam, 1}); call(game::RENDER_SCRIPT_CAMS, {1, 1, 300, 1, 0, 0});
}
float zoomed(float fov) { const int z = get(CAMERA_ZOOM); return z == 100 ? fov : 2 * std::atan(std::tan(fov * 0.00872664626f) * 100 / z) * 57.2957795f; }
void place(const table::Table& m) {
    const float a = m.cue * 0.01745329252f, tx = -std::cos(a), ty = -std::sin(a); const Point b = table::world(m, m.ball[0]);
    float dx = tx * m.axis[0][0] + ty * m.axis[1][0], dy = tx * m.axis[0][1] + ty * m.axis[1][1]; const float n = std::hypot(dx, dy);
    if (!(n > 0.5f) || !std::isfinite(b.x + b.y + b.z)) return;
    dx /= n; dy /= n;
    if (!g_measured) measure(b, dx, dy);
    if (g_wanted == ABOVE) {
        const float *o = m.axis[3], *y = m.axis[1];
        if (!std::isfinite(o[0] + o[1] + o[2] + y[0] + y[1])) return;
        return show(ABOVE, core::two(o[0], o[1]), bits(o[2] + m.z * m.axis[2][2] + 2.25f), core::two(-1.5707f, 0), bits(std::atan2(y[1], y[0])), zoomed(48));  // long sides across the screen
    }
    const float up = g_up + get(CAMERA_HEIGHT) / 100.f, back = std::max(0.3f, g_back + get(CAMERA_BACK) / 100.f);
    show(HIGHER, core::two(b.x - dx * back, b.y - dy * back), bits(b.z + up), core::two(-std::atan2(up, back + g_ahead) + get(CAMERA_TILT) * 0.01745329252f, 0), bits(std::atan2(-dx, dy)), zoomed(g_fov));
}
enum Reason { OPENED, NO_TABLE, NO_PAD, MENU, LT_UP, DPAD, LT_SHORT, NO_CUE_BALL, NOT_MADE, BAD_PLACE, NO_HINTS };
int g_why = OPENED;  // only for the log: why the view asked for is not on the screen in this frame
const uint8_t* g_yours = nullptr;  // the table, when it is your turn and the balls are still (match.h)
WORD button(int v) { return on(CAMERA_BUTTONS) ? (v ? core::LB : core::RB) : v ? core::X : core::B; }
void step(float dt) {
    g_why = OPENED;
    const WORD kButtons[] = {button(0), button(1)};
    const uint8_t* s = table::aiming(); core::Pad c;
    const bool free = s && !core::viseMenuOpen() && !shared_menu::g_open, read = free && core::readPad(c), aim = read && c.lt > 30;
    g_aimed = aim ? g_aimed + dt : 0; g_ready = free ? g_ready + dt : 0;
    const auto choose = [](int v, bool key) {
        g_wanted = g_wanted == v ? NONE : v; g_byKey = key && g_wanted != NONE;
        if (!g_cam && GetTickCount64() - g_released > 800) g_measured = false;  // sooner, it would measure a camera that is still coming back
    };
    const uint8_t* const cue = s ? s : table::withCue(); const bool front = cue && core::gameInFront();
    for (int v = 0; v < 2; ++v) {
        const bool down = front && settings::g_key[v] && GetAsyncKeyState(settings::g_key[v]) & 0x8000, fresh = down && !g_keyHeld[v];
        g_keyHeld[v] = down;
        if (!fresh) continue;
        static int said = 0; if (said < 40) { ++said; core::log("camera: key of the %s camera: %s", v ? "top" : "high", !on(CAMERA) ? "cameras are off" : !s ? "not aiming yet" : !free ? "a menu is open" : g_wanted == v ? "closes" : "opens"); }
        if (free && on(CAMERA)) choose(v, true);
    }
    for (int v = 0; v < 2; ++v) {
        const bool down = read && (c.buttons & kButtons[v]), fresh = down && !g_held[v];
        g_held[v] = down;
        if (!fresh || !aim || (c.buttons & (core::DOWN | core::LEFT))) continue;
        choose(v, false);
    }
    const bool keys = free && !read && (settings::g_key[0] || settings::g_key[1]);  // no controller at all
    if ((aim || keys) && on(CAMERA)) { card::g_hintKeys = keys; card::g_hint = GetTickCount64(); }
    if (!free || !on(CAMERA) || (!aim && !g_byKey)) { g_wanted = NONE; g_byKey = false; }
    const bool settled = (g_byKey ? g_ready : g_aimed) >= STEADY;
    if (g_wanted != NONE && !settled) g_why = LT_SHORT;
    if (g_wanted == NONE || !settled) return release();
    table::Table m; table::read(s, m);
    if (!m.there[0]) { g_why = NO_CUE_BALL; return; }
    place(m);
    if (!g_cam) g_why = g_wanted == NONE ? NOT_MADE : BAD_PLACE;
}
// Only a record, it changes nothing: when you asked for a camera in your turn and it did not open, one line for each aim, written when the aim ends,
// says what was in the way.
struct Watch { bool active, opened, b, x, dpad, hints; int why, block, lt, aiming, cue; float time, blocked, fine, quiet; };
void watch(float dt) {
    static Watch o; static bool held[2], padSeen = false; const WORD kButtons[] = {button(0), button(1)};
    const uint8_t* const t = table::listed(g_yours) ? g_yours : table::withCue();
    core::Pad c{}; const bool counts = on(CAMERA) && t, read = counts && core::readPad(c);
    if (!read) c = core::Pad{};
    bool fresh[2], up = true;
    for (int v = 0; v < 2; ++v) { const bool down = (c.buttons & kButtons[v]) != 0; fresh[v] = down && !held[v]; held[v] = down; up &= !down; }
    if (counts) {
        padSeen |= read;
        const bool menu = core::viseMenuOpen() || shared_menu::g_open, lt = c.lt > 30, tap = (fresh[0] || fresh[1]) && (lt || !menu), blind = !read && padSeen && t[game::CUE_IN_HAND];
        if (!o.active && (lt || tap || blind)) { o = Watch{}; o.active = true; }
        if (!o.active) return;
        const int block = !read ? NO_PAD : !table::aiming() ? NO_TABLE : menu ? MENU : OPENED;
        const bool dpad = (c.buttons & (core::DOWN | core::LEFT)) != 0;
        const auto keep = [&](int& where, int q) { where = q; if (q) { o.lt = c.lt; o.aiming = t[game::AIMING]; o.cue = t[game::CUE_IN_HAND]; } };
        o.time += dt; o.opened |= g_cam != 0; o.b |= fresh[0] && tap; o.x |= fresh[1] && tap; o.dpad |= dpad && tap; o.hints |= GetTickCount64() - card::g_hintSeen < 300;
        if (tap) keep(o.why, block ? block : !lt ? LT_UP : dpad ? DPAD : OPENED);
        if (g_why) keep(o.why, g_why);
        if (block && (lt || blind)) { if (o.block != block) { o.blocked = 0; keep(o.block, block); } o.blocked += dt; }
        if (!block && lt) { if (!o.why) keep(o.block, NO_HINTS); o.fine += dt; o.block = OPENED; o.blocked = 0; }
        o.quiet = lt || blind || !up ? 0 : o.quiet + dt;
        if (o.quiet < .5f) return;
    }
    if (!o.active) return;
    o.active = false;  // the aim is over: everything released, the shot taken or the turn gone
    const int q = o.opened ? OPENED : o.why ? o.why : o.block && o.blocked > 1.5f ? o.block : o.fine > 1 && !o.hints ? NO_HINTS : OPENED;
    if (!q) return;
    static const char* const n[] = {"", "table not found", "controller not read", "a menu was open", "LT not held", "D-pad held", "LT released before 0.3 s", "cue ball not on the table", "the game did not make the camera", "cue or table in an impossible place", "camera buttons not drawn"};
    static const char* const w[] = {"no", "yes"};
    core::log("camera: did not open: %s; table DC %d DE %d, LT %d, B %s, X %s, D-pad %s, buttons shown %s, aim of %.1f s%s", n[q], o.aiming, o.cue, o.lt, w[o.b], w[o.x], w[o.dpad], w[o.hints], o.time, on(CAMERA_BUTTONS) ? " (RB and LB in place of B and X)" : "");
}
void watchSafely(float dt) { static bool error = false; if (error) return; __try { watch(dt); } __except (EXCEPTION_EXECUTE_HANDLER) { error = true; } }
bool stepSafely(float dt) { __try { step(dt); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void tick(double dt) {
    table::g_above = g_cam && g_made == ABOVE;
    if (g_error) return;
    core::g_refused = false;
    const bool ok = stepSafely(float(std::clamp(dt, 0.0, 0.25)));
    if (ok && !core::g_refused) return watchSafely(float(std::clamp(dt, 0.0, 0.25)));
    g_error = true; core::log(ok ? "camera: VISE refused a function, off until the game restarts" : "camera: error, off until the game restarts");
    release(); core::g_refused = false;
}
}  // namespace camera
