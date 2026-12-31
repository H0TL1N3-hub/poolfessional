// The table's stake. The game takes and pays its own; when the match ends this pays or takes the difference, once, so that the match is worth the value
// chosen in the menu. Nothing here waits for you to aim: the opponent may break, pot the 8 or clear the table.
//   the start: money leaves the wallet while you are at a table. The value is fixed at that moment.
//   the end:   the game's own statistic says who won, and it has to agree with the wallet: won = the prize came in, lost = nothing came in.
//              If they do not agree, nothing is changed.
#pragma once
#include "table.h"
namespace bet {
using namespace settings;
constexpr float AT_ONCE = 30, NO_MATCH = 120, FORGOTTEN = 180;  // seconds: from paying to being at a table; from paying to a sign of the match; without the cue and with the balls still
constexpr int64_t LEAST = 5, MOST = 1000;                       // what a table may charge: multiples of 5
std::atomic<int> g_ended{0};                   // 0 nothing, 1 lost, 2 won
std::atomic<bool> g_endedForMatch{false};      // the same notice, for match.h
struct Bill { int result; int64_t total; };       // what really came in or went out
Bill g_bill{};
int g_bills = 0;
void (*g_original)(void*) = nullptr;
vise_handle_t g_hook{};
uint64_t g_addCash = 0;
bool g_tried = false, g_ready = false, g_error = false, g_hooked = false;
int64_t g_cash = -1, g_left = 0, g_stake = 0, g_extra = 0, g_came = 0;  // g_stake: what the table charged for the match going on, 0 = none
bool g_sure = false;                           // the match was seen: until then it could have been another purchase next to a table
const uint8_t* g_racked = nullptr;             // the table where the 15 balls were waiting after the charge
float g_wait = 0, g_tLeft = 0, g_tCame = 0, g_idle = 0, g_tEnd = 0, g_age = 0, g_away = 0, g_sum = 0;
int g_settling = 0;
// A loss is settled quickly. If the prize or the stake comes in after that (up to 10 s from the end), what was taken goes back and the card goes away.
constexpr float CHECK = 1.5f, LATE = 10;
struct Back { int64_t stake, taken; float left; bool due; };
Back g_back{};

void readEnd(void* c) { __try { const uint64_t* a = *reinterpret_cast<const uint64_t* const*>(c); g_ended = uint32_t(a[1]) ? 2 : 1; g_endedForMatch = true; } __except (EXCEPTION_EXECUTE_HANDLER) {} }
void detour(void* c) { readEnd(c); g_original(c); }

int64_t wallet(int64_t change) {  // 0 only asks; -1 = no answer
    core::g_refused = false; const int64_t r = int64_t(core::call(g_addCash, {game::WALLET, uint64_t(change)}));
    const bool bad = core::g_refused; core::g_refused = false; return bad ? -1 : r;
}
int64_t extraFor(int64_t stake) {  // the largest value that is not above the chosen one and that the wallet covers; never below the table's own
    for (int i = get(VALUE); i > 0; --i) if (kValues[i] > stake && kValues[i] - stake <= g_cash) return kValues[i] - stake;
    return 0;
}
void over() { g_stake = g_extra = g_came = 0; g_settling = 0; g_idle = g_age = g_away = 0; g_sure = false; g_racked = nullptr; settings::g_locked = false; }
void open(int64_t stake) {
    over(); g_back = {}; g_stake = stake;  // from here on, money that comes in belongs to this match
    g_extra = extraFor(stake); settings::g_locked = true;
    core::log("bet: the table took %lld, chosen %d, the match is worth %lld", static_cast<long long>(stake), kValues[get(VALUE)], static_cast<long long>(stake + g_extra));
}
void settle(float dt) {
    g_tEnd += dt; const bool prize = g_came >= g_stake && g_stake > 0;
    if (!prize && g_tEnd < (g_settling == 2 ? 30 : CHECK)) return;  // gives the game time to pay
    if ((g_settling == 2) != prize) { core::log("bet: the result and the wallet do not agree (%s, %lld came in); nothing changed", g_settling == 2 ? "won" : "lost", static_cast<long long>(g_came)); return over(); }
    const int64_t change = g_settling == 2 ? g_extra : -std::min(g_extra, g_cash), now = wallet(change);
    if (now < 0) { if (g_tEnd > 60) { core::log("bet: the wallet did not answer; nothing changed"); over(); } return; }
    core::log("bet: %s, stake %lld, extra %lld, wallet %lld -> %lld", g_settling == 2 ? "won" : "lost", static_cast<long long>(g_stake), static_cast<long long>(change), static_cast<long long>(g_cash), static_cast<long long>(now));
    g_bill = {g_settling, (g_settling == 2 ? g_came - g_stake : -g_stake) + now - g_cash}; ++g_bills;
    if (g_settling == 1) g_back = {g_stake, g_cash - now, LATE - g_tEnd, false};
    g_cash = now; over();
}
void undo() {  // the table's money came in although the game said you lost
    const int64_t now = g_back.taken ? wallet(g_back.taken) : g_cash;
    if (now < 0) return;  // again in the next step
    core::log("bet: the table's money came in after the loss; %lld given back", static_cast<long long>(g_back.taken)); g_cash = now; g_back = {}; g_bill = {}; ++g_bills;
}
void signs(const uint8_t* cue, const uint8_t* at, float dt) {  // is this really a match? The cue in your hand, the break, or the script's own match (match.h)
    g_age += dt; g_away = at ? 0 : g_away + dt;
    if (cue) g_sure = true;
    else if (at) {
        if (table::racked(at)) g_racked = at;
        else if (at == g_racked) { int n = 0; for (uint32_t b = table::onTable(at) & 0xFFFE; b; b &= b - 1) ++n; if (n >= 8) g_sure = true; }
    }
    if (!g_sure && (g_age > NO_MATCH || g_away > 10)) { core::log("bet: no match after that; it was another purchase"); over(); }
}
void step(float dt) {
    const int64_t s = wallet(0);
    if (s < 0) return;
    const uint8_t *const cue = table::withCue(), *const at = cue ? cue : table::yours();
    g_tLeft += dt; g_tCame += dt;
    if (g_cash >= 0 && s != g_cash) {
        const int64_t d = s - g_cash; g_cash = s;
        if (d < 0) { g_left = -d; g_tLeft = 0; }
        else if (g_back.left > 0 && d >= g_back.stake) g_back.due = true;
        else if (g_stake && !g_sure && d == g_stake) { core::log("bet: the table gave the stake back"); over(); }
        else if (g_stake) { g_came = d; g_tCame = 0; }
    }
    g_cash = s; g_back.left -= dt;
    if (g_back.due) undo();
    if (g_left && !g_settling) {  // the last charge before the match is the one that counts; during a match it is something else
        if (g_tLeft > AT_ONCE || g_left < LEAST || g_left > MOST || g_left % 5 || g_sure) g_left = 0;
        else if (at) { const int64_t stake = g_left; g_left = 0; open(stake); }
    }
    if (const int end = g_ended.exchange(0)) {
        core::log("bet: the match ended (%s), stake %lld", end == 2 ? "won" : "lost", static_cast<long long>(g_stake));
        if (g_stake && !g_settling) { g_settling = end; g_tEnd = 0; if (g_tCame > 10) g_came = 0; }
    }
    if (g_settling) return settle(dt);
    if (!g_stake) return;
    if (!g_sure) return signs(cue, at, dt);
    const float sum = at ? table::sum(at) : 0; const bool moving = at && std::fabs(sum - g_sum) > 1e-4f; g_sum = sum;
    if ((g_idle = cue || moving ? 0 : g_idle + dt) > FORGOTTEN) { core::log("bet: match abandoned; nothing changed"); over(); }
}
bool stepSafely(float dt) { __try { step(dt); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void tick(double dt) {
    if (g_error) return;
    static double again = 0; static int tries = 0;
    if (!g_tried && (again -= dt) <= 0) {
        g_tried = true; const auto* h = core::g_host; const char n[] = "VISE::_ADD_CASH"; int r = -1;
        const bool cash = h->resolve_native_name && h->resolve_native_name(h->ctx, vise_str_view_t{n, sizeof n - 1}, &g_addCash) == VISE_OK && g_addCash;
        if (cash && h->abi_minor >= 6 && h->register_hook) {
            vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = game::kGameEnded; d.detour = reinterpret_cast<void*>(detour); d.original = reinterpret_cast<void**>(&g_original);
            d.expected = game::kGameEndedFirst; d.expected_len = sizeof game::kGameEndedFirst; r = h->register_hook(h->ctx, &d, &g_hook);
        }
        if (r == VISE_ERR_UNAVAILABLE && ++tries < 10) { g_tried = false; again = 2; return; }  // VISE asks to try again
        g_ready = g_hooked = r == VISE_OK; core::log("bet: wallet %s, end of the match %s (%d)", cash ? "ready" : "not available", g_ready ? "ready" : "not available", r);
    }
    if (!g_ready || (g_wait += float(std::max(0.0, dt))) < 0.25f) return;
    const float t = g_wait; g_wait = 0;
    if (!stepSafely(t)) { g_error = true; over(); core::log("bet: error, off until the game restarts"); }
}
void stop() { if (g_hooked && core::g_host->unregister_hook) core::g_host->unregister_hook(core::g_host->ctx, g_hook); g_hooked = g_ready = false; over(); }
}  // namespace bet
