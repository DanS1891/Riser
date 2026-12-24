#include "Editor.h"
#include "BinaryData.h"
using namespace rr;

// worn concrete, black hardware, crimson
const juce::Colour Editor::back (0xff161618), Editor::card (0xff1c1c1f), Editor::btn (0xff26262a), Editor::btnOver (0xff33333a), Editor::accent (0xffc8163c),
                   Editor::hot (0xffff5c74), Editor::ink (0xfff1efeb), Editor::dim (0xffa8a5a0), Editor::pick2 (0xff35181f), Editor::plateInk (0xff19191b), Editor::plateDim (0xff57534e);

Look::Look()
{
    face[0] = juce::Typeface::createSystemTypefaceFor (BinaryData::UiMedium_ttf, BinaryData::UiMedium_ttfSize);
    face[1] = juce::Typeface::createSystemTypefaceFor (BinaryData::UiSemi_ttf, BinaryData::UiSemi_ttfSize);
    face[2] = juce::Typeface::createSystemTypefaceFor (BinaryData::Oswald500_ttf, BinaryData::Oswald500_ttfSize);
    face[3] = juce::Typeface::createSystemTypefaceFor (BinaryData::Oswald700_ttf, BinaryData::Oswald700_ttfSize);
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
juce::Font Look::cond (float h, bool bold) const
{
#if JUCE_MAJOR_VERSION >= 8
    return juce::Font (juce::FontOptions (face[bold ? 3 : 2]).withHeight (h * 1.25f));
#else
    juce::Font f (face[bold ? 3 : 2]); f.setHeight (h * 1.25f); return f;
#endif
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 2), 3);          // a shadow on the plate
    juce::Colour top = over ? juce::Colour (0xff36363c) : juce::Colour (0xff2c2c31), bot = over ? juce::Colour (0xff222226) : juce::Colour (0xff18181b);
    if (b.getToggleState()) { top = juce::Colour (0xffd81e47); bot = juce::Colour (0xff96102c); }
    if (down) std::swap (top, bot);
    g.setGradientFill (juce::ColourGradient (top, 0, r.getY(), bot, 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 3);
    g.setColour (juce::Colours::white.withAlpha (b.getToggleState() ? 0.25f : 0.08f)); g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 3, r.getRight() - 3);
    g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1);
}
void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (Editor::ink.withAlpha (b.isEnabled() ? 1.0f : 0.5f)); const float size = b.getProperties().getWithDefault ("size", 13.5f);
    g.setFont (cond (size, true)); g.drawFittedText (b.getButtonText().toUpperCase(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1);
}
void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6); const float a0 = -2.4f, a1 = 2.4f, now = a0 + (a1 - a0) * pos;
    const auto c = r.getCentre(); const float arcR = r.getWidth() / 2 - 8;
    juce::Path base, val; base.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, a1, true); val.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, now, true);
    g.setColour (juce::Colour (0x33000000)); g.strokePath (base, juce::PathStrokeType (5, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    g.setColour (Editor::accent); g.strokePath (val, juce::PathStrokeType (5, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    for (auto z : { 0.0f, 0.6f, 0.85f, 1.0f })                        // start, Variation, Closing, end
    {
        const float a = a0 + (a1 - a0) * z; g.setColour (Editor::plateInk.withAlpha (0.75f));
        g.drawLine (c.x + std::sin (a) * (arcR + 7), c.y - std::cos (a) * (arcR + 7), c.x + std::sin (a) * (arcR + 15), c.y - std::cos (a) * (arcR + 15), 2);
    }
    const float kr = arcR - 16; auto body = juce::Rectangle<float> (kr * 2, kr * 2).withCentre (c);
    for (int i = 6; i > 0; --i) { g.setColour (juce::Colours::black.withAlpha (0.06f)); g.fillEllipse (body.translated (i * 1.2f, i * 2.2f).expanded (i * 1.5f)); }   // shadow
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a3f), body.getX(), body.getY(), juce::Colour (0xff0d0d0f), body.getRight(), body.getBottom(), false)); g.fillEllipse (body);
    const auto cap = body.reduced (kr * 0.13f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff141416), cap.getX(), cap.getY(), juce::Colour (0xff2e2e33), cap.getRight(), cap.getBottom(), false)); g.fillEllipse (cap);
    for (int i = 0; i < 90; ++i)                                         // brushed metal on the cap: two soft highlights going round
    {
        const float a = i * 0.0698f, l = std::pow (std::abs (std::sin (a + 0.5f)), 6.0f) * 0.07f;
        juce::Path sp; sp.addPieSegment (cap, a, a + 0.075f, 0); g.setColour (juce::Colours::white.withAlpha (l)); g.fillPath (sp);
    }
    g.setColour (juce::Colours::white.withAlpha (s.isMouseOverOrDragging() ? 0.12f : 0.06f)); g.drawEllipse (cap, 1.2f);
    g.setColour (Editor::ink); g.drawLine (c.x + std::sin (now) * kr * 0.12f, c.y - std::cos (now) * kr * 0.12f, c.x + std::sin (now) * kr * 0.7f, c.y - std::cos (now) * kr * 0.7f, 6);
}

// ---------------------------------------------------------------- a slot
void SlotRow::paint (juce::Graphics& g)
{
    auto& p = ed.proc; const int k = p.edit.kind[index]; const bool sel = ed.selected == index, on = p.edit.on[index];
    g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (getLocalBounds().toFloat().translated (0, 2), 4);
    g.setGradientFill (juce::ColourGradient (sel ? juce::Colour (0xff3e1c24) : juce::Colour (0xff242428), 0, 0, sel ? Editor::pick2 : Editor::card, 0, (float) getHeight(), false)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 4);
    if (sel) { g.setColour (Editor::accent); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 4, 1.5f); }
    g.setColour (k ? (on ? Editor::accent : Editor::dim) : Editor::btn); g.fillEllipse (10, getHeight() / 2.0f - 11, 22, 22);
    g.setColour (Editor::ink); g.setFont (ed.look.cond (12, true)); g.drawText (juce::String (index + 1), 10, getHeight() / 2 - 11, 22, 22, juce::Justification::centred);
    auto na = k ? nameArea() : getLocalBounds().withTrimmedLeft (40).reduced (0, 6); const bool overName = na.contains (hover);
    g.setColour (k ? Editor::ink.withAlpha (on ? 1.0f : 0.5f) : Editor::dim); g.setFont (ed.look.cond (15.5f, k > 0));
    g.drawText (k ? juce::String (kinds[k].name).toUpperCase() : juce::String ("+ ADD AN EFFECT"), na.removeFromTop (na.getHeight() / 2 + (k ? 0 : 10)), juce::Justification::bottomLeft);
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
        g.setColour (lit ? Editor::accent : r.contains (hover) ? Editor::btnOver : Editor::btn); g.fillRoundedRectangle (r.toFloat(), 3);
        g.setColour (Editor::ink); g.setFont (ed.look.cond (12.5f, true)); g.drawText (s.toUpperCase(), r, juce::Justification::centred);
    };
    box (onArea(), on ? "On" : "Off", on);
    auto arrow = [&] (juce::Rectangle<int> r, bool upw)
    {
        g.setColour (r.contains (hover) ? Editor::btnOver : Editor::btn); g.fillRoundedRectangle (r.toFloat(), 3);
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
    const bool acts = k && (onArea().contains (pt) || upArea().contains (pt) || downArea().contains (pt) || goneArea().contains (pt));
    if (acts) ed.remember();
    if (k && onArea().contains (pt)) { p.edit.on[index] = ! p.edit.on[index]; ed.pick (index); ed.changed(); return; }
    if (k && upArea().contains (pt)) { if (index > 0) { p.move (index, -1); ed.pick (index - 1); ed.changed (true); } return; }
    if (k && downArea().contains (pt)) { if (index < slots - 1) { p.move (index, 1); ed.pick (index + 1); ed.changed (true); } return; }
    if (k && goneArea().contains (pt)) { p.setKind (index, 0); ed.pick (index); ed.changed (true); ed.say ("Slot " + juce::String (index + 1) + " emptied. Press Undo to bring it back"); return; }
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
    g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (getLocalBounds().toFloat().translated (0, 3), 4);
    g.setColour (Editor::card); g.fillRoundedRectangle (getLocalBounds().toFloat(), 4); g.setColour (juce::Colours::black); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 4, 1);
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
    g.setColour (Editor::ink); g.setFont (ed.look.cond (14, true));
    g.drawText (ed.valueText (ed.selected, ed.param, c.at (t)), (int) juce::jlimit (a.getX(), a.getRight() - 150, s.x + 8), (int) juce::jlimit (a.getY() + 20, a.getBottom() - 24, s.y - 26), 150, 18, juce::Justification::left);
}
void CurveView::mouseMove (const juce::MouseEvent& e) { const int o = pointAt (e.position); if (o != over) { over = o; repaint(); } setMouseCursor (o >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::CrosshairCursor); }
void CurveView::mouseDown (const juce::MouseEvent& e)
{
    const int k = ed.proc.edit.kind[ed.selected]; if (! k) return; auto& c = ed.curve();
    dragging = pointAt (e.position); bending = -1;
    if (dragging >= 0 || area().expanded (8).contains (e.position)) ed.remember();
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
    if ((i > 0 && i < c.n - 1) || bending >= 0) ed.remember();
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
    add ("Load preset", "presets", [this] { rackPresets(); }, "Ready-made build-ups, and the ones you saved");
    add ("Save preset", "save", [this] { saveRackPreset(); }, "Save the whole rack, with its curves and switches, to use again in any project");
    add ("Undo", "undo", [this] { undoLast(); }, "Takes back the last change to the rack");
    add ("Shuffle order", "shuffle", [this] { shuffleChain(); }, "Puts the effects in a random new order. Press Undo if you don't like it");
    add ("Slot presets", "slotp", [this] { slotPresets (selected); }, "Ready-made settings for the effect in this slot, and ones you saved", 12.5f);
    add ("Guide", "guide", [this] { showGuide(); }, "How it works");
    add ("Snap", "snap", [this] { view.snap = ! view.snap; tidy(); }, "Points land on the grid");
    add ("Reset", "resetc", [this] { const int k = proc.edit.kind[selected]; if (! k) return; remember(); curve() = Curve::line (kinds[k].from[param], kinds[k].to[param]); changed(); }, "Back to a straight line");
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
    m.addSeparator(); m.addItem (101, "Presets for this slot...");
    if (proc.edit.kind[slot]) m.addItem (100, "Empty this slot");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (rows[slot]), [this, slot] (int r) {
        if (r == 101) { slotPresets (slot); return; }
        if (r <= 0) return; proc.remember(); proc.setKind (slot, r == 100 ? 0 : r); pick (slot); param = 0; changed (true); tidy();
        say (r == 100 ? "Emptied" : juce::String (kinds[r].name) + " is in slot " + juce::String (slot + 1) + ". Shape its curves on the right");
    });
}

void Editor::askName (const juce::String& title, const juce::String& start, std::function<void (juce::String)> done)
{
    auto* w = new juce::AlertWindow (title, "Type a name for it", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", start); w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([w, done] (int r) {
        const auto n = juce::File::createLegalFileName (w->getTextEditorContents ("name").trim()); if (r == 1 && n.isNotEmpty()) done (n);
    }), true);
}

static juce::Array<juce::File> filesIn (const juce::File& dir, const char* ext)
{
    auto a = dir.findChildFiles (juce::File::findFiles, false, juce::String ("*") + ext); a.sort(); return a;
}

void Editor::rackPresets()
{
    juce::PopupMenu m; m.addSectionHeader ("Ready-made build-ups");
    const auto& all = presets(); for (int i = 0; i < (int) all.size(); ++i) m.addItem (i + 1, juce::String (all[(size_t) i].name) + "   -   " + all[(size_t) i].about);
    const auto mine = filesIn (Processor::folder (false), Processor::rackExt);
    m.addSectionHeader ("My presets"); if (mine.isEmpty()) m.addItem (-1, "None yet. Press Save preset to make one", false);
    for (int i = 0; i < mine.size(); ++i) m.addItem (1000 + i, mine[i].getFileNameWithoutExtension());
    m.addSeparator(); m.addItem (900, "Load from a file..."); m.addItem (901, "Open my presets folder");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (find ("presets")), [this, mine] (int r) {
        if (r >= 1 && r <= (int) presets().size()) { proc.remember(); proc.loadPreset (r - 1); pick (0); say ("Loaded " + proc.presetName + ". Turn Tension to hear it"); return; }
        if (r >= 1000 && r - 1000 < mine.size()) { proc.remember(); if (proc.loadRack (mine[r - 1000])) { pick (0); say ("Loaded " + proc.presetName); } else say ("Couldn't read that preset"); return; }
        if (r == 901) { Processor::folder (false).createDirectory(); Processor::folder (false).startAsProcess(); return; }
        if (r != 900) return;
        chooser = std::make_unique<juce::FileChooser> ("Load a Riser Rack preset", Processor::folder (false), juce::String ("*") + Processor::rackExt);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
            const auto f = fc.getResult(); if (! f.existsAsFile()) return; proc.remember();
            if (proc.loadRack (f)) { pick (0); say ("Loaded " + proc.presetName); } else say ("That file isn't a Riser Rack preset");
        });
    });
}

void Editor::saveRackPreset()
{
    askName ("Save preset", proc.presetName, [this] (juce::String n) {
        const auto f = Processor::folder (false).getChildFile (n + Processor::rackExt); const bool had = f.existsAsFile();
        if (proc.saveRack (f)) { proc.presetName = n; say ((had ? "Replaced " : "Saved ") + n + ". It's under Load preset, in My presets"); }
        else say ("Couldn't save it. Check your Documents folder can be written to");
    });
}

void Editor::slotPresets (int slot)
{
    const int k = proc.edit.kind[slot]; const auto& all = rr::slotPresets(); juce::PopupMenu m;
    juce::Array<juce::File> mine;
    if (k)
    {
        m.addSectionHeader (juce::String (kinds[k].name) + " presets, slot " + juce::String (slot + 1));
        for (int i = 0; i < (int) all.size(); ++i) if (all[(size_t) i].kind == k) m.addItem (i + 1, all[(size_t) i].name);
        for (auto& f : filesIn (Processor::folder (true), Processor::slotExt))
            if (auto x = juce::parseXML (f)) if (x->getIntAttribute ("kind") == k) mine.add (f);
        m.addSectionHeader ("My " + juce::String (kinds[k].name) + " presets"); if (mine.isEmpty()) m.addItem (-1, "None yet", false);
        for (int i = 0; i < mine.size(); ++i) m.addItem (1000 + i, mine[i].getFileNameWithoutExtension());
    }
    // every ready-made one, by effect. Picking one from another effect swaps the effect too
    juce::PopupMenu other;
    for (int kk = 1; kk < kindCount; ++kk)
    {
        if (kk == k) continue; juce::PopupMenu sub;
        for (int i = 0; i < (int) all.size(); ++i) if (all[(size_t) i].kind == kk) sub.addItem (i + 1, all[(size_t) i].name);
        if (sub.getNumItems()) other.addSubMenu (kinds[kk].name, sub);
    }
    if (! k) m.addSectionHeader ("Pick a ready-made effect for slot " + juce::String (slot + 1));
    m.addSubMenu (k ? "Other effects" : "Effects", other);
    m.addSeparator();
    m.addItem (900, "Save this slot as a preset...", k > 0); m.addItem (902, "Load from a file..."); m.addItem (901, "Open my slot presets folder");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (rows[slot]), [this, slot, mine] (int r) {
        const auto& all = rr::slotPresets();
        if (r >= 1 && r <= (int) all.size()) { proc.remember(); proc.applySlotPreset (slot, all[(size_t) r - 1]); pick (slot); changed (true); tidy(); say (juce::String (all[(size_t) r - 1].name) + " loaded into slot " + juce::String (slot + 1)); return; }
        if (r >= 1000 && r - 1000 < mine.size()) { proc.remember(); if (proc.loadSlot (slot, mine[r - 1000])) { pick (slot); changed (true); tidy(); say (mine[r - 1000].getFileNameWithoutExtension() + " loaded into slot " + juce::String (slot + 1)); } else say ("Couldn't read that slot preset"); return; }
        if (r == 901) { Processor::folder (true).createDirectory(); Processor::folder (true).startAsProcess(); return; }
        if (r == 900)
        {
            askName ("Save slot preset", juce::String (kinds[proc.edit.kind[slot]].name) + " - mine", [this, slot] (juce::String n) {
                const auto f = Processor::folder (true).getChildFile (n + Processor::slotExt);
                say (proc.saveSlot (slot, f) ? "Saved " + n + ". It's under Slot presets whenever this effect is selected" : juce::String ("Couldn't save it"));
            });
            return;
        }
        if (r != 902) return;
        chooser = std::make_unique<juce::FileChooser> ("Load a slot preset", Processor::folder (true), juce::String ("*") + Processor::slotExt);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, slot] (const juce::FileChooser& fc) {
            const auto f = fc.getResult(); if (! f.existsAsFile()) return; proc.remember();
            if (proc.loadSlot (slot, f)) { pick (slot); changed (true); tidy(); say (f.getFileNameWithoutExtension() + " loaded into slot " + juce::String (slot + 1)); } else say ("That file isn't a slot preset");
        });
    });
}

void Editor::shuffleChain()
{
    int filled = 0; for (int s = 0; s < slots; ++s) filled += proc.edit.kind[s] > 0;
    if (filled < 2) { say ("Add at least two effects to shuffle them"); return; }
    proc.remember(); juce::Random rnd; proc.shuffle (rnd); pick (0); changed (true); tidy();
    say ("New order. Order matters: reverb before a cut sounds different to after. Press Undo to go back");
}

void Editor::undoLast()
{
    if (! proc.undo()) { say ("Nothing to undo"); return; }
    pick (std::min (selected, slots - 1)); changed (true); tidy(); say ("Undone");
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
    find ("undo")->setEnabled (proc.canUndo());
    dynamic_cast<juce::Button*> (find ("snap"))->setToggleState (view.snap, juce::dontSendNotification);
    const int k = proc.edit.kind[selected];
    for (int i = 0; i < 3; ++i) { tabs[i]->setVisible (k && i < kinds[k].count); tabs[i]->setButtonText (kinds[k].params[i]); tabs[i]->setToggleState (i == param, juce::dontSendNotification); }
    for (auto* r : rows) r->repaint(); view.repaint(); repaint();
}

// the plate: worn concrete in a black frame, with screws. Drawn once
void Editor::makePlate()
{
    const int W = getWidth(), H = getHeight(); plate = juce::Image (juce::Image::RGB, W, H, true); juce::Random rnd (1891);
    {
        // slow blotches and fine grain
        const int cell = 48, cw = W / cell + 2, ch = H / cell + 2; std::vector<float> lo ((size_t) (cw * ch)); for (auto& v : lo) v = rnd.nextFloat() * 2 - 1;
        juce::Image::BitmapData d (plate, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                const float fx = (float) x / cell, fy = (float) y / cell; const int ix = (int) fx, iy = (int) fy; const float tx = fx - ix, ty = fy - iy;
                auto at = [&] (int a, int b) { return lo[(size_t) (b * cw + a)]; };
                const float blot = (at (ix, iy) * (1 - tx) + at (ix + 1, iy) * tx) * (1 - ty) + (at (ix, iy + 1) * (1 - tx) + at (ix + 1, iy + 1) * tx) * ty;
                const float edge = std::min ({ x, y, W - x, H - y }) / 60.0f, vig = 1 - 0.07f * std::max (0.0f, 1 - edge);
                const float v = (212 + blot * 7 + (rnd.nextFloat() - 0.5f) * 9 - (float) y / H * 8) * vig;
                const auto c = (juce::uint8) juce::jlimit (0, 255, (int) v); d.setPixelColour (x, y, juce::Colour (c, (juce::uint8) juce::jlimit (0, 255, (int) v - 1), (juce::uint8) juce::jlimit (0, 255, (int) v - 4)));
            }
    }
    juce::Graphics g (plate);
    for (int i = 0; i < 220; ++i)                                         // scratches
    {
        const float x = rnd.nextFloat() * W, y = rnd.nextFloat() * H, a = rnd.nextFloat() * 6.283f, l = 8 + rnd.nextFloat() * 70;
        g.setColour ((rnd.nextBool() ? juce::Colours::black : juce::Colours::white).withAlpha (0.05f + rnd.nextFloat() * 0.1f));
        g.drawLine (x, y, x + std::cos (a) * l, y + std::sin (a) * l, 0.6f + rnd.nextFloat() * 0.6f);
    }
    for (int i = 0; i < 2600; ++i)                                        // chips and specks, more near the edges
    {
        const float x = rnd.nextFloat() * W, y = rnd.nextFloat() * H, edge = std::min ({ x, y, W - x, H - y });
        if (rnd.nextFloat() > 0.18f + 0.8f * std::exp (-edge / 40)) continue;
        const float r = 0.4f + rnd.nextFloat() * rnd.nextFloat() * 2.4f; g.setColour (juce::Colour (0xff2a2826).withAlpha (0.25f + rnd.nextFloat() * 0.5f)); g.fillEllipse (x, y, r * 2, r * 1.6f);
    }
    // the black frame
    const float fw = 8; g.setColour (juce::Colour (0xff121214));
    g.fillRect (0.0f, 0.0f, (float) W, fw); g.fillRect (0.0f, H - fw, (float) W, fw); g.fillRect (0.0f, 0.0f, fw, (float) H); g.fillRect (W - fw, 0.0f, fw, (float) H);
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.drawRect (juce::Rectangle<float> (fw, fw, W - fw * 2, H - fw * 2), 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.drawRect (juce::Rectangle<float> (fw + 2, fw + 2, W - fw * 2 - 4, H - fw * 2 - 4), 1.0f);
    for (auto p : { juce::Point<float> (20, 20), juce::Point<float> ((float) W - 20, 20), juce::Point<float> (20, (float) H - 20), juce::Point<float> ((float) W - 20, (float) H - 20) })
    {
        auto sc = juce::Rectangle<float> (11, 11).withCentre (p); g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillEllipse (sc.translated (0.8f, 1.2f).expanded (1));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4a4e), sc.getX(), sc.getY(), juce::Colour (0xff111113), sc.getRight(), sc.getBottom(), false)); g.fillEllipse (sc);
        g.setColour (juce::Colour (0xff0a0a0b)); g.drawLine (sc.getX() + 2.5f, sc.getBottom() - 3, sc.getRight() - 2.5f, sc.getY() + 3, 1.6f);
    }
    // the name, stamped and worn
    const juce::Rectangle<int> name (40, 12, 260, 46); g.setColour (plateInk); g.setFont (look.cond (34, true)); g.drawText ("RISER RACK", name, juce::Justification::centredLeft);
    juce::Image::BitmapData d (plate, juce::Image::BitmapData::readWrite);
    for (int i = 0; i < 900; ++i)
    {
        const int x = name.getX() + rnd.nextInt (name.getWidth()), y = name.getY() + rnd.nextInt (name.getHeight()), r = rnd.nextInt (3);
        for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) if (a * a + b * b <= r * r && x + a >= 0 && y + b >= 0 && x + a < W && y + b < H)
        { const auto c = d.getPixelColour (x + a, y + b); if (c.getBrightness() < 0.3f && rnd.nextFloat() < 0.8f) d.setPixelColour (x + a, y + b, juce::Colour ((juce::uint8) 205, (juce::uint8) 203, (juce::uint8) 199)); }
    }
}

void Editor::paint (juce::Graphics& g)
{
    if (plate.getWidth() != getWidth() || plate.getHeight() != getHeight()) makePlate();
    g.drawImageAt (plate, 0, 0);
    auto label = [&] (const juce::String& s, int x, int y) { g.setColour (plateInk); g.setFont (look.cond (14.5f, true)); g.drawText (s.toUpperCase(), x, y, 420, 18, juce::Justification::centredLeft); };
    g.setColour (plateDim); g.setFont (look.cond (14, false)); g.drawText (proc.presetName.toUpperCase(), 236, 14, 540, 42, juce::Justification::centredLeft);
    const float t = proc.tension();
    g.setColour (plateInk); g.setFont (look.cond (20, true)); g.drawText ("TENSION  " + juce::String (juce::roundToInt (t * 100)) + "%", 22, 308, 300, 26, juce::Justification::centred);
    const int st = proc.engineState(); g.setFont (look.cond (12.5f, false));
    g.setColour (st == 1 ? accent : plateDim); g.drawText (juce::String (st == 1 ? (t > 0.85f ? "BUILDING, CLOSING" : t > 0.6f ? "BUILDING, VARIATION" : "BUILDING") : st == 2 ? "TAILS RINGING OUT" : "CLEAN"), 22, 334, 300, 16, juce::Justification::centred);
    label ("FX Release", 22, 356); label ("Effects Closing", 22, 450); label ("FX Variation", 22, 526);
    g.setColour (plateDim); g.setFont (look.font (12)); const bool rel = proc.p.getRawParameterValue ("release")->load() > 0.5f;
    g.drawFittedText (rel ? "Your sound comes back while reverb and delay tails ring out." : "Back to zero cuts everything at once, for clean drops.", 22, 416, 300, 30, juce::Justification::topLeft, 2);
    g.setFont (look.cond (12.5f, false)); g.drawText ("LAST 15%", 230, 450, 92, 18, juce::Justification::centredRight); g.drawText ("LAST 40%", 230, 526, 92, 18, juce::Justification::centredRight);
    label ("Effect chain, top to bottom", 340, 72);
    const int k = proc.edit.kind[selected];
    label (k ? juce::String ("Curves: ") + kinds[k].name + ", slot " + juce::String (selected + 1) : juce::String ("Curves"), 740, 72);
    g.setColour (plateDim); g.setFont (look.font (12)); g.drawFittedText ("Click to add a point and drag it. Double click or right click a point to delete it. Drag the line itself to bend it.", 740, 634, 418, 32, juce::Justification::topLeft, 2);
    g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (22.0f, 682.0f, 1136.0f, 30.0f, 4.0f);
    g.setColour (card); g.fillRoundedRectangle (22.0f, 680.0f, 1136.0f, 30.0f, 4.0f);
    g.setColour (ink); g.setFont (look.font (13)); g.drawText (message, 36, 680, 1110, 30, juce::Justification::centredLeft);
}

void Editor::drawGuide (juce::Graphics& g)
{
    g.fillAll (back); g.setColour (ink); g.setFont (look.font (28, true)); g.drawText ("How to use Riser Rack", 60, 36, 600, 44, juce::Justification::centredLeft);
    g.setColour (dim); g.setFont (look.font (13)); g.drawText ("Click anywhere to close", 880, 36, 240, 44, juce::Justification::centredRight);
    const char* steps[][2] = {
        { "Put it on a track or a group", "Drag Riser Rack onto the track you want to build, or onto a group or the master. Pick a build-up to start from." },
        { "Automate Tension", "Draw Tension rising over the bars before the drop, then straight back to 0 on the drop. Or ride the knob live." },
        { "FX Release", "Off: everything cuts the moment Tension hits 0. On: your sound comes back and the reverb and delay tails fade naturally." },
        { "Build your chain", "Up to ten effects, top to bottom. Click a slot to change it, the arrows move it, On and Off try it without. Shuffle order mixes them up, and Undo takes it back." },
        { "Curves and presets", "Each setting follows its own curve as Tension rises. Click to add points, drag the line to bend it. Slot presets has ready-made curves for each effect. Save preset keeps the whole rack." },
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
    knob.setBounds (62, 62, 220, 240);
    find ("undo")->setBounds (788, 20, 66, 32); find ("save")->setBounds (860, 20, 104, 32); find ("presets")->setBounds (970, 20, 104, 32); find ("guide")->setBounds (1080, 20, 78, 32);
    find ("shuffle")->setBounds (606, 64, 114, 24); find ("slotp")->setBounds (1046, 64, 112, 24);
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
    if (std::abs (t - lastT) > 0.0005f || st != lastState) { lastT = t; lastState = st; view.repaint(); repaint (22, 300, 300, 52); knob.repaint(); }
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
