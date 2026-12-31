// Stands in for VISE's xinput1_4.dll during the tests.
#include <windows.h>
#include <cstring>
static WORD g_buttons, g_mask; static BYTE g_lt; static int g_unplugged;
extern "C" __declspec(dllexport) void press(WORD b) { g_buttons = b; }
extern "C" __declspec(dllexport) void trigger(int v) { g_lt = BYTE(v); }
extern "C" __declspec(dllexport) void unplug(int v) { g_unplugged = v; }
extern "C" __declspec(dllexport) int maskNow() { return g_mask; }
extern "C" __declspec(dllexport) DWORD WINAPI vise_xinput_get_raw_state(DWORD i, BYTE* s) { if (i) return 1167; memset(s, 0, 16); memcpy(s + 4, &g_buttons, 2); return 0; }
extern "C" __declspec(dllexport) void WINAPI vise_xinput_set_compat_suppress_mask(WORD m) { g_mask = m; }
extern "C" __declspec(dllexport) DWORD WINAPI XInputGetState(DWORD i, BYTE* s) {
    if (i || g_unplugged) return 1167;
    memset(s, 0, 16); const WORD b = g_buttons & ~g_mask; memcpy(s + 4, &b, 2); if (g_mask != 0xFFFF) s[6] = g_lt;
    return 0;
}
