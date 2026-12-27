#pragma once
#include "Views.h"
class HotBody : public kit::Shell, private juce::Timer
{
public:
    explicit HotBody(HotProcessor&); ~HotBody() override { stopTimer(); p.solo = -1; } void paint(Graphics&) override; bool keyPressed(const juce::KeyPress&) override; void refresh() { timerCallback(); }
    void select(int); int selected() const { return sel; } int count() const { return juce::roundToInt(get("count")); } void split(double f); void join(int border, bool later = true); void setCount(int n); void bandMenu(int band, double f, juce::Point<int> at); Display* display() { return disp; } Feed feed;
private:
    void timerCallback() override; void put(const String& id, float v); float get(const String& id) const { return p.apvts.getRawParameterValue(id)->load(); } juce::RangedAudioParameter& q(const String& id) { return *p.apvts.getParameter(id); } void flip(const String& id) { put(id, get(id) > .5f ? 0.f : 1.f); refresh(); } void copyRange(int from, int to); template <class T> T* own(T* c) { parts.add(c); addAndMakeVisible(c); return c; }
    kit::Btn* btn(const String& t, const String& title, const String& tip, std::function<void()>, juce::uint32 col = 0); kit::Btn* tab(const String& t, const String& tip, std::function<void()>, int x, int w); void dim(juce::Component* c, bool on) { c->setAlpha(on ? 1.f : .35f); c->setEnabled(on); }
    HotProcessor& p; juce::OwnedArray<juce::Component> parts, rangeParts; std::map<String, juce::Component*> kn; Display* disp; Meters* meters; CurveView* curve; WaveView* wave; MonoView* mono; juce::Array<kit::Btn*> counts; juce::Array<juce::Component*> soft; kit::Pick *typeP = nullptr, *styP = nullptr; std::map<String, float> clip; int setStyle(int style); int stepType(int d); int stepStyle(int d); juce::RangedAudioParameter& bandQ(const char* w) { return q(par::id(sel, w)); } std::map<String, float> copyBand(int b) const; void pasteBand(int b, const std::map<String, float>& v); kit::Btn *tIn, *tOut, *tFrz, *addB, *delB, *soloB, *levelB, *bypB; Choice *rates, *waves; kit::Toggle *onB = nullptr, *muteB = nullptr; int sel = -1, tick = 0; String sig, which; double last = 0;
};
struct HotBodyHolder { explicit HotBodyHolder(HotProcessor& p) : body(p) {} HotBody body; };
class HotEditor : private HotBodyHolder, public kit::ShellEditor { public: explicit HotEditor(HotProcessor& p) : HotBodyHolder(p), kit::ShellEditor(p, body) {} HotBody& window() { return body; } };
