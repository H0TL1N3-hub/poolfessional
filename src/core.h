// Log, settings file, native calls and the controller, shared by the rest of the plugin.
#pragma once
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>
#include "game_addresses.h"
#include "name.h"
#include "vise.h"

#define MOD_WIDE2(x) L##x
#define MOD_WIDE(x) MOD_WIDE2(x)

namespace core {
const vise_host_api_v1* g_host = nullptr;
HINSTANCE g_module = nullptr;
std::wstring g_folder, g_ini, g_log;
uint8_t* g_base = nullptr;   // start of the game image, only set when the build is the supported one
bool g_refused = false;      // VISE refused a native call since this was last cleared
uint64_t g_ped[2] = {};

// Files are written by a thread of their own: a busy disk must never hold the game back.
struct Job { std::string text; const wchar_t* section = nullptr; const wchar_t* key = nullptr; std::wstring value; };  // with a key: a line of the settings file
struct Writer { std::mutex mx; std::vector<Job> jobs; HANDLE wake = nullptr, thread = nullptr; bool quit = false; };
Writer* g_writer = nullptr;  // never freed: the thread may outlive everything else when the game closes
void writeLine(const wchar_t* section, const wchar_t* key, std::wstring v) {  // changes the value and keeps the explanation at the end of the line
    wchar_t old[512]; GetPrivateProfileStringW(section, key, L"", old, 512, g_ini.c_str());
    if (const wchar_t* note = wcschr(old, L';')) { const size_t at = note - old; v.append(at > v.size() ? at - v.size() : 1, L' '); v += note; }
    WritePrivateProfileStringW(section, key, v.c_str(), g_ini.c_str());
}
void save(const Job& j) {
    if (j.key) { writeLine(j.section, j.key, j.value); return; }
    if (FILE* f = _wfopen(g_log.c_str(), L"ab")) { fwrite(j.text.data(), 1, j.text.size(), f); fclose(f); }
}
DWORD WINAPI writerThread(void* p) {
    Writer& w = *static_cast<Writer*>(p);
    for (;;) {
        WaitForSingleObject(w.wake, INFINITE);
        std::vector<Job> jobs; bool quit;
        { std::lock_guard<std::mutex> lock(w.mx); jobs.swap(w.jobs); quit = w.quit; }
        for (const auto& j : jobs) save(j);
        if (quit) return 0;
    }
}
void push(Job j) {
    if (!g_writer || !g_writer->thread) { save(j); return; }
    {
        std::lock_guard<std::mutex> lock(g_writer->mx);
        if (g_writer->jobs.size() > 2000) return;  // the disk stopped answering
        g_writer->jobs.push_back(std::move(j));
    }
    SetEvent(g_writer->wake);
}
void startWriter() {
    g_writer = new Writer; g_writer->wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (g_writer->wake) g_writer->thread = CreateThread(nullptr, 0, writerThread, g_writer, 0, nullptr);
}
void stopWriter() {  // writes what is left; the thread must be gone before the plugin is unloaded
    if (!g_writer || !g_writer->thread) return;
    { std::lock_guard<std::mutex> lock(g_writer->mx); g_writer->quit = true; }
    SetEvent(g_writer->wake); WaitForSingleObject(g_writer->thread, INFINITE);
    CloseHandle(g_writer->thread); CloseHandle(g_writer->wake); g_writer->thread = nullptr;
}
void log(const char* fmt, ...) {
    SYSTEMTIME t; GetLocalTime(&t);
    char b[700]; const int n = snprintf(b, sizeof b, "[%02d:%02d:%02d] ", t.wHour, t.wMinute, t.wSecond);
    va_list a; va_start(a, fmt); vsnprintf(b + n, sizeof b - n, fmt, a); va_end(a);
    push({std::string(b) + "\r\n"});
}
int readInt(const wchar_t* section, const wchar_t* key, int def, int lo, int hi) { return std::clamp(int(GetPrivateProfileIntW(section, key, def, g_ini.c_str())), lo, hi); }
std::wstring withoutNote(std::wstring v) { v.erase(std::min(v.find(L';'), v.size())); v.erase(v.find_last_not_of(L' ') + 1); return v; }
std::wstring readText(const wchar_t* section, const wchar_t* key, const wchar_t* def) { wchar_t b[128]; GetPrivateProfileStringW(section, key, def, b, 128, g_ini.c_str()); return withoutNote(b); }
void writeText(const wchar_t* section, const wchar_t* key, const std::wstring& v) { push({"", section, key, v}); }

uint64_t bits(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }
uint64_t two(float x, float y) { return bits(x) | bits(y) << 32; }
float real(uint64_t v) { const uint32_t b = uint32_t(v); float f; memcpy(&f, &b, 4); return f; }

// Natives may only be called from the script tick.
uint64_t call(uint64_t hash, std::initializer_list<uint64_t> args, uint64_t* second = nullptr) {
    vise_native_ctx_v1 c{}; c.size = sizeof c;
    for (uint64_t a : args) c.args[c.arg_count++] = a;
    if (g_host->invoke_native(g_host->ctx, hash, &c) != VISE_OK) { g_refused = true; return 0; }
    if (second) *second = c.returns[1];
    return c.returns[0];
}
struct Point { float x, y, z; };
Point point(uint64_t hash, std::initializer_list<uint64_t> args) { uint64_t z = 0; const uint64_t xy = call(hash, args, &z); return {real(xy), real(xy >> 32), real(z)}; }
bool capability(const char* name) {
    int32_t has = 0;
    return g_host->query_capability(g_host->ctx, vise_str_view_t{name, strlen(name)}, &has) == VISE_OK && has;
}
void start(const vise_host_api_v1* host) {
    g_host = host;
    wchar_t p[MAX_PATH]{}; GetModuleFileNameW(g_module, p, MAX_PATH);
    if (wchar_t* s = wcsrchr(p, L'\\')) s[1] = 0;
    g_folder = p; g_ini = g_folder + MOD_WIDE(MOD_FILE) L".ini"; g_log = g_folder + MOD_WIDE(MOD_FILE) L".log";
    DeleteFileW(g_log.c_str());
    startWriter();
}
bool findGame() {  // false: another build of the game, leave it alone
    vise_target_image_info_v1 i{}; i.size = sizeof i;
    if (g_host->target_image(g_host->ctx, &i) != VISE_OK || !i.base_address) { log("the game image was not identified: the mod stays off"); return false; }
    if (i.coff_timestamp != game::kTimestamp) { log("unsupported game build (%08X, expected %08X): the mod stays off", i.coff_timestamp, game::kTimestamp); return false; }
    g_base = reinterpret_cast<uint8_t*>(i.base_address);
    return true;
}
bool findPlayer() {
    uint64_t p[2] = {}; p[0] = call(game::PLAYER_PED_ID, {}, &p[1]);
    if ((!p[0] && !p[1]) || !(call(game::DOES_ENTITY_EXIST, {p[0], p[1]}) & 0xFF)) return false;
    g_ped[0] = p[0]; g_ped[1] = p[1]; return true;
}
bool copy(uint64_t from, void* to, size_t n) { SIZE_T done = 0; return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(from), to, n, &done) && done == n; }  // fails instead of crashing

// On a wide screen the game keeps its HUD in a 16:9 area in the middle, unless a widescreen mod changed that.
bool wideHud() { return g_base && g_base[game::kWideHud] == 0xEB; }
float hudWidth(float w, float h) { return wideHud() ? w : std::min(w, h * 16 / 9); }

// ---- controller: asks for the four pads every 2 s at most, because asking for one that is not there is slow ----
struct Pad { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };  // XINPUT_STATE
enum : WORD { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, LB = 0x100, RB = 0x200, A = 0x1000, B = 0x2000, X = 0x4000 };
// Which library has the controller depends on the launcher. The ones already loaded by the game come first; the one of Windows is loaded only when there is none.
using ReadXInput = DWORD(WINAPI*)(DWORD, Pad*);
constexpr const wchar_t* kXInput[] = {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"};
void padFrom(const char* name) { static const char* last = nullptr; if (last != name) { last = name; log("controller: read through %s", name); } }
bool readXInput(Pad& c) {
    static ReadXInput f = nullptr; static const char* from = "";
    static DWORD which = 4; static ULONGLONG later = 0;
    if (which < 4 && f(which, &c) == 0) return true;
    which = 4;
    if (GetTickCount64() < later) return false;
    later = GetTickCount64() + 2000;
    static const char* const names[] = {"xinput1_4", "xinput1_3", "xinput9_1_0"}; bool any = false;
    const auto ask = [&](HMODULE m, const char* name) {
        const auto g = m ? reinterpret_cast<ReadXInput>(GetProcAddress(m, "XInputGetState")) : nullptr; if (!g) return false;
        any = true;
        for (DWORD i = 0; i < 4; ++i) { c = Pad{}; if (g(i, &c) == 0) { f = g; which = i; from = name; padFrom(from); return true; } }
        return false;
    };
    for (int k = 0; k < 3; ++k) if (ask(GetModuleHandleW(kXInput[k]), names[k])) return true;
    if (!any) { static const HMODULE own = LoadLibraryExW(kXInput[0], nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); if (ask(own, "the xinput1_4 of Windows")) return true; }
    c = Pad{};
    return false;
}
// PlayStation and other controllers, when the launcher uses SDL. It only looks at the ones the launcher has open. Adapted from VISE (see THIRD_PARTY.md).
bool readSdl(Pad& c) {
    const HMODULE m = GetModuleHandleW(L"SDL3.dll"); if (!m) return false;
    static HMODULE known = nullptr;
    static uint32_t* (*list)(int*); static void* (*find)(uint32_t); static bool (*button)(void*, int); static int16_t (*axis)(void*, int); static void (*drop)(void*); static void (*lock)(); static void (*unlock)(); static const char* (*nameOf)(void*);
    if (known != m) {
        const auto get = [m](auto& f, const char* n) { f = reinterpret_cast<std::remove_reference_t<decltype(f)>>(GetProcAddress(m, n)); };
        get(list, "SDL_GetGamepads"); get(find, "SDL_GetGamepadFromID"); get(button, "SDL_GetGamepadButton"); get(axis, "SDL_GetGamepadAxis"); get(drop, "SDL_free"); get(lock, "SDL_LockJoysticks"); get(unlock, "SDL_UnlockJoysticks"); get(nameOf, "SDL_GetGamepadName"); known = m;
    }
    if (!list || !find || !button || !axis || !drop || !lock || !unlock) return false;
    struct Hold { Hold() { lock(); } ~Hold() { unlock(); } } const hold;  // nobody closes a controller while it is being read
    int n = 0; uint32_t* const ids = list(&n); if (!ids) return false;
    static constexpr WORD kButtons[] = {0x1000, 0x2000, 0x4000, 0x8000, 0x0020, 0x0400, 0x0010, 0x0040, 0x0080, 0x0100, 0x0200, UP, DOWN, LEFT, RIGHT};
    bool any = false; c = Pad{};
    for (int i = 0; i < n; ++i) {
        void* const p = find(ids[i]); if (!p) continue;
        if (const char* t = nameOf ? nameOf(p) : nullptr) if (!strcmp(t, "VISE Virtual Controller")) continue;  // that one is the keyboard
        for (int k = 0; k < 15; ++k) if (button(p, k)) c.buttons |= kButtons[k];
        c.lt = std::max(c.lt, BYTE(std::max<int>(axis(p, 4), 0) * 255 / 32767)); any = true;
    }
    drop(ids);
    if (any) padFrom("SDL3");
    return any;
}
bool readPad(Pad& c) { c = Pad{}; if (readXInput(c)) return true; if (readSdl(c)) return true; c = Pad{}; return false; }
bool viseMenuOpen() { int32_t m = 0; return g_host->is_menu_open && g_host->is_menu_open(g_host->ctx, &m) == VISE_OK && m; }
bool gameInFront() { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId(); }
}  // namespace core
