#include "PluginEditor.h"

static const char* kIds[]   { "correction","speed","shift","resonance","decay","bright","stiff","mix","output","ceiling" };
static const char* kNames[] { "Correction","Speed","Shift","Resonance","Decay","Bright","Stiffness","Mix","Output","Ceiling" };

ResonanzMelodineEditor::ResonanzMelodineEditor (ResonanzMelodineProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    for (int i = 0; i < 10; ++i)
    {
        auto* s = sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        s->setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffe8a33d));
        addAndMakeVisible (s);
        sAtt.add (new SA (p.apvts, kIds[i], *s));
        auto* l = labels.add (new juce::Label ({}, kNames[i]));
        l->setJustificationType (juce::Justification::centred); addAndMakeVisible (l);
    }
    keyBox.addItemList ({ "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }, 1);
    scaleBox.addItemList ({ "Chromatic","Major","Minor","Pentatonic" }, 1);
    addAndMakeVisible (keyBox); addAndMakeVisible (scaleBox);
    keyAtt = std::make_unique<CA> (p.apvts, "key", keyBox);
    scaleAtt = std::make_unique<CA> (p.apvts, "scale", scaleBox);
    setSize (760, 380); startTimerHz (20);
}

void ResonanzMelodineEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff16181d));
    g.setColour (juce::Colour (0xffe8a33d)); g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("RESONANZ MELODINE", 20, 12, 400, 30, juce::Justification::left);
    g.setColour (juce::Colours::lightgrey); g.setFont (juce::FontOptions (14.0f));
    auto hz = proc.detectedHz.load();
    g.drawText (hz > 0 ? juce::String (hz, 1) + " Hz" : "-- Hz", 20, 42, 200, 20, juce::Justification::left);
    g.drawText ("GR " + juce::String (proc.gainReductionDb.load(), 1) + " dB", 200, 42, 200, 20, juce::Justification::left);
}

void ResonanzMelodineEditor::resized()
{
    keyBox.setBounds (getWidth() - 260, 18, 110, 26);
    scaleBox.setBounds (getWidth() - 140, 18, 120, 26);
    const int w = (getWidth() - 40) / 5;
    for (int i = 0; i < 10; ++i)
    {
        int x = 20 + (i % 5) * w, y = 80 + (i / 5) * 150;
        labels[i]->setBounds (x, y, w, 20);
        sliders[i]->setBounds (x + 10, y + 20, w - 20, 120);
    }
}
