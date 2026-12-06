#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class FaderLook : public juce::LookAndFeel_V4
{
public:
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float, float,
                           juce::Slider::SliderStyle, juce::Slider&) override;
};

class ResonanzAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ResonanzAudioProcessorEditor (ResonanzAudioProcessor&);
    ~ResonanzAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    ResonanzAudioProcessor& proc;
    FaderLook look;
    juce::Slider fader;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    float grDisplay = 0.0f;
};
