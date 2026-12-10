#include "PluginEditor.h"

namespace {
const auto background = juce::Colour::fromRGB(19, 23, 25);
const auto surface = juce::Colour::fromRGB(29, 35, 37);
const auto ink = juce::Colour::fromRGB(231, 239, 236);
const auto muted = juce::Colour::fromRGB(143, 160, 155);
const auto mint = juce::Colour::fromRGB(130, 232, 183);
}
ResonanzEditor::ResonanzEditor(ResonanzProcessor& p) : AudioProcessorEditor(p), processor(p) {
    look.setColour(juce::Slider::rotarySliderFillColourId, mint);
    look.setColour(juce::Slider::rotarySliderOutlineColourId, surface.brighter(0.15f));
    look.setColour(juce::Slider::thumbColourId, ink);
    look.setColour(juce::Slider::textBoxTextColourId, ink);
    look.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    look.setColour(juce::ComboBox::backgroundColourId, surface);
    look.setColour(juce::ComboBox::textColourId, ink);
    look.setColour(juce::ToggleButton::textColourId, ink);
    look.setColour(juce::ToggleButton::tickColourId, mint);
    setLookAndFeel(&look);
    const std::array<const char*, 7> ids {"amount", "retune", "formant", "model", "length", "mix", "ceiling"};
    const std::array<const char*, 7> names {"CORRECAO %", "RESPOSTA ms", "FORMANTES st", "MODELO FISICO %", "TRATO cm", "MIX %", "TETO dBFS"};
    for (size_t i = 0; i < sliders.size(); ++i) {
        auto& s = sliders[i]; s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 84, 22); s.setNumDecimalPlacesToDisplay(i == 2 || i == 6 ? 1 : 0);
        addAndMakeVisible(s);
        labels[i].setText(names[i], juce::dontSendNotification); labels[i].setColour(juce::Label::textColourId, muted);
        labels[i].setJustificationType(juce::Justification::centred); addAndMakeVisible(labels[i]);
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, ids[i], s);
    }
    root.addItemList(juce::StringArray{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 1);
    scale.addItemList(juce::StringArray{"Cromatica", "Maior", "Menor natural"}, 1);
    for (auto* c : {&root, &scale}) addAndMakeVisible(*c);
    addAndMakeVisible(preserve); addAndMakeVisible(bypass);
    rootAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters, "root", root);
    scaleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters, "scale", scale);
    preserveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters, "preserve", preserve);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters, "bypass", bypass);
    setSize(900, 520); startTimerHz(20);
}
void ResonanzEditor::resized() {
    root.setBounds(28, 95, 85, 32); scale.setBounds(125, 95, 170, 32);
    preserve.setBounds(330, 95, 220, 32); bypass.setBounds(665, 95, 200, 32);
    for (size_t i = 0; i < sliders.size(); ++i) {
        int x = 20 + static_cast<int>(i) * 123;
        labels[i].setBounds(x, 325, 123, 25); sliders[i].setBounds(x, 352, 123, 120);
    }
}
void ResonanzEditor::paint(juce::Graphics& g) {
    g.fillAll(background); g.setColour(ink); g.setFont(juce::FontOptions(29.0f));
    g.drawText("Resonanz", 28, 20, 200, 40, juce::Justification::centredLeft);
    g.setColour(mint); g.drawText("Melodine", 186, 20, 210, 40, juce::Justification::centredLeft);
    g.setColour(muted); g.setFont(juce::FontOptions(12.0f));
    g.drawText("VST3 / REALTIME VOCAL TUNER", 580, 28, 290, 28, juce::Justification::centredRight);
    g.setColour(surface); g.fillRoundedRectangle(28, 150, 844, 152, 6);
    for (int i = 0; i < 13; ++i) { g.setColour(muted.withAlpha(0.12f)); g.drawVerticalLine(48 + i * 67, 170, 282); }
    float hz = processor.detectedHz.load();
    juce::String note = "--";
    if (hz > 0) note = juce::MidiMessage::getMidiNoteName(static_cast<int>(std::round(69 + 12 * std::log2(hz / 440))), true, true, 3);
    g.setColour(mint); g.setFont(juce::FontOptions(52.0f)); g.drawText(note, 50, 175, 175, 65, juce::Justification::centredLeft);
    g.setColour(ink); g.setFont(juce::FontOptions(24.0f));
    g.drawText(juce::String(hz, 1) + " Hz", 250, 190, 220, 45, juce::Justification::centredLeft);
    g.drawText(juce::String(processor.correctionCents.load(), 1) + " cents", 480, 190, 220, 45, juce::Justification::centredLeft);
    g.setColour(muted); g.setFont(juce::FontOptions(12.0f));
    g.drawText("DETECTADO", 50, 255, 180, 22, juce::Justification::centredLeft);
    g.drawText("FREQUENCIA", 250, 255, 180, 22, juce::Justification::centredLeft);
    g.drawText("CORRECAO", 480, 255, 180, 22, juce::Justification::centredLeft);
    g.setColour(mint); g.drawText("SAFETY ON", 730, 192, 120, 30, juce::Justification::centred);
    g.setColour(muted); g.drawText("GR " + juce::String(processor.reductionDb.load(), 1) + " dB", 730, 230, 120, 24, juce::Justification::centred);
    g.drawText("MODELO MODAL DO TRATO VOCAL", 28, 486, 380, 20, juce::Justification::centredLeft);
    g.drawText("NaN / DENORMAL GUARD  |  " + juce::String(processor.getLatencySamples()) + " samples", 460, 486, 410, 20, juce::Justification::centredRight);
}
