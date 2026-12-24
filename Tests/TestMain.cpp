#include <set>
// Offline checks: curves, every effect, the release, closing and variation, saving, and pictures of the window
#include "../Source/Editor.h"
using namespace rr;
static int bad = 0;
static void ok (bool a, const juce::String& m) { if (! a) ++bad; std::cout << (a ? "ok    " : "FAIL  ") << m << std::endl; }
struct Head : juce::AudioPlayHead
{
    double bpm = 150, ppq = 0; bool on = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (on); return p; }
};
static const double SR = 48000; static const double BAR = 4 * 60 / 150.0 * SR;
// a loop: kick every beat, a chord, a hat
static juce::AudioBuffer<float> loop (double secs)
{
    const int n = (int) (secs * SR); juce::AudioBuffer<float> b (2, n); std::minstd_rand r (5);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / SR, beat = t * 150 / 60, f = beat - std::floor (beat), sx = f * 60 / 150;
        const float kick = (float) (std::sin (2 * vfx::pi * (50 + 120 * std::exp (-sx * 30)) * sx) * std::exp (-sx * 8)) * 0.6f;
        const float chord = 0.08f * (float) (std::sin (2 * vfx::pi * 174.6 * t) + std::sin (2 * vfx::pi * 207.7 * t) + std::sin (2 * vfx::pi * 261.6 * t));
        const double hf = std::fmod (beat * 2, 1.0); const float hat = hf > 0.5 && hf < 0.56 ? ((float) r() / (float) r.max() - 0.5f) * 0.2f : 0;
        b.setSample (0, i, kick + chord + hat); b.setSample (1, i, kick + chord * 0.9f + hat);
    }
    return b;
}
static float rms (const juce::AudioBuffer<float>& b, int a, int len) { len = std::min (len, b.getNumSamples() - a); return len > 0 ? 0.5f * (b.getRMSLevel (0, a, len) + b.getRMSLevel (1, a, len)) : 0; }
static float side (const juce::AudioBuffer<float>& b, int a, int len) { double s = 0; for (int i = a; i < a + len; ++i) { const float d = b.getSample (0, i) - b.getSample (1, i); s += d * d; } return (float) std::sqrt (s / len); }
static bool finite (const juce::AudioBuffer<float>& b) { for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return true; }
static juce::String dbs (float v) { return juce::String (20 * std::log10 (v + 1e-9f), 1) + " dB"; }

// plays the loop through, with Tension following f(seconds)
static juce::AudioBuffer<float> run (Processor& p, Head& h, const juce::AudioBuffer<float>& in, std::function<float (double)> f, double* ms = nullptr)
{
    juce::AudioBuffer<float> b; b.makeCopyOf (in); h.ppq = 0; auto* t = p.p.getParameter ("tension"); const double t0 = juce::Time::getMillisecondCounterHiRes();
    for (int i = 0; i < b.getNumSamples(); i += 512)
    {
        t->setValueNotifyingHost (f (i / SR)); juce::AudioBuffer<float> blk (b.getArrayOfWritePointers(), 2, i, std::min (512, b.getNumSamples() - i)); juce::MidiBuffer m;
        p.processBlock (blk, m); h.ppq += blk.getNumSamples() * 150 / 60.0 / SR;
    }
    if (ms) *ms = juce::Time::getMillisecondCounterHiRes() - t0;
    return b;
}
static void param (Processor& p, const char* id, float v) { auto* q = p.p.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File out (argc > 1 ? juce::String (argv[1]) : "/tmp/rr"); out.createDirectory();
    {   // curves
        Curve c = Curve::line (0, 1); ok (std::abs (c.at (0.5f) - 0.5f) < 1e-4f && c.at (0) == 0 && c.at (1) == 1, "a straight line");
        c.bend[0] = 0.8f; ok (c.at (0.5f) < 0.1f, "bent, it starts slowly: " + juce::String (c.at (0.5f), 3));
        c = Curve::line (0, 1); const int i = c.add (0.3f, 0.9f); ok (i == 1 && c.n == 3 && std::abs (c.at (0.3f) - 0.9f) < 1e-4f && std::abs (c.at (0.65f) - 0.95f) < 1e-3f, "a point added in the middle");
        for (int k = 0; k < 30; ++k) c.add ((float) k / 31, 0.5f); ok (c.n == Curve::most, "at most 24 points");
        Curve d; ok (Curve::read (c.text(), d) && d.n == c.n && std::abs (d.at (0.42f) - c.at (0.42f)) < 1e-3f, "saved and read back");
        ok (! Curve::read ("1,2;3", d) && ! Curve::read ("0,0.5,0;0.5,9,0;1,1,0", d), "rubbish is refused");
        c.remove (0); ok (c.n == Curve::most, "the end points can't be deleted");
    }
    Processor p; Head h; p.setPlayHead (&h); p.prepareToPlay (SR, 512);
    const auto in = loop (8 * BAR / SR + 14);
    const int dropAt = (int) (4 * BAR);
    auto build = [&] (double s) { return s * SR < dropAt ? (float) (s * SR / dropAt) : 0.0f; };      // four bars up, then straight to zero on the drop
    // ---- every effect on its own
    for (int k = 1; k < kindCount; ++k)
    {
        p.loadPreset ((int) presets().size() - 1); p.setKind (0, k); p.publish(); param (p, "release", 0);
        double ms = 0; auto o = run (p, h, in, build, &ms);
        const float before = rms (in, (int) (3.2 * BAR), (int) (0.8 * BAR)), now = rms (o, (int) (3.2 * BAR), (int) (0.8 * BAR));
        float diff = 0; for (int i = (int) (3.2 * BAR); i < 4 * BAR; ++i) diff = std::max (diff, std::abs (o.getSample (0, i) - in.getSample (0, i)));
        float after = 0; for (int i = dropAt + 64; i < dropAt + (int) BAR; ++i) after = std::max (after, std::abs (o.getSample (0, i) - in.getSample (0, i)));
        ok (finite (o) && diff > 0.01f && after < 1e-6f && now < 4, juce::String (kinds[k].name).paddedRight (' ', 12) + " changes the sound (" + dbs (before) + " to " + dbs (now) + "), gone after the drop, " + juce::String (ms / (o.getNumSamples() / SR * 1000) * 100, 2) + "% of a core");
    }
    // ---- FX Release
    p.loadPreset (1);       // Classic riser: has reverb
    param (p, "release", 0); auto cut = run (p, h, in, build);
    float d0 = 0; for (int i = dropAt + 64; i < dropAt + (int) (BAR / 2); ++i) d0 = std::max (d0, std::abs (cut.getSample (0, i) - in.getSample (0, i)));
    ok (d0 < 1e-6f, "FX Release off: exactly your sound straight after the drop");
    param (p, "release", 1); auto keep = run (p, h, in, build);
    juce::AudioBuffer<float> tail (2, (int) BAR); for (int c = 0; c < 2; ++c) for (int i = 0; i < (int) BAR; ++i) tail.setSample (c, i, keep.getSample (c, dropAt + i) - in.getSample (c, dropAt + i));
    const float t1 = rms (tail, 0, (int) (BAR / 4)), t2 = rms (tail, (int) (BAR * 3 / 4), (int) (BAR / 4));
    ok (t1 > 0.01f && t2 < t1 * 0.7f, "FX Release on: the tails ring on over your sound and fade, " + dbs (t1) + " then " + dbs (t2));
    { const int late = (int) (4 * BAR + 12 * SR); float d = 0; for (int i = late; i < late + 2000 && i < keep.getNumSamples(); ++i) d = std::max (d, std::abs (keep.getSample (0, i) - in.getSample (0, i))); ok (d < 1e-4f && p.engineState() == 0, "and then it is clean again"); }
    // ---- Effects Closing
    p.loadPreset ((int) presets().size() - 1); p.setKind (0, 13); p.edit.curve[0][0] = Curve::line (0.5f, 0.5f); p.edit.curve[0][1] = Curve::line (1, 1); p.publish(); param (p, "release", 0);   // a slot that changes nothing
    auto hold = [&] (double) { return 1.0f; };
    param (p, "closing", 0); param (p, "variation", 0); auto open = run (p, h, in, hold);
    { float d = 0; for (int i = 1000; i < 50000; ++i) d = std::max (d, std::abs (open.getSample (0, i) - in.getSample (0, i))); ok (d < 0.02f, "Open End changes nothing by itself"); }
    auto hi = [] (const juce::AudioBuffer<float>& b) { vfx::Biquad f; f.set (vfx::Biquad::high, 3000, 0.7f, (float) SR); double s = 0; for (int i = (int) BAR; i < (int) (3 * BAR); ++i) { const float y = f.run (b.getSample (0, i)); s += y * y; } return (float) std::sqrt (s / (2 * BAR)); };
    param (p, "closing", 1); auto room = run (p, h, in, hold); ok (hi (room) < hi (in) * 0.3f && finite (room), "Room Close is darker: highs " + dbs (hi (in)) + " to " + dbs (hi (room)));
    param (p, "closing", 2); auto slow = run (p, h, in, hold);
    { int zi = 0, zo = 0; for (int i = (int) (2 * BAR); i < (int) (2 * BAR + SR); ++i) { zi += (in.getSample (0, i - 1) < 0) != (in.getSample (0, i) < 0); zo += (slow.getSample (0, i - 1) < 0) != (slow.getSample (0, i) < 0); } ok (zo < zi * 0.4 && finite (slow), "Slowdown brakes: pitch " + juce::String (zi) + " to " + juce::String (zo) + " zero crossings a second"); }
    param (p, "closing", 2); auto back = run (p, h, in, [] (double s) { return s < 3 ? 1.0f : 0.5f; });
    { float d = 0; for (int i = (int) (4 * SR); i < (int) (5 * SR); ++i) d = std::max (d, std::abs (back.getSample (0, i) - in.getSample (0, i))); ok (d < 0.05f, "and catches up again below 85%"); }
    // ---- FX Variation
    param (p, "closing", 0);
    const float s0 = side (in, (int) BAR, (int) BAR);
    param (p, "variation", 2); auto nar = run (p, h, in, hold); ok (side (nar, (int) BAR, (int) BAR) < s0 * 0.05f, "Narrow Drop ends in mono");
    param (p, "variation", 3); auto wid = run (p, h, in, hold); ok (side (wid, (int) BAR, (int) BAR) > s0 * 1.8f, "Wide Lift is wider: " + dbs (s0) + " to " + dbs (side (wid, (int) BAR, (int) BAR)));
    param (p, "variation", 4); auto pan = run (p, h, in, hold); ok (std::abs (rms (pan, (int) (BAR * 1.1), (int) (BAR / 4)) - rms (pan, (int) (BAR * 1.6), (int) (BAR / 4))) > 0.005f || std::abs (pan.getRMSLevel (0, (int) (BAR * 1.1), 4000) - pan.getRMSLevel (1, (int) (BAR * 1.1), 4000)) > 0.02f, "Pan Drift moves it");
    param (p, "variation", 5); auto pul = run (p, h, in, hold); { float lo = 1, hi2 = 0; for (int k = 0; k < 32; ++k) { const float v = rms (pul, (int) (BAR + k * BAR / 16 + BAR / 32), 200); lo = std::min (lo, v); hi2 = std::max (hi2, v); } ok (lo < hi2 * 0.2f, "Pulse Gate chops it"); }
    param (p, "variation", 1); auto bit = run (p, h, in, hold); ok (finite (bit) && hi (bit) > hi (in) * 1.2f, "Bit Fade adds digital grit");
    param (p, "variation", 0);
    // ---- every build-up, and a full rack
    for (int i = 0; i < (int) presets().size(); ++i) { p.loadPreset (i); auto o = run (p, h, in, build); ok (finite (o) && o.getMagnitude (0, 0, o.getNumSamples()) < 4, juce::String ("Build-up: ") + presets()[(size_t) i].name); }
    { p.loadPreset (0); for (int s = 0; s < slots; ++s) p.setKind (s, 1 + s % (kindCount - 1)); p.publish(); double ms = 0; auto o = run (p, h, in, build, &ms); ok (finite (o), "ten effects at once: " + juce::String (ms / (o.getNumSamples() / SR * 1000) * 100, 2) + "% of a core"); }
    { p.loadPreset (0); juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; for (int i = 0; i < 200; ++i) { b.clear(); p.p.getParameter ("tension")->setValueNotifyingHost ((i % 7) / 6.0f); if (i % 20 == 0) { p.setKind (i / 20 % slots, (i / 20) % kindCount); p.publish(); } p.processBlock (b, m); } ok (finite (b), "changing the rack while it plays"); }
    // ---- saving
    {
        p.loadPreset (0); p.edit.curve[2][1] = Curve::of ({ { 0, 0.1f, 0 }, { 0.33f, 0.8f, 0.5f }, { 1, 0.2f, 0 } }); p.edit.on[1] = false; p.publish(); param (p, "variation", 4);
        juce::MemoryBlock st; p.getStateInformation (st); Processor q; q.prepareToPlay (SR, 512); q.setStateInformation (st.getData(), (int) st.getSize());
        ok (q.edit.kind[2] == p.edit.kind[2] && ! q.edit.on[1] && q.edit.curve[2][1].n == 3 && std::abs (q.edit.curve[2][1].at (0.5f) - p.edit.curve[2][1].at (0.5f)) < 1e-3f && (int) q.p.getRawParameterValue ("variation")->load() == 4, "a project opens as it was left");
        q.setStateInformation ("nonsense", 8); ok (q.edit.kind[2] == p.edit.kind[2], "a damaged project changes nothing");
    }
    // ---- presets you save, slot presets, shuffle and undo
    {
        p.loadPreset (2); p.edit.curve[1][0] = Curve::of ({ { 0, 0.2f, 0 }, { 0.5f, 0.9f, 0.3f }, { 1, 0.1f, 0 } }); param (p, "closing", 1); param (p, "variation", 3);
        const auto f = out.getChildFile ("Mine.riserrack"); f.deleteFile(); ok (p.saveRack (f), "a preset saves to a file");
        Processor q; q.prepareToPlay (SR, 512); q.loadPreset (5);
        ok (q.loadRack (f) && q.edit.kind[1] == p.edit.kind[1] && std::abs (q.edit.curve[1][0].at (0.4f) - p.edit.curve[1][0].at (0.4f)) < 1e-3f
            && (int) q.p.getRawParameterValue ("closing")->load() == 1 && (int) q.p.getRawParameterValue ("variation")->load() == 3 && q.presetName == "Mine", "and loads back the same, switches too");
        const auto junk = out.getChildFile ("junk.riserrack"); junk.replaceWithText ("not a preset"); const int before = q.edit.kind[0];
        ok (! q.loadRack (junk) && q.edit.kind[0] == before, "a broken preset file changes nothing");
        int bad2 = 0; for (auto& sp : slotPresets()) { q.applySlotPreset (3, sp); bad2 += q.edit.kind[3] != sp.kind || ! q.edit.on[3]; }
        ok (bad2 == 0, juce::String ((int) slotPresets().size()) + " slot presets load into a slot");
        bool covered = true; for (int k = 1; k < kindCount; ++k) { int c = 0; for (auto& sp : slotPresets()) c += sp.kind == k; covered = covered && c >= 2; }
        ok (covered, "every effect has at least two slot presets");
        { p.loadPreset (0); auto o = run (p, h, in, build); for (auto& sp : slotPresets()) { p.applySlotPreset (0, sp); auto o2 = run (p, h, loop (2.5), [] (double s) { return (float) std::min (1.0, s / 2); }); if (! finite (o2) || o2.getMagnitude (0, 0, o2.getNumSamples()) > 4) { ok (false, juce::String ("slot preset sounds: ") + sp.name); } } ok (true, "every slot preset plays cleanly"); }
        p.loadPreset (2); const auto sf = out.getChildFile ("Mine.riserslot"); sf.deleteFile(); ok (p.saveSlot (1, sf), "a slot saves to a file");
        q.setKind (6, 0); ok (q.loadSlot (6, sf) && q.edit.kind[6] == p.edit.kind[1] && std::abs (q.edit.curve[6][1].at (0.7f) - p.edit.curve[1][1].at (0.7f)) < 1e-3f, "and loads into another slot");
        ok (! p.saveSlot (9, out.getChildFile ("empty.riserslot")) || p.edit.kind[9], "an empty slot isn't saved");
        p.loadPreset (0); std::multiset<int> was; int filled = 0; for (int s2 = 0; s2 < slots; ++s2) if (p.edit.kind[s2]) { was.insert (p.edit.kind[s2]); ++filled; }
        juce::Random rnd (7); bool same = true, packed = true; std::multiset<int> now;
        for (int t = 0; t < 5; ++t) { const auto prior = p.rackTree (false).toXmlString(); p.shuffle (rnd); same = same && p.rackTree (false).toXmlString() == prior; }
        for (int s2 = 0; s2 < slots; ++s2) { if (p.edit.kind[s2]) now.insert (p.edit.kind[s2]); packed = packed && (s2 < filled) == (p.edit.kind[s2] > 0); }
        ok (now == was && packed && ! same, "shuffle changes the order, keeps the same effects, empties stay at the bottom");
        { auto o = run (p, h, in, build); ok (finite (o), "a shuffled rack plays"); }
        p.loadPreset (1); const auto keep = p.rackTree (true).toXmlString(); p.remember(); p.setKind (0, 0); p.shuffle (rnd); p.remember(); p.setKind (1, 7);
        ok (p.undo() && p.undo() && p.rackTree (true).toXmlString() == keep && ! p.undo(), "undo goes back step by step");
    }
    // ---- the window
    {
        p.loadPreset (0); param (p, "tension", 0.72f); std::unique_ptr<Editor> e (dynamic_cast<Editor*> (p.createEditor()));
        auto shot = [&] (const juce::String& n) { juce::MessageManager::getInstance()->runDispatchLoopUntil (80); auto im = e->createComponentSnapshot (e->getLocalBounds(), true, 1); auto f = out.getChildFile (n + ".png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (im, os); };
        e->pick (2); e->param = 0; e->tidy(); shot ("main");
        const double t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) { juce::Image im (juce::Image::RGB, 1180, 724, true); juce::Graphics g (im); e->paintEntireComponent (g, false); }
        std::cout << "      drawing the window: " << (juce::Time::getMillisecondCounterHiRes() - t0) / 20 << " ms" << std::endl;
        dynamic_cast<juce::Button*> (e->find ("close2"))->triggerClick(); juce::MessageManager::getInstance()->runDispatchLoopUntil (50); ok ((int) p.p.getRawParameterValue ("closing")->load() == 2, "Slowdown button");
        e->pick (1); e->tidy(); shot ("after-undo-state");
        e->showGuide(); shot ("guide");
    }
    std::cout << (bad ? juce::String (bad) + " FAILED" : juce::String ("ALL PASSED")) << std::endl;
    return bad ? 1 : 0;
}
