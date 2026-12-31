// One MODS page in the Start menu for every mod that includes this file. The mods find each other when the game starts; one of them puts the entry
// in the Start menu and draws the page, the others only hand over their settings. Needs vise.h, user32.lib and gdi32.lib, and nothing else.
// Include it in one .cpp of each plugin. How to use it: docs/shared-menu.md. MIT licence, see LICENSE.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>
#include "vise.h"

// ================================================================================================================================
// What crosses from one mod to another. FROZEN: fields may only be added at the end, and "size" tells which ones are there.
// ================================================================================================================================
extern "C" {
enum { HM_TOGGLE = 0, HM_SLIDER = 1, HM_LIST = 2 };  // hm_item_v1::kind. A toggle goes from 0 to 1; a list goes round from hi to lo
enum { HM_BUSY = 1 };                                // hm_section_v1::state: another mod controls this, changes have no effect
struct hm_item_v1 {
    uint32_t size, kind;
    int32_t lo, hi, step, def;
    const wchar_t *name, *help, *group;              // group: a heading above this item; null = none
};
// lang is one of kCodes below. The functions run on the drawing thread, never at the same time as leave(): they must be quick, must not call natives,
// must not wait for the script tick and must not call back into shared_menu. Texts must stay valid until the next call; they are copied at once.
struct hm_section_v1 {
    uint32_t size, reserved;
    const char* id;                                  // up to 31 letters, always the same for the same mod
    void* user;
    const wchar_t* (*title)(void* user, const char* lang);                            // name of the mod: the tab
    int32_t (*count)(void* user);
    int32_t (*item)(void* user, int32_t i, const char* lang, hm_item_v1* out);        // 0 = leave this one out
    int32_t (*get)(void* user, int32_t i);
    void (*set)(void* user, int32_t i, int32_t v);                                    // apply and save
    uint32_t (*state)(void* user, int32_t i);                                         // may be null
    const wchar_t* (*value_text)(void* user, int32_t i, int32_t v, const char* lang); // needed by lists; null text = the number
};
struct hm_slot_v1 {
    uint32_t used, renderer;
    HMODULE module;
    uint64_t token;
    const hm_section_v1* section;
    uint32_t can_host, _pad;
    char id[32];
};
struct hm_registry_v1 {                              // one per process, in memory that belongs to no mod; never freed
    uint32_t size, slot_size, slots, _pad;
    SRWLOCK lock;                                    // shared while calling into a section, exclusive to change anything here
    uint64_t next_token, host;                       // host: the token of the mod that has the entry, 0 = nobody
    hm_slot_v1 slot[16];
};
}  // extern "C"
#ifndef SHARED_MENU_RENDERER
#define SHARED_MENU_RENDERER 1                       // raise it when the page gets better: the newest one is the one that draws
#endif

namespace shared_menu {

// ================================================================================================================================
// Language: always the one of the game, one of these thirteen; English for any other
// ================================================================================================================================
enum Language { EN, PT, ES, ES_419, FR, IT, DE, PL, RU, JA, KO, ZH, ZH_TW, LANGUAGES };
inline const char* const kCodes[LANGUAGES] = {"en", "pt", "es", "es-419", "fr", "it", "de", "pl", "ru", "ja", "ko", "zh", "zh-tw"};
enum Common { YES, NO, DEFAULT, BACK, RESTORE, BUSY, COMMONS };
inline const wchar_t* const kCommon[LANGUAGES][COMMONS] = {
    {L"Yes", L"No", L"Default: ", L"BACK", L"RESTORE DEFAULT", L"Another mod is already controlling this, so changes here have no effect."},
    {L"Sim", L"Não", L"Padrão: ", L"VOLTAR", L"RESTAURAR PADRÃO", L"Outro mod já está controlando isto, então mudar aqui não tem efeito."},
    {L"Sí", L"No", L"Predeterminado: ", L"VOLVER", L"RESTAURAR VALOR", L"Otro mod ya controla esto, así que los cambios aquí no tienen efecto."},
    {L"Sí", L"No", L"Predeterminado: ", L"VOLVER", L"RESTAURAR VALOR", L"Otro mod ya controla esto, así que los cambios aquí no tienen efecto."},
    {L"Oui", L"Non", L"Par défaut : ", L"RETOUR", L"VALEUR PAR DÉFAUT", L"Un autre mod contrôle déjà ce réglage : le modifier ici n’a aucun effet."},
    {L"Sì", L"No", L"Predefinito: ", L"INDIETRO", L"RIPRISTINA", L"Un altro mod controlla già questa opzione, quindi le modifiche qui non hanno effetto."},
    {L"Ja", L"Nein", L"Standard: ", L"ZURÜCK", L"STANDARD WIEDERHERSTELLEN", L"Eine andere Mod steuert dies bereits, Änderungen hier haben daher keine Wirkung."},
    {L"Tak", L"Nie", L"Domyślnie: ", L"WSTECZ", L"PRZYWRÓĆ DOMYŚLNE", L"Inny mod już tym steruje, więc zmiany tutaj nie mają wpływu."},
    {L"Да", L"Нет", L"По умолчанию: ", L"НАЗАД", L"ПО УМОЛЧАНИЮ", L"Этим уже управляет другой мод, поэтому изменения здесь не действуют."},
    {L"はい", L"いいえ", L"初期設定：", L"戻る", L"初期設定に戻す", L"別のMODがすでにこの項目を制御しているため、ここで変更しても効果はありません。"},
    {L"예", L"아니요", L"기본값: ", L"뒤로", L"기본값 복원", L"다른 모드가 이미 이 항목을 제어하고 있어 여기서 변경해도 효과가 없습니다."},
    {L"是", L"否", L"默认：", L"返回", L"恢复默认", L"另一个模组已在控制此项，在这里更改不会生效。"},
    {L"是", L"否", L"預設：", L"返回", L"恢復預設", L"另一個模組已在控制此項目，在這裡更改不會生效。"},
};
inline void (*g_print)(const char*) = nullptr;
inline void say(const char* fmt, ...) {
    if (!g_print) return;
    char b[600]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); g_print(b);
}
inline std::atomic<int> g_language{EN};
inline int language() { return g_language; }  // the language to use now, page or not
inline const wchar_t* common(Common t) { return kCommon[language()][t]; }

inline uint32_t hash(const char* s) {  // the game names languages by this hash of the locale, such as "pt-br"
    uint32_t h = 0;
    for (; *s; ++s) { h += uint8_t(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; return h + (h << 15);
}
inline int localeLanguage(const std::string& base, const std::string& region) {  // lower case; -1: not one of ours
    if (base == "es") return region.empty() || region == "es" ? ES : ES_419;
    if (base == "zh") return region == "tw" || region == "hk" || region == "mo" || region == "cht" || region.rfind("hant", 0) == 0 ? ZH_TW : ZH;
    for (int i = 0; i < LANGUAGES; ++i) if (base == kCodes[i]) return i;
    return -1;
}
inline int fromGame(uint32_t v) {  // the game only gives the hash, so the locales it may stand for are tried one by one
    static const char* const kBases[] = {"en", "pt", "es", "fr", "it", "de", "pl", "ru", "ja", "ko", "zh"};
    static const char* const kRegions[] = {"", "us", "gb", "au", "ca", "nz", "ie", "hk", "sg", "in", "za", "ae", "il", "sa", "cz", "hu", "sk", "gr", "br", "pt", "es", "mx", "419", "ar", "cl", "co", "pe",
        "fr", "be", "ch", "lu", "it", "de", "at", "pl", "ru", "jp", "kr", "cn", "tw", "mo", "hans", "hant", "chs", "cht", "hans-cn", "hans-sg", "hant-tw", "hant-hk", "hant-mo"};
    for (const char* b : kBases) for (const char* r : kRegions) for (const char* sep : {"-", "_"})
        if (hash((*r ? std::string(b) + sep + r : std::string(b)).c_str()) == v) return localeLanguage(b, r);
    return -1;
}
inline int fromCode(const char* c) { for (int i = 0; i < LANGUAGES; ++i) if (!strcmp(c, kCodes[i])) return i; return EN; }  // the "lang" a section receives
inline void follow(uint32_t gameValue) {
    static uint32_t last = 0;
    if (!gameValue || gameValue == last) return;
    last = gameValue;
    const int l = fromGame(gameValue);
    g_language = l < 0 ? EN : l;
    say("language: the game reports %08X, using %s%s", gameValue, kCodes[g_language], l < 0 ? " (not one of ours)" : "");
}

// ================================================================================================================================
// The register: who is here, and who has the entry in the Start menu
// ================================================================================================================================
struct Options {
    const vise_host_api_v1* host = nullptr;
    const hm_section_v1* section = nullptr;    // must live as long as the plugin
    bool row = true;                           // false: never put an entry in the Start menu, only offer the settings to the others
    std::wstring label;                        // name of the entry; empty = MODS
    void (*log)(const char*) = nullptr;
};
inline Options g_me;
inline hm_registry_v1* g_reg = nullptr;
inline HANDLE g_map = nullptr;
inline uint64_t g_token = 0;                   // 0 = not in the register
struct Shared { hm_registry_v1* r; explicit Shared(hm_registry_v1* x) : r(x) { AcquireSRWLockShared(&r->lock); } ~Shared() { ReleaseSRWLockShared(&r->lock); } };
struct Alone { hm_registry_v1* r; explicit Alone(hm_registry_v1* x) : r(x) { AcquireSRWLockExclusive(&r->lock); } ~Alone() { ReleaseSRWLockExclusive(&r->lock); } };
inline hm_slot_v1& slotAt(uint32_t i) { return *reinterpret_cast<hm_slot_v1*>(reinterpret_cast<uint8_t*>(g_reg->slot) + size_t(i) * g_reg->slot_size); }
struct Pin {  // keeps the other mod loaded while it is being called; false when it is already gone
    HMODULE m = nullptr; bool good = false;
    Pin(HMODULE expected, const void* inside) { good = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, static_cast<LPCWSTR>(inside), &m) && m == expected; }
    ~Pin() { if (m) FreeLibrary(m); }
    Pin(const Pin&) = delete;
};
inline bool alive(const hm_slot_v1& s) { return s.used && Pin(s.module, s.section).good; }
inline hm_registry_v1* newRegistry() {
    auto* r = static_cast<hm_registry_v1*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(hm_registry_v1)));
    if (r) { r->size = sizeof *r; r->slot_size = sizeof(hm_slot_v1); r->slots = 16; r->next_token = 1; InitializeSRWLock(&r->lock); }
    return r;
}
inline void findRegistry() {  // a small named block holds its address; the name has the process in it
    struct Block { uint64_t magic, address; };
    constexpr uint64_t kMagic = 0x31554E454D4D48ull;
    wchar_t name[80]; swprintf_s(name, L"Local\\HotlineMods.SharedMenu.1.%lu", GetCurrentProcessId());
    const HANDLE gate = CreateMutexW(nullptr, FALSE, (std::wstring(name) + L".gate").c_str());
    const DWORD w = gate ? WaitForSingleObject(gate, 3000) : WAIT_FAILED;
    if (w == WAIT_OBJECT_0 || w == WAIT_ABANDONED) {
        g_map = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Block), name);
        if (auto* b = g_map ? static_cast<Block*>(MapViewOfFile(g_map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Block))) : nullptr) {
            if (b->magic == kMagic) g_reg = reinterpret_cast<hm_registry_v1*>(b->address);
            else if ((g_reg = newRegistry()) != nullptr) { b->address = reinterpret_cast<uint64_t>(g_reg); b->magic = kMagic; }
            UnmapViewOfFile(b);
        }
        ReleaseMutex(gate);
    }
    if (gate) CloseHandle(gate);
    if (!g_reg) { say("menu: the other mods cannot be reached; this one has its own entry"); g_reg = newRegistry(); }
}
inline void sweep() {  // with the lock: forget mods that went away without saying so
    for (uint32_t i = 0; i < g_reg->slots; ++i) { auto& s = slotAt(i); if (s.used && !alive(s)) { if (g_reg->host == s.token) g_reg->host = 0; s.used = 0; } }
}
inline hm_slot_v1* mine() { for (uint32_t i = 0; g_token && i < g_reg->slots; ++i) if (slotAt(i).used && slotAt(i).token == g_token) return &slotAt(i); return nullptr; }
inline void join(bool canHost) {
    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(g_me.section), &self)) return;
    const Alone lock(g_reg);
    sweep();
    hm_slot_v1* free = nullptr;
    for (uint32_t i = 0; i < g_reg->slots; ++i) { auto& s = slotAt(i); if (!s.used) { if (!free) free = &s; } else if (!strncmp(s.id, g_me.section->id, 31)) { say("menu: %s is already loaded from another file; this copy stays out of the menu", s.id); return; } }
    if (!free) { say("menu: no room left"); return; }
    *free = {}; free->renderer = SHARED_MENU_RENDERER; free->module = self; free->section = g_me.section; free->can_host = canHost;
    strncpy_s(free->id, g_me.section->id, 31); free->token = g_token = g_reg->next_token++; free->used = 1;
}
// The newest page wins, then the first by name. Whoever has the entry keeps it until it leaves.
inline bool elected() {
    { const Shared lock(g_reg);
      if (g_reg->host == g_token) return true;
      if (g_reg->host) for (uint32_t i = 0; i < g_reg->slots; ++i) if (slotAt(i).token == g_reg->host && alive(slotAt(i))) return false; }
    const Alone lock(g_reg);
    sweep();
    if (g_reg->host) return g_reg->host == g_token;
    const hm_slot_v1* best = nullptr;
    for (uint32_t i = 0; i < g_reg->slots; ++i) { const auto& s = slotAt(i); if (s.used && s.can_host && (!best || s.renderer > best->renderer || (s.renderer == best->renderer && strcmp(s.id, best->id) < 0))) best = &s; }
    if (!best || best->token != g_token) return false;
    g_reg->host = g_token; return true;
}
inline void giveUp() {  // this mod cannot have the entry; another may
    const Alone lock(g_reg);
    if (auto* s = mine()) s->can_host = 0;
    if (g_reg->host == g_token) g_reg->host = 0;
}
inline void leave() {  // waits for a call in progress; after this nobody calls into this mod
    if (!g_reg || !g_token) return;
    const Alone lock(g_reg);
    if (auto* s = mine()) { if (g_reg->host == g_token) g_reg->host = 0; *s = {}; }
    g_token = 0;
}

// ---- calls into a section: a mistake in one mod must not take the page down ----
inline bool copyText(const wchar_t* s, wchar_t (&out)[900]) { __try { size_t n = 0; if (s) for (; n < 899 && s[n]; ++n) out[n] = s[n]; out[n] = 0; return true; } __except (EXCEPTION_EXECUTE_HANDLER) { out[0] = 0; return false; } }
inline bool readSection(const hm_section_v1* s, hm_section_v1& o) { __try { memset(&o, 0, sizeof o); memcpy(&o, s, std::min<size_t>(s->size, sizeof o)); return o.title && o.count && o.item && o.get && o.set; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
inline bool callTitle(const hm_section_v1& s, const char* l, wchar_t (&o)[900]) { __try { return copyText(s.title(s.user, l), o); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
inline int callCount(const hm_section_v1& s) { __try { return std::clamp(int(s.count(s.user)), 0, 64); } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; } }
inline bool callItem(const hm_section_v1& s, int i, const char* l, hm_item_v1& o, wchar_t (&n)[900], wchar_t (&h)[900], wchar_t (&g)[900]) {
    __try { memset(&o, 0, sizeof o); o.size = sizeof o; return s.item(s.user, i, l, &o) && o.kind <= HM_LIST && o.hi >= o.lo && copyText(o.name, n) && copyText(o.help, h) && copyText(o.group, g); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline bool callGet(const hm_section_v1& s, int i, int& v, uint32_t& state) { __try { v = s.get(s.user, i); state = s.state ? s.state(s.user, i) : 0; return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
inline bool callSet(const hm_section_v1& s, int i, int v) { __try { s.set(s.user, i, v); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
inline bool callText(const hm_section_v1& s, int i, int v, const char* l, wchar_t (&o)[900]) { __try { o[0] = 0; return s.value_text && copyText(s.value_text(s.user, i, v, l), o) && o[0]; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }

// ================================================================================================================================
// The page
// ================================================================================================================================
struct Row {
    int item, kind, lo, hi, step, def, value; bool busy; std::wstring name, help, group, shown, shownDefault;
    bool operator==(const Row& o) const { return item == o.item && kind == o.kind && lo == o.lo && hi == o.hi && def == o.def && value == o.value && busy == o.busy && name == o.name && help == o.help && group == o.group && shown == o.shown && shownDefault == o.shownDefault; }
};
struct Tab { uint64_t token; std::string id; std::wstring title; bool operator==(const Tab& o) const { return token == o.token && title == o.title; } };
struct View {
    std::vector<Tab> tabs; std::vector<Row> rows; int tab = 0, row = 0, language = 0;
    bool operator==(const View& o) const { return tab == o.tab && row == o.row && language == o.language && tabs == o.tabs && rows == o.rows; }
};
inline View g_view;
inline std::string g_tabId;        // the tab on screen, by mod: tabs may come and go
inline int g_row = 0;
template <class F> void withSection(uint64_t token, F f) {
    const Shared lock(g_reg);
    for (uint32_t i = 0; i < g_reg->slots; ++i) {
        const auto& s = slotAt(i); if (!s.used || s.token != token) continue;
        const Pin pin(s.module, s.section); hm_section_v1 c;
        if (pin.good && readSection(s.section, c)) f(c);
        return;
    }
}
inline View look() {  // asks every mod what it has now
    View v; v.language = language(); const char* const l = kCodes[v.language]; wchar_t a[900], b[900], c[900];
    { const Shared lock(g_reg);
      for (uint32_t i = 0; i < g_reg->slots; ++i) {
          const auto& s = slotAt(i); if (!s.used) continue;
          const Pin pin(s.module, s.section); hm_section_v1 x;
          if (!pin.good || !readSection(s.section, x)) continue;
          hm_item_v1 o; int val; uint32_t state; bool any = false;  // a mod without a single good setting has no tab
          for (int k = 0, n = callCount(x); k < n && !any; ++k) any = callItem(x, k, l, o, a, b, c) && callGet(x, k, val, state);
          if (any && callTitle(x, l, a)) v.tabs.push_back({s.token, s.id, a});
      } }
    std::sort(v.tabs.begin(), v.tabs.end(), [](const Tab& p, const Tab& q) { return p.id < q.id; });
    for (size_t i = 0; i < v.tabs.size(); ++i) if (v.tabs[i].id == g_tabId) v.tab = int(i);
    if (v.tabs.empty()) return v;
    withSection(v.tabs[v.tab].token, [&](const hm_section_v1& s) {
        const int n = callCount(s);
        for (int i = 0; i < n; ++i) {
            hm_item_v1 o; int val = 0; uint32_t state = 0;
            if (!callItem(s, i, l, o, a, b, c) || !callGet(s, i, val, state)) continue;
            Row r{i, int(o.kind), o.kind == HM_TOGGLE ? 0 : o.lo, o.kind == HM_TOGGLE ? 1 : o.hi, std::max(1, int(o.step)), o.def, val, (state & HM_BUSY) != 0, a, b, c};
            const auto show = [&](int x) { return r.kind == HM_TOGGLE ? std::wstring(kCommon[v.language][x ? YES : NO]) : callText(s, i, x, l, a) ? std::wstring(a) : std::to_wstring(x); };
            r.shown = show(val); r.shownDefault = show(r.def); v.rows.push_back(std::move(r));
        }
    });
    if (v.rows.empty()) return v;
    v.row = std::clamp(g_row, 0, int(v.rows.size()) - 1);
    return v;
}
inline void change(const Row& r, int v) {
    if (v == r.value) return;
    withSection(g_view.tabs[g_view.tab].token, [&](const hm_section_v1& s) { callSet(s, r.item, v); });
}

// ---- text, through GDI: every script shows up whatever language the game runs in ----
enum Style { TITLE, GROUP, BODY, FOOT, BUTTON, STYLES };
enum Face { LATIN, JAPANESE, KOREAN, SIMPLIFIED, TRADITIONAL, FACES };  // the same character is drawn differently in each Asian language
inline int faceOf(const std::wstring& s, int language) {
    if (std::none_of(s.begin(), s.end(), [](wchar_t c) { return c >= 0x2E80 || (c >= 0x1100 && c < 0x1200); })) return LATIN;
    return language == JA ? JAPANESE : language == KO ? KOREAN : language == ZH_TW ? TRADITIONAL : SIMPLIFIED;
}
struct Pen {  // draws one string as a coverage mask
    HDC dc = nullptr; HBITMAP bmp = nullptr; HGDIOBJ old = nullptr; uint32_t* px = nullptr; HFONT fonts[STYLES][FACES] = {}; int language = 0;
    static constexpr int W = 1280, H = 460;
    bool open() {
        if (dc) return px != nullptr;
        dc = CreateCompatibleDC(nullptr);
        if (!dc) return false;
        BITMAPINFO b{}; b.bmiHeader = {sizeof b.bmiHeader, W, -H, 1, 32, BI_RGB};
        void* p = nullptr; bmp = CreateDIBSection(dc, &b, DIB_RGB_COLORS, &p, nullptr, 0);
        if (!bmp) return false;
        px = static_cast<uint32_t*>(p); old = SelectObject(dc, bmp);
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255));
        return true;
    }
    void close() {
        if (!dc) return;
        if (old) SelectObject(dc, old);
        SelectObject(dc, GetStockObject(SYSTEM_FONT));
        for (auto& s : fonts) for (auto& f : s) { if (f) DeleteObject(f); f = nullptr; }
        if (bmp) DeleteObject(bmp);
        DeleteDC(dc); dc = nullptr; bmp = nullptr; old = nullptr; px = nullptr;
    }
    void font(Style s, const std::wstring& t) {
        static const int size[STYLES] = {66, 38, 34, 28, 26}, weight[STYLES] = {700, 700, 600, 700, 700};
        static const wchar_t* const face[FACES] = {L"Segoe UI", L"Yu Gothic UI", L"Malgun Gothic", L"Microsoft YaHei UI", L"Microsoft JhengHei UI"};
        const int k = faceOf(t, language); HFONT& f = fonts[s][k];
        if (!f) f = CreateFontW(-size[s], 0, 0, 0, weight[s], 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face[k]);
        SelectObject(dc, f);
    }
    UINT wrapping() const { return DT_WORDBREAK | (language == KO ? DT_NOFULLWIDTHCHARBREAK : 0); }  // Korean lines break between words
    SIZE measure(Style s, const std::wstring& t, int wrap = 0) {
        font(s, t); RECT r{0, 0, wrap ? wrap : W, H};
        DrawTextW(dc, t.c_str(), int(t.size()), &r, DT_CALCRECT | DT_NOPREFIX | (wrap ? wrapping() : DT_SINGLELINE));
        return {r.right, r.bottom};
    }
    SIZE draw(Style s, const std::wstring& t, UINT flags, int width) {  // left in px, at (0, 0)
        font(s, t); memset(px, 0, size_t(W) * H * 4);
        RECT r{0, 0, width, H}; DrawTextW(dc, t.c_str(), int(t.size()), &r, DT_NOPREFIX | flags); GdiFlush();
        return {std::min(width, W), H};
    }};
inline Pen g_pen;

// ---- shapes: everything is measured on a 1440 line screen ----
using Color = const uint8_t[3];
inline Color WHITE = {248, 248, 250}, PINK = {255, 139, 177}, DARK = {30, 28, 42}, LIGHT = {228, 222, 234}, SNOW = {249, 249, 249}, LILAC = {190, 176, 198}, AMBER = {255, 205, 120};
inline void blendPixel(uint8_t* p, const uint8_t* c, int a) {
    const int back = p[3] * (255 - a) / 255, t = a + back;
    if (!t) return;
    for (int k = 0; k < 3; ++k) p[k] = uint8_t((c[k] * a + p[k] * back) / t);
    p[3] = uint8_t(t);
}
struct Sheet {  // one transparent image
    int w, h; std::vector<uint8_t> px;
    Sheet(int width, int height) : w(width), h(height) {}
    void clear() { px.assign(size_t(w) * h * 4, 0); }
    void dot(int x, int y, Color& c, int a) { if (a > 0 && x >= 0 && y >= 0 && x < w && y < h) blendPixel(&px[(size_t(y) * w + x) * 4], c, std::min(a, 255)); }
    template <class F> void shape(float x0, float y0, float x1, float y1, Color& c, int a, F inside) {
        for (int y = int(std::floor(y0)); y < std::ceil(y1); ++y) for (int x = int(std::floor(x0)); x < std::ceil(x1); ++x) {
            int n = 0; for (int k = 0; k < 16; ++k) n += inside(x + (k % 4 + .5f) / 4, y + (k / 4 + .5f) / 4);
            if (n) dot(x, y, c, a * n / 16);
        }
    }
    void box(float x0, float y0, float x1, float y1, float r, Color& c, int a = 255) {
        shape(x0, y0, x1, y1, c, a, [=](float x, float y) { const float dx = std::max({x0 + r - x, x - x1 + r, 0.f}), dy = std::max({y0 + r - y, y - y1 + r, 0.f}); return x >= x0 && x <= x1 && y >= y0 && y <= y1 && dx * dx + dy * dy <= r * r; });
    }
    void framed(float x0, float y0, float x1, float y1, float r, Color& in, Color& out) { box(x0, y0, x1, y1, r, out); box(x0 + 2, y0 + 2, x1 - 2, y1 - 2, std::max(0.f, r - 2), in); }
    void arrow(float tip, float y, float len, float half, Color& c) {
        const float t = tip - len; shape(std::min(tip, t), y - half, std::max(tip, t), y + half, c, 255, [=](float px_, float py) { const float k = (px_ - t) / len; return k >= 0 && k <= 1 && std::fabs(py - y) <= half * (1 - k); });
    }
    // align: 0 = starts at x, 1 = centred on x, 2 = ends at x. y is the middle of a line, or the top when it wraps. Returns the height.
    int text(Style s, const std::wstring& t, float x, int y, int align, Color& c, int limit = 1200, bool wrap = false) {
        const SIZE m = g_pen.measure(s, t, wrap ? limit : 0);
        const int tw = std::min<int>(wrap ? limit : m.cx + 2, std::min(limit, Pen::W)), th = std::min<int>(m.cy, Pen::H);
        g_pen.draw(s, t, wrap ? g_pen.wrapping() : DT_SINGLELINE | DT_END_ELLIPSIS, tw);
        const int left = int(std::lround(x - (align == 1 ? tw / 2.f : align == 2 ? tw : 0)));
        const int top = wrap ? y : y - th / 2;
        for (int j = 0; j < th; ++j) for (int i = 0; i < tw; ++i)
            if (const int a = g_pen.px[j * Pen::W + i] >> 8 & 255; a && left + i >= 0 && left + i < w && top + j >= 0 && top + j < h) blendPixel(&px[(size_t(top + j) * w + left + i) * 4], c, a);
        return th;
    }
    int width(Style s, const std::wstring& t) { return g_pen.measure(s, t).cx; }
};
constexpr int LEFT_X = 36, LEFT_Y = 40, RIGHT_X = 1000, RIGHT_Y = 236, FOOT_X = 960, FOOT_Y = 1350;  // RIGHT_X and FOOT_X: from the right edge
constexpr float NARROWEST = 2300;                                                                       // both columns fit from this width on
constexpr int LIST_Y = 194, LIST_H = 780, ROW_H = 91, HEAD_H = 84, GAP = 36;                            // the list inside the left sheet
inline Sheet g_left(1264, 1020), g_right(960, 640), g_foot(920, 64), g_list(1264, LIST_H);
inline float g_scroll = 0;

inline void drawRow(Sheet& t, const Row& it, int y, bool on) {
    const int v = it.value, m = y + 45; const float f = float(m); Color& c = on ? DARK : LIGHT;
    if (on) for (int x = 8; x < 1256; ++x) { const float k = std::clamp(((x - 8) / 1248.f - .5f) / .45f, 0.f, 1.f); for (int j = 0; j < 90; ++j) t.dot(x, y + j, SNOW, int(255 - 150 * k)); }
    else for (int x = 8; x < 1204; ++x) for (int j = 89; j < 91; ++j) t.dot(x, y + j, WHITE, int(60 * (1 - (x - 8) / 1200.f)));
    float end = 830;
    if (it.kind == HM_TOGGLE) {
        t.text(BODY, it.shown, 1092, m, 2, c);
        t.framed(1130, f - 20, 1212, f + 20, 20, v ? PINK : LILAC, DARK);
        const float q = v ? 1191.f : 1151.f; t.framed(q - 14, f - 14, q + 14, f + 14, 14, WHITE, DARK); end = 960;
    } else if (it.kind == HM_SLIDER) {
        const float q = 858 + 241 * std::clamp(float(v - it.lo) / std::max(1, it.hi - it.lo), 0.f, 1.f);
        t.framed(858, f - 8, 1099, f + 8, 0, LILAC, DARK);
        if (q > 861) t.framed(858, f - 8, q, f + 8, 0, PINK, DARK);
        t.framed(q - 4, f - 13, q + 4, f + 13, 0, PINK, DARK);
        t.text(BODY, it.shown, 1168, m, 1, c);
    } else {
        const int w = std::min(t.width(BODY, it.shown), 520);
        t.text(BODY, it.shown, 1180, m, 2, c, 522); t.arrow(1212, f, 12, 10, c); t.arrow(1180.f - w - 32, f, -12, 10, c);
        end = 1180.f - w - 60;
    }
    t.text(BODY, it.name, 30, m, 0, c, int(end) - 30);
}
inline void drawTabs(const View& v) {  // slanted, like the ones of the game; the one on screen is white
    enum { Y = 100, H = 52 }; const int n = int(v.tabs.size()); std::vector<int> w; for (const auto& t : v.tabs) w.push_back(std::min(g_left.width(FOOT, t.title), 700) + 52);
    const bool several = n > 1; const float room = several ? 1080.f : 1240.f;
    int first = 0, last = n; const auto total = [&] { float s = 0; for (int i = first; i < last; ++i) s += w[i] + 6.f; return s; };
    while (last - first > 1 && total() > room) { if (last - 1 > v.tab) --last; else ++first; }
    const auto button = [](float x, const wchar_t* t) { g_left.box(x, Y + 9.f, x + 64, Y + H - 9.f, 10, WHITE); g_left.text(BUTTON, t, x + 32, Y + H / 2, 1, DARK); };
    float x = 8; if (several) { button(x, L"LB"); x += 84; }
    for (int i = first; i < last; ++i) {
        const float a = x, b = x + w[i]; const bool on = i == v.tab;
        g_left.shape(a, float(Y), b + 10, float(Y + H), WHITE, on ? 250 : 46, [=](float px_, float py) { const float k = 10 * (float(Y + H) - py) / float(H); return px_ >= a + k && px_ <= b + k - 5; });
        g_left.text(FOOT, v.tabs[i].title, (a + b) / 2 + 2, Y + H / 2, 1, on ? DARK : WHITE, w[i] - 40); x = b + 6;
    }
    if (several) button(x + 16, L"RB");
}
inline void drawSheets(const View& v) {
    g_pen.language = v.language;
    g_left.clear(); g_right.clear(); g_foot.clear(); g_list.clear();
    g_left.text(TITLE, L"MODS", 8, 44, 0, WHITE);
    // With one mod and no headings its name is the heading; otherwise the names are tabs.
    const bool headings = std::any_of(v.rows.begin(), v.rows.end(), [](const Row& r) { return !r.group.empty(); }), tabs = v.tabs.size() > 1 || headings;
    if (tabs) drawTabs(v);
    struct Place { int y; const std::wstring* head; }; std::vector<Place> at; int y = 0;
    for (size_t i = 0; i < v.rows.size(); ++i) {
        const std::wstring* h = !v.rows[i].group.empty() ? &v.rows[i].group : !i && !tabs ? &v.tabs[0].title : nullptr;
        if (i && h) y += GAP;
        if (h) y += HEAD_H;
        at.push_back({y, h}); y += ROW_H;
    }
    const int more = std::max(0, y + 4 - LIST_H);
    if (more) {  // the chosen row, its heading and a bit of the next one stay in sight
        const auto& p = at[v.row]; const float top = float(p.y - (p.head ? HEAD_H : 0) - (v.row ? 60 : 0)), bottom = float(p.y + ROW_H + 60 - LIST_H);
        g_scroll = std::clamp(std::clamp(g_scroll, std::min(bottom, top), top), 0.f, float(more));
    } else g_scroll = 0;
    const int s = int(g_scroll);
    for (size_t i = 0; i < v.rows.size(); ++i) {
        const int py = at[i].y - s; if (py > LIST_H || py + ROW_H < 0) continue;
        if (at[i].head) g_list.text(GROUP, *at[i].head, 8, py - HEAD_H / 2, 0, WHITE, 1240);
        drawRow(g_list, v.rows[i], py, int(i) == v.row);
    }
    for (int j = 0; j < LIST_H; ++j) {  // fades out where there is more
        const float k = std::clamp(std::min(s > 0 ? (j + 1) / 50.f : 1.f, s < more ? (LIST_H - j) / 50.f : 1.f), 0.f, 1.f);
        const uint8_t* from = &g_list.px[size_t(j) * g_list.w * 4]; uint8_t* to = &g_left.px[size_t(j + LIST_Y) * g_left.w * 4];
        for (int i = 0; i < g_list.w; ++i, from += 4, to += 4) if (from[3]) { to[0] = from[0]; to[1] = from[1]; to[2] = from[2]; to[3] = uint8_t(from[3] * k); }
    }
    if (more) g_left.text(FOOT, std::to_wstring(v.row + 1) + L" / " + std::to_wstring(v.rows.size()), 10, LIST_Y + LIST_H + 26, 0, LIGHT);
    const Row& it = v.rows[v.row]; const auto& c = kCommon[v.language];
    g_right.text(GROUP, it.name, 14, 40, 0, WHITE, 930);
    for (int x = 12; x < 940; ++x) for (int j = 78; j < 81; ++j) g_right.dot(x, j, PINK, int(255 * (1 - (x - 12) / 930.f)));
    int ry = 112;
    ry += g_right.text(BODY, it.help, 14, ry, 0, LIGHT, 740, true) + 26;
    ry += g_right.text(BODY, c[DEFAULT] + it.shownDefault, 14, ry, 0, LILAC, 740, true) + 26;
    if (it.busy) g_right.text(BODY, c[BUSY], 14, ry, 0, AMBER, 740, true);
    float x = 906;
    for (const auto& b : {std::pair<const wchar_t*, const wchar_t*>{c[BACK], L"B"}, {c[RESTORE], L"X"}}) {
        g_foot.box(x - 38, 13, x, 51, 19, WHITE); g_foot.text(BUTTON, b.second, x - 19, 32, 1, DARK);
        g_foot.text(FOOT, b.first, x - 50, 32, 2, WHITE); x -= 86 + g_foot.width(FOOT, b.first);
    }
}
inline void drawBackground(std::vector<uint8_t>& p, int w, int h) {  // a dusk sky, made here: no picture from the game
    p.resize(size_t(w) * h * 4);
    static const float stops[4][4] = {{0, 26, 20, 48}, {.45f, 74, 38, 92}, {.8f, 150, 62, 104}, {1, 92, 40, 84}};
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const float u = float(x) / w, v = float(y) / h, k = std::clamp(v * .8f + u * .2f, 0.f, 1.f);
        int s = 0; while (s < 2 && k > stops[s + 1][0]) ++s;
        const float q = (k - stops[s][0]) / (stops[s + 1][0] - stops[s][0]);
        const float glow = std::max(0.f, 1 - std::hypot((u - .82f) * 1.6f, v - .78f) / .55f), shade = 1 - .35f * std::max(0.f, 1 - u * 1.6f);
        const float add[3] = {70, 40, 24}; const int noise = int((uint32_t(x * 7349 + y * 9151) * 2654435761u) >> 30) - 1;  // hides the steps of the gradient
        for (int c = 0; c < 3; ++c) p[(size_t(y) * w + x) * 4 + c] = uint8_t(std::clamp((stops[s][c + 1] + (stops[s + 1][c + 1] - stops[s][c + 1]) * q + add[c] * glow * glow) * shade + noise, 0.f, 255.f));
        p[(size_t(y) * w + x) * 4 + 3] = 255;
    }
}

// ---- images on the graphics card: made when the page opens, given back when it closes ----
enum { LEFT_A, LEFT_B, RIGHT, FOOTER, BACKGROUND, IMAGES };
inline uint32_t g_image[IMAGES] = {};
inline bool g_noBackground = false, g_drawn = false;
inline int g_failures = 0;
inline bool send(const vise_draw_api_v1* d, int n, const uint8_t* px, int w, int h, int stride) {
    if (!g_image[n] && !(g_image[n] = d->create_canvas(d->ctx, w, h))) return false;
    return d->update_canvas(d->ctx, g_image[n], px, (size_t(h - 1) * stride + w) * 4, stride * 4) > 0;
}
inline void giveBack(const vise_draw_api_v1* d) {
    for (auto& i : g_image) { if (i && d->destroy_canvas) d->destroy_canvas(d->ctx, i); i = 0; }
    g_noBackground = g_drawn = false; g_pen.close();
}
inline bool paint(const vise_draw_api_v1* d, bool fresh) {
    const float vw = d->viewport_width, vh = d->viewport_height, e = std::min(vh / 1440, vw / NARROWEST);
    if (!g_pen.open()) return false;
    if (fresh || !g_drawn) {
        g_drawn = false; drawSheets(g_view);
        const int half = g_left.w / 2;
        if (!send(d, LEFT_A, g_left.px.data(), half, g_left.h, g_left.w) || !send(d, LEFT_B, g_left.px.data() + half * 4, half, g_left.h, g_left.w) ||
            !send(d, RIGHT, g_right.px.data(), g_right.w, g_right.h, g_right.w) || !send(d, FOOTER, g_foot.px.data(), g_foot.w, g_foot.h, g_foot.w)) return false;
        g_drawn = true;
    }
    if (!g_image[BACKGROUND] && !g_noBackground) { std::vector<uint8_t> p; drawBackground(p, 512, 288); g_noBackground = !send(d, BACKGROUND, p.data(), 512, 288, 512); }
    const auto put = [&](int n, float x, float y, float w, float h) { return g_image[n] && d->draw_canvas(d->ctx, g_image[n], std::round(x), std::round(y), w, h, 1, 1, 1, 1) > 0; };
    if (!put(BACKGROUND, 0, 0, vw, vh) && d->draw_rect) d->draw_rect(d->ctx, 0, 0, vw, vh, .26f, .14f, .32f, 1, 0);
    const float half = g_left.w / 2 * e, lx = std::round(LEFT_X * e);
    bool ok = put(LEFT_A, lx, LEFT_Y * e, half, g_left.h * e) & put(LEFT_B, lx + half, LEFT_Y * e, half, g_left.h * e);
    ok &= put(RIGHT, vw - RIGHT_X * e, RIGHT_Y * e, g_right.w * e, g_right.h * e);
    ok &= put(FOOTER, vw - FOOT_X * e, vh - (1440 - FOOT_Y) * e, g_foot.w * e, g_foot.h * e);
    return ok;
}

// ---- controller and keyboard ----
struct Pad { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };  // XINPUT_STATE
inline DWORD(WINAPI* g_raw)(DWORD, Pad*) = nullptr;       // VISE's xinput: the pad as it is
inline void(WINAPI* g_mask)(WORD) = nullptr;              // and what the game sees of it
inline void (*g_blockKeys)(uint32_t) = nullptr;           // ViceHook, when present
inline bool g_holding = false;
inline void findInput() {
    wchar_t p[MAX_PATH]{}; const DWORD n = GetModuleFileNameW(nullptr, p, MAX_PATH);
    wchar_t* const s = n && n < MAX_PATH - 20 ? wcsrchr(p, L'\\') : nullptr;
    if (s) { wcscpy_s(s + 1, 16, L"xinput1_4.dll");
        if (const HMODULE m = GetModuleHandleW(p)) { g_raw = reinterpret_cast<decltype(g_raw)>(GetProcAddress(m, "vise_xinput_get_raw_state")); g_mask = reinterpret_cast<decltype(g_mask)>(GetProcAddress(m, "vise_xinput_set_compat_suppress_mask")); } }
    if (const HMODULE v = GetModuleHandleW(L"ViceHook.dll")) g_blockKeys = reinterpret_cast<decltype(g_blockKeys)>(GetProcAddress(v, "blockGameInput"));
    if (!g_raw || !g_mask) { g_raw = nullptr; g_mask = nullptr; say("page: VISE's controller functions were not found; the page answers to the keyboard only"); }
}
inline void hold() { g_holding = true; if (g_mask) g_mask(0xFFFF); if (g_blockKeys) g_blockKeys(1); }
inline void letGo() { if (!g_holding) return; g_holding = false; if (g_mask) g_mask(0); }
enum : uint32_t { UP = 1, DOWN = 2, LEFT = 4, RIGHTWARD = 8, KEY_LB = 0x100, KEY_RB = 0x200, KEY_A = 0x1000, KEY_B = 0x2000, KEY_X = 0x4000, NOTHING = 0xFFFFFFFF };
inline Pad pad() { Pad c{}; for (DWORD i = 0; g_raw && i < 4; ++i) { if (g_raw(i, &c) == 0) return c; c = {}; } return c; }
inline uint32_t pressed() {
    DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    int32_t menu = 0;
    if (pid != GetCurrentProcessId() || (g_me.host->is_menu_open(g_me.host->ctx, &menu) == VISE_OK && menu)) return NOTHING;
    const Pad c = pad(); uint32_t b = c.buttons & 0xF30F;
    if (c.ly > 16000) b |= UP; if (c.ly < -16000) b |= DOWN; if (c.lx < -16000) b |= LEFT; if (c.lx > 16000) b |= RIGHTWARD;
    const struct { int key; uint32_t b; } keys[] = {{VK_UP, UP}, {VK_DOWN, DOWN}, {VK_LEFT, LEFT}, {VK_RIGHT, RIGHTWARD}, {VK_RETURN, KEY_A}, {VK_ESCAPE, KEY_B}, {VK_BACK, KEY_B}, {'X', KEY_X}, {'Q', KEY_LB}, {'E', KEY_RB}};
    for (const auto& k : keys) if (GetAsyncKeyState(k.key) & 0x8000) b |= k.b;
    return b;
}

// ---- open and close ----
inline vise_handle_t g_entry{}, g_hud{};
inline bool g_hasEntry = false, g_hasHud = false, g_canHost = false;
inline std::atomic<bool> g_open{false};
inline std::atomic<ULONGLONG> g_closing{0}, g_seen{0};
inline std::atomic<int> g_clock{-1};
inline uint32_t g_keys = 0, g_moving = 0; inline ULONGLONG g_repeat = 0;
inline void close() {
    if (!g_open.exchange(false)) return;
    g_closing = GetTickCount64();
    const auto* h = g_me.host;
    if (h->return_to_pause_entry(h->ctx, g_entry) != VISE_OK) h->set_pause_page_active(h->ctx, g_entry, 0);
}
inline int32_t VISE_CALL onSelect(void*, vise_handle_t entry) {
    if (g_open) return 1;
    const auto s = g_me.host->set_pause_page_active(g_me.host->ctx, entry, 1);
    if (s != VISE_OK) { say("page: VISE did not open it (%d)", int(s)); return 1; }
    g_seen = GetTickCount64(); g_clock = -1; g_closing = 0; g_keys = NOTHING; g_moving = 0; g_failures = 0; g_drawn = false;
    g_open = true;
    return 1;
}
inline int32_t VISE_CALL onCommand(void*, vise_handle_t, const vise_pause_command_v1*) { return g_open || g_closing; }  // while open, nothing reaches the game's menu
inline void step(const Row& r, int d) { change(r, r.kind == HM_SLIDER ? std::clamp(r.value + d * r.step, r.lo, r.hi) : r.value + d > r.hi ? r.lo : r.value + d < r.lo ? r.hi : r.value + d); }
inline void input() {
    const uint32_t b = pressed(), fresh = b & ~g_keys; const ULONGLONG t = GetTickCount64();
    g_keys = b;
    if (b == NOTHING) { g_moving = 0; return; }
    uint32_t go = fresh & UP ? UP : fresh & DOWN ? DOWN : fresh & LEFT ? LEFT : fresh & RIGHTWARD ? RIGHTWARD : 0;
    if (go) { g_moving = go; g_repeat = t + 400; }
    else if (g_moving && b & g_moving) { if (t >= g_repeat) { go = g_moving; g_repeat = t + 90; } }
    else g_moving = 0;
    if (fresh & KEY_B) return close();
    const int n = int(g_view.tabs.size()), rows = int(g_view.rows.size());
    if (n > 1 && fresh & (KEY_LB | KEY_RB)) { g_tabId = g_view.tabs[(g_view.tab + (fresh & KEY_RB ? 1 : n - 1)) % n].id; g_row = 0; g_scroll = 0; return; }
    const Row it = g_view.rows[g_view.row];
    if (go & (UP | DOWN)) g_row = (g_view.row + (go == DOWN ? 1 : rows - 1)) % rows;
    else if (go) { if (it.kind == HM_SLIDER || fresh & go) step(it, go == RIGHTWARD ? 1 : -1); }
    else if (fresh & KEY_X) change(it, it.def);
    else if (fresh & KEY_A && it.kind != HM_SLIDER) step(it, 1);
}
inline void frame(const vise_draw_api_v1* d) {
    g_seen = GetTickCount64();
    hold();
    if (g_view.rows.empty() || g_view.tabs.empty() || !g_drawn) g_view = look();
    if (g_view.rows.empty()) return close();
    input();
    if (!g_open) return;
    View now = look();
    if (now.rows.empty()) return close();
    const bool fresh = !(now == g_view); g_view = std::move(now); g_tabId = g_view.tabs[g_view.tab].id;
    if (paint(d, fresh)) g_failures = 0;
    else if (++g_failures > 60) { say("page: it cannot be drawn; closed"); close(); }  // never keep the controller without a page on screen
}
inline bool frameSafely(const vise_draw_api_v1* d) { __try { frame(d); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
inline void VISE_CALL onDraw(void*, const vise_draw_api_v1* d) {
    if (g_open) {
        if (d->size < offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*) || !d->create_canvas || !d->update_canvas || !d->draw_canvas) { say("page: this VISE cannot draw it"); close(); }
        else if (!frameSafely(d)) { say("page: error while drawing; closed"); close(); }
        if (g_open) return;
    }
    if (g_closing) {  // the B that closed the page must not reach the game
        if (!(pad().buttons) || GetTickCount64() - g_closing > 1500) { g_closing = 0; letGo(); }
        else hold();
    } else if (g_holding) letGo();
    if (g_image[0] || g_image[BACKGROUND]) giveBack(d);
}

// ---- the entry in the Start menu ----
inline std::wstring entryName() {
    if (!g_me.label.empty()) return g_me.label;
    int n = 0; bool nrb = false; std::wstring title = L"MODS"; wchar_t a[900];
    { const Shared lock(g_reg);
      for (uint32_t i = 0; i < g_reg->slots; ++i) { const auto& s = slotAt(i); if (s.used) { ++n; nrb |= !strcmp(s.id, "no-rubberbanding"); } } }
    // Someone else already has an entry called MODS: another menu, or NO RUBBERBANDING up to 1.0.2, which does not know this file.
    if (!GetModuleHandleW(L"mods.asi") && (nrb || !GetModuleHandleW(L"NoRubberbanding.asi"))) return L"MODS";
    if (n > 1) return L"HOTLINE MODS";
    if (callTitle(*g_me.section, kCodes[language()], a) && a[0]) title = a;
    return title;
}
inline bool addEntry() {
    static bool looked = false; if (!looked) { looked = true; findInput(); }
    char label[256]{}; WideCharToMultiByte(CP_UTF8, 0, entryName().c_str(), -1, label, 255, nullptr, nullptr);
    vise_pause_entry_desc_v1 p{}; p.size = sizeof p; p.flags = VISE_PAUSE_ENTRY_FLAG_TOP_LEVEL; p.label = {label, strlen(label)}; p.on_select = onSelect; p.on_command = onCommand;
    const auto* h = g_me.host;
    auto s = h->register_pause_entry(h->ctx, &p, &g_entry);
    if (s != VISE_OK) { p.flags = 0; s = h->register_pause_entry(h->ctx, &p, &g_entry); say(s == VISE_OK ? "page: listed under VISE Plugins" : "page: VISE refused the entry (%d)", int(s)); }
    else say("page: \"%s\" is in the Start menu", label);
    return g_hasEntry = s == VISE_OK;
}
inline bool native(uint64_t hash, uint32_t& v) {
    vise_native_ctx_v1 c{}; c.size = sizeof c;
    if (!g_me.host->invoke_native || g_me.host->invoke_native(g_me.host->ctx, hash, &c) != VISE_OK) return false;
    v = uint32_t(c.returns[0]); return true;
}

// ================================================================================================================================
// What a plugin calls
// ================================================================================================================================
inline void start(const Options& o) {  // from vise_plugin_init
    g_me = o; g_print = o.log;
    const auto* h = o.host;
    const bool can = h->abi_minor >= 10 && h->size >= offsetof(vise_host_api_v1, return_to_pause_entry) + sizeof(void*) && h->register_pause_entry && h->unregister_pause_entry && h->set_pause_page_active && h->return_to_pause_entry && h->register_hud && h->unregister_hud;
    if (!can) say("page: this VISE has no pause pages; use the settings file");
    else if (!o.row) say("page: no entry of its own in the Start menu");
    g_canHost = can && o.row;
    if (g_canHost) g_canHost = g_hasHud = h->register_hud(h->ctx, onDraw, nullptr, &g_hud) == VISE_OK;
    findRegistry();
    if (g_reg) join(g_canHost);
}
inline void tick(double dt) {  // from the script tick, once natives work
    static double wait = 0, look_ = 0, lang = 0; static int tries = 0;
    if (!g_token) return;
    if ((lang -= dt) <= 0) { lang = 5; uint32_t l = 0; if (native(0x397CA033246E825A, l)) follow(l); }
    if (g_canHost && !g_hasEntry && (look_ -= dt) <= 0) {
        look_ = .5;
        if (elected() && (wait -= .5) <= 0) {  // VISE refuses entries before the first frames
            wait = 5; ++tries;
            const bool ready = g_me.host->query_capability && [] { int32_t has = 0; return g_me.host->query_capability(g_me.host->ctx, vise_str_view_t{"pause_menu", 10}, &has) == VISE_OK && has; }();
            if (!(ready && addEntry()) && tries >= 10) { say("page: VISE did not find the pause menu; use the settings file"); g_canHost = false; giveUp(); }
        }
    }
    if (!g_open) return;
    // The game clock stands still in the pause menu. If it runs, the game left the menu under us.
    uint32_t t = 0; if (!native(0x582C0998B0981713, t)) return;
    const int now = int(t);
    if (g_clock < 0) g_clock = now;
    else if (now - g_clock > 1500 || GetTickCount64() - g_seen > 1500) { say("page: the game left the pause menu; closed"); close(); }
}
inline void stop() {  // from vise_plugin_shutdown, or after an error: another mod takes the entry over
    const auto* h = g_me.host; if (!h) return;
    if (g_open) close();
    g_closing = 0; letGo();
    if (g_hasEntry) h->unregister_pause_entry(h->ctx, g_entry);
    if (g_hasHud) h->unregister_hud(h->ctx, g_hud);
    g_hasEntry = g_hasHud = g_canHost = false; leave(); g_pen.close();
    if (g_map) { CloseHandle(g_map); g_map = nullptr; }
}
}  // namespace shared_menu
