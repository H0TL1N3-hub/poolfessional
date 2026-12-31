// One MODS page in the Start menu for every mod that includes this file, which a key (Page Down) also opens. The mods find each other when the game starts;
// one of them puts the entry in the Start menu and draws the page, the others only hand over their settings. Needs vise.h, user32.lib and gdi32.lib, and
// shared_menu.rc in the resources of the plugin, for its fonts. Include it in one .cpp of each plugin. How to use it: docs/shared-menu.md. MIT licence, see LICENSE.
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
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "vise.h"

// ================================================================================================================================
// What crosses from one mod to another. FROZEN: fields may only be added at the end, and "size" tells which ones are there.
// ================================================================================================================================
extern "C" {
enum { HM_TOGGLE = 0, HM_SLIDER = 1, HM_LIST = 2 };  // hm_item_v1::kind. A toggle goes from 0 to 1; a list goes round from hi to lo
enum { HM_BY_KEY = 0x100 };                          // hm_slot_v1::key: this mod can open the page by key, its own or the one of any other mod
enum { HM_BUSY = 1, HM_LOCKED = 2 };                 // hm_section_v1::state: another mod controls this, changes have no effect; cannot be changed for now, "help" says why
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
    uint32_t can_host, key;                          // key: HM_BY_KEY + the virtual key that opens the page. Was padding up to renderer 2, always 0
    char id[32];
};
struct hm_registry_v1 {                              // one per process, in memory that belongs to no mod; never freed
    uint32_t size, slot_size, slots, open;           // open: the token of the mod with the page on screen, 0 = nobody. Was padding up to renderer 2
    SRWLOCK lock;                                    // shared while calling into a section, exclusive to change anything here
    uint64_t next_token, host;                       // host: the token of the mod that has the entry, 0 = nobody
    hm_slot_v1 slot[16];
};
}  // extern "C"
#ifndef SHARED_MENU_RENDERER
#define SHARED_MENU_RENDERER 3                       // raise it when the page gets better: the newest one is the one that draws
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
    std::wstring key = L"PageDown";            // opens and closes the page, with or without the entry; "0" = none. Names: kKeyNames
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
inline void join(bool canHost, uint32_t key) {
    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(g_me.section), &self)) return;
    const Alone lock(g_reg);
    sweep();
    hm_slot_v1* free = nullptr;
    for (uint32_t i = 0; i < g_reg->slots; ++i) { auto& s = slotAt(i); if (!s.used) { if (!free) free = &s; } else if (!strncmp(s.id, g_me.section->id, 31)) { say("menu: %s is already loaded from another file; this copy stays out of the menu", s.id); return; } }
    if (!free) { say("menu: no room left"); return; }
    *free = {}; free->renderer = SHARED_MENU_RENDERER; free->module = self; free->section = g_me.section; free->can_host = canHost; free->key = key;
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
inline bool draws(bool& oldHost) {  // is this mod the one that answers to the keys? The host is, unless it is too old to know them
    const Shared lock(g_reg); const hm_slot_v1 *best = nullptr, *me = mine(); oldHost = false;
    for (uint32_t i = 0; i < g_reg->slots; ++i) {
        const auto& s = slotAt(i); if (!s.used || !alive(s)) continue;
        if (g_reg->open == uint32_t(s.token) && &s != me) return false;  // a page is on screen already
        if (s.token == g_reg->host) { if (s.key) return &s == me; oldHost = true; }
        else if (s.key && (!best || s.renderer > best->renderer || (s.renderer == best->renderer && strcmp(s.id, best->id) < 0))) best = &s;
    }
    return best && best == me;
}
inline void leave() {  // waits for a call in progress; after this nobody calls into this mod
    if (!g_reg || !g_token) return;
    const Alone lock(g_reg);
    if (auto* s = mine()) { if (g_reg->host == g_token) g_reg->host = 0; if (g_reg->open == uint32_t(g_token)) g_reg->open = 0; *s = {}; }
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
    int item, kind, lo, hi, step, def, value; bool busy, locked; std::wstring name, help, group, shown, shownDefault;
    bool operator==(const Row& o) const { return item == o.item && kind == o.kind && lo == o.lo && hi == o.hi && def == o.def && value == o.value && busy == o.busy && locked == o.locked && name == o.name && help == o.help && group == o.group && shown == o.shown && shownDefault == o.shownDefault; }
};
struct Tab { uint64_t token; std::string id; std::wstring title; bool operator==(const Tab& o) const { return token == o.token && title == o.title; } };
struct View {
    std::vector<Tab> tabs; std::vector<Row> rows; int tab = 0, row = 0, language = 0; bool keys = false;
    bool operator==(const View& o) const { return keys == o.keys && tab == o.tab && row == o.row && language == o.language && tabs == o.tabs && rows == o.rows; }
};
inline View g_view;
inline std::string g_tabId;        // the tab on screen, by mod: tabs may come and go
inline int g_row = 0;
inline bool g_byKeyboard = false;  // the last button came from the keyboard: the page shows its keys
template <class F> void withSection(uint64_t token, F f) {
    const Shared lock(g_reg);
    for (uint32_t i = 0; i < g_reg->slots; ++i) {
        const auto& s = slotAt(i); if (!s.used || s.token != token) continue;
        const Pin pin(s.module, s.section); hm_section_v1 c;
        if (pin.good && readSection(s.section, c)) f(c);
        return;
    }
}
inline std::wstring unit(const std::wstring& name) {  // "Length (cm)" is measured in " cm", and "Width (%)" in "%"
    const size_t a = name.find_last_of(L"(（"), n = name.size();
    return a == name.npos || (name.back() != L')' && name.back() != L'）') || n - a > 5 ? L"" : (name[a + 1] == L'%' ? L"" : L" ") + name.substr(a + 1, n - a - 2);
}
inline View look() {  // asks every mod what it has now
    View v; v.language = language(); v.keys = g_byKeyboard; const char* const l = kCodes[v.language]; wchar_t a[900], b[900], c[900];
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
            Row r{i, int(o.kind), o.kind == HM_TOGGLE ? 0 : o.lo, o.kind == HM_TOGGLE ? 1 : o.hi, std::max(1, int(o.step)), o.def, val, (state & HM_BUSY) != 0, (state & HM_LOCKED) != 0, a, b, c};
            const auto show = [&](int x) { return r.kind == HM_TOGGLE ? std::wstring(kCommon[v.language][x ? YES : NO]) : callText(s, i, x, l, a) ? std::wstring(a) : std::to_wstring(x); };
            r.shown = show(val); r.shownDefault = show(r.def) + (r.kind == HM_SLIDER ? unit(r.name) : L""); v.rows.push_back(std::move(r));
        }
    });
    if (v.rows.empty()) return v;
    v.row = std::clamp(g_row, 0, int(v.rows.size()) - 1);
    return v;
}
inline void change(const Row& r, int v) {
    if (v == r.value || r.locked) return;
    withSection(g_view.tabs[g_view.tab].token, [&](const hm_section_v1& s) { callSet(s, r.item, v); });
}

// ---- text, through GDI: the two fonts in shared_menu.rc, and the ones of Windows for the letters they do not have ----
enum Style { TITLE, TAB, GROUP, SHOULDER, BUTTON, FOOT, BODY, STYLES };
enum Face { OURS, WINDOWS, JAPANESE, KOREAN, SIMPLIFIED, TRADITIONAL, FACES };  // the same character is drawn differently in each Asian language
inline bool wide(wchar_t c) { return c >= 0x2E80 || (c >= 0x1100 && c < 0x1200); }
inline std::wstring capitals(std::wstring t) {
    for (size_t i; (i = t.find(L'\xDF')) != t.npos;) t.replace(i, 1, L"SS");
    CharUpperBuffW(t.data(), DWORD(t.size())); return t;
}
struct Word { int w = 0, h = 0, up = 0; float width = 0; std::vector<uint8_t> px; };  // one line of text as a coverage mask, "up" rows above its middle
struct Pen {
    static constexpr int Q = 4, W = 5120, H = 384, BASE = 288, PAD = 3;  // drawn four times larger and brought down: smooth, and spaced as designed
    HDC dc = nullptr; HBITMAP bmp = nullptr; HGDIOBJ old = nullptr; uint32_t* px = nullptr; HFONT fonts[STYLES][FACES] = {}; HANDLE ours[2] = {}; int language = 0;
    std::map<std::pair<int, std::wstring>, Word> words;  // while the page is open, each text is drawn once
    static int size(Style s, Face f) {
        static const int points[STYLES] = {54, 34, 46, 22, 26, 38, 35}, title[FACES] = {100, 99, 92, 90, 88, 88}, body[FACES] = {100, 100, 98, 95, 94, 94};
        return points[s] * (s == BODY ? body : title)[f] * Q / 100;
    }
    bool open() {
        if (dc) return px != nullptr;
        dc = CreateCompatibleDC(nullptr);
        if (!dc) return false;
        BITMAPINFO b{}; b.bmiHeader = {sizeof b.bmiHeader, W, -H, 1, 32, BI_RGB};
        void* p = nullptr; bmp = CreateDIBSection(dc, &b, DIB_RGB_COLORS, &p, nullptr, 0);
        if (!bmp) return false;
        px = static_cast<uint32_t*>(p); old = SelectObject(dc, bmp);
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255)); SetTextAlign(dc, TA_LEFT | TA_BASELINE);
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&g_me), &self);
        for (int i = 0; i < 2; ++i) if (const HRSRC r = FindResourceW(self, i ? L"SHARED_MENU_TEXT" : L"SHARED_MENU_TITLE", MAKEINTRESOURCEW(10))) { DWORD n = 0; ours[i] = AddFontMemResourceEx(LockResource(LoadResource(self, r)), SizeofResource(self, r), nullptr, &n); }
        return true;
    }
    void close() {
        if (!dc) return;
        if (old) SelectObject(dc, old);
        SelectObject(dc, GetStockObject(SYSTEM_FONT));
        for (auto& s : fonts) for (auto& f : s) { if (f) DeleteObject(f); f = nullptr; }
        for (auto& o : ours) { if (o) RemoveFontMemResourceEx(o); o = nullptr; }
        if (bmp) DeleteObject(bmp);
        DeleteDC(dc); dc = nullptr; bmp = nullptr; old = nullptr; px = nullptr; words.clear();
    }
    void select(Style s, Face f) {
        static const wchar_t* const title[FACES] = {L"HM Menu Title", L"Bahnschrift Condensed", L"Yu Gothic UI", L"Malgun Gothic", L"Microsoft YaHei UI", L"Microsoft JhengHei UI"};
        static const wchar_t* const body[FACES] = {L"HM Menu Text", L"Segoe UI", L"Yu Gothic UI", L"Malgun Gothic", L"Microsoft YaHei UI", L"Microsoft JhengHei UI"};
        HFONT& h = fonts[s][f];
        if (!h) h = CreateFontW(-size(s, f), 0, 0, 0, s != BODY && f != OURS ? 700 : 400, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, (s == BODY ? body : title)[f]);
        SelectObject(dc, h);
    }
    Face face(Style s, const std::wstring& t) {  // one font for the whole text
        if (ours[s == BODY]) {
            std::vector<WORD> g(t.size() + 1); select(s, OURS);
            GetGlyphIndicesW(dc, t.c_str(), int(t.size()), g.data(), GGI_MARK_NONEXISTING_GLYPHS);
            if (std::find(g.begin(), g.end(), WORD(0xFFFF)) == g.end()) return OURS;
        }
        if (std::none_of(t.begin(), t.end(), wide)) return WINDOWS;
        return language == JA ? JAPANESE : language == KO ? KOREAN : language == ZH_TW ? TRADITIONAL : SIMPLIFIED;
    }
    const Word& word(Style s, Face f, const std::wstring& t) {
        if (words.size() > 600) words.clear();
        Word& o = words[{s * FACES + f, t}];
        if (o.h) return o;
        select(s, f); SIZE m{}; GetTextExtentPoint32W(dc, t.c_str(), int(t.size()), &m);
        const int em = size(s, f) / Q, up = em * 6 / 5, down = em * 2 / 5;
        o.width = float(m.cx) / Q; o.w = std::min(int(m.cx) / Q + 2 * PAD + 1, W / Q); o.h = up + down;
        o.up = up - int(std::lround(em * (s == BODY && f <= WINDOWS ? .35f : f <= WINDOWS ? .4f : .38f)));  // the middle of a line is above its base
        uint32_t* const top = px + size_t(BASE - up * Q) * W;
        for (int y = 0; y < o.h * Q; ++y) memset(top + size_t(y) * W, 0, size_t(o.w) * Q * 4);
        TextOutW(dc, PAD * Q, BASE, t.c_str(), int(t.size())); GdiFlush();
        o.px.resize(size_t(o.w) * o.h);
        for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) {
            int n = 0; for (int j = 0; j < Q; ++j) for (int i = 0; i < Q; ++i) n += top[size_t(y * Q + j) * W + x * Q + i] >> 8 & 255;
            o.px[size_t(y) * o.w + x] = uint8_t(n / (Q * Q));
        }
        return o;
    }
    int fits(Style s, Face f, const std::wstring& t, float limit) { select(s, f); int n = 0; SIZE m; GetTextExtentExPointW(dc, t.c_str(), int(t.size()), int(limit * Q), &n, nullptr, &m); return n; }
    std::wstring cut(Style s, Face f, const std::wstring& t, float limit) { const int n = fits(s, f, t, limit); return n >= int(t.size()) ? t : t.substr(0, std::max(0, fits(s, f, t, limit - size(s, f) / Q))) + L"\x2026"; }
    std::vector<std::wstring> lines(Style s, Face f, std::wstring t, float limit) {
        const auto mayBreak = [&](size_t i) {  // before letter i. Korean breaks between words; Japanese and Chinese anywhere, but not before a full stop
            if (t[i] == L' ' || t[i - 1] == L' ') return true;
            return f != KOREAN && (wide(t[i]) || wide(t[i - 1])) && !wcschr(L"、。，．：；！？）」』】》〉”’ーっゃゅょッャュョ,.:;!?)%", t[i]) && !wcschr(L"（「『【《〈“‘(", t[i - 1]);
        };
        std::vector<std::wstring> r;
        while (!t.empty()) {
            const size_t end = std::min(t.find(L'\n'), t.size()); size_t n = std::min(end, size_t(std::max(1, fits(s, f, t, limit)))), k = n;
            if (n < end) { while (k > 0 && !mayBreak(k)) --k; if (k) n = k; }
            std::wstring one = t.substr(0, n); while (!one.empty() && one.back() == L' ') one.pop_back();
            r.push_back(one); while (n < t.size() && t[n] == L' ') ++n;
            t.erase(0, n < t.size() && t[n] == L'\n' ? n + 1 : n);
        }
        return r;
    }
};
inline Pen g_pen;

// ---- shapes: everything is measured on a screen of 3440 x 1440 ----
using Color = const uint8_t[3];
inline Color WHITE = {248, 248, 250}, PINK = {255, 139, 177}, DARK = {30, 28, 42}, LIGHT = {228, 222, 234}, SNOW = {249, 249, 249}, PLAIN = {255, 255, 255}, LILAC = {190, 176, 198}, AMBER = {255, 205, 120}, FADED = {138, 132, 148}, FADED_ON = {82, 78, 94};  // a locked setting, and the same with the light bar behind it
inline void blendPixel(uint8_t* p, const uint8_t* c, int a) {
    const int back = p[3] * (255 - a) / 255, t = a + back;
    if (!t) return;
    for (int k = 0; k < 3; ++k) p[k] = uint8_t((c[k] * a + p[k] * back) / t);
    p[3] = uint8_t(t);
}
struct Sheet {  // one transparent image, and its place on the screen
    int x0, y0, w, h; std::vector<uint8_t> px;
    Sheet(int x, int y, int width, int height) : x0(x), y0(y), w(width), h(height) {}
    void clear() { px.assign(size_t(w) * h * 4, 0); }
    void dot(int x, int y, Color& c, int a) { x -= x0; y -= y0; if (a > 0 && x >= 0 && y >= 0 && x < w && y < h) blendPixel(&px[(size_t(y) * w + x) * 4], c, std::min(a, 255)); }
    struct Never { bool operator()(float, float) const { return false; } };
    template <class F, class G = Never> void shape(float xa, float ya, float xb, float yb, Color& c, int a, F inside, G hole = {}) {  // both without dents: only the edges need samples
        for (int y = int(std::floor(ya)); y < std::ceil(yb); ++y) for (int x = int(std::floor(xa)); x < std::ceil(xb); ++x) {
            const float u = float(x), v = float(y); const int h = hole(u, v) + hole(u + 1, v) + hole(u, v + 1) + hole(u + 1, v + 1);
            if (h == 4) continue;
            int n = !h && inside(u, v) && inside(u + 1, v) && inside(u, v + 1) && inside(u + 1, v + 1) ? 16 : 0;
            if (!n) for (int k = 0; k < 16; ++k) { const float p = u + (k % 4 + .5f) / 4, q = v + (k / 4 + .5f) / 4; n += inside(p, q) && !hole(p, q); }
            if (n) dot(x, y, c, a * n / 16);
        }
    }
    static bool in(float x, float y, float xa, float ya, float xb, float yb, float r) {  // a box with round corners
        const float dx = std::max({xa + r - x, x - xb + r, 0.f}), dy = std::max({ya + r - y, y - yb + r, 0.f}); return x >= xa && x <= xb && y >= ya && y <= yb && dx * dx + dy * dy <= r * r;
    }
    void box(float xa, float ya, float xb, float yb, float r, Color& c, int a = 255) { shape(xa, ya, xb, yb, c, a, [=](float x, float y) { return in(x, y, xa, ya, xb, yb, r); }); }
    void ring(float xa, float ya, float xb, float yb, float r, float g, Color& c, int a = 255) { shape(xa, ya, xb, yb, c, a, [=](float x, float y) { return in(x, y, xa, ya, xb, yb, r); }, [=](float x, float y) { return in(x, y, xa + g, ya + g, xb - g, yb - g, std::max(0.f, r - g)); }); }
    void framed(float xa, float ya, float xb, float yb, float r, Color& inner, int a, Color& outer) { ring(xa, ya, xb, yb, r, 2, outer); box(xa + 2, ya + 2, xb - 2, yb - 2, std::max(0.f, r - 2), inner, a); }
    void arrow(float tip, float y, float len, float half, Color& c) {
        const float t = tip - len; shape(std::min(tip, t), y - half, std::max(tip, t), y + half, c, 255, [=](float px_, float py) { const float k = (px_ - t) / len; return k >= 0 && k <= 1 && std::fabs(py - y) <= half * (1 - k); });
    }
    // align: 0 = starts at x, 1 = centred on x, 2 = ends at x. y is the middle of the line. Returns the width.
    float line(Style s, Face f, const std::wstring& t, float x, int y, int align, Color& c) {
        const Word& m = g_pen.word(s, f, t);
        const int left = int(std::lround(x - (align ? m.width / (align == 1 ? 2 : 1) : 0))) - Pen::PAD, top = y - m.up;
        for (int j = 0; j < m.h; ++j) for (int i = 0; i < m.w; ++i) if (const int a = m.px[size_t(j) * m.w + i]) dot(left + i, top + j, c, a);
        return m.width;
    }
    float text(Style s, const std::wstring& t, float x, int y, int align, Color& c, float limit = 1200) { const Face f = g_pen.face(s, t); return line(s, f, g_pen.cut(s, f, t, limit), x, y, align, c); }
    int paragraph(Style s, const std::wstring& t, float x, int y, Color& c, float limit, int height) { const Face f = g_pen.face(s, t); for (const auto& l : g_pen.lines(s, f, t, limit)) { line(s, f, l, x, y, 0, c); y += height; } return y; }
    static float width(Style s, const std::wstring& t) { return g_pen.word(s, g_pen.face(s, t), t).width; }
};
constexpr float NARROWEST = 2300;                              // both columns fit from this width on
constexpr int LIST_TOP = 236, LIST_END = 1000, LIST_GONE = 1110;  // the chosen row stays above LIST_END; below it the list fades out
inline Sheet g_left(36, 40, 1264, 1160), g_right(2440, 236, 960, 780), g_foot(2400, 1354, 1000, 58);
inline int g_scroll = 0;

inline void drawRow(Sheet& t, const Row& it, int y, bool on) {
    const int v = it.value, m = y + 45; const float f = float(m); Color* const colors[] = {&LIGHT, &DARK, &FADED, &FADED_ON}; Color& c = *colors[it.locked * 2 + on];
    if (on) {
        for (int x = 43; x < 1291; ++x) { const float k = std::clamp(((x - 43) / 1248.f - .5f) / .45f, 0.f, 1.f); for (int j = 0; j < 90; ++j) t.dot(x, y + j, SNOW, int(255 - 150 * k)); }
        t.ring(43, float(y), 1291, float(y + 90), 0, 1, PLAIN, 90);
    } else for (int x = 43; x < 1240; ++x) for (int j = 89; j < 91; ++j) t.dot(x, y + j, PLAIN, int(60 * (1 - (x - 43) / 1200.f)));
    float end = 870;
    if (it.kind == HM_TOGGLE) {
        t.text(BODY, it.shown, 1128, m, 2, c); end = 1000;
        t.framed(1166, f - 20, 1247, f + 20, 20, v ? PINK : PLAIN, v ? 255 : 60, on || v ? DARK : LIGHT);
        const float q = v ? 1226.f : 1187.f; t.framed(q - 14, f - 14, q + 14, f + 14, 14, WHITE, 255, DARK);
    } else if (it.kind == HM_SLIDER) {
        const float q = 894 + 241 * std::clamp(float(v - it.lo) / std::max(1, it.hi - it.lo), 0.f, 1.f);
        t.framed(894, f - 8, 1135, f + 8, 0, PLAIN, 90, DARK);
        if (q > 897) t.framed(894, f - 8, q, f + 8, 0, PINK, 255, DARK);
        t.framed(q - 4, f - 13, q + 4, f + 13, 0, PINK, 255, DARK);
        t.text(BODY, it.shown, 1207, m, 1, c);
    } else {
        const float w = t.text(BODY, it.shown, 1216, m, 2, c, 520);
        if (!it.locked) { t.arrow(1247, f, 12, 10, c); t.arrow(1216 - w - 31, f, -12, 10, c); } end = 1216 - w - 50;
    }
    t.text(BODY, it.name, 66, m, 0, c, end - 66);
}
inline void drawTabs(Sheet& t, const View& v) {  // slanted, like the ones of the game; the one on screen is white
    const int n = int(v.tabs.size()); const bool several = n > 1; std::vector<std::wstring> names; std::vector<float> w;
    for (const auto& b : v.tabs) { names.push_back(capitals(b.title)); w.push_back(std::min(t.width(TAB, names.back()), 640.f) + 46); }
    int first = 0, last = n; const auto total = [&] { float s = 0; for (int i = first; i < last; ++i) s += w[i] + 1; return s; };
    while (last - first > 1 && total() > (several ? 1110 : 1240)) { if (last - 1 > v.tab) --last; else ++first; }
    const auto shoulder = [&](float x, const wchar_t* b) { t.framed(x, 114, x + 42, 138, 8, WHITE, 255, DARK); t.text(SHOULDER, b, x + 21, 126, 1, DARK); };
    float x = 44; if (several) { shoulder(x, v.keys ? L"Q" : L"LB"); x = 108; }
    for (int i = first; i < last; ++i) {
        const float a = x + (i > first ? 8 : 0), b = x + w[i], c = b - (i < last - 1 ? 7 : 0), d = x; const bool on = i == v.tab;
        const auto in = [=](float px_, float py, float g) { const float k = (py - 103) / 45; return py >= 103 + g && py <= 148 - g && px_ >= a + (d - a) * k + g && px_ <= b + (c - b) * k - g; };
        t.shape(x, 103, b, 148, on ? SNOW : PLAIN, on ? 255 : 30, [=](float px_, float py) { return in(px_, py, 0); });
        if (!on) t.shape(x, 103, b, 148, PLAIN, 60, [=](float px_, float py) { return in(px_, py, 0); }, [=](float px_, float py) { return in(px_, py, 1); });
        t.text(TAB, names[i], x + w[i] / 2, 126, 1, on ? DARK : WHITE, 640); x = b + 1;
    }
    if (several) shoulder(x + 20, v.keys ? L"E" : L"RB");
}
inline void drawLeft(Sheet& t, const View& v) {
    t.clear();
    // With one mod and no headings its name is the heading; otherwise the names are tabs.
    const bool headings = std::any_of(v.rows.begin(), v.rows.end(), [](const Row& r) { return !r.group.empty(); }), tabs = v.tabs.size() > 1 || headings;
    struct Place { int top, y; const std::wstring* head; }; std::vector<Place> at; int y = LIST_TOP;
    for (size_t i = 0; i < v.rows.size(); ++i) {
        const std::wstring* h = !v.rows[i].group.empty() ? &v.rows[i].group : !i && !tabs ? &v.tabs[0].title : nullptr;
        if (i && h) y += 30;
        const int top = y; if (h) y += 82;
        at.push_back({top, y, h}); y += 91;
    }
    // Only as far as the chosen row needs, with its heading when it is the first one below it.
    g_scroll = std::clamp(std::min(std::max(g_scroll, at[v.row].y + 91 - LIST_END), at[v.row].top - LIST_TOP), 0, std::max(0, y - LIST_END));
    for (size_t i = 0; i < v.rows.size(); ++i) {
        const int top = at[i].top - g_scroll, row = at[i].y - g_scroll;
        if (at[i].head && top > 90 && top < LIST_GONE) t.text(GROUP, capitals(*at[i].head), 44, top + 40, 0, WHITE);
        if (row > 80 && row < LIST_GONE) drawRow(t, v.rows[i], row, int(i) == v.row);
    }
    for (int j = 0; j < t.h; ++j) {  // fades out at the bottom, and at the top once it moved
        const float k = std::clamp(float(LIST_GONE - j - t.y0) / 110, 0.f, 1.f) * (g_scroll ? std::clamp((j + t.y0 - 176) / 50.f, 0.f, 1.f) : 1);
        if (k < 1) for (int i = 0; i < t.w; ++i) { auto& p = t.px[(size_t(j) * t.w + i) * 4 + 3]; p = uint8_t(p * k); }
    }
    t.text(TITLE, L"MODS", 44, 62, 0, WHITE);
    if (tabs) drawTabs(t, v);
    const float n = t.text(BODY, std::to_wstring(v.row + 1), 46, 1173, 0, WHITE);
    t.text(BODY, L"/  " + std::to_wstring(v.rows.size()), 46 + std::max(38.f, n + 18), 1173, 0, LILAC);
}
inline void drawRight(Sheet& t, const Row& it, const wchar_t* const* words) {
    t.clear(); t.text(GROUP, capitals(it.name), 2455, 276, 0, WHITE, 925);
    for (int x = 2453; x < 3380; ++x) for (int y = 315; y < 317; ++y) t.dot(x, y, PINK, int(255 * (1 - (x - 2453) / 930.f)));
    int y = t.paragraph(BODY, it.help, 2455, 374, it.locked ? AMBER : LIGHT, 680, 52); if (y > 374) y += 26;
    y = t.paragraph(BODY, words[DEFAULT] + it.shownDefault, 2455, y, LILAC, 680, 52) + 26;
    if (it.busy) t.paragraph(BODY, words[BUSY], 2455, y, AMBER, 680, 52);
}
inline void drawFoot(Sheet& t, const wchar_t* const* words, bool keys) {
    t.clear(); float x = 3390;
    for (const auto& b : {std::pair<const wchar_t*, const wchar_t*>{words[BACK], keys ? L"ESC" : L"B"}, {words[RESTORE], L"X"}}) {
        const float w = std::max(38.f, t.width(BUTTON, b.second) + 24);
        t.box(x - w, 1364, x, 1402, keys ? 9.f : 19.f, WHITE); t.text(BUTTON, b.second, x - w / 2, 1383, 1, DARK); x -= w - 38;
        for (int k = 0; k < 9; ++k) if (k != 4) t.text(FOOT, b.first, x - 50 + k % 3 - 1, 1383 + k / 3 - 1, 2, DARK);  // a dark edge, to read over anything
        x -= 86 + t.text(FOOT, b.first, x - 50, 1383, 2, WHITE);
    }
}

// ---- behind the page: a sky at dusk and palm trees, drawn here from scratch. No picture of the game is used ----
inline void drawSky(std::vector<uint8_t>& p, int w, int h) {
    static const float stops[5][4] = {{0, 66, 42, 80}, {.3f, 84, 53, 95}, {.56f, 106, 65, 112}, {.8f, 130, 75, 126}, {1, 146, 82, 136}};
    p.resize(size_t(w) * h * 4);
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const float u = float(x) / w, v = float(y) / h, k = std::clamp(.46f + .52f * u - .52f * v + .10f * std::sin(2.6f * u + 1.7f * v - .5f), 0.f, 1.f);
        int s = 0; while (s < 3 && k > stops[s + 1][0]) ++s;
        const float q = (k - stops[s][0]) / (stops[s + 1][0] - stops[s][0]), noise = (uint32_t(x * 7349 + y * 9151) * 2654435761u >> 24) / 256.f;  // hides the steps of the gradient
        uint8_t* const o = &p[(size_t(y) * w + x) * 4];
        for (int c = 0; c < 3; ++c) o[c] = uint8_t(stops[s][c + 1] + (stops[s + 1][c + 1] - stops[s][c + 1]) * q + noise);
        o[3] = 255;
    }
}
struct Palm {  // a coconut palm in silhouette: every leaf bends under its own weight, and so does each of its blades
    struct P { float x, y; };
    int w, h; float e; uint32_t seed; std::vector<uint16_t> bits;  // 4 x 4 samples in each pixel, so that crossing leaves join without seams
    Palm(int width, int height, float scale, uint32_t s) : w(width), h(height), e(scale), seed(s), bits(size_t(width) * height) {}
    float some(float a, float b) { seed = seed * 1664525u + 1013904223u; return a + (b - a) * (seed >> 8) / 16777216.f; }
    void quad(const P (&q)[4]) {
        float lo = 1e9f, hi = -1e9f; for (const P& p : q) { lo = std::min(lo, p.y); hi = std::max(hi, p.y); }
        for (int j = std::max(0, int(std::ceil(lo * e * 4 - .5f))); j < h * 4 && (j + .5f) / 4 <= hi * e; ++j) {
            const float y = (j + .5f) / 4 / e; float a = 1e9f, b = -1e9f;
            for (int k = 0; k < 4; ++k) { const P &s = q[k], &t = q[(k + 1) & 3]; if ((s.y <= y) != (t.y <= y)) { const float x = s.x + (t.x - s.x) * (y - s.y) / (t.y - s.y); a = std::min(a, x); b = std::max(b, x); } }
            for (int i = std::max(0, int(std::ceil(a * e * 4 - .5f))); i < w * 4 && (i + .5f) / 4 <= b * e; ++i) bits[size_t(j / 4) * w + i / 4] |= uint16_t(1 << (j % 4 * 4 + i % 4));
        }
    }
    template <class F> P curve(P p, float angle, float length, int steps, float weight, float from, float to, F each) {  // weight: how much it bends down
        P l{}, r{};
        for (int i = 0; i <= steps; ++i) {
            const float k = float(i) / steps, half = (from + (to - from) * k) / 2, nx = -std::sin(angle) * half, ny = std::cos(angle) * half;
            const P a{p.x + nx, p.y + ny}, b{p.x - nx, p.y - ny};
            if (i) quad({l, a, b, r});
            l = a; r = b; each(p, angle, k);
            angle += weight * std::cos(angle) / steps; p.x += std::cos(angle) * length / steps; p.y += std::sin(angle) * length / steps;
        }
        return p;
    }
    void leaf(P p, float angle, float length, float weight) {
        const float turned = some(.62f, 1.05f);  // seen more or less from the side
        curve(p, angle, length, 46, weight, length * .022f, 1, [&](P at, float a, float k) {
            if (k < .13f) return;
            const float blade = length * .27f * turned * std::pow(std::sin(3.14159f * (.12f + .80f * k)), .7f);
            for (float side : {-1.f, 1.f}) if (some(0, 1) > .08f) curve(at, a + side * (1.05f - .65f * k + some(-.12f, .12f)), blade * some(.78f, 1.1f), 4, .8f + some(-.25f, .35f), length * .0125f, .5f, [](P, float, float) {});
        });
    }
    void tree(P foot, float lean, float height, float bend, float thick, float length, int leaves) {
        P top = foot; float a = lean; constexpr int RINGS = 60;
        P l{}, r{};
        for (int i = 0; i <= RINGS; ++i) {  // a trunk of uneven rings, wider at the foot
            const float k = float(i) / RINGS, half = thick / 2 * (1.25f - .5f * k + .5f * std::exp(-9 * k)) * (1 + some(-.05f, .05f)), nx = -std::sin(a) * half, ny = std::cos(a) * half;
            const P s{top.x + nx, top.y + ny}, t{top.x - nx, top.y - ny};
            if (i) quad({l, s, t, r});
            l = s; r = t;
            if (i < RINGS) { a += bend / RINGS; top.x += std::cos(a) * height / RINGS; top.y += std::sin(a) * height / RINGS; }
        }
        for (int i = 0; i < 7; ++i) {  // coconuts
            const float x = top.x + some(-1, 1) * thick, y = top.y + some(.2f, 1.3f) * thick, q = thick * some(.3f, .42f);
            for (int k = 0; k < 8; ++k) { const float b = k * .3927f, c = b + .3927f; quad({{x + q * std::cos(b), y + q * std::sin(b)}, {x + q * std::cos(c), y + q * std::sin(c)}, {x - q * std::cos(b), y - q * std::sin(b)}, {x - q * std::cos(c), y - q * std::sin(c)}}); }
        }
        for (int i = 0; i < leaves; ++i) {  // all around: the old ones hang, the young ones stand up
            const float k = (i + some(.1f, .9f)) / leaves, up = -.62f + 2.1f * k, side = i & 1 ? 1.f : -1.f;
            leaf({top.x + side * thick * .15f, top.y}, -1.5708f + side * (1.5708f - up) + some(-.12f, .12f), length * some(.82f, 1.1f) * (1 - .22f * k * k), .85f + .75f * k + some(-.2f, .3f));
        }
    }
    void put(std::vector<uint8_t>& p, Color& c, int a) const {
        for (size_t i = 0; i < bits.size(); ++i) if (uint32_t n = bits[i]) { int k = 0; for (; n; n &= n - 1) ++k; blendPixel(&p[i * 4], c, a * k / 16); }
    }
};
constexpr int PALMS_W = 1200, PALMS_H = 780;  // in the bottom right corner
inline void drawPalms(std::vector<uint8_t>& p, int w, int h) {
    static Color far_ = {75, 47, 88}, near_ = {66, 41, 78}; const float e = float(w) / PALMS_W;
    p.assign(size_t(w) * h * 4, 0);
    { Palm t(w, h, e, 11); t.tree({300, 800}, -1.50f, 370, -.16f, 24, 205, 15); t.put(p, far_, 235); }
    { Palm t(w, h, e, 5); t.tree({1085, 800}, -1.60f, 400, .20f, 34, 270, 16); t.put(p, near_, 235); }
    { Palm t(w, h, e, 23); t.tree({800, 800}, -1.75f, 530, .32f, 38, 330, 17); t.put(p, near_, 255); }
}

// ---- images on the graphics card: made when the page opens, given back when it closes. VISE has 16 for everybody, up to 1024 wide and high ----
enum { LEFT_1, LEFT_2, LEFT_3, LEFT_4, RIGHT, FOOTER, SKY, PALMS, IMAGES };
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
    const int hw = g_left.w / 2, hh = g_left.h / 2;
    if (fresh || !g_drawn) {
        g_drawn = false; g_pen.language = g_view.language; const auto* const words = kCommon[g_view.language];
        drawLeft(g_left, g_view); drawRight(g_right, g_view.rows[g_view.row], words); drawFoot(g_foot, words, g_view.keys);
        for (int k = 0; k < 4; ++k) if (!send(d, k, &g_left.px[(size_t(k / 2 * hh) * g_left.w + k % 2 * hw) * 4], hw, hh, g_left.w)) return false;
        if (!send(d, RIGHT, g_right.px.data(), g_right.w, g_right.h, g_right.w) || !send(d, FOOTER, g_foot.px.data(), g_foot.w, g_foot.h, g_foot.w)) return false;
        g_drawn = true;
    }
    if (!g_image[SKY] && !g_noBackground) {
        std::vector<uint8_t> p; drawSky(p, 960, 540); g_noBackground = !send(d, SKY, p.data(), 960, 540, 960);
        if (!g_noBackground) { drawPalms(p, 1020, 663); send(d, PALMS, p.data(), 1020, 663, 1020); }
    }
    const auto put = [&](int n, float x, float y, float w, float h) { return g_image[n] && d->draw_canvas(d->ctx, g_image[n], std::round(x), std::round(y), w, h, 1, 1, 1, 1) > 0; };
    if (!put(SKY, 0, 0, vw, vh) && d->draw_rect) d->draw_rect(d->ctx, 0, 0, vw, vh, .33f, .2f, .36f, 1, 0);
    put(PALMS, vw - PALMS_W * e, vh - PALMS_H * e, PALMS_W * e, PALMS_H * e);
    bool ok = true;
    for (int k = 0; k < 4; ++k) ok &= put(k, (g_left.x0 + k % 2 * hw) * e, (g_left.y0 + k / 2 * hh) * e, hw * e, hh * e);
    ok &= put(RIGHT, vw - (3440 - g_right.x0) * e, g_right.y0 * e, g_right.w * e, g_right.h * e);
    ok &= put(FOOTER, vw - (3440 - g_foot.x0) * e, vh - (1440 - g_foot.y0) * e, g_foot.w * e, g_foot.h * e);
    return ok;
}

// ---- controller and keyboard ----
struct Pad { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };  // XINPUT_STATE
inline DWORD(WINAPI* g_raw)(DWORD, Pad*) = nullptr;       // VISE's xinput: the pad as it is
inline void(WINAPI* g_mask)(WORD) = nullptr;              // and what the game sees of it
inline void (*g_blockKeys)(uint32_t) = nullptr;           // ViceHook, when present
inline void(WINAPI* g_menuMask)(WORD) = nullptr;          // the mask of VISE's own menu; only for a vise-mnk that does not look at the other one
inline std::atomic<bool> g_holding{false};
inline ULONGLONG g_keysFrom = 0;                          // the game loses the keyboard from here on
inline bool g_outside = false;                            // the page opened over the running game, not over the pause menu
inline void findInput() {
    wchar_t p[MAX_PATH]{}; const DWORD n = GetModuleFileNameW(nullptr, p, MAX_PATH);
    wchar_t* const s = n && n < MAX_PATH - 20 ? wcsrchr(p, L'\\') : nullptr;
    if (s) { wcscpy_s(s + 1, 16, L"xinput1_4.dll");
        if (const HMODULE m = GetModuleHandleW(p)) {
            g_raw = reinterpret_cast<decltype(g_raw)>(GetProcAddress(m, "vise_xinput_get_raw_state")); g_mask = reinterpret_cast<decltype(g_mask)>(GetProcAddress(m, "vise_xinput_set_compat_suppress_mask"));
            if (!GetProcAddress(m, "vise_xinput_get_compat_suppress_mask") && GetModuleHandleW(L"vise-mnk.asi")) g_menuMask = reinterpret_cast<decltype(g_menuMask)>(GetProcAddress(m, "vise_xinput_set_suppress_mask"));
        } }
    if (const HMODULE v = GetModuleHandleW(L"ViceHook.dll")) g_blockKeys = reinterpret_cast<decltype(g_blockKeys)>(GetProcAddress(v, "blockGameInput"));
    if (!g_raw || !g_mask) { g_raw = nullptr; g_mask = nullptr; say("page: VISE's controller functions were not found; the page answers to the keyboard only"); }
}
inline bool menuOpen() { int32_t m = 0; return g_me.host->is_menu_open(g_me.host->ctx, &m) == VISE_OK && m; }  // VISE's own menu
inline void hold() {  // every frame: ViceHook forgets the keyboard after each game frame, or after half a second
    g_holding = true;
    if (g_mask) g_mask(0xFFFF);
    if (g_outside && g_menuMask) g_menuMask(0xFFFF);
    if (g_blockKeys && GetTickCount64() >= g_keysFrom) g_blockKeys(g_outside ? 1 | 4 : 1);  // 4: the mouse buttons
}
inline void letGo() {
    if (!g_holding.exchange(false)) return;
    if (g_mask) g_mask(0);
    if (g_outside && g_menuMask && !menuOpen()) g_menuMask(0);
}
// A key held when the page opens would come up unseen by the game, and stay pressed for a runner that follows the messages of the window.
// So the game is told that it came up before the keyboard is taken away from it.
inline void releaseKeys() {
    const HWND w = GetForegroundWindow();
    for (int k = VK_BACK; k < 0xFF; ++k) if (GetAsyncKeyState(k) & 0x8000 && !(k >= VK_SHIFT && k <= VK_MENU)) {
        const UINT scan = MapVirtualKeyW(k, MAPVK_VK_TO_VSC_EX); const bool far_ = scan >> 8 == 0xE0 || (k >= VK_PRIOR && k <= VK_DOWN) || k == VK_INSERT || k == VK_DELETE;
        PostMessageW(w, WM_KEYUP, k >= VK_LSHIFT && k <= VK_RMENU ? VK_SHIFT + (k - VK_LSHIFT) / 2 : k, LPARAM(0xC0000001u | (scan & 0xFF) << 16 | (far_ ? 1u << 24 : 0)));
    }
    g_keysFrom = GetTickCount64() + 60;
}
struct KeyName { const wchar_t* name; int key; };
inline const KeyName kKeyNames[] = {{L"PageDown", VK_NEXT}, {L"PageUp", VK_PRIOR}, {L"Home", VK_HOME}, {L"End", VK_END}, {L"Insert", VK_INSERT}, {L"Delete", VK_DELETE}, {L"Pause", VK_PAUSE}, {L"ScrollLock", VK_SCROLL},
    {L"F1", VK_F1}, {L"F2", VK_F2}, {L"F3", VK_F3}, {L"F4", VK_F4}, {L"F5", VK_F5}, {L"F6", VK_F6}, {L"F7", VK_F7}, {L"F8", VK_F8}, {L"F9", VK_F9}, {L"F10", VK_F10}, {L"F11", VK_F11}, {L"F12", VK_F12}};  // no letters: they would open it while typing
inline int keyFrom(const std::wstring& text) {  // 0 = none, -1 = not one of these
    std::wstring t; for (wchar_t c : text) if (c != L' ' && c != L'_' && c != L'-') t += c;
    if (t == L"0") return 0;
    for (const auto& k : kKeyNames) if (!_wcsicmp(t.c_str(), k.name)) return k.key;
    return -1;
}
inline bool openKeyDown() {  // the key of any of the mods
    const Shared lock(g_reg);
    for (uint32_t i = 0; i < g_reg->slots; ++i) { const auto& s = slotAt(i); if (s.used && s.key & 0xFF && GetAsyncKeyState(s.key & 0xFF) & 0x8000) return true; }
    return false;
}
enum : uint32_t { UP = 1, DOWN = 2, LEFT = 4, RIGHTWARD = 8, KEY_LB = 0x100, KEY_RB = 0x200, KEY_A = 0x1000, KEY_B = 0x2000, KEY_X = 0x4000, KEY_OPEN = 0x10000, NOTHING = 0xFFFFFFFF };
inline Pad pad() { Pad c{}; for (DWORD i = 0; g_raw && i < 4; ++i) { if (g_raw(i, &c) == 0) return c; c = {}; } return c; }
inline bool inFront() { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId(); }
inline uint32_t pressed(bool sticks = true) {
    if (!inFront() || menuOpen()) return NOTHING;
    const Pad c = pad(); uint32_t b = c.buttons & (sticks ? 0xF30F : 0xFFFF), k = 0;
    if (sticks) { if (c.ly > 16000) b |= UP; if (c.ly < -16000) b |= DOWN; if (c.lx < -16000) b |= LEFT; if (c.lx > 16000) b |= RIGHTWARD; }
    const struct { int key; uint32_t b; } keys[] = {{VK_UP, UP}, {VK_DOWN, DOWN}, {VK_LEFT, LEFT}, {VK_RIGHT, RIGHTWARD}, {VK_RETURN, KEY_A}, {VK_ESCAPE, KEY_B}, {VK_BACK, KEY_B}, {'X', KEY_X}, {'Q', KEY_LB}, {'E', KEY_RB}};
    for (const auto& x : keys) if (GetAsyncKeyState(x.key) & 0x8000) k |= x.b;
    if (openKeyDown()) k |= KEY_OPEN;
    if (b || k) g_byKeyboard = !b;
    return b | k;
}

// ---- open and close ----
inline vise_handle_t g_entry{}, g_hud{};
inline bool g_hasEntry = false, g_hasHud = false, g_canHost = false;
inline std::atomic<bool> g_open{false};
inline std::atomic<ULONGLONG> g_closing{0}, g_seen{0};
inline std::atomic<int> g_clock{-1};
inline uint32_t g_keys = 0, g_moving = 0; inline ULONGLONG g_repeat = 0;
inline bool g_byKey = false, g_active = false;           // opened by the key; and with the pause menu in the hands of the page
inline std::atomic<ULONGLONG> g_ticked{0};               // last game frame: they stop in the pause menu and in most loadings
enum : uint32_t { LOADING = 1, PHONE = 2 };
inline std::atomic<uint32_t> g_world{LOADING};           // what the last game frames showed
inline void close() {
    if (!g_open.exchange(false)) return;
    g_closing = GetTickCount64();
    const auto* h = g_me.host;
    if (!g_active) return;
    g_active = false;
    if (g_byKey) h->set_pause_page_active(h->ctx, g_entry, 0);  // back to wherever the player was
    else if (h->return_to_pause_entry(h->ctx, g_entry) != VISE_OK) h->set_pause_page_active(h->ctx, g_entry, 0);
}
inline void begin() {
    g_seen = GetTickCount64(); g_clock = -1; g_closing = 0; g_keys = NOTHING; g_moving = 0; g_failures = 0; g_drawn = false; g_reg->open = uint32_t(g_token);
    g_open = true;
}
inline void end() { g_closing = 0; letGo(); if (g_reg && g_reg->open == uint32_t(g_token)) g_reg->open = 0; }  // the controller and the keyboard go back to the game
inline void openByKey() {  // on the drawing thread, as everything that follows
    static bool held = false; const bool down = openKeyDown(), fresh = down && !held; held = down;
    bool oldHost = false;
    if (!fresh || g_open || g_closing || !inFront() || !draws(oldHost)) return;
    const ULONGLONG now = GetTickCount64(), ticked = g_ticked; const bool paused = now - ticked > 300; const uint32_t w = g_world;
    const char* no = !ticked || w & LOADING ? "the game is loading" : menuOpen() ? "VISE's menu is open" : !paused && w & PHONE ? "the phone is open" : paused && oldHost ? "in the pause menu, use the entry of the other mod" : nullptr;
    if (!no && paused && g_hasEntry) {  // the pause menu stops listening
        const auto s = g_me.host->set_pause_page_active(g_me.host->ctx, g_entry, 1);
        if (s == VISE_ERR_ALREADY_REGISTERED) no = "another page is open"; else g_active = s == VISE_OK;
    }
    if (!no && !g_active && (!g_mask || !g_blockKeys)) no = "the game would react to the same buttons (VISE's xinput1_4.dll or ViceHook.dll is missing)";
    if (no) { say("page: the key does nothing now: %s", no); return; }
    g_byKey = g_byKeyboard = true; g_outside = !paused; g_keysFrom = 0;
    if (g_outside) releaseKeys();
    begin();
}
inline bool interrupted() {  // over the running game, the page never stays in the way
    if (!g_byKey) return false;
    const ULONGLONG stopped = GetTickCount64() - g_ticked;
    return (stopped < 300 && (!inFront() || menuOpen() || g_world & LOADING)) || (g_outside && stopped > 1500);
}
inline int32_t VISE_CALL onSelect(void*, vise_handle_t entry) {
    if (g_open) return 1;
    const auto s = g_me.host->set_pause_page_active(g_me.host->ctx, entry, 1);
    if (s != VISE_OK) { say("page: VISE did not open it (%d)", int(s)); return 1; }
    g_active = true; g_byKey = g_outside = false; begin();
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
    if (fresh & (KEY_B | KEY_OPEN)) return close();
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
    if (interrupted()) { say("page: the game needs the screen; closed"); return close(); }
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
    if (g_token) openByKey();
    if (g_open) {
        if (d->size < offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*) || !d->create_canvas || !d->update_canvas || !d->draw_canvas) { say("page: this VISE cannot draw it"); close(); }
        else if (!frameSafely(d)) { say("page: error while drawing; closed"); close(); }
        if (g_open) return;
    }
    if (g_closing) {  // the B that closed the page must not reach the game
        const uint32_t b = pressed(false);
        if (!b || b == NOTHING || GetTickCount64() - g_closing > 1500) end();
        else hold();
    } else if (g_holding) letGo();
    if (g_image[0] || g_image[SKY]) giveBack(d);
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
    const auto* h = g_me.host; wchar_t a[900]; const bool titled = callTitle(*g_me.section, kCodes[language()], a) && a[0];
    vise_status_t s = VISE_OK;
    for (const std::wstring& name : {entryName(), std::wstring(L"HOTLINE MODS"), std::wstring(titled ? a : L"")}) {  // VISE refuses a name that another mod already uses
        char label[256]{}; if (name.empty()) continue;
        WideCharToMultiByte(CP_UTF8, 0, name.c_str(), -1, label, 255, nullptr, nullptr);
        vise_pause_entry_desc_v1 p{}; p.size = sizeof p; p.flags = VISE_PAUSE_ENTRY_FLAG_TOP_LEVEL; p.label = {label, strlen(label)}; p.on_select = onSelect; p.on_command = onCommand;
        s = h->register_pause_entry(h->ctx, &p, &g_entry);
        if (s == VISE_OK) { say("page: \"%s\" is in the Start menu", label); break; }
        p.flags = 0;  // no free row: the list of VISE
        if (s != VISE_ERR_ALREADY_REGISTERED && (s = h->register_pause_entry(h->ctx, &p, &g_entry)) == VISE_OK) { say("page: \"%s\" is listed under VISE Plugins", label); break; }
        say("page: VISE refused \"%s\" (%d)", label, int(s));
        if (s != VISE_ERR_ALREADY_REGISTERED) break;
    }
    return g_hasEntry = s == VISE_OK;
}
inline bool native(uint64_t hash, uint32_t& v, std::initializer_list<uint64_t> args = {}, uint64_t* both = nullptr) {
    vise_native_ctx_v1 c{}; c.size = sizeof c; for (uint64_t a : args) c.args[c.arg_count++] = a;
    if (!g_me.host->invoke_native || g_me.host->invoke_native(g_me.host->ctx, hash, &c) != VISE_OK) return false;
    v = uint32_t(c.returns[0]); if (both) { both[0] = c.returns[0]; both[1] = c.returns[1]; }
    return true;
}
inline void lookAtWorld() {  // is there a moment to open the page by key? Questions only, nothing is changed in the game
    const auto yes = [](uint64_t hash, std::initializer_list<uint64_t> args = {}) { uint32_t v = 0; return native(hash, v, args) && v & 0xFF; };
    uint32_t w = yes(0x6F9A64F38E2B40A7) || yes(0x20D007B80AB8D37F) || yes(0xAD6886E212DF34E0) ? LOADING : 0, v = 0; uint64_t ped[2] = {};  // loading screen, faded out, changing characters
    if (!w && native(0x6471F11FF69D8A77, v, {}, ped) && (ped[0] || ped[1]) && (yes(0x7030AF245D52AA90, {ped[0], ped[1]}) || yes(0x7D0DA88AD501AD08, {ped[0], ped[1], 0}))) w = PHONE;
    g_world = w;
}

// ================================================================================================================================
// What a plugin calls
// ================================================================================================================================
inline void start(const Options& o) {  // from vise_plugin_init
    g_me = o; g_print = o.log;
    const auto* h = o.host;
    const bool screen = h->size >= offsetof(vise_host_api_v1, unregister_hud) + sizeof(void*) && h->register_hud && h->unregister_hud && h->is_menu_open;
    const bool can = screen && h->abi_minor >= 10 && h->size >= offsetof(vise_host_api_v1, return_to_pause_entry) + sizeof(void*) && h->register_pause_entry && h->unregister_pause_entry && h->set_pause_page_active && h->return_to_pause_entry;
    if (!can) say("page: this VISE has no pause pages; only the key opens it");
    else if (!o.row) say("page: no entry of its own in the Start menu");
    g_hasHud = screen && h->register_hud(h->ctx, onDraw, nullptr, &g_hud) == VISE_OK;
    if (!g_hasHud) say("page: this VISE does not let mods draw; use the settings file");
    g_canHost = can && o.row && g_hasHud;
    int key = keyFrom(o.key);
    if (key < 0) { char t[64]{}; WideCharToMultiByte(CP_UTF8, 0, o.key.c_str(), -1, t, 63, nullptr, nullptr); say("page: \"%s\" is not a key it knows; using PageDown", t); key = VK_NEXT; }
    findRegistry();
    if (g_reg) join(g_canHost, g_hasHud ? HM_BY_KEY | key : 0);
}
inline void tick(double dt) {  // from the script tick, once natives work
    static double wait = 0, look_ = 0, lang = 0, world = 0; static int tries = 0; static bool found = false;
    if (!g_token) return;
    if (!found) { found = true; findInput(); }
    if (g_hasHud && (world -= dt) <= 0) { world = .1; lookAtWorld(); }
    g_ticked = GetTickCount64();
    if ((lang -= dt) <= 0) { lang = 5; uint32_t l = 0; if (native(0x397CA033246E825A, l)) follow(l); }
    if (g_canHost && !g_hasEntry && (look_ -= dt) <= 0) {
        look_ = .5;
        if (elected() && (wait -= .5) <= 0) {  // VISE refuses entries before the first frames
            wait = 5; ++tries;
            const bool ready = g_me.host->query_capability && [] { int32_t has = 0; return g_me.host->query_capability(g_me.host->ctx, vise_str_view_t{"pause_menu", 10}, &has) == VISE_OK && has; }();
            if (!(ready && addEntry()) && tries >= 10) { say("page: VISE did not find the pause menu; only the key opens it"); g_canHost = false; giveUp(); }
        }
    }
    if (g_closing && GetTickCount64() - g_closing > 2000) end();  // nobody is drawing any more
    if (g_open && g_byKey && GetTickCount64() - g_seen > 1500) { say("page: it is not being drawn; closed"); close(); }
    if (g_open && g_holding) hold();
    if (!g_open || g_byKey) return;
    // The game clock stands still in the pause menu. If it runs, the game left the menu under us.
    uint32_t t = 0; if (!native(0x582C0998B0981713, t)) return;
    const int now = int(t);
    if (g_clock < 0) g_clock = now;
    else if (now - g_clock > 1500 || GetTickCount64() - g_seen > 1500) { say("page: the game left the pause menu; closed"); close(); }
}
inline void stop() {  // from vise_plugin_shutdown, or after an error: another mod takes the entry over
    const auto* h = g_me.host; if (!h) return;
    if (g_open) close();
    end();
    if (g_hasEntry) h->unregister_pause_entry(h->ctx, g_entry);
    if (g_hasHud) h->unregister_hud(h->ctx, g_hud);
    g_hasEntry = g_hasHud = g_canHost = false; leave(); g_pen.close();
    if (g_map) { CloseHandle(g_map); g_map = nullptr; }
}
}  // namespace shared_menu
