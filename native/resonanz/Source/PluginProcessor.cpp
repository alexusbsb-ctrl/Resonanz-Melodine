#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzProcessor::makeParameters() {
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    auto add = [&p](const char* id, const char* name, float min, float max, float initial) {
        p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>{min, max, 0.01f}, initial));
    };
    p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"root", 1}, "Tonalidade", juce::StringArray{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 0));
    p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"scale", 1}, "Escala", juce::StringArray{"Cromatica", "Maior", "Menor natural"}, 0));
    add("amount", "Correcao (%)", 0, 100, 85);
    add("retune", "Resposta (ms)", 1, 250, 35);
    add("formant", "Formantes (semitons)", -12, 12, 0);
    add("model", "Modelo fisico (%)", 0, 35, 10);
    add("length", "Trato vocal (cm)", 12, 24, 17);
    add("mix", "Mix (%)", 0, 100, 100);
    add("ceiling", "Teto (dBFS)", -12, -0.1f, -1);
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"preserve", 1}, "Preservar formantes", true));
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"bypass", 1}, "Bypass protegido", false));
    return p;
}
ResonanzProcessor::ResonanzProcessor()
    : AudioProcessor(BusesProperties().withInput("Voz", juce::AudioChannelSet::stereo(), true).withOutput("Saida", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "ResonanzState", makeParameters()) {}
float ResonanzProcessor::value(const char* id) const noexcept {
    auto* p = parameters.getRawParameterValue(id);
    return p != nullptr ? p->load() : 0.0f;
}
void ResonanzProcessor::prepareToPlay(double sampleRate, int) {
    ready = false;
    rate = std::clamp(sampleRate, 8000.0, 192000.0);
    int channels = getTotalNumInputChannels();
    stretch.configure(channels, static_cast<int>(rate * 0.04), static_cast<int>(rate * 0.01), true);
    latency = stretch.inputLatency() + stretch.outputLatency();
    setLatencySamples(latency);
    scratchIn.setSize(channels, 512); scratchOut.setSize(channels, 512);
    for (auto& delay : dryDelay) delay.assign(static_cast<size_t>(latency + 1), 0);
    detector.prepare(rate); tract.prepare(rate); safety.prepare(rate);
    ready = true; reset();
}
void ResonanzProcessor::releaseResources() { ready = false; }
void ResonanzProcessor::reset() {
    stretch.reset(); detector.reset(); tract.reset(); safety.reset();
    for (auto& delay : dryDelay) std::fill(delay.begin(), delay.end(), 0.0f);
    delayPosition = 0; semitones = 0; wetMix = value("mix") * 0.01f;
    detectedHz.store(0); correctionCents.store(0); reductionDb.store(0);
}
bool ResonanzProcessor::isBusesLayoutSupported(const BusesLayout& layout) const {
    auto input = layout.getMainInputChannelSet(), output = layout.getMainOutputChannelSet();
    return input == output && (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo());
}
float ResonanzProcessor::delayed(int channel, float input) noexcept {
    auto& delay = dryDelay[static_cast<size_t>(channel)];
    delay[static_cast<size_t>(delayPosition)] = input;
    return delay[static_cast<size_t>((delayPosition + 1) % (latency + 1))];
}
void ResonanzProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { render(buffer, false); }
void ResonanzProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { render(buffer, true); }
void ResonanzProcessor::render(juce::AudioBuffer<float>& buffer, bool hostBypass) {
    juce::ScopedNoDenormals noDenormals;
    const int channels = std::min({getTotalNumInputChannels(), buffer.getNumChannels(), 2});
    for (int c = channels; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, buffer.getNumSamples());
    const float ceiling = value("ceiling");
    if (!ready || channels < 1) {
        buffer.clear();
        // The unprepared path is silence and still passes the final output safety guard.
        safety.process(buffer.getArrayOfWritePointers(), buffer.getNumChannels(), buffer.getNumSamples(), ceiling);
        return;
    }
    bool bypassed = hostBypass || value("bypass") > 0.5f;
    tract.setLength(value("length"));
    bool badOutput = false;
    for (int offset = 0; offset < buffer.getNumSamples(); offset += 512) {
        int count = std::min(512, buffer.getNumSamples() - offset);
        for (int i = 0; i < count; ++i) {
            float mono = 0;
            for (int c = 0; c < channels; ++c) {
                float x = buffer.getSample(c, offset + i);
                if (!std::isfinite(x)) faultCount.fetch_add(1, std::memory_order_relaxed);
                x = resonanz::finiteSample(x);
                scratchIn.setSample(c, i, x); mono += x / static_cast<float>(channels);
            }
            detector.push(mono);
        }
        float frequency = detector.frequency(), targetShift = 0;
        if (frequency >= 70 && frequency <= 1000 && detector.clarity() > 0.85f) {
            float midi = 69 + 12 * std::log2(frequency / 440);
            targetShift = std::clamp(static_cast<float>(resonanz::nearestScaleNote(midi, static_cast<int>(value("root")), static_cast<int>(value("scale")))) - midi, -12.0f, 12.0f) * value("amount") * 0.01f;
        }
        const float response = std::max(1.0f, value("retune"));
        float smoothing = 1 - std::exp(-static_cast<float>(count) / static_cast<float>(rate * response * 0.001));
        semitones += smoothing * (targetShift - semitones);
        stretch.setTransposeSemitones(semitones);
        stretch.setFormantSemitones(value("formant"), value("preserve") > 0.5f);
        stretch.setFormantBase(frequency > 0 ? frequency / static_cast<float>(rate) : 0);
        stretch.process(scratchIn.getArrayOfReadPointers(), count, scratchOut.getArrayOfWritePointers(), count);
        detectedHz.store(frequency, std::memory_order_relaxed); correctionCents.store(semitones * 100, std::memory_order_relaxed);
        float desiredMix = bypassed ? 0 : value("mix") * 0.01f;
        const float mixSmoothing = 1 - std::exp(-1.0f / static_cast<float>(rate * 0.01));
        for (int i = 0; i < count; ++i) {
            wetMix += mixSmoothing * (desiredMix - wetMix);
            for (int c = 0; c < channels; ++c) {
                float dry = delayed(c, scratchIn.getSample(c, i));
                float shifted = scratchOut.getSample(c, i);
                if (!std::isfinite(shifted)) { badOutput = true; faultCount.fetch_add(1, std::memory_order_relaxed); }
                float wet = tract.process(c, resonanz::finiteSample(shifted), value("model") * 0.01f);
                buffer.setSample(c, offset + i, resonanz::finiteSample(dry * (1 - wetMix) + wet * wetMix));
            }
            delayPosition = (delayPosition + 1) % (latency + 1);
        }
    }
    if (badOutput) { stretch.reset(); tract.reset(); }
    // Mandatory final guard, used on normal, parameter-bypass and host-bypass paths.
    safety.process(buffer.getArrayOfWritePointers(), channels, buffer.getNumSamples(), ceiling);
    reductionDb.store(safety.gainReductionDb(), std::memory_order_relaxed);
}
juce::AudioProcessorEditor* ResonanzProcessor::createEditor() { return new ResonanzEditor(*this); }
void ResonanzProcessor::getStateInformation(juce::MemoryBlock& data) {
    auto xml = parameters.copyState().createXml();
    if (xml != nullptr) copyXmlToBinary(*xml, data);
}
void ResonanzProcessor::setStateInformation(const void* data, int size) {
    auto xml = getXmlFromBinary(data, size);
    if (xml != nullptr && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzProcessor(); }
