#include "Editor.h"
#include "BinaryData.h"
using namespace rr;

const juce::Colour Editor::back (0xff121215), Editor::card (0xff1c1b21), Editor::btn (0xff2a2930), Editor::btnOver (0xff36343e), Editor::accent (0xffff5a36),
                   Editor::hot (0xffffb23d), Editor::ink (0xfff2f0f7), Editor::dim (0xffb2adc2), Editor::pick2 (0xff3a2420);

Look::Look()
{
    face[0] = juce::Typeface::createSystemTypefaceFor (BinaryData::UiMedium_ttf, BinaryData::UiMedium_ttfSize);
    face[1] = juce::Typeface::createSystemTypefaceFor (BinaryData::UiSemi_ttf, BinaryData::UiSemi_ttfSize);
    setColour (juce::TooltipWindow::backgroundColourId, Editor::ink); setColour (juce::TooltipWindow::textColourId, Editor::back);
    setColour (juce::PopupMenu::backgroundColourId, Editor::card); setColour (juce::PopupMenu::textColourId, Editor::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Editor::accent); setColour (juce::PopupMenu::highlightedTextColourId, Editor::back);
    setColour (juce::PopupMenu::headerTextColourId, Editor::dim);
}
juce::Font Look::font (float h, bool bold) const
{
#if JUCE_MAJOR_VERSION >= 8
    return juce::Font (juce::FontOptions (face[bold ? 1 : 0]).withHeight (h * 1.18f));
#else
    juce::Font f (face[bold ? 1 : 0]); f.setHeight (h * 1.18f); return f;
#endif
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat(); juce::Colour c = over ? Editor::btnOver : Editor::btn;
    if (b.getToggleState()) c = Editor::accent;
    if (down) c = c.darker (0.15f);
    g.setColour (c); g.fillRoundedRectangle (r, 7);
}
void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? Editor::back : Editor::ink); const float size = b.getProperties().getWithDefault ("size", 13.5f);
    g.setFont (font (size, b.getToggleState())); g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 2);
}
void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (8); const float a0 = -2.5f, a1 = 2.5f, now = a0 + (a1 - a0) * pos;
    const float rad = r.getWidth() / 2 - 10;
    juce::Path base, val; base.addCentredArc (r.getCentreX(), r.getCentreY(), rad, rad, 0, a0, a1, true); val.addCentredArc (r.getCentreX(), r.getCentreY(), rad, rad, 0, a0, now, true);
    g.setColour (juce::Colour (0xff2c2a33)); g.strokePath (base, juce::PathStrokeType (16, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::ColourGradient grad (Editor::hot, r.getX(), r.getBottom(), Editor::accent, r.getRight(), r.getY(), false);
    g.setGradientFill (grad); g.strokePath (val, juce::PathStrokeType (16, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // the closing and variation zones, marked on the ring
    for (auto z : { 0.6f, 0.85f })
    {
        const float a = a0 + (a1 - a0) * z; g.setColour (Editor::ink.withAlpha (0.5f));
        g.drawLine (r.getCentreX() + std::sin (a) * (rad + 12), r.getCentreY() - std::cos (a) * (rad + 12), r.getCentreX() + std::sin (a) * (rad + 18), r.getCentreY() - std::cos (a) * (rad + 18), 2);
    }
    const auto in = r.reduced (34); g.setColour (s.isMouseOverOrDragging() ? Editor::btnOver : Editor::card); g.fillEllipse (in);
    const juce::Point<float> tip (r.getCentreX() + std::sin (now) * (in.getWidth() / 2 - 14), r.getCentreY() - std::cos (now) * (in.getHeight() / 2 - 14));
    g.setColour (Editor::ink); g.drawLine (r.getCentreX() + std::sin (now) * (in.getWidth() / 2 - 22), r.getCentreY() - std::cos (now) * (in.getHeight() / 2 - 22), tip.x, tip.y, 5);
    g.setFont (font (34, true)); g.drawText (juce::String (juce::roundToInt (pos * 100)) + "%", in.withTrimmedBottom (in.getHeight() * 0.18f), juce::Justification::centred);
    g.setColour (Editor::dim); g.setFont (font (12, true)); g.drawText ("TENSION", in.withTrimmedTop (in.getHeight() * 0.42f), juce::Justification::centred);
}

// ---------------------------------------------------------------- a slot
void SlotRow::paint (juce::Graphics& g)
{
    auto& p = ed.proc; const int k = p.edit.kind[index]; const bool sel = ed.selected == index, on = p.edit.on[index];
    g.setColour (sel ? Editor::pick2 : Editor::card); g.fillRoundedRectangle (getLocalBounds().toFloat(), 9);
    if (sel) { g.setColour (Editor::accent); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 9, 1.3f); }
    g.setColour (k ? (on ? Editor::accent : Editor::dim) : Editor::btn); g.fillEllipse (10, getHeight() / 2.0f - 11, 22, 22);
    g.setColour (k && on ? Editor::back : Editor::ink); g.setFont (ed.look.font (11.5f, true)); g.drawText (juce::String (index + 1), 10, getHeight() / 2 - 11, 22, 22, juce::Justification::centred);
    auto na = k ? nameArea() : getLocalBounds().withTrimmedLeft (40).reduced (0, 6); const bool overName = na.contains (hover);
    g.setColour (k ? Editor::ink.withAlpha (on ? 1.0f : 0.5f) : Editor::dim); g.setFont (ed.look.font (14.5f, k > 0));
    g.drawText (k ? juce::String (kinds[k].name) : juce::String ("+ Add an effect"), na.removeFromTop (na.getHeight() / 2 + (k ? 0 : 10)), juce::Justification::bottomLeft);
    if (k) { g.setColour (Editor::dim.withAlpha (on ? 1.0f : 0.5f)); g.setFont (ed.look.font (11.5f)); g.drawText (kinds[k].what, na, juce::Justification::topLeft); }
    if (overName) { g.setColour (Editor::ink.withAlpha (0.08f)); g.fillRoundedRectangle (nameArea().toFloat().expanded (4, 0), 6); }
    if (! k) return;
    // its first curve, small
    {
        juce::Path sp; const auto& c = p.edit.curve[index][0]; const float x0 = (float) getWidth() - 204, w = 56, y0 = 12, h = (float) getHeight() - 24;
        for (int i = 0; i <= 26; ++i) { const float t = i / 26.0f, y = y0 + h - c.at (t) * h; if (i) sp.lineTo (x0 + t * w, y); else sp.startNewSubPath (x0, y); }
        g.setColour ((on ? Editor::hot : Editor::dim).withAlpha (0.8f)); g.strokePath (sp, juce::PathStrokeType (1.6f));
    }
    auto box = [&] (juce::Rectangle<int> r, const juce::String& s, bool lit)
    {
        g.setColour (lit ? Editor::accent : r.contains (hover) ? Editor::btnOver : Editor::btn); g.fillRoundedRectangle (r.toFloat(), 6);
        g.setColour (lit ? Editor::back : Editor::ink); g.setFont (ed.look.font (12, lit)); g.drawText (s, r, juce::Justification::centred);
    };
    box (onArea(), on ? "On" : "Off", on);
    auto arrow = [&] (juce::Rectangle<int> r, bool upw)
    {
        g.setColour (r.contains (hover) ? Editor::btnOver : Editor::btn); g.fillRoundedRectangle (r.toFloat(), 6);
        juce::Path a; const auto c = r.toFloat().getCentre(); if (upw) a.addTriangle (c.x - 5, c.y + 3, c.x + 5, c.y + 3, c.x, c.y - 4); else a.addTriangle (c.x - 5, c.y - 3, c.x + 5, c.y - 3, c.x, c.y + 4);
        g.setColour (Editor::ink); g.fillPath (a);
    };
    arrow (upArea(), true); arrow (downArea(), false);
    auto x = goneArea().toFloat().reduced (6, 8); g.setColour (goneArea().contains (hover) ? Editor::ink : Editor::dim);
    g.drawLine (x.getX(), x.getY(), x.getRight(), x.getBottom(), 1.6f); g.drawLine (x.getRight(), x.getY(), x.getX(), x.getBottom(), 1.6f);
}
void SlotRow::mouseDown (const juce::MouseEvent& e)
{
    auto& p = ed.proc; const auto pt = e.getPosition(); const int k = p.edit.kind[index];
    if (k && onArea().contains (pt)) { p.edit.on[index] = ! p.edit.on[index]; ed.pick (index); ed.changed(); return; }
    if (k && upArea().contains (pt)) { if (index > 0) { p.move (index, -1); ed.pick (index - 1); ed.changed (true); } return; }
    if (k && downArea().contains (pt)) { if (index < slots - 1) { p.move (index, 1); ed.pick (index + 1); ed.changed (true); } return; }
    if (k && goneArea().contains (pt)) { p.setKind (index, 0); ed.pick (index); ed.changed (true); ed.say ("Slot " + juce::String (index + 1) + " emptied. Undo isn't there yet, so pick it again to bring it back"); return; }
    ed.pick (index);
    if (! k || nameArea().contains (pt) || e.mods.isPopupMenu()) ed.chooseKind (index);
}

// ---------------------------------------------------------------- the curve
juce::Point<float> CurveView::fromScreen (juce::Point<float> p) const
{
    auto a = area(); float x = (p.x - a.getX()) / a.getWidth(), y = (a.getBottom() - p.y) / a.getHeight();
    if (snap) { x = std::round (x * 20) / 20; y = std::round (y * 20) / 20; }
    return { std::clamp (x, 0.0f, 1.0f), std::clamp (y, 0.0f, 1.0f) };
}
int CurveView::pointAt (juce::Point<float> s) const
{
    const auto& c = ed.curve(); for (int i = 0; i < c.n; ++i) if (toScreen (c.x[i], c.y[i]).getDistanceFrom (s) < 10) return i; return -1;
}
void CurveView::paint (juce::Graphics& g)
{
    g.setColour (Editor::card); g.fillRoundedRectangle (getLocalBounds().toFloat(), 10);
    const auto a = area(); const int k = ed.proc.edit.kind[ed.selected];
    if (! k || kinds[k].count == 0) { g.setColour (Editor::dim); g.setFont (ed.look.font (15)); g.drawFittedText ("Pick an effect for this slot to draw its curves", getLocalBounds().reduced (30), juce::Justification::centred, 2); return; }
    // grid: tension along, the setting up
    for (int i = 0; i <= 20; ++i)
    {
        const float x = a.getX() + a.getWidth() * i / 20.0f, y = a.getBottom() - a.getHeight() * i / 20.0f;
        g.setColour (Editor::ink.withAlpha (i % 5 ? 0.05f : 0.13f)); g.fillRect (x, a.getY(), 1.0f, a.getHeight()); g.fillRect (a.getX(), y, a.getWidth(), 1.0f);
    }
    g.setColour (Editor::ink.withAlpha (0.05f)); g.fillRect (toScreen (0.6f, 1).x, a.getY(), toScreen (0.85f, 1).x - toScreen (0.6f, 1).x, a.getHeight());
    g.setColour (Editor::accent.withAlpha (0.07f)); g.fillRect (toScreen (0.85f, 1).x, a.getY(), a.getRight() - toScreen (0.85f, 1).x, a.getHeight());
    g.setFont (ed.look.font (11)); g.setColour (Editor::dim);
    g.drawText ("Variation", (int) toScreen (0.6f, 1).x + 4, (int) a.getY() + 4, 80, 14, juce::Justification::left);
    g.drawText ("Closing", (int) toScreen (0.85f, 1).x + 4, (int) a.getY() + 4, 70, 14, juce::Justification::left);
    for (int i = 0; i <= 4; ++i) { const float t = i / 4.0f; g.drawText (juce::String (juce::roundToInt (t * 100)) + "%", (int) toScreen (t, 0).x - 20, (int) a.getBottom() + 4, 40, 14, juce::Justification::centred); }
    g.drawText ("Max", (int) getX() * 0 + 6, (int) a.getY() - 6, 40, 14, juce::Justification::left); g.drawText ("Min", 6, (int) a.getBottom() - 8, 40, 14, juce::Justification::left);
    const auto& c = ed.curve(); juce::Path line, fill; const int steps = (int) a.getWidth();
    for (int i = 0; i <= steps; ++i) { const float t = (float) i / steps; const auto s = toScreen (t, c.at (t)); if (i) { line.lineTo (s); fill.lineTo (s); } else { line.startNewSubPath (s); fill.startNewSubPath (a.getX(), a.getBottom()); fill.lineTo (s); } }
    fill.lineTo (a.getRight(), a.getBottom()); fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (Editor::accent.withAlpha (0.35f), 0, a.getY(), Editor::accent.withAlpha (0.02f), 0, a.getBottom(), false)); g.fillPath (fill);
    g.setColour (Editor::accent); g.strokePath (line, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    for (int i = 0; i < c.n; ++i) { const auto s = toScreen (c.x[i], c.y[i]); g.setColour (i == over || i == dragging ? Editor::hot : Editor::ink); g.fillEllipse (s.x - 6, s.y - 6, 12, 12); g.setColour (Editor::back); g.fillEllipse (s.x - 2.5f, s.y - 2.5f, 5, 5); }
    // where the knob is now
    const float t = ed.proc.tension(); const auto s = toScreen (t, c.at (t));
    g.setColour (Editor::hot); g.fillRect (s.x - 1, a.getY(), 2.0f, a.getHeight()); g.fillEllipse (s.x - 5, s.y - 5, 10, 10);
    g.setColour (Editor::ink); g.setFont (ed.look.font (13, true));
    g.drawText (ed.valueText (ed.selected, ed.param, c.at (t)), (int) juce::jlimit (a.getX(), a.getRight() - 150, s.x + 8), (int) juce::jlimit (a.getY() + 20, a.getBottom() - 24, s.y - 26), 150, 18, juce::Justification::left);
}
void CurveView::mouseMove (const juce::MouseEvent& e) { const int o = pointAt (e.position); if (o != over) { over = o; repaint(); } setMouseCursor (o >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::CrosshairCursor); }
void CurveView::mouseDown (const juce::MouseEvent& e)
{
    const int k = ed.proc.edit.kind[ed.selected]; if (! k) return; auto& c = ed.curve();
    dragging = pointAt (e.position); bending = -1;
    if (dragging >= 0 && e.mods.isPopupMenu()) { c.remove (dragging); dragging = -1; ed.changed(); return; }
    if (dragging >= 0) return;
    if (! area().expanded (8).contains (e.position)) return;
    // on the line itself: drag up or down to bend it. Anywhere else: a new point
    const auto q = fromScreen (e.position); const float onLine = toScreen (q.x, c.at ((e.position.x - area().getX()) / area().getWidth())).y;
    if (std::abs (onLine - e.position.y) < 9 && ! e.mods.isShiftDown())
    {
        const float tx = (e.position.x - area().getX()) / area().getWidth(); int i = 0; while (i < c.n - 2 && tx > c.x[i + 1]) ++i;
        bending = i; bendFrom = c.bend[i]; bendY = e.position.y; return;
    }
    dragging = c.add (q.x, q.y); if (dragging < 0) ed.say ("That's the most points a curve can have (24)"); ed.changed();
}
void CurveView::mouseDrag (const juce::MouseEvent& e)
{
    auto& c = ed.curve();
    if (bending >= 0)
    {
        const float d = (e.position.y - bendY) / 120.0f * (c.y[bending + 1] >= c.y[bending] ? 1 : -1); c.bend[bending] = std::clamp (bendFrom + d, -1.0f, 1.0f); ed.changed(); return;
    }
    if (dragging < 0) return; const auto q = fromScreen (e.position); c.move (dragging, q.x, q.y); ed.changed();
}
void CurveView::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = pointAt (e.position); auto& c = ed.curve();
    if (i > 0 && i < c.n - 1) { c.remove (i); dragging = -1; ed.changed(); }
    else if (bending >= 0) { c.bend[bending] = 0; bending = -1; ed.changed(); }
}

// ---------------------------------------------------------------- the window
Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    knob.setSliderStyle (juce::Slider::RotaryVerticalDrag); knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); knob.setMouseDragSensitivity (300);
    knob.setTooltip ("Turn it up to build. Back to zero for the drop. Automate it in Ableton"); addAndMakeVisible (knob);
    knobAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.p, "tension", knob); knob.setDoubleClickReturnValue (true, 0);
    auto add = [this] (const juce::String& text, const juce::String& id, std::function<void()> f, const juce::String& tip, float size = 13.5f)
    {
        auto* b = buttons.add (new juce::TextButton (text)); b->setComponentID (id); b->onClick = std::move (f); b->setTooltip (tip); b->getProperties().set ("size", size); addAndMakeVisible (b); return b;
    };
    auto setP = [this] (const char* id, float v) { if (auto* q = proc.p.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v)); tidy(); };
    add ("Off", "rel0", [setP] { setP ("release", 0); }, "Back to zero cuts every effect at once. Clean, punchy drops");
    add ("On", "rel1", [setP] { setP ("release", 1); }, "Back to zero brings your sound back, while reverb and delay tails ring out");
    for (int i = 0; i < 3; ++i) add (closings[i], "close" + juce::String (i), [setP, i] { setP ("closing", (float) i); }, i == 0 ? "The last 15% carries on as the chain goes" : i == 1 ? "The last 15% gets darker and further away" : "The last 15% slows down, like a record being stopped", 12.5f);
    for (int i = 0; i < 6; ++i) add (variations[i], "var" + juce::String (i), [setP, i] { setP ("variation", (float) i); },
        juce::StringArray { "No variation", "Digital breakdown: fewer bits, lower sample rate", "Gets narrower, down to mono", "Gets wider", "Moves left and right, once a bar", "Chops it in sixteenths" }[i], 12);
    add ("Build-ups", "presets", [this] {
        juce::PopupMenu m; const auto& all = presets(); for (int i = 0; i < (int) all.size(); ++i) m.addItem (i + 1, juce::String (all[(size_t) i].name) + "   -   " + all[(size_t) i].about);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (find ("presets")), [this] (int r) { if (r > 0) { proc.loadPreset (r - 1); pick (0); say ("Loaded " + proc.presetName + ". Turn Tension to hear it"); } });
    }, "Ready-made build-ups to start from");
    add ("Guide", "guide", [this] { showGuide(); }, "How it works");
    add ("Snap", "snap", [this] { view.snap = ! view.snap; tidy(); }, "Points land on the grid");
    add ("Reset", "resetc", [this] { const int k = proc.edit.kind[selected]; if (! k) return; curve() = Curve::line (kinds[k].from[param], kinds[k].to[param]); changed(); }, "Back to a straight line");
    for (int i = 0; i < slots; ++i) { auto* r = rows.add (new SlotRow (*this, i)); addAndMakeVisible (r); }
    for (int i = 0; i < 3; ++i) { auto* t = tabs.add (new juce::TextButton()); t->getProperties().set ("size", 13.5f); t->onClick = [this, i] { param = i; tidy(); }; addAndMakeVisible (t); }
    addAndMakeVisible (view); cover.draw = [this] (juce::Graphics& g) { drawGuide (g); }; addChildComponent (cover);
    message = "Turn Tension to build. Click a slot to change its effect, and draw its curves on the right";
    setSize (1180, 724); tidy(); startTimerHz (30);
}
Editor::~Editor() { setLookAndFeel (nullptr); }
juce::Component* Editor::find (const juce::String& id) { for (auto* c : getChildren()) if (c->getComponentID() == id) return c; return nullptr; }

void Editor::changed (bool all) { proc.publish(); if (all) for (auto* r : rows) r->repaint(); else rows[selected]->repaint(); view.repaint(); }

void Editor::chooseKind (int slot)
{
    juce::PopupMenu m; m.addSectionHeader ("Slot " + juce::String (slot + 1));
    for (int k = 1; k < kindCount; ++k) m.addItem (k, juce::String (kinds[k].name) + "   -   " + kinds[k].what, true, proc.edit.kind[slot] == k);
    if (proc.edit.kind[slot]) { m.addSeparator(); m.addItem (100, "Empty this slot"); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (rows[slot]), [this, slot] (int r) {
        if (r <= 0) return; proc.setKind (slot, r == 100 ? 0 : r); pick (slot); param = 0; changed (true); tidy();
        say (r == 100 ? "Emptied" : juce::String (kinds[r].name) + " is in slot " + juce::String (slot + 1) + ". Shape its curves on the right");
    });
}

juce::String Editor::valueText (int slot, int prm, float v) const
{
    const int k = proc.edit.kind[slot]; const juce::String name = kinds[k].params[prm];
    if (k == 1 && prm == 0) return name + " " + (v < 0.001f ? juce::String ("off") : juce::String (juce::roundToInt (20 * std::pow (600.0f, v))) + " Hz");
    if (k == 2 && prm == 0) return name + " " + (v < 0.001f ? juce::String ("open") : juce::String (juce::roundToInt (20000 * std::pow (0.004f, v))) + " Hz");
    if (k == 4 && prm == 0) { const char* s[] = { "1/32", "1/16", "3/32", "1/8", "3/16", "1/4", "1/2" }; return name + " " + s[std::clamp ((int) ((1 - v) * 7), 0, 6)]; }
    if ((k == 5 || k == 6) && prm == 0) { const char* g5[] = { "1/4", "1/8", "1/16", "1/32", "1/64" }; const char* g6[] = { "1/8", "1/16", "1/32", "1/64", "1/128" }; const int i = std::clamp ((int) (v * 5), 0, 4); return name + " " + (k == 5 ? g5[i] : g6[i]); }
    if (k == 9 && prm == 0) return "+" + juce::String (juce::roundToInt (v * 12)) + " semitones";
    if (k == 11 && prm == 0) return juce::String (16 - v * 13, 1) + " bits";
    if (k == 13 && prm == 0) return name + " " + juce::String (juce::roundToInt (v * 200)) + "%";
    if (k == 13 && prm == 1) return name + " " + juce::String (-30 * (1 - v), 1) + " dB";
    return name + " " + juce::String (juce::roundToInt (v * 100)) + "%";
}

void Editor::tidy()
{
    const bool rel = proc.p.getRawParameterValue ("release")->load() > 0.5f; const int cl = (int) proc.p.getRawParameterValue ("closing")->load(), va = (int) proc.p.getRawParameterValue ("variation")->load();
    dynamic_cast<juce::Button*> (find ("rel0"))->setToggleState (! rel, juce::dontSendNotification); dynamic_cast<juce::Button*> (find ("rel1"))->setToggleState (rel, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) dynamic_cast<juce::Button*> (find ("close" + juce::String (i)))->setToggleState (cl == i, juce::dontSendNotification);
    for (int i = 0; i < 6; ++i) dynamic_cast<juce::Button*> (find ("var" + juce::String (i)))->setToggleState (va == i, juce::dontSendNotification);
    dynamic_cast<juce::Button*> (find ("snap"))->setToggleState (view.snap, juce::dontSendNotification);
    const int k = proc.edit.kind[selected];
    for (int i = 0; i < 3; ++i) { tabs[i]->setVisible (k && i < kinds[k].count); tabs[i]->setButtonText (kinds[k].params[i]); tabs[i]->setToggleState (i == param, juce::dontSendNotification); }
    for (auto* r : rows) r->repaint(); view.repaint(); repaint();
}

void Editor::paint (juce::Graphics& g)
{
    g.fillAll (back);
    auto label = [&] (const juce::String& s, int x, int y) { g.setColour (accent); g.setFont (look.font (12, true)); g.drawText (s.toUpperCase(), x, y, 400, 16, juce::Justification::centredLeft); };
    g.setColour (ink); g.setFont (look.font (28, true)); g.drawText ("Riser Rack", 22, 14, 200, 40, juce::Justification::centredLeft);
    g.setColour (dim); g.setFont (look.font (13)); g.drawText ("One knob build-ups. " + proc.presetName, 180, 14, 520, 40, juce::Justification::centredLeft);
    const float t = proc.tension();
    const int st = proc.engineState(); g.setFont (look.font (12));
    g.setColour (st == 1 ? hot : st == 2 ? accent : dim); g.drawText (st == 1 ? (t > 0.85f ? "Building, closing" : t > 0.6f ? "Building, variation" : "Building") : st == 2 ? "Tails ringing out" : "Clean", 22, 330, 300, 16, juce::Justification::centred);
    label ("FX Release", 22, 358); label ("Effects Closing", 22, 452); label ("FX Variation", 22, 528);
    g.setColour (dim); g.setFont (look.font (12)); const bool rel = proc.p.getRawParameterValue ("release")->load() > 0.5f;
    g.drawFittedText (rel ? "Your sound comes back while reverb and delay tails ring out." : "Back to zero cuts everything at once, for clean drops.", 22, 416, 300, 30, juce::Justification::topLeft, 2);
    g.drawText ("Last 15%", 230, 452, 92, 16, juce::Justification::centredRight); g.drawText ("Last 40%", 230, 528, 92, 16, juce::Justification::centredRight);
    label ("Effect chain, top to bottom", 340, 74);
    const int k = proc.edit.kind[selected];
    label (k ? juce::String ("Curves: ") + kinds[k].name + ", slot " + juce::String (selected + 1) : juce::String ("Curves"), 740, 74);
    g.setColour (dim); g.setFont (look.font (12)); g.drawFittedText ("Click to add a point and drag it. Double click or right click a point to delete it. Drag the line itself to bend it.", 740, 634, 418, 32, juce::Justification::topLeft, 2);
    g.setColour (card); g.fillRoundedRectangle (22.0f, 680.0f, 1136.0f, 32.0f, 8.0f);
    g.setColour (ink); g.setFont (look.font (13)); g.drawText (message, 36, 680, 1110, 32, juce::Justification::centredLeft);
}

void Editor::drawGuide (juce::Graphics& g)
{
    g.fillAll (back); g.setColour (ink); g.setFont (look.font (28, true)); g.drawText ("How to use Riser Rack", 60, 36, 600, 44, juce::Justification::centredLeft);
    g.setColour (dim); g.setFont (look.font (13)); g.drawText ("Click anywhere to close", 880, 36, 240, 44, juce::Justification::centredRight);
    const char* steps[][2] = {
        { "Put it on a track or a group", "Drag Riser Rack onto the track you want to build, or onto a group or the master. Pick a build-up to start from." },
        { "Automate Tension", "Draw Tension rising over the bars before the drop, then straight back to 0 on the drop. Or ride the knob live." },
        { "FX Release", "Off: everything cuts the moment Tension hits 0. On: your sound comes back and the reverb and delay tails fade naturally." },
        { "Build your chain", "Up to ten effects, top to bottom. Click a slot to change it, the arrows move it, On and Off try it without." },
        { "Draw the curves", "Each effect setting follows its own curve as Tension rises. Click to add points, drag the line to bend it. Snap keeps them on the grid." },
        { "Closing and Variation", "Closing shapes the last 15% of the build. Variation adds one more change over the last 40%. Neither takes a slot." },
    };
    for (int i = 0; i < 6; ++i)
    {
        const int y = 104 + i * 92; g.setColour (hot); g.setFont (look.font (17, true)); g.drawText (juce::String (i + 1) + ". " + steps[i][0], 60, y, 1000, 26, juce::Justification::centredLeft);
        g.setColour (ink); g.setFont (look.font (14)); g.drawFittedText (steps[i][1], 60, y + 30, 1060, 44, juce::Justification::topLeft, 2);
    }
}

void Editor::resized()
{
    knob.setBounds (52, 70, 240, 240);
    find ("presets")->setBounds (960, 20, 120, 32); find ("guide")->setBounds (1088, 20, 70, 32);
    find ("rel0")->setBounds (22, 378, 146, 32); find ("rel1")->setBounds (176, 378, 146, 32);
    for (int i = 0; i < 3; ++i) find ("close" + juce::String (i))->setBounds (22 + i * 102, 472, 96, 32);
    for (int i = 0; i < 6; ++i) find ("var" + juce::String (i))->setBounds (22 + (i % 3) * 102, 548 + (i / 3) * 38, 96, 32);
    for (int i = 0; i < slots; ++i) rows[i]->setBounds (340, 92 + i * 58, 380, 52);
    for (int i = 0; i < 3; ++i) tabs[i]->setBounds (740 + i * 98, 92, 94, 30);
    find ("snap")->setBounds (1036, 92, 52, 30); find ("resetc")->setBounds (1092, 92, 66, 30);
    view.setBounds (740, 130, 418, 498); cover.setBounds (getLocalBounds());
}

void Editor::timerCallback()
{
    const float t = proc.tension(); const int st = proc.engineState(); juce::String sig; sig << (int) proc.p.getRawParameterValue ("release")->load() << (int) proc.p.getRawParameterValue ("closing")->load() << (int) proc.p.getRawParameterValue ("variation")->load();
    if (sig != lastSig) { lastSig = sig; tidy(); }
    if (std::abs (t - lastT) > 0.0005f || st != lastState) { lastT = t; lastState = st; view.repaint(); repaint (22, 60, 300, 290); knob.repaint(); }
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
