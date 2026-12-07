#pragma once
#include "PluginProcessor.h"
class ResonanzSanfonaEditor : public juce::AudioProcessorEditor
{
public:
    explicit ResonanzSanfonaEditor (ResonanzSanfonaProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    static constexpr int N = 9;
    juce::Slider knobs[N]; juce::Label labels[N];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att[N];
};
