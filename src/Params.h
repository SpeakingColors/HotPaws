// Every knob: id, range, how it reads, info bubble. Texts are the mockup's.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "HotEngine.h"
namespace par
{
using juce::String;
inline String trim0(String s) { return s.containsChar('.') ? s.trimCharactersAtEnd("0").trimCharactersAtEnd(".") : s; }
inline String hz(float v) { return v < 999.5f ? String(juce::roundToInt(v)) + " Hz" : trim0(String(v / 1000, v < 10000 ? 2 : 1)) + " kHz"; } inline String db(float v) { return (v > .049f ? "+" : "") + String(std::abs(v) < .05f ? 0.f : v, 1) + " dB"; } inline String pct(float v) { return String(juce::roundToInt(v)) + "%"; } inline String spct(float v) { return (v > .5f ? "+" : "") + pct(v); }
struct Def { const char *id, *name, *label; float min, max, def; bool log, bipolar; String (*show)(float); const char* tip; float mid = 0; /* the value in the middle of the knob */ };
inline const std::vector<Def>& range()
{
    static const std::vector<Def> d {
        { "drive", "Drive", "Drive", 0, 100, 25, false, false, pct, "How hot this band gets. Drag its dot on the display up and down for the same." }, { "mix", "Mix", "Mix", 0, 100, 100, false, false, pct, "Dry and hot sound of this band, blended. Both stay in time, so nothing gets hollow." }, { "level", "Level", "Level", -24, 12, 0, false, true, db, "Level of this band after the heat." },
        { "tone", "Tone", "Tone", -100, 100, 0, false, true, [](float v) { return std::abs(v) < 1 ? String("Flat") : (v < 0 ? "Dark " : "Bright ") + String(juce::roundToInt(std::abs(v))); }, "Darker or brighter, after the heat." }, { "dyn", "Dynamics", "Dynamics", -100, 100, 0, false, true, [](float v) { return std::abs(v) < 1 ? String("Off") : (v < 0 ? "Even " : "Jump ") + String(juce::roundToInt(std::abs(v))); }, "Left: evens the band out before the heat, thick and steady. Right: makes it jump, more punch and more space." },
        { "width", "Width", "Width", 0, 200, 100, false, false, pct, "Stereo width of this band. 0 is mono, good for bass. 100 is as it was." }, { "turbo", "Turbo", "Turbo", 0, 30, 0, false, false, [](float v) { return v < .05f ? String("Off") : String(v, 1) + " ms"; }, "Stereo Turbo for this band, up to 30 ms. Haas: the right side comes a little later, so it gets really wide. Great on highs and leads, keep it off on bass. Spread: widens mono sounds too and stays safe in mono. Above about 12 ms, short hits can start to sound double.", 12 }, { "surge", "Surge", "Surge", 0, 100, 0, false, false, [](float v) { return v < .5f ? String("Off") : pct(v); }, "A burst of level each time the drive moves: by hand, from your DAW, or with the Beat and Level movement. The faster it moves, the bigger the burst, up to 6 dB. Then it settles back." }, { "fb", "Feedback", "Feedback", 0, 100, 0, false, false, [](float v) { return v < .5f ? String("Off") : pct(v); }, "Feeds the hot sound back in, so it starts to ring and growl. Up high it sings." }, { "fbf", "Feedback tone", "at", 40, 4000, 220, true, false, hz, "The tone the feedback rings at. Tune it to a note of your track." }, { "mod", "Movement amount", "Amount", -100, 100, 0, false, true, spct, "How far the movement pushes the drive up or down." } };
    return d;
}
inline const std::vector<Def>& global()
{
    static const std::vector<Def> d { { "gdrive", "All drive", "All drive", -50, 50, 0, false, true, spct, "Turns the drive of every band up or down together." }, { "gmix", "Total mix", "Mix", 0, 100, 100, false, false, pct, "Dry and hot sound of the whole plugin." }, { "out", "Output", "Out", -24, 24, 0, false, true, db, "Output level." } };
    return d;
}
inline juce::StringArray turbos() { return { "Haas", "Spread" }; } inline constexpr const char* turboTip = "How Turbo widens. Haas: the right side comes later. Very wide, but it thins out in mono, so watch the mono check. Spread: a smeared copy goes to the sides only. It widens mono sounds too, and in mono you hear exactly the sound without it.";
inline const Def& of(const String& id) { for (auto* v : { &range(), &global() }) for (auto& d : *v) if (id == d.id) return d; jassertfalse; return range()[0]; }
inline const juce::StringArray& styles() { static const juce::StringArray s = [] { juce::StringArray a; for (auto& k : hot::kStyle) a.add(k.name); return a; }(); return s; } inline juce::StringArray sources() { return { "Off", "Beat", "Level" }; } inline juce::StringArray rates() { return { "4", "2", "1", "1/2", "1/4" }; } inline juce::StringArray waves() { return { "Round", "Down", "Up", "Gate" }; }
inline const std::array<const char*, 5>& words() { static const std::array<const char*, 5> w { "sty", "on", "mute", "src", "tm" }; return w; } inline constexpr float kX[] { 200, 1000, 3000, 6000, 10000, 11000, 12000, 13000, 14000, 15000, 16000 };
inline String id(int band, const char* what) { return "r" + String(band + 1) + what; } inline String xid(int i) { return "x" + String(i + 1); }
}
