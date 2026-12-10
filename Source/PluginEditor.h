#pragma once
#include "PluginProcessor.h"

// Círculo de notas estilo Graillon: clique numa nota para ativá-la/removê-la da escala
class NoteCircle : public juce::Component {
public:
    explicit NoteCircle(ResonanzMelodineProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
private:
    juce::Point<float> notePos(int i, juce::Rectangle<float> b) const;
    ResonanzMelodineProcessor& proc;
};

class ResonanzMelodineEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit ResonanzMelodineEditor(ResonanzMelodineProcessor&);
    ~ResonanzMelodineEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { circle.repaint(); repaint(0, getHeight() - 30, getWidth(), 30); }
    ResonanzMelodineProcessor& proc;
    NoteCircle circle;
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; };
    std::array<Knob, 7> knobs;
    juce::ToggleButton clipBtn { "Soft Clip" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clipAtt;
};
