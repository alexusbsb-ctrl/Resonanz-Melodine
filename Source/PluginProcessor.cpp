#include "PluginProcessor.h"
#include "PluginEditor.h"

ResonanzSanfonaProcessor::ResonanzSanfonaProcessor()
  : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
    apvts (*this, nullptr, "PARAMS", createLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzSanfonaProcessor::createLayout() {
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "bellows", 1 }, "Fole", 0.0f, 1.0f, 0.75f));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "register", 1 }, "Registro",
        StringArray { "Bandoneon", "Master", "Musette", "Clarinete", "Piccolo" }, 2));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "detune", 1 }, "Desafinacao Musette", 0.0f, 40.0f, 14.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "air", 1 }, "Ruido de Ar", 0.0f, 1.0f, 0.2f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "body", 1 }, "Ressonancia do Corpo", 0.0f, 1.0f, 0.5f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Ataque (ms)", 1.0f, 300.0f, 25.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release (ms)", 5.0f, 1500.0f, 120.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume (dB)", -48.0f, 6.0f, -6.0f));
    p.push_back (std::make_unique<AudioParameterBool>  (ParameterID { "limiter", 1 }, "Limiter", true));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "ceiling", 1 }, "Teto (dBFS)", -12.0f, 0.0f, -0.3f));
    return { p.begin(), p.end() };
}

bool ResonanzSanfonaProcessor::isBusesLayoutSupported (const BusesLayout& l) const {
    auto o = l.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono();
}

void ResonanzSanfonaProcessor::prepareToPlay (double sampleRate, int) {
    sr = (float) sampleRate;
    for (auto& v : voices) { v.prepare (sr); v.kill(); }
    bellows.prepare (sr); body.prepare (sr);
    limiter.prepare (sr, juce::jmax (1, getTotalNumOutputChannels()));
    setLatencySamples (limiter.latency());
    volume.reset (sampleRate, 0.05);
    keyboardState.reset();
}

void ResonanzSanfonaProcessor::handleMidi (const juce::MidiMessage& m) {
    if (m.isNoteOn()) {
        auto reg = rs::registerFor ((int) apvts.getRawParameterValue ("register")->load());
        float det = apvts.getRawParameterValue ("detune")->load() * (1.0f + 0.5f * modWheel);
        rs::Voice* target = nullptr;
        for (auto& v : voices) if (v.isActive() && v.getNote() == m.getNoteNumber()) { target = &v; break; }
        if (! target) for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
        if (! target) { // roubo de voz: prefere voz em release, senao a mais antiga
            int best = -1;
            for (auto& v : voices) { int s = v.getAge() + (v.isReleasing() ? 1 << 28 : 0); if (s > best) { best = s; target = &v; } }
        }
        target->start (m.getNoteNumber(), m.getFloatVelocity(), reg, det);
    } else if (m.isNoteOff()) {
        for (auto& v : voices) if (v.isActive() && v.getNote() == m.getNoteNumber() && ! v.isReleasing()) v.release();
    } else if (m.isAllNotesOff() || m.isAllSoundOff()) {
        for (auto& v : voices) v.release();
    } else if (m.isController()) {
        float val = m.getControllerValue() / 127.0f;
        switch (m.getControllerNumber()) { case 11: midiExpr = val; break; case 2: midiBreath = val; break; case 1: modWheel = val; break; default: break; }
    }
}

void ResonanzSanfonaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), nch = buffer.getNumChannels();
    buffer.clear();
    // Junta notas do teclado na tela ao MIDI do host e acende as teclas vindas do controlador
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    bellows.setTarget (apvts.getRawParameterValue ("bellows")->load() * midiExpr * midiBreath);
    bellows.setNoise (apvts.getRawParameterValue ("air")->load());
    body.setAmount (apvts.getRawParameterValue ("body")->load());
    float atk = 1.0f - std::exp (-1.0f / (0.001f * apvts.getRawParameterValue ("attack")->load() * sr));
    float rel = 1.0f - std::exp (-1.0f / (0.001f * apvts.getRawParameterValue ("release")->load() * sr));
    volume.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("volume")->load()));
    limiter.setEnabled (apvts.getRawParameterValue ("limiter")->load() > 0.5f);
    limiter.setCeilingDb (apvts.getRawParameterValue ("ceiling")->load());

    auto* L = buffer.getWritePointer (0);
    auto* R = nch > 1 ? buffer.getWritePointer (1) : nullptr;
    auto it = midi.cbegin();
    for (int i = 0; i < n; ++i) {
        for (; it != midi.cend() && (*it).samplePosition <= i; ++it) handleMidi ((*it).getMessage());
        bellows.tick();
        float s = 0;
        for (auto& v : voices) if (v.isActive()) s += v.process (bellows.pressure(), bellows.noise(), atk, rel);
        s += bellows.noise() * 0.02f;
        float l, r; body.process (s, l, r);
        float g = volume.getNextValue();
        L[i] = l * g;
        if (R) R[i] = r * g; else L[i] = 0.5f * (l + r) * g;
    }
    for (; it != midi.cend(); ++it) handleMidi ((*it).getMessage());

    // --- Protecao de saida: NaN/Inf, denormals, DC, limiter, soft clip, clamp ---
    limiter.process (buffer.getArrayOfWritePointers(), nch, n);
}

juce::AudioProcessorEditor* ResonanzSanfonaProcessor::createEditor() { return new ResonanzSanfonaEditor (*this); }

void ResonanzSanfonaProcessor::getStateInformation (juce::MemoryBlock& d) {
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, d);
}
void ResonanzSanfonaProcessor::setStateInformation (const void* data, int size) {
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzSanfonaProcessor(); }
