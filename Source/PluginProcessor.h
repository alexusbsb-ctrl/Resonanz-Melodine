#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ResonatorModel.h"

class ResonanzAudioProcessor : public juce::AudioProcessor
{
public:
    ResonanzAudioProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz DeEsser II"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> gainReductionDb { 0.0f };

private:
    static constexpr int maxCh = 8;
    double sr = 44100.0;
    MembraneResonator detector[maxCh], detectorHi[maxCh], band[maxCh], bandHi[maxCh];
    double env[maxCh] {}, envHi[maxCh] {}, grSmooth = 1.0, limGain = 1.0;
    double atkCoef = 0, relCoef = 0, limRel = 0;
    juce::SmoothedValue<float> amountSm;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzAudioProcessor)
};
