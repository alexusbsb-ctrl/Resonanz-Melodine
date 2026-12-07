#include "PluginEditor.h"

ResonanzSanfonaEditor::ResonanzSanfonaEditor (ResonanzSanfonaProcessor& p) : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard) {
    const char* ids[]   = { "bellows", "detune", "air", "body", "attack", "release", "volume", "ceiling" };
    const char* names[] = { "Fole", "Musette", "Ar", "Corpo", "Ataque", "Release", "Volume", "Teto" };
    for (int i = 0; i < 8; ++i) {
        auto k = std::make_unique<Knob>();
        k->s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        k->s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        k->s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffc8a24a));
        k->l.setText (names[i], juce::dontSendNotification);
        k->l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (k->s); addAndMakeVisible (k->l);
        k->a = std::make_unique<SA> (proc.apvts, ids[i], k->s);
        knobs.push_back (std::move (k));
    }
    reg.addItemList ({ "Bandoneon", "Master", "Musette", "Clarinete", "Piccolo" }, 1);
    addAndMakeVisible (reg); addAndMakeVisible (lim);
    regA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "register", reg);
    limA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "limiter", lim);
    // Teclado tocavel: mouse, teclado do computador (A..L / W..P, Z/X oitava) e MIDI externo
    keyboard.setAvailableRange (21, 108);
    keyboard.setLowestVisibleKey (48);
    keyboard.setKeyWidth (22.0f);
    keyboard.setVelocity (0.8f, true);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour (0xffc8a24a));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour (0x55c8a24a));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff1a0709));
    keyboard.setWantsKeyboardFocus (true);
    addAndMakeVisible (keyboard);
    octLabel.setJustificationType (juce::Justification::centred);
    octLabel.setColour (juce::Label::textColourId, juce::Colour (0xffc8a24a));
    octDown.setWantsKeyboardFocus (false); octUp.setWantsKeyboardFocus (false);
    octDown.onClick = [this] { setOctave (baseOctave - 1); keyboard.grabKeyboardFocus(); };
    octUp.onClick   = [this] { setOctave (baseOctave + 1); keyboard.grabKeyboardFocus(); };
    addAndMakeVisible (octDown); addAndMakeVisible (octUp); addAndMakeVisible (octLabel);
    setOctave (baseOctave);
    setWantsKeyboardFocus (true);
    setSize (720, 470);
    startTimer (400); // alguns hosts so permitem foco depois que a janela abre
}

void ResonanzSanfonaEditor::setOctave (int o) {
    baseOctave = juce::jlimit (1, 8, o);
    keyboard.setKeyPressBaseOctave (baseOctave);
    keyboard.setLowestVisibleKey (juce::jlimit (21, 72, baseOctave * 12 - 12));
    octLabel.setText ("Oitava: C" + juce::String (baseOctave - 1), juce::dontSendNotification);
}

void ResonanzSanfonaEditor::timerCallback() {
    stopTimer();
    if (isShowing()) keyboard.grabKeyboardFocus();
}

void ResonanzSanfonaEditor::mouseDown (const juce::MouseEvent&) { keyboard.grabKeyboardFocus(); }

bool ResonanzSanfonaEditor::keyPressed (const juce::KeyPress& k) {
    auto c = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    if (c == 'z') { setOctave (baseOctave - 1); return true; }
    if (c == 'x') { setOctave (baseOctave + 1); return true; }
    return false;
}

void ResonanzSanfonaEditor::paint (juce::Graphics& g) {
    g.fillAll (juce::Colour (0xff2a0f12));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6b1a22), 0, 0, juce::Colour (0xff1a0709), 0, (float) getHeight(), false));
    g.fillRect (getLocalBounds());
    g.setColour (juce::Colour (0xffc8a24a));
    for (int x = 20; x < getWidth() - 20; x += 14) g.drawLine ((float) x, 70.f, (float) x + 7, 82.f, 1.0f); // pregas do fole
    g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    g.drawText ("Resonanz Sanfona", 20, 14, 400, 40, juce::Justification::left);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("Physical Modeling Accordion  -  v1.2 (som corrigido)", 20, 44, 400, 20, juce::Justification::left);
}

void ResonanzSanfonaEditor::resized() {
    octDown.setBounds (20, 352, 90, 24);
    octLabel.setBounds (115, 352, 110, 24);
    octUp.setBounds (230, 352, 90, 24);
    keyboard.setBounds (20, 382, getWidth() - 40, 76);
    reg.setBounds (getWidth() - 220, 20, 120, 26);
    lim.setBounds (getWidth() - 90, 20, 80, 26);
    int w = (getWidth() - 40) / 4, h = 120;
    for (int i = 0; i < (int) knobs.size(); ++i) {
        int x = 20 + (i % 4) * w, y = 95 + (i / 4) * (h + 5);
        knobs[(size_t) i]->l.setBounds (x, y, w, 18);
        knobs[(size_t) i]->s.setBounds (x, y + 18, w, h - 18);
    }
}
