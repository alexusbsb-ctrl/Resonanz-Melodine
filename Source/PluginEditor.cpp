#include "PluginEditor.h"

static const char* names[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
static const juce::Colour bg(0xff12101a), accent(0xffff7a3d), on(0xff3dd6c6), off(0xff3a3546);

juce::Point<float> NoteCircle::notePos(int i, juce::Rectangle<float> b) const {
    float r = juce::jmin(b.getWidth(), b.getHeight()) * 0.38f;
    float a = juce::MathConstants<float>::twoPi * (float) i / 12.f - juce::MathConstants<float>::halfPi;
    return b.getCentre() + juce::Point<float>(std::cos(a), std::sin(a)) * r;
}

void NoteCircle::paint(juce::Graphics& g) {
    auto b = getLocalBounds().toFloat();
    float R = juce::jmin(b.getWidth(), b.getHeight()) * 0.46f;
    g.setColour(off.withAlpha(0.4f)); g.drawEllipse(juce::Rectangle<float>(R * 2, R * 2).withCentre(b.getCentre()), 2.f);
    float det = proc.detectedHz.load(), tgt = proc.targetHz.load();
    int tgtNote = tgt > 0 && det > 0 ? ((int) std::round(69 + 12 * std::log2(tgt / 440.f)) % 12 + 12) % 12 : -1;
    for (int i = 0; i < 12; ++i) {
        auto p = notePos(i, b);
        bool enabled = proc.apvts.getRawParameterValue(ResonanzMelodineProcessor::noteParamId(i))->load() > 0.5f;
        auto c = juce::Rectangle<float>(44, 44).withCentre(p);
        g.setColour(i == tgtNote ? accent : (enabled ? on.withAlpha(0.85f) : off));
        g.fillEllipse(c);
        g.setColour(enabled ? juce::Colours::black : juce::Colours::grey);
        g.setFont(juce::FontOptions(15.f, juce::Font::bold));
        g.drawText(names[i], c, juce::Justification::centred);
    }
    if (det > 0) { // ponteiro da nota cantada (contínuo, com cents)
        float midi = 69.f + 12.f * std::log2(det / 440.f);
        float a = juce::MathConstants<float>::twoPi * std::fmod(midi + 120.f, 12.f) / 12.f - juce::MathConstants<float>::halfPi;
        auto c = b.getCentre();
        g.setColour(juce::Colours::white);
        g.drawLine({ c, c + juce::Point<float>(std::cos(a), std::sin(a)) * R * 0.62f }, 3.f);
        int cents = (int) std::round((midi - std::round(midi)) * 100.f);
        g.setFont(juce::FontOptions(22.f, juce::Font::bold));
        g.drawText(juce::String(names[((int) std::round(midi) % 12 + 12) % 12]) + " " + (cents >= 0 ? "+" : "") + juce::String(cents) + "c",
                   juce::Rectangle<float>(140, 30).withCentre(c + juce::Point<float>(0, 30)), juce::Justification::centred);
    }
    g.setColour(on); g.fillEllipse(juce::Rectangle<float>(10, 10).withCentre(b.getCentre()));
}

void NoteCircle::mouseDown(const juce::MouseEvent& e) {
    auto b = getLocalBounds().toFloat();
    for (int i = 0; i < 12; ++i)
        if (notePos(i, b).getDistanceFrom(e.position) < 24.f) {
            if (auto* p = proc.apvts.getParameter(ResonanzMelodineProcessor::noteParamId(i))) {
                p->beginChangeGesture(); p->setValueNotifyingHost(p->getValue() > 0.5f ? 0.f : 1.f); p->endChangeGesture();
            }
            repaint(); return;
        }
}

ResonanzMelodineEditor::ResonanzMelodineEditor(ResonanzMelodineProcessor& p)
    : AudioProcessorEditor(&p), proc(p), circle(p) {
    addAndMakeVisible(circle);
    const char* ids[7] = { "speed","amount","resonance","decay","damping","mix","ceiling" };
    const char* labels[7] = { "Speed","Amount","Resonance","Decay","Damping","Mix","Ceiling" };
    for (int i = 0; i < 7; ++i) {
        auto& k = knobs[(size_t) i];
        k.s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        k.s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
        k.s.setColour(juce::Slider::rotarySliderFillColourId, i >= 2 && i <= 4 ? accent : on);
        k.l.setText(labels[i], juce::dontSendNotification); k.l.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(k.s); addAndMakeVisible(k.l);
        k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, ids[i], k.s);
    }
    addAndMakeVisible(clipBtn);
    clipAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, "clip", clipBtn);
    setSize(720, 520); startTimerHz(30);
}

void ResonanzMelodineEditor::paint(juce::Graphics& g) {
    g.fillAll(bg);
    g.setColour(accent); g.setFont(juce::FontOptions(26.f, juce::Font::bold));
    g.drawText("RESONANZ MELODINE", 20, 10, 400, 34, juce::Justification::left);
    g.setColour(juce::Colours::grey); g.setFont(juce::FontOptions(13.f));
    g.drawText("Clique nas notas para remove-las da escala", 20, 40, 400, 18, juce::Justification::left);
    g.drawText("GR: " + juce::String(proc.gainReductionDb.load(), 1) + " dB", getWidth() - 160, getHeight() - 28, 140, 20, juce::Justification::right);
}

void ResonanzMelodineEditor::resized() {
    circle.setBounds(20, 64, 400, 420);
    int x = 440, y = 70;
    for (int i = 0; i < 7; ++i) {
        auto& k = knobs[(size_t) i];
        int cx = x + (i % 2) * 130, cy = y + (i / 2) * 105;
        k.l.setBounds(cx, cy, 110, 16); k.s.setBounds(cx, cy + 16, 110, 84);
    }
    clipBtn.setBounds(x + 130, y + 3 * 105 + 30, 110, 24);
}
