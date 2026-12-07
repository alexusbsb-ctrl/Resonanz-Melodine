#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp/Voice.h"
#include "dsp/Bellows.h"
#include "dsp/BodyResonator.h"
#include "dsp/SafetyLimiter.h"

class ResonanzSanfonaProcessor : public juce::AudioProcessor {
public:
    ResonanzSanfonaProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override { keyboardState.allNotesOff (0); }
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
    juce::MidiKeyboardState keyboardState; // teclado da tela + teclado do computador
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleMidi (const juce::MidiMessage&);
    static constexpr int kVoices = 16;
    rs::Voice voices[kVoices];
    rs::Bellows bellows; rs::BodyResonator body; rs::SafetyLimiter limiter;
    float midiExpr = 1.0f, midiBreath = 1.0f, modWheel = 0.0f, sr = 44100;
    juce::SmoothedValue<float> volume;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzSanfonaProcessor)
};
