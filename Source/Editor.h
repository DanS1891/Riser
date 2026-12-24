#pragma once
#include "Processor.h"

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    juce::Font font (float h, bool bold = false) const;
    juce::Font cond (float h, bool bold = true) const;            // the tall, narrow industrial letters
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox&, juce::Label&) override { return {}; }
    juce::Typeface::Ptr face[4];
};

class Editor;
// one slot of the rack
class SlotRow : public juce::Component
{
public:
    SlotRow (Editor& e, int i) : ed (e), index (i) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { hover = e.getPosition(); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = { -1, -1 }; repaint(); }
    juce::Rectangle<int> nameArea() const { return { 40, 6, getWidth() - 252, getHeight() - 12 }; }
    juce::Rectangle<int> onArea() const { return { getWidth() - 140, (getHeight() - 26) / 2, 46, 26 }; }
    juce::Rectangle<int> upArea() const { return { getWidth() - 88, (getHeight() - 26) / 2, 26, 26 }; }
    juce::Rectangle<int> downArea() const { return { getWidth() - 58, (getHeight() - 26) / 2, 26, 26 }; }
    juce::Rectangle<int> goneArea() const { return { getWidth() - 28, (getHeight() - 26) / 2, 22, 26 }; }
private:
    Editor& ed; int index; juce::Point<int> hover { -1, -1 };
};

// draws and edits one curve
class CurveView : public juce::Component
{
public:
    explicit CurveView (Editor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = -1; bending = -1; }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (14, 14).withTrimmedLeft (34).withTrimmedBottom (18); }
    bool snap = true;
private:
    juce::Point<float> toScreen (float x, float y) const { auto a = area(); return { a.getX() + x * a.getWidth(), a.getBottom() - y * a.getHeight() }; }
    juce::Point<float> fromScreen (juce::Point<float> p) const;
    int pointAt (juce::Point<float>) const;
    Editor& ed; int dragging = -1, bending = -1, over = -1; float bendFrom = 0, bendY = 0;
};

struct Cover : juce::Component
{
    std::function<void (juce::Graphics&)> draw;
    void paint (juce::Graphics& g) override { if (draw) draw (g); }
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    Processor& proc; Look look; int selected = 0, param = 0; juce::String message;
    rr::Curve& curve() { return proc.edit.curve[selected][param]; }
    void changed (bool all = false);              // after the rack changes
    void pick (int slot) { selected = slot; param = std::min (param, std::max (0, rr::kinds[proc.edit.kind[slot]].count - 1)); tidy(); }
    void chooseKind (int slot);
    void slotPresets (int slot);                  // the menu of presets for one slot
    void rackPresets();                           // the Load preset menu
    void saveRackPreset();
    void shuffleChain();
    void undoLast();
    void remember() { proc.remember(); tidy(); }
    void askName (const juce::String& title, const juce::String& start, std::function<void (juce::String)> done);
    std::unique_ptr<juce::FileChooser> chooser;
    void say (const juce::String& s) { message = s; repaint(); }
    void tidy();
    juce::Component* find (const juce::String& id);
    void showGuide() { cover.setVisible (true); cover.toFront (false); }
    juce::String valueText (int slot, int prm, float v) const;
    static const juce::Colour back, card, btn, btnOver, accent, hot, ink, dim, pick2, plateInk, plateDim;
private:
    void timerCallback() override;
    void drawGuide (juce::Graphics&);
    void makePlate();
    juce::Image plate;
    juce::Slider knob; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobAttach;
    juce::OwnedArray<SlotRow> rows; CurveView view { *this };
    juce::OwnedArray<juce::TextButton> buttons, tabs; Cover cover;
    float lastT = -1; int lastState = -1; juce::String lastSig;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
