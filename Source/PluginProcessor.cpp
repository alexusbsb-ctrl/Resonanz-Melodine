#include "PluginProcessor.h"
#include "PluginEditor.h"

static const char* noteNames[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzMelodineProcessor::createLayout() {
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"speed",1}, "Correction Speed (ms)", NormalisableRange<float>(0.f, 200.f, 0.1f), 10.f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"amount",1}, "Correction Amount", 0.f, 1.f, 1.f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"resonance",1}, "Physical Resonance", 0.f, 1.f, 0.25f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"decay",1}, "Resonance Decay", 0.5f, 0.995f, 0.95f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"damping",1}, "Resonance Damping", 0.f, 0.95f, 0.4f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"mix",1}, "Dry/Wet", 0.f, 1.f, 1.f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"ceiling",1}, "Output Ceiling (dB)", NormalisableRange<float>(-12.f, 0.f, 0.1f), -0.3f));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID{"clip",1}, "Soft Clipper", true));
    for (int i = 0; i < 12; ++i)
        p.push_back(std::make_unique<AudioParameterBool>(ParameterID{noteParamId(i),1}, String("Note ") + noteNames[i], true));
    return { p.begin(), p.end() };
}

ResonanzMelodineProcessor::ResonanzMelodineProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout()) {
    for (int i = 0; i < 12; ++i) noteParams[(size_t) i] = apvts.getRawParameterValue(noteParamId(i));
}

bool ResonanzMelodineProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) && o == l.getMainInputChannelSet();
}

void ResonanzMelodineProcessor::prepareToPlay(double sampleRate, int) {
    sr = sampleRate; yin.prepare(sr);
    for (auto& s : shifter) s.prepare(sr);
    for (auto& g : guides) g.prepare(sr);
    smoothedRatio = 1.f; limEnv = 1.f; currentTarget = 0.f;
    setLatencySamples(0);
}

float ResonanzMelodineProcessor::nearestAllowed(float midi) const {
    float best = midi, bestDist = 1e9f; bool any = false;
    int base = (int) std::floor(midi);
    for (int n = base - 12; n <= base + 12; ++n) {
        if (noteParams[(size_t) ((n % 12 + 12) % 12)]->load() < 0.5f) continue;
        float d = std::abs((float) n - midi);
        if (d < bestDist) { bestDist = d; best = (float) n; any = true; }
    }
    return any ? best : midi; // nenhuma nota ativa: sem correção
}

void ResonanzMelodineProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int nCh = juce::jmin(2, buffer.getNumChannels()), n = buffer.getNumSamples();
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, n);

    const float speedMs = apvts.getRawParameterValue("speed")->load();
    const float amount = apvts.getRawParameterValue("amount")->load();
    const float res = apvts.getRawParameterValue("resonance")->load();
    const float decay = apvts.getRawParameterValue("decay")->load();
    const float damp = apvts.getRawParameterValue("damping")->load();
    const float mix = apvts.getRawParameterValue("mix")->load();
    const float ceiling = juce::Decibels::decibelsToGain(apvts.getRawParameterValue("ceiling")->load());
    const bool clip = apvts.getRawParameterValue("clip")->load() > 0.5f;
    const float smoothCoef = speedMs <= 0.01f ? 1.f : 1.f - std::exp(-1.f / (0.001f * speedMs * (float) sr));
    const float release = 1.f - std::exp(-1.f / (0.08f * (float) sr));
    float targetRatio = 1.f, minGain = 1.f;

    for (int i = 0; i < n; ++i) {
        float in[2] {};
        for (int c = 0; c < nCh; ++c) { float v = buffer.getSample(c, i); in[c] = std::isfinite(v) ? v : 0.f; }
        if (nCh == 1) in[1] = in[0];
        float mono = 0.5f * (in[0] + in[1]);

        if (yin.push(mono)) {
            if (yin.confidence > 0.8f && yin.frequency > 60.f && yin.frequency < 1000.f) {
                float midi = 69.f + 12.f * std::log2(yin.frequency / 440.f);
                float tgt = nearestAllowed(midi);
                float corrected = midi + amount * (tgt - midi);
                currentTarget = 440.f * std::pow(2.f, (corrected - 69.f) / 12.f);
                targetRatio = juce::jlimit(0.5f, 2.f, currentTarget / yin.frequency);
                detectedHz.store(yin.frequency); targetHz.store(440.f * std::pow(2.f, (tgt - 69.f) / 12.f));
            } else { targetRatio = 1.f; detectedHz.store(0.f); }
        }
        smoothedRatio += smoothCoef * (targetRatio - smoothedRatio);

        float wet[2];
        for (int c = 0; c < 2; ++c) wet[c] = shifter[c].process(in[c], smoothedRatio);

        // Physical modeling: três guias de onda (fundamental, oitava, quinta) excitadas pela voz corrigida
        if (res > 0.f && currentTarget > 0.f) {
            float ex = 0.5f * (wet[0] + wet[1]) * 0.1f;
            float r = guides[0].process(ex, currentTarget, decay, damp)
                    + 0.6f * guides[1].process(ex, currentTarget * 2.f, decay, damp)
                    + 0.4f * guides[2].process(ex, currentTarget * 1.5f, decay, damp);
            for (auto& w : wet) w += res * r;
        }

        for (int c = 0; c < 2; ++c) {
            float y = in[c] * (1.f - mix) + wet[c] * mix;
            // Proteção: NaN/Inf e denormals
            if (! std::isfinite(y)) y = 0.f;
            if (std::abs(y) < 1e-20f) y = 0.f;
            // DC blocker
            float dc = y - dcX[c] + 0.995f * dcY[c]; dcX[c] = y; dcY[c] = std::abs(dc) < 1e-20f ? 0.f : dc; y = dcY[c];
            in[c] = y;
        }
        // Limiter de pico (attack instantâneo, release suave), linkado em estéreo
        float peak = juce::jmax(std::abs(in[0]), std::abs(in[1]));
        float needed = peak > ceiling ? ceiling / peak : 1.f;
        limEnv = needed < limEnv ? needed : limEnv + release * (1.f - limEnv);
        minGain = juce::jmin(minGain, limEnv);
        for (int c = 0; c < nCh; ++c) {
            float y = in[c] * limEnv;
            if (clip) y = ceiling * std::tanh(y / ceiling);      // soft clipper
            y = juce::jlimit(-ceiling, ceiling, y);               // hard clip final de segurança
            if (! std::isfinite(y)) y = 0.f;
            buffer.setSample(c, i, y);
        }
    }
    gainReductionDb.store(juce::Decibels::gainToDecibels(minGain));
}

void ResonanzMelodineProcessor::getStateInformation(juce::MemoryBlock& d) {
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, d);
}
void ResonanzMelodineProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size)) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* ResonanzMelodineProcessor::createEditor() { return new ResonanzMelodineEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzMelodineProcessor(); }
