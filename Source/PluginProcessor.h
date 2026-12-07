#pragma once
#include "JuceHeader.h"
#include "ReedModel.h"

class SanfonaVoice : public juce::SynthesiserVoice
{
public:
    explicit SanfonaVoice (juce::AudioProcessorValueTreeState& s) : apvts (s) {}
    bool canPlaySound (juce::SynthesiserSound*) override { return true; }
    void startNote (int note, float vel, juce::SynthesiserSound*, int) override;
    void stopNote (float, bool allowTail) override;
    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}
    void renderNextBlock (juce::AudioBuffer<float>&, int start, int num) override;
private:
    juce::AudioProcessorValueTreeState& apvts;
    FreeReed reeds[4]; // 16' (bandoneon), 8' central, 8' musette+, 4' piccolo
    juce::ADSR env;
    float velocity = 0;
    double chamberZ1 = 0, chamberZ2 = 0, b0 = 0, a1 = 0, a2 = 0;
};

struct SanfonaSound : juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

class ResonanzSanfonaProcessor : public juce::AudioProcessor
{
public:
    ResonanzSanfonaProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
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
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    std::atomic<float> gainReductionDb { 0 };
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::Synthesiser synth;
    float dcX[2] {}, dcY[2] {}, limGain = 1.0f;
    double sr = 44100;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzSanfonaProcessor)
};
