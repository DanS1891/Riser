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
    float tension() const { return p.getRawParameterValue ("tension")->load(); }
    int engineState() const { return engine.state(); }
    double bpm() const { return bpmNow.load(); }

private:
    void timerCallback() override;
    rr::Engine engine; double sr = 48000; int block = 512; std::atomic<double> bpmNow { 150 }; double ownPpq = 0;
    std::unique_ptr<rr::Module> owned[rr::slots];
    std::vector<std::pair<juce::uint32, std::unique_ptr<rr::Module>>> retired;     // kept a moment, in case the audio is still using them
    rr::Rack pending; std::atomic<bool> fresh { false }; juce::SpinLock lock;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
