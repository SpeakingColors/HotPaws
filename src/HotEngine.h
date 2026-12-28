// Hot Paws sound engine, no JUCE in here. The same maths as src_mock/engine.js (tests/parity.js compares the two).
// Up to twelve ranges, each with its own saturation. The split adds up to the original level again (only its phase turns a little).
// All bending happens at 4 times the sample rate with anti-aliasing. Delay: 24 samples. No memory taken while sound runs.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include "HotStyles.h"
namespace hot
{
constexpr int kMax = 12, kBlock = 32, kDelay = 24, kRing = 16384, kTurbo = 8192, kHist = 96;
/** Spread: a short smear of the middle, only on the sides: fourteen echoes (place, strength), too close to hear one by one. The strengths add up to nothing, so deep lows stay in the middle. */
struct Spread
{
    static constexpr int kSize = 8192, kEchoes = 14; static constexpr double place[kEchoes] { 0.0701, 0.0727, 0.1931, 0.2278, 0.299, 0.3733, 0.4796, 0.5073, 0.6082, 0.6617, 0.7512, 0.8091, 0.8579, 1 }, strength[kEchoes] { -0.47999, 0.48021, -0.36623, 0.34139, -0.29006, 0.24787, 0.19619, -0.18343, 0.14786, -0.13062, 0.10793, -0.09444, 0.08536, -0.06205 };
    static double amount(double ms) { return .75 * (1 - std::exp(-ms / 5)); }
    static double read(const std::vector<double>& r, unsigned p, double d) { double y = 0; for (int k = 0; k < kEchoes; ++k) { const double e = d * place[k], n = std::floor(e), f = e - n; const unsigned a = p - (unsigned) n; const double u = r[a & (kSize - 1)], v = r[(a - 1) & (kSize - 1)]; y += strength[k] * (u + (v - u) * f); } return y; }
};
struct Range { int sty = 0, src = 0; double drive = 25, mix = 100, tone = 0, dyn = 0, fb = 0, fbf = 220, level = 0, width = 100, mod = 0, turbo = 0, surge = 0; bool on = true, mute = false, tm = false; };
struct Params { int n = 1; std::array<double, kMax - 1> x { 200, 1000, 3000, 6000, 10000, 11000, 12000, 13000, 14000, 15000, 16000 }; std::array<Range, kMax> b; double drive = 0, mix = 100, out = 0, bpm = 140, beat = -1; bool match = true, bypass = false; int rate = 2, shape = 0, solo = -1; };      // beat: song position in quarter notes, -1 when the song stands still
inline double wrap(double v) { return v - std::floor(v); }
/** The shapes, and below the area under them, for clean bending. */
inline double f(int k, double x)
{
    if (k > 9) return shapeF(k, x);
    switch (k) { case 0: return std::tanh(x); case 1: return std::tanh(x + .5) - .46211715726000973; case 2: { const double v = x + .8; return (v > 0 ? 1 - std::exp(-v) : -(1 - std::exp(1.8 * v)) / 1.8) - .5506710358827784; } case 3: return x / std::sqrt(1 + x * x); case 4: return std::clamp(x, -1., 1.); case 5: return x > 0 ? std::min(1., x * 1.4) : std::max(-.55, x * 1.4); case 6: return std::sin(x * 1.35); case 7: { const double t = wrap((x + 1) / 4); return t < .5 ? 4 * t - 1 : 3 - 4 * t; } case 8: return std::tanh(std::abs(x) * 1.5) * .9 + .25 * std::tanh(x); default: return std::tanh(x); }
}
inline double F(int k, double x)
{
    if (k > 9) return areaF(k, x);
    auto lc = [](double v) { const double a = std::abs(v); return a + std::log1p(std::exp(-2 * a)) - 0.69314718055994530942; };
    switch (k)
    {
        case 0: return lc(x); case 1: return lc(x + .5) - .46211715726000973 * x; case 2: { const double v = x + .8; return (v > 0 ? v + std::exp(-v) - 1 : -(v - (std::exp(1.8 * v) - 1) / 1.8) / 1.8) - .5506710358827784 * x; } case 3: return std::sqrt(1 + x * x); case 4: return std::abs(x) <= 1 ? x * x / 2 : std::abs(x) - .5;
        case 5: return x > 0 ? (x <= 1 / 1.4 ? .7 * x * x : x - 1 / 2.8) : (x >= -.55 / 1.4 ? .7 * x * x : -.55 * x - .55 * .55 / 2.8); case 6: return -std::cos(x * 1.35) / 1.35; case 7: { const double t = wrap((x + 1) / 4); return 4 * (t < .5 ? 2 * t * t - t : 3 * t - 2 * t * t - 1); } case 8: return lc(std::abs(x) * 1.5) / 1.5 * .9 * (x > 0 ? 1 : x < 0 ? -1 : 0) + .25 * lc(x); default: return lc(x);
    }
}
inline double wave(int shape, double p) { return shape == 0 ? .5 - .5 * std::cos(2 * kPi * p) : shape == 1 ? 1 - p : shape == 2 ? p : p < .5 ? 1. : 0.; }
constexpr double kBeats[] { 4, 2, 1, .5, .25 }; inline double gainDb(int sty) { return kStyle[std::clamp(sty, 0, kStyles - 1)].drive; }

/** What the window shows: written by the audio thread, read by the window. */
struct Live
{
    std::array<std::atomic<float>, kMax> heat {}, lvl {}, drv {}, co {}; std::atomic<float> lfo { 0 }; static constexpr int n = 16384; using Ring = std::vector<std::atomic<float>>; Ring in = Ring((size_t) n * 2); Ring out = Ring((size_t) n * 2); std::atomic<unsigned> at { 0 };
    static void put(Ring& to, unsigned a, float l, float r) { a &= (unsigned) n - 1; to[a * 2].store(l, std::memory_order_relaxed); to[a * 2 + 1].store(r, std::memory_order_relaxed); }
};
class Engine
{
public:
    Live own; Live* live = &own;
    void prepare(double rate) { sr = rate; tables(); Tubes::get(); nb = 0; sw = rest = 0; ph = 0; go = 1; byp = 0; dp = 0; dl = {}; for (auto& s : st) s = State(); }
    void set(const Params& q) { p = q; if (q.beat >= 0) ph = wrap(q.beat / kBeats[std::clamp(q.rate, 0, 4)]); }
    void process(float* L, float* R, int n) { for (int at = 0; at < n; at += kBlock) block(L + at, R + at, std::min(kBlock, n - at)); }
private:
    using Buf = std::array<std::array<double, kBlock>, 2>; using K = std::array<double, 5>;
    struct Glide { double v = 0, d = 0; bool on = false; double from(double to, double g, int m) { const double o = on ? v : to; on = true; v = o + (to - o) * g; d = (v - o) / m; return o; } };
    struct State
    {
        std::array<std::array<double, 56>, 2> u {}; std::array<std::array<double, 200>, 2> w {}; std::array<std::vector<double>, 2> fr { std::vector<double>((size_t) kRing), std::vector<double>((size_t) kRing) }; int pu[2] {}, pd[2] {}, hc[2] {}, act = -1; unsigned fp = 0; double lx[2] {}, lf[2] {}, zd[2] {}, tz[2] {}, hold[2] {}, si = 1e-9, so = 1e-9, mk = 1, mkT = 1, env = 0, wet = 0, rest = 0, zm = 0, dgs = 0, lvl = -90, ep[2] {}, eq[2] {}, vl[2] {}, vh[2] {}, le[2] {}, co[3] {}; std::array<double, kHist> hs {}; std::vector<double> tr = std::vector<double>((size_t) kTurbo), sm = std::vector<double>((size_t) Spread::kSize); int hp = 0; unsigned tp = 0; bool lfOk = false; Glide G, mix, lev, wid, fb, D, T, fd, tb, ts;
        void clear() { u = {}; w = {}; for (auto& r : fr) std::fill(r.begin(), r.end(), 0.); for (int c = 0; c < 2; ++c) { pu[c] = pd[c] = hc[c] = 0; lx[c] = lf[c] = zd[c] = tz[c] = hold[c] = ep[c] = eq[c] = vl[c] = vh[c] = le[c] = 0; } hs = {}; std::fill(tr.begin(), tr.end(), 0.); std::fill(sm.begin(), sm.end(), 0.); hp = 0; tp = 0; for (auto& v : co) v = 0; act = -1; fp = 0; si = so = 1e-9; mk = mkT = 1; env = wet = rest = zm = dgs = 0; lvl = -90; lfOk = false; G = mix = lev = wid = fb = D = T = fd = tb = ts = Glide(); }
    };
    struct Cross { double z[16] {}, az[kMax][4] {}, f = 0; K lp {}, hp {}, ap {}; };
    double sr = 48000, sw = 0, rest = 0, ph = 0, go = 1, byp = 0, lfoNow = 0; int nb = 0, dp = 0; std::array<std::array<double, kDelay>, 2> dl {}; Params p; std::array<Range, kMax> bs; std::array<double, kMax - 1> xf {}; std::array<Cross, kMax - 1> xs; std::array<State, kMax> st; Buf x, sum, y; std::array<Buf, kMax> bands;
    struct Tables { std::array<double, 100> h {}; std::array<double, 112> ph {}; };
    static const Tables& tables()
    {
        static const Tables t = [] { Tables q; auto i0 = [](double v) { double a = 1, s = 1; for (int k = 1; k < 30; ++k) { s *= (v / 2 / k) * (v / 2 / k); a += s; } return a; }; double sm = 0; for (int i = 0; i < 97; ++i) { const double z = i - 48, u = z / 48, c = .118; q.h[(size_t) i] = (z != 0 ? std::sin(2 * kPi * c * z) / (kPi * z) : 2 * c) * i0(8 * std::sqrt(1 - u * u)) / i0(8); sm += q.h[(size_t) i]; } for (auto& v : q.h) v /= sm; for (size_t a = 0; a < 4; ++a) for (size_t b = 0; b < 25; ++b) q.ph[a * 28 + b] = q.h[b * 4 + a]; return q; }(); return t;
    }
    static double dot(const double* a, const double* b, int n) { double s0 = 0, s1 = 0, s2 = 0, s3 = 0; for (int i = 0; i < n; i += 4) { s0 += a[i] * b[i]; s1 += a[i + 1] * b[i + 1]; s2 += a[i + 2] * b[i + 2]; s3 += a[i + 3] * b[i + 3]; } return s0 + s1 + s2 + s3; }
    /** How much a style turns the level down at gain G, read off its shape with the last values of this very sound. */
    static double comp(int k, double G, const std::array<double, kHist>& h) { double sm = 0, sq = 0, sx = 0; for (double v : h) { const double z = f(k, v * G) / G; sm += z; sq += z * z; sx += v * v; } return std::sqrt((sx + 1e-12) / (std::max(0., sq - sm * sm / kHist) + 1e-12)); }
    double gt(int m, double t) const { return 1 - std::exp(-m / sr / t); }
    static double bq(const K& k, double* z, double v) { const double o = k[0] * v + z[0]; z[0] = k[1] * v - k[3] * o + z[1]; z[1] = k[2] * v - k[4] * o; return o; }
    void coefs(Cross& q, double fc) const { q.f = fc; const double w = std::tan(kPi * std::min(fc, sr * .45) / sr), k = 1.41421356237309504880, n = 1 / (1 + k * w + w * w), a1 = 2 * (w * w - 1) * n, a2 = (1 - k * w + w * w) * n; q.lp = { w * w * n, 2 * w * w * n, w * w * n, a1, a2 }; q.hp = { n, -2 * n, n, a1, a2 }; q.ap = { a2, a1, 1, a1, a2 }; }
    void block(float* L, float* R, int m)
    {
        for (int i = 0; i < m; ++i) { const auto q = (size_t) i; x[0][q] = std::isfinite(L[i]) ? L[i] : 0; x[1][q] = std::isfinite(R[i]) ? R[i] : 0; }
        const int want = std::clamp(p.n, 1, kMax); const double sw0 = sw;      // another number of ranges: fade to the dry sound, rebuild, fade back, so nothing clicks
        if (! nb || (nb != want && sw > .999)) { if (nb) rest = .05; nb = want; for (auto& s : st) s.clear(); for (auto& c : xs) c = Cross(); xf = p.x; } sw += ((nb != want || rest > 0 ? 1 : 0) - sw) * gt(m, .004); if (sw < 1e-5) sw = 0; rest = std::max(0., rest - m / sr); const int nx = nb - 1;
        if (nb == want) { bs = p.b; for (size_t i = 0; i < (size_t) nx; ++i) { xf[i] *= std::pow(p.x[i] / xf[i], gt(m, .02)); if (std::abs(xf[i] / p.x[i] - 1) < 1e-6) xf[i] = p.x[i]; } }
        Buf now = x; for (int i = 0; i < nx; ++i) { auto& q = xs[(size_t) i]; auto& lo = bands[(size_t) i]; if (q.f != xf[(size_t) i]) coefs(q, xf[(size_t) i]); for (size_t c = 0; c < 2; ++c) { double* z = q.z + c * 8; for (size_t s = 0; s < (size_t) m; ++s) { const double v = now[c][s]; lo[c][s] = bq(q.lp, z + 2, bq(q.lp, z, v)); now[c][s] = bq(q.hp, z + 6, bq(q.hp, z + 4, v)); } for (int j = 0; j < i; ++j) for (size_t s = 0; s < (size_t) m; ++s) { auto& v = bands[(size_t) j][c][s]; v = bq(q.ap, q.az[j] + c * 2, v); } } } bands[(size_t) nx] = now;
        ph = wrap(ph + m / sr / (kBeats[std::clamp(p.rate, 0, 4)] * 60 / std::max(20., p.bpm))); lfoNow = wave(p.shape, ph); sum = {}; const bool any = p.solo >= 0 && p.solo < nb; for (int i = 0; i < nb; ++i) range(i, m, any && p.solo != i); for (int i = nb; i < kMax; ++i) { live->heat[(size_t) i].store(0, std::memory_order_relaxed); live->lvl[(size_t) i].store(-90, std::memory_order_relaxed); } live->lfo.store((float) lfoNow, std::memory_order_relaxed);
        const double gT = std::pow(10., p.out / 20), k48 = 48000 / sr, g1 = std::min(1., .004 * k48), b1 = std::min(1., .006 * k48); const unsigned at = live->at.load(std::memory_order_relaxed);
        for (int i = 0; i < m; ++i)
        {
            const auto q = (size_t) i; go += (gT - go) * g1; if (std::abs(go - gT) < 1e-8) go = gT; byp += ((p.bypass ? 1 : 0) - byp) * b1; if (p.bypass && byp > .99999) byp = 1; const double s = sw0 + (sw - sw0) * (i + 1) / m; float o[2];
            for (size_t c = 0; c < 2; ++c) { const double d = dl[c][(size_t) dp]; dl[c][(size_t) dp] = x[c][q]; double v = (sum[c][q] + (d - sum[c][q]) * s) * go; v += (d - v) * byp; if (byp == 1) v = d; if (! std::isfinite(v)) { v = 0; for (auto& t : st) t.clear(); } o[c] = (float) v; }
            Live::put(live->in, at + (unsigned) i, L[i], R[i]); Live::put(live->out, at + (unsigned) i, o[0], o[1]); L[i] = o[0]; R[i] = o[1]; dp = (dp + 1) % kDelay;
        }
        live->at.store(at + (unsigned) m, std::memory_order_release);
    }
    void range(int index, int m, bool muted)
    {
        Range b = bs[(size_t) index]; if (! b.on) { b.tone = b.dyn = b.level = b.turbo = b.fb = 0; b.width = 100; } auto& s = st[(size_t) index]; const auto& in = bands[(size_t) index]; const auto& tab = tables(); const double gl = gt(m, .012); double e = 0; for (auto& c : in) for (int q = 0; q < m; ++q) e += c[(size_t) q] * c[(size_t) q]; e /= 2 * m; s.env += (e - s.env) * gt(m, e > s.env ? .006 : .11); s.lvl = 10 * std::log10(2 * s.env + 1e-12);
        if (s.act < 0) s.act = b.sty; if (s.act != b.sty && s.wet < .001) { s.act = b.sty; for (int c = 0; c < 2; ++c) { s.lx[c] = s.zd[c] = s.ep[c] = s.eq[c] = s.vl[c] = s.vh[c] = 0; s.hc[c] = 0; } s.lfOk = false; s.zm = 0; s.si = s.so = 1e-9; s.rest = .012; }      // a new style: fade its sound out, switch, measure its loudness, fade in
        s.rest = std::max(0., s.rest - m / sr); const int k = s.act; const bool ready = k == b.sty && s.rest <= 0; s.wet += ((ready ? 1 : 0) - s.wet) * gt(m, ready ? .012 : .006); if (! s.lfOk) { s.lf[0] = F(k, s.lx[0]); s.lf[1] = F(k, s.lx[1]); s.lfOk = true; }
        const double mv = b.src == 0 ? 0 : b.src == 1 ? lfoNow : std::clamp((s.lvl + 48) / 40, 0., 1.), dr = std::clamp(b.drive + p.drive + (b.src ? b.mod * mv : 0), 0., 100.), G0 = s.G.from(std::pow(10., dr / 100 * gainDb(k) / 20), gl, m);
        double dg = 0; if (b.dyn != 0 && s.lvl > -70) { dg = std::clamp((s.lvl + 22) * (b.dyn / 100) * (b.dyn < 0 ? .75 : .9), -18., b.dyn < 0 ? 12. : 18.); } s.dgs += (dg - s.dgs) * gl; const double D0 = s.D.from(std::pow(10., s.dgs / 20), 1, m);      // left evens out, right makes it jump
        const double X0 = s.mix.from(b.mix / 100 * p.mix / 100 * (b.on ? 1 : 0) * std::min(1., dr / 2) * s.wet, .75, m), L0 = s.lev.from(muted || b.mute ? 0 : std::pow(10., b.level / 20), gl, m), W0 = s.wid.from(b.width / 100, gl, m), B0 = s.fb.from(b.on ? b.fb / 100 * .92 : 0, gl, m), T0 = s.T.from(std::pow(10., b.tone / 100 * 9 / 20), gl, m);      // drive 0 is clean
        const double per = sr / b.fbf; double ft = per - kDelay; while (ft < 2) ft += per; const double F0 = s.fd.from(ft, gt(m, .03), m); const bool ring = B0 > 1e-6 || s.fb.v > 1e-6;      // the whole way round, filters included, is one wave of the tone, or a few for high tones
        double si = 0, so = 0; const double step = std::pow(2., 1.5 + (100 - dr) / 100 * 7), tf = 1 - std::exp(-2 * kPi * 1400 / sr), zc = .0004 * 48000 / sr, dc = .00017 * 48000 / sr, a = gt(m, .09), mk0 = s.mk; const int hn = 1 + (int) std::floor(dr / 100 * 10 * sr / 48000); s.mk += (s.mkT - s.mk) * (s.rest > 0 ? 1 : a); 
        const auto& Q = kStyle[std::clamp(k, 0, kStyles - 1)]; const bool crush = crushed(k), emph = Q.emph != 0, voiced = Q.low != 0 || Q.high != 0; const double ea = Q.emph, ek = std::exp(-2 * kPi * Q.emphHz / sr / 4), lowG = std::pow(10., Q.low * .6 / 20) - 1, highG = std::pow(10., Q.high * .6 / 20) - 1, kl = 1 - std::exp(-2 * kPi * 180 / sr / 4), kh = 1 - std::exp(-2 * kPi * 3500 / sr / 4);      // lifted before and after the bend, and the voice of a tube or pedal
        if (s.G.d != 0 && s.rest <= 0)      // Auto gain knows at once what a move of the drive does to the level, so nothing jumps. Surge gives the jump back on purpose, always upwards
        {
            const double GB = G0 + s.G.d * m; double r = 1; if (! p.match) r = std::min(8., std::pow(GB, .45)) / std::min(8., std::pow(G0, .45)); else if (! crush && s.lvl > -70) r = comp(k, GB, s.hs) / comp(k, G0, s.hs); r = std::clamp(r, .25, 4.); s.so /= r * r;
            const double top = p.match ? (k == 44 ? 4 : 60) : 8, u = b.surge / 100; s.mkT = std::min(top, s.mkT * r); const double m0 = std::min(top, s.mk * r); s.mk = u > 0 ? std::max(m0, std::min({ top * 2, s.mkT * 2, m0 * std::pow(r > 1 ? r : 1 / r, u) })) : m0;
        }
        const double M1 = (s.mk - mk0) / m; constexpr unsigned mask = kRing - 1;
        for (size_t c = 0; c < 2; ++c)
        {
            auto& U = s.u[c]; auto& W = s.w[c]; auto& R = s.fr[c]; int pu = s.pu[c], pd = s.pd[c]; double lx = s.lx[c], lf = s.lf[c];
            for (int q = 0; q < m; ++q)
            {
                const double n = q + 1, G = G0 + s.G.d * n, mx = X0 + s.mix.d * n, mk = mk0 + M1 * n; double v0 = in[c][(size_t) q] * (D0 + s.D.d * n);
                if (ring) { const double del = F0 + s.fd.d * n, di = std::floor(del), df = del - di; const unsigned at = s.fp + (unsigned) q - (unsigned) di; const double r0 = R[at & mask], r1 = R[(at - 1) & mask]; v0 += std::tanh((r0 + (r1 - r0) * df) * 2) / 2 * (B0 + s.fb.d * n); }
                pu = (pu + 24) % 25; U[(size_t) pu] = U[(size_t) pu + 25] = v0; if (pu < 6) U[(size_t) pu + 50] = v0; double cr = 0; if (crush) { if (s.hc[c] <= 0) { const double u = U[(size_t) pu + 12]; s.hold[c] = k == 47 ? u : std::floor(u * step + .5) / step; s.hc[c] = k == 46 ? 1 : hn; } --s.hc[c]; cr = s.hold[c]; } double r = 0; const double clean = U[(size_t) pu + 24];      // the untouched sound; only what the heat changes is added
                for (int t4 = 0; t4 < 4; ++t4)
                {
                    const double v = dot(tab.ph.data() + t4 * 28, U.data() + pu, 28) * 4; double z = cr; if (! crush) { double eIn = v; if (emph) { s.ep[c] += (1 - ek) * (v - s.ep[c]); eIn = v + ea * (v - s.ep[c]); } s.le[c] = eIn; const double w = eIn * G, d = w - lx, fw = F(k, w); z = (std::abs(d) < 1e-5 ? f(k, (w + lx) / 2) : (fw - lf) / d) / G; lx = w; lf = fw; if (emph) { const double y0 = (z + ea * ek * s.eq[c]) / (1 + ea * ek); s.eq[c] += (1 - ek) * (y0 - s.eq[c]); z = y0; } if (voiced) { s.vl[c] += kl * (z - s.vl[c]); s.vh[c] += kh * (z - s.vh[c]); z += lowG * s.vl[c] + highG * (z - s.vh[c]); } } si += v * v; s.zm += (z - s.zm) * zc; so += (z - s.zm) * (z - s.zm); s.zd[c] += (z - s.zd[c]) * dc;
                    pd = (pd + 99) % 100; W[(size_t) pd] = W[(size_t) pd + 100] = ((z - s.zd[c]) * mk - v) * mx; if (t4 == 0) r = clean + dot(tab.h.data(), W.data() + pd, 100);      // taken at the first of the four, so the way through is 24 samples exactly
                }
                const double T = T0 + s.T.d * n; s.tz[c] += (r - s.tz[c]) * tf; const double o = T == 1 ? r : s.tz[c] / T + (r - s.tz[c]) * T; R[(s.fp + (unsigned) q) & mask] = o; y[c][(size_t) q] = o * (L0 + s.lev.d * n);
            }
            s.pu[c] = pu; s.pd[c] = pd; s.lx[c] = lx; s.lf[c] = lf;
        }
        s.fp += (unsigned) m; for (double v : s.le) { s.hs[(size_t) s.hp] = v; s.hp = (s.hp + 1) % kHist; } s.si += (si - s.si) * a; s.so += (so - s.so) * a; s.mkT = p.match ? (s.so > 1e-9 ? std::min(crush ? 1.3 : k == 44 ? 4. : 60., std::sqrt(s.si / s.so)) : s.mk) : std::min(8., std::pow(s.G.v, .45)); const float heat = b.on && ! b.mute && s.lvl > -75 ? (float) std::min(1., dr / 100 * b.mix / 100 * std::max(0., (s.lvl + 60) / 50)) : 0.f;
        live->heat[(size_t) index].store(heat, std::memory_order_relaxed); live->lvl[(size_t) index].store((float) s.lvl, std::memory_order_relaxed); live->drv[(size_t) index].store((float) dr, std::memory_order_relaxed); 
        const double sT = b.tm ? std::min(8e6 / sr, b.turbo) : 0, Z0 = s.ts.from(sT, gt(m, .05), m); if (std::abs(s.ts.v - sT) < 1e-4) s.ts.v = sT; const bool spr = Z0 > 1e-5 || s.ts.v > 1e-5; const double Z1 = s.ts.v, A0 = Spread::amount(Z0), A1 = Spread::amount(Z1);      // Turbo, Spread: the middle, smeared, goes to the sides
        const double tT = b.tm ? 0 : std::min(8000., std::floor(b.turbo * sr / 1000 + .5)), Q0 = s.tb.from(tT, gt(m, .05), m); if (std::abs(s.tb.v - tT) < .002) s.tb.v = tT; const double ck = std::exp(-1 / (.35 * sr)); constexpr unsigned tm = kTurbo - 1;      // width, then Turbo, Haas: the right side comes a few milliseconds later
        for (int q = 0; q < m; ++q) { const auto i = (size_t) q; const double l = y[0][i], r = y[1][i], M = (l + r) / 2; double S = (l - r) / 2 * (W0 + s.wid.d * (q + 1)); s.sm[s.tp & (Spread::kSize - 1)] = M; if (spr) { const double t = (double) (q + 1) / m; S += (A0 + (A1 - A0) * t) * Spread::read(s.sm, s.tp, (Z0 + (Z1 - Z0) * t) * sr / 1000); } const double A = M + S; double B = M - S; s.tr[s.tp & tm] = B; const double d = Q0 + s.tb.d * (q + 1); if (d > 1e-6) { const double di = std::floor(d), fr = d - di; const unsigned a0 = s.tp - (unsigned) di; const double u = s.tr[a0 & tm], v = s.tr[(a0 - 1) & tm]; B = u + (v - u) * fr; } ++s.tp; s.co[0] = s.co[0] * ck + A * A; s.co[1] = s.co[1] * ck + B * B; s.co[2] = s.co[2] * ck + A * B; sum[0][i] += A; sum[1][i] += B; }
        live->co[(size_t) index].store(s.co[0] + s.co[1] > 1e-6 ? (float) (s.co[2] / std::sqrt(s.co[0] * s.co[1] + 1e-20)) : 1.f, std::memory_order_relaxed);
    }
};
}
