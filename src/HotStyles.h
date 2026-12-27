// The 48 styles of Hot Paws: names, how far the drive goes, what is lifted before the bend, the voice after it, and the shapes themselves. The same as src_mock/styles.js.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
namespace hot
{
struct Style { const char* name; int type; double drive, emph, emphHz, low, high; const char* tip; };
inline constexpr const char* kTypes[] { "Clean", "Analog saturation", "Digital saturation", "Tape", "Tube", "Transistor", "Analog clipper", "Digital clipper", "Distortion", "Fuzz", "Folder", "Lo-fi" };
inline constexpr int kTypeCount = 12;
inline constexpr Style kStyle[] {
    { "Tape", 3, 42, 0, 0, 0, 0, "Soft and round, for anything." },
    { "Tube", 4, 42, 0, 0, 0, 0, "Warm, with even harmonics." },
    { "Hot Tube", 4, 42, 0, 0, 0, 0, "Lopsided and alive, breaks up early on one side." },
    { "Iron", 1, 42, 0, 0, 0, 0, "Like a transformer, slow and thick." },
    { "Hard clip", 7, 42, 0, 0, 0, 0, "Straight cut at the top. For kicks and rave leads. Was called Crunch." },
    { "Fuzz", 9, 42, 0, 0, 0, 0, "Broken and gritty." },
    { "Fold", 10, 26, 0, 0, 0, 0, "The wave folds back on itself, bright and synthetic." },
    { "Mirror", 10, 26, 0, 0, 0, 0, "Sharp folding, very bright." },
    { "Octave", 9, 24, 0, 0, 0, 0, "Adds the note one octave up." },
    { "Crush", 11, 42, 0, 0, 0, 0, "Old sampler: fewer bits and a lower rate." },
    { "Clean", 0, 20, -0.5, 1800, 1.6, 0, "Clean saturation: nearly transparent. Warms and thickens a little, never dirty, even at full drive." },
    { "Glow", 0, 18, 0, 0, 0, 0, "Barely there: a little warmth, never dirty." },
    { "Console", 1, 28, 0.4, 2000, 0.5, 0, "A big mixing desk: a hint of even harmonics, stays open." },
    { "Steel", 1, 36, -0.6, 250, 1, 0, "Heavier transformer: the lows bend first, the top stays clear." },
    { "Warm amp", 1, 34, 0.6, 800, 0.5, -2, "Power amp warmth, round top." },
    { "Curve", 2, 40, 0, 0, 0, 0, "Clean cubic curve: soft at first, then flat." },
    { "Smooth", 2, 42, 0, 0, 0, 0, "Bends from the very first bit, very even and dense." },
    { "Arc", 2, 42, 0, 0, 0, 0, "Between smooth and hard, neutral." },
    { "Sine", 2, 36, 0, 0, 0, 0, "Sine shaped knee, bright and tidy." },
    { "Worn tape", 3, 40, 2.5, 2500, 1.5, -2, "The highs melt first, a little more bottom." },
    { "Hot reel", 3, 42, 1.2, 1500, 1, 0, "Pushed hard: punchy, with a firm top." },
    { "Kit Cat 12AU7", 4, 42, 0, 0, -1, 1.5, "Low gain tube, stays clean longest." },
    { "Tabby Tom 12AU7 aged", 4, 42, 0, 0, 3, -4, "Years of use: less headroom, softer top." },
    { "Tuxedo 12AT7", 4, 42, 0, 0, 1, 2, "Medium gain, between clean and rich." },
    { "Old Tux 12AT7 aged", 4, 42, 0, 0, 3.5, -5, "Worn in: earlier heat, rounder top." },
    { "Gold Cat 12AX7", 4, 42, 0, 0, 2.5, 3, "High gain classic: balanced, silky top." },
    { "Meowlard 12AX7", 4, 42, 0, 0, 4, -4, "Creamy vintage: warm mids, soft top." },
    { "Bengal 12AX7", 4, 42, 0, 0, 3, 5, "Bold: strong lows, forward, sharp top." },
    { "Black Cat 12AX7", 4, 42, 0, 0, 3.5, -5.5, "Dark and smooth break up." },
    { "Snowy 12AX7", 4, 42, 0, 0, -1, 4, "Neutral, the cleanest of the 12AX7 cats." },
    { "Alley Cat 12AX7 aged", 4, 42, 0, 0, 3.5, -7, "Worn out: the earliest and heaviest, dark top." },
    { "Push-pull", 4, 42, 0, 0, 0, 0, "Two tubes back to back: odd harmonics, a little bite in quiet parts." },
    { "Germanium", 5, 38, 0, 0, 1, -3, "Old soft transistor, lopsided and woolly." },
    { "Silicon", 5, 40, 0.8, 700, 0, 1, "Tighter and brighter transistor." },
    { "Mosfet", 5, 40, 0, 0, 0, 0, "Tube like on top, firm below." },
    { "Diode pair", 6, 42, 0, 0, 0, 0, "Two diodes: rounds the peaks off, never fully flat." },
    { "One diode", 6, 42, 0, 0, 0, 0, "Only one side is clipped: thick, with even harmonics." },
    { "Op-amp", 6, 42, 0, 0, 0, -1, "Clean until the rail, then a rounded corner." },
    { "Soft knee", 7, 42, 0, 0, 0, 0, "Hard clip with a small rounded corner, for loud and clean." },
    { "Lopsided", 7, 42, 0, 0, 0, 0, "Clips one side sooner: louder second harmonic." },
    { "Overdrive", 8, 31, 3, 720, 0, -1.5, "Pedal style: the mids bend, the lows stay tight." },
    { "Distortion", 8, 38, 1.5, 1000, 0, -3, "Harder pedal: dense and full." },
    { "Screech", 8, 30, 1.5, 1200, -1, 1, "For screaming hardstyle leads." },
    { "Rave", 8, 40, 1, 500, 0, 0, "Lopsided drive with a folded edge, for stabs and hoovers." },
    { "Velcro", 9, 34, 0, 0, 0, 0, "Starved fuzz: quiet parts drop out, sputters." },
    { "Wrap", 10, 26, 0, 0, 0, 0, "Double folding, metallic." },
    { "Bits", 11, 42, 0, 0, 0, 0, "Fewer bits only." },
    { "Low rate", 11, 42, 0, 0, 0, 0, "Lower sample rate only." } };
inline constexpr int kStyles = (int) (sizeof(kStyle) / sizeof(kStyle[0]));
inline bool crushed(int k) { return k == 9 || k >= 46; }
/** Ten tubes: the same triode maths and settings as in Purrr Voice Channel (Koren model, published values per type; the ageing and the differences between the 12AX7 cats are our voicing). Worked out once, before sound runs. */
struct Tubes
{
    static constexpr int N = 4096; static constexpr double XM = 16, H = 2 * XM / N, S = .35; struct T { std::array<double, N + 1> f {}, F {}; }; std::array<T, 10> t;
    Tubes()
    {
        static constexpr double KP[3][5] { { 100, 1.4, 1060, 600, 300 }, { 21.5, 1.3, 1180, 84, 300 }, { 60, 1.35, 590, 300, 300 } }, SP[10][5] { { 1, 250, 10000, -8.5, 0 }, { 1, 250, 10000, -6.5, 1 }, { 2, 250, 22000, -2.5, 0 }, { 2, 250, 22000, -1.7, 1 }, { 0, 250, 100000, -1.8, 0 }, { 0, 300, 100000, -1.3, 0 }, { 0, 250, 150000, -1.5, 0 }, { 0, 250, 100000, -2.2, 0 }, { 0, 300, 220000, -2.6, 0 }, { 0, 250, 100000, -1.1, 1 } };
        for (size_t id = 0; id < 10; ++id)
        {
            const auto* s = SP[id]; const auto* k = KP[(int) s[0]]; const double p0 = k[0] * (s[4] > 0 ? .88 : 1), p2 = k[2] * (s[4] > 0 ? 1.35 : 1), B = s[1], RL = s[2];
            auto kor = [&](double g, double v) { const double e = v / k[3] * std::log(1 + std::exp(k[3] * (1 / p0 + g / std::sqrt(k[4] + v * v)))); return e > 0 ? 2 * std::pow(e, k[1]) / p2 : 0.; };
            auto sol = [&](double g, double I) { double lo = 0, hi = B / RL; I = std::min(std::max(I, lo), hi); for (int q = 0; q < 60; ++q) { if (I - kor(g, B - I * RL) > 0) hi = I; else lo = I; const double n = (lo + hi) / 2; if (hi - lo < 1e-13) { I = n; break; } I = n; } return I; };
            const double I0 = sol(s[3], .001), g = (sol(s[3] + .005, I0) - sol(s[3] - .005, I0)) * RL / .01; double I = I0; for (int i = 0; i <= N; ++i) { const double v = -XM + i * H; const auto n = (size_t) i; I = sol(s[3] + (v < 0 ? v : .4 * std::tanh(v / .4)), I); t[id].f[n] = (I - I0) * RL / g; if (i) t[id].F[n] = t[id].F[n - 1] + H * (t[id].f[n - 1] + t[id].f[n]) / 2; }
        }
    }
    double at(int id, double x, bool area) const { const auto& q = t[(size_t) id]; const double u = x * S; if (u <= -XM) return area ? (q.F[0] + (u + XM) * q.f[0]) / S / S : q.f[0] / S; if (u >= XM) return area ? (q.F[N] + (u - XM) * q.f[N]) / S / S : q.f[N] / S; const double z = (u + XM) / H; const int i = std::min(N - 1, (int) z); const double r = z - i, a = q.f[(size_t) i], b = q.f[(size_t) i + 1]; return area ? (q.F[(size_t) i] + H * (a * r + (b - a) * r * r / 2)) / S / S : (a + (b - a) * r) / S; }
    static const Tubes& get() { static const Tubes q; return q; }
};
constexpr double kPi = 3.14159265358979323846; inline double cube(double v) { return v * v * v; }
inline double shapeF(int k, double x)
{
    const double a = std::abs(x), s = x < 0 ? -1 : 1; (void) s; if(k >= 21 && k <= 30)return Tubes::get().at(k-21,x,false);switch (k)
    {
        case 10:return std::asinh(x+.3)-.29567304756342244;
        case 11:case 13:return std::asinh(x);
        case 12:return std::tanh(x+.2)-.19737532022490401;
        case 14:return std::tanh(x+.35)-.3363755443363322;
        case 15:return a<1.5?x-4./27*x*x*x:s;
        case 16:return x/(1+a);
        case 17:return std::atan(x*kPi/2)*2/kPi;
        case 18:return a<kPi/2?std::sin(x):s;
        case 19:return std::tanh(x);
        case 20:case 37:case 41:return a<=.6?x:a<1.4?s*(a-(a-.6)*(a-.6)/1.6):s;
        case 31:return std::tanh(x)-.45*x/(1+x*x);
        case 32:return x>0?1-std::exp(-x):-(1-std::exp(2*x))/2;
        case 33:return s*(1-std::exp(-a));
        case 34:return x>0?(x<2?x-x*x/4:1.):std::tanh(x);
        case 35:return std::asinh(3*x)/3;
        case 36:return x>0?std::asinh(3*x)/3:x/(1+.12*a);
        case 38:return a<=.85?x:a<1.15?s*(a-(a-.85)*(a-.85)/.6):s;
        case 39:return std::max(-.5, std::min(1., x));
        case 40:return a<1.5?x-4./27*x*x*x:s;
        case 42:return std::tanh(x)+.35*std::sin(2.2*x);
        case 43:return std::tanh(x+.25)-.24491866240370913+.25*std::sin(1.7*x);
        case 44:return a<.25?0.:a<.875?s*(a-.25)*1.6:s;
        case 45:return std::sin(x)+.3*std::sin(3*x); default:return x;}
}
inline double areaF(int k, double x)
{
    const double a = std::abs(x); auto lc = [](double v) { const double q = std::abs(v); return q+std::log1p(std::exp(-2*q))-0.69314718055994530942; }; auto cub = [&] { return a<1.5?x*x/2-x*x*x*x/27:.9375+a-1.5; }; if(k >= 21 && k <= 30)return Tubes::get().at(k-21,x,true);switch (k)
    {
        case 10:{const double v = x+.3;return v*std::asinh(v)-std::sqrt(1+v*v)-.29567304756342244*x;}case 11:case 13:return x*std::asinh(x)-std::sqrt(1+x*x);
        case 12:return lc(x+.2)-.19737532022490401*x;
        case 14:return lc(x+.35)-.3363755443363322*x;
        case 15:case 40:return cub();
        case 16:return a-std::log1p(a);
        case 17:{const double c = kPi/2;return (x*std::atan(c*x)-std::log1p(c*c*x*x)/(2*c))/c;}case 18:return a<kPi/2?1-std::cos(x):1+a-kPi/2;
        case 19:return lc(x);
        case 20:case 37:case 41:return a<=.6?x*x/2:a<1.4?x*x/2-cube(a-.6)/4.8:.98-.512/4.8+a-1.4;
        case 31:return lc(x)-.225*std::log1p(x*x);
        case 32:return x>0?x+std::exp(-x)-1:-x/2+std::exp(2*x)/4-.25;
        case 33:return a+std::exp(-a)-1;
        case 34:return x>0?(x<2?x*x/2-x*x*x/12:4./3+x-2):lc(x);
        case 35:return (3*x*std::asinh(3*x)-std::sqrt(1+9*x*x)+1)/9;
        case 36:return x>0?(3*x*std::asinh(3*x)-std::sqrt(1+9*x*x)+1)/9:a/.12-std::log1p(.12*a)/.0144;
        case 38:return a<=.85?x*x/2:a<1.15?x*x/2-cube(a-.85)/1.8:.64625+a-1.15;
        case 39:return x>1?x-.5:x<-.5?-.5*x-.125:x*x/2;
        case 42:return lc(x)-.35*std::cos(2.2*x)/2.2;
        case 43:return lc(x+.25)-.24491866240370913*x-.25*std::cos(1.7*x)/1.7;
        case 44:return a<.25?0.:a<.875?.8*(a-.25)*(a-.25):.3125+a-.875;
        case 45:return -std::cos(x)-.1*std::cos(3*x); default:return x*x/2;}
}
}
