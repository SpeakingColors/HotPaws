#include "Processor.h"
#include "Editor.h"
using juce::String;

static juce::NormalisableRange<float> logRange(float lo, float hi) { return { lo, hi, [](float a, float b, float n) { return a * std::pow(b / a, n); }, [](float a, float b, float v) { return juce::jlimit(0.f, 1.f, std::log(v / a) / std::log(b / a)); }, [](float a, float b, float v) { return juce::jlimit(a, b, v); } }; }
static juce::NormalisableRange<float> plain(const par::Def& d) { juce::NormalisableRange<float> r(d.min, d.max); if (d.mid > 0) r.setSkewForCentre(d.mid); return r; }
static float typed(const String& t) { const auto s = t.trim().toLowerCase(); const float v = s.retainCharacters("0123456789.-").getFloatValue(); return s.startsWith("dark") || s.startsWith("even") ? -v : v * (s.contains("khz") ? 1000.f : 1.f); }
juce::AudioProcessorValueTreeState::ParameterLayout HotProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; using C = juce::AudioParameterChoice; using B = juce::AudioParameterBool; auto id = [](const String& s) { return juce::ParameterID { s, 1 }; };
    auto num = [&](const String& i, const String& name, const par::Def& d) { const auto show = d.show; return std::make_unique<juce::AudioParameterFloat>(id(i), name, d.log ? logRange(d.min, d.max) : plain(d), d.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction([show](float v, int) { return show(v); }).withValueFromStringFunction([](const String& t) { return typed(t); })); };
    for (auto& d : par::global()) l.add(num(d.id, d.name, d)); l.add(std::make_unique<B>(id("match"), "Auto gain", true)); l.add(std::make_unique<B>(id("bypass"), "Bypass", false)); l.add(std::make_unique<C>(id("rate"), "Beat length", par::rates(), 2)); l.add(std::make_unique<C>(id("shape"), "Beat shape", par::waves(), 0)); l.add(std::make_unique<juce::AudioParameterInt>(id("count"), "Bands", 1, hot::kMax, 1));
    for (int i = 0; i < hot::kMax - 1; ++i) l.add(std::make_unique<juce::AudioParameterFloat>(id(par::xid(i)), "Border " + String(i + 1), logRange(30, 16000), par::kX[i], juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return par::hz(v); }).withValueFromStringFunction([](const String& t) { return typed(t); })));
    for (int i = 0; i < hot::kMax; ++i)
    {
        const String t = "Band " + String(i + 1) + " "; auto g = std::make_unique<juce::AudioProcessorParameterGroup>("range" + String(i + 1), "Band " + String(i + 1), "|"); g->addChild(std::make_unique<C>(id(par::id(i, "sty")), t + "style", par::styles(), 0)); g->addChild(std::make_unique<B>(id(par::id(i, "on")), t + "on", true)); g->addChild(std::make_unique<B>(id(par::id(i, "mute")), t + "mute", false)); g->addChild(std::make_unique<C>(id(par::id(i, "src")), t + "movement", par::sources(), 0)); g->addChild(std::make_unique<C>(id(par::id(i, "tm")), t + "Turbo mode", par::turbos(), 0));
        for (auto& d : par::range()) g->addChild(num(par::id(i, d.id), t + d.name, d)); l.add(std::move(g));
    }
    return l;
}
const juce::StringArray& HotProcessor::keys()
{
    static const juce::StringArray k = [] { juce::StringArray s { "gdrive", "gmix", "out", "match", "rate", "shape", "count" }; for (int i = 0; i < hot::kMax - 1; ++i) s.add(par::xid(i)); for (int i = 0; i < hot::kMax; ++i) { for (auto* w : par::words()) s.add(par::id(i, w)); for (auto& d : par::range()) s.add(par::id(i, d.id)); } return s; }(); return k;
}
static std::vector<kit::Presets::P> factory()
{
    using M = std::map<String, float>; enum { Tape, Tube, HotTube, Iron, Crunch, Fuzz, Fold, Mirror, Octave, Crush };
    auto p = [](const char* name, std::vector<float> x, std::vector<M> b, M g = {})
    {
        kit::Presets::P q; q.name = name; auto& v = q.v; v = { { "gdrive", 0 }, { "gmix", 100 }, { "out", 0 }, { "match", 1 }, { "rate", 2 }, { "shape", 0 }, { "count", (float) b.size() } }; for (auto& [k, y] : g) v[k] = y; for (int i = 0; i < (int) x.size(); ++i) v[par::xid(i)] = x[(size_t) i];
        for (int i = 0; i < (int) b.size(); ++i) { for (auto& d : par::range()) v[par::id(i, d.id)] = d.def; v[par::id(i, "sty")] = v[par::id(i, "mute")] = v[par::id(i, "src")] = v[par::id(i, "tm")] = 0; v[par::id(i, "on")] = 1; for (auto& [k, y] : b[(size_t) i]) v["r" + String(i + 1) + k] = y; } return q;
    };
    return { p("Init", {}, { { { "drive", 0 } } }), p("Warm Tape", { 150, 3000 }, { { { "drive", 22 } }, { { "drive", 28 } }, { { "drive", 18 } } }), p("Tube Mix", { 120, 900, 6000 }, { { { "sty", Iron }, { "drive", 15 }, { "width", 60 } }, { { "sty", Tube }, { "drive", 24 } }, { { "sty", Tube }, { "drive", 20 } }, { { "drive", 14 }, { "tone", 15 } } }),
             p("Rave Lead", { 300, 2500 }, { { { "drive", 30 } }, { { "sty", Crunch }, { "drive", 42 }, { "width", 125 } }, { { "sty", Tube }, { "drive", 35 }, { "tone", 20 }, { "width", 140 } } }), p("Hardstyle Kick", { 110, 900 }, { { { "drive", 35 }, { "dyn", -30 }, { "width", 0 } }, { { "sty", Crunch }, { "drive", 70 }, { "dyn", -35 } }, { { "sty", Fuzz }, { "drive", 55 }, { "tone", -20 }, { "level", -2 } } }),
             p("Acid Fire", { 200 }, { { { "drive", 30 }, { "width", 0 } }, { { "sty", HotTube }, { "drive", 68 }, { "fb", 35 }, { "fbf", 440 } } }), p("Bass Growl", { 90, 700 }, { { { "sty", Iron }, { "drive", 30 }, { "width", 0 } }, { { "sty", HotTube }, { "drive", 62 }, { "src", 2 }, { "mod", 30 } }, { { "sty", Fold }, { "drive", 35 }, { "mix", 45 } } }),
             p("Vocal Edge", { 200, 2200, 7000 }, { { { "drive", 10 } }, { { "sty", Tube }, { "drive", 30 } }, { { "sty", Tube }, { "drive", 38 }, { "mix", 70 } }, { { "drive", 8 } } }), p("Drum Smash", { 140, 3500 }, { { { "sty", Iron }, { "drive", 35 }, { "dyn", 30 } }, { { "sty", Crunch }, { "drive", 48 }, { "dyn", -45 }, { "mix", 65 } }, { { "drive", 40 }, { "dyn", -25 } } }),
             p("Pump Heat", { 160 }, { { { "drive", 20 }, { "width", 0 } }, { { "sty", HotTube }, { "drive", 20 }, { "src", 1 }, { "mod", 55 } } }, { { "rate", 4 }, { "shape", 2 } }), p("Old Sampler", {}, { { { "sty", Crush }, { "drive", 45 }, { "mix", 85 } } }), p("Octave Sparkle", { 1200 }, { { { "drive", 12 } }, { { "sty", Octave }, { "drive", 45 }, { "mix", 35 }, { "tone", 20 } } }),
             p("Ring Monster", { 180 }, { { { "drive", 30 }, { "width", 0 } }, { { "sty", Fold }, { "drive", 55 }, { "fb", 80 }, { "fbf", 110 }, { "src", 1 }, { "mod", 35 } } }, { { "rate", 3 } }),
             p("Surgeon", { 60, 100, 170, 290, 480, 820, 1400, 2300, 3900, 6600, 11000 }, std::vector<M>(12, M { { "sty", 10 }, { "drive", 20 } })),
             p("Eight Fires", { 70, 160, 380, 900, 2100, 4800, 10000 }, { { { "sty", 3 }, { "drive", 14 }, { "width", 0 } }, { { "sty", 25 }, { "drive", 22 }, { "width", 40 } }, { { "sty", 26 }, { "drive", 26 } }, { { "sty", 12 }, { "drive", 30 } }, { { "sty", 20 }, { "drive", 26 }, { "width", 115 } }, { { "sty", 37 }, { "drive", 24 }, { "width", 125 } }, { { "sty", 19 }, { "drive", 26 }, { "width", 135 } }, { { "sty", 11 }, { "drive", 40 }, { "width", 140 } } }),
             p("Surge Pump", { 150 }, { { { "sty", 3 }, { "drive", 15 }, { "width", 0 } }, { { "sty", 20 }, { "drive", 18 }, { "src", 1 }, { "mod", 60 }, { "surge", 100 } } }, { { "rate", 4 }, { "shape", 1 } }),
             p("Cat Tubes", { 140, 900, 5000 }, { { { "sty", 13 }, { "drive", 24 }, { "width", 50 } }, { { "sty", 25 }, { "drive", 34 } }, { { "sty", 26 }, { "drive", 30 } }, { { "sty", 29 }, { "drive", 26 }, { "width", 115 } } }), p("Loud and Clean", { 120, 4000 }, { { { "sty", 15 }, { "drive", 22 }, { "width", 0 } }, { { "sty", 38 }, { "drive", 30 } }, { { "sty", 17 }, { "drive", 22 } } }),
             p("Hardcore Stab", { 180, 2500 }, { { { "sty", 35 }, { "drive", 30 }, { "width", 0 } }, { { "sty", 43 }, { "drive", 58 } }, { { "sty", 42 }, { "drive", 40 }, { "width", 130 }, { "turbo", 6 } } }), p("Spread Lead", { 250, 3000 }, { { { "drive", 20 }, { "width", 0 } }, { { "sty", 20 }, { "drive", 28 }, { "turbo", 12 }, { "tm", 1 } }, { { "sty", 19 }, { "drive", 26 }, { "width", 120 }, { "turbo", 20 }, { "tm", 1 } } }), p("Wide Top Tape", { 250, 3500 }, { { { "sty", 10 }, { "width", 0 } }, { { "drive", 25 } }, { { "sty", 19 }, { "drive", 32 }, { "width", 130 }, { "turbo", 8 } } }) };
}
HotProcessor::HotProcessor() : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "HotPaws", layout()), presets(apvts, "Hot Paws Saturator", keys(), factory())
{
    engine.live = &live; for (auto& k : keys()) raw.push_back(apvts.getRawParameterValue(k)); raw.push_back(apvts.getRawParameterValue("bypass")); setLatencySamples(hot::kDelay);
}
bool HotProcessor::isBusesLayoutSupported(const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o; }
hot::Params HotProcessor::params() const
{
    size_t i = 0; auto v = [&] { return (double) raw[i++]->load(std::memory_order_relaxed); }; auto n = [&] { return juce::roundToInt(v()); }; hot::Params p; p.drive = v(); p.mix = v(); p.out = v(); p.match = v() > .5; p.rate = n(); p.shape = n(); p.n = juce::jlimit(1, hot::kMax, n()); p.solo = solo.load(std::memory_order_relaxed); double low = 0; for (auto& x : p.x) { x = juce::jmax(v(), low); low = x * 1.1; }      // borders never cross
    for (auto& b : p.b) { b.sty = n(); b.on = v() > .5; b.mute = v() > .5; b.src = n(); b.tm = v() > .5; for (double* q : { &b.drive, &b.mix, &b.level, &b.tone, &b.dyn, &b.width, &b.turbo, &b.surge, &b.fb, &b.fbf, &b.mod }) *q = v(); } p.bypass = v() > .5; return p;
}
void HotProcessor::prepareToPlay(double sr, int block) { rate = sr > 0 ? sr : 48000; spare.assign((size_t) juce::jmax(512, block), 0); engine.prepare(rate.load()); setLatencySamples(hot::kDelay); }
void HotProcessor::run(juce::AudioBuffer<float>& b, bool byp)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), nc = getMainBusNumOutputChannels(); if (! n || ! nc || spare.empty()) return; auto p = params(); if (byp) p.bypass = true;
    if (auto* h = getPlayHead()) if (const auto pos = h->getPosition()) { if (const auto t = pos->getBpm()) if (*t > 1) bpm = *t; if (pos->getIsPlaying()) if (const auto q = pos->getPpqPosition()) p.beat = juce::jmax(0., *q); } p.bpm = bpm; engine.set(p);
    float* L = b.getWritePointer(0); float* R0 = nc > 1 ? b.getWritePointer(1) : nullptr; float pk[4] {}; const int step = (int) spare.size();
    for (int i = 0; i < n; i += step)
    {
        const int m = juce::jmin(step, n - i); float* x = L + i; float* y = R0 ? R0 + i : spare.data(); if (! R0) std::copy(x, x + m, y); auto top = [&](int k) { for (int q = 0; q < m; ++q) { pk[k] = juce::jmax(pk[k], std::abs(x[q])); pk[k + 1] = juce::jmax(pk[k + 1], std::abs(y[q])); } }; top(0); engine.process(x, y, m); top(2);
    }
    for (int c = 0; c < 4; ++c) if (pk[c] > peak[c].load(std::memory_order_relaxed)) peak[c].store(pk[c], std::memory_order_relaxed);
}
void HotProcessor::getStateInformation(juce::MemoryBlock& m) { if (auto x = apvts.copyState().createXml()) copyXmlToBinary(*x, m); }
void HotProcessor::setStateInformation(const void* d, int n) { if (auto x = getXmlFromBinary(d, n)) if (x->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*x)); }
juce::AudioProcessorEditor* HotProcessor::createEditor() { return new HotEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HotProcessor(); }
