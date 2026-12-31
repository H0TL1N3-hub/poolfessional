// Every setting: its line in the settings file, its limits and its value. The page (page.h) and the rest of the plugin read them here.
#pragma once
#include "core.h"
#include "shared_menu.h"
namespace settings {
enum Id { VALUE, SCORE, RESULT, LINE, LINE_AFTER, LINE_LENGTH, LINE_AFTER_LENGTH, LINE_WIDTH, LINE_CLEAR, CAMERA, CAMERA_HEIGHT, CAMERA_BACK, CAMERA_TILT, CAMERA_ZOOM, COUNT };
struct Setting { uint32_t kind; const wchar_t *section, *key; int lo, hi, step, def; };
constexpr int kValues[] = {0, 50, 100, 250, 500, 1000};  // the values of VALUE, in dollars; 0 = off. The file has the dollars themselves
constexpr int VALUES = 6, WHOLE_TABLE = 260;             // a line this long (cm) goes on until the cushion
const Setting kAll[COUNT] = {
    {HM_LIST, L"bet", L"table_value", 0, VALUES - 1, 1, 0},
    {HM_TOGGLE, L"screen", L"scoreboard", 0, 1, 1, 1}, {HM_TOGGLE, L"screen", L"result_card", 0, 1, 1, 1},
    {HM_TOGGLE, L"line", L"line", 0, 1, 1, 1}, {HM_TOGGLE, L"line", L"after_cushion", 0, 1, 1, 1}, {HM_SLIDER, L"line", L"length_cm", 20, WHOLE_TABLE, 20, WHOLE_TABLE},
    {HM_SLIDER, L"line", L"after_cushion_cm", 20, 200, 20, 60}, {HM_SLIDER, L"line", L"width", 30, 200, 10, 100}, {HM_SLIDER, L"line", L"transparency", 0, 94, 2, 76},
    {HM_TOGGLE, L"camera", L"cameras", 0, 1, 1, 1}, {HM_SLIDER, L"camera", L"height_cm", 10, 150, 5, 40}, {HM_SLIDER, L"camera", L"distance_cm", -50, 100, 5, 0},
    {HM_SLIDER, L"camera", L"tilt", -10, 10, 1, 0}, {HM_SLIDER, L"camera", L"zoom", 80, 200, 10, 100}};
std::atomic<int> g_value[COUNT];
std::atomic<bool> g_locked{false};  // a match is being played (bet.h): VALUE cannot be changed
int get(Id i) { return g_value[i]; }
bool on(Id i) { return g_value[i] != 0; }
void set(int i, int v) {
    if (i < 0 || i >= COUNT || (i == VALUE && g_locked)) return;
    v = std::clamp(v, kAll[i].lo, kAll[i].hi);
    if (g_value[i].exchange(v) != v) core::writeText(kAll[i].section, kAll[i].key, std::to_wstring(i == VALUE ? kValues[v] : v));
}
void load() {
    for (int i = 0; i < COUNT; ++i) {
        const Setting& s = kAll[i];
        if (i != VALUE) { g_value[i] = core::readInt(s.section, s.key, s.def, s.lo, s.hi); continue; }
        const int t = core::readInt(s.section, s.key, kValues[s.def], 0, 1000000); g_value[i] = s.def;  // any other number: off
        for (int k = 0; k < VALUES; ++k) if (kValues[k] == t) g_value[i] = k;
    }
}
}  // namespace settings
