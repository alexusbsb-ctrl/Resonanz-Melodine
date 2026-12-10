#pragma once
#include "JuceHeader.h"
#include "DSP.h"

class ResonanzMelodineProcessor : public juce::AudioProcessor
{
public:
    ResonanzMelodineProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz Melodine"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> detectedHz { 0.0f }, gainReductionDb { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float quantize (float hz, int key, int scale) const;

    static constexpr int kModes = 4;
    rm::PitchDetector detector;
    rm::PitchShifter shifter[2];
    rm::Waveguide guides[2][kModes];
    rm::SafetyLimiter limiter[2];
    juce::SmoothedValue<float> ratioSm { 1.0f }, targetHzSm { 220.0f };
    double sr = 44100.0;
};
