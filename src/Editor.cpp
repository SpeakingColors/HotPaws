#include "Editor.h"
#include "BinaryData.h"
namespace kit
{
Fonts& fonts()
{
    static Fonts f = [] { auto t = [](const char* d, int n) { return juce::Typeface::createSystemTypefaceFor(d, (size_t) n); }; return Fonts { t(BinaryData::BarlowCondensedMedium_ttf, BinaryData::BarlowCondensedMedium_ttfSize), t(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize), t(BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize), t(BinaryData::JetBrainsMonoRegular_ttf, BinaryData::JetBrainsMonoRegular_ttfSize) }; }();
    return f;
}
}
static kit::Product product()
{
    kit::Product q; q.name = "Hot Paws Saturator"; q.pinkFrom = 4; q.pinkTo = 8; q.repo = "HotPaws"; q.version = JucePlugin_VersionString; q.about = "Saturation for up to six ranges."; q.w = 1300; q.h = 700; q.base = 1; q.cheek = 30; q.headH = 56; q.soft = true; q.sub = String::fromUTF8("Studio 87 \xc2\xb7 heat for every range"); q.logoSvg = BinaryData::hotpaws_svg; q.wide = true; q.history = true; q.tight = true; q.barX = 307; q.nameW = 136; q.accent = 0xffFF9000; q.accent2 = 0xffFFA600; q.choices = { { "Visuals", "vis", { "Calm (no flames)", "Pretty" }, 1 } };
    q.guide = { "Drag a dot up: that range gets hotter. The flames show how much is really happening.", "Double click the display to split it into ranges, drag a border to move it, double click a border to join two ranges.", "Pick a style for each range. Tape and Tube are gentle, Crunch and Fuzz are for kicks and rave, Fold and Mirror are bright and synthetic.", "Dynamics to the left makes a range thick and steady, to the right it jumps.", "Feedback makes it growl at the tone you choose. Movement lets the beat of your song or the level push the drive.", "Keep Same level on to judge the colour and not the volume.", "Keys: A Same level, B Bypass, F Freeze, Delete joins ranges, Ctrl Z undo, Shift drag for fine steps, wheel on a range changes Mix, Alt click a dot turns its heat off, double click a knob for its default." };
    return q;
}
kit::Btn* HotBody::btn(const String& t, const String& title, const String& tip, std::function<void()> f, juce::uint32 col) { auto* b = own(new kit::Btn(ui, t, tip)); b->setTitle(title); b->h = 15; b->hue = col; b->onClick = std::move(f); return b; }
kit::Btn* HotBody::tab(const String& t, const String& tip, std::function<void()> f, int x, int w) { auto* b = btn(t, t, tip, std::move(f)); b->h = 14; b->flat = true; b->setBounds(x, 76, w, 24); return b; }
HotBody::HotBody(HotProcessor& pr) : kit::Shell(product(), pr.presets), feed(pr), p(pr)
{
    p.presets.rescan(); disp = own(new Display(ui, feed)); disp->setBounds(38, 64, 1112, 406); disp->onSelect = [this](int i) { select(i); }; disp->onSwitch = [this](int i) { flip(par::id(i, "on")); }; disp->onJoin = [this](int i) { join(i); }; disp->onSplit = [this](double f) { split(f); }; meters = own(new Meters(ui, feed)); meters->setBounds(1158, 64, 104, 628); disp->showIn = setting("in", 1) != 0; disp->showOut = setting("out", 1) != 0;
    tIn = tab("In", "Show the sound going in (mint).", [this] { disp->showIn = ! disp->showIn; set("in", disp->showIn ? 1 : 0); refresh(); }, 52, 32); tOut = tab("Out", "Show the sound coming out (sky).", [this] { disp->showOut = ! disp->showOut; set("out", disp->showOut ? 1 : 0); refresh(); }, 86, 38); tFrz = tab("Freeze", "Freeze: holds the spectrum. Shortcut F.", [this] { feed.frozen = ! feed.frozen; refresh(); }, 126, 55);
    addB = tab("Split", "Split the chosen range in two (up to 6). Double click the display splits it right there.", [this] { split(Display::middle(p.params(), sel)); }, 1046, 44); delB = tab("Join", "Join the chosen range with the one next to it. Double click a border does the same.", [this] { join(juce::jmax(0, sel - 1)); }, 1092, 44);
    soloB = btn("Solo", "Solo", "Solo: hear only this range.", [this] { p.solo = p.solo == sel ? -1 : sel; refresh(); }, hue::hot); soloB->h = 13; soloB->setBounds(455, 486, 38, 22); curve = own(new CurveView(feed)); curve->setBounds(229, 543, 112, 112); wave = own(new WaveView(feed)); wave->setBounds(849, 488, 96, 18);
    rates = own(new Choice(ui, q("rate"), "Beats", par::rates(), "Length of the wave, in time with your song. Shared by all ranges.")); rates->setBounds(819, 593, 126, 28); waves = own(new Choice(ui, q("shape"), "Wave", par::waves(), "Shape of the wave. Shared by all ranges.")); waves->setBounds(819, 627, 126, 28); int x = 975; for (auto& d : par::global()) { auto* k = own(new HotKnob(ui, q(d.id), d, false, -1)); k->setBounds(x, 536, 56, 92); x += 56; }
    levelB = btn("Same level", "Same level", "Same level: every range stays as loud as it was, so you hear the colour and not the volume. Off: more drive gets louder. Shortcut A.", [this] { flip("match"); }, hue::good); levelB->setBounds(975, 656, 80, 28); bypB = btn("Bypass", "Bypass", "Bypass: compare with the untouched sound. Shortcut B.", [this] { flip("bypass"); }, hue::hot); bypB->setBounds(1060, 656, 79, 28);
    prev.setTitle("Previous preset"); next.setTitle("Next preset"); name.setTitle("Preset list"); zoom.setTitle("Window size"); setWantsKeyboardFocus(true); select(0); onTravel = [this] { p.solo = -1; refresh(); }; onSettings = [this] { disp->vis = curve->vis = juce::jlimit(0, 1, setting("vis", 1)); startTimerHz(ui.power ? 15 : 30); repaint(); }; bubbles.toFront(false); onSettings(); timerCallback();
}
void HotBody::put(const String& id, float v) { auto& a = q(id); const float to = a.convertTo0to1(v); if (a.getValue() == to) return; a.beginChangeGesture(); a.setValueNotifyingHost(to); a.endChangeGesture(); }
void HotBody::copyRange(int a, int b) { for (auto* w : par::words()) put(par::id(b, w), get(par::id(a, w))); for (auto& d : par::range()) put(par::id(b, d.id), get(par::id(a, d.id))); }
void HotBody::select(int i)
{
    i = juce::jlimit(0, count() - 1, i); if (i == sel && ! rangeParts.isEmpty()) return; sel = disp->sel = curve->sel = wave->sel = i; if (p.solo >= 0) p.solo = i; kn.clear(); rangeParts.clear(); auto add = [this](auto* c, int x, int y, int w, int h) { rangeParts.add(c); addAndMakeVisible(c); c->setBounds(x, y, w, h); return c; }; auto id = [&](const char* w) -> juce::RangedAudioParameter& { return q(par::id(i, w)); };
    add(new Styles(ui, id("sty")), 49, 513, 151, 171); onB = add(new kit::Toggle(ui, id("on"), "On", "Saturation of this range on or off. Alt click a dot does the same."), 421, 486, 31, 22); onB->h = 13; onB->hue = hue::good; onB->setTitle("Heat on"); muteB = add(new kit::Toggle(ui, id("mute"), "Mute", "Mute: take this range out."), 497, 486, 40, 22); muteB->h = 13; muteB->hue = hue::hot;
    auto* src = add(new Choice(ui, id("src"), "Movement", par::sources(), "What moves the drive of this range. Off: nothing. Beat: a wave in time with your song. Level: louder parts get hotter."), 763, 536, 182, 28); src->onPick = [this, i](int k) { if (k && std::abs(get(par::id(i, "mod"))) < .5f) put(par::id(i, "mod"), 40); };
    struct K { const char* id; int x, y, w; bool big; }; const K ks[] { { "drive", 341, 534, 84, true }, { "mix", 425, 553, 56, false }, { "level", 481, 553, 56, false }, { "tone", 567, 540, 56, false }, { "dyn", 623, 540, 56, false }, { "width", 679, 540, 56, false }, { "mod", 763, 593, 56, false } }; for (auto& k : ks) kn[k.id] = add(new HotKnob(ui, id(k.id), par::of(k.id), k.big, i), k.x, k.y, k.w, k.big ? 130 : 92);
    kn["fb"] = add(new HotBox(ui, id("fb"), par::of("fb"), 46), 567, 663, 98, 21); kn["fbf"] = add(new HotBox(ui, id("fbf"), par::of("fbf"), 54), 669, 663, 67, 21); bubbles.toFront(false); sig = {}; disp->repaint();
}
void HotBody::split(double f)
{
    const int n = count(); if (n >= hot::kMax) return; const auto P = p.params(); int i = 0; while (i < n - 1 && P.x[(size_t) i] < f) ++i; const auto [a, b] = Display::edges(P, i); if (b / a < 2) return; f = juce::jlimit(a * 1.3, b / 1.3, f); for (int k = n; --k > i;) copyRange(k, k + 1); copyRange(i, i + 1); for (int k = n - 1; --k >= i;) put(par::xid(k + 1), (float) P.x[(size_t) k]); put(par::xid(i), (float) f); put("count", (float) (n + 1)); sel = -1; select(i + 1); refresh();
}
void HotBody::join(int k)
{
    const int n = count(); if (n < 2 || k < 0 || k > n - 2) return; const auto P = p.params(); p.solo = -1; for (int i = k + 1; i < n - 1; ++i) copyRange(i + 1, i); for (int i = k; i < n - 2; ++i) put(par::xid(i), (float) P.x[(size_t) i + 1]); put("count", (float) (n - 1)); juce::MessageManager::callAsync([s = juce::Component::SafePointer<HotBody>(this), k] { if (s) { s->sel = -1; s->select(k); s->refresh(); } });
}
bool HotBody::keyPressed(const juce::KeyPress& k)
{
    const auto m = k.getModifiers(); const int c = juce::CharacterFunctions::toLowerCase((juce::juce_wchar) k.getKeyCode()); if (m.isCommandDown() || m.isCtrlDown()) { if (c == 'z') { travel(m.isShiftDown() ? 1 : -1); return true; } if (c == 'y') { travel(1); return true; } return false; } if (m.isAltDown()) return false; if (k.isKeyCode(juce::KeyPress::deleteKey) || k.isKeyCode(juce::KeyPress::backspaceKey)) { if (count() < 2) return false; join(juce::jmax(0, sel - 1)); return true; }
    switch (juce::CharacterFunctions::toLowerCase(k.getTextCharacter())) { case 'a': flip("match"); return true; case 'b': flip("bypass"); return true; case 'f': feed.frozen = ! feed.frozen; refresh(); return true; default: return false; }
}
void HotBody::paint(Graphics& g)
{
    kit::Shell::paint(g); const auto& L = ui.L(); struct C { int x, w; const char* t; }; const C cards[] { { 38, 172, "Style" }, { 218, 330, "Heat" }, { 556, 188, "Character" }, { 752, 204, "Movement" }, { 964, 186, "Output" } }; for (auto& c : cards) { card(g, { (float) c.x, 478, (float) c.w, 214 }, L); g.setColour(L.ttl); g.setFont(kit::fBold(16, 0)); g.drawText(c.t, c.x + 11, 486, 90, 22, Just::centredLeft, false); } g.setColour(L.val); g.setFont(kit::fMono(11)); g.drawText(which, 90, 486, 109, 22, Just::centredRight, false);
}
void HotBody::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), dt = last > 0 ? juce::jlimit(0., .3, (now - last) / 1000) : .03; last = now; feed.tick(dt); disp->repaint(); meters->repaint(); curve->repaint(); wave->repaint(); auto tog = [](juce::Button* b, bool v) { if (b->getToggleState() != v) b->setToggleState(v, juce::dontSendNotification); }; const int n = count(); if (sel >= n && ! disp->dragging()) select(n - 1); if (p.solo >= n) p.solo = -1;
    tog(tIn, disp->showIn); tog(tOut, disp->showOut); tog(tFrz, feed.frozen); tog(levelB, get("match") > .5f); tog(bypB, get("bypass") > .5f); tog(soloB, p.solo == sel); const auto b = p.params().b[(size_t) sel]; String t; t << n << "," << sel << "," << b.src << (b.fb < .5 ? "a" : "b") << (b.on ? 1 : 0);
    if (t != sig) { sig = t; dim(rates, b.src == 1); dim(waves, b.src == 1); dim(kn["mod"], b.src != 0); dim(kn["fbf"], b.fb >= .5); dim(addB, n < hot::kMax); dim(delB, n > 1); onB->text = b.on ? "On" : "Off"; onB->repaint(); const String w = "range " + String(sel + 1) + " of " + String(n); if (w != which) { which = w; repaint(38, 478, 172, 32); } }
    if (++tick % 6 == 0 && ! disp->dragging()) watch(); refreshName();
}
