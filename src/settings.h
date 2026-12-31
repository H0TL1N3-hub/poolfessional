// Every setting: its line in the settings file, its limits and its value. The page (page.h) and the rest of the plugin read them here.
#pragma once
#include "core.h"
#include "shared_menu.h"
namespace settings {
enum Id { VALUE, SCORE, RESULT, LINE, LINE_AFTER, LINE_LENGTH, LINE_AFTER_LENGTH, LINE_WIDTH, LINE_CLEAR, CAMERA, CAMERA_BUTTONS, CAMERA_HEIGHT, CAMERA_BACK, CAMERA_TILT, CAMERA_ZOOM, COUNT };
struct Setting { uint32_t kind; const wchar_t *section, *key; int lo, hi, step, def; };
constexpr int kValues[] = {0, 50, 100, 250, 500, 1000};  // the values of VALUE, in dollars; 0 = off. The file has the dollars themselves
constexpr int VALUES = 6, WHOLE_TABLE = 260;             // a line this long (cm) goes on until the cushion
const Setting kAll[COUNT] = {
    {HM_LIST, L"bet", L"table_value", 0, VALUES - 1, 1, 0},
    {HM_TOGGLE, L"screen", L"scoreboard", 0, 1, 1, 1}, {HM_TOGGLE, L"screen", L"result_card", 0, 1, 1, 1},
    {HM_TOGGLE, L"line", L"line", 0, 1, 1, 1}, {HM_TOGGLE, L"line", L"after_cushion", 0, 1, 1, 1}, {HM_SLIDER, L"line", L"length_cm", 20, WHOLE_TABLE, 20, WHOLE_TABLE},
    {HM_SLIDER, L"line", L"after_cushion_cm", 20, 200, 20, 60}, {HM_SLIDER, L"line", L"width", 30, 200, 10, 100}, {HM_SLIDER, L"line", L"transparency", 0, 94, 2, 76},
    {HM_TOGGLE, L"camera", L"cameras", 0, 1, 1, 1}, {HM_LIST, L"camera", L"buttons", 0, 1, 1, 0}, {HM_SLIDER, L"camera", L"height_cm", 10, 150, 5, 40}, {HM_SLIDER, L"camera", L"distance_cm", -50, 100, 5, 0},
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
// The keys of the two cameras, higher and above: they need no controller. 0 = none. The names are the same as for open_key, plus Comma and Period.
int g_key[2] = {VK_OEM_COMMA, VK_OEM_PERIOD};
std::wstring g_keyName[2] = {L",", L"."};
int keyFrom(const std::wstring& t) { return t == L"," || !_wcsicmp(t.c_str(), L"Comma") ? VK_OEM_COMMA : t == L"." || !_wcsicmp(t.c_str(), L"Period") ? VK_OEM_PERIOD : shared_menu::keyFrom(t); }
void loadKeys() {
    const wchar_t* const name[] = {L"high_key", L"top_key"}; const wchar_t* const def[] = {L"Comma", L"Period"};
    const int page = shared_menu::keyFrom(core::readText(L"page", L"open_key", L"PageDown"));
    for (int i = 0; i < 2; ++i) {
        std::wstring t = core::readText(L"camera", name[i], def[i]); int k = keyFrom(t);
        if (k < 0) { core::log("camera: %s is not a key it knows; using %s", i ? "top_key" : "high_key", i ? "Period" : "Comma"); k = keyFrom(def[i]); }
        if (k && (k == (page < 0 ? VK_NEXT : page) || (i && k == g_key[0]))) { core::log("camera: %s already does something else in this mod; no key for this camera", i ? "top_key" : "high_key"); k = 0; }
        g_key[i] = k; g_keyName[i] = k == VK_OEM_COMMA ? L"," : k == VK_OEM_PERIOD ? L"." : L"";
        for (const auto& n : shared_menu::kKeyNames) if (k && n.key == k) for (const wchar_t* c = n.name; *c; ++c) g_keyName[i] += wchar_t(towupper(*c));
    }
}
void load() {
    loadKeys();
    for (int i = 0; i < COUNT; ++i) {
        const Setting& s = kAll[i];
        if (i != VALUE) { g_value[i] = core::readInt(s.section, s.key, s.def, s.lo, s.hi); continue; }
        const int t = core::readInt(s.section, s.key, kValues[s.def], 0, 1000000); g_value[i] = s.def;  // any other number: off
        for (int k = 0; k < VALUES; ++k) if (kValues[k] == t) g_value[i] = k;
    }
}
}  // namespace settings
