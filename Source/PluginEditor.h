#pragma once
#include "PluginProcessor.h"
class ResonanzSanfonaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ResonanzSanfonaEditor (ResonanzSanfonaProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint (0, 0, getWidth(), 60); }
    ResonanzSanfonaProcessor& proc;
    juce::MidiKeyboardComponent keyboard;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> atts;
};
