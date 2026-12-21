#pragma once
#include <JuceHeader.h>
#include "Engine.h"

class MelodyProcessor final : public juce::AudioProcessor {
public:
    MelodyProcessor();
    const juce::String getName() const override { return "Melody Forge"; }
    void prepareToPlay(double rate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    void update(mf::Settings);
    mf::Settings settings();
    mf::Pattern pattern();
    bool writeMidi(const juce::File&);
private:
    juce::CriticalSection guard;
    mf::Settings current;
    mf::Pattern generated, playing;
    unsigned revision = 0, audioRevision = 0;
    std::array<bool, 128> active{};
    double sampleRateHz = 44100, expectedPpq = 0;
    bool wasPlaying = false;
    void stopNotes(juce::MidiBuffer&);
};
