// Draws the path of a ball as a stripe lying on the cloth: it narrows with the distance and the balls hide it. VISE only draws straight lines of one
// shade on the screen, so everything is made of short pieces that touch and never overlap. No game or VISE calls here, only the arithmetic.
#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>
#include "vise.h"
namespace stripe {
// ---- how it looks ----
constexpr double FADE = 2;                                       // strength = start x (1 - s)^FADE, s from the end of the firm part to the end of the stripe
constexpr double FIRM = 0.5, FIRM_LEAST = 0.15, FIRM_MOST = 0.7;  // the firm part: half of the stripe; short ones at least 15 cm, never more than 70%
constexpr double AFTER_START = 0.8, SOFT = 0.20;                 // after the cushion it starts at 80%. SOFT: metres in which the end goes from gone to firm
constexpr double DOT = 0.55 / 0.24;                              // the mark where it lands, against the stripe
constexpr double LEAST = 5, LIFT = 0.001, NEAR_ = 0.04;           // narrowest stripe, in pixels of a 1440 line screen; metres above the cloth; metres from the eye
constexpr double SLANT = 6;                                     // how far one shade may lean, in pixels, before the stripe is drawn in several lanes
constexpr float RED = 0.98f, GREEN = 0.99f, BLUE = 1;

struct V { double x, y; };
struct Eye { double p[3][4]; double unit = 0; bool ok = false; };  // from the table, in metres, to the screen, 0 to 1. unit: turns its depth into metres
struct Leg { V a, b; bool after; double from, to, dot; };  // from, to, dot: strength at the start, at the end and of the mark, 0 to 1. The first one starts at the centre of the ball
struct Scene { Eye eye; std::vector<Leg> legs; V ball[16]; bool there[16]; double z, R; };  // z: height of the centres of the balls
struct Seen { double local[3]; float x, y; };  // a point of the table and where the game shows it

// The camera, out of points the game itself has put on the screen (least squares), so it is always the one in use, whatever moves it.
inline bool solve(const std::vector<Seen>& pts, Eye& e) {
    e.ok = false; if (pts.size() < 9) return false;
    double c[3] = {}, m[11][12] = {};
    for (auto& q : pts) for (int k = 0; k < 3; ++k) c[k] += q.local[k] / pts.size();
    for (auto& q : pts) {
        const double X = q.local[0] - c[0], Y = q.local[1] - c[1], Z = q.local[2] - c[2], x = q.x, y = q.y;
        const double r[2][12] = {{X, Y, Z, 1, 0, 0, 0, 0, -x * X, -x * Y, -x * Z, x}, {0, 0, 0, 0, X, Y, Z, 1, -y * X, -y * Y, -y * Z, y}};
        for (auto& w : r) for (int i = 0; i < 11; ++i) for (int j = 0; j < 12; ++j) m[i][j] += w[i] * w[j];
    }
    for (int i = 0; i < 11; ++i) {
        int best = i; for (int k = i + 1; k < 11; ++k) if (std::fabs(m[k][i]) > std::fabs(m[best][i])) best = k;
        if (!(std::fabs(m[best][i]) > 1e-9)) return false;
        std::swap(m[i], m[best]);
        for (int k = 0; k < 11; ++k) if (k != i) { const double f = m[k][i] / m[i][i]; for (int j = i; j < 12; ++j) m[k][j] -= f * m[i][j]; }
    }
    double v[12]; for (int i = 0; i < 11; ++i) v[i] = m[i][11] / m[i][i]; v[11] = 1;
    for (int i = 0; i < 3; ++i) { for (int k = 0; k < 4; ++k) e.p[i][k] = v[i * 4 + k]; e.p[i][3] -= v[i * 4] * c[0] + v[i * 4 + 1] * c[1] + v[i * 4 + 2] * c[2]; }
    const double n = std::sqrt(v[8] * v[8] + v[9] * v[9] + v[10] * v[10]); e.unit = n > 1e-6 ? 1 / n : 1e6;
    double off = 0;
    for (auto& q : pts) {
        double h[3]; for (int i = 0; i < 3; ++i) h[i] = e.p[i][0] * q.local[0] + e.p[i][1] * q.local[1] + e.p[i][2] * q.local[2] + e.p[i][3];
        if (!(h[2] > 0)) return false;
        off += std::hypot(h[0] - q.x * h[2], h[1] - q.y * h[2]);
    }
    return e.ok = off / pts.size() < 0.01;
}
struct H { double x, y, w; };
struct Side {  // a x + b y + c <= 0 on the side that counts
    double a, b, c;
    void clip(double qx, double qy, double nx, double ny, double& lo, double& hi) const { const double k = a * nx + b * ny, r = -(a * qx + b * qy + c); if (k > 1e-9) hi = std::min(hi, r / k); else if (k < -1e-9) lo = std::max(lo, r / k); else if (r < 0) hi = lo; }
};
// the line through two points of the table, with x, y on the side that counts
inline Side side(const H& p, const H& q, double x, double y) { Side s{p.y * q.w - p.w * q.y, p.w * q.x - p.x * q.w, p.x * q.y - p.y * q.x}; const double n = std::hypot(s.a, s.b) * (s.a * x + s.b * y + s.c > 0 ? -1 : 1); return {s.a / n, s.b / n, s.c / n}; }
struct Conic { double c[3][3], d[3][3]; double s0, s1; bool ok = false; };  // c: q'cq > 0 inside; d: its dual; s0 to s1: what it takes of the direction of the stripe
inline Conic conic(const double (&d)[3][3], double px, double py) {  // from the dual one; px, py: a point inside
    Conic k; for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) { k.d[i][j] = d[i][j]; const int a = (i + 1) % 3, b = (i + 2) % 3, e = (j + 1) % 3, f = (j + 2) % 3; k.c[j][i] = d[a][e] * d[b][f] - d[a][f] * d[b][e]; }
    const double at = px * (k.c[0][0] * px + 2 * k.c[0][1] * py + 2 * k.c[0][2]) + py * (k.c[1][1] * py + 2 * k.c[1][2]) + k.c[2][2];
    if (at < 0) for (auto& r : k.c) for (auto& v : r) v = -v;
    k.ok = std::isfinite(at) && k.c[0][0] < 0 && k.c[0][0] * k.c[1][1] > k.c[0][1] * k.c[0][1];  // an ellipse
    return k;
}
inline bool extent(Conic& k, double ux, double uy) {  // the two tangents across the direction u
    const double A = k.d[2][2], B = -(k.d[2][0] * ux + k.d[2][1] * uy), C = k.d[0][0] * ux * ux + 2 * k.d[0][1] * ux * uy + k.d[1][1] * uy * uy, D = B * B - A * C;
    if (!k.ok || !(D >= 0) || A == 0) return false;
    const double r = std::sqrt(D); k.s0 = std::min((-B - r) / A, (-B + r) / A); k.s1 = std::max((-B - r) / A, (-B + r) / A); return true;
}
inline bool across(const Conic& k, double qx, double qy, double nx, double ny, double& lo, double& hi) {  // q + n l, inside from lo to hi
    const auto& c = k.c; const double a = nx * (c[0][0] * nx + 2 * c[0][1] * ny) + c[1][1] * ny * ny;
    const double b = nx * (c[0][0] * qx + c[0][1] * qy + c[0][2]) + ny * (c[0][1] * qx + c[1][1] * qy + c[1][2]);
    const double d = qx * (c[0][0] * qx + 2 * c[0][1] * qy + 2 * c[0][2]) + qy * (c[1][1] * qy + 2 * c[1][2]) + c[2][2], D = b * b - a * d;
    if (!(D > 0) || !(a < 0)) return false;
    const double r = std::sqrt(D); lo = (-b + r) / a; hi = (-b - r) / a; if (lo > hi) std::swap(lo, hi); return true;
}
struct Pen {
    const vise_draw_api_v1* d; double p[3][4], unit, w, h, half, alpha, above; const Scene& s; std::vector<Conic> balls; Side taken[3]; bool turned = false;
    Pen(const vise_draw_api_v1* d_, const Scene& s_, double wide, double alpha_, double above_) : d(d_), unit(s_.eye.unit), w(d_->viewport_width), h(d_->viewport_height), half(s_.R / 2 * wide), alpha(alpha_), above(above_), s(s_) {
        for (int k = 0; k < 4; ++k) { p[0][k] = s.eye.p[0][k] * w; p[1][k] = s.eye.p[1][k] * h; p[2][k] = s.eye.p[2][k]; }
        for (int i = 0; i < 16; ++i) if (s.there[i]) {  // the outline of each ball
            const double q[4] = {s.ball[i].x, s.ball[i].y, s.z, 1}; const H m = at(q[0], q[1], s.z); if (!(m.w * unit > s.R + 0.005)) continue;
            double k[3][3]; for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) { double t = 0; for (int e = 0; e < 3; ++e) t -= p[a][e] * p[b][e] * s.R * s.R; const double ma = a == 0 ? m.x : a == 1 ? m.y : m.w, mb = b == 0 ? m.x : b == 1 ? m.y : m.w; k[a][b] = t + ma * mb; }
            Conic c = conic(k, m.x / m.w, m.y / m.w); if (c.ok) balls.push_back(c);
        }
    }
    double floor() const { return (s.z - s.R + LIFT) * (1 - above) + s.z * above; }  // from above it stays at the centre of the balls, where it always was
    H at(double x, double y, double z) const { return {p[0][0] * x + p[0][1] * y + p[0][2] * z + p[0][3], p[1][0] * x + p[1][1] * y + p[1][2] * z + p[1][3], p[2][0] * x + p[2][1] * y + p[2][2] * z + p[2][3]}; }
    void pieces(double x, double y, double ux, double uy, double s0, double s1, double lo, double hi, double a, const std::vector<Conic>& hide, const Side* corner, const Side* ends) const {  // one step of the way, without what hides it
        std::pair<double, double> gap[20]; int n = 0; const double m = (s0 + s1) / 2, qx = x + ux * m, qy = y + uy * m, nx = -uy, ny = ux; double g0, g1;
        if (ends) { ends[0].clip(qx, qy, nx, ny, lo, hi); ends[1].clip(qx, qy, nx, ny, lo, hi); }
        for (auto& c : hide) if (m > c.s0 && m < c.s1 && across(c, qx, qy, nx, ny, g0, g1) && g1 > lo && g0 < hi) gap[n++] = {g0, g1};
        if (corner) { g0 = lo; g1 = hi; for (int i = 0; i < 3; ++i) corner[i].clip(qx, qy, nx, ny, g0, g1); if (g1 > g0) gap[n++] = {g0, g1}; }
        std::sort(gap, gap + n); double from = lo;
        for (int i = 0; i <= n; ++i) {
            const double to = i < n ? std::min(hi, gap[i].first) : hi;
            if (to - from > 0.3) { const double l = (from + to) / 2, ox = x + nx * l, oy = y + ny * l; d->draw_line(d->ctx, float(ox + ux * s0), float(oy + uy * s0), float(ox + ux * s1), float(oy + uy * s1), RED, GREEN, BLUE, float(a), float(to - from)); }
            if (i < n) from = std::max(from, gap[i].second);
        }
    }
    std::vector<Conic> onTheWay(double x, double y, double ux, double uy, double s0, double s1) const {  // s counted from x, y
        std::vector<Conic> r; const double k = x * ux + y * uy; for (Conic c : balls) if (extent(c, ux, uy)) { c.s0 -= k; c.s1 -= k; if (c.s1 > s0 && c.s0 < s1) r.push_back(c); } return r;
    }
    void leg(const Leg& g) {
        const double L = std::hypot(g.b.x - g.a.x, g.b.y - g.a.y); if (!(L > 0.002)) return;
        const double dx = (g.b.x - g.a.x) / L, dy = (g.b.y - g.a.y) / L, z = floor(), edge = g.after ? 0 : std::min(s.R, L), run = L - edge; if (!(run > 0.001)) return;
        const double firm = (1 - above) * std::max(FIRM, std::min(FIRM_MOST, FIRM_LEAST / run));  // from above the whole stripe fades
        const H o = at(g.a.x, g.a.y, z), v{p[0][0] * dx + p[0][1] * dy, p[1][0] * dx + p[1][1] * dy, p[2][0] * dx + p[2][1] * dy};
        double t0 = g.after ? 0 : edge * above, t1 = L; const double nearest = NEAR_ / unit;  // the ball hides the start; from above it starts at its edge
        if (v.w > 0) t0 = std::max(t0, (nearest - o.w) / v.w); else if (v.w < 0) t1 = std::min(t1, (nearest - o.w) / v.w); else if (o.w < nearest) return;
        if (!(t1 - t0 > 0.0005)) return;
        const auto on = [&](double t, double l) { return at(g.a.x + dx * t - dy * l, g.a.y + dy * t + dx * l, z); }; const auto px = [&](double t, double l) { const H q = on(t, l); return V{q.x / q.w, q.y / q.w}; };
        const V A = px(t0, 0), B = px(t1, 0), M = px((t0 + t1) / 2, 0); const double len = std::hypot(B.x - A.x, B.y - A.y); if (!(len > 0.5) || !std::isfinite(len)) return;
        const Side ends[2] = {side(on(t0, -1), on(t0, 1), M.x, M.y), side(on(t1, -1), on(t1, 1), M.x, M.y)}, rim[2] = {side(on(0, -half), on(1, -half), M.x, M.y), side(on(0, half), on(1, half), M.x, M.y)};
        const double ux = (B.x - A.x) / len, uy = (B.y - A.y) / len, least = LEAST * h / 1440 / 2; double lean = 0, narrow = 1e9;
        for (double t : {t0, (t0 + t1) / 2, t1}) { const V a = px(t, -half), b = px(t, half); lean = std::max(lean, std::fabs((b.x - a.x) * ux + (b.y - a.y) * uy)); narrow = std::min(narrow, std::fabs((b.y - a.y) * ux - (b.x - a.x) * uy)); }
        const int lanes = g.from == g.to || narrow < 4 * least ? 1 : std::clamp(int(std::ceil(lean / SLANT)), 1, 10); const Side* corner = g.after && turned ? taken : nullptr;
        // the firm part is drawn whole; only the part that fades needs lanes, all of them cut across the same direction so that they fit together
        const V axis{ux, uy}; double split = 1e9; if (lanes > 1) { split = -1e9; const double t = edge + run * firm; if (t >= t1) split = 1e9; else if (t > t0) { split = 1e9; for (double l : {-half, half}) { const V q = px(t, l); split = std::min(split, (q.x - A.x) * ux + (q.y - A.y) * uy); } } }
        if (split > -1e9) lane(g, dx, dy, z, edge, run, firm, t0, t1, -half, half, lanes == 1 ? least : 0, ends, corner, A, axis, -1e9, split);
        if (split < 1e9) for (int i = 0; i < lanes; ++i) lane(g, dx, dy, z, edge, run, firm, t0, t1, -half + 2 * half * i / lanes, -half + 2 * half * (i + 1) / lanes, 0, ends, corner, A, axis, split, 1e9);
        if (g.after) return;
        const V a = px(t1, -half), b = px(t1, half); const double wide = std::fabs((b.y - a.y) * ux - (b.x - a.x) * uy); turned = t1 == L;  // what this one covers, for the next one to leave alone
        taken[0] = ends[1]; for (int k = 0; k < 2; ++k) taken[1 + k] = rim[k];
        if (wide < 2 * least) for (int k = 0; k < 2; ++k) { const double sx = k ? -uy : uy, sy = k ? ux : -ux; taken[1 + k] = {sx, sy, -(sx * B.x + sy * B.y) - least}; }
    }
    void lane(const Leg& g, double dx, double dy, double z, double edge, double run, double firm, double t0, double t1, double l0, double l1, double least, const Side* ends, const Side* corner, V A, V axis, double from, double upto) const {  // from l0 to l1 across, in metres
        const double lm = (l0 + l1) / 2; const H o = at(g.a.x - dy * lm, g.a.y + dx * lm, z), v{p[0][0] * dx + p[0][1] * dy, p[1][0] * dx + p[1][1] * dy, p[2][0] * dx + p[2][1] * dy};
        const auto px = [&](double t) { const double q = o.w + t * v.w; return V{(o.x + t * v.x) / q, (o.y + t * v.y) / q}; };
        const V B = px(t1); const double ux = axis.x, uy = axis.y, len = (B.x - A.x) * ux + (B.y - A.y) * uy, base = A.x * ux + A.y * uy; if (!(len > 0.5) || !std::isfinite(len)) return;
        const auto whereS = [&](double t) { const V q = px(t); return q.x * ux + q.y * uy - base; };
        const auto whereT = [&](double c) { const double k = c + base; return (o.w * k - ux * o.x - uy * o.y) / (ux * v.x + uy * v.y - v.w * k); };
        Side e[2]; for (int i = 0; i < 2; ++i) { const double l = i ? l1 : l0; e[i] = side(at(g.a.x - dy * l, g.a.y + dx * l, z), at(g.a.x + dx - dy * l, g.a.y + dy + dx * l, z), (px(t0).x + B.x) / 2, (px(t0).y + B.y) / 2); }  // its two edges on the screen
        const auto width = [&](double c, double& lo, double& hi) {
            lo = -1e9; hi = 1e9; for (auto& q : e) q.clip(A.x + ux * c, A.y + uy * c, -uy, ux, lo, hi);
            if (hi - lo < 2 * least) { const double m = (lo + hi) / 2; lo = m - least; hi = m + least; }
        };
        double lo, hi, wide = 0, slope = 0, past[2]; { double a, b, c, f; width(0, a, b); width(len, c, f); wide = std::max({std::fabs(a), std::fabs(b), std::fabs(c), std::fabs(f)}); slope = std::max(std::fabs(c - a), std::fabs(f - b)) / len; }
        for (int i = 0; i < 2; ++i) { width(i ? len : 0, lo, hi); const double k = ends[i].a * ux + ends[i].b * uy, m = ends[i].b * ux - ends[i].a * uy; past[i] = std::fabs(k) > 1e-6 ? std::min(4 * wide, std::fabs(m / k) * std::max(std::fabs(lo), std::fabs(hi))) + 1 : 4 * wide; }  // how far its slanted ends reach
        const double most = std::max(1., slope > 0 ? 0.12 / slope : 1e9); double c0 = std::max(from, -past[0]), c1 = std::min(upto, len + past[1]);
        for (int i = 0; i < 2; ++i) {  // only what is on the screen
            const double u = i ? uy : ux, q = i ? A.y : A.x, top = (i ? h : w) + wide; if (std::fabs(u) < 1e-9) { if (q < -wide || q > top) return; continue; }
            c0 = std::max(c0, std::min((-wide - q) / u, (top - q) / u)); c1 = std::min(c1, std::max((-wide - q) / u, (top - q) / u));
        }
        if (!(c1 > c0)) return;
        const auto hide = onTheWay(A.x, A.y, ux, uy, c0, c1);
        const double a0 = alpha * g.from, a1 = alpha * g.to, full = len + past[1]; const auto strength = [&](double t) { const double f = std::clamp(((t - edge) / run - firm) / (1 - firm), 0., 1.); return a1 + (a0 - a1) * std::pow(1 - f, FADE); };
        const int top = int(a0 * 255 + 0.5);
        const auto shade = [&](int i) { const double q = (top - i + 0.5) / 255; if (q <= a1) return full; const double t = edge + run * (firm + (1 - firm) * (1 - std::pow((q - a1) / (a0 - a1), 1 / FADE))); return t >= t1 ? full : t <= t0 ? c0 : whereS(t); };  // where it gets one shade weaker
        int i = 0; double next = c0;
        for (double c = c0, to; c < c1 - 1e-6; c = to) {
            while (next < full && next < c + 1) next = shade(++i);
            to = std::min({c1, next, c + most}); if (corner || c < past[0] || c + 1 > len - past[1]) to = std::min(to, c + 1); else to = std::min(to, len - past[1]);
            for (auto& b : hide) if (to > b.s0 && c < b.s1) to = c < b.s0 - 1 ? std::min(to, b.s0) : std::min(to, c + 1);
            if (c1 - to < 0.5) to = c1;
            const double m = (c + to) / 2, a = strength(whereT(m)); if (a < 0.5 / 255) continue;
            width(m, lo, hi); if (hi > lo) pieces(A.x, A.y, ux, uy, c, to, lo, hi, a, hide, corner, ends);
            if (corner && c > 60 + 3 * wide) { bool any = false; for (double l : {lo, (lo + hi) / 2, hi}) { bool in = true; for (int k = 0; k < 3; ++k) in &= corner[k].a * (A.x + ux * m - uy * l) + corner[k].b * (A.y + uy * m + ux * l) + corner[k].c <= 0; any |= in; } if (!any) corner = nullptr; }
        }
    }
    void mark(const Leg& g) const {  // where it lands: a circle on the cloth
        const double a = std::min(1., alpha * DOT) * g.dot; const H m = at(g.b.x, g.b.y, floor()); if (!(a > 0.5 / 255) || !(m.w * unit > NEAR_ + half)) return;
        const double x = m.x / m.w, y = m.y / m.w;
        double k[3][3]; const double v[3] = {m.x, m.y, m.w}; for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) k[i][j] = v[i] * v[j] - half * half * (p[i][0] * p[j][0] + p[i][1] * p[j][1]);
        Conic c = conic(k, x, y), t = c; if (!extent(c, 1, 0) || !extent(t, 0, 1)) return;
        const double least = LEAST * h / 1440, wide = c.s1 - c.s0, tall = t.s1 - t.s0;
        if (above >= 1) { const double r = std::max((wide + tall) / 4, least / 2); d->draw_rect(d->ctx, float(x - r), float(y - r), float(2 * r), float(2 * r), RED, GREEN, BLUE, float(a), float(r)); return; }
        const bool flat = wide >= tall; const double ux = flat ? 1 : 0, uy = flat ? 0 : 1, s0 = (flat ? c.s0 - x : t.s0 - y), s1 = (flat ? c.s1 - x : t.s1 - y), grow = std::max(1., least / std::min(wide, tall));
        if (x + wide < 0 || x - wide > w || y + tall < 0 || y - tall > h) return;
        const auto hide = onTheWay(x, y, ux, uy, s0, s1); const double step = std::max(1., (s1 - s0) / 400);
        for (double q = s0, to; q < s1 - 1e-6; q = to) { to = std::min(s1, q + step); const double mid = (q + to) / 2; double lo, hi; if (!across(c, x + ux * mid, y + uy * mid, -uy, ux, lo, hi)) continue; const double e = (lo + hi) / 2, r = (hi - lo) / 2 * grow; pieces(x, y, ux, uy, q, to, e - r, e + r, a, hide, nullptr, nullptr); }
    }
};
// wide: 1 is half of a ball. alpha: strength at the ball. above: 1 with the camera above the table, 0 with the others, in between while it changes
inline void draw(const vise_draw_api_v1* d, const Scene& s, double wide, double alpha, double above) {
    if (!s.eye.ok || s.legs.empty() || !(d->viewport_width > 1) || !(d->viewport_height > 1)) return;
    Pen pen(d, s, wide, alpha, above); for (auto& g : s.legs) { pen.leg(g); if (!g.after && g.dot > 0) pen.mark(g); }
}
}  // namespace stripe
