#include "PluginProcessor.h"
#include "PluginEditor.h"

static const juce::StringArray kKeys { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
static const juce::StringArray kScales { "Chromatic","Major","Minor","Pentatonic" };

ResonanzMelodineProcessor::ResonanzMelodineProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzMelodineProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key", kKeys, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", kScales, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "correction", 1 }, "Correction", 0.0f, 100.0f, 80.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "speed", 1 }, "Speed (ms)", 1.0f, 300.0f, 30.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "shift", 1 }, "Pitch Shift (st)", -12.0f, 12.0f, 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "resonance", 1 }, "Resonance Mix", 0.0f, 100.0f, 35.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 }, "Body Decay", 0.5f, 0.999f, 0.97f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "bright", 1 }, "Brightness", 0.05f, 1.0f, 0.5f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "stiff", 1 }, "Stiffness", 0.0f, 0.9f, 0.2f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Dry/Wet", 0.0f, 100.0f, 100.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output (dB)", -24.0f, 12.0f, 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "ceiling", 1 }, "Limiter Ceiling (dBFS)", -12.0f, 0.0f, -0.3f));
    return { p.begin(), p.end() };
}

bool ResonanzMelodineProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && out == l.getMainInputChannelSet();
}

void ResonanzMelodineProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    detector.prepare (sr);
    for (int c = 0; c < 2; ++c)
    {
        shifter[c].prepare (sr); limiter[c].prepare (sr);
        for (auto& g : guides[c]) g.prepare (sr);
    }
    ratioSm.reset (sr, 0.03); ratioSm.setCurrentAndTargetValue (1.0f);
    targetHzSm.reset (sr, 0.05); targetHzSm.setCurrentAndTargetValue (220.0f);
}

float ResonanzMelodineProcessor::quantize (float hz, int key, int scale) const
{
    static const int major[] { 0,2,4,5,7,9,11 }, minor[] { 0,2,3,5,7,8,10 }, penta[] { 0,2,4,7,9 };
    float midi = 69.0f + 12.0f * std::log2 (hz / 440.0f);
    int base = (int) std::round (midi);
    if (scale == 0) return 440.0f * std::pow (2.0f, (base - 69) / 12.0f);
    const int* s = scale == 1 ? major : scale == 2 ? minor : penta; int n = scale == 3 ? 5 : 7;
    float best = 1e9f; int bestNote = base;
    for (int cand = base - 2; cand <= base + 2; ++cand)
    {
        int pc = ((cand - key) % 12 + 12) % 12;
        for (int i = 0; i < n; ++i)
            if (s[i] == pc && std::fabs (cand - midi) < best) { best = std::fabs (cand - midi); bestNote = cand; }
    }
    return 440.0f * std::pow (2.0f, (bestNote - 69) / 12.0f);
}

void ResonanzMelodineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;   // FTZ/DAZ for the whole block
    const int nCh = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);

    auto v = [&] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const int key = (int) v ("key"), scale = (int) v ("scale");
    const float corr = v ("correction") / 100.0f, shiftSt = v ("shift"), res = v ("resonance") / 100.0f;
    const float decay = v ("decay"), bright = v ("bright"), stiff = v ("stiff"), mix = v ("mix") / 100.0f;
    const float outGain = juce::Decibels::decibelsToGain (v ("output"));
    const float ceiling = juce::Decibels::decibelsToGain (v ("ceiling"));
    ratioSm.reset (sr, v ("speed") / 1000.0);

    // sanitize input (hosts sometimes send garbage)
    for (int c = 0; c < nCh; ++c) { auto* d = buffer.getWritePointer (c); for (int i = 0; i < n; ++i) d[i] = rm::sanitize (d[i]); }

    static const float modeRatio[kModes] { 1.0f, 2.0f, 3.0f, 0.5f };
    static const float modeGain[kModes] { 1.0f, 0.5f, 0.3f, 0.4f };
    float peakIn = 0, peakOut = 0;

    for (int i = 0; i < n; ++i)
    {
        float mono = 0; for (int c = 0; c < nCh; ++c) mono += buffer.getSample (c, i); mono /= (float) juce::jmax (1, nCh);
        detector.push (mono);

        if ((i & 31) == 0)
        {
            float hz = detector.getFrequency();
            float ratio = std::pow (2.0f, shiftSt / 12.0f);
            if (hz > 60.0f && hz < 1000.0f)
            {
                float t = quantize (hz, key, scale);
                ratio *= std::pow (t / hz, corr);
                targetHzSm.setTargetValue (hz * ratio);
            }
            ratioSm.setTargetValue (juce::jlimit (0.25f, 4.0f, ratio));
            detectedHz.store (hz);
            for (int c = 0; c < 2; ++c)
                for (int m = 0; m < kModes; ++m) guides[c][m].setFrequency (targetHzSm.getCurrentValue() * modeRatio[m]);
        }
        const float r = ratioSm.getNextValue(); targetHzSm.getNextValue();

        for (int c = 0; c < nCh; ++c)
        {
            float dry = buffer.getSample (c, i);
            float tuned = shifter[c].process (dry, r);
            float body = 0;
            for (int m = 0; m < kModes; ++m)
                body += modeGain[m] * guides[c][m].process (tuned * 0.05f, decay, bright, stiff);
            body = std::tanh (body);                           // keep the resonator bounded
            float wet = tuned * (1.0f - res) + body * res;
            float y = (dry * (1.0f - mix) + wet * mix) * outGain;
            peakIn = juce::jmax (peakIn, std::fabs (y));
            y = limiter[c].process (y, ceiling);               // limiter + clipper + NaN/denormal guard
            peakOut = juce::jmax (peakOut, std::fabs (y));
            buffer.setSample (c, i, y);
        }
    }
    gainReductionDb.store (peakIn > 1e-6f ? juce::Decibels::gainToDecibels (peakOut / peakIn) : 0.0f);
}

juce::AudioProcessorEditor* ResonanzMelodineProcessor::createEditor() { return new ResonanzMelodineEditor (*this); }

void ResonanzMelodineProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}
void ResonanzMelodineProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size)) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzMelodineProcessor(); }
