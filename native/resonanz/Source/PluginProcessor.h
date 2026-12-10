#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <signalsmith-stretch/signalsmith-stretch.h>
#include "Pitch.h"
#include "VocalTract.h"
#include <atomic>
#include <vector>

class ResonanzProcessor final : public juce::AudioProcessor {
public:
    ResonanzProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz Melodine"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.3; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> detectedHz {0}, correctionCents {0}, reductionDb {0};
    std::atomic<unsigned int> faultCount {0};
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeParameters();
    void render(juce::AudioBuffer<float>&, bool bypassed);
    float value(const char*) const noexcept;
    float delayed(int channel, float input) noexcept;
    resonanz::PitchDetector detector;
    resonanz::VocalTract tract;
    resonanz::SafetyOutput safety;
    signalsmith::stretch::SignalsmithStretch<float> stretch;
    juce::AudioBuffer<float> scratchIn, scratchOut;
    std::array<std::vector<float>, 2> dryDelay;
    int delayPosition = 0, latency = 0;
    double rate = 48000;
    float semitones = 0, wetMix = 1;
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzProcessor)
};
