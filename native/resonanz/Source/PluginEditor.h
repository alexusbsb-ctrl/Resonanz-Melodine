#pragma once
#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

class ResonanzEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit ResonanzEditor(ResonanzProcessor&);
    ~ResonanzEditor() override { stopTimer(); setLookAndFeel(nullptr); }
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(); }
    ResonanzProcessor& processor;
    juce::LookAndFeel_V4 look;
    std::array<juce::Slider, 7> sliders;
    std::array<juce::Label, 7> labels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 7> attachments;
    juce::ComboBox root, scale;
    juce::ToggleButton preserve {"Preservar formantes"}, bypass {"Bypass protegido"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rootAttachment, scaleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> preserveAttachment, bypassAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzEditor)
};
