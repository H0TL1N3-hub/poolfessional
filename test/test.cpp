#include <set>
// Loads the real plugin with a fake VISE, a fake pool table and a fake wallet. No game needed.
//   test.exe                     every test
//   test.exe pictures <folder>   also writes what the player sees, in every language and resolution (.tga)
#include "../src/card.h"
#include <map>
#include <memory>
static int g_ok = 0, g_bad = 0;
static void ok(const std::string& name, bool good) { printf("%s  %s\n", good ? "PASS" : "FAIL", name.c_str()); good ? ++g_ok : ++g_bad; }
static std::wstring g_dir, g_pictures; static int g_errors = 0;

// ---- the game ----
static const uint64_t PED_A = 0x5BECC0CD47CF4084ull, PED_B = 0x200016B2CC47Bull;
static uint8_t *gb, *sim, *heapOld, *heapNew; static uint32_t g_language = 0x08659ED8; static float g_ped[2] = {-2251, -5277};
static int64_t cash = 1000; static bool walletBusy = false; static void* endHook = nullptr; static int ends = 0, hookResult = VISE_OK; static void realEnd(void*) { ++ends; }
static double view[12] = {.5, 0, 0, .5, 0, .25, 0, .5, 0, 0, 0, 1};  // from the table, in metres, to the screen
struct V2 { float x, y; };
static bool noClimb = false; static int climbCalls = 0;
static int cam = 0, made = 0, gone = 0, rendering = 0; static float camAt[3], camRot[3], camFov, camClip, gameCam[3], gameRot[3]; static bool refuseCam = false, noCam = false; static int menuOpen = 0; static bool noFocus = false; static uint32_t build = game::kTimestamp;
static float fl(uint64_t v) { float f; memcpy(&f, &v, 4); return f; }
static uint64_t pair(float a, float b) { float f[2] = {a, b}; uint64_t v; memcpy(&v, f, 8); return v; }
static vise_status_t VISE_CALL invoke(void*, uint64_t h, vise_native_ctx_v1* c) {
    auto* a = c->args; auto* r = c->returns; const auto n = [&](unsigned k) { if (c->arg_count != k) { ++g_errors; printf("%u arguments in %llX\n", c->arg_count, static_cast<unsigned long long>(h)); } }; const auto mine = [&] { if (a[0] != 77) ++g_errors; };
    switch (h) {
    case 0xCA54: n(2); if (a[0] != game::WALLET) ++g_errors; if (walletBusy) { r[0] = ~0ull; return VISE_OK; } cash = std::max<int64_t>(0, cash + int64_t(a[1])); r[0] = uint64_t(cash); return VISE_OK;
    case game::PLAYER_PED_ID: r[0] = PED_A; r[1] = PED_B; return VISE_OK; case game::DOES_ENTITY_EXIST: n(2); r[0] = 1; return VISE_OK;
    case 0x6F9A64F38E2B40A7: case 0x20D007B80AB8D37F: case 0xAD6886E212DF34E0: case 0x7030AF245D52AA90: case 0x7D0DA88AD501AD08: r[0] = 0; return VISE_OK;  // loading, faded out, switching, phone: no
    case game::GET_PED_CONFIG_FLAG: n(3); if (a[2] != 528) ++g_errors; r[0] = noClimb; return VISE_OK; case game::SET_PED_CONFIG_FLAG: n(4); if (a[0] != PED_A || a[1] != PED_B || a[2] != 528) ++g_errors; noClimb = a[3] != 0; ++climbCalls; return VISE_OK;
    case 0x397CA033246E825A: r[0] = g_language; return VISE_OK; case 0x582C0998B0981713: r[0] = 1; return VISE_OK;
    case game::GET_ENTITY_COORDS: n(3); if (a[0] != PED_A || a[1] != PED_B) ++g_errors; r[0] = pair(g_ped[0], g_ped[1]); return VISE_OK;
    case game::WORLD_TO_SCREEN: { n(4); const double q[4] = {fl(a[0] >> 32) + 5277., -(fl(a[0]) + 2251.), fl(a[1]) - double(3.7f), 1}; if (q[2] < -.01 || q[2] > 1.1) ++g_errors; double v[3] = {}; for (int i = 0; i < 12; ++i) v[i / 4] += view[i] * q[i % 4];
        const float x = float(v[0] / v[2]), y = float(v[1] / v[2]); const bool in = v[2] > 0 && x >= 0 && x <= 1 && y >= 0 && y <= 1; *(float*)a[2] = in ? x : -1; *(float*)a[3] = in ? y : -1; r[0] = in; return VISE_OK; }
    case game::CREATE_CAM: n(8); if (refuseCam) return VISE_ERR_UNAVAILABLE; if (noCam) { r[0] = 0; return VISE_OK; } if (a[0] != 0x19286A9 || a[6] != 1 || a[7] != 2) ++g_errors; camAt[0] = fl(a[1]); camAt[1] = fl(a[1] >> 32); camAt[2] = fl(a[2]); camRot[0] = fl(a[3]); camRot[2] = fl(a[4]); camFov = fl(a[5]); r[0] = cam = 77; ++made; return VISE_OK;
    case game::DOES_CAM_EXIST: n(1); r[0] = cam && a[0] == 77; return VISE_OK; case game::SET_CAM_ACTIVE: n(2); mine(); return VISE_OK; case game::RENDER_SCRIPT_CAMS: n(6); rendering = int(a[0]); return VISE_OK; case game::DESTROY_CAM: n(2); mine(); cam = 0; ++gone; return VISE_OK;
    case game::SET_CAM_COORD: n(4); mine(); camAt[0] = fl(a[1]); camAt[1] = fl(a[1] >> 32); camAt[2] = fl(a[2]); return VISE_OK; case game::SET_CAM_ROT: n(5); mine(); if (a[3] != 2) ++g_errors; camRot[0] = fl(a[1]); camRot[2] = fl(a[2]); return VISE_OK;
    case game::SET_CAM_FOV: n(2); mine(); camFov = fl(a[1]); return VISE_OK; case game::SET_CAM_NEAR_CLIP: n(2); mine(); camClip = fl(a[1]); return VISE_OK;
    case game::GET_FINAL_CAM_COORD: n(0); r[0] = pair(gameCam[0], gameCam[1]); r[1] = pair(gameCam[2], 0); return VISE_OK; case game::GET_FINAL_CAM_ROT: n(1); r[0] = pair(gameRot[0], 0); r[1] = pair(gameRot[2], 0); return VISE_OK; case game::GET_FINAL_CAM_FOV: n(0); r[0] = pair(55, 0); return VISE_OK;
    }
    ++g_errors; printf("unknown native %llX\n", static_cast<unsigned long long>(h)); return VISE_ERR_NOT_FOUND;
}
static void put(int i, float x, float y, bool there = true) { const float p[3] = {x, y, there ? 0.f : -.17f}; memcpy(sim + game::BALL + i * game::BALL_STEP, p, 12); }
static bool sunk(int i) { return (sim[game::BALL + i * game::BALL_STEP + 11] & 0x80) != 0; }
static void clock(int32_t v) { memcpy(sim + game::SHOT_CLOCK, &v, 4); }
static void cue(bool v) { sim[game::CUE_IN_HAND] = v; }
static void heading(float v) { memcpy(sim + game::CUE_HEADING, &v, 4); }
static void rack() { int b = 1; for (int l = 0; l < 5; ++l) for (int k = 0; k <= l; ++k) put(b++, (k - l / 2.f) * .0575f, .6f + l * .05f); put(0, 0, -.65f); clock(-1); }
static void makeGame() {
    gb = (uint8_t*)VirtualAlloc(nullptr, 0x0ABD0000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); sim = (uint8_t*)calloc(1, 0xBD200); heapOld = (uint8_t*)VirtualAlloc(nullptr, game::HEAP_MAX, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); heapNew = (uint8_t*)VirtualAlloc(nullptr, 0x100000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    static const uint8_t* v[1]; static struct { const uint8_t** v; uint16_t n; } l; v[0] = sim; l = {v, 1}; const void* p = &l; memcpy(gb + game::kTables, &p, 8); memcpy(gb + game::kHeapNew, &heapNew, 8); memcpy(gb + game::kHeapOld, &heapOld, 8); const uint64_t n = 0x100000; memcpy(gb + game::kHeapSize, &n, 8);
    const float e[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, -2251, -5277, 3.7f, 0}; memcpy(sim + game::AXES, e, 64);  // turned 90 degrees and far from the origin
    int k = 0; for (float x : {.65f, -.65f}) for (float y : {1.26f, 0.f, -1.26f}) { const float c[2] = {y == 0 ? x * 1.03f : x, y}; memcpy(sim + game::POCKET + k++ * game::POCKET_STEP, c, 8); }
    for (int i = 0; i < 16; ++i) put(i, 0, 0, false); sim[game::AIMING] = 1; clock(-1);
}
// ---- VISE: one for each plugin ----
struct Mod { std::wstring file; HMODULE dll = nullptr; vise_host_api_v1 host{}; vise_tick_fn tick = nullptr; void* user = nullptr; std::vector<vise_hud_fn> huds; vise_pause_entry_desc_v1 entry{}; std::string label; bool hasEntry = false; int active = 0; };
static std::vector<std::unique_ptr<Mod>> g_mods; static Mod& M(void* c) { return *static_cast<Mod*>(c); } static bool is(vise_str_view_t s, const char* t) { return std::string(s.data, s.len) == t; }
static bool isPool(const Mod& m) { return m.file.find(MOD_WIDE(MOD_FILE)) != std::wstring::npos; }
static std::set<std::string> g_taken; static bool g_full = false;  // names other mods already have in the menu; no free row
static void setUp(Mod& m) {
    auto& h = m.host; h.size = sizeof h; h.abi_major = VISE_ABI_MAJOR; h.abi_minor = VISE_ABI_MINOR; h.ctx = &m; h.log = [](void*, vise_log_level_t, vise_str_view_t) {};
    h.register_tick = [](void* c, vise_tick_fn f, void* u, vise_handle_t*) -> vise_status_t { M(c).tick = f; M(c).user = u; return VISE_OK; }; h.unregister_tick = [](void* c, vise_handle_t) -> vise_status_t { M(c).tick = nullptr; return VISE_OK; };
    h.query_capability = [](void*, vise_str_view_t n, int32_t* o) -> vise_status_t { *o = is(n, "natives") || is(n, "pause_menu") || is(n, "hooks"); return VISE_OK; };
    h.invoke_native = [](void* c, uint64_t n, vise_native_ctx_v1* x) -> vise_status_t { if (isPool(M(c))) return invoke(c, n, x); x->returns[0] = n == 0x397CA033246E825A ? g_language : n == 0x582C0998B0981713 ? 1 : 0; return VISE_OK; };
    h.is_menu_open = [](void*, int32_t* o) -> vise_status_t { *o = menuOpen; return VISE_OK; };
    h.target_image = [](void* c, vise_target_image_info_v1* i) -> vise_status_t { i->coff_timestamp = isPool(M(c)) ? build : 1; i->base_address = uint64_t(gb); return VISE_OK; };
    h.register_hud = [](void* c, vise_hud_fn f, void*, vise_handle_t* o) -> vise_status_t { M(c).huds.push_back(f); memset(o, 0, sizeof *o); return VISE_OK; }; h.unregister_hud = [](void* c, vise_handle_t) -> vise_status_t { M(c).huds.clear(); return VISE_OK; };
    h.register_pause_entry = [](void* c, const vise_pause_entry_desc_v1* d, vise_handle_t*) -> vise_status_t { const std::string name(d->label.data, d->label.len); if (g_taken.count(name)) return VISE_ERR_ALREADY_REGISTERED; if (g_full && d->flags) return VISE_ERR_OUT_OF_MEMORY; M(c).entry = *d; M(c).label = name; M(c).hasEntry = true; return VISE_OK; }; h.unregister_pause_entry = [](void* c, vise_handle_t) -> vise_status_t { M(c).hasEntry = false; return VISE_OK; };
    h.set_pause_page_active = [](void* c, vise_handle_t, int32_t a) -> vise_status_t { M(c).active = a; return VISE_OK; }; h.return_to_pause_entry = [](void* c, vise_handle_t) -> vise_status_t { M(c).active = 0; return VISE_OK; };
    h.resolve_native_name = [](void*, vise_str_view_t s, uint64_t* o) -> vise_status_t { if (!is(s, "VISE::_ADD_CASH")) return VISE_ERR_NOT_FOUND; *o = 0xCA54; return VISE_OK; };
    h.register_hook = [](void*, const vise_hook_desc_v1* d, vise_handle_t*) -> vise_status_t { if (d->target_rva != game::kGameEnded || d->size != sizeof *d || d->expected_len != 13) return VISE_ERR_NOT_FOUND; if (hookResult != VISE_OK) return vise_status_t(hookResult); endHook = d->detour; *d->original = (void*)realEnd; return VISE_OK; };
    h.unregister_hook = [](void*, vise_handle_t) -> vise_status_t { endHook = nullptr; return VISE_OK; };
}
static int g_keyDown = 0;
static void patch(HMODULE dll) {  // our window is in front, no key is down, Windows is in Portuguese
    auto* b = (uint8_t*)dll; auto* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew); auto* d = (IMAGE_IMPORT_DESCRIPTOR*)(b + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; d->Name; ++d) { auto* o = (IMAGE_THUNK_DATA*)(b + d->OriginalFirstThunk); auto* f = (IMAGE_THUNK_DATA*)(b + d->FirstThunk);
        for (; o->u1.AddressOfData; ++o, ++f) { if (o->u1.Ordinal >> 63) continue; const char* n = ((IMAGE_IMPORT_BY_NAME*)(b + o->u1.AddressOfData))->Name; void* r = nullptr;
            if (!strcmp(n, "GetWindowThreadProcessId")) r = (void*)+[](HWND, DWORD* q) -> DWORD { *q = noFocus ? 4 : GetCurrentProcessId(); return 1; };
            if (!strcmp(n, "GetAsyncKeyState")) r = (void*)+[](int k) -> SHORT { return k && k == g_keyDown ? SHORT(0x8000) : 0; };
            if (!strcmp(n, "GetUserDefaultUILanguage")) r = (void*)+[]() -> LANGID { return 0x416; };
            if (r) { DWORD v; VirtualProtect(f, 8, PAGE_READWRITE, &v); f->u1.Function = (ULONGLONG)r; VirtualProtect(f, 8, v, &v); } } }
}
static Mod* load(const std::wstring& file) {
    auto m = std::make_unique<Mod>(); m->file = file; setUp(*m); m->dll = LoadLibraryW((g_dir + file).c_str()); if (!m->dll) { ok("the plugin loads", false); exit(1); }
    patch(m->dll); vise_plugin_info_v1 i{}; if (((vise_plugin_entry_fn)GetProcAddress(m->dll, "vise_plugin_init"))(&m->host, &i) != VISE_OK) ok("the plugin starts", false);
    g_mods.push_back(std::move(m)); return g_mods.back().get();
}
static void drop(Mod* m) { ((vise_plugin_shutdown_fn)GetProcAddress(m->dll, "vise_plugin_shutdown"))(&m->host); FreeLibrary(m->dll); g_mods.erase(std::find_if(g_mods.begin(), g_mods.end(), [&](auto& x) { return x.get() == m; })); }
// ---- the screen ----
struct Img { int w, h; std::vector<uint8_t> px; }; struct Shown { uint32_t id; float x, y, w, h; }; struct Ln { float x1, y1, x2, y2, a, width, last; };
static std::map<uint32_t, Img> g_img; static uint32_t g_next = 1; static int g_sent = 0; static std::vector<Shown> g_shown; static std::vector<Ln> g_lines, g_pieces, g_mark; static float g_dot = 0; static vise_draw_api_v1 g_draw;
static void screen(int w, int h) { g_draw.viewport_width = float(w); g_draw.viewport_height = float(h); }
static float g_dotA = 0, g_dotX = 0, g_dotY = 0;
static void marks() {  // the mark lying on the cloth is made of pieces too: exactly level, or else much stronger than the stripe
    if (g_pieces.empty() || g_dot > 0) return; const bool level = g_pieces[0].y1 == g_pieces[0].y2; const float limit = level ? g_pieces[0].a * 1.5f : 0; const auto mark = [&](const Ln& p) { return p.a >= limit && (level || p.y1 == p.y2); }; float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; std::vector<Ln> rest;
    for (auto& p : g_pieces) { if (!mark(p)) { rest.push_back(p); continue; } const bool flat = std::fabs(p.x2 - p.x1) > std::fabs(p.y2 - p.y1); const float w = p.width / 2; x0 = std::min({x0, p.x1 - (flat ? 0 : w), p.x2}); x1 = std::max({x1, p.x1 + (flat ? 0 : w), p.x2}); y0 = std::min({y0, p.y1 - (flat ? w : 0), p.y2}); y1 = std::max({y1, p.y1 + (flat ? w : 0), p.y2}); g_dotA = p.a; }
    if (rest.size() == g_pieces.size()) return; g_mark.clear(); for (auto& p : g_pieces) if (mark(p)) g_mark.push_back(p); g_pieces = rest; g_dot = std::max(x1 - x0, y1 - y0); g_dotX = (x0 + x1) / 2; g_dotY = (y0 + y1) / 2;
}
static void joined() {  // the pieces of each stripe as a single line; a: strength at its start, last: at its end
    g_lines.clear(); float ux = 0, uy = 0;
    for (auto& p : g_pieces) {
        const float n = std::hypot(p.x2 - p.x1, p.y2 - p.y1), x = (p.x2 - p.x1) / n, y = (p.y2 - p.y1) / n;
        if (g_lines.empty() || x * ux + y * uy < .97f) { g_lines.push_back(p); ux = x; uy = y; } else { auto& l = g_lines.back(); l.x2 = p.x2; l.y2 = p.y2; l.width = std::max(l.width, p.width); l.last = p.last; }
    }
}
static void look() { g_shown.clear(); g_pieces.clear(); g_mark.clear(); g_dot = g_dotA = 0; for (auto& m : g_mods) for (size_t i = 0; i < m->huds.size(); ++i) m->huds[i](nullptr, &g_draw); marks(); joined(); }
static void saveTga(const std::string& name, int w, int h, const std::vector<uint8_t>& px) {
    if (g_pictures.empty()) return; FILE* f = _wfopen((g_pictures + L"\\" + std::wstring(name.begin(), name.end()) + L".tga").c_str(), L"wb"); if (!f) return;
    uint8_t t[18] = {}; t[2] = 2; t[12] = uint8_t(w); t[13] = uint8_t(w >> 8); t[14] = uint8_t(h); t[15] = uint8_t(h >> 8); t[16] = 32; t[17] = 0x28; fwrite(t, 1, 18, f); std::vector<uint8_t> o = px; for (size_t i = 0; i < o.size(); i += 4) std::swap(o[i], o[i + 2]); fwrite(o.data(), 1, o.size(), f); fclose(f);
}
static void wholeScreen(const std::string& name) {  // everything that was drawn, on a transparent screen
    if (g_pictures.empty()) return; const int W = int(g_draw.viewport_width), H = int(g_draw.viewport_height); std::vector<uint8_t> o(size_t(W) * H * 4);
    for (auto& s : g_shown) { const Img& i = g_img[s.id]; for (int y = std::max(0, int(s.y)); y < std::min(H, int(s.y + s.h)); ++y) for (int x = std::max(0, int(s.x)); x < std::min(W, int(s.x + s.w)); ++x) { const float fx = std::max(0.f, (x + .5f - s.x) * i.w / s.w - .5f), fy = std::max(0.f, (y + .5f - s.y) * i.h / s.h - .5f); const int x0 = int(fx), y0 = int(fy), x1 = std::min(i.w - 1, x0 + 1), y1 = std::min(i.h - 1, y0 + 1); float c[4]; for (int k = 0; k < 4; ++k) { const auto p = [&](int a, int b) { return float(i.px[(size_t(b) * i.w + a) * 4 + k]); }; const float u = fx - x0, v = fy - y0; c[k] = (p(x0, y0) * (1 - u) + p(x1, y0) * u) * (1 - v) + (p(x0, y1) * (1 - u) + p(x1, y1) * u) * v; }
        uint8_t* const q = &o[(size_t(y) * W + x) * 4]; const float n = c[3] / 255, m = q[3] / 255.f * (1 - n), all = n + m; for (int k = 0; k < 3 && all > 0; ++k) q[k] = uint8_t((c[k] * n + q[k] * m) / all + .5f); q[3] = uint8_t(all * 255 + .5f); } }
    saveTga(name, W, H, o);
}
// ---- the player ----
static void (*g_press)(WORD); static void (*g_trigger)(int); static void (*g_unplug)(int); static int (*g_mask)();
static void run(double s) { for (int i = 0, n = int(std::lround(s * 50)); i < n; ++i) for (size_t k = 0; k < g_mods.size(); ++k) if (g_mods[k]->tick) g_mods[k]->tick(g_mods[k]->user, .02); }
static void tap(int b) { look(); run(.06); g_press(WORD(b)); run(.1); g_press(0); run(.4); }
static void quick(int b) { g_press(WORD(b)); run(.1); g_press(0); run(.1); }
static const hm_section_v1* section() {
    static hm_registry_v1* r = nullptr; wchar_t name[80]; swprintf_s(name, L"Local\\HotlineMods.SharedMenu.1.%lu", GetCurrentProcessId()); const HANDLE m = OpenFileMappingW(FILE_MAP_READ, FALSE, name); if (!m) return nullptr;
    if (auto* b = (uint64_t*)MapViewOfFile(m, FILE_MAP_READ, 0, 0, 16)) { r = (hm_registry_v1*)b[1]; UnmapViewOfFile(b); } CloseHandle(m); for (auto& s : r->slot) if (s.used && !strcmp(s.id, MOD_ID)) return s.section; return nullptr;
}
static void setTo(int i, int v) { if (auto* s = section()) s->set(s->user, i, v); } static int valueOf(int i) { auto* s = section(); return s ? s->get(s->user, i) : -999; }
static std::string readFile(const wchar_t* ext) { std::string s; if (FILE* f = _wfopen((g_dir + MOD_WIDE(MOD_FILE) + ext).c_str(), L"rb")) { char b[4096]; while (const size_t k = fread(b, 1, sizeof b, f)) s.append(b, k); fclose(f); } return s; }
static int logged(const char* t) { size_t last = ~size_t(0); std::string s; for (int same = 0; same < 4;) { Sleep(30); s = readFile(L".log"); if (s.size() == last) ++same; else { last = s.size(); same = 0; } } int n = 0; for (size_t i = 0; (i = s.find(t, i)) != std::string::npos; ++i) ++n; return n; }  // written by another thread: wait until it stops growing
static void iniFile(const char* t) { if (FILE* f = _wfopen((g_dir + MOD_WIDE(MOD_FILE) L".ini").c_str(), L"wb")) { fputs(t, f); fclose(f); } }
static int iniInt(const wchar_t* s, const wchar_t* k) { Sleep(60); return int(GetPrivateProfileIntW(s, k, -1, (g_dir + MOD_WIDE(MOD_FILE) L".ini").c_str())); }
static void gameSays(bool won) { if (!endHook) return; static uint64_t a[5]; a[1] = won; const uint64_t* c[3] = {a, nullptr, nullptr}; ((void (*)(void*))endHook)(c); }
static int kind() { look(); for (auto& s : g_shown) { const Img& i = g_img[s.id]; const float r = float(i.h) / i.w; if (std::fabs(r - 235.f / 580) < .004f) return card::RESULT; if (std::fabs(r - 262.f / 420) < .004f) return card::SCORE; } return 0; }  // the shape tells which card it is
static float g_roll = 0; static int32_t g_t = 0;
static void shot(std::initializer_list<int> down, bool mine) { if (g_roll > .2f) g_roll = 0; cue(mine); run(.6); cue(false); clock(g_t = 0); for (int i = 0; i < 20; ++i) { put(0, .1f + (g_roll += .001f), -.3f); put(15, .3f + g_roll, .1f, !sunk(15)); clock(++g_t); run(.1); if (i == 10) for (int b : down) put(b, 0, 0, false); } run(1); }
static void sit(int stake, double before = 130) { cue(false); rack(); run(before); cash -= stake; run(1); cue(true); run(1); }

static const double kFlat[12] = {.5, 0, 0, .5, 0, .25, 0, .5, 0, 0, 0, 1};
struct Cam { double c[3], f[3], r[3], u[3], q; } g_cam;  // where it is (the height over the centre of the balls), forward, right, up
static void put3(double x, double y, double z, double hx, double hy, double pitch, double fov) {  // hx, hy: where it points on the table
    const double cp = std::cos(pitch), sp = std::sin(pitch); g_cam = {{x, y, z}, {hx * cp, hy * cp, sp}, {hy, -hx, 0}, {-hx * sp, -hy * sp, cp}, 1 / std::tan(fov * .00872664626)};
    for (int row = 0; row < 3; ++row) { double at = 0; for (int k = 0; k < 3; ++k) { const double x_ = .5 * g_cam.q * 1440 / 3440 * g_cam.r[k], y_ = -.5 * g_cam.q * g_cam.u[k], w_ = g_cam.f[k]; view[row * 4 + k] = row == 0 ? .5 * w_ + x_ : row == 1 ? .5 * w_ + y_ : w_; at += view[row * 4 + k] * g_cam.c[k]; } view[row * 4 + 3] = -at; }
}
enum { CUE, HIGH, TOP };  // the game's: 0.31 m behind, 0.15 m up, -17.2 degrees, lens 56.3; ours: 40 cm higher; and above the table
static void camera_(int cam, V2 ball, double dx, double dy) { if (cam == TOP) return put3(0, 0, 2.25, -1, 0, -1.5707963, 48); if (cam == CUE) return put3(ball.x - dx * .31, ball.y - dy * .31, .15, dx, dy, -17.2 / 57.29578, 56.3); put3(ball.x - dx * .31, ball.y - dy * .31, .55, dx, dy, -std::atan2(.55, .31 + .1746), 56.3); }
static void aim(V2 cueBall, V2 target) { put(0, cueBall.x, cueBall.y); heading(std::atan2(cueBall.y - target.y, cueBall.x - target.x) * 57.29578f); }
static int covered(float x, float y) {  // how many pieces cover a point of the screen
    int n = 0; for (auto& p : g_pieces) { const float l = std::hypot(p.x2 - p.x1, p.y2 - p.y1), ux = (p.x2 - p.x1) / l, uy = (p.y2 - p.y1) / l, t = (x - p.x1) * ux + (y - p.y1) * uy, s = (y - p.y1) * ux - (x - p.x1) * uy; n += t > .02f && t < l - .02f && std::fabs(s) < p.width / 2 - .02f; } return n;
}
static void lineFile(const char* name) {
    if (g_pictures.empty()) return;
    FILE* f = _wfopen((g_pictures + L"/line-" + std::wstring(name, name + strlen(name)) + L".txt").c_str(), L"wb"); if (!f) return;
    fprintf(f, "v"); for (double v : view) fprintf(f, " %.9g", v); fprintf(f, "\n"); for (int i = 0; i < 16; ++i) if (!sunk(i)) { float p[2]; memcpy(p, sim + game::BALL + i * game::BALL_STEP, 8); fprintf(f, "b %d %.6f %.6f\n", i, p[0], p[1]); }
    for (auto* v : {&g_pieces, &g_mark}) for (auto& p : *v) fprintf(f, "l %.6f %.6f %.6f %.6f %.6f %.6f\n", p.x1, p.y1, p.x2, p.y2, p.a, p.width); if (g_dot > 0 && g_mark.empty()) fprintf(f, "d %.4f %.4f %.4f %.5f\n", g_dotX, g_dotY, g_dot, g_dotA); fclose(f);
}
// The same picture worked out in the other direction, from each point of the screen to the table: what the stripe should be there. -1: too thin to tell
static double wanted(double x, double y, V2 a, double dx, double dy, double L, bool hits, bool above) {
    double r[3]; const double X = (2 * x / 3440 - 1) * 3440 / 1440 / g_cam.q, Y = (1 - 2 * y / 1440) / g_cam.q; for (int k = 0; k < 3; ++k) r[k] = g_cam.f[k] + X * g_cam.r[k] + Y * g_cam.u[k];
    const double z = above ? 0 : -.0355 + .001; if (r[2] > -1e-6) return 0; const double far_ = (z - g_cam.c[2]) / r[2], px = g_cam.c[0] + r[0] * far_ - a.x, py = g_cam.c[1] + r[1] * far_ - a.y, t = px * dx + py * dy, l = py * dx - px * dy;
    if (t < (above ? .0355 : 0) || t > L || std::fabs(l) > .0355 / 2) return 0;
    for (int i = 0; i < 16; ++i) if (!sunk(i)) { float b[2]; memcpy(b, sim + game::BALL + i * game::BALL_STEP, 8); const double o[3] = {b[0] - g_cam.c[0], b[1] - g_cam.c[1], -g_cam.c[2]}; const double rr = r[0] * r[0] + r[1] * r[1] + r[2] * r[2], k = (o[0] * r[0] + o[1] * r[1] + o[2] * r[2]) / rr; if (o[0] * o[0] + o[1] * o[1] + o[2] * o[2] - k * k * rr < .0355 * .0355 && k > 0) return 0; }
    const double run = L - .0355, firm = above ? 0 : std::max(.5, std::min(.7, .15 / run)), s = std::clamp(((t - .0355) / run - firm) / (1 - firm), 0., 1.); return .24 * (hits ? 1 : (1 - s) * (1 - s));
}
static float g_worstX, g_worstY, g_worstW;
static float worst(V2 a, double dx, double dy, double L, bool hits, bool above, int& points) {  // the largest difference, away from the edges
    constexpr double SX = 4.7, SY = 3.9; constexpr int NX = int(3440 / SX), NY = int(1440 / SY); static std::vector<float> got; got.assign(size_t(NX) * NY, 0.f);
    for (auto& p : g_pieces) {
        const double l = std::hypot(p.x2 - p.x1, p.y2 - p.y1), ux = (p.x2 - p.x1) / l, uy = (p.y2 - p.y1) / l, w = p.width / 2; const auto at = [](double v, double s, int n) { return int(std::clamp(v / s, 0., double(n))); };
        for (int j = at(std::min(p.y1, p.y2) - w - SY, SY, NY), je = at(std::max(p.y1, p.y2) + w + SY, SY, NY); j < je; ++j) for (int i = at(std::min(p.x1, p.x2) - w - SX, SX, NX), ie = at(std::max(p.x1, p.x2) + w + SX, SX, NX); i < ie; ++i) { const double x = i * SX + 1, y = j * SY + 1, t = (x - p.x1) * ux + (y - p.y1) * uy, s = (y - p.y1) * ux - (x - p.x1) * uy; if (t >= 0 && t < l) got[size_t(j) * NX + i] += p.a * float(std::clamp(w - std::fabs(s) + .5, 0., 1.)); }
    }
    float r = 0; points = 0; for (int j = 0; j < NY; ++j) for (int i = 0; i < NX; ++i) {
        const double x = i * SX + 1, y = j * SY + 1, w = wanted(x, y, a, dx, dy, L, hits, above); double lo = w, hi = w; const float g = got[size_t(j) * NX + i]; if (w == 0 && g == 0) continue;
        for (auto& e : {V2{2.5f, 0}, V2{-2.5f, 0}, V2{0, 2.5f}, V2{0, -2.5f}, V2{2, 2}, V2{-2, 2}, V2{2, -2}, V2{-2, -2}, V2{.8f, .8f}, V2{-.8f, .8f}, V2{.8f, -.8f}, V2{-.8f, -.8f}}) { const double q = wanted(x + e.x, y + e.y, a, dx, dy, L, hits, above); lo = std::min(lo, q); hi = std::max(hi, q); }
        if (hi - lo > .03) continue; if (w > 0) ++points; if (const float d = float(std::fabs(g - w)); d > r) { r = d; g_worstX = float(x); g_worstY = float(y); g_worstW = float(w); }
    } return r;
}
static bool lonely(double X0, double Y0, double far_) { for (double y = Y0 - far_; y < Y0 + far_; y += .7) for (double x = X0 - far_; x < X0 + far_; x += .7) { const float X = float(x), Y = float(y); if (covered(X, Y) > 1 && covered(X + .6f, Y) > 1 && covered(X - .6f, Y) > 1 && covered(X, Y + .6f) > 1 && covered(X, Y - .6f) > 1) return false; } return true; }  // half a pixel does not show
static void other(V2 b, double dx, double dy, double cut) {  // the target at b goes along dx, dy; the cue ball comes in turned by "cut" degrees
    const double c = cut / 57.29578, ex = dx * std::cos(c) - dy * std::sin(c), ey = dx * std::sin(c) + dy * std::cos(c); const V2 touch{float(b.x - dx * .071), float(b.y - dy * .071)}; aim({float(touch.x - ex * .3), float(touch.y - ey * .3)}, touch); put(3, b.x, b.y);
}
static void fading() {
    using namespace settings; const char* const cams[] = {"cue", "high", "top"}; const auto none = [] { for (int i = 0; i < 16; ++i) put(i, 0, 0, false); }; const auto see = [] { run(.04); look(); }; none(); cue(true); screen(3440, 1440); setTo(SCORE, 0);
    const auto smooth = [](bool gone) { std::vector<float> a; for (auto& p : g_pieces) a.push_back(p.a); std::sort(a.begin(), a.end()); bool r = a.size() > 8; float most = 0; for (size_t i = 1; i < a.size(); ++i) most = std::max(most, a[i] - a[i - 1]); r &= most < 3.2f / 255; if (!r || a[0] >= 1.1f / 255) printf("  %d pieces, step %.2f, last %.2f\n", int(a.size()), most * 255, a.empty() ? 0 : a[0] * 255); return r && (!gone || a[0] < 1.1f / 255); };  // every shade in between is there
    const auto above = [&](bool on_) { static bool now = false; if (now == on_) return; g_trigger(255); run(.5); quick(core::X); run(.5); if (!on_) { g_trigger(0); run(.5); } now = on_; };
    // every point of the screen against the arithmetic done the other way round
    for (int cam = 0; cam < 3; ++cam) {
        bool same = true, fades = true, firm = true; int least = 1 << 30; float all = 0; above(cam == TOP); setTo(LINE_AFTER, 0);
        for (int cm : {20, 40, 60, 100}) for (double cut : {0., 25., -55., 78.}) for (int hits = 0; hits < 2; ++hits) {
            none(); const V2 b{.05f, -.3f}; const double c = cut / 57.29578, dx = std::sin(c) * -1, dy = std::cos(c); other(b, dx, dy, -cut); float me[2]; memcpy(me, sim + game::BALL, 8); put(6, .2f, -.12f); put(7, -.16f, -.22f); setTo(LINE_LENGTH, cm); double L = cm / 100.;
            if (hits) { L = std::min(.2, L - .05); if (L < .16) continue; put(6, 0, 0, false); put(7, 0, 0, false); put(5, float(b.x + dx * (L + .071)), float(b.y + dy * (L + .071))); setTo(LINE_LENGTH, 260); }
            else { double t = 1e9; for (int i = 6; i < 8; ++i) { float p[2]; memcpy(p, sim + game::BALL + i * game::BALL_STEP, 8); const double x = p[0] - b.x, y = p[1] - b.y, k = x * dx + y * dy, q = x * x + y * y - k * k; if (k > 0 && q < .071 * .071) t = 0; } if (t == 0) { put(6, 0, 0, false); put(7, 0, 0, false); } if (std::fabs(b.x + dx * L) > .57) continue; }
            camera_(cam, {me[0], me[1]}, 0, 1); see(); int n; const float w = worst(b, dx, dy, L, hits != 0, cam == TOP, n); all = std::max(all, w); if (!(cam == CUE && cut == 0)) least = std::min(least, n); if (w > .02f) { same = false; printf("  %s, %d cm, %.0f degrees, %d: %.3f at %.0f %.0f, wanted %.3f; line %.0f %.0f to %.0f %.0f, %d\n", cams[cam], cm, cut, hits, w, g_worstX, g_worstY, g_worstW, g_pieces.empty() ? 0 : g_pieces[0].x1, g_pieces.empty() ? 0 : g_pieces[0].y1, g_pieces.empty() ? 0 : g_pieces.back().x2, g_pieces.empty() ? 0 : g_pieces.back().y2, int(g_pieces.size())); lineFile(("bad-" + std::to_string(cam) + "-" + std::to_string(cm) + "-" + std::to_string(int(cut)) + "-" + std::to_string(hits)).c_str()); }
            if (!hits) fades &= ((cam == CUE && cut == 0) || smooth(true)) && g_dot == 0; else firm &= std::fabs(g_pieces.front().a - .24f) < .001f;
        }
        printf("  %s: largest difference %.4f, at least %d points\n", cams[cam], all, least); const std::string n = std::string(cams[cam]) + " camera: "; ok(n + "on the cloth, as wide as it should be, behind the balls", same && least > 20); ok(n + "hits nothing: fades without steps to nothing, no mark", fades); ok(n + "hits a ball: firm", firm);
    }
    // from above it looks as it did before: at the height of the centres, half a ball wide, fading all the way
    none(); setTo(LINE_AFTER, 1); setTo(LINE_LENGTH, 260); { put(3, .25f, .1f); aim({.25f, -.3f}, {.25f, .1f}); camera_(TOP, {}, 0, 1); see(); const double s = 720 / std::tan(24 / 57.29578) / 2.25; ok("from above: the place and the width of before", !g_lines.empty() && std::fabs(g_lines[0].width - .0355 * s) < .3 && std::fabs(g_lines[0].x1 - (1720 + .1355 * s)) < 1.5 && std::fabs(g_lines[0].y1 - (720 + .25 * s)) < 1 && std::fabs(g_dot - .0355 * s) < .5 && std::fabs(g_dotX - (1720 + 1.2 * s)) < 1); }
    { setTo(LINE_AFTER, 0); setTo(LINE_LENGTH, 60); none(); other({.1f, -.2f}, -.95, .312, -72); { float me[2]; memcpy(me, sim + game::BALL, 8); camera_(HIGH, {me[0], me[1]}, 0, 1); } above(false); see(); double was = -1, jump = 0; const auto part = [] { double r = 0; for (auto& p : g_pieces) r += p.a * std::hypot(p.x2 - p.x1, p.y2 - p.y1) * p.width; return r; }; const double first = part(); g_trigger(255); run(.5); g_press(WORD(core::X)); for (int i = 0; i < 40; ++i) { run(.02); g_press(0); look(); const double p = part(); if (was >= 0) jump = std::max(jump, std::fabs(p - was) / first); was = p; } printf("  changing camera: largest step %.3f, from 1 to %.2f\n", jump, was / first); ok("changing camera: little by little", jump < .08 && was / first < .8); quick(core::X); run(.6); g_trigger(0); run(.5); }
    // off the screen
    none(); setTo(LINE_AFTER, 0); setTo(LINE_LENGTH, 100); { const V2 b{.45f, -.2f}; other(b, -.98, .199, -78); float me[2]; memcpy(me, sim + game::BALL, 8); camera_(CUE, {me[0] + .2f, me[1]}, 0, 1); see(); bool out = false, in = false; for (auto& p : g_pieces) { out |= p.x2 < 0 || p.x2 > 3440; in |= p.x1 > 0 && p.x1 < 3440; } int n; const float w = worst(b, -.98, .199, 1, false, false, n); printf("  off the screen: %d points, %.4f\n", n, w); ok("the end is off the screen: the rest is drawn", in && out && n > 50 && w < .012f); }
    { none(); put(0, .1f, .3f); put(3, .1f, .6f); aim({.1f, .3f}, {.1f, .6f}); setTo(LINE_AFTER, 1); setTo(LINE_LENGTH, 260); setTo(LINE_AFTER_LENGTH, 200); camera_(CUE, {.1f, .3f}, 0, 1); see(); bool good = !g_pieces.empty(); for (auto& p : g_pieces) good &= std::isfinite(p.x1 + p.y1 + p.x2 + p.y2 + p.width) && p.width < 3440; ok("coming back past the player: nothing breaks", good); setTo(LINE_AFTER_LENGTH, 60); }
    // near the chosen length, the cushion, and the corner
    { none(); put(3, 0, .5f); aim({0, .2f}, {0, .5f}); camera_(HIGH, {0, .2f}, 0, 1); setTo(LINE_AFTER, 0); float was = -1; double jump = 0; bool nothing = false, full = false; for (int cm = 60; cm <= 110; ++cm) { setTo(LINE_LENGTH, cm); see(); const float end = g_pieces.back().a; if (was >= 0) jump = std::max(jump, std::fabs(double(end) - was)); was = end; nothing |= end < .3f && g_dot == 0; full |= g_dot > 0 && std::fabs(g_dotA - .55f) < .001f; } printf("  largest change for 1 cm: %.3f\n", jump); ok("from fading to firm little by little", nothing && full && jump < .035); }
    { none(); put(3, .3f, .9f); aim({.3f - .35f * .3f, .9f - .36f * .3f}, {.3f, .9f}); setTo(LINE_AFTER, 1); setTo(LINE_LENGTH, 260); camera_(HIGH, {.2f, .8f}, .7, .714); see(); ok("reaches a pocket: firm, with the mark, nothing after", g_lines.size() >= 1 && g_dot > 0 && g_pieces[0].a > .235f); }
    bool alone = true, after = true; int most = 0;
    for (int cam = 0; cam < 3; ++cam) { above(cam == TOP); for (int k = cam == HIGH; k < 9; ++k) {
        none(); const float x = -.45f + k * .11f, y = cam == HIGH ? .5f : .1f; put(3, .25f, y); const double n = std::hypot(x - .25, 1.2 - y), dx = (x - .25) / n, dy = (1.2 - y) / n; const V2 me{float(.25 - dx * .3), float(y - dy * .3)}; camera_(cam, me, dx, dy); aim(me, {.25f, y}); see(); if (g_dot <= 0) { after = false; printf("  %s, %d: no mark\n", cams[cam], k); continue; }
        most = std::max(most, int(g_pieces.size())); alone &= lonely(g_dotX, g_dotY, 45); { float end = 1; for (auto& p : g_pieces) end = std::min(end, p.a); after &= end < 1.1f / 255; if (end >= 1.1f / 255) { printf("  %s, %d: ends at %.2f\n", cams[cam], k, end * 255); lineFile(("after-" + std::to_string(cam) + "-" + std::to_string(k)).c_str()); } }
    } }
    above(false); ok("after the cushion: fades to nothing, a single mark", after); ok("no piece ever covers another", alone);
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); for (int i = 0; i < 1000; ++i) look(); QueryPerformanceCounter(&t1); double us = double(t1.QuadPart - t0.QuadPart) * 1e3 / f.QuadPart; QueryPerformanceCounter(&t0); for (int i = 0; i < 1000; ++i) run(.02); QueryPerformanceCounter(&t1); const double tk = double(t1.QuadPart - t0.QuadPart) * 1e3 / f.QuadPart; printf("  at most %d pieces, %.0f microseconds to draw, %.0f in the tick\n", most, us, tk); ok("light", most < 2500 && us < 300 && tk < 300);
    // pictures. The balls of the photographs, taken with the same shot, from the cue and from above; and a made up table
    if (!g_pictures.empty()) {
        const double s = 720 / std::tan(24 / 57.29578) / 2.25; const float at[][3] = {{0, 956, 370}, {1, 929.5f, 620}, {3, 902, 306}, {4, 840, 361}, {14, 829, 514}, {7, 768, 586}, {10, 850, 584}, {13, 1066, 575}, {6, 1115, 790}, {11, 921, 837}, {12, 1442, 791}, {9, 1797, 659}, {8, 1395, 360}, {15, 1351, 277}};
        const float cue[][3] = {{12, -.9923f, .7690f}, {6, -.3615f, .8167f}, {13, -.2351f, .3895f}, {11, .0092f, .9405f}, {1, .0223f, .4925f}, {10, .1769f, .4320f}, {14, .2234f, .3047f}, {7, .3350f, .4434f}, {4, .2235f, .0047f}, {3, .1109f, -.1108f}};  // to the right of the cue ball and ahead of it, measured in each picture
        for (int cam : {CUE, TOP}) for (int cm : {20, 40, 60, 260}) { none(); for (auto& b : at) if (cam == TOP || !b[0]) put(int(b[0]), float((b[2] * 1.33540 - 720) / s), float((b[1] * 1.33540 - 1720) / s)); float me[2]; memcpy(me, sim + game::BALL, 8); V2 to{me[0] + 1, me[1]};
            if (cam == TOP) { float one[2]; memcpy(one, sim + game::BALL + game::BALL_STEP, 8); to = {one[0] - .071f * .625f, one[1] + .071f * .78f}; } else for (auto& b : cue) put(int(b[0]), me[0] + b[2], me[1] - b[1]);
            aim({me[0], me[1]}, to); camera_(cam, {me[0], me[1]}, 1, 0); above(cam == TOP); setTo(LINE_LENGTH, cm); setTo(LINE_AFTER, 1); see(); lineFile(("photo-" + std::string(cams[cam]) + "-" + std::to_string(cm)).c_str()); }
        const char* const ways[] = {"ahead", "side", "back"};
        for (int cam : {CUE, HIGH, TOP}) for (int cm : {20, 40, 60, 260}) for (int w = 0; w < 3; ++w) { none(); const V2 b = w == 2 ? V2{.1f, 1.1f} : V2{w ? .25f : .05f, -.2f}; const double c = (w == 0 ? 12 : w == 1 ? 72 : 6) / 57.29578; other(b, -std::sin(c), std::cos(c), w == 0 ? -12 : w == 1 ? -72 : -6); put(6, w == 2 ? .22f : -.02f, w == 2 ? .75f : .35f); put(7, -.3f, w == 2 ? .9f : .02f); put(4, .38f, w == 2 ? .95f : .25f); if (w == 0) put(6, -.18f, .1f); float me[2]; memcpy(me, sim + game::BALL, 8); camera_(cam, {me[0], me[1]}, 0, 1); above(cam == TOP); setTo(LINE_LENGTH, cm); see(); lineFile((std::string(cams[cam]) + "-" + ways[w] + "-" + std::to_string(cm)).c_str()); }
        above(false);
    }
    memcpy(view, kFlat, sizeof view); none(); screen(1000, 1000); setTo(LINE_LENGTH, 260); setTo(LINE_AFTER, 1); setTo(SCORE, 1);
}
static void lines() {
    puts("-- the line"); using namespace settings; for (int i = 0; i < 16; ++i) put(i, 0, 0, false); cue(true); screen(1000, 1000); setTo(LINE_AFTER, 0);
    put(0, 0, -.5f); put(3, 0, 0); heading(-90); run(.1); look(); ok("straight on: one stripe", g_lines.size() == 1); const auto len = [](const Ln& l) { return std::hypot((l.x2 - l.x1) * 2, (l.y2 - l.y1) * 4) / 1000; };
    ok("up to the cushion", !g_lines.empty() && std::fabs(len(g_lines[0]) - 1.1645f) < .01f && g_dot > 0); const float strong = g_lines.empty() ? 0 : g_lines[0].a, wide = g_lines.empty() ? 0 : g_lines[0].width; ok("as strong as the default says", std::fabs(strong - .24f) < .001f);
    setTo(LINE_LENGTH, 100); run(.1); look(); ok("the chosen length, without the end mark", g_lines.size() == 1 && len(g_lines[0]) > .85f && len(g_lines[0]) < .9645f && g_dot == 0); setTo(LINE_WIDTH, 200); setTo(LINE_CLEAR, 50); run(.1); look(); ok("width and transparency", g_lines.size() == 1 && std::fabs(g_lines[0].width - 2 * wide) < .1f && std::fabs(g_lines[0].a - .5f) < .004f);
    setTo(LINE_WIDTH, 100); setTo(LINE_CLEAR, 76); setTo(LINE_LENGTH, 260); setTo(LINE_AFTER, 1); put(0, 0, .5f); put(3, .2f, .52f); heading(-174); run(.1); look(); printf("  %d %.3f %.3f %.3f\n", int(g_lines.size()), g_lines[0].a, g_lines.size() > 1 ? g_lines[1].a : 0, g_lines.size() > 1 ? len(g_lines[1]) : 0); ok("goes on after the cushion, fainter", g_lines.size() == 2 && std::fabs(g_lines[1].a - strong * .8f) < .008f && len(g_lines[1]) > .5f && len(g_lines[1]) < .601f); put(5, .4f, .53f); run(.1); look(); ok("stops at another ball", g_lines.size() == 1);
    fading();
    setTo(LINE, 0); run(.1); look(); ok("off: nothing", g_lines.empty()); setTo(LINE, 1); cue(false); run(.1); look(); ok("not your turn: nothing", g_lines.empty());
}
static void cameras() { made = 0;
    puts("-- the cameras"); using namespace settings; setTo(SCORE, 0); for (int i = 0; i < 16; ++i) put(i, 0, 0, false); put(0, 0, 0); put(3, 0, .5f); heading(-90); cue(true);
    const int B = core::B, X = core::X; const auto near_ = [](float a, float b) { return std::fabs(a - b) < .012f; }; const auto high = [&](float up = 1.15f) { return rendering && near_(camAt[2] - 3.7f, up); }; const auto lt = [&](int v) { g_trigger(v); run(v ? .5 : .1); };
    const auto above = [&] { return rendering && near_(camAt[0], -2251) && near_(camAt[1], -5277) && near_(camAt[2] - 3.7f, 2.25f) && near_(camRot[0], -1.5707f) && std::fabs(camFov - 48) < .01f && camClip == 1.85f; };
    gameCam[0] = -2251 + 1.5f; gameCam[1] = -5277; gameCam[2] = 3.7f + .75f; gameRot[0] = -std::atan2(.75f, 2.f); Sleep(820);
    quick(B); ok("without LT nothing happens", !made); lt(255); ok("LT alone does nothing", !made); quick(B); ok("B: 40 cm higher, as far as the game's", made == 1 && high() && near_(camAt[0] + 2251, 1.5f) && camFov == 55); ok("looking at the same point", near_(camRot[0], -std::atan2(1.15f, 2.f)) && near_(camRot[2], 1.5708f));
    heading(180); run(.1); ok("follows the cue", near_(camAt[0], -2251) && near_(camAt[1] + 5277, -1.5f)); heading(-90); setTo(CAMERA_HEIGHT, 70); run(.1); ok("height changes at once", high(1.45f) && made == 1); setTo(CAMERA_HEIGHT, 40); run(5); ok("stays without holding B", high());
    quick(X); ok("X: above the table", above()); quick(B); ok("B again: the higher one", high()); quick(B); ok("B once more: the game's", !rendering); quick(X); ok("X from the game's", above()); quick(X); ok("X once more: the game's", !rendering);
    for (int b : {B, X}) { const std::string n = b == B ? "B: " : "X: "; quick(b); bool was = rendering; lt(0); ok(n + "letting go of LT goes back and forgets", was && !rendering && (lt(255), !rendering)); quick(b); was = rendering; cue(false); run(.04); const bool back = !rendering; run(2); cue(true); run(1); ok(n + "so does the shot", was && back && !rendering); }
    quick(B); menuOpen = 1; run(.1); ok("so does a menu", !rendering); menuOpen = 0; run(.5); quick(X); g_unplug(1); run(.1); ok("so does losing the controller", !rendering); g_unplug(0); Sleep(2100); run(.5); ok("and it starts with the game's", !rendering);
    lt(0); g_trigger(255); run(.04); g_press(WORD(B)); run(.1); ok("waits for the game's camera to settle", !rendering); g_press(0); run(.4); ok("and then shows", high()); quick(B); for (int b : {0x100, 0x200, 0x8000, 0x40, 0x80, 0x1000, 0x2002}) quick(b); ok("other buttons do nothing", !rendering);
    setTo(CAMERA_BACK, 50); setTo(CAMERA_ZOOM, 200); setTo(CAMERA_TILT, 5); quick(B); ok("distance, zoom and tilt", near_(camAt[0] + 2251, 2.f) && std::fabs(camFov - 29.17f) < .1f && near_(camRot[0], -std::atan2(1.15f, 2.5f) + .08727f)); setTo(CAMERA_BACK, 0); setTo(CAMERA_ZOOM, 100); setTo(CAMERA_TILT, 0); quick(B);
    screen(3440, 1440); run(.1); look(); ok("with LT held, the two buttons on the right", g_shown.size() == 1 && std::fabs(g_shown[0].x + g_shown[0].w - 22 - (1720 + 1280 - 71.7f)) < 1.6f); setTo(CAMERA, 0); Sleep(220); quick(B); look(); ok("cameras off: no camera and no buttons", !rendering && g_shown.empty()); setTo(CAMERA, 1); lt(0); Sleep(220); look(); ok("LT released: the buttons go away", g_shown.empty() && g_img.empty());
    { const int L1 = core::LB, R1 = core::RB; const auto help = [&](int i) { hm_item_v1 o{}; o.size = sizeof o; section()->item(section()->user, i, "en", &o); return std::wstring(o.help); }; lt(0); run(1); Sleep(820);  // LB and RB
      const std::wstring before = help(CAMERA_ZOOM); setTo(CAMERA_BUTTONS, 1); lt(255); quick(B); const bool b = !rendering; quick(X); ok("LB and RB chosen: B and X do nothing", b && !rendering); quick(R1); ok("RB, in place of B: the higher camera", high()); quick(L1); ok("LB, in place of X: above the table", above()); look(); wholeScreen("screen-shoulder"); ok("their names on the screen", g_shown.size() == 1);
      lt(0); ok("letting go of LT closes it", !rendering); ok("the help says LB and RB", help(CAMERA_ZOOM).find(L"LT + RB and LT + LB") != std::wstring::npos && help(CAMERA).find(L"RB is a higher camera and LB is") != std::wstring::npos && before.find(L"LT + B and LT + X") != std::wstring::npos && !wcscmp(section()->value_text(section()->user, CAMERA_BUTTONS, 1, "en"), L"LB / RB"));
      ok("saved", iniInt(L"camera", L"buttons") == 1); setTo(CAMERA_BUTTONS, 0); lt(255); quick(L1); const bool l = !rendering; quick(B); ok("back to B and X", l && high() && help(CAMERA_ZOOM) == before); lt(0); }
    { const auto key = [&](int k) { g_keyDown = k; run(.1); g_keyDown = 0; run(.1); }; lt(0); run(1); Sleep(820);  // the keyboard
      key(VK_OEM_COMMA); ok("comma: the higher camera, without LT", high()); run(5); ok("it stays", high()); key(VK_OEM_PERIOD); ok("period: above the table", above()); key(VK_OEM_PERIOD); ok("period again: the game's", !rendering); key(VK_OEM_COMMA); lt(255); lt(0); ok("LT pressed and released: the key's camera stays", high()); lt(255); quick(B); ok("B takes it away too", !rendering); quick(X); lt(0); ok("and LT goes back to closing it", !rendering);
      key(VK_OEM_PERIOD); cue(false); run(.1); const bool gone = !rendering; run(2); cue(true); run(1); ok("the shot closes it, and it does not come back", gone && !rendering); key(VK_OEM_COMMA); menuOpen = 1; run(.1); ok("a menu closes it", !rendering); key(VK_OEM_COMMA); menuOpen = 0; run(.5); ok("the key does nothing in a menu", !rendering);
      noFocus = true; key(VK_OEM_COMMA); ok("nor in another window", !rendering); noFocus = false; setTo(CAMERA, 0); key(VK_OEM_COMMA); setTo(CAMERA, 1); run(.5); ok("nor with the cameras off", !rendering); Sleep(250); look(); ok("with a controller and no LT, no buttons on the screen", g_shown.empty());
      g_unplug(1); run(.5); look(); ok("no controller: the two keys on the screen", g_shown.size() == 1); wholeScreen("screen-keys"); key(VK_OEM_PERIOD); ok("no controller: period works", above()); key(VK_OEM_PERIOD);
      { wchar_t f[MAX_PATH]; GetModuleFileNameW(nullptr, f, MAX_PATH); wcscpy_s(wcsrchr(f, L'\\') + 1, 12, L"SDL3.dll"); const HMODULE sdl = LoadLibraryW(f); const auto press = (void (*)(int, int))GetProcAddress(sdl, "sdlPress"); press(-1, 32767); run(.5); const bool wait = !rendering; press(1, 32767); run(.1); press(-1, 32767); run(.1); ok("a PlayStation controller through SDL: L2 + circle", wait && high());
        press(2, 32767); run(.1); press(-1, 32767); run(.1); ok("L2 + square: above", above()); press(-1, 0); run(.1); ok("letting go of L2 closes it", !rendering && !((int (*)())GetProcAddress(sdl, "sdlLocks"))() && logged("controller: read through SDL3") == 1); FreeLibrary(sdl); run(.1); ok("SDL goes away: nothing breaks", !rendering); }
      g_unplug(0); Sleep(2100); run(.5); Sleep(250); look(); ok("the controller is back: the keys go away", g_shown.empty()); ok("record: where the controller comes from", logged("controller: read through xinput1_4") == 2); }
    const char* const T = "camera: did not open"; int n0;  // the record of why a camera did not open
    const auto one = [&](const char* name, const char* line, auto act) { lt(0); run(1); const int a = logged(T), b = logged(line); act(); const int during = logged(T); lt(0); run(4); ok(std::string("record: ") + name, during == a && logged(T) == a + 1 && logged(line) == b + 1); };
    cue(true); run(1); n0 = logged(T); lt(255); quick(B); run(2); quick(B); lt(0); run(1); ok("record: the camera opened, nothing written", logged(T) == n0);
    one("table not found, a single line in 6 s", "did not open: table not found; table DC 0 DE 1, LT 255, B yes, X no, D-pad no, buttons shown no", [&] { sim[game::AIMING] = 0; lt(255); quick(B); run(3); quick(B); run(3); });
    one("only LT, no table", "did not open: table not found; table DC 0 DE 1, LT 255, B no, X no", [&] { lt(255); run(3); }); sim[game::AIMING] = 1;
    one("D-pad", "did not open: D-pad held", [&] { lt(255); quick(X | core::LEFT); });
    one("no cue ball", "did not open: cue ball not on the table", [&] { put(0, .8f, 0); lt(255); quick(X); run(2); }); put(0, 0, 0);
    one("the game made none", "did not open: the game did not make the camera", [&] { noCam = true; lt(255); quick(X); }); noCam = false;
    one("LT released too soon", "did not open: LT released before 0.3 s", [&] { g_trigger(255); run(.04); g_press(WORD(B)); run(.06); g_press(0); run(.04); });
    one("a menu", "did not open: a menu was open", [&] { lt(255); menuOpen = 1; quick(B); }); menuOpen = 0;
    one("the buttons were not drawn", "did not open: camera buttons not drawn", [&] { lt(255); run(3); });
    lt(0); run(1); n0 = logged("did not open: LT not held"); quick(B); run(1); ok("record: B without LT", logged("did not open: LT not held") == n0 + 1);
    n0 = logged("did not open: controller not read"); g_unplug(1); run(4); g_unplug(0); Sleep(2100); run(2); ok("record: controller not read, once", logged("did not open: controller not read") == n0 + 1);
    n0 = logged(T); lt(255); quick(B); cue(false); run(4); lt(0); run(1); cue(true); run(1); ok("record: LT held after the shot, nothing written", logged(T) == n0 && !rendering);
    cue(false); run(3); ok("no cue in your hand: you can climb as usual", !noClimb); { const int c0 = climbCalls; cue(true); run(3); ok("cue in your hand: no climbing the table, asked once", noClimb && climbCalls == c0 + 1); cue(false); run(.5); ok("the cue is gone for a moment: still off", noClimb); run(2); ok("the cue is put down: climbing is back", !noClimb && climbCalls == c0 + 2);
      noClimb = true; cue(true); run(2); cue(false); run(3); ok("already off by the game: left alone", noClimb && climbCalls == c0 + 2); noClimb = false; }
    cue(false); run(200); setTo(SCORE, 1);
}
// The opponent breaks: the table charges, the balls are racked, and the cue is never in your hand
static void his(int stake, std::initializer_list<int> down, double before = 130) { cue(false); rack(); run(before); cash -= stake; run(3); shot(down, false); }
static void bets() {
    puts("-- the table stake"); using namespace settings; screen(3440, 1440); g_ped[0] = -2251; const auto worth = [](int v) { setTo(VALUE, v); }; const auto lost = [] { gameSays(false); run(3); }; const auto won = [](int stake) { gameSays(true); run(1); cash += 2 * stake; run(1); }; const auto locked = [] { const int was = valueOf(VALUE); setTo(VALUE, was ? 0 : 1); const bool r = valueOf(VALUE) == was; setTo(VALUE, was); return r; };
    const auto play = [&](int stake) { sit(stake, 12); run(.3); cue(false); run(20); };
    ok("the end of the match is heard", endHook != nullptr); ok("the public default is off", valueOf(VALUE) == 0); worth(2); cash = 1000; run(1);
    play(5); ok("the table takes its stake only", cash == 995); gameSays(true); run(2); ok("won: waits for the game to pay", cash == 995); cash += 10; run(1); ok("won $100 in all, the table's prize included", cash == 1100); run(40); ok("paid once only", cash == 1100);
    play(10); cash += 20; run(1); gameSays(true); run(1); ok("prize before the notice: the same", cash == 1200); play(10); gameSays(false); run(1); ok("lost: checks first", cash == 1190); run(1); ok("lost $100 in all", cash == 1100); gameSays(false); run(12); ok("the notice twice: taken once", cash == 1100);
    play(10); gameSays(true); run(35); ok("no prize: nothing changed", cash == 1090); play(10); gameSays(false); cash += 10; run(15); ok("stake given back: nothing changed", cash == 1090);
    // whoever breaks, and without ever aiming
    cash = 1000; run(1); his(10, {8}); lost(); ok("the opponent pots the 8 on the break and loses... or you do: -$100", cash == 900); run(9); his(10, {8}); won(10); ok("the same, won: +$100", cash == 1000); run(9);
    his(10, {9, 10}); for (int i = 0; i < 70; ++i) { shot({}, false); run(1); } ok("the opponent goes on for minutes: still being played", locked()); shot({11, 12, 13, 14, 8}, false); lost(); ok("the opponent clears the table: -$100, without a single aim", cash == 900); run(9);
    cue(false); rack(); run(130); cash -= 10; run(.5); lost(); ok("over before anything is seen on the table: it counts", cash == 800); run(9);
    his(10, {9}); cue(true); run(2); shot({1}, true); won(10); ok("the opponent breaks, you win: +$100", cash == 900); run(9);
    // when there is nothing to add
    sit(0, 130); cue(false); run(5); won(0); ok("a free match: nothing", cash == 900); run(9); play(100); lost(); ok("the table is worth as much as the choice: its own", cash == 800); run(9); play(250); won(250); ok("the table is worth more: its own", cash == 1050); run(9);
    worth(0); play(5); lost(); ok("off: only the table's", cash == 1045); run(9); worth(4); play(5); lost(); ok("$500 in all", cash == 545); run(9); worth(5); play(5); lost(); ok("$1000 with 545: the largest it covers, 500", cash == 45); run(9);
    play(5); lost(); ok("not enough for any: the table's own", cash == 40); run(9); cash = 60; run(1); play(10); lost(); ok("exactly enough for 50", cash == 10); run(9); cash = 50; run(1); play(5); won(5); ok("the same when winning: +$50", cash == 100); run(9); cash = 200; run(1); play(10); cash = 30; run(1); lost(); ok("money gone during the match: never below zero", cash == 0); run(9);
    // locked while it is being played
    cash = 1000; worth(2); run(1); ok("free to change before", !locked()); cue(false); rack(); run(130); cash -= 10; run(.5); ok("locked as soon as the table charges", locked()); setTo(VALUE, kAll[VALUE].def); ok("the default does not get through either", valueOf(VALUE) == 2 && (Sleep(60), iniInt(L"bet", L"table_value") == 100)); { hm_item_v1 o{}; const auto help = [&] { section()->item(nullptr, VALUE, "pt", &o); return std::wstring(o.help); }; ok("the page says why", help().find(L"Partida em andamento") == 0 && section()->state(nullptr, VALUE) == HM_LOCKED && section()->state(nullptr, SCORE) == 0); setTo(LINE_WIDTH, 90); ok("the other settings stay free", valueOf(LINE_WIDTH) == 90); setTo(LINE_WIDTH, 100); gameSays(false); run(1); ok("locked until it is settled", locked() && cash == 990); run(2); ok("and then free again", !locked() && cash == 900 && help().find(L"Quanto vale") == 0 && !section()->state(nullptr, VALUE)); } run(9);
    play(10); run(200); ok("abandoned: nothing changed, and free again", cash == 890 && !locked()); lost(); run(12); ok("a notice after that changes nothing", cash == 890);
    play(10); gameSays(false); run(.5); cash -= 10; rack(); run(2.5); ok("a rematch right after losing: the last one is settled, the new one is on", cash == 780 && locked()); shot({8}, false); won(10); ok("and it is worth the same", cash == 890); run(12);
    // purchases
    cash = 1000; run(1); play(10); cash -= 5; run(1); lost(); ok("a drink during the match changes nothing", cash == 895); run(9);
    rack(); cash -= 5; run(5); cash -= 10; run(1); shot({}, false); lost(); ok("a drink just before: the last charge is the table's", cash == 790); run(9);
    rack(); cash -= 5; run(125); ok("a drink next to a table, and no match: free again", !locked()); cue(true); run(2); cue(false); lost(); run(12); ok("and it is not a stake", cash == 785); g_ped[0] += 50; cash -= 10; run(40); g_ped[0] -= 50; cue(true); run(1); cue(false); lost(); ok("bought away from the tables: not a stake", cash == 775); run(9);
    g_ped[0] += 50; cash -= 10; run(1); ok("nothing is locked away from the tables", !locked()); g_ped[0] -= 50; run(1); lost(); ok("the table shows up a moment after the charge: it counts", cash == 675); run(9);
    for (int v : {7, 3, 1005}) { cash = 5000; run(1); sit(v, 12); cue(false); ok("a charge of " + std::to_string(v) + " is not a table's", !locked()); lost(); run(9); ok("  and nothing is taken", cash == 5000 - v); } rack(); cash = 500; run(1); cash -= 10; run(2); cash += 10; run(1); ok("the stake comes back before the match: no match", !locked() && cash == 500);
    cash = 100; run(1); play(10); walletBusy = true; gameSays(false); run(5); walletBusy = false; run(12); ok("wallet busy: waits", cash == 0); worth(0); run(10); cue(false);
}
static void cards() {
    const int open0 = logged("match: you open, turn opponent (worked out"), his0 = logged("match: you solids, turn opponent (worked out"), mine0 = logged("match: you solids, turn you (worked out");
    puts("-- the cards"); using namespace settings; using card::SCORE; using card::RESULT; screen(3440, 1440); cash = 1000; setTo(VALUE, 2); run(200); ok("nothing away from the table", kind() == 0 && g_img.empty());
    const auto fixed = [](float x, float y, float w, float h) { return g_shown.size() == 1 && g_shown[0].x == x && g_shown[0].y == y && g_shown[0].w == w && g_shown[0].h == h; };
    sit(10); ok("your turn: the scoreboard, in its place, and no other card", kind() == SCORE && fixed(100, 589, 420, 262) && logged("the match is worth 100") >= 1); { const int n = g_sent; run(.4); look(); look(); ok("drawn again only when it changes", g_sent == n); } { const int v = valueOf(VALUE); for (int b : {core::A, core::LEFT, core::RIGHT}) tap(b); ok("the controller changes nothing", valueOf(VALUE) == v && kind() == SCORE); }
    shot({}, true); ok("worked out: nothing down, the opponent's turn", logged("match: you open, turn opponent (worked out") > open0); shot({9, 10}, false); ok("the opponent potted stripes: you are on solids", logged("match: you solids, turn opponent (worked out") == his0 + 1); shot({}, false); cue(true); run(.6); ok("the opponent missed: your turn", logged("match: you solids, turn you (worked out") == mine0 + 1); shot({2, 6}, true); ok("the scoreboard stays", kind() == SCORE);
    // the objects of the game's script, in fake memory
    uint8_t* const o = heapOld + 0x900000; const auto u32 = [](uint8_t* p, uint32_t v) { memcpy(p, &v, 4); }; const auto ptr = [](uint8_t* p, const void* v) { memcpy(p, &v, 8); }; uint8_t *const you = o + 0x400, *const opp = o + 0x800, *const rules = o + 0xC00, *const balls = o + 0x1000; static const int type = 0; const auto groups = [&](uint32_t a, uint32_t b) { u32(you + 0x168, a); u32(opp + 0x168, b); };
    const auto states = [&] { for (int i = 0; i < 16; ++i) { uint8_t* e = balls + 0x28 + i * 0x20; u32(e + 0x10, !i ? game::CUE_BALL : i < 8 ? game::SOLIDS : i > 8 ? game::STRIPES : game::ON_EIGHT); u32(e + 0x14, sunk(i) ? game::POTTED : game::ON_TABLE); } };
    ptr(o + 0x160, opp); ptr(o + 0x168, you); ptr(o + 0x170, you); ptr(o + 0x220, rules); for (uint8_t* p : {you, opp}) { ptr(p, &type); ptr(p + 0x278, o); } groups(game::STRIPES, game::SOLIDS); ptr(rules + 0x38, balls); u32(balls + 8, 16); u32(balls + 0x10, 0x20); states();
    run(20); ok("the match is found in the script memory", logged("match: found") == 1); ok("what is there counts more than what was worked out", logged("match: you stripes, turn you (read") == 1); ptr(o + 0x168, opp); run(1); ok("the opponent's turn is read", logged("match: you stripes, turn opponent (read") == 1); { const std::vector<uint8_t> was(o, o + 0x4000); run(2); ok("it only reads", !memcmp(was.data(), o, 0x4000)); }
    { ptr(o + 0x160, (void*)0xDEAD0008ull); run(1); ok("a bad pointer does no harm", kind() == SCORE && !logged("match: error")); ptr(o + 0x160, opp); const void* bad = (void*)0x10; memcpy(gb + game::kHeapNew, &bad, 8); run(8); ok("memory replaced: no harm", kind() == SCORE); memcpy(gb + game::kHeapNew, &heapNew, 8); u32(balls + 0x10, 0xFFFFFFFF); run(8); ok("an impossible size: no harm", kind() == SCORE); u32(balls + 0x10, 0x20); u32(you + 0x168, 0x1234); const int n = logged("match: found"); run(8); ok("an unknown group is refused", kind() == SCORE && logged("match: found") == n); groups(game::SOLIDS, game::STRIPES); ptr(o + 0x168, you); run(40); ok("found again afterwards", logged("match: found") == n + 1); }
    setTo(settings::SCORE, 0); run(.2); ok("scoreboard off: the image is given back", kind() == 0 && g_img.empty()); setTo(settings::SCORE, 1); run(.2); ok("and on again", kind() == SCORE); Sleep(350); ok("game paused: it goes away", kind() == 0);
    cash += 20; run(.3); gameSays(true); run(2); ok("won: the result card", kind() == RESULT && cash == 1100 && fixed(40, 60, 580, 235)); run(8); ok("which goes away by itself", kind() == 0); cue(true); run(1); ok("the old table does not open again", kind() == 0); cue(false); memset(o, 0, 0x4000);
    const auto game = [&] { cash = 200; sit(10); shot({}, true); }; const auto photo = [](const char* n) { look(); wholeScreen(n); };
    game(); gameSays(false); run(1); ok("lost: still checking", kind() == 0 && cash == 190); run(1); ok("lost: card and money within 2 seconds", kind() == RESULT && cash == 100); photo("screen-lost"); g_ped[0] += 50; run(5); g_ped[0] -= 50; run(4); ok("walked away after losing: the card does not stay", kind() == 0 && g_img.empty() && cash == 100);
    setTo(VALUE, 0); game(); ok("off: the scoreboard with the table's stake", kind() == SCORE); gameSays(false); run(2); ok("off, lost: the card too, with the table's own", kind() == RESULT && cash == 190); run(9); game(); cash += 20; run(.3); gameSays(true); run(2); ok("off, won: the card too", kind() == RESULT && cash == 210); run(9); setTo(VALUE, 2);
    game(); gameSays(false); run(2); ok("lost: taken", cash == 100 && kind() == RESULT); cash += 20; run(.6); ok("a late prize: given back, and no card", cash == 210 && kind() == 0); run(12); ok("given back once only", cash == 210);
    game(); gameSays(false); run(1); cash += 10; run(1); ok("stake back while checking: nothing changed", cash == 200 && kind() == 0); run(9); game(); gameSays(false); run(2); cash += 3; run(1); ok("small change does not count", cash == 103); run(9); cash += 50; run(1); ok("nor does money that comes later", cash == 153);
    game(); gameSays(false); run(2); walletBusy = true; run(1); walletBusy = false; cash += 10; run(1); ok("late, with the wallet busy: given back", cash == 200); run(9); setTo(settings::RESULT, 0); game(); gameSays(false); run(3); ok("result card off: none, the money is the same", kind() == 0 && cash == 100); setTo(settings::RESULT, 1); run(9);
    game(); gameSays(false); run(2); Sleep(350); ok("game paused on the card: it goes away", kind() == 0 && g_img.empty()); run(10);
    // the opponent breaks
    const auto begun = [] { return logged("match: started (the opponent broke)"); }; { cue(false); rack(); cash = 200; run(130); cash -= 10; run(8); ok("charged, not broken yet: no scoreboard without proof of a match", kind() == 0); const int n = begun(); cue(false); clock(g_t = 0); for (int i = 0; i < 20; ++i) { put(0, .1f + (g_roll += .001f), -.3f); put(1, .3f, .2f + g_roll); if (i == 10) put(9, 0, 0, false); clock(++g_t); run(.1); } run(1); ok("the opponent breaks: the scoreboard, before your first aim", kind() == SCORE && begun() == n + 1); photo("screen-his"); run(1); ok("and whose balls are whose is known", logged("match: you solids, turn opponent (worked out") > his0 + 1); gameSays(false); run(2); ok("lost without aiming: the card", kind() == RESULT && cash == 100); run(9); }
    { rack(); cash = 200; run(130); groups(game::OPEN, game::OPEN); ptr(o + 0x160, opp); ptr(o + 0x168, opp); ptr(o + 0x170, you); ptr(o + 0x220, rules); for (uint8_t* p : {you, opp}) { ptr(p, &type); ptr(p + 0x278, o); } ptr(rules + 0x38, balls); u32(balls + 8, 16); u32(balls + 0x10, 0x20); states(); const int n = logged("match: started (in the game's memory)"); run(20); ok("a match in the memory, without a charge: nothing yet", kind() == 0); cash -= 10; run(20); ok("charged and found in the memory: the scoreboard before the break", kind() == SCORE && logged("match: started (in the game's memory)") == n + 1 && !logged("match: error")); shot({8}, false); gameSays(true); run(1); cash += 20; run(1); ok("the opponent pots the 8 on the break: won, with the card", kind() == RESULT && cash == 300); run(9); memset(o, 0, 0x4000); }
    { rack(); cash = 200; run(130); cash -= 5; run(119); ok("a drink next to a racked table: no scoreboard", kind() == 0 && cash == 195); run(5); }
    sit(0); ok("a free match: scoreboard without a value", kind() == SCORE); g_ped[0] += 50; run(4); ok("far from the table: it goes away", kind() == 0); g_ped[0] -= 50; put(1, 0, 0, false); put(9, 0, 0, false); run(1); ok("came in halfway: the groups are unknown", kind() == SCORE && logged("(already going)") >= 1); cue(false); run(185); ok("abandoned: it goes away", kind() == 0);
    { rack(); const float nan = NAN; memcpy(sim + game::BALL, &nan, 4); cue(true); run(2); ok("impossible positions do no harm", !logged("error")); rack(); cue(false); run(190); const void *list, *none = nullptr; memcpy(&list, gb + game::kTables, 8); cue(true); run(1); memcpy(gb + game::kTables, &none, 8); run(1); ok("the table leaves the memory: it goes away", kind() == 0 && logged("the table left the memory") >= 1); memcpy(gb + game::kTables, &list, 8); cue(false); }
}
static void resolutions() {
    puts("-- every screen"); const int R[][2] = {{1024, 768}, {1280, 720}, {1280, 800}, {1920, 1080}, {1920, 1200}, {2560, 1080}, {2560, 1440}, {2560, 1600}, {3440, 1440}, {3840, 1080}, {3840, 1600}, {3840, 2160}, {5120, 1440}, {5120, 2160}, {7680, 2160}, {7680, 4320}}; cash = 1000; run(200); setTo(settings::VALUE, 4); g_trigger(255); run(.3);
    for (int phase = 0; phase < 2; ++phase) {
        const char* const name = phase ? "scoreboard" : "result card"; const float bw = phase ? 420.f : 580.f, bh = phase ? 262.f : 235.f; bool shape = true, inside = true, size = true, buttons = true;
        if (phase) { run(9); sit(10); shot({3}, true); cue(true); run(1); shot({11}, false); cue(true); run(1); }
        for (auto& r : R) for (int wide = 0; wide < 2; ++wide) {
            if (!phase) { cue(false); cash = 1000; run(12); sit(10, 1); cue(false); run(.3); gameSays(false); run(2); cue(true); run(.3); }  // a new result each time: the card stays for a few seconds
            gb[game::kWideHud] = wide ? 0xEB : 0x76; screen(r[0], r[1]); const float w = float(r[0]), h = float(r[1]), u = h / 1440; run(.1); look(); if (g_shown.size() != 2) { printf("  %s %dx%d: %d images\n", name, r[0], r[1], int(g_shown.size())); inside = false; continue; }
            const auto &c = g_shown[0], &k = g_shown[1]; const float e = c.w / (bw * u); shape &= std::fabs(c.w / bw - c.h / bh) * bh <= 1.3f && std::fabs(k.h / 114 - std::min(u, w / 2560)) * 114 <= 1.2f; inside &= c.x >= 0 && c.y >= 0 && c.x + c.w <= w && c.y + c.h <= h && k.x >= 0 && k.x + k.w <= w && k.y >= 0 && k.y + k.h <= h && c.x + c.w < k.x;
            if (w / h > 1.59f) size &= phase ? e >= .845f : std::fabs(e - 1) < .005f;  // cards as large for the height as on 3440x1440; the scoreboard at least 85% of it
            const float v = std::min(u, w / 2560), edge = w / 2 + (wide ? w : std::min(w, h * 16 / 9)) / 2; buttons &= std::fabs(k.x + k.w - 22 * v - (edge - 71.7f * v)) <= 1.8f && k.y + k.h <= h - (1440 - 1313 + 35) * v && std::fabs(k.y + 91.5f * v - (h - (1440 - 1244) * v)) <= 1.5f; if (r[0] == 3440) inside &= c.x == (phase ? 100 : 40) && c.y == (phase ? 589 : 60) && c.w == bw && c.h == bh;
            if (!wide) printf("  %s %dx%d: %.0f x %.0f, %.0f%% of the full size\n", name, r[0], r[1], c.w, c.h, e * 100); if ((!wide || r[0] == 3440) && r[0] <= 5120 && r[1] <= 1440) wholeScreen(std::string("screen-") + (phase ? "score-" : "result-") + std::to_string(r[0]) + "x" + std::to_string(r[1]) + (wide ? "-wide" : ""));
        }
        ok(std::string(name) + ": never flattened or stretched", shape); ok(std::string(name) + ": inside the screen", inside); ok(std::string(name) + ": large enough", size); ok(std::string(name) + ": the camera buttons in their place", buttons);
    }
    gb[game::kWideHud] = 0x76; g_trigger(0); cue(false); run(190); Sleep(220); look();
}
static void languages(HMODULE dll) {
    puts("-- thirteen languages"); core::g_module = dll; core::g_base = nullptr; static ink::Sheet s;
    for (int l = 0; l < shared_menu::LANGUAGES; ++l) {
        const std::string c = shared_menu::kCodes[l]; ink::g_smallest = 1; bool all = true; for (int t = 0; t < lang::TEXTS; ++t) all &= lang::kText[l][t] && lang::kText[l][t][0]; int longest = 0; for (int i = 0; i < settings::COUNT; ++i) longest = std::max(longest, int(wcslen(lang::text(i * 2 + 1, l))));
        const auto one = [&](int kind, const char* name, card::Content f) { f.kind = kind; s.clear(card::widthOf(kind), card::heightOf(kind), 1, l); kind == card::SCORE ? card::score(s, f) : card::result(s, f); saveTga("card-" + c + "-" + name, s.w, s.h, s.px); };
        card::Content f; f.won = true; f.worth = 100; one(card::RESULT, "3won", f); f.worth = 1000; one(card::RESULT, "3max", f); f.won = false; f.worth = -1000; one(card::RESULT, "4lost", f);
        f.worth = 100; f.balls = 0xFFFF; f.group = 0; f.turn = 0; one(card::SCORE, "5open", f); f.group = 1; f.balls = 0xFABA; one(card::SCORE, "6solids", f); f.group = 2; f.turn = 1; one(card::SCORE, "7stripes", f); f.group = 1; f.balls = 0xF900; f.turn = 0; one(card::SCORE, "8eight", f); f.group = -1; f.worth = -1; f.balls = 0xFABA; one(card::SCORE, "9unknown", f);
        const float w = card::hintWidth(s, false); s.clear(w, 114, 1, l); card::hints(s, w); saveTga("card-" + c + "-ahints", s.w, s.h, s.px); printf("  %s: tightest text at %.0f%%, longest help %d, buttons %.0f wide\n", c.c_str(), ink::g_smallest * 100, longest, w); ok(c + ": every text is there and fits", all && ink::g_smallest > .6f && w < 560 && longest < 230);
    }
    ink::g_pen.close();
}
static void together() {
    puts("-- the MODS page, with NO RUBBERBANDING"); const auto entries = [] { int n = 0; for (auto& m : g_mods) n += m->hasEntry; return n; }; const auto host = []() -> Mod* { for (auto& m : g_mods) if (m->hasEntry) return m.get(); return nullptr; }; const std::wstring P = MOD_WIDE(MOD_FILE) L".asi", N = L"NoRubberbanding.asi", O = L"old\\NoRubberbanding.asi"; const auto there = [](const std::wstring& f) { return GetFileAttributesW((g_dir + f).c_str()) != INVALID_FILE_ATTRIBUTES; }; const auto page = [](int b) { g_press(WORD(b)); look(); g_press(0); look(); }; screen(3440, 1440);
    const auto open = [&](Mod* m) { m->entry.on_select(nullptr, vise_handle_t{}); look(); look(); };
    {
        const auto shows = [&](const std::string& label, bool list, const char* what) { iniFile(""); Mod* m = load(P); run(1); ok(what, m->hasEntry && m->label == label && !m->entry.flags == list); open(m); page(core::RIGHT); ok("and it opens and works", valueOf(settings::VALUE) == 1); page(core::B); look(); drop(m); g_img.clear(); };
        g_taken = {"MODS"}; shows("HOTLINE MODS", false, "another mod is called MODS: another name"); g_taken.insert("HOTLINE MODS"); shows(MOD_NAME, false, "both names taken: the name of the mod"); g_taken.clear();
        g_full = true; shows("MODS", true, "no free row: in the list of VISE"); g_taken = {"MODS"}; shows("HOTLINE MODS", true, "no free row and MODS taken: in the list, with another name"); g_taken.clear(); g_full = false;
    }
    {  // the file that goes in the package: every value is the default, and a change in the menu keeps the explanations
        const auto read = [](const std::wstring& f) { Sleep(80); std::string s; if (FILE* h = _wfopen(f.c_str(), L"rb")) { char b[4096]; size_t k; while ((k = fread(b, 1, 4096, h)) > 0) s.append(b, k); fclose(h); } return s; };
        const std::string file = read(MOD_WIDE(MOD_FILE) L".ini"); iniFile(file.c_str()); Mod* m = load(P); run(1); bool same = file.size() > 1000; for (int i = 0; i < settings::COUNT; ++i) same &= valueOf(i) == settings::kAll[i].def; ok("the file in the package has the defaults", same);
        open(m); page(core::RIGHT); page(core::DOWN); page(core::A); page(core::B); look(); std::string now = read(g_dir + MOD_WIDE(MOD_FILE) L".ini"), want = file;
        want.replace(want.find("table_value=0 "), 14, "table_value=50"); want.replace(want.find("scoreboard=1"), 12, "scoreboard=0"); const auto plain = [](std::string s) { s.erase(std::remove(s.begin(), s.end(), '\r'), s.end()); return s; };
        ok("a change in the menu keeps the explanations", plain(now) == plain(want)); drop(m); m = load(P); run(1); ok("and is read back", valueOf(settings::VALUE) == 1 && valueOf(settings::SCORE) == 0); drop(m); g_img.clear();
    }
    iniFile(""); Mod* p = load(P); run(1); ok("alone: one entry, MODS", entries() == 1 && p->label == "MODS"); open(p); ok("the page opens and holds the controller", p->active && g_mask() == 0xFFFF && g_shown.size() >= 4); wholeScreen("page-en"); page(core::DOWN); page(core::A); ok("a switch changes and is saved", valueOf(settings::SCORE) == 0 && iniInt(L"screen", L"scoreboard") == 0); page(core::X); look(); ok("back to its default", valueOf(settings::SCORE) == 1); page(core::UP); page(core::LEFT); ok("the list of stakes goes round", valueOf(settings::VALUE) == 5 && iniInt(L"bet", L"table_value") == 1000); page(core::LEFT); ok("in dollars in the file", valueOf(settings::VALUE) == 4 && iniInt(L"bet", L"table_value") == 500);
    { wholeScreen("page-en-500"); cash = 1000; rack(); run(1); cash -= 10; run(1); look(); wholeScreen("page-en-locked"); page(core::RIGHT); ok("during a match: the page does not change it", valueOf(settings::VALUE) == 4); page(core::X); ok("nor does its default", valueOf(settings::VALUE) == 4 && iniInt(L"bet", L"table_value") == 500); page(core::DOWN); page(core::A); ok("the next setting is free", valueOf(settings::SCORE) == 0); page(core::X); page(core::UP); run(125); look(); page(core::X); ok("free again afterwards", valueOf(settings::VALUE) == 0); } page(core::B); look(); ok("B closes it", !p->active && !g_mask()); drop(p); g_img.clear();
    static const char* const locales[][2] = {{"pt-br", "pt"}, {"es-es", "es"}, {"es-mx", "es-419"}, {"fr-fr", "fr"}, {"it-it", "it"}, {"de-de", "de"}, {"pl-pl", "pl"}, {"ru-ru", "ru"}, {"ja-jp", "ja"}, {"ko-kr", "ko"}, {"zh-cn", "zh"}, {"zh-tw", "zh-tw"}, {"sv-se", "unknown"}}; const uint32_t english = g_language; iniFile("[page]\r\nlanguage=fr\r\n");  // a language in the file means nothing
    for (auto& c : locales) { g_language = shared_menu::hash(c[0]); const std::string line = std::string(", using ") + (strcmp(c[1], "unknown") ? std::string(c[1]) + "\r" : "en (not one of ours)"); p = load(P); run(1); open(p); wholeScreen(std::string("page-") + c[1]); if (!strcmp(c[1], "pt")) { page(core::LEFT); page(core::LEFT); wholeScreen("page-pt-500"); cash = 1000; rack(); run(1); cash -= 10; run(1); look(); wholeScreen("page-pt-locked"); screen(1920, 1080); look(); look(); wholeScreen("page-pt-locked-16x9"); screen(3440, 1440); look(); look(); } ok(std::string("the game in ") + c[0] + ": the page and the cards follow", logged(line.c_str()) == 1); page(core::B); look(); drop(p); g_img.clear(); } g_language = english; iniFile("");
    if (!there(N)) { puts("skipped: obj\\test\\plugins\\NoRubberbanding.asi is not here"); return; }
    for (int order = 0; order < 2; ++order) {
        const std::string o = order ? "race mod first: " : "pool mod first: "; Mod* n; if (order) { n = load(N); p = load(P); } else { p = load(P); n = load(N); } run(8); ok(o + "a single entry, MODS", entries() == 1 && host()->label == "MODS"); ok(o + "always the same mod has it", host() == n);
        open(host()); if (!order) wholeScreen("page-both"); page(0x200); page(core::DOWN); page(core::A); ok(o + "the pool settings are in their tab", valueOf(settings::SCORE) == 0 && iniInt(L"screen", L"scoreboard") == 0); page(core::X); page(core::UP); page(core::RIGHT); cash = 1000; rack(); run(1); cash -= 10; run(1); look(); page(core::RIGHT); ok(o + "the stake is locked during a match", valueOf(settings::VALUE) == 1); if (!order) wholeScreen("page-both-locked"); run(125); look(); page(core::X); ok(o + "and free after it", valueOf(settings::VALUE) == 0); page(core::B); look(); ok(o + "closes", !host()->active && !g_mask()); cash = 1000; sit(10, 5); ok(o + "the scoreboard works with both", kind() == card::SCORE); cue(false); run(200); drop(n); run(8); ok(o + "the race mod leaves: the pool mod takes the entry", entries() == 1 && host() == p); drop(p); g_img.clear();
    }
    if (!there(O)) { puts("skipped: obj\\test\\plugins\\old\\NoRubberbanding.asi is not here"); return; }
    for (int order = 0; order < 2; ++order) { const std::string o = order ? "old race mod first: " : "with the old race mod: "; Mod* n; if (order) { n = load(O); p = load(P); } else { p = load(P); n = load(O); } run(8); ok(o + "two entries with different names", entries() == 2 && n->label == "MODS" && p->label == MOD_NAME); open(p); page(core::RIGHT); ok(o + "our page works", valueOf(settings::VALUE) == 1); page(core::X); page(core::B); look(); look(); ok(o + "and lets go", !p->active && !g_mask()); drop(n); drop(p); g_img.clear(); }
}
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0); wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); *wcsrchr(p, L'\\') = 0; g_dir = std::wstring(p) + L"\\plugins\\"; if (argc > 2 && !strcmp(argv[1], "pictures")) { const std::string f = argv[2]; g_pictures.assign(f.begin(), f.end()); }
    const HMODULE pad = LoadLibraryW((std::wstring(p) + L"\\xinput1_4.dll").c_str()); g_press = (void (*)(WORD))GetProcAddress(pad, "press"); g_trigger = (void (*)(int))GetProcAddress(pad, "trigger"); g_unplug = (void (*)(int))GetProcAddress(pad, "unplug"); g_mask = (int (*)())GetProcAddress(pad, "maskNow"); makeGame();
    g_draw.size = sizeof g_draw; g_draw.create_canvas = [](void*, uint32_t w, uint32_t h) -> uint32_t { if (w > 1024 || h > 1024 || g_img.size() >= 16) { ok("images up to 1024 pixels, 16 at most", false); return 0; } g_img[g_next] = {int(w), int(h), std::vector<uint8_t>(size_t(w) * h * 4)}; return g_next++; }; g_draw.destroy_canvas = [](void*, uint32_t id) { g_img.erase(id); };
    g_draw.update_canvas = [](void*, uint32_t id, const uint8_t* s, size_t, uint32_t stride) -> int32_t { auto& i = g_img[id]; ++g_sent; for (int y = 0; y < i.h; ++y) memcpy(&i.px[size_t(y) * i.w * 4], s + size_t(y) * stride, size_t(i.w) * 4); return 1; }; g_draw.draw_canvas = [](void*, uint32_t id, float x, float y, float w, float h, float, float, float, float) -> int32_t { if (!g_img.count(id)) return 0; g_shown.push_back({id, x, y, w, h}); return 1; };
    g_draw.draw_line = [](void*, float a, float b, float c, float d, float, float, float, float alpha, float w) { g_pieces.push_back({a, b, c, d, alpha, w, alpha}); }; g_draw.draw_rect = [](void*, float x, float y, float w, float, float, float, float, float a, float) { g_dot = w; g_dotA = a; g_dotX = x + w / 2; g_dotY = y + w / 2; };
    iniFile(""); Mod* m = load(MOD_WIDE(MOD_FILE) L".asi"); run(1); ok("the settings are on the page", section() && section()->count(nullptr) == settings::COUNT); for (int i = 0; i < settings::COUNT; ++i) if (valueOf(i) != settings::kAll[i].def) ok("defaults with an empty file", false);
    if (argc < 2 || strcmp(argv[argc - 1], "bets")) lines(); if (argc > 1 && !strcmp(argv[argc - 1], "line")) return g_bad; const bool quick_ = argc > 1 && !strcmp(argv[argc - 1], "bets"); if (!quick_) cameras(); bets(); cards(); if (quick_) return g_bad; resolutions(); languages(m->dll); ok("every call had the right arguments", !g_errors); refuseCam = true; put(0, 0, 0); put(3, 0, .5f); cue(true); g_trigger(255); run(.5); quick(core::B); ok("VISE refuses the camera: it stays off, the rest goes on", !rendering && logged("camera: VISE refused") == 1); refuseCam = false; g_trigger(0); cue(false); drop(m); ok("nothing is left", g_mods.empty() && !endHook); g_img.clear();
    iniFile("[bet]\r\nbigger_bet=1\r\ntimes=25\r\ndpad=1\r\n"); m = load(MOD_WIDE(MOD_FILE) L".asi"); run(1); ok("the file of an earlier version: off, no error", valueOf(settings::VALUE) == 0 && !logged("error")); drop(m); for (auto& t : {std::pair<const char*, int>{"[bet]\r\ntable_value=250\r\n", 3}, {"[bet]\r\ntable_value=300\r\n", 0}, {"[bet]\r\ntable_value=-50\r\n", 0}, {"[bet]\r\ntable_value=abc\r\n", 0}}) { iniFile(t.first); m = load(MOD_WIDE(MOD_FILE) L".asi"); run(1); ok(std::string("in the file: ") + std::string(t.first).substr(7, 15), valueOf(settings::VALUE) == t.second); drop(m); }
    { iniFile("[camera]\r\nhigh_key=Insert ; note\r\ntop_key=PageDown\r\n"); m = load(MOD_WIDE(MOD_FILE) L".asi"); run(1); ok("keys: another one, and one the page already uses", logged("top_key already does something else") == 1); put(0, 0, 0); put(3, 0, .5f); cue(true); run(1); const auto key = [&](int k) { g_keyDown = k; run(.1); g_keyDown = 0; run(.1); }; key(VK_OEM_COMMA); const bool none = !rendering; key(VK_INSERT); ok("keys: only the new one works", none && rendering); cue(false); run(1); drop(m);
      iniFile("[camera]\r\nhigh_key=banana\r\ntop_key=0\r\n"); m = load(MOD_WIDE(MOD_FILE) L".asi"); run(1); cue(true); run(1); key(VK_OEM_PERIOD); const bool off = !rendering; key(VK_OEM_COMMA); ok("keys: unknown uses the default, 0 is none", off && rendering && logged("high_key is not a key") == 1); cue(false); run(1); drop(m); }
    { iniFile("[camera]\r\nhigh_key=.\r\ntop_key=End ; x\r\n"); m = load(MOD_WIDE(MOD_FILE) L".asi"); run(1); g_keyDown = VK_END; run(.1); g_keyDown = 0; run(.1); ok("keys: before you aim nothing opens", !rendering); cue(true); sim[game::AIMING] = 0; run(1); g_keyDown = VK_END; run(.1); g_keyDown = 0; run(.1); ok("keys: with the cue, not aiming, only a record", !rendering && logged("key of the top camera: not aiming yet") == 1); sim[game::AIMING] = 1; run(1); g_keyDown = VK_END; run(.1); g_keyDown = 0; run(.1); const bool top = rendering && camClip == 1.85f; g_keyDown = VK_OEM_PERIOD; run(.1); g_keyDown = 0; run(.1); ok("keys: the sign itself and a name with a note", top && rendering && std::fabs(camAt[2] - 5.95f) > .1f); cue(false); run(1); drop(m); }
    iniFile("[line]\r\nlength_cm=9999\r\nwidth=-5\r\n"); m = load(MOD_WIDE(MOD_FILE) L".asi"); run(1); ok("wrong values in the file are corrected", valueOf(settings::LINE_LENGTH) == 260 && valueOf(settings::LINE_WIDTH) == 30); drop(m); iniFile("");
    build = 1; m = load(MOD_WIDE(MOD_FILE) L".asi"); cash = 100; put(0, 0, -.5f); cue(true); run(3); look(); ok("another build of the game: it stays off", !endHook && g_lines.empty() && logged("unsupported game build") == 1); drop(m); build = game::kTimestamp; cue(false);
    hookResult = VISE_ERR_ALREADY_REGISTERED; m = load(MOD_WIDE(MOD_FILE) L".asi"); cash = 100; sit(10, 5); ok("another mod has the end of the match: no bet, the scoreboard stays", kind() == card::SCORE && logged("not available") == 1); drop(m); hookResult = VISE_OK; cue(false); g_img.clear(); together();
    printf("\n%d passed, %d failed\n", g_ok, g_bad); return g_bad != 0;
}
