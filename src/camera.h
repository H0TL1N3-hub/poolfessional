// Two more cameras while you aim with LT held: B puts one a little higher than the game's, X one above the table. The same button again, letting go
// of LT or taking the shot goes back to the game's camera. The height, lens and near clip of the one above follow Pool+ (see THIRD_PARTY.md).
#pragma once
#include "card.h"
#include "table.h"
namespace camera {
using namespace settings; using core::bits; using core::call; using core::Point;
constexpr float STEADY = 0.3f;  // LT only just pressed: the game's camera may still be on its way
enum View { NONE = -1, HIGHER, ABOVE };
int g_wanted = NONE, g_made = HIGHER;
bool g_held[2] = {}, g_measured = false, g_error = false;
float g_aimed = 0, g_fovNow = 0, g_back = 1.4f, g_up = 0.8f, g_ahead = 0.5f, g_fov = 50;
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
    if (view == ABOVE) call(game::SET_CAM_NEAR_CLIP, {g_cam, bits(1.4f)});  // starts to draw below the lamp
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
void step(float dt) {
    constexpr WORD kButtons[] = {core::B, core::X};
    const uint8_t* s = table::aiming(); core::Pad c;
    const bool read = s && core::readPad(c) && !core::viseMenuOpen() && !shared_menu::g_open, aim = read && c.lt > 30;
    g_aimed = aim ? g_aimed + dt : 0;
    for (int v = 0; v < 2; ++v) {
        const bool down = read && (c.buttons & kButtons[v]), fresh = down && !g_held[v];
        g_held[v] = down;
        if (!fresh || !aim || (c.buttons & (core::DOWN | core::LEFT))) continue;
        g_wanted = g_wanted == v ? NONE : v;
        if (!g_cam && GetTickCount64() - g_released > 800) g_measured = false;  // sooner, it would measure a camera that is still coming back
    }
    if (aim && on(CAMERA)) card::g_hint = GetTickCount64();
    if (!aim) g_wanted = NONE;
    if (!on(CAMERA) || g_wanted == NONE || g_aimed < STEADY) return release();
    table::Table m; table::read(s, m);
    if (m.there[0]) place(m);
}
bool stepSafely(float dt) { __try { step(dt); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void tick(double dt) {
    if (g_error) return;
    core::g_refused = false;
    const bool ok = stepSafely(float(std::clamp(dt, 0.0, 0.25)));
    if (ok && !core::g_refused) return;
    g_error = true; core::log(ok ? "camera: VISE refused a function, off until the game restarts" : "camera: error, off until the game restarts");
    release(); core::g_refused = false;
}
}  // namespace camera
