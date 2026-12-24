#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Presets.h"

class Processor : public juce::AudioProcessor, private juce::Timer
{
public:
    Processor();
    void prepareToPlay (double sr, int block) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Riser Rack"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState p;
    // the rack as the window sees it. Change it, then call publish()
    rr::Rack edit; juce::String presetName = "Schranz tension";
    void setKind (int slot, int kind);
    void move (int slot, int by);
    void loadPreset (int i);
    void publish();
    // whole-rack presets: the slots, their curves and the three switches. Saved as small text files
    juce::ValueTree rackTree (bool withSwitches) const;
    bool applyRack (const juce::ValueTree&, bool withSwitches);
    bool saveRack (const juce::File&) const;
    bool loadRack (const juce::File&);
    // one slot's presets: its effect and its three curves
    juce::ValueTree slotTree (int slot) const;
    bool applySlot (int slot, const juce::ValueTree&);
    void applySlotPreset (int slot, const rr::SlotPreset&);
    bool saveSlot (int slot, const juce::File&) const;
    bool loadSlot (int slot, const juce::File&);
    // a new random order for the effects in the chain. Empty slots stay at the bottom
    void shuffle (juce::Random&);
    // undo: call remember() before a change
    void remember();
    bool undo();
    bool canUndo() const { return ! undos.empty(); }
    static juce::File folder (bool slots);       // Documents/Riser Rack/Presets or Slot presets
    static constexpr const char* rackExt = ".riserrack";
    static constexpr const char* slotExt = ".riserslot";
    float tension() const { return p.getRawParameterValue ("tension")->load(); }
    int engineState() const { return engine.state(); }
    double bpm() const { return bpmNow.load(); }

private:
    void timerCallback() override;
    rr::Engine engine; double sr = 48000; int block = 512; std::atomic<double> bpmNow { 150 }; double ownPpq = 0;
    std::unique_ptr<rr::Module> owned[rr::slots];
    std::vector<std::pair<juce::uint32, std::unique_ptr<rr::Module>>> retired;     // kept a moment, in case the audio is still using them
    std::vector<juce::ValueTree> undos;
    rr::Rack pending; std::atomic<bool> fresh { false }; juce::SpinLock lock;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
