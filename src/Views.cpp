#include "Views.h"
using juce::jlimit;

Styles::One::One(kit::Ui& u, int k) : juce::Button(par::styles()[k]), ui(u)
{
    static const char* const t[] { "Tape: soft and round, for anything.", "Tube: warm, with even harmonics.", "Hot Tube: lopsided and alive, breaks up early on one side.", "Iron: like a transformer, slow and thick.", "Crunch: hard edge, for kicks and rave leads.", "Fuzz: broken and gritty.", "Fold: the wave folds back on itself, bright and synthetic.", "Mirror: sharp folding, very bright.", "Octave: adds the note one octave up.", "Crush: old sampler, fewer bits and a lower rate." };
    setTitle(par::styles()[k]); setTooltip(t[k]); setMouseCursor(juce::MouseCursor::PointingHandCursor); const double G = k == 6 || k == 7 ? 3 : k == 8 ? 2 : 3.4; double m = .3; for (double q : { 1., .8, .6, .4, .2, -1., -.8, -.5 }) m = juce::jmax(m, std::abs(hot::f(k, q * G))); for (int i = 0; i <= 40; ++i) { const double x = i / 20. - 1, y = k == 9 ? std::round(x * 3) / 3 : hot::f(k, x * G) / m; const float px = 2 + (float) i * .45f, py = 8 - (float) jlimit(-1.1, 1.1, y) * 6; if (i) icon.lineTo(px, py); else icon.startNewSubPath(px, py); }
}
void Styles::One::paintButton(Graphics& g, bool hi, bool)
{
    const auto& L = ui.L(); const auto r = getLocalBounds().toFloat().reduced(.5f); const bool on = getToggleState(); g.setColour(on ? L.selbg : L.pn2); g.fillRoundedRectangle(r, 7); g.setColour(on ? L.selbd : hi || hasKeyboardFocus(true) ? L.selbd.withAlpha(.5f) : L.ln); g.drawRoundedRectangle(r, 7, 1);
    g.setColour(on ? juce::Colours::white : L.tx); g.strokePath(icon, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation(5, 8)); g.setFont(kit::fSemi(13, 0)); g.drawText(par::styles()[par::styles().indexOf(getTitle())], 31, 0, getWidth() - 31, getHeight(), Just::centredLeft, false);
}
Styles::Styles(kit::Ui& u, juce::RangedAudioParameter& p) : at(p, [this](float v) { for (int i = 0; i < b.size(); ++i) b[i]->setToggleState(i == juce::roundToInt(v), juce::dontSendNotification); }) { setTitle("Style"); for (int i = 0; i < hot::kStyles; ++i) { auto* k = b.add(new One(u, i)); addAndMakeVisible(k); k->onClick = [this, i] { at.setValueAsCompleteGesture((float) i); }; } at.sendInitialUpdate(); }

// ---------------------------------------------------------------- what is shown
void Feed::setSize(int order) { size = 1 << order; fft = std::make_unique<juce::dsp::FFT>(order); a.assign((size_t) size, {}); b.assign((size_t) size, {}); sI.assign((size_t) size / 2, 0); sO = sI; win.resize((size_t) size); for (int i = 0; i < size; ++i) { const double x = 2 * hot::kPi * i / size; win[(size_t) i] = (float) (.42 - .5 * std::cos(x) + .08 * std::cos(2 * x)); } }
void Feed::spectrum(std::vector<std::atomic<float>>& ring, unsigned end, std::vector<float>& smooth, Row& to, double k)
{
    const unsigned mask = (unsigned) hot::Live::n - 1; for (int i = 0; i < size; ++i) { const unsigned q = (end - (unsigned) size + (unsigned) i) & mask; const float w = win[(size_t) i]; a[(size_t) i] = { ring[q * 2].load(std::memory_order_relaxed) * w, ring[q * 2 + 1].load(std::memory_order_relaxed) * w }; }
    fft->perform(a.data(), b.data(), false); const float keep = (float) std::pow(.72, k), sc = 1.f / (float) size; for (int j = 1; j < size / 2; ++j) { const float m = std::sqrt((std::norm(b[(size_t) j]) + std::norm(b[(size_t) (size - j)])) * .25f) * sc; auto& s = smooth[(size_t) j]; s = s * keep + m * (1 - keep); if (! std::isfinite(s)) s = 0; }      // one transform holds both sides: left in the real, right in the imaginary part
    const double df = p.rate.load() / size, up = 1 - std::pow(.4, k), down = 1.1 * k; auto v2 = [&](int j) { return j > 0 && j < size / 2 ? (double) smooth[(size_t) j] : 0.; };
    for (int i = 0; i < NP; ++i)
    {
        const double f = fr()[(size_t) i], lo = f / 1.0117 / df, hi = f * 1.0117 / df; double v; if (hi - lo < 1.5) { const double x = f / df; const int j = (int) x; const double t = x - j; v = 20 * (std::log10(v2(j) + 1e-8) * (1 - t) + std::log10(v2(j + 1) + 1e-8) * t); } else { double m = 0; int n = 0; for (int j = (int) std::ceil(lo); j <= hi && j < size / 2; ++j) { m += v2(j) * v2(j); ++n; } v = 10 * std::log10(m / juce::jmax(1, n) + 1e-16); }
        v = juce::jmax(-130., v + 4.5 * std::log2(f / 1000) + 6); auto& o = to[(size_t) i]; o = v > o ? o + (v - o) * up : juce::jmax(v, o - down);
    }
}
void Feed::tick(double dt)
{
    const double k = dt * 60; phase += dt; auto& l = p.live; const unsigned now = l.at.load(std::memory_order_acquire); quiet = now != seen ? 0 : quiet + dt; seen = now; live = quiet < .3; const int order = p.rate.load() > 50000 ? 14 : 13; if (size != 1 << order) setSize(order);
    for (int i = 0; i < 4; ++i) { const float q = p.peak[i].exchange(0), v = juce::Decibels::gainToDecibels(q, -90.f); lv[i] = juce::jmax(v, lv[i] - (float) dt * 40, -90.f); auto& m = pk[i / 2]; m = juce::jmax(m, v); if (v > 0) clip[i / 2] = true; } for (size_t i = 0; i < (size_t) hot::kMax; ++i) { const float h = live ? l.heat[i].load(std::memory_order_relaxed) : 0; heat[i] = h > heat[i] ? h : h + (heat[i] - h) * (float) std::pow(.93, k); level[i] = live ? l.lvl[i].load(std::memory_order_relaxed) : -90; drive[i] = l.drv[i].load(std::memory_order_relaxed); } lfo = l.lfo.load(std::memory_order_relaxed);
    if (frozen) return; if (live) { spectrum(l.in, now, sI, in, k); spectrum(l.out, now, sO, out, k); } else for (auto* r : { &in, &out }) for (auto& v : *r) v = juce::jmax(-120., v - 1.1 * k);
}

// ---------------------------------------------------------------- display
static float seedN(int i) { const double s = std::sin(i * 127.1) * 43758.5453; return (float) (s - std::floor(s)); }
/** Drawn at half size and softened by scaling up: cheaper, and fire has no sharp edges. */
void Display::flames(Graphics& g, int i, float x0, float x1, float h)
{
    if (h < .02f) return; const float w = x1 - x0, pb = PB(), H = (pb - PT) * .82f * std::pow(h, .75f), t = (float) std::fmod(feed.phase, 1000.); const int n = juce::jmax(3, juce::roundToInt(w / 34)); static const float ks[] { 1, .72f, .42f }; static const juce::uint32 bottom[] { 0x57FF1383, 0x80FF9000, 0xB3FFE15A }, top[] { 0x00FF1383, 0x05FF5000, 0x0DFFA000 };
    for (int L = 0; L < 3; ++L)
    {
        const float k = ks[L]; g.setGradientFill({ Colour(bottom[L]), 0, pb, Colour(top[L]), 0, pb - H * k * 1.15f, false }); juce::Path s; s.startNewSubPath(x0, pb);
        for (int j = 0; j < n; ++j) { const float a = x0 + w * (float) j / (float) n, b = x0 + w * (float) (j + 1) / (float) n, m = (a + b) / 2, d = b - a, ph = seedN(i * 31 + j + L * 7), fl = .55f + .45f * std::sin(t * (5 + ph * 4) + ph * 40) * std::sin(t * (2.3f + ph) + (float) j), tip = pb - H * k * (.55f + .45f * fl) * (.75f + .25f * std::sin(((float) j + .5f) / (float) n * juce::MathConstants<float>::pi)), sw = std::sin(t * 3 + ph * 20 + (float) j) * w / (float) n * .28f; s.cubicTo(a + d * .05f, pb - H * k * .35f, m + sw - d * .2f, tip + H * k * .35f, m + sw, tip); s.cubicTo(m + sw + d * .2f, tip + H * k * .35f, b - d * .05f, pb - H * k * .35f, b, pb); }
        s.closeSubPath(); g.fillPath(s);
    }
    if (rnd.nextFloat() < h * .9f && fire.size() < 160) fire.push_back({ x0 + rnd.nextFloat() * w, pb - H * .4f * rnd.nextFloat(), .8f + rnd.nextFloat() * 2 * h, 1, 1 + rnd.nextFloat() * 1.8f });
}
void Display::paint(Graphics& g)
{
    const auto& L = ui.L(); const auto q = feed.p.params(); const float w = W(), h = (float) getHeight(), pb = PB(), sp = span(); const Colour sky(hue::sky), good(hue::good), org(hue::org), white = juce::Colours::white; { juce::Path clip; clip.addRoundedRectangle(getLocalBounds().toFloat(), 12); g.saveState(); g.reduceClipRegion(clip); }
    { juce::ColourGradient bg(ui.look == 2 ? Colour(0xff101012) : ui.look == 1 ? Colour(0xff0d1016) : Colour(0xff0b0c22), 0, 0, Colour(0xff120603), 0, h, false); bg.addColour(.6, L.dsp); g.setGradientFill(bg); g.fillAll(); } std::array<std::pair<float, float>, hot::kMax> xs; for (int i = 0; i < q.n; ++i) { const auto e = edges(q, i); xs[(size_t) i] = { X(e.first), X(e.second) }; }
    for (int i = 0; i < q.n; ++i) { const auto [x0, x1] = xs[(size_t) i]; const auto c = bandCol(i); const bool on = i == sel; g.setGradientFill({ c.withAlpha(on ? .13f : .05f), 0, PT, c.withAlpha(on ? .05f : .02f), 0, pb, false }); g.fillRect(x0, PT, x1 - x0, pb - PT); if (on) { g.setColour(c); g.fillRect(x0 + 3, PT, x1 - x0 - 6, 2.5f); } }
    const auto f12 = kit::fSemi(12, 0); for (int f : { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 }) { const float x = X(f); g.setColour(sky.withAlpha(.09f)); g.fillRect(x - .5f, PT, 1.f, pb - PT); say(g, f >= 1000 ? String(f / 1000) + "k" : String(f), x, h - 6, f12, sky, 0); } for (int d : { 0, 25, 50, 75, 100 }) { const float y = Yd(d); g.setColour(org.withAlpha(.09f)); g.fillRect(PL, y - .5f, sp, 1.f); say(g, String(d) + (d == 100 ? "%" : ""), PL - 6, y + 4, f12, org, 1); } for (int d : { -6, -24, -42, -60, -78 }) say(g, String(d), w - PR + 7, Ys(d) + 4, f12, good);
    g.saveState(); g.reduceClipRegion(juce::Rectangle<float>(PL, PT - 4, sp, pb - PT + 4).toNearestInt());
    if (vis)
    {
        flameImage.clear(flameImage.getBounds()); { Graphics f(flameImage); f.addTransform(juce::AffineTransform::scale(.5f)); for (int i = 0; i < q.n; ++i) flames(f, i, xs[(size_t) i].first, xs[(size_t) i].second, q.bypass ? 0 : feed.heat[(size_t) i]); } g.setImageResamplingQuality(Graphics::mediumResamplingQuality); g.drawImageTransformed(flameImage, juce::AffineTransform::scale(2));
        const double now = feed.phase; const float k = (float) juce::jlimit(0., 6., (now - lastDraw) * 60); lastDraw = now; for (auto it = fire.begin(); it != fire.end();) { it->y -= it->v * k; it->x += std::sin((float) std::fmod(now, 1000.) * 5 + it->s * 9) * .5f * k; it->l -= .014f * k; if (it->l <= 0 || it->y < PT) { it = fire.erase(it); continue; } const float r = it->s * it->l + .4f; g.setColour(Colour::fromRGBA(255, (juce::uint8) (140 + 90 * it->l), (juce::uint8) (60 * it->l), (juce::uint8) (255 * it->l))); g.fillEllipse(it->x - r, it->y - r, 2 * r, 2 * r); ++it; }
    }
    auto ys = [this](double v) { return Ys(v); }; if (showIn) { g.setColour(good.withAlpha(.75f)); g.strokePath(line(feed.in, ys), juce::PathStrokeType(1.3f)); } if (showOut) { const auto s = line(feed.out, ys); g.setColour(juce::Colours::black.withAlpha(.35f)); g.strokePath(s, juce::PathStrokeType(5)); g.setColour(sky); g.strokePath(s, juce::PathStrokeType(2)); } g.restoreState();
    for (int i = 0; i < q.n - 1; ++i)
    {
        const float x = X(q.x[(size_t) i]); const bool hi = hover.x == i || dragX == i; g.setColour(white.withAlpha(hi ? 1.f : .45f)); g.fillRect(x - 1, PT, 2.f, pb - PT); g.setColour(hi ? white : Colour(hue::lav)); g.fillRoundedRectangle(x - 6, pb - 46, 12, 30, 6); g.setColour(Colour(0xff1a1030)); g.fillRect(x - 2, pb - 38, 1.f, 14.f); g.fillRect(x + 1, pb - 38, 1.f, 14.f);
        if (hi) { const auto f = kit::fMono(12); const auto t = par::hz((float) q.x[(size_t) i]); const float tw = juce::GlyphArrangement::getStringWidth(f, t) + 16; const RF r(x - tw / 2, pb - 75, tw, 20); g.setColour(Colour(0xed0a081a)); g.fillRoundedRectangle(r, 8); g.setColour(white); g.drawRoundedRectangle(r, 8, 1); say(g, t, x, pb - 61, f, Colour(hue::yel), 0); }
    }
    for (int i = 0; i < q.n; ++i)
    {
        const auto n = (size_t) i; const auto& b = q.b[n]; const float x = X(middle(q, i)), y = Yd(b.drive); const auto c = bandCol(i); const bool on = i == sel; g.setColour(c.withAlpha(.55f)); g.fillRect(x - 1.5f, y, 3.f, pb - y); if (feed.live && b.src) { const float y2 = Yd(feed.drive[n]); g.setColour(white); juce::Path s; s.startNewSubPath(x, y); s.lineTo(x, y2 + .01f); g.strokePath(s, juce::PathStrokeType(3, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.fillEllipse(x - 4, y2 - 4, 8, 8); }
        if (on) { g.setColour(c.withAlpha(.25f + (vis ? .1f * (float) std::sin(feed.phase * 2) : 0))); g.fillEllipse(x - 20, y - 20, 40, 40); } const float r = on ? 12.5f : 10.5f; g.setColour(b.on ? on ? c : Colour(0xff1a1018) : Colour(0xff26262e)); g.fillEllipse(x - r, y - r, 2 * r, 2 * r); g.setColour(b.on ? c : Colour(0xff777777)); g.drawEllipse(x - r, y - r, 2 * r, 2 * r, 2.5f); say(g, String(i + 1), x, y + 4, kit::fMono(12).boldened(), on && b.on ? Colour(0xff1a0a10) : b.on ? white : Colour(0xff999999), 0);
        const float bw = xs[n].second - xs[n].first; if (bw > 54) { say(g, b.mute ? String("MUTED") : par::styles()[b.sty], x, PT + 20, kit::fBold(14, 0), b.mute ? Colour(0xff888888) : c, 0); if (bw > 90) say(g, "drive " + par::pct((float) b.drive), x, PT + 35, kit::fMono(11), white.withAlpha(.75f), 0); }
    }
    for (auto r : { RF(11, 9, 134.5f, 30), RF(w - 156.5f, 9, 145.5f, 30) }) { g.setColour(Colour(0x99080a18)); g.fillRoundedRectangle(r, 10); g.setColour(L.ln); g.drawRoundedRectangle(r.reduced(.5f), 10, 1); } g.setColour(sky); g.setFont(kit::fSemi(14, 0)); g.drawText("Ranges", RF(w - 145, 9, 40, 30), Just::centredLeft, false); g.restoreState(); g.setColour(L.ln); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 12, 1);
}
Display::Hit Display::hit(Pt m) const { const auto q = feed.p.params(); Hit h; for (int i = 0; i < q.n; ++i) if (Pt(X(middle(q, i)), Yd(q.b[(size_t) i].drive)).getDistanceFrom(m) < 17) { h.dot = i; return h; } if (m.y > PT && m.y < PB()) for (int i = 0; i < q.n - 1; ++i) if (std::abs(X(q.x[(size_t) i]) - m.x) < 8) { h.x = i; return h; } return h; }
void Display::put(const String& id, double v) { auto* a = feed.p.apvts.getParameter(id); if (! open.contains(id)) { open.add(id); a->beginChangeGesture(); } const float to = a->convertTo0to1((float) v); if (to != a->getValue()) a->setValueNotifyingHost(to); }
void Display::letGo() { for (auto& id : open) feed.p.apvts.getParameter(id)->endChangeGesture(); open.clear(); }
void Display::mouseDown(const juce::MouseEvent& e)
{
    if (! e.mods.isLeftButtonDown() || e.mods.isPopupMenu()) return; const auto h = hit(e.position); last = e.position; if (h.x >= 0) { dragX = h.x; return; } const int i = h.dot >= 0 ? h.dot : rangeAt(e.position.x); if (e.mods.isAltDown() && h.dot >= 0) { if (onSwitch) onSwitch(i); return; } if (onSelect) onSelect(i); dragDot = i; held = feed.p.params().b[(size_t) i].drive;
}
void Display::mouseDrag(const juce::MouseEvent& e)
{
    if (e.position == last) return; const auto q = feed.p.params(); if (dragX >= 0 && dragX < q.n - 1) { const int i = dragX; const double a = i ? q.x[(size_t) i - 1] * 1.3 : 30, b = i < q.n - 2 ? q.x[(size_t) i + 1] / 1.3 : 16000; put(par::xid(i), jlimit(a, juce::jmax(a, b), Fx(e.position.x))); } else if (dragDot >= 0) { held -= (e.position.y - last.y) / unit() * (e.mods.isShiftDown() ? .2f : 1.f); put(par::id(dragDot, "drive"), jlimit(0., 100., held)); } last = e.position;
}
void Display::mouseUp(const juce::MouseEvent& e) { letGo(); dragDot = dragX = -1; mouseMove(e); }
void Display::mouseMove(const juce::MouseEvent& e) { hover = hit(e.position); setMouseCursor(hover.x >= 0 ? juce::MouseCursor::LeftRightResizeCursor : hover.dot >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::CrosshairCursor); }
void Display::mouseDoubleClick(const juce::MouseEvent& e) { const auto h = hit(e.position); letGo(); dragDot = dragX = -1; hover = {}; if (h.x >= 0) { if (onJoin) onJoin(h.x); } else if (h.dot >= 0) { put(par::id(h.dot, "drive"), par::of("drive").def); letGo(); } else if (e.position.y > PT && e.position.y < PB() && onSplit) onSplit(Fx(e.position.x)); }
void Display::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { if (w.deltaY == 0 || dragging()) return; const int i = rangeAt(e.position.x); if (i != sel && onSelect) onSelect(i); put(par::id(i, "mix"), jlimit(0., 100., feed.p.params().b[(size_t) i].mix + (w.deltaY > 0 ? 1 : -1) * (e.mods.isShiftDown() ? 1 : 4))); letGo(); }

// ---------------------------------------------------------------- meters and small pictures
void Meters::paint(Graphics& g)
{
    const auto& L = ui.L(); card(g, getLocalBounds().toFloat(), L); const float w = (float) getWidth(), top = 41, bot = (float) getHeight() - 63; auto yd = [&](float v) { return top + (jlimit(-60.f, 6.f, v) - 6) / -66 * (bot - top); }; const Colour hot(hue::hot), lav(hue::lav), sky(hue::sky);
    const auto f = kit::fBold(13, 0); say(g, "IN", 19, top - 20, f, sky, 0); say(g, "OUT", w - 20, top - 20, f, sky, 0); const float xs[] { 9, 20, w - 30, w - 19 }; auto part = [&](float x, float y, float from, float to, Colour c) { const float a = juce::jmax(y, yd(from)), b = yd(to); if (b > a) { g.setColour(c); g.fillRect(x, a, 10.f, b - a); } };
    for (int i = 0; i < 4; ++i) { g.setColour(Colour(hue::dark)); g.fillRect(xs[i], top, 10.f, bot - top); const float y = yd(feed.lv[i]); part(xs[i], y, 6, 0, hot); part(xs[i], y, 0, -12, Colour(hue::pur)); part(xs[i], y, -12, -60, sky); } for (int i = 0; i < 2; ++i) { g.setColour(feed.clip[i] ? hot : Colour(0xff2a1030)); g.fillRect(i ? w - 30 : 9.f, top - 10, 21.f, 5.f); }
    const auto m = kit::fMono(10); for (int v : { 6, 0, -6, -12, -18, -24, -36, -48, -60 }) say(g, String(v), w / 2, yd((float) v) + 3, m, v >= 0 ? Colour(0xffFF7BB1) : v >= -12 ? lav : sky, 0); const auto b = kit::fMono(11).boldened(); auto num = [](float v) { return v < -89 ? String("-inf") : String(v, 1); }; auto col = [&](float v) { return v >= 0 ? hot : v >= -12 ? lav : sky; }; say(g, num(feed.pk[0]), 23, bot + 16, b, col(feed.pk[0]), 0); say(g, num(feed.pk[1]), w - 23, bot + 16, b, col(feed.pk[1]), 0);
    const bool a = feed.p.apvts.getRawParameterValue("match")->load() > .5f; say(g, a ? "same level" : "free level", w / 2, bot + 34, b, Colour(a ? hue::good : hue::grey), 0); say(g, String::fromUTF8("peak dB \xc2\xb7 click to reset"), w / 2, bot + 51, kit::fSemi(11, 0), lav, 0);
}
void CurveView::paint(Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(); const auto q = feed.p.params(); const auto n = (size_t) juce::jlimit(0, q.n - 1, sel); const auto& b = q.b[n]; const auto white = juce::Colours::white; juce::Path box; box.addRoundedRectangle(RF(w, h).reduced(.5f), 8); g.setColour(Colour(0xff07060c)); g.fillPath(box); g.saveState(); g.reduceClipRegion(box);
    g.setGradientFill({ Colour(0xffFF7800).withAlpha(.15f + .5f * feed.heat[n]), w / 2, h, Colour(0x00FF1383), w / 2, h - h * 1.1f, true }); g.fillAll(); g.setColour(white.withAlpha(.1f)); g.fillRect(w / 2 - .5f, 0.f, 1.f, h); g.fillRect(0.f, h / 2 - .5f, w, 1.f); { const float dash[] { 3, 3 }; g.setColour(white.withAlpha(.18f)); g.drawDashedLine({ 0, h, w, 0 }, dash, 2); }
    const double dr = feed.live && b.src ? (double) feed.drive[n] : jlimit(0., 100., b.drive + q.drive), G = std::pow(10., dr / 100 * hot::gainDb(b.sty) / 20), st = std::pow(2., 1.5 + (100 - dr) / 100 * 7), mx = b.on ? b.mix / 100 * juce::jmin(1., dr / 2) : 0; auto f = [&](double x) { return b.sty == 9 ? std::round(x * st) / st : hot::f(b.sty, x * G); }; double top = .02; for (int i = -20; i <= 20; ++i) top = juce::jmax(top, std::abs(f(i / 20.))); auto y = [&](double x) { return h / 2 - (float) (x * (1 - mx) + f(x) / top * mx) * (h / 2 - 8); };
    juce::Path s; for (int i = 0; i <= (int) w; ++i) { const double x = i / (double) w * 2 - 1; if (i) s.lineTo((float) i, y(x)); else s.startNewSubPath(0, y(x)); } if (vis) for (const auto& [m, a] : { std::pair<float, float> { 10.f, .08f }, { 5.f, .2f } }) { g.setColour(Colour(0xffFF9000).withAlpha(a)); g.strokePath(s, juce::PathStrokeType(2.6f + m)); } g.setColour(bandCol((int) n)); g.strokePath(s, juce::PathStrokeType(2.6f));
    if (feed.live && feed.level[n] > -70) { const double a = jlimit(0., 1., std::pow(10., (feed.level[n] + 3) / 20.) * 1.6); g.setColour(white); for (double x : { a, -a }) g.fillEllipse((float) (x + 1) / 2 * w - 3.6f, y(x) - 3.6f, 7.2f, 7.2f); } g.restoreState(); g.setColour(white.withAlpha(.12f)); g.strokePath(box, juce::PathStrokeType(1));
}
void WaveView::paint(Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(); const auto q = feed.p.params(); const auto n = (size_t) juce::jlimit(0, q.n - 1, sel); const int src = q.b[n].src; g.setColour(Colour(0xff07060c)); g.fillRoundedRectangle(RF(w, h).reduced(.5f), 5);
    if (src == 1) { juce::Path s; for (int i = 0; i <= (int) w - 6; ++i) { const float y = h - 3 - (float) hot::wave(q.shape, i / ((double) w - 6)) * (h - 6); if (i) s.lineTo(3 + (float) i, y); else s.startNewSubPath(3, y); } g.setColour(Colour(hue::org)); g.strokePath(s, juce::PathStrokeType(1.6f)); if (feed.live) { g.setColour(juce::Colours::white); g.fillRect(w - 6, h - 3 - feed.lfo * (h - 6), 4.f, 2.f); } } else if (src == 2 && feed.live) { g.setColour(Colour(hue::org)); g.fillRect(3.f, 4.f, (w - 6) * jlimit(0.f, 1.f, (feed.level[n] + 48) / 40), h - 8); }
}
