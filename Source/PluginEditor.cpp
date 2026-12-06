#include "PluginEditor.h"

void FaderLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                  juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = x + w * 0.5f;
    g.setColour (juce::Colour (0xff0b0b0d));
    g.fillRoundedRectangle (cx - 3.0f, (float) y, 6.0f, (float) h, 3.0f);
    g.setColour (juce::Colour (0xff3a3a40));
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = y + h * i / 10.0f;
        g.drawLine (cx - 22.0f, ty, cx - 12.0f, ty, i % 5 == 0 ? 2.0f : 1.0f);
        g.drawLine (cx + 12.0f, ty, cx + 22.0f, ty, i % 5 == 0 ? 2.0f : 1.0f);
    }
    const juce::Rectangle<float> cap (cx - 20.0f, pos - 26.0f, 40.0f, 52.0f);
    juce::ColourGradient grad (juce::Colour (0xffd8d8dc), cap.getX(), cap.getY(),
                               juce::Colour (0xff6c6c72), cap.getX(), cap.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (cap, 4.0f);
    g.setColour (juce::Colour (0xffff7a1a));
    g.fillRect (cap.getX() + 3.0f, pos - 1.5f, cap.getWidth() - 6.0f, 3.0f);
}

ResonanzAudioProcessorEditor::ResonanzAudioProcessorEditor (ResonanzAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    fader.setSliderStyle (juce::Slider::LinearVertical);
    fader.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 22);
    fader.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    fader.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffff7a1a));
    fader.setLookAndFeel (&look);
    fader.setDoubleClickReturnValue (true, 30.0);
    addAndMakeVisible (fader);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, "amount", fader);
    setSize (220, 420);
    startTimerHz (30);
}
ResonanzAudioProcessorEditor::~ResonanzAudioProcessorEditor() { fader.setLookAndFeel (nullptr); }

void ResonanzAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1c1c20));
    g.setColour (juce::Colour (0xffeeeeee));
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("RESONANZ", 0, 12, getWidth(), 22, juce::Justification::centred);
    g.setColour (juce::Colour (0xff9a9aa2));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("DE-ESSER II", 0, 34, getWidth(), 16, juce::Justification::centred);

    // gain-reduction meter
    auto m = juce::Rectangle<float> ((float) getWidth() - 34.0f, 70.0f, 10.0f, 280.0f);
    g.setColour (juce::Colour (0xff0b0b0d)); g.fillRect (m);
    const float frac = juce::jlimit (0.0f, 1.0f, -grDisplay / 18.0f);
    g.setColour (juce::Colour (0xffff7a1a));
    g.fillRect (m.withHeight (m.getHeight() * frac));
    g.setColour (juce::Colour (0xff9a9aa2));
    g.setFont (juce::FontOptions (10.0f));
    g.drawText ("GR", (int) m.getX() - 6, 354, 22, 12, juce::Justification::centred);
}

void ResonanzAudioProcessorEditor::resized() { fader.setBounds (40, 60, 120, 330); }

void ResonanzAudioProcessorEditor::timerCallback()
{
    const float gr = proc.gainReductionDb.load();
    grDisplay = gr < grDisplay ? gr : grDisplay + (gr - grDisplay) * 0.15f;
    repaint();
}
