#pragma once
#include "PluginProcessor.h"

class ResonanzMelodineEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ResonanzMelodineEditor (ResonanzMelodineProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint (0, 0, getWidth(), 70); }
    ResonanzMelodineProcessor& proc;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    juce::OwnedArray<juce::Slider> sliders; juce::OwnedArray<juce::Label> labels; juce::OwnedArray<SA> sAtt;
    juce::ComboBox keyBox, scaleBox; std::unique_ptr<CA> keyAtt, scaleAtt;
};
