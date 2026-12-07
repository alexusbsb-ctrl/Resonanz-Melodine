#pragma once
#include "PluginProcessor.h"

class ResonanzSanfonaEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit ResonanzSanfonaEditor (ResonanzSanfonaProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<SA> a; };
    ResonanzSanfonaProcessor& proc;
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ComboBox reg; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> regA;
    juce::ToggleButton lim { "Limiter" }; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limA;
    juce::MidiKeyboardComponent keyboard;
    juce::TextButton octDown { "- Oitava" }, octUp { "Oitava +" };
    juce::Label octLabel;
    int baseOctave = 5;
    void setOctave (int);
    void timerCallback() override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzSanfonaEditor)
};
