// This mod's part of the MODS page in the pause (Start) menu. The page itself is in shared_menu.h, the same for every mod that uses it.
#pragma once
#include "languages.h"
#include "settings.h"
namespace page {
int groupOf(int i) { using namespace settings; return i == VALUE ? lang::G_BET : i == SCORE ? lang::G_SCREEN : i == LINE ? lang::G_AIM : i == CAMERA ? lang::G_CAMERA : -1; }
const hm_section_v1 kSection = {sizeof(hm_section_v1), 0, MOD_ID, nullptr,
    [](void*, const char*) -> const wchar_t* { return MOD_WIDE(MOD_NAME); },
    [](void*) -> int32_t { return settings::COUNT; },
    [](void*, int32_t i, const char* code, hm_item_v1* o) -> int32_t {
        if (i < 0 || i >= settings::COUNT) return 0;
        const auto& k = settings::kAll[i]; const int l = lang::find(code), g = groupOf(i); o->kind = k.kind; o->lo = k.lo; o->hi = k.hi; o->step = k.step; o->def = k.def;
        const bool locked = i == settings::VALUE && settings::g_locked;
        o->name = lang::text(lang::PAGE + i * 2, l); o->help = lang::text(locked ? int(lang::IN_PROGRESS) : lang::PAGE + i * 2 + 1, l); o->group = g < 0 ? nullptr : lang::text(g, l); return 1; },
    [](void*, int32_t i) -> int32_t { return i >= 0 && i < settings::COUNT ? settings::g_value[i].load() : 0; },
    [](void*, int32_t i, int32_t v) { settings::set(i, v); },
    [](void*, int32_t i) -> uint32_t { return i == settings::VALUE && settings::g_locked ? HM_LOCKED : 0; },
    [](void*, int32_t i, int32_t v, const char* code) -> const wchar_t* {
        static const wchar_t* const t[] = {nullptr, L"$50", L"$100", L"$250", L"$500", L"$1000"};
        return i != settings::VALUE || v < 0 || v >= settings::VALUES ? nullptr : v ? t[v] : lang::text(lang::OFF, lang::find(code)); }};
void start() {
    shared_menu::Options o; o.host = core::g_host; o.section = &kSection; o.log = [](const char* t) { core::log("%s", t); };
    o.row = core::readInt(L"page", L"start_row", 1, 0, 1) != 0; o.label = core::readText(L"page", L"menu_label", L""); o.key = core::readText(L"page", L"open_key", L"PageDown");
    shared_menu::start(o);
}
}  // namespace page
