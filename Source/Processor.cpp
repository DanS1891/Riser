#include "Processor.h"
#include "Editor.h"
using namespace rr;

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    using namespace juce; std::vector<std::unique_ptr<RangedAudioParameter>> v;
    v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "tension", 1 }, "Tension", NormalisableRange<float> (0, 1), 0));
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { "release", 1 }, "FX Release", false));
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "closing", 1 }, "Effects Closing", StringArray { "Open End", "Room Close", "Slowdown" }, 0));
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "variation", 1 }, "FX Variation", StringArray { "Off", "Bit Fade", "Narrow Drop", "Wide Lift", "Pan Drift", "Pulse Gate" }, 0));
    return { v.begin(), v.end() };
}
}

Processor::Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      p (*this, nullptr, "RiserRack", layout())
{
    engine.prepare (sr, block); loadPreset (0); startTimer (500);
}

bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o;
}

void Processor::prepareToPlay (double rate, int b)
{
    sr = rate; block = std::max (b, 32); engine.prepare (rate, std::max (block, 4096));
    for (auto& m : owned) if (m) m->prepare (rate);
    publish();
}

void Processor::setKind (int s, int k)
{
    if (s < 0 || s >= slots) return; k = std::clamp (k, 0, kindCount - 1);
    edit.kind[s] = k; edit.on[s] = k > 0;
    for (int c = 0; c < 3; ++c) edit.curve[s][c] = Curve::line (kinds[k].from[c], kinds[k].to[c]);
    if (owned[s]) retired.push_back ({ juce::Time::getMillisecondCounter(), std::move (owned[s]) });
    owned[s] = makeModule (k); if (owned[s]) owned[s]->prepare (sr);
}

void Processor::move (int s, int by)
{
    const int t = s + by; if (s < 0 || t < 0 || s >= slots || t >= slots) return;
    std::swap (edit.kind[s], edit.kind[t]); std::swap (edit.on[s], edit.on[t]); std::swap (edit.curve[s], edit.curve[t]); std::swap (owned[s], owned[t]);
}

void Processor::loadPreset (int i)
{
    const auto& all = presets(); if (i < 0 || i >= (int) all.size()) return; const auto& pr = all[(size_t) i];
    for (int s = 0; s < slots; ++s) setKind (s, s < (int) pr.slots.size() ? pr.slots[(size_t) s].kind : 0);
    for (int s = 0; s < (int) pr.slots.size() && s < slots; ++s) for (int c = 0; c < 3; ++c) edit.curve[s][c] = pr.slots[(size_t) s].c[(size_t) c];
    auto set = [&] (const char* id, float v) { if (auto* q = p.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set ("closing", (float) pr.closing); set ("variation", (float) pr.variation); set ("release", pr.release ? 1.0f : 0.0f);
    presetName = pr.name; publish();
}

void Processor::publish()
{
    for (int s = 0; s < slots; ++s) edit.mod[s] = owned[s].get();
    const juce::SpinLock::ScopedLockType l (lock); pending = edit; fresh = true;
}

void Processor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();
    retired.erase (std::remove_if (retired.begin(), retired.end(), [&] (auto& r) { return now - r.first > 3000; }), retired.end());
}

void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), ch = b.getNumChannels(); if (n == 0 || ch == 0) return;
    if (fresh) { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) { engine.take (pending); fresh = false; } }
    double ppq = ownPpq; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto t = pos->getBpm()) bpmNow = *t;
            if (auto q = pos->getPpqPosition()) { ppq = *q; playing = pos->getIsPlaying(); }
        }
    if (! playing) ppq = ownPpq;                  // stopped: keep its own beat, so gates still move
    ownPpq = ppq + n * bpmNow.load() / 60.0 / sr;
    float* L = b.getWritePointer (0); float* R = ch > 1 ? b.getWritePointer (1) : nullptr;
    juce::HeapBlock<float> mono; if (! R) { mono.allocate ((size_t) n, false); std::copy (L, L + n, mono.get()); R = mono.get(); }   // mono tracks: work in stereo, keep the left
    for (int at = 0; at < n; at += 4096)
        engine.process (L + at, R + at, std::min (4096, n - at), tension(), p.getRawParameterValue ("release")->load() > 0.5f, (int) p.getRawParameterValue ("closing")->load(),
                        (int) p.getRawParameterValue ("variation")->load(), bpmNow.load(), ppq + at * bpmNow.load() / 60.0 / sr);
    if (ch == 1) for (int i = 0; i < n; ++i) L[i] = (L[i] + R[i]) * 0.5f;
}

juce::ValueTree Processor::rackTree (bool withSwitches) const
{
    juce::ValueTree r ("rack"); r.setProperty ("preset", presetName, nullptr);
    if (withSwitches)
        for (auto* id : { "release", "closing", "variation" }) r.setProperty (id, (int) p.getRawParameterValue (id)->load(), nullptr);
    for (int i = 0; i < slots; ++i)
    {
        juce::ValueTree t ("slot"); t.setProperty ("kind", edit.kind[i], nullptr); t.setProperty ("on", edit.on[i], nullptr);
        for (int c = 0; c < 3; ++c) t.setProperty ("c" + juce::String (c), edit.curve[i][c].text(), nullptr); r.appendChild (t, nullptr);
    }
    return r;
}

bool Processor::applyRack (const juce::ValueTree& r, bool withSwitches)
{
    if (! r.isValid() || ! r.hasType ("rack")) return false;
    for (int i = 0; i < slots; ++i)
    {
        auto t = r.getChild (i); const int k = t.isValid() ? std::clamp ((int) t.getProperty ("kind"), 0, kindCount - 1) : 0;
        setKind (i, k); if (! t.isValid()) continue; edit.on[i] = (bool) t.getProperty ("on", true) && k > 0;
        for (int c = 0; c < 3; ++c) Curve::read (t.getProperty ("c" + juce::String (c)).toString(), edit.curve[i][c]);
    }
    if (withSwitches)
        for (auto* id : { "release", "closing", "variation" })
            if (r.hasProperty (id)) if (auto* q = p.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 ((float) (int) r.getProperty (id)));
    presetName = r.getProperty ("preset").toString(); publish(); return true;
}

static bool writeTree (const juce::ValueTree& t, const juce::File& f)
{
    auto x = t.createXml(); if (! x) return false; f.getParentDirectory().createDirectory(); return x->writeTo (f);
}
static juce::ValueTree readTree (const juce::File& f)
{
    if (f.getSize() > 1 << 20) return {}; auto x = juce::parseXML (f); return x ? juce::ValueTree::fromXml (*x) : juce::ValueTree();
}

bool Processor::saveRack (const juce::File& f) const
{
    auto r = rackTree (true); r.setProperty ("preset", f.getFileNameWithoutExtension(), nullptr); return writeTree (r, f);
}
bool Processor::loadRack (const juce::File& f)
{
    auto r = readTree (f); if (! r.isValid() || ! r.hasType ("rack")) return false;
    r.setProperty ("preset", f.getFileNameWithoutExtension(), nullptr); return applyRack (r, true);
}

juce::ValueTree Processor::slotTree (int s) const
{
    juce::ValueTree t ("slotpreset"); if (s < 0 || s >= slots) return t;
    t.setProperty ("kind", edit.kind[s], nullptr); t.setProperty ("effect", kinds[edit.kind[s]].name, nullptr);
    for (int c = 0; c < 3; ++c) t.setProperty ("c" + juce::String (c), edit.curve[s][c].text(), nullptr);
    return t;
}
bool Processor::applySlot (int s, const juce::ValueTree& t)
{
    if (s < 0 || s >= slots || ! t.isValid() || ! t.hasType ("slotpreset")) return false;
    const int k = std::clamp ((int) t.getProperty ("kind"), 0, kindCount - 1); if (! k) return false;
    if (edit.kind[s] != k) setKind (s, k);
    edit.on[s] = true;
    for (int c = 0; c < 3; ++c) Curve::read (t.getProperty ("c" + juce::String (c)).toString(), edit.curve[s][c]);
    publish(); return true;
}
void Processor::applySlotPreset (int s, const SlotPreset& sp)
{
    if (s < 0 || s >= slots) return;
    if (edit.kind[s] != sp.kind) setKind (s, sp.kind);
    edit.on[s] = true; for (int c = 0; c < 3; ++c) edit.curve[s][c] = sp.c[(size_t) c]; publish();
}
bool Processor::saveSlot (int s, const juce::File& f) const { if (s < 0 || s >= slots || ! edit.kind[s]) return false; return writeTree (slotTree (s), f); }
bool Processor::loadSlot (int s, const juce::File& f) { return applySlot (s, readTree (f)); }

void Processor::shuffle (juce::Random& rnd)
{
    // gather the filled slots, mix them up, then put them back from the top
    struct One { int kind; bool on; std::array<Curve, 3> c; std::unique_ptr<Module> m; };
    std::vector<One> all;
    for (int s = 0; s < slots; ++s)
        if (edit.kind[s]) { One o { edit.kind[s], edit.on[s], {}, std::move (owned[s]) }; for (int c = 0; c < 3; ++c) o.c[(size_t) c] = edit.curve[s][c]; all.push_back (std::move (o)); }
    std::vector<int> order ((size_t) all.size()); for (size_t i = 0; i < order.size(); ++i) order[i] = (int) i;
    for (int tries = 0; tries < 8; ++tries)
    {
        for (int i = (int) order.size() - 1; i > 0; --i) std::swap (order[(size_t) i], order[(size_t) rnd.nextInt (i + 1)]);
        bool same = true; for (size_t i = 0; i < order.size(); ++i) same = same && order[i] == (int) i;
        if (! same || order.size() < 2) break;
    }
    for (int s = 0; s < slots; ++s)
    {
        if (s < (int) all.size())
        {
            auto& o = all[(size_t) order[(size_t) s]]; edit.kind[s] = o.kind; edit.on[s] = o.on;
            for (int c = 0; c < 3; ++c) edit.curve[s][c] = o.c[(size_t) c]; owned[s] = std::move (o.m);
        }
        else { edit.kind[s] = 0; edit.on[s] = false; for (int c = 0; c < 3; ++c) edit.curve[s][c] = Curve::line (0, 0); owned[s].reset(); }
    }
    publish();
}

void Processor::remember() { undos.push_back (rackTree (true)); if (undos.size() > 40) undos.erase (undos.begin()); }
bool Processor::undo()
{
    if (undos.empty()) return false; auto r = undos.back(); undos.pop_back(); return applyRack (r, true);
}

juce::File Processor::folder (bool slotFolder)
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Riser Rack").getChildFile (slotFolder ? "Slot presets" : "Presets");
}

void Processor::getStateInformation (juce::MemoryBlock& m)
{
    auto s = p.copyState(); s.removeChild (s.getChildWithName ("rack"), nullptr); s.appendChild (rackTree (false), nullptr);
    if (auto x = s.createXml()) copyXmlToBinary (*x, m);
}

void Processor::setStateInformation (const void* d, int n)
{
    auto x = getXmlFromBinary (d, n); if (! x) return; auto s = juce::ValueTree::fromXml (*x);
    if (! s.isValid() || ! s.hasType (p.state.getType())) return;
    auto r = s.getChildWithName ("rack"); s.removeChild (r, nullptr); p.replaceState (s);
    applyRack (r, false);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
