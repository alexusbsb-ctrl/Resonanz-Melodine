#pragma once
#include <JuceHeader.h>
#include "ReedModel.h"

struct SanfonaVoice
{
    int note = -1; bool active = false, releasing = false;
    double env = 0, vel = 0;
    FreeReed reeds[3]; // registro: 8' central, 8' desafinado (musette), 16' (fagote)
    void start (int n, float v, double sr, float detuneCents)
    {
        note = n; vel = v; active = true; releasing = false;
        double f = 440.0 * std::pow (2.0, (n - 69) / 12.0);
        reeds[0].setFreq (f, sr);
        reeds[1].setFreq (f * std::pow (2.0, detuneCents / 1200.0), sr);
        reeds[2].setFreq (f * 0.5, sr);
        for (auto& r : reeds) { r.reset(); r.x = 1e-6; }
    }
};

class ResonanzSanfonaProcessor : public juce::AudioProcessor
{
public:
    ResonanzSanfonaProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz Sanfona"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Forró"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handleMidi (const juce::MidiMessage&);
    static constexpr int kVoices = 16;
    SanfonaVoice voices[kVoices];
    double sr = 48000, bellows = 0, bellowsTarget = 0.7, noiseLp = 0;
    float expr = 1.0f;
    Biquad body[4], tone[2];
    juce::Random rng;
};
