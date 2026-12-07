#include "PluginProcessor.h"
#include "PluginEditor.h"

using P = juce::AudioParameterFloat;
juce::AudioProcessorValueTreeState::ParameterLayout ResonanzSanfonaProcessor::layout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<P> ("bellows", "Fole (Pressao)", 0.0f, 1.0f, 0.7f));
    p.push_back (std::make_unique<P> ("musette", "Musette (cents)", 0.0f, 30.0f, 12.0f));
    p.push_back (std::make_unique<P> ("reed8", "Palheta 8'", 0.0f, 1.0f, 1.0f));
    p.push_back (std::make_unique<P> ("reed8b", "Palheta 8' Tremolo", 0.0f, 1.0f, 0.8f));
    p.push_back (std::make_unique<P> ("reed16", "Palheta 16' Fagote", 0.0f, 1.0f, 0.4f));
    p.push_back (std::make_unique<P> ("body", "Ressonancia Corpo", 0.0f, 1.0f, 0.6f));
    p.push_back (std::make_unique<P> ("air", "Ruido de Ar", 0.0f, 1.0f, 0.25f));
    p.push_back (std::make_unique<P> ("bright", "Brilho", 0.0f, 1.0f, 0.6f));
    p.push_back (std::make_unique<P> ("gain", "Volume", 0.0f, 1.0f, 0.7f));
    return { p.begin(), p.end() };
}

ResonanzSanfonaProcessor::ResonanzSanfonaProcessor()
  : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
    apvts (*this, nullptr, "PARAMS", layout()) {}

void ResonanzSanfonaProcessor::prepareToPlay (double s, int)
{
    sr = s;
    // Modos de ressonância do gabinete de madeira e das caixas de palhetas
    const double f[4] = { 280, 650, 1450, 3100 }, q[4] = { 2.5, 3.0, 3.5, 2.0 };
    for (int i = 0; i < 4; ++i) body[i].bandpass (f[i], q[i], sr);
    for (auto& v : voices) v.active = false;
}

void ResonanzSanfonaProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
    {
        SanfonaVoice* t = nullptr;
        for (auto& v : voices) if (! v.active) { t = &v; break; }
        if (! t) { t = &voices[0]; for (auto& v : voices) if (v.env < t->env) t = &v; }
        t->start (m.getNoteNumber(), m.getFloatVelocity(), sr, apvts.getRawParameterValue ("musette")->load());
    }
    else if (m.isNoteOff())
        for (auto& v : voices) if (v.active && v.note == m.getNoteNumber()) v.releasing = true;
    else if (m.isController() && (m.getControllerNumber() == 11 || m.getControllerNumber() == 1 || m.getControllerNumber() == 2))
        expr = m.getControllerValue() / 127.0f;   // CC1/CC2/CC11 = movimento do fole
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        for (auto& v : voices) v.releasing = true;
}

void ResonanzSanfonaProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buf.clear();
    auto g = [this](const char* id){ return (double) apvts.getRawParameterValue (id)->load(); };
    const double mix[3] = { g("reed8"), g("reed8b"), g("reed16") };
    const double bodyAmt = g("body"), air = g("air"), gain = g("gain");
    tone[0].lowpass (1500 + g("bright") * 9000, 0.7, sr);
    bellowsTarget = g("bellows") * expr;
    const double atk = 1.0 - std::exp (-1.0 / (0.008 * sr)), rel = 1.0 - std::exp (-1.0 / (0.06 * sr));
    const double bSm = 1.0 - std::exp (-1.0 / (0.03 * sr));

    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1);
    auto it = midi.cbegin();
    for (int n = 0; n < buf.getNumSamples(); ++n)
    {
        for (; it != midi.cend() && (*it).samplePosition <= n; ++it) handleMidi ((*it).getMessage());
        bellows += (bellowsTarget - bellows) * bSm;
        // turbulência do ar no fole/válvulas
        double wn = rng.nextDouble() * 2.0 - 1.0;
        noiseLp += (wn - noiseLp) * 0.15;
        double turb = noiseLp * 0.04;
        double dry = 0, airOut = 0;
        for (auto& v : voices)
        {
            if (! v.active) continue;
            // válvula (pallet) abre/fecha suavemente
            double tgt = v.releasing ? 0.0 : 1.0;
            v.env += (tgt - v.env) * (v.releasing ? rel : atk);
            if (v.releasing && v.env < 1e-4) { v.active = false; continue; }
            double p = (bellows * (0.6 + 0.4 * v.vel) + turb) * v.env;
            double s = 0;
            for (int r = 0; r < 3; ++r) if (mix[r] > 0.001) s += v.reeds[r].tick (p) * mix[r];
            dry += s;
            airOut += wn * p * 0.02;
        }
        double b = 0;
        for (auto& f : body) b += f.tick (dry);
        double y = tone[0].tick (dry * (1.0 - bodyAmt * 0.5) + b * bodyAmt * 1.5) + airOut * air;
        y = std::tanh (y * gain * 0.8);
        // pequena diferença estéreo: lado do teclado vs. lado dos baixos
        L[n] = (float) y;
        R[n] = (float) (y * 0.92 + b * bodyAmt * 0.05);
    }
}

void ResonanzSanfonaProcessor::getStateInformation (juce::MemoryBlock& d)
{ if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, d); }
void ResonanzSanfonaProcessor::setStateInformation (const void* data, int size)
{ if (auto x = getXmlFromBinary (data, size)) apvts.replaceState (juce::ValueTree::fromXml (*x)); }

juce::AudioProcessorEditor* ResonanzSanfonaProcessor::createEditor() { return new ResonanzSanfonaEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzSanfonaProcessor(); }
