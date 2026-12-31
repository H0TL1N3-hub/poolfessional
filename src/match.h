// Follows the match and decides which card is on the screen. The balls left come from where they are. The groups and the turn are read, never written,
// from the objects of the game's pool script; when those are not found, they are worked out from what happens on the table with the same rules.
// The objects and the rules follow the notes of Pool+ (see THIRD_PARTY.md). The object of the match is looked for in the script memory, 512 KB a frame.
#pragma once
#include "bet.h"
#include "card.h"
#include "camera.h"
namespace match {
using namespace settings; using core::copy;
constexpr uint64_t PIECE = 0x10000, OVERLAP = 0x178;
// ---- what the game's script knows ----
struct Seen { uint64_t match; int turn; uint32_t group[2], balls; uint8_t over; };  // turn and group: 0 you, 1 the opponent
struct { uint64_t from, to; } g_area[2];
int g_areas = 0, g_inArea = 0, g_bestError = 99, g_rounds = 0, g_refusals = 0;
uint64_t g_at = 0, g_match = 0, g_best = 0;
float g_rest = 0, g_crooked = 0, g_against = 0;
bool inside(uint64_t p, uint64_t n) { for (int i = 0; i < g_areas; ++i) if (!(p & 7) && p >= g_area[i].from && p < g_area[i].to && n <= g_area[i].to - p) return true; return false; }
bool findAreas() {
    uint64_t now = 0, old = 0, n = 0; const uint64_t b = reinterpret_cast<uint64_t>(core::g_base); g_areas = 0;
    if (!copy(b + game::kHeapNew, &now, 8) || !copy(b + game::kHeapOld, &old, 8) || !copy(b + game::kHeapSize, &n, 8)) return false;
    if (now < 0x10000 || old < 0x10000 || ((now | old) & 7) || now > game::POINTER - game::HEAP_MAX || old > game::POINTER - game::HEAP_MAX || n < 0x1000 || n > game::HEAP_MAX) return false;
    g_area[g_areas++] = {now, now + n}; if (old != now) g_area[g_areas++] = {old, old + game::HEAP_MAX};
    return true;
}
template <class T> bool get_(uint64_t p, T& v) { return copy(p, &v, sizeof v); }
bool known(uint32_t g) { return g == game::OPEN || g == game::SOLIDS || g == game::STRIPES || g == game::ON_EIGHT; }
bool read(uint64_t j, Seen& v) {  // checks the whole structure; anything that is not as expected is refused
    using namespace game;
    uint64_t opp, shooter, you, rules, balls, type[2], back; uint32_t n, step;
    if (!inside(j, M_SIZE) || !get_(j + M_OPPONENT, opp) || !get_(j + M_SHOOTER, shooter) || !get_(j + M_YOU, you) || opp == you || (shooter != you && shooter != opp) || !inside(opp, P_SIZE) || !inside(you, P_SIZE)) return false;
    const uint64_t p[2] = {you, opp};
    for (int i = 0; i < 2; ++i) if (!get_(p[i], type[i]) || !get_(p[i] + P_MATCH, back) || back != j || !get_(p[i] + P_GROUP, v.group[i]) || !known(v.group[i])) return false;
    if (!(type[0] & POINTER) || (type[0] & POINTER) != (type[1] & POINTER)) return false;
    if (!get_(j + M_OVER, v.over) || v.over > 1 || !get_(j + M_RULES, rules) || !inside(rules, R_SIZE) || !get_(rules + R_BALLS, balls) || !inside(balls, 0x28)) return false;
    if (!get_(balls + 8, n) || n != 16 || !get_(balls + 0x10, step) || step < 0x18 || step > 0x200 || !inside(balls, 0x28 + 16ull * step)) return false;
    v.balls = 0;
    for (uint32_t i = 0; i < 16; ++i) {
        uint32_t g, s; const uint64_t e = balls + 0x28 + uint64_t(i) * step;
        if (!get_(e + 0x10, g) || !get_(e + 0x14, s) || (s != ON_TABLE && s != POTTED && s != OFF_TABLE)) return false;
        if (g != (!i ? CUE_BALL : i < 8 ? SOLIDS : i > 8 ? STRIPES : ON_EIGHT)) return false;  // another kind of match, such as 9-ball
        if (s == ON_TABLE) v.balls |= 1u << i;
    }
    v.match = j; v.turn = shooter == you ? 0 : 1; return true;
}
int difference(uint32_t a, uint32_t b) { int n = 0; for (uint32_t d = (a ^ b) & 0xFFFE; d; d &= d - 1) ++n; return n; }
void forget() { g_match = g_best = 0; g_bestError = 99; g_at = 0; g_inArea = 0; g_crooked = g_against = 0; }
void search(uint32_t balls) {
    static uint8_t b[PIECE + OVERLAP];
    if (!g_at) { if (!findAreas()) { g_rest = 5; return; } g_inArea = 0; g_at = g_area[0].from; }
    for (int turn = 0; turn < 8; ++turn) {
        const auto& f = g_area[g_inArea]; const uint64_t n = std::min<uint64_t>(PIECE + OVERLAP, f.to - g_at);
        if (n >= OVERLAP && copy(g_at, b, size_t(n))) for (uint64_t i = 0; i + OVERLAP <= n; i += 8) {
            uint64_t p[3]; memcpy(p, b + i + game::M_OPPONENT, 24);
            if (!p[0] || !p[2] || p[0] == p[2] || (p[1] != p[0] && p[1] != p[2]) || !inside(p[0], game::P_SIZE) || !inside(p[2], game::P_SIZE)) continue;
            Seen v; if (!read(g_at + i, v) || v.over) continue;
            if (const int e = difference(v.balls, balls); e <= 2 && e <= g_bestError) { g_bestError = e; g_best = v.match; }  // equal: the later one, in the older memory, does not move
        }
        if ((g_at += PIECE) < f.to) continue;
        if (++g_inArea < g_areas) { g_at = g_area[g_inArea].from; continue; }
        g_at = 0; g_match = g_best; g_best = 0; g_bestError = 99; ++g_rounds;
        if (g_match) core::log("match: found in the game's memory (round %d)", g_rounds);
        else { g_rest = g_rounds < 10 ? 3.f : 15.f; if (g_rounds == 1) core::log("match: not found in the game's memory; working it out for now"); }
        return;
    }
}
// ---- the match ----
const uint8_t* g_table = nullptr;
bool g_on = false, g_finished = false, g_rolling = false, g_sawCue = false;
int g_shooter = -1, g_turnR = -1, g_groupR = -1;  // worked out; -1 unknown
uint32_t g_before = 0;
int32_t g_clock = -1;
float g_sum = 0, g_still = 0, g_far = 0, g_step = 0, g_showResult = 0, g_noCue = 0;
int g_bills = 0, g_groupSaid = -9, g_turnSaid = -9;
WORD g_buttons = 0xFFFF;
bet::Bill g_result{};
void begin(const uint8_t* s) {
    g_table = s; g_on = true; g_finished = g_rolling = g_sawCue = false; g_shooter = g_turnR = -1;
    const bool fresh = table::racked(s); g_groupR = fresh ? 0 : -1;  // came in halfway: without the script nobody knows whose balls are whose
    g_before = table::onTable(s); g_clock = table::clock(s); g_sum = table::sum(s); g_still = 1; g_far = g_noCue = 0;
    forget(); g_rounds = g_refusals = 0; g_rest = 0; g_groupSaid = g_turnSaid = -9;
    core::log("match: started, balls %04x%s", g_before, fresh ? "" : " (already going)");
}
void end(const char* why) { if (!g_on) return; g_on = false; forget(); core::log("match: over (%s), balls %04x", why, g_before); }
void rules(const uint8_t* s, float dt, bool cue) {  // what the script decides, seen from outside
    const uint32_t balls = table::onTable(s); const int32_t clock = table::clock(s); const float sum = table::sum(s);
    if (std::fabs(sum - g_sum) > 1e-4f) g_still = 0; else g_still += dt;
    g_sum = sum;
    if (clock != g_clock && (clock < g_clock || g_clock < 0) && !g_rolling && g_still < .5f) {  // the clock starts again at each shot
        bet::firstShot(); g_rolling = true; g_shooter = g_sawCue || cue ? 0 : 1; g_sawCue = false; g_turnR = g_shooter;
    }
    g_clock = clock;
    if (!g_rolling) { if (cue && g_still > .4f) { g_sawCue = true; g_turnR = 0; } if (g_still > .4f) g_before = balls; return; }
    if (g_still < .6f) return;
    g_rolling = false;
    const uint32_t down = g_before & ~balls, solids = down & 0xFE, stripes = down & 0xFE00; g_before = balls;
    const int group = g_shooter == 0 ? g_groupR : 3 - g_groupR;
    const bool good = (balls & 1) && (g_groupR == 0 ? down & 0xFEFE : g_groupR > 0 && (group == 1 ? solids : stripes));
    if (g_groupR == 0 && !solids != !stripes) g_groupR = (solids != 0) == (g_shooter == 0) ? 1 : 2;
    g_turnR = good ? g_shooter : 1 - g_shooter;  // hitting the wrong ball first cannot be seen from here; the cue in your hand puts it right
}
void step(float dt) {
    const uint8_t* const cue = table::withCue(); camera::g_yours = nullptr;
    if (bet::g_endedForMatch.exchange(false) && g_on) { end("the game said so"); g_finished = true; }
    if (g_on && !table::listed(g_table)) end("the table left the memory");
    if (g_finished && table::listed(g_table) && table::racked(g_table)) g_finished = false;  // racked again: another match on the same table
    float near_ = 0;
    if (const uint8_t* const t = g_on ? g_table : cue) {
        float o[2]; memcpy(o, t + game::ORIGIN, 8); core::g_refused = false; const core::Point p = core::point(game::GET_ENTITY_COORDS, {core::g_ped[0], core::g_ped[1], 1});
        near_ = core::g_refused ? 0 : std::hypot(p.x - o[0], p.y - o[1]); core::g_refused = false;
        if (!(near_ < 8)) { if ((g_far += dt) > 3) end("far from the table"); } else g_far = 0;
    }
    if (!g_on && cue && near_ < 8 && !(g_finished && cue == g_table && !table::racked(cue))) begin(cue);
    card::Content q;
    if (g_bills != bet::g_bills) { g_bills = bet::g_bills; g_result = bet::g_bill; g_showResult = g_result.result ? 8.f : 0.f; }
    if (g_on) {
        rules(g_table, dt, cue == g_table);
        if ((g_noCue = cue == g_table || g_still < 1 ? 0 : g_noCue + dt) > bet::FORGOTTEN) end("abandoned");
    }
    if (g_on) {
        const uint32_t balls = table::onTable(g_table); Seen v; bool script = false;
        q.kind = on(SCORE) ? card::SCORE : card::NOTHING; q.balls = balls; q.group = g_groupR; q.turn = g_turnR; q.worth = bet::g_stake ? bet::g_stake + bet::g_extra : -1;
        if (g_match) {
            if (!read(g_match, v)) { forget(); g_rest = .5f; }
            else {
                script = true; g_crooked = difference(v.balls, balls) > 2 ? g_crooked + dt : 0; g_against = cue == g_table && v.turn && g_still > .5f ? g_against + dt : 0;
                if (g_crooked > 4 || g_against > 3) { core::log("match: what was read does not agree with the table (%s); looking again", g_against > 3 ? "turn" : "balls"); forget(); ++g_refusals; g_rest = 3; script = false; }
            }
        }
        if (script) {
            using namespace game; const uint32_t a = v.group[0], b = v.group[1]; q.turn = v.turn;
            if (a == SOLIDS || b == STRIPES) q.group = 1; else if (a == STRIPES || b == SOLIDS) q.group = 2; else if (a == OPEN && b == OPEN) q.group = 0;  // both on the 8: what was known stays
            if (q.group > 0) g_groupR = q.group; else if (!q.group && g_groupR < 0) g_groupR = 0;  // if reading stops, the rules go on from here
        }
        if (!q.turn && g_still > .6f) camera::g_yours = g_table;
        if (q.group != g_groupSaid || (q.turn != g_turnSaid && g_still > .6f)) {
            static const char* const n[] = {"?", "open", "solids", "stripes"}; static const char* const w[] = {"?", "you", "opponent"}; g_groupSaid = q.group; g_turnSaid = q.turn;
            core::log("match: you %s, turn %s (%s; worked out: %s, %s), balls %04x", n[q.group + 1], w[q.turn + 1], script ? "read" : "worked out", n[g_groupR + 1], w[g_turnR + 1], balls);
        }
        if (bet::g_asking && on(BET) && bet::g_stake && !bet::g_settling && !g_rolling) { q.kind = card::BET; q.times = get(BET_TIMES); q.stake = bet::g_stake; q.worth = q.stake + bet::offer(); q.dpad = on(BET_DPAD); }
    }
    if ((g_showResult -= dt) > 0 && (g_result.bigger || on(BET)) && on(RESULT) && q.kind != card::BET) { q = {}; q.kind = g_result.bigger ? card::RESULT : card::SHORT; q.won = g_result.result == 2; q.stake = g_result.stake; q.extra = g_result.extra; }
    card::show(q);
}
void buttons() {  // with the card on the screen, left and right change the bet and A confirms it. The game still gets the buttons
    static ULONGLONG last = 0; const ULONGLONG now = GetTickCount64(); const bool stopped = now - last > 400; last = now;  // the game was paused: the A that closed the menu does not count
    core::Pad c;
    if (stopped || !g_on || !bet::g_asking || !on(BET) || now - card::g_seen > 500 || shared_menu::g_open || !core::gameInFront() || core::viseMenuOpen() || table::withCue() != g_table || !core::readPad(c)) { g_buttons = 0xFFFF; return; }
    const WORD fresh = c.buttons & ~g_buttons; g_buttons = c.buttons;
    if (c.buttons == core::A && fresh & core::A) { if (bet::confirm()) g_step = 1; return; }
    if (!on(BET_DPAD)) return;
    const int d = c.buttons == core::LEFT && fresh & core::LEFT ? -1 : c.buttons == core::RIGHT && fresh & core::RIGHT ? 1 : 0;
    if (d) { settings::set(BET_TIMES, get(BET_TIMES) + d); g_step = 1; }
}
void frame(float dt) {
    buttons();
    if (g_on && !g_match && g_refusals < 3) { if (g_rest > 0) g_rest -= dt; else search(table::onTable(g_table)); }
    if ((g_step += dt) < .1f) return;
    const float t = std::min(g_step, .5f); g_step = 0; step(t);
}
bool frameSafely(float dt) { __try { frame(dt); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void tick(double dt) {
    static bool error = false;
    if (error || frameSafely(float(std::max(0.0, dt)))) return;
    error = true; g_on = false; card::show({}); core::log("match: error, off until the game restarts");
}
}  // namespace match
