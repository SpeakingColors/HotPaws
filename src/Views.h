// The controls and displays of the window, drawn like the mockup.
#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Processor.h"
#include "kit/Shell.h"
using juce::Colour; using juce::Graphics; using juce::String; using RF = juce::Rectangle<float>; using RI = juce::Rectangle<int>; using Just = juce::Justification; using Pt = juce::Point<float>;
namespace hue { constexpr juce::uint32 hot = 0xffFF1383, good = 0xff02EBBA, sky = 0xff6CC9F5, lav = 0xffCD92FE, pur = 0xffA43DFF, yel = 0xffFFD100, org = 0xffFFA600, grey = 0xff6b6890, dark = 0xff07081a; }
inline Colour bandCol(int i) { static constexpr juce::uint32 c[] { 0xffFF1383, 0xffFF9000, 0xffFFD100, 0xff02EBBA, 0xff6CC9F5, 0xffA43DFF, 0xffFE91E8, 0xffB6F23C, 0xffFF5C5C, 0xff3FA9FF, 0xffF2E9C9, 0xff00D7E8 }; return Colour(c[(i < 0 ? 1 : i) % 12]); }
inline void well(Graphics& g, RF r, const kit::Look& L, float rad) { r = r.reduced(.5f); g.setColour(juce::Colours::black.withAlpha(.28f)); g.fillRoundedRectangle(r, rad); g.setColour(L.ln); g.drawRoundedRectangle(r, rad, 1); }
inline void card(Graphics& g, RF r, const kit::Look& L) { g.setColour(juce::Colours::black.withAlpha(.22f)); g.fillRoundedRectangle(r.translated(0, 2), 12); r = r.reduced(.5f); g.setColour(L.pn); g.fillRoundedRectangle(r, 12); g.setGradientFill({ juce::Colours::white.withAlpha(.04f), 0, r.getY(), juce::Colours::transparentWhite, 0, r.getCentreY(), false }); g.fillRoundedRectangle(r, 12); g.setColour(L.ln); g.drawRoundedRectangle(r, 12, 1); }
/** Text on a base line, like a canvas draws it. */
inline void say(Graphics& g, const String& t, float x, float y, const juce::Font& f, Colour c, int j = -1) { g.setFont(f); g.setColour(c); juce::GlyphArrangement a; a.addLineOfText(f, t, 0, 0); const float w = juce::GlyphArrangement::getStringWidth(f, t); a.draw(g, juce::AffineTransform::translation(x - (j == 0 ? w * .5f : j > 0 ? w : 0), y)); }
inline String noteName(double f) { const int m = juce::roundToInt(12 * std::log2(f / 440) + 69); static const char* const n[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return String(n[((m % 12) + 12) % 12]) + String((int) std::floor(m / 12.) - 1); }

/** Knob with its name above and its value in a pill below; the arc has the colour of the band. */
class HotKnob : public kit::ValueCtl
{
public:
    HotKnob(kit::Ui& u, juce::RangedAudioParameter& p, const par::Def& d, bool bigOne, int slot) : kit::ValueCtl(u, p, d.label, d.tip, { d.show, {} }), big(bigOne), bip(d.bipolar), band(slot) { setTitle(d.name); }
    void paint(Graphics& g) override
    {
        const auto& L = ui.L(); const float s = big ? 84.f : 46.f, lw = 4, cx = (float) getWidth() * .5f, cy = 20 + s * .5f, r = s * .5f - lw * .5f - 1, a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f, av = a0 + (a1 - a0) * norm(), am = bip ? a0 + (a1 - a0) * param.convertTo0to1(0) : a0;
        g.setColour(L.ttl); g.setFont(kit::fBold(14, 0)); g.drawText(name, -4, 0, getWidth() + 8, 18, Just::centred, false); const juce::PathStrokeType st(lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); auto arc = [&](float f, float t, Colour c) { juce::Path q; q.addCentredArc(cx, cy, r, r, 0, f, t, true); g.setColour(c); g.strokePath(q, st); };
        arc(a0, a1, juce::Colours::white.withAlpha(.09f)); if (std::abs(av - am) > .002f) arc(juce::jmin(av, am), juce::jmax(av, am), band < 0 ? L.acc : bandCol(band)); const float br = r - lw - 2; const Colour top(ui.look == 2 ? 0xff3d3d3d : ui.look == 1 ? 0xff32333c : 0xff3b3d78), bot(ui.look == 2 ? 0xff151515 : ui.look == 1 ? 0xff121317 : 0xff17183a);
        g.setGradientFill({ top, 0, cy - br, bot, 0, cy + br, false }); g.fillEllipse(cx - br, cy - br, 2 * br, 2 * br); { juce::Path q; q.addCentredArc(cx, cy, br - .5f, br - .5f, 0, -1.2f, 1.2f, true); g.setColour(juce::Colours::white.withAlpha(.16f)); g.strokePath(q, juce::PathStrokeType(1)); }
        const Pt c { cx, cy }; g.setColour(juce::Colours::white); g.drawLine({ c.getPointOnCircumference(br * .3f, av), c.getPointOnCircumference(br * .8f, av) }, 2.2f);
        const auto t = shown(); const auto f = kit::fMono(11.5f); const float w = juce::jmin((float) getWidth(), juce::jmax(56.f, juce::GlyphArrangement::getStringWidth(f, t) + 10)); const RF pill(cx - w * .5f, 20 + s + 4, w, 21); well(g, pill, L, 6); if (hasKeyboardFocus(true)) { g.setColour(L.selbd); g.drawRoundedRectangle(pill.reduced(.5f), 6, 1); } g.setColour(L.val); g.setFont(f); g.drawText(t, pill, Just::centred, false);
    }
private:
    bool big, bip; int band;
};
/** A few words in a dark frame, one of them chosen. */
class Choice : public kit::Tipped
{
public:
    Choice(kit::Ui& u, juce::RangedAudioParameter& p, const String& title, const juce::StringArray& names, const String& tip) : ui(u), at(p, [this](float v) { for (int i = 0; i < b.size(); ++i) b[i]->setToggleState(i == juce::roundToInt(v), juce::dontSendNotification); })
    {
        setTooltip(tip); setTitle(title); for (int i = 0; i < names.size(); ++i) { auto* k = b.add(new kit::Btn(u, names[i])); k->setTitle(title + " " + names[i]); k->setTooltip(tip); k->flat = true; k->h = 13; addAndMakeVisible(k); k->onClick = [this, i] { at.setValueAsCompleteGesture((float) i); if (onPick) onPick(i); }; } at.sendInitialUpdate();
    }
    std::function<void(int)> onPick;
    void resized() override { const auto r = getLocalBounds().reduced(3); const int n = b.size(); float sum = 0, x = (float) r.getX(); auto text = [](kit::Btn* k) { return juce::GlyphArrangement::getStringWidth(k->softFont(), k->text); }; for (auto* k : b) sum += text(k); const float more = ((float) (r.getWidth() - 2 * (n - 1)) - sum) / (float) n; for (auto* k : b) { const float w = text(k) + more; k->setBounds(juce::Rectangle<float>(x, (float) r.getY(), w, (float) r.getHeight()).toNearestInt()); x += w + 2; } }
    void paint(Graphics& g) override { well(g, getLocalBounds().toFloat(), ui.L(), 10); }
private:
    kit::Ui& ui; juce::OwnedArray<kit::Btn> b; juce::ParameterAttachment at;
};
/** The little curve of a style, 22 x 16. */
juce::Path styleIcon(int style); String shortName(int style);

/** What the displays show: spectra, levels and how hot every range is. */
struct Feed
{
    static constexpr int NP = 300; static constexpr double LO = 20, HI = 20000; using Row = std::array<double, NP>; static const Row& fr() { static const Row r = [] { Row q {}; for (int i = 0; i < NP; ++i) q[(size_t) i] = LO * std::pow(HI / LO, i / (NP - 1.)); return q; }(); return r; }
    explicit Feed(HotProcessor& q) : p(q) { in.fill(-120); out.fill(-120); }
    HotProcessor& p; Row in, out; bool frozen = false, live = false; float lv[4] { -90, -90, -90, -90 }, pk[2] { -90, -90 };  bool clip[2] {}; std::array<float, hot::kMax> heat {}, level {}, drive {}, mono {}; float lfo = 0; double phase = 0;
    void tick(double dt);
private:
    void spectrum(std::vector<std::atomic<float>>& ring, unsigned at, std::vector<float>& smooth, Row& to, double k); void setSize(int order); std::unique_ptr<juce::dsp::FFT> fft; std::vector<juce::dsp::Complex<float>> a, b; std::vector<float> win, sI, sO; unsigned seen = 0; double quiet = 1; int size = 0;
};

/** Colours of the fire: three layers from the outside to the core, the ground glow, the glow in the curve and the sparks. */
struct Flames { juce::uint32 bottom[3], top[3], ground, glow, glowEnd, line; int spark[3], young[3]; };
inline const Flames& flameSet(int n)
{
    static const Flames sets[] { { { 0x57FF1383, 0x80FF9000, 0xB3FFE15A }, { 0x00FF1383, 0x05FF5000, 0x0DFFA000 }, 0xff120603, 0xffFF7800, 0x00FF1383, 0xffFF9000, { 255, 140, 0 }, { 0, 90, 60 } },
                                 { { 0x8CA428FF, 0x997A40FF, 0xF26CC9F5 }, { 0x00A428FF, 0x146E32FF, 0x206450FF }, 0xff060318, 0xff3C5AFF, 0x00A428FF, 0xff5B6CFF, { 150, 90, 255 }, { 10, 135, 0 } } };
    return sets[n == 1 ? 1 : 0];
}
/** The big display: ranges, flames, dots and borders. */
class Display : public kit::Tipped
{
public:
    Display(kit::Ui& u, Feed& f) : ui(u), feed(f) { setTitle("Display"); }
    bool showIn = true, showOut = true; int sel = 0, vis = 1, flame = 0; std::function<void(int)> onSelect, onSwitch, onJoin; std::function<void(double)> onSplit; std::function<void(int, double, juce::Point<int>)> onMenu;
    void paint(Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override; void mouseExit(const juce::MouseEvent&) override { hover = {}; } void mouseDoubleClick(const juce::MouseEvent&) override; void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    static std::pair<double, double> edges(const hot::Params& q, int i) { return { i ? q.x[(size_t) i - 1] : 20., i < q.n - 1 ? q.x[(size_t) i] : 20000. }; } static double middle(const hot::Params& q, int i) { const auto e = edges(q, i); return std::sqrt(e.first * e.second); } Pt dotAt(int i) const { const auto q = feed.p.params(); return { X(middle(q, i)), Yd(q.b[(size_t) i].drive) }; } Pt borderAt(int i) const { return { X(feed.p.params().x[(size_t) i]), (PT + PB()) * .5f }; } bool dragging() const { return dragDot >= 0 || dragX >= 0; }
private:
    struct Hit { int dot = -1, x = -1; }; struct Spark { float x, y, v, l, s; }; static constexpr float PL = 38, PR = 38, PT = 44; float W() const { return (float) getWidth(); } float PB() const { return (float) getHeight() - 22; } float span() const { return W() - PL - PR; } float X(double f) const { return PL + (float) (std::log10(juce::jlimit(20., 20000., f) / 20) / 3) * span(); } double Fx(float x) const { return 20 * std::pow(1000., (double) ((x - PL) / span())); }
    float unit() const { return (PB() - PT - 34) / 100; } float Yd(double d) const { return PB() - 14 - (float) d * unit(); } float Ys(double d) const { return PT + (float) juce::jlimit(0., 1., (-6 - d) / 84) * (PB() - PT); } Hit hit(Pt) const; int rangeAt(float x) const { const auto q = feed.p.params(); int n = 0; for (int i = 0; i < q.n - 1; ++i) n += X(q.x[(size_t) i]) < x; return n; } void put(const String& id, double v); void letGo();
    template <class F> juce::Path line(const Feed::Row& r, F y) const { juce::Path s; const auto& f = Feed::fr(); s.preallocateSpace(3 * Feed::NP + 12); for (int i = 0; i < Feed::NP; ++i) { const float yy = y(r[(size_t) i]); if (i) s.lineTo(X(f[(size_t) i]), yy); else s.startNewSubPath(X(f[0]), yy); } return s; } void flames(Graphics&, int i, float x0, float x1, float h);
    kit::Ui& ui; Feed& feed; int dragDot = -1, dragX = -1; Hit hover; Pt last; double held = 0; juce::StringArray open; std::vector<Spark> fire; juce::Random rnd { 87 }; double lastDraw = 0; juce::Image flameImage { juce::Image::ARGB, 626, 202, true, juce::SoftwareImageType() };
};
/** In and out meters with their dB scale. */
class Meters : public kit::Tipped
{
public:
    Meters(kit::Ui& u, Feed& f) : ui(u), feed(f) { setTitle("Meters"); setTooltip("In and out peak meters in dB (blue safe, purple near 0 dB, pink clip). Click to reset the peaks."); }
    void mouseDown(const juce::MouseEvent&) override { feed.pk[0] = feed.pk[1] = -90; feed.clip[0] = feed.clip[1] = false; repaint(); } void paint(Graphics&) override;
private:
    kit::Ui& ui; Feed& feed;
};
/** How the chosen range is bent, with the sound as a dot on the line. */
class CurveView : public kit::Tipped { public: CurveView(Feed& f) : feed(f) { setTitle("Curve"); setTooltip("How this band is bent right now: in from left to right, out from bottom to top. The dot follows your sound."); } int sel = 0, vis = 1, flame = 0; void paint(Graphics&) override; private: Feed& feed; };
/** Mono check of the chosen band: how much left and right have in common. */
class MonoView : public kit::Tipped { public: MonoView(Feed& f) : feed(f) { setTitle("Mono check"); setTooltip("Mono check for this band: right is safe, left means it gets thinner when everything is played in mono."); } int sel = 0; void paint(Graphics&) override; private: Feed& feed; float v = 0; bool on = false; };
class WaveView : public kit::Tipped { public: WaveView(Feed& f) : feed(f) { setTitle("Movement now"); setTooltip("The movement right now."); } int sel = 0; void paint(Graphics&) override; private: Feed& feed; };
