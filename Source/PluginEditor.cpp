#include "PluginEditor.h"
static const char* ids[] = { "bellows","musette","reed8","reed8b","reed16","body","air","bright","gain" };
static const char* names[] = { "Fole","Musette","8'","8' Trem","16'","Corpo","Ar","Brilho","Volume" };

ResonanzSanfonaEditor::ResonanzSanfonaEditor (ResonanzSanfonaProcessor& p) : AudioProcessorEditor (p)
{
    for (int i = 0; i < N; ++i)
    {
        knobs[i].setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knobs[i].setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
        knobs[i].setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffd4a24c));
        addAndMakeVisible (knobs[i]);
        labels[i].setText (names[i], juce::dontSendNotification);
        labels[i].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (labels[i]);
        att[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, ids[i], knobs[i]);
    }
    setSize (760, 260);
}
void ResonanzSanfonaEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff5a1414));
    g.setColour (juce::Colour (0xffd4a24c));
    g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)));
    g.drawText ("RESONANZ SANFONA", 20, 10, getWidth() - 40, 40, juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText ("Physical Modeling Free-Reed  |  CC1/CC11 = Fole", 20, 10, getWidth() - 40, 40, juce::Justification::centredRight);
    for (int x = 0; x < getWidth(); x += 24) g.drawLine ((float) x, 60.f, (float) x + 12, 70.f, 1.0f);
}
void ResonanzSanfonaEditor::resized()
{
    int w = (getWidth() - 40) / N;
    for (int i = 0; i < N; ++i)
    {
        labels[i].setBounds (20 + i * w, 90, w, 20);
        knobs[i].setBounds (20 + i * w, 110, w, 110);
    }
}
