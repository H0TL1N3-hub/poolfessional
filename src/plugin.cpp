// POOLFESSIONAL: a better game of pool in GTA VI on PC, as a VISE plugin. MIT licence, see LICENSE and THIRD_PARTY.md.
#include "climb.h"
#include "match.h"
#include "page.h"

namespace {
vise_handle_t g_tick{}, g_hud{};
bool g_hasHud = false;
int g_phase = 0;  // 0 waiting for the game, 1 running, 2 another build of the game, 3 stopped after an error
void VISE_CALL onDraw(void*, const vise_draw_api_v1* d) { if (g_phase == 1) { table::draw(d); card::draw(d); } }
void frame(double dt) {
    if (g_phase == 0) {
        if (!core::capability("natives") || !core::findPlayer()) { shared_menu::tick(dt); return; }
        g_phase = core::findGame() ? 1 : 2;
    }
    shared_menu::tick(dt);
    if (g_phase != 1 || !core::findPlayer()) { core::g_refused = false; return; }
    core::g_refused = false;
    table::tick(dt); bet::tick(dt); match::tick(dt); camera::tick(dt); climb::tick(dt);
}
bool frameSafely(double dt) { __try { frame(dt); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void VISE_CALL onTick(void*, double dt) {
    if (g_phase == 3 || frameSafely(dt)) return;
    g_phase = 3; shared_menu::stop();  // the settings would do nothing now; another mod may take the MODS entry over
    core::log("unexpected error: switched off until the game restarts");
}
bool releaseCamera() { __try { camera::release(); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
}  // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    if (!host || !info || host->abi_major != VISE_ABI_MAJOR || !host->register_tick || !host->invoke_native) return VISE_ERR_ABI_MISMATCH;
    core::start(host); core::log(MOD_NAME " " MOD_VERSION " by " MOD_AUTHOR);
    settings::load(); page::start();
    g_hasHud = host->abi_minor >= 4 && host->register_hud && host->register_hud(host->ctx, onDraw, nullptr, &g_hud) == VISE_OK;
    if (!g_hasHud) core::log("screen: VISE did not allow drawing; no line and no cards");
    const auto s = [](const char* t) { return vise_str_view_t{t, strlen(t)}; };
    info->size = sizeof *info; info->abi_major = VISE_ABI_MAJOR; info->abi_minor = 1; info->name = s(MOD_FILE); info->version = s(MOD_VERSION); info->author = s(MOD_AUTHOR);
    return host->register_tick(host->ctx, onTick, nullptr, &g_tick);
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    host->unregister_tick(host->ctx, g_tick);
    if (g_hasHud) host->unregister_hud(host->ctx, g_hud);
    if (g_phase == 1) { releaseCamera(); climb::stop(); }
    bet::stop(); shared_menu::stop(); card::stop(); core::stopWriter();
}
BOOL WINAPI DllMain(HINSTANCE self, DWORD why, void*) {
    if (why == DLL_PROCESS_ATTACH) { core::g_module = self; DisableThreadLibraryCalls(self); }
    return TRUE;
}
