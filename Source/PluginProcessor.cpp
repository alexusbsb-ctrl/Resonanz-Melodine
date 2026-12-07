#include "PluginProcessor.h"
#include "PluginEditor.h"

static float P (juce::AudioProcessorValueTreeState& s, const char* id) { return s.getRawParameterValue (id)->load(); }

void SanfonaVoice::startNote (int note, float vel, juce::SynthesiserSound*, int)
{
    const double fs = getSampleRate();
    const double f = juce::MidiMessage::getMidiNoteInHertz (note);
    const float det = P (apvts, "musette");
    reeds[0].prepare (fs, f * 0.5, 0.0);
    reeds[1].prepare (fs, f, 0.0);
    reeds[2].prepare (fs, f, det);
    reeds[3].prepare (fs, f * 2.0, -det * 0.3);
    // ressonador da camara (cavidade do bloco de palhetas): passa-faixa 2a ordem
    const double fc = juce::jlimit (200.0, fs * 0.4, 600.0 + 3000.0 * P (apvts, "tone") + f);
    const double r = 0.97, th = 2.0 * juce::MathConstants<double>::pi * fc / fs;
    a1 = -2.0 * r * std::cos (th); a2 = r * r; b0 = (1.0 - r);
    chamberZ1 = chamberZ2 = 0;
    velocity = vel;
    env.setSampleRate (fs);
    env.setParameters ({ P (apvts, "attack"), 0.1f, 1.0f, P (apvts, "release") });
    env.noteOn();
}

void SanfonaVoice::stopNote (float, bool allowTail)
{
    if (allowTail) env.noteOff(); else { env.reset(); clearCurrentNote(); }
}

void SanfonaVoice::renderNextBlock (juce::AudioBuffer<float>& out, int start, int num)
{
    if (! isVoiceActive()) return;
    const float bellows = P (apvts, "bellows");
    const float mix[4] = { P (apvts, "reg16"), P (apvts, "reg8"), P (apvts, "reg8m"), P (apvts, "reg4") };
    const float vib = P (apvts, "tremolo");
    static thread_local double lfo = 0;
    for (int i = 0; i < num; ++i)
    {
        const float e = env.getNextSample();
        lfo += 5.5 / getSampleRate();
        if (lfo > 1) lfo -= 1;
        const double pressure = bellows * (0.4 + 0.6 * velocity) * e * (1.0 + vib * 0.15 * std::sin (6.2831853 * lfo));
        double s = 0;
        for (int r = 0; r < 4; ++r)
            if (mix[r] > 0.001f) s += mix[r] * reeds[r].tick (pressure);
        const double yb = b0 * s - a1 * chamberZ1 - a2 * chamberZ2;
        chamberZ2 = chamberZ1; chamberZ1 = yb;
        const float o = (float) (0.6 * s + 4.0 * yb) * 0.35f;
        for (int c = 0; c < out.getNumChannels(); ++c) out.addSample (c, start + i, o);
        if (! env.isActive()) { clearCurrentNote(); break; }
    }
}

ResonanzSanfonaProcessor::ResonanzSanfonaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < 16; ++i) synth.addVoice (new SanfonaVoice (apvts));
    synth.addSound (new SanfonaSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzSanfonaProcessor::createLayout()
{
    using F = juce::AudioParameterFloat;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<F> (juce::ParameterID { "bellows", 1 }, "Fole (Pressao)", 0.0f, 1.0f, 0.7f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "musette", 1 }, "Musette (cents)", 0.0f, 40.0f, 14.0f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "reg16", 1 }, "Registro 16'", 0.0f, 1.0f, 0.3f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "reg8", 1 }, "Registro 8'", 0.0f, 1.0f, 1.0f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "reg8m", 1 }, "Registro 8' Musette", 0.0f, 1.0f, 0.7f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "reg4", 1 }, "Registro 4'", 0.0f, 1.0f, 0.2f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "tone", 1 }, "Camara (Tom)", 0.0f, 1.0f, 0.5f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "tremolo", 1 }, "Tremolo do Fole", 0.0f, 1.0f, 0.2f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "attack", 1 }, "Ataque (s)", 0.001f, 0.5f, 0.03f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "release", 1 }, "Release (s)", 0.01f, 2.0f, 0.15f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "gain", 1 }, "Volume (dB)", -36.0f, 6.0f, -6.0f));
    p.push_back (std::make_unique<F> (juce::ParameterID { "ceiling", 1 }, "Limiter Teto (dB)", -12.0f, 0.0f, -0.3f));
    return { p.begin(), p.end() };
}

void ResonanzSanfonaProcessor::prepareToPlay (double s, int)
{
    sr = s; synth.setCurrentPlaybackSampleRate (s);
    limGain = 1.0f; for (int c = 0; c < 2; ++c) dcX[c] = dcY[c] = 0;
}

bool ResonanzSanfonaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono();
}

void ResonanzSanfonaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals; // FTZ/DAZ
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    synth.renderNextBlock (buffer, midi, 0, n);

    const float gain = juce::Decibels::decibelsToGain (P (apvts, "gain"));
    const float ceiling = juce::Decibels::decibelsToGain (P (apvts, "ceiling"));
    const float rel = std::exp (-1.0f / (0.08f * (float) sr));
    float minG = 1.0f;
    const int nc = juce::jmin (2, buffer.getNumChannels());
    for (int i = 0; i < n; ++i)
    {
        float peak = 0;
        float x[2] {};
        for (int c = 0; c < nc; ++c)
        {
            float v = buffer.getSample (c, i);
            if (! std::isfinite (v)) v = 0.0f;                  // protecao NaN/Inf
            const float y = v - dcX[c] + 0.995f * dcY[c];       // DC blocker
            dcX[c] = v; dcY[c] = std::isfinite (y) ? y : 0.0f;
            x[c] = dcY[c] * gain;
            peak = juce::jmax (peak, std::abs (x[c]));
        }
        // limiter de pico (ataque instantaneo, release suave)
        const float target = peak > ceiling ? ceiling / peak : 1.0f;
        limGain = target < limGain ? target : target + rel * (limGain - target);
        minG = juce::jmin (minG, limGain);
        for (int c = 0; c < nc; ++c)
        {
            float v = x[c] * limGain;
            v = ceiling * std::tanh (v / ceiling);              // soft clipper de seguranca
            v = juce::jlimit (-1.0f, 1.0f, v);                  // hard clip final
            if (! std::isfinite (v) || std::abs (v) < 1.0e-15f) v = 0.0f; // denormal/NaN
            buffer.setSample (c, i, v);
        }
    }
    if (! std::isfinite (limGain)) limGain = 1.0f;
    for (int c = 0; c < 2; ++c) { if (std::abs (dcY[c]) < 1e-15f) dcY[c] = 0; if (std::abs (dcX[c]) < 1e-15f) dcX[c] = 0; }
    gainReductionDb = juce::Decibels::gainToDecibels (minG);
}

juce::AudioProcessorEditor* ResonanzSanfonaProcessor::createEditor() { return new ResonanzSanfonaEditor (*this); }

void ResonanzSanfonaProcessor::getStateInformation (juce::MemoryBlock& d)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, d);
}
void ResonanzSanfonaProcessor::setStateInformation (const void* d, int s)
{
    if (auto xml = getXmlFromBinary (d, s)) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzSanfonaProcessor(); }
