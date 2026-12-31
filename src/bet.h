// The bigger bet. The game takes and pays its own stake; this pays or takes the difference, once, when the match ends.
// The stake is the last money that left the wallet before your first aim. The result is the one the game records in its own statistic, and it has to
// agree with the wallet: won = the prize came in, lost = nothing came in. If they do not agree, nothing is changed.
#pragma once
#include "table.h"
namespace bet {
using namespace settings;
constexpr float FRESH = 300, FORGOTTEN = 180;  // seconds from paying to your first aim (the opponent may break and go on playing); nobody aims for this long: the match is over
std::atomic<int> g_ended{0};                   // 0 nothing, 1 lost, 2 won
std::atomic<bool> g_endedForMatch{false};      // the same notice, for match.h
struct Bill { int result; int64_t stake, extra; bool bigger; };  // what really came in or went out
Bill g_bill{};
int g_bills = 0, g_locked = -1;                // g_locked: the choice that was confirmed; -1 = only the stake
void (*g_original)(void*) = nullptr;
vise_handle_t g_hook{};
uint64_t g_addCash = 0;
bool g_tried = false, g_ready = false, g_error = false, g_hooked = false;
int64_t g_cash = -1, g_left = 0, g_stake = 0, g_extra = 0, g_came = 0;
float g_wait = 0, g_tLeft = 0, g_tCame = 0, g_idle = 0, g_tEnd = 0;
int g_settling = 0;
// A loss is settled quickly. If the prize or the stake comes in after that (up to 10 s from the end), what was taken goes back and the card goes away.
constexpr float CHECK = 1.5f, LATE = 10;
struct Back { int64_t stake, taken; float left; bool due; };
Back g_back{};
bool g_asking = false;                         // the card is up: the bigger bet only counts if A confirms it before the first shot

void readEnd(void* c) { __try { const uint64_t* a = *reinterpret_cast<const uint64_t* const*>(c); g_ended = uint32_t(a[1]) ? 2 : 1; g_endedForMatch = true; } __except (EXCEPTION_EXECUTE_HANDLER) {} }
void detour(void* c) { readEnd(c); g_original(c); }

int64_t wallet(int64_t change) {  // 0 only asks; -1 = no answer
    core::g_refused = false; const int64_t r = int64_t(core::call(g_addCash, {game::WALLET, uint64_t(change)}));
    const bool bad = core::g_refused; core::g_refused = false; return bad ? -1 : r;
}
int64_t offer() { return std::min(g_stake * (kTimes[get(BET_TIMES)] - 1), g_cash); }  // never more than you have
bool confirm() {
    if (!g_asking || !on(BET) || !g_stake || g_settling || g_cash < 0) return false;
    g_asking = false; g_locked = get(BET_TIMES); g_extra = offer();
    core::log("bet: confirmed, stake %lld, %dx, extra %lld", static_cast<long long>(g_stake), kTimes[g_locked], static_cast<long long>(g_extra)); return true;
}
// Your first shot closes the bet. The match is only followed from your first aim on (match.h): when the opponent breaks, the bet stays open until then.
// No card before that: away from the aim the game uses A for its own "try again" and D-pad right for its own scoreboard.
void firstShot() {
    if (!g_asking) return;
    g_asking = false; if (on(BET)) core::log("bet: first shot without confirming; only the stake counts, %lld", static_cast<long long>(g_stake));
}
void over() { g_asking = false; g_locked = -1; g_stake = g_extra = g_came = 0; g_settling = 0; g_idle = 0; }
void settle(float dt) {
    g_tEnd += dt; const bool prize = g_came >= g_stake && g_stake > 0;
    if (!prize && g_tEnd < (g_settling == 2 ? 30 : CHECK)) return;  // gives the game time to pay
    if ((g_settling == 2) != prize) { core::log("bet: the result and the wallet do not agree (%s, %lld came in); nothing changed", g_settling == 2 ? "won" : "lost", static_cast<long long>(g_came)); return over(); }
    const int64_t change = g_settling == 2 ? g_extra : -std::min(g_extra, g_cash), now = wallet(change);
    if (now < 0) { if (g_tEnd > 60) { core::log("bet: the wallet did not answer; nothing changed"); over(); } return; }
    core::log("bet: %s, stake %lld, extra %lld, wallet %lld -> %lld", g_settling == 2 ? "won" : "lost", static_cast<long long>(g_stake), static_cast<long long>(change), static_cast<long long>(g_cash), static_cast<long long>(now));
    g_bill = {g_settling, g_settling == 2 ? g_came - g_stake : -g_stake, now - g_cash, g_locked >= 0}; ++g_bills;
    if (g_settling == 1) g_back = {g_stake, g_cash - now, LATE - g_tEnd, false};
    g_cash = now; over();
}
void undo() {  // the table's money came in although the game said you lost
    const int64_t now = g_back.taken ? wallet(g_back.taken) : g_cash;
    if (now < 0) return;  // again in the next step
    core::log("bet: the table's money came in after the loss; %lld given back", static_cast<long long>(g_back.taken)); g_cash = now; g_back = {}; g_bill = {}; ++g_bills;
}
void step(float dt) {
    const int64_t s = wallet(0);
    if (s < 0) return;
    g_tLeft += dt; g_tCame += dt;
    if (g_cash >= 0 && s != g_cash) { const int64_t d = s - g_cash; if (d < 0) { g_left = -d; g_tLeft = 0; } else { if (g_back.left > 0 && d >= g_back.stake) g_back.due = true; if (g_stake) { g_came = d; g_tCame = 0; } } }
    g_cash = s; g_back.left -= dt;
    if (g_back.due) undo();
    if (const int end = g_ended.exchange(0)) {
        core::log("bet: the match ended (%s), stake %lld", end == 2 ? "won" : "lost", static_cast<long long>(g_stake));
        if (g_stake) { g_settling = end; g_tEnd = 0; if (g_tCame > 10) g_came = 0; }
    }
    if (g_settling) return settle(dt);
    const bool aim = table::withCue() != nullptr;
    if (g_stake) { if ((g_idle = aim ? 0 : g_idle + dt) > FORGOTTEN) { core::log("bet: match abandoned; nothing changed"); over(); } return; }
    if (!aim || !g_left) return;
    const int64_t d = g_left; g_left = 0;
    if (g_tLeft > FRESH || d < 5 || d > 1000 || d % 5) return;
    g_stake = d; g_idle = 0; g_came = g_extra = 0; g_locked = -1; g_asking = true;
    core::log("bet: stake %lld, %s", static_cast<long long>(d), on(BET) ? "waiting to be confirmed" : "bigger bet off");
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
    if (!stepSafely(t)) { g_error = true; g_asking = false; core::log("bet: error, off until the game restarts"); }
}
void stop() { if (g_hooked && core::g_host->unregister_hook) core::g_host->unregister_hook(core::g_host->ctx, g_hook); g_hooked = g_ready = false; }
}  // namespace bet
