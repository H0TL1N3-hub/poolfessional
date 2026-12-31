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
static float view[9] = {.5f, 0, .5f, 0, .25f, .5f, 0, 0, 1};  // from the table to the screen
struct V2 { float x, y; };
static int cam = 0, made = 0, gone = 0, rendering = 0; static float camAt[3], camRot[3], camFov, camClip, gameCam[3], gameRot[3]; static bool refuseCam = false, noCam = false; static int menuOpen = 0; static bool noFocus = false; static uint32_t build = game::kTimestamp;
static float fl(uint64_t v) { float f; memcpy(&f, &v, 4); return f; }
static uint64_t pair(float a, float b) { float f[2] = {a, b}; uint64_t v; memcpy(&v, f, 8); return v; }
static vise_status_t VISE_CALL invoke(void*, uint64_t h, vise_native_ctx_v1* c) {
    auto* a = c->args; auto* r = c->returns; const auto n = [&](unsigned k) { if (c->arg_count != k) { ++g_errors; printf("%u arguments in %llX\n", c->arg_count, static_cast<unsigned long long>(h)); } }; const auto mine = [&] { if (a[0] != 77) ++g_errors; };
    switch (h) {
    case 0xCA54: n(2); if (a[0] != game::WALLET) ++g_errors; if (walletBusy) { r[0] = ~0ull; return VISE_OK; } cash = std::max<int64_t>(0, cash + int64_t(a[1])); r[0] = uint64_t(cash); return VISE_OK;
    case game::PLAYER_PED_ID: r[0] = PED_A; r[1] = PED_B; return VISE_OK; case game::DOES_ENTITY_EXIST: n(2); r[0] = 1; return VISE_OK;
    case 0x397CA033246E825A: r[0] = g_language; return VISE_OK; case 0x582C0998B0981713: r[0] = 1; return VISE_OK;
    case game::GET_ENTITY_COORDS: n(3); if (a[0] != PED_A || a[1] != PED_B) ++g_errors; r[0] = pair(g_ped[0], g_ped[1]); return VISE_OK;
    case game::WORLD_TO_SCREEN: { n(4); if (std::fabs(fl(a[1]) - 3.7f) > .01f) ++g_errors; const float x = fl(a[0] >> 32) + 5277, y = -(fl(a[0]) + 2251), z = view[6] * x + view[7] * y + view[8]; *(float*)a[2] = (view[0] * x + view[1] * y + view[2]) / z; *(float*)a[3] = (view[3] * x + view[4] * y + view[5]) / z; r[0] = z > 0; return VISE_OK; }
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
static void setUp(Mod& m) {
    auto& h = m.host; h.size = sizeof h; h.abi_major = VISE_ABI_MAJOR; h.abi_minor = VISE_ABI_MINOR; h.ctx = &m; h.log = [](void*, vise_log_level_t, vise_str_view_t) {};
    h.register_tick = [](void* c, vise_tick_fn f, void* u, vise_handle_t*) -> vise_status_t { M(c).tick = f; M(c).user = u; return VISE_OK; }; h.unregister_tick = [](void* c, vise_handle_t) -> vise_status_t { M(c).tick = nullptr; return VISE_OK; };
    h.query_capability = [](void*, vise_str_view_t n, int32_t* o) -> vise_status_t { *o = is(n, "natives") || is(n, "pause_menu") || is(n, "hooks"); return VISE_OK; };
    h.invoke_native = [](void* c, uint64_t n, vise_native_ctx_v1* x) -> vise_status_t { if (isPool(M(c))) return invoke(c, n, x); x->returns[0] = n == 0x397CA033246E825A ? g_language : n == 0x582C0998B0981713 ? 1 : 0; return VISE_OK; };
    h.is_menu_open = [](void*, int32_t* o) -> vise_status_t { *o = menuOpen; return VISE_OK; };
    h.target_image = [](void* c, vise_target_image_info_v1* i) -> vise_status_t { i->coff_timestamp = isPool(M(c)) ? build : 1; i->base_address = uint64_t(gb); return VISE_OK; };
    h.register_hud = [](void* c, vise_hud_fn f, void*, vise_handle_t* o) -> vise_status_t { M(c).huds.push_back(f); memset(o, 0, sizeof *o); return VISE_OK; }; h.unregister_hud = [](void* c, vise_handle_t) -> vise_status_t { M(c).huds.clear(); return VISE_OK; };
    h.register_pause_entry = [](void* c, const vise_pause_entry_desc_v1* d, vise_handle_t*) -> vise_status_t { M(c).entry = *d; M(c).label.assign(d->label.data, d->label.len); M(c).hasEntry = true; return VISE_OK; }; h.unregister_pause_entry = [](void* c, vise_handle_t) -> vise_status_t { M(c).hasEntry = false; return VISE_OK; };
    h.set_pause_page_active = [](void* c, vise_handle_t, int32_t a) -> vise_status_t { M(c).active = a; return VISE_OK; }; h.return_to_pause_entry = [](void* c, vise_handle_t) -> vise_status_t { M(c).active = 0; return VISE_OK; };
    h.resolve_native_name = [](void*, vise_str_view_t s, uint64_t* o) -> vise_status_t { if (!is(s, "VISE::_ADD_CASH")) return VISE_ERR_NOT_FOUND; *o = 0xCA54; return VISE_OK; };
    h.register_hook = [](void*, const vise_hook_desc_v1* d, vise_handle_t*) -> vise_status_t { if (d->target_rva != game::kGameEnded || d->size != sizeof *d || d->expected_len != 13) return VISE_ERR_NOT_FOUND; if (hookResult != VISE_OK) return vise_status_t(hookResult); endHook = d->detour; *d->original = (void*)realEnd; return VISE_OK; };
    h.unregister_hook = [](void*, vise_handle_t) -> vise_status_t { endHook = nullptr; return VISE_OK; };
}
static void patch(HMODULE dll) {  // our window is in front, no key is down, Windows is in Portuguese
    auto* b = (uint8_t*)dll; auto* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew); auto* d = (IMAGE_IMPORT_DESCRIPTOR*)(b + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; d->Name; ++d) { auto* o = (IMAGE_THUNK_DATA*)(b + d->OriginalFirstThunk); auto* f = (IMAGE_THUNK_DATA*)(b + d->FirstThunk);
        for (; o->u1.AddressOfData; ++o, ++f) { if (o->u1.Ordinal >> 63) continue; const char* n = ((IMAGE_IMPORT_BY_NAME*)(b + o->u1.AddressOfData))->Name; void* r = nullptr;
            if (!strcmp(n, "GetWindowThreadProcessId")) r = (void*)+[](HWND, DWORD* q) -> DWORD { *q = noFocus ? 4 : GetCurrentProcessId(); return 1; };
            if (!strcmp(n, "GetAsyncKeyState")) r = (void*)+[](int) -> SHORT { return 0; };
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
static std::map<uint32_t, Img> g_img; static uint32_t g_next = 1; static int g_sent = 0; static std::vector<Shown> g_shown; static std::vector<Ln> g_lines, g_pieces; static float g_dot = 0; static vise_draw_api_v1 g_draw;
static void screen(int w, int h) { g_draw.viewport_width = float(w); g_draw.viewport_height = float(h); }
static float g_dotA = 0, g_dotX = 0, g_dotY = 0;
static void joined() {  // the pieces of each stripe as a single line; a: strength at its start, last: at its end
    g_lines.clear(); float ux = 0, uy = 0;
    for (auto& p : g_pieces) {
        const float n = std::hypot(p.x2 - p.x1, p.y2 - p.y1), x = (p.x2 - p.x1) / n, y = (p.y2 - p.y1) / n;
        if (g_lines.empty() || x * ux + y * uy < .995f) { g_lines.push_back(p); ux = x; uy = y; } else { auto& l = g_lines.back(); l.x2 = p.x2; l.y2 = p.y2; l.width = std::max(l.width, p.width); l.last = p.last; }
    }
}
static void look() { g_shown.clear(); g_pieces.clear(); g_dot = g_dotA = 0; for (auto& m : g_mods) for (size_t i = 0; i < m->huds.size(); ++i) m->huds[i](nullptr, &g_draw); joined(); }
static void saveTga(const std::string& name, int w, int h, const std::vector<uint8_t>& px) {
    if (g_pictures.empty()) return; FILE* f = _wfopen((g_pictures + L"\\" + std::wstring(name.begin(), name.end()) + L".tga").c_str(), L"wb"); if (!f) return;
    uint8_t t[18] = {}; t[2] = 2; t[12] = uint8_t(w); t[13] = uint8_t(w >> 8); t[14] = uint8_t(h); t[15] = uint8_t(h >> 8); t[16] = 32; t[17] = 0x28; fwrite(t, 1, 18, f); std::vector<uint8_t> o = px; for (size_t i = 0; i < o.size(); i += 4) std::swap(o[i], o[i + 2]); fwrite(o.data(), 1, o.size(), f); fclose(f);
}
static void wholeScreen(const std::string& name) {  // everything that was drawn, on a transparent screen
    if (g_pictures.empty()) return; const int W = int(g_draw.viewport_width), H = int(g_draw.viewport_height); std::vector<uint8_t> o(size_t(W) * H * 4);
    for (auto& s : g_shown) { const Img& i = g_img[s.id]; for (int y = std::max(0, int(s.y)); y < std::min(H, int(s.y + s.h)); ++y) for (int x = std::max(0, int(s.x)); x < std::min(W, int(s.x + s.w)); ++x) { const float fx = std::max(0.f, (x + .5f - s.x) * i.w / s.w - .5f), fy = std::max(0.f, (y + .5f - s.y) * i.h / s.h - .5f); const int x0 = int(fx), y0 = int(fy), x1 = std::min(i.w - 1, x0 + 1), y1 = std::min(i.h - 1, y0 + 1); for (int k = 0; k < 4; ++k) { const auto p = [&](int a, int b) { return float(i.px[(size_t(b) * i.w + a) * 4 + k]); }; const float u = fx - x0, v = fy - y0; o[(size_t(y) * W + x) * 4 + k] = uint8_t((p(x0, y0) * (1 - u) + p(x1, y0) * u) * (1 - v) + (p(x0, y1) * (1 - u) + p(x1, y1) * u) * v + .5f); } } }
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
static int kind() { look(); for (auto& s : g_shown) { const Img& i = g_img[s.id]; const float r = float(i.h) / i.w; if (std::fabs(r - 370.f / 580) < .004f) return card::BET; if (std::fabs(r - 288.f / 580) < .004f) return card::RESULT; if (std::fabs(r - 235.f / 580) < .004f) return card::SHORT; if (std::fabs(r - 262.f / 420) < .004f) return card::SCORE; } return 0; }  // the shape tells which card it is
static float g_roll = 0; static int32_t g_t = 0;
static void shot(std::initializer_list<int> down, bool mine) { cue(mine); run(.6); cue(false); clock(g_t = 0); for (int i = 0; i < 20; ++i) { put(0, .1f + (g_roll += .001f), -.3f); put(15, .3f + g_roll, .1f, !sunk(15)); clock(++g_t); run(.1); if (i == 10) for (int b : down) put(b, 0, 0, false); } run(1); }
static void sit(int stake, double before = 130) { cue(false); rack(); run(before); cash -= stake; run(1); cue(true); run(1); }

static const float kFlat[9] = {.5f, 0, .5f, 0, .25f, .5f, 0, 0, 1};
static void seen(float x, float y, float height, float tx, float ty, float fov) {  // a camera over the table, looking at a point of the cloth, in 21:9
    const float cx = tx - x, cy = ty - y, n = std::sqrt(cx * cx + cy * cy + height * height), f[3] = {cx / n, cy / n, -height / n}, g = std::hypot(f[0], f[1]), r[2] = {f[1] / g, -f[0] / g}, u[3] = {-f[2] * f[0] / g, -f[2] * f[1] / g, g}, q = 1 / std::tan(fov * .00872665f), e = q * 1440 / 3440;
    // on the cloth: p = (X - x, Y - y, -height)
    const float R0[3] = {r[0], r[1], -(r[0] * x + r[1] * y)}, U0[3] = {u[0], u[1], -(u[0] * x + u[1] * y) - u[2] * height}, F0[3] = {f[0], f[1], -(f[0] * x + f[1] * y) - f[2] * height};
    for (int i = 0; i < 3; ++i) { view[i] = .5f * F0[i] + .5f * e * R0[i]; view[3 + i] = .5f * F0[i] - .5f * q * U0[i]; view[6 + i] = F0[i]; }
}
static void aim(V2 cueBall, V2 target) { put(0, cueBall.x, cueBall.y); heading(std::atan2(cueBall.y - target.y, cueBall.x - target.x) * 57.29578f); }
static int covered(float x, float y) {  // how many pieces cover a point of the screen
    int n = 0; for (auto& p : g_pieces) { const float l = std::hypot(p.x2 - p.x1, p.y2 - p.y1), ux = (p.x2 - p.x1) / l, uy = (p.y2 - p.y1) / l, t = (x - p.x1) * ux + (y - p.y1) * uy, s = (y - p.y1) * ux - (x - p.x1) * uy; n += t > .02f && t < l - .02f && std::fabs(s) < p.width / 2 - .02f; } return n;
}
static void lineFile(const char* name) {
    if (g_pictures.empty()) return;
    FILE* f = _wfopen((g_pictures + L"/line-" + std::wstring(name, name + strlen(name)) + L".txt").c_str(), L"wb"); if (!f) return;
    fprintf(f, "v"); for (float v : view) fprintf(f, " %.9g", v); fprintf(f, "\n"); for (int i = 0; i < 16; ++i) if (!sunk(i)) { float p[2]; memcpy(p, sim + game::BALL + i * game::BALL_STEP, 8); fprintf(f, "b %d %.6f %.6f\n", i, p[0], p[1]); }
    for (auto& p : g_pieces) fprintf(f, "l %.6f %.6f %.6f %.6f %.6f %.6f\n", p.x1, p.y1, p.x2, p.y2, p.a, p.width); if (g_dot > 0) fprintf(f, "d %.4f %.4f %.4f %.5f\n", g_dotX, g_dotY, g_dot, g_dotA); fclose(f);
}
static void fading() {
    using namespace settings; for (int i = 0; i < 16; ++i) put(i, 0, 0, false); const auto see = [] { run(.1); look(); };
    const auto smooth = [](size_t from, bool gone) { bool r = g_pieces.size() > from + 8; for (size_t i = from; i < g_pieces.size(); ++i) { if (i > from) { const auto &p = g_pieces[i - 1], &q = g_pieces[i]; r &= p.x2 == q.x1 && p.y2 == q.y1 && q.a <= p.a && p.a - q.a < 1.7f / 255; } } return r && (!gone || g_pieces.back().a < 1.1f / 255); };
    screen(3440, 1440); setTo(LINE_AFTER, 0); put(3, 0, 0); aim({0, -.5f}, {0, 0}); setTo(LINE_LENGTH, 100); see();
    ok("reaches nothing: fades without steps to nothing, no mark", smooth(0, true) && g_dot == 0 && std::fabs(g_pieces[0].a - .24f) < .003f);
    const auto strength = [](float t) { const float X = 1720, Y = (.5f + t * .25f) * 1440; for (auto& p : g_pieces) if (Y >= std::min(p.y1, p.y2) && Y <= std::max(p.y1, p.y2) && std::fabs(p.x1 - X) < 3) return p.a; return 0.f; };
    ok("a quarter of the strength is left half way", std::fabs(strength((1 + .0355f) / 2) - .06f) < .004f);
    setTo(LINE_LENGTH, 260); see(); ok("reaches the cushion: firm, with the mark", g_pieces.size() == 1 && std::fabs(g_pieces[0].a - .24f) < .001f && std::fabs(g_dotA - .55f) < .001f);
    put(5, 0, .6f); see(); ok("reaches another ball: firm, with the mark", g_pieces.size() == 1 && g_dot > 0); put(5, 0, 0, false);
    { put(3, .3f, .9f); aim({.3f - .35f * .3f, .9f - .36f * .3f}, {.3f, .9f}); setTo(LINE_AFTER, 1); see(); ok("reaches a pocket: firm, with the mark, nothing after", g_lines.size() == 1 && g_pieces[0].a == g_pieces.back().a && g_dot > 0); setTo(LINE_AFTER, 0); }
    { put(3, 0, 0); aim({0, -.5f}, {0, 0}); float was = -1, wasEnd = 0, jump = 0; bool none = false, full = false; for (int cm = 110; cm <= 160; ++cm) { setTo(LINE_LENGTH, cm); see(); const float end = g_pieces.back().a; if (was >= 0) jump = std::max({jump, std::fabs(g_dotA - was), std::fabs(end - wasEnd)}); was = g_dotA; wasEnd = end; none |= g_dotA == 0; full |= std::fabs(g_dotA - .55f) < .001f && std::fabs(end - .24f) < .001f; } printf("  largest change for 1 cm: %.3f\n", jump); ok("from fading to firm little by little", none && full && jump < .035f); }
    setTo(LINE_LENGTH, 260); setTo(LINE_AFTER, 1); setTo(LINE_AFTER_LENGTH, 60); bool alone = true, after = true; int most = 0;
    for (int cam = 0; cam < 3; ++cam) for (int k = 0; k < 9; ++k) {  // from above, from the cue and the higher one; many angles
        memcpy(view, kFlat, sizeof view); const float x = -.45f + k * .11f; put(3, .25f, .1f); const V2 to{x, 1.2f}; const float n = std::hypot(to.x - .25f, to.y - .1f), dx = (to.x - .25f) / n, dy = (to.y - .1f) / n;
        if (cam) seen(.25f - dx * (cam == 1 ? .9f : 1.1f), .1f - dy * (cam == 1 ? .9f : 1.1f), cam == 1 ? .35f : .8f, .25f + dx * .3f, .1f + dy * .3f, 55);
        aim({.25f - dx * .3f, .1f - dy * .3f}, {.25f, .1f}); see(); if (g_lines.size() != 2) { after = false; printf("  camera %d, %d: %d stripes\n", cam, k, int(g_lines.size())); continue; }
        most = std::max(most, int(g_pieces.size())); if (g_pieces.back().a >= 1.1f / 255 || std::fabs(g_lines[1].a - .192f) >= .003f) printf("  camera %d, %d: %.4f to %.4f\n", cam, k, g_lines[1].a, g_pieces.back().a); after &= g_pieces.back().a < 1.1f / 255 && std::fabs(g_lines[1].a - .192f) < .003f;
        for (float a = -40; a < 40; a += .7f) for (float b = -40; b < 40; b += .7f) { const float X = g_dotX + a, Y = g_dotY + b; if (covered(X, Y) > 1 && covered(X + .6f, Y) > 1 && covered(X - .6f, Y) > 1 && covered(X, Y + .6f) > 1 && covered(X, Y - .6f) > 1) alone = false; }  // half a pixel does not show
    }
    ok("after the cushion: starts a little weaker, fades to nothing, a single mark", after); ok("no piece ever covers another", alone);
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); for (int i = 0; i < 1000; ++i) look(); QueryPerformanceCounter(&t1); const double us = double(t1.QuadPart - t0.QuadPart) * 1e3 / f.QuadPart; printf("  at most %d pieces, %.0f microseconds a frame\n", most, us); ok("light", most < 500 && us < 500);
    setTo(LINE_AFTER, 0); setTo(LINE_LENGTH, 100); put(3, 0, 0); aim({0, -.3f}, {0, 0}); seen(0, -1.f, .35f, 0, .3f, 55); see(); const float mid = (1 + .0355f) / 2, z = view[7] * mid + view[8], Y = (view[4] * mid + view[5]) / z * 1440; float at = 0; for (auto& p : g_pieces) if (Y >= std::min(p.y1, p.y2) && Y <= std::max(p.y1, p.y2)) at = p.a; printf("  half way from the cue: %.4f\n", at); ok("from the cue: the fading follows the distance on the table", smooth(0, true) && std::fabs(at - .06f) < .004f);
    // pictures: the photograph of the table from above, the cue camera and the higher one
    const float s = 873; const float photo[9] = {0, s / 3440, (875 + 1.2f * s) / 3440, s / 1440, 0, 690.f / 1440, 0, 0, 1}; const V2 o{(700 - 690) / s, -1.2f + 138 / s}; const float n = std::hypot(133.f, 60.f), dx = 133 / n, dy = -60 / n;
    for (int c = 0; c < 4; ++c) for (int cam = 0; cam < 3; ++cam) {
        const char* const names[] = {"short", "cushion", "almost", "ball"}; for (int i = 0; i < 16; ++i) put(i, 0, 0, false); memcpy(view, photo, sizeof view); setTo(LINE_AFTER, 1);
        V2 b = o; float ex = dx, ey = dy; if (cam) { b = {.05f, .1f}; const float m = std::hypot(.53f, .7f); ex = .53f / m; ey = .7f / m; }
        put(3, b.x, b.y); aim({b.x - ex * .35f, b.y - ey * .35f}, b); if (cam == 1) seen(b.x - ex * .75f, b.y - ey * .75f, .27f, b.x + ex * .25f, b.y + ey * .25f, 55); if (cam == 2) seen(b.x - ex * .95f, b.y - ey * .95f, .75f, b.x + ex * .3f, b.y + ey * .3f, 55);
        const int reach = cam ? 88 : 38; setTo(LINE_LENGTH, c == 0 ? (cam ? 60 : 29) : c == 2 ? reach + 9 : 260); if (c == 3) put(5, b.x + ex * (cam ? .6f : .3f), b.y + ey * (cam ? .6f : .3f)); see(); lineFile((std::string(names[c]) + "-" + (cam == 0 ? "above" : cam == 1 ? "cue" : "high")).c_str());
    }
    memcpy(view, kFlat, sizeof view); for (int i = 0; i < 16; ++i) put(i, 0, 0, false); screen(1000, 1000); setTo(LINE_LENGTH, 260); setTo(LINE_AFTER, 1);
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
static void cameras() {
    puts("-- the cameras"); using namespace settings; setTo(SCORE, 0); for (int i = 0; i < 16; ++i) put(i, 0, 0, false); put(0, 0, 0); put(3, 0, .5f); heading(-90); cue(true);
    const int B = core::B, X = core::X; const auto near_ = [](float a, float b) { return std::fabs(a - b) < .012f; }; const auto high = [&](float up = 1.15f) { return rendering && near_(camAt[2] - 3.7f, up); }; const auto lt = [&](int v) { g_trigger(v); run(v ? .5 : .1); };
    const auto above = [&] { return rendering && near_(camAt[0], -2251) && near_(camAt[1], -5277) && near_(camAt[2] - 3.7f, 2.25f) && near_(camRot[0], -1.5707f) && std::fabs(camFov - 48) < .01f && camClip == 1.4f; };
    gameCam[0] = -2251 + 1.5f; gameCam[1] = -5277; gameCam[2] = 3.7f + .75f; gameRot[0] = -std::atan2(.75f, 2.f); Sleep(820);
    quick(B); ok("without LT nothing happens", !made); lt(255); ok("LT alone does nothing", !made); quick(B); ok("B: 40 cm higher, as far as the game's", made == 1 && high() && near_(camAt[0] + 2251, 1.5f) && camFov == 55); ok("looking at the same point", near_(camRot[0], -std::atan2(1.15f, 2.f)) && near_(camRot[2], 1.5708f));
    heading(180); run(.1); ok("follows the cue", near_(camAt[0], -2251) && near_(camAt[1] + 5277, -1.5f)); heading(-90); setTo(CAMERA_HEIGHT, 70); run(.1); ok("height changes at once", high(1.45f) && made == 1); setTo(CAMERA_HEIGHT, 40); run(5); ok("stays without holding B", high());
    quick(X); ok("X: above the table", above()); quick(B); ok("B again: the higher one", high()); quick(B); ok("B once more: the game's", !rendering); quick(X); ok("X from the game's", above()); quick(X); ok("X once more: the game's", !rendering);
    for (int b : {B, X}) { const std::string n = b == B ? "B: " : "X: "; quick(b); bool was = rendering; lt(0); ok(n + "letting go of LT goes back and forgets", was && !rendering && (lt(255), !rendering)); quick(b); was = rendering; cue(false); run(.04); const bool back = !rendering; run(2); cue(true); run(1); ok(n + "so does the shot", was && back && !rendering); }
    quick(B); menuOpen = 1; run(.1); ok("so does a menu", !rendering); menuOpen = 0; run(.5); quick(X); g_unplug(1); run(.1); ok("so does losing the controller", !rendering); g_unplug(0); Sleep(2100); run(.5); ok("and it starts with the game's", !rendering);
    lt(0); g_trigger(255); run(.04); g_press(WORD(B)); run(.1); ok("waits for the game's camera to settle", !rendering); g_press(0); run(.4); ok("and then shows", high()); quick(B); for (int b : {0x100, 0x200, 0x8000, 0x40, 0x80, 0x1000, 0x2002}) quick(b); ok("other buttons do nothing", !rendering);
    setTo(CAMERA_BACK, 50); setTo(CAMERA_ZOOM, 200); setTo(CAMERA_TILT, 5); quick(B); ok("distance, zoom and tilt", near_(camAt[0] + 2251, 2.f) && std::fabs(camFov - 29.17f) < .1f && near_(camRot[0], -std::atan2(1.15f, 2.5f) + .08727f)); setTo(CAMERA_BACK, 0); setTo(CAMERA_ZOOM, 100); setTo(CAMERA_TILT, 0); quick(B);
    screen(3440, 1440); run(.1); look(); ok("with LT held, the two buttons on the right", g_shown.size() == 1 && std::fabs(g_shown[0].x + g_shown[0].w - 22 - (1720 + 1280 - 71.7f)) < 1.6f); setTo(CAMERA, 0); Sleep(220); quick(B); look(); ok("cameras off: no camera and no buttons", !rendering && g_shown.empty()); setTo(CAMERA, 1); lt(0); Sleep(220); look(); ok("LT released: the buttons go away", g_shown.empty() && g_img.empty());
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
    cue(false); run(200); setTo(SCORE, 1);
}
static void bets() {
    puts("-- the bet"); using namespace settings; setTo(BET_TIMES, 2); screen(3440, 1440); g_ped[0] = -2251; const int A = core::A;
    const auto play = [&](int stake, bool confirm = true) { sit(stake, 3); look(); run(.1); if (confirm) quick(A); run(.3); cue(false); run(20); };
    ok("the end of the match is heard", endHook != nullptr); cash = 1000; run(1); play(5); ok("the table takes its stake only", cash == 995); gameSays(true); run(2); ok("won: waits for the game to pay", cash == 995); cash += 10; run(1); ok("won: 45 more", cash == 1050); run(40); ok("paid once only", cash == 1050);
    play(10); cash += 20; run(1); gameSays(true); run(1); ok("prize before the notice: 90 more", cash == 1150); play(10); gameSays(false); run(1); ok("lost: checks first", cash == 1140); run(1); ok("lost: 90 less", cash == 1050); play(10); gameSays(true); run(35); ok("no prize: nothing changed", cash == 1040); play(10); gameSays(false); cash += 10; run(15); ok("stake given back: nothing changed", cash == 1040);
    cash -= 7; run(1); cue(true); run(1); cue(false); gameSays(false); run(15); ok("another purchase is not a stake", cash == 1033); cash -= 10; run(310); cue(true); run(1); cue(false); gameSays(false); run(15); ok("an old purchase is not a stake", cash == 1023); play(10); run(200); gameSays(false); run(15); ok("abandoned: nothing changed", cash == 1013);
    play(10); cash -= 5; run(1); gameSays(false); run(12); ok("a drink during the match changes nothing", cash == 1013 - 15 - 90); cash = 40; run(1); play(5); gameSays(false); run(12); ok("never below zero", cash == 0); cash = 500; run(1); setTo(BET, 0); play(5); gameSays(false); run(12); ok("off: only the table's", cash == 495); setTo(BET, 1);
    setTo(BET_TIMES, 4); play(5); gameSays(false); run(12); ok("100x is limited by the wallet", cash == 0); setTo(BET_TIMES, 2); cash = 100; run(1); play(10); walletBusy = true; gameSays(false); run(5); walletBusy = false; run(12); ok("wallet busy: waits", cash == 0); cash = 300; run(1); play(10, false); cash += 20; run(1); gameSays(true); run(12); ok("not confirmed, won: only the table's", cash == 310); play(10, false); gameSays(false); run(12); ok("not confirmed, lost: only the table's", cash == 300); ok("the game still records every match", ends == 15); run(10); cue(false);
}
static void cards() {
    puts("-- the cards"); using namespace settings; using card::BET; using card::SCORE; using card::RESULT; const int A = core::A, L = core::LEFT, R = core::RIGHT; screen(3440, 1440); cash = 1000; run(200); ok("nothing away from the table", kind() == 0 && g_img.empty()); const int c0 = logged("bet: confirmed");
    const auto fixed = [](float x, float y, float w, float h) { return g_shown.size() == 1 && g_shown[0].x == x && g_shown[0].y == y && g_shown[0].w == w && g_shown[0].h == h; };
    sit(10); ok("before the first shot: the bet card, in its place", kind() == BET && fixed(40, 60, 580, 370)); { const int n = g_sent; run(.4); look(); look(); ok("drawn again only when it changes", g_sent == n); } tap(R); ok("right raises the bet", valueOf(BET_TIMES) == 3); tap(L); ok("left lowers it", valueOf(BET_TIMES) == 2); ok("and it is saved", iniInt(L"bet", L"times") == 10); tap(A | R); ok("right with A does not count", valueOf(BET_TIMES) == 2 && kind() == BET); setTo(BET_DPAD, 0); run(.2); tap(R); ok("D-pad option off", valueOf(BET_TIMES) == 2); setTo(BET_DPAD, 1);
    noFocus = true; tap(A); tap(R); noFocus = false; ok("game not in front: nothing counts", kind() == BET && valueOf(BET_TIMES) == 2); menuOpen = 1; tap(A); menuOpen = 0; run(.2); ok("menu open: nothing counts", kind() == BET); tap(A | 0x100); ok("A with another button does not count", kind() == BET); look(); g_press(WORD(A)); Sleep(450); run(.3); ok("the A that ended the pause does not count", kind() == BET); g_press(0); run(.2); ok("nothing confirmed so far", logged("bet: confirmed") == c0);
    tap(A); ok("A confirms: the scoreboard comes", kind() == SCORE && fixed(100, 589, 420, 262) && logged("bet: confirmed, stake 10, 10x, extra 90") >= 1); tap(R); ok("after that the bet is locked", valueOf(BET_TIMES) == 2);
    shot({}, true); ok("worked out: nothing down, the opponent's turn", logged("match: you open, turn opponent (worked out") >= 1); shot({9, 10}, false); ok("the opponent potted stripes: you are on solids", logged("match: you solids, turn opponent (worked out") == 1); shot({}, false); cue(true); run(.6); ok("the opponent missed: your turn", logged("match: you solids, turn you (worked out") == 1); shot({2, 6}, true); ok("the scoreboard stays", kind() == SCORE);
    // the objects of the game's script, in fake memory
    uint8_t* const o = heapOld + 0x900000; const auto u32 = [](uint8_t* p, uint32_t v) { memcpy(p, &v, 4); }; const auto ptr = [](uint8_t* p, const void* v) { memcpy(p, &v, 8); }; uint8_t *const you = o + 0x400, *const opp = o + 0x800, *const rules = o + 0xC00, *const balls = o + 0x1000; static const int type = 0; const auto groups = [&](uint32_t a, uint32_t b) { u32(you + 0x168, a); u32(opp + 0x168, b); };
    const auto states = [&] { for (int i = 0; i < 16; ++i) { uint8_t* e = balls + 0x28 + i * 0x20; u32(e + 0x10, !i ? game::CUE_BALL : i < 8 ? game::SOLIDS : i > 8 ? game::STRIPES : game::ON_EIGHT); u32(e + 0x14, sunk(i) ? game::POTTED : game::ON_TABLE); } };
    ptr(o + 0x160, opp); ptr(o + 0x168, you); ptr(o + 0x170, you); ptr(o + 0x220, rules); for (uint8_t* p : {you, opp}) { ptr(p, &type); ptr(p + 0x278, o); } groups(game::STRIPES, game::SOLIDS); ptr(rules + 0x38, balls); u32(balls + 8, 16); u32(balls + 0x10, 0x20); states();
    run(20); ok("the match is found in the script memory", logged("match: found") == 1); ok("what is there counts more than what was worked out", logged("match: you stripes, turn you (read") == 1); ptr(o + 0x168, opp); run(1); ok("the opponent's turn is read", logged("match: you stripes, turn opponent (read") == 1); { const std::vector<uint8_t> was(o, o + 0x4000); run(2); ok("it only reads", !memcmp(was.data(), o, 0x4000)); }
    { ptr(o + 0x160, (void*)0xDEAD0008ull); run(1); ok("a bad pointer does no harm", kind() == SCORE && !logged("match: error")); ptr(o + 0x160, opp); const void* bad = (void*)0x10; memcpy(gb + game::kHeapNew, &bad, 8); run(8); ok("memory replaced: no harm", kind() == SCORE); memcpy(gb + game::kHeapNew, &heapNew, 8); u32(balls + 0x10, 0xFFFFFFFF); run(8); ok("an impossible size: no harm", kind() == SCORE); u32(balls + 0x10, 0x20); u32(you + 0x168, 0x1234); const int n = logged("match: found"); run(8); ok("an unknown group is refused", kind() == SCORE && logged("match: found") == n); groups(game::SOLIDS, game::STRIPES); ptr(o + 0x168, you); run(40); ok("found again afterwards", logged("match: found") == n + 1); }
    setTo(settings::SCORE, 0); run(.2); ok("scoreboard off: the image is given back", kind() == 0 && g_img.empty()); setTo(settings::SCORE, 1); run(.2); ok("and on again", kind() == SCORE); Sleep(350); ok("game paused: it goes away", kind() == 0);
    cash += 20; run(.3); gameSays(true); run(2); ok("won: the result card", kind() == RESULT && cash == 1100); run(8); ok("which goes away by itself", kind() == 0); cue(true); run(1); ok("the old table does not open again", kind() == 0); cue(false); memset(o, 0, 0x4000);
    cash = 60; sit(10); ok("the bet never passes the wallet", kind() == BET); tap(A); ok("and is locked like that", logged("bet: confirmed, stake 10, 10x, extra 50") == 1); shot({}, true); gameSays(false); run(1); ok("lost: still checking", kind() == 0 && cash == 50); run(1); ok("lost: card and money within 2 seconds", kind() == RESULT && cash == 0); run(9);
    cash = 210; setTo(settings::BET, 0); sit(10); ok("bigger bet off: no card, scoreboard with the stake", kind() == SCORE); tap(A); tap(R); ok("and nothing to confirm", valueOf(BET_TIMES) == 2 && logged("bet: confirmed") == c0 + 2); setTo(settings::BET, 1); run(.6); ok("on before the first shot: the card comes", kind() == BET); shot({}, true); ok("first shot without A: only the stake", kind() == SCORE && logged("first shot without confirming; only the stake counts, 10") >= 1); cue(true); run(.5); tap(A); ok("too late to confirm", logged("bet: confirmed") == c0 + 2); cash += 20; run(.3); gameSays(true); run(2); ok("won without confirming: the short card, only the table's prize", kind() == card::SHORT && cash == 220); run(9); ok("which goes away too", kind() == 0);
    const auto game = [&](bool confirm) { cash = 200; sit(10); if (confirm) tap(A); shot({}, true); };
    game(false); gameSays(false); run(2); ok("lost without confirming: the short card within 2 seconds", kind() == card::SHORT && cash == 190); g_ped[0] += 50; run(5); g_ped[0] -= 50; run(4); ok("walked away after losing: the card does not stay", kind() == 0 && g_img.empty() && cash == 190);
    game(true); gameSays(false); run(2); ok("lost: taken", cash == 100 && kind() == RESULT); cash += 20; run(.6); ok("a late prize: given back, and no card", cash == 210 && kind() == 0); run(12); ok("given back once only", cash == 210);
    game(true); gameSays(false); run(1); cash += 10; run(1); ok("stake back while checking: nothing changed", cash == 200 && kind() == 0); run(9); game(true); gameSays(false); run(2); cash += 3; run(1); ok("small change does not count", cash == 103); run(9); cash += 50; run(1); ok("nor does money that comes later", cash == 153);
    game(true); gameSays(false); run(2); walletBusy = true; run(1); walletBusy = false; cash += 10; run(1); ok("late, with the wallet busy: given back", cash == 200); run(9); setTo(settings::BET, 0); game(false); gameSays(false); run(3); ok("bigger bet off: no card at the end", kind() == 0 && cash == 190); setTo(settings::BET, 1); run(9); setTo(settings::RESULT, 0); game(false); gameSays(false); run(3); ok("result card off: none", kind() == 0); setTo(settings::RESULT, 1); run(9);
    game(true); gameSays(false); run(2); Sleep(350); ok("game paused on the card: it goes away", kind() == 0 && g_img.empty()); run(10); 
    const auto his = [&](std::initializer_list<int> down) { cue(false); rack(); cash = 200; run(130); cash -= 10; run(5); bool none = true; const int c = logged("bet: confirmed"); shot({}, false); none &= kind() == 0; tap(A); tap(R); for (int i = 0; i < 40; ++i) { run(1.5); none &= kind() == 0; } shot(down, false); run(60); none &= kind() == 0; ok("the opponent plays first: no card, A and the D-pad do nothing", none && logged("bet: confirmed") == c && valueOf(BET_TIMES) == 2); };
    his({9}); cue(true); run(1); ok("your first aim: the bet is open", kind() == BET); run(20); ok("and stays open while you aim", kind() == BET); shot({}, true); cue(true); run(1); const int c9 = logged("bet: confirmed"); tap(A); ok("your first shot closes it: only the stake", kind() == SCORE && logged("bet: confirmed") == c9); gameSays(false); run(3); ok("and only the stake is lost", kind() == card::SHORT && cash == 190); cue(false); run(9);
    his({9, 10}); cue(true); run(1); tap(A); ok("confirmed at the first aim: locked", kind() == SCORE && logged("bet: confirmed") == c9 + 1); gameSays(false); run(3); ok("over before your shot, confirmed: it counts", cash == 100 && kind() == RESULT); cue(false); run(9);
    his({9}); cue(true); run(1); cue(false); gameSays(false); run(3); ok("over before your shot, not confirmed: only the stake", cash == 190 && kind() == card::SHORT); run(9); his({9}); gameSays(false); run(12); ok("over before you even aim: only the stake", cash == 190 && kind() == 0);
    const int c1 = logged("bet: confirmed");
    cue(false); rack(); run(130); cash -= 10; run(1); put(9, .5f, -.9f); put(4, -.5f, -.2f); clock(300); run(1); cue(true); run(1); ok("the opponent broke: the card comes at your first turn", kind() == BET); tap(A); ok("and A confirms", kind() == SCORE && logged("bet: confirmed") == c1 + 1); shot({}, true); gameSays(false); run(12); run(9);
    sit(0); ok("no stake seen: scoreboard without a value", kind() == SCORE); g_ped[0] += 50; run(4); ok("far from the table: it goes away", kind() == 0); g_ped[0] -= 50; put(1, 0, 0, false); put(9, 0, 0, false); run(1); ok("came in halfway: the groups are unknown", kind() == SCORE && logged("(already going)") >= 1); cue(false); run(185); ok("abandoned: it goes away", kind() == 0);
    { rack(); const float nan = NAN; memcpy(sim + game::BALL, &nan, 4); cue(true); run(2); ok("impossible positions do no harm", !logged("error")); rack(); cue(false); run(190); const void *list, *none = nullptr; memcpy(&list, gb + game::kTables, 8); cue(true); run(1); memcpy(gb + game::kTables, &none, 8); run(1); ok("the table leaves the memory: it goes away", kind() == 0 && logged("the table left the memory") >= 1); memcpy(gb + game::kTables, &list, 8); cue(false); }
}
static void resolutions() {
    puts("-- every screen"); const int R[][2] = {{1024, 768}, {1280, 720}, {1280, 800}, {1920, 1080}, {1920, 1200}, {2560, 1080}, {2560, 1440}, {2560, 1600}, {3440, 1440}, {3840, 1080}, {3840, 1600}, {3840, 2160}, {5120, 1440}, {5120, 2160}, {7680, 2160}, {7680, 4320}}; cash = 1000; run(200); sit(10); g_trigger(255); run(.3);
    for (int phase = 0; phase < 2; ++phase) {
        const char* const name = phase ? "scoreboard" : "bet card"; const float bw = phase ? 420.f : 580.f, bh = phase ? 262.f : 370.f; bool shape = true, inside = true, size = true, buttons = true;
        if (phase) { look(); run(.06); g_press(core::A); run(.1); g_press(0); run(.4); shot({3}, true); cue(true); run(1); shot({11}, false); cue(true); run(1); }
        for (auto& r : R) for (int wide = 0; wide < 2; ++wide) {
            gb[game::kWideHud] = wide ? 0xEB : 0x76; screen(r[0], r[1]); const float w = float(r[0]), h = float(r[1]), u = h / 1440; run(.1); look(); if (g_shown.size() != 2) { printf("  %s %dx%d: %d images\n", name, r[0], r[1], int(g_shown.size())); inside = false; continue; }
            const auto &c = g_shown[0], &k = g_shown[1]; const float e = c.w / (bw * u); shape &= std::fabs(c.w / bw - c.h / bh) * bw <= 1.3f && std::fabs(k.h / 114 - std::min(u, w / 2560)) * 114 <= 1.2f; inside &= c.x >= 0 && c.y >= 0 && c.x + c.w <= w && c.y + c.h <= h && k.x >= 0 && k.x + k.w <= w && k.y >= 0 && k.y + k.h <= h && c.x + c.w < k.x;
            if (w / h > 1.59f) size &= phase ? e >= .845f : std::fabs(e - 1) < .005f;  // cards as large for the height as on 3440x1440; the scoreboard at least 85% of it
            const float v = std::min(u, w / 2560), edge = w / 2 + (wide ? w : std::min(w, h * 16 / 9)) / 2; buttons &= std::fabs(k.x + k.w - 22 * v - (edge - 71.7f * v)) <= 1.8f && k.y + k.h <= h - (1440 - 1313 + 35) * v && std::fabs(k.y + 91.5f * v - (h - (1440 - 1244) * v)) <= 1.5f; if (r[0] == 3440) inside &= c.x == (phase ? 100 : 40) && c.y == (phase ? 589 : 60) && c.w == bw && c.h == bh;
            if (!wide) printf("  %s %dx%d: %.0f x %.0f, %.0f%% of the full size\n", name, r[0], r[1], c.w, c.h, e * 100); if ((!wide || r[0] == 3440) && r[0] <= 5120 && r[1] <= 1440) wholeScreen(std::string("screen-") + (phase ? "score-" : "bet-") + std::to_string(r[0]) + "x" + std::to_string(r[1]) + (wide ? "-wide" : ""));
        }
        ok(std::string(name) + ": never flattened or stretched", shape); ok(std::string(name) + ": inside the screen", inside); ok(std::string(name) + ": large enough", size); ok(std::string(name) + ": the camera buttons in their place", buttons);
    }
    gb[game::kWideHud] = 0x76; g_trigger(0); cue(false); run(190); Sleep(220); look();
}
static void languages(HMODULE dll) {
    puts("-- thirteen languages"); core::g_module = dll; core::g_base = nullptr; static ink::Sheet s;
    for (int l = 0; l < shared_menu::LANGUAGES; ++l) {
        const std::string c = shared_menu::kCodes[l]; ink::g_smallest = 1; bool all = true; for (int t = 0; t < lang::TEXTS; ++t) all &= lang::kText[l][t] && lang::kText[l][t][0]; int longest = 0; for (int i = 0; i < settings::COUNT; ++i) longest = std::max(longest, int(wcslen(lang::text(i * 2 + 1, l))));
        const auto one = [&](int kind, const char* name, card::Content f) { f.kind = kind; s.clear(card::widthOf(kind), card::heightOf(kind), 1, l); kind == card::BET ? card::bet(s, f) : kind == card::SCORE ? card::score(s, f) : card::result(s, f); saveTga("card-" + c + "-" + name, s.w, s.h, s.px); };
        card::Content f; f.times = 2; f.stake = 10; f.worth = 100; f.dpad = true; one(card::BET, "1bet", f); f.dpad = false; f.times = 4; f.stake = 1000; f.worth = 100000; one(card::BET, "2menu", f); f.won = true; f.stake = 10; f.extra = 90; one(card::RESULT, "3won", f); f.won = false; f.stake = -1000; f.extra = -99000; one(card::RESULT, "4lost", f); f.stake = -10; f.extra = 0; one(card::SHORT, "blost", f); f.won = true; f.stake = 10; one(card::SHORT, "bwon", f);
        f.worth = 100; f.balls = 0xFFFF; f.group = 0; f.turn = 0; one(card::SCORE, "5open", f); f.group = 1; f.balls = 0xFABA; one(card::SCORE, "6solids", f); f.group = 2; f.turn = 1; one(card::SCORE, "7stripes", f); f.group = 1; f.balls = 0xF900; f.turn = 0; one(card::SCORE, "8eight", f); f.group = -1; f.worth = -1; f.balls = 0xFABA; one(card::SCORE, "9unknown", f);
        const float w = card::hintWidth(s); s.clear(w, 114, 1, l); card::hints(s, w); saveTga("card-" + c + "-ahints", s.w, s.h, s.px); printf("  %s: tightest text at %.0f%%, longest help %d, buttons %.0f wide\n", c.c_str(), ink::g_smallest * 100, longest, w); ok(c + ": every text is there and fits", all && ink::g_smallest > .6f && w < 560 && longest < 230);
    }
    ink::g_pen.close();
}
static void together() {
    puts("-- the MODS page, with NO RUBBERBANDING"); const auto entries = [] { int n = 0; for (auto& m : g_mods) n += m->hasEntry; return n; }; const auto host = []() -> Mod* { for (auto& m : g_mods) if (m->hasEntry) return m.get(); return nullptr; }; const std::wstring P = MOD_WIDE(MOD_FILE) L".asi", N = L"NoRubberbanding.asi", O = L"old\\NoRubberbanding.asi"; const auto there = [](const std::wstring& f) { return GetFileAttributesW((g_dir + f).c_str()) != INVALID_FILE_ATTRIBUTES; }; const auto page = [](int b) { g_press(WORD(b)); look(); g_press(0); look(); }; screen(3440, 1440);
    const auto open = [&](Mod* m) { m->entry.on_select(nullptr, vise_handle_t{}); look(); look(); };
    iniFile(""); Mod* p = load(P); run(1); ok("alone: one entry, MODS", entries() == 1 && p->label == "MODS"); open(p); ok("the page opens and holds the controller", p->active && g_mask() == 0xFFFF && g_shown.size() >= 4); wholeScreen("page-en"); page(core::A); ok("a switch changes and is saved", valueOf(settings::BET) == 0 && iniInt(L"bet", L"bigger_bet") == 0); page(core::X); look(); ok("back to its default", valueOf(settings::BET) == 1); page(core::DOWN); page(core::RIGHT); ok("the list of bets", valueOf(settings::BET_TIMES) == 3 && iniInt(L"bet", L"times") == 25); page(core::X); page(core::B); look(); ok("B closes it", !p->active && !g_mask()); drop(p); g_img.clear();
    static const char* const locales[][2] = {{"pt-br", "pt"}, {"es-es", "es"}, {"es-mx", "es-419"}, {"fr-fr", "fr"}, {"it-it", "it"}, {"de-de", "de"}, {"pl-pl", "pl"}, {"ru-ru", "ru"}, {"ja-jp", "ja"}, {"ko-kr", "ko"}, {"zh-cn", "zh"}, {"zh-tw", "zh-tw"}, {"sv-se", "unknown"}}; const uint32_t english = g_language; iniFile("[page]\r\nlanguage=fr\r\n");  // a language in the file means nothing
    for (auto& c : locales) { g_language = shared_menu::hash(c[0]); const std::string line = std::string(", using ") + (strcmp(c[1], "unknown") ? std::string(c[1]) + "\r" : "en (not one of ours)"); p = load(P); run(1); open(p); wholeScreen(std::string("page-") + c[1]); ok(std::string("the game in ") + c[0] + ": the page and the cards follow", logged(line.c_str()) == 1); page(core::B); look(); drop(p); g_img.clear(); } g_language = english; iniFile("");
    if (!there(N)) { puts("skipped: obj\\test\\plugins\\NoRubberbanding.asi is not here"); return; }
    for (int order = 0; order < 2; ++order) {
        const std::string o = order ? "race mod first: " : "pool mod first: "; Mod* n; if (order) { n = load(N); p = load(P); } else { p = load(P); n = load(N); } run(8); ok(o + "a single entry, MODS", entries() == 1 && host()->label == "MODS"); ok(o + "always the same mod has it", host() == n);
        open(host()); if (!order) wholeScreen("page-both"); page(0x200); page(core::A); ok(o + "the pool settings are in their tab", valueOf(settings::BET) == 0 && iniInt(L"bet", L"bigger_bet") == 0); page(core::X); page(core::B); look(); ok(o + "closes", !host()->active && !g_mask()); cash = 1000; sit(10, 5); ok(o + "the card works with both", kind() == card::BET); cue(false); run(200); drop(n); run(8); ok(o + "the race mod leaves: the pool mod takes the entry", entries() == 1 && host() == p); drop(p); g_img.clear();
    }
    if (!there(O)) { puts("skipped: obj\\test\\plugins\\old\\NoRubberbanding.asi is not here"); return; }
    for (int order = 0; order < 2; ++order) { const std::string o = order ? "old race mod first: " : "with the old race mod: "; Mod* n; if (order) { n = load(O); p = load(P); } else { p = load(P); n = load(O); } run(8); ok(o + "two entries with different names", entries() == 2 && n->label == "MODS" && p->label == MOD_NAME); open(p); page(core::A); ok(o + "our page works", valueOf(settings::BET) == 0); page(core::X); page(core::B); look(); look(); ok(o + "and lets go", !p->active && !g_mask()); drop(n); drop(p); g_img.clear(); }
}
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0); wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); *wcsrchr(p, L'\\') = 0; g_dir = std::wstring(p) + L"\\plugins\\"; if (argc > 2 && !strcmp(argv[1], "pictures")) { const std::string f = argv[2]; g_pictures.assign(f.begin(), f.end()); }
    const HMODULE pad = LoadLibraryW((std::wstring(p) + L"\\xinput1_4.dll").c_str()); g_press = (void (*)(WORD))GetProcAddress(pad, "press"); g_trigger = (void (*)(int))GetProcAddress(pad, "trigger"); g_unplug = (void (*)(int))GetProcAddress(pad, "unplug"); g_mask = (int (*)())GetProcAddress(pad, "maskNow"); makeGame();
    g_draw.size = sizeof g_draw; g_draw.create_canvas = [](void*, uint32_t w, uint32_t h) -> uint32_t { if (w > 1024 || h > 1024 || g_img.size() >= 16) { ok("images up to 1024 pixels, 16 at most", false); return 0; } g_img[g_next] = {int(w), int(h), std::vector<uint8_t>(size_t(w) * h * 4)}; return g_next++; }; g_draw.destroy_canvas = [](void*, uint32_t id) { g_img.erase(id); };
    g_draw.update_canvas = [](void*, uint32_t id, const uint8_t* s, size_t, uint32_t stride) -> int32_t { auto& i = g_img[id]; ++g_sent; for (int y = 0; y < i.h; ++y) memcpy(&i.px[size_t(y) * i.w * 4], s + size_t(y) * stride, size_t(i.w) * 4); return 1; }; g_draw.draw_canvas = [](void*, uint32_t id, float x, float y, float w, float h, float, float, float, float) -> int32_t { if (!g_img.count(id)) return 0; g_shown.push_back({id, x, y, w, h}); return 1; };
    g_draw.draw_line = [](void*, float a, float b, float c, float d, float, float, float, float alpha, float w) { g_pieces.push_back({a, b, c, d, alpha, w, alpha}); }; g_draw.draw_rect = [](void*, float x, float y, float w, float, float, float, float, float a, float) { g_dot = w; g_dotA = a; g_dotX = x + w / 2; g_dotY = y + w / 2; };
    iniFile(""); Mod* m = load(MOD_WIDE(MOD_FILE) L".asi"); run(1); ok("the settings are on the page", section() && section()->count(nullptr) == settings::COUNT); for (int i = 0; i < settings::COUNT; ++i) if (valueOf(i) != settings::kAll[i].def) ok("defaults with an empty file", false);
    lines(); cameras(); bets(); cards(); resolutions(); languages(m->dll); ok("every call had the right arguments", !g_errors); refuseCam = true; put(0, 0, 0); put(3, 0, .5f); cue(true); g_trigger(255); run(.5); quick(core::B); ok("VISE refuses the camera: it stays off, the rest goes on", !rendering && logged("camera: VISE refused") == 1); refuseCam = false; g_trigger(0); cue(false); drop(m); ok("nothing is left", g_mods.empty() && !endHook); g_img.clear();
    iniFile("[bet]\r\ntimes=7\r\n[line]\r\nlength_cm=9999\r\nwidth=-5\r\n"); m = load(MOD_WIDE(MOD_FILE) L".asi"); run(1); ok("wrong values in the file are corrected", valueOf(settings::BET_TIMES) == 2 && valueOf(settings::LINE_LENGTH) == 260 && valueOf(settings::LINE_WIDTH) == 30); drop(m); iniFile("");
    build = 1; m = load(MOD_WIDE(MOD_FILE) L".asi"); cash = 100; put(0, 0, -.5f); cue(true); run(3); look(); ok("another build of the game: it stays off", !endHook && g_lines.empty() && logged("unsupported game build") == 1); drop(m); build = game::kTimestamp; cue(false);
    hookResult = VISE_ERR_ALREADY_REGISTERED; m = load(MOD_WIDE(MOD_FILE) L".asi"); cash = 100; sit(10, 5); ok("another mod has the end of the match: no bet, the scoreboard stays", kind() == card::SCORE && logged("not available") == 1); drop(m); hookResult = VISE_OK; cue(false); g_img.clear(); together();
    printf("\n%d passed, %d failed\n", g_ok, g_bad); return g_bad != 0;
}
