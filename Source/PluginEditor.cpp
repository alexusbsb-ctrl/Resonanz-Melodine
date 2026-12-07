#include "PluginEditor.h"
static const char* ids[] = { "bellows","musette","reg16","reg8","reg8m","reg4","tone","tremolo","attack","release","gain","ceiling" };

ResonanzSanfonaEditor::ResonanzSanfonaEditor (ResonanzSanfonaProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    for (auto id : ids)
    {
        auto* s = sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
        s->setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffc8102e));
        addAndMakeVisible (s);
        atts.add (new juce::AudioProcessorValueTreeState::SliderAttachment (p.apvts, id, *s));
        auto* l = labels.add (new juce::Label ({}, p.apvts.getParameter (id)->getName (32)));
        l->setJustificationType (juce::Justification::centred);
        l->setFont (juce::FontOptions (12.0f));
        addAndMakeVisible (l);
    }
    keyboard.setAvailableRange (36, 96);
    keyboard.setKeyPressBaseOctave (5); // teclas A W S E D F T G Y H U J K do teclado do PC
    keyboard.setWantsKeyboardFocus (true);
    addAndMakeVisible (keyboard);
    setSize (900, 420);
    startTimerHz (20);
    juce::MessageManager::callAsync ([this] { keyboard.grabKeyboardFocus(); });
}

void ResonanzSanfonaEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1410));
    g.setColour (juce::Colour (0xffe9c46a));
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("RESONANZ SANFONA", 20, 12, 500, 36, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (12.0f));
    g.setColour (juce::Colours::lightgrey);
    g.drawText ("Physical Modeling - Palhetas Livres", 20, 40, 400, 16, juce::Justification::centredLeft);
    const float gr = proc.gainReductionDb.load();
    g.drawText ("Limiter GR: " + juce::String (gr, 1) + " dB", getWidth() - 220, 20, 200, 20, juce::Justification::centredRight);
}

void ResonanzSanfonaEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    r.removeFromTop (54);
    keyboard.setBounds (r.removeFromBottom (110));
    const int cols = 6, w = r.getWidth() / cols, h = r.getHeight() / 2;
    for (int i = 0; i < sliders.size(); ++i)
    {
        juce::Rectangle<int> cell (r.getX() + (i % cols) * w, r.getY() + (i / cols) * h, w, h);
        labels[i]->setBounds (cell.removeFromTop (18));
        sliders[i]->setBounds (cell.reduced (6));
    }
}
