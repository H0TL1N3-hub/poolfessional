// With the cue in your hand the game can offer to climb the table: the button is one of the cameras, and the cue is dropped. A bug of the game, seen
// at a corner of one table. While you hold the cue the game's own switch for it is on ("no climbing"); it goes back as soon as you put the cue down.
#pragma once
#include "table.h"

namespace climb {
constexpr uint64_t NO_CLIMBING = 528;  // ePedScriptConfigFlags of build 1.0.2.1
uint64_t g_ped[2] = {};  // who has it on because of us
bool g_set = false, g_off = false;
float g_without = 0;     // seconds without the cue
bool refused() { const bool r = core::g_refused; core::g_refused = false; return r; }
void restore() {
    if (!g_set) return;
    g_set = false;
    if (core::call(game::DOES_ENTITY_EXIST, {g_ped[0], g_ped[1]}) & 0xFF) core::call(game::SET_PED_CONFIG_FLAG, {g_ped[0], g_ped[1], NO_CLIMBING, 0});
    refused();
}
void step(float dt) {
    if (g_off) return;
    if (g_set && (g_ped[0] != core::g_ped[0] || g_ped[1] != core::g_ped[1])) restore();  // you play as somebody else now
    g_without = table::withCue() ? 0 : g_without + dt;
    if (g_without > 1) return restore();
    if (g_set || g_without > 0) return;
    core::g_refused = false;
    const bool already = core::call(game::GET_PED_CONFIG_FLAG, {core::g_ped[0], core::g_ped[1], NO_CLIMBING}) & 0xFF;
    if (!refused() && already) return;  // the game itself does not want it now
    core::call(game::SET_PED_CONFIG_FLAG, {core::g_ped[0], core::g_ped[1], NO_CLIMBING, 1});
    if (refused()) { g_off = true; core::log("table: VISE refused the switch for climbing"); return; }
    g_ped[0] = core::g_ped[0]; g_ped[1] = core::g_ped[1]; g_set = true;
}
bool stepSafely(float dt) { __try { step(dt); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void tick(double dt) { if (!stepSafely(float(dt))) { g_off = true; core::log("table: error with the switch for climbing, off until the game restarts"); } }
bool stop() { __try { restore(); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
}  // namespace climb
