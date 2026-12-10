#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <vector>
#include <array>
#include <atomic>

// ---------- Detecção de pitch (YIN) ----------
class YinDetector {
public:
    void prepare(double sr) { sampleRate = sr; buf.assign(N, 0.f); diff.assign(N / 2, 0.f); pos = 0; hop = 0; }
    // retorna true quando uma nova estimativa ficou pronta
    bool push(float x) {
        buf[(size_t) pos] = x; pos = (pos + 1) % N;
        if (++hop < 256) return false;
        hop = 0; analyse(); return true;
    }
    float frequency = 0.f; float confidence = 0.f;
private:
    static constexpr int N = 2048;
    std::vector<float> buf, diff, lin = std::vector<float>(N);
    int pos = 0, hop = 0; double sampleRate = 44100.0;
    void analyse() {
        for (int i = 0; i < N; ++i) lin[(size_t) i] = buf[(size_t) ((pos + i) % N)];
        const int W = N / 2; float energy = 0.f;
        for (int i = 0; i < W; ++i) energy += lin[(size_t) i] * lin[(size_t) i];
        if (energy < 1e-4f) { confidence = 0.f; return; }
        diff[0] = 1.f; float running = 0.f;
        for (int tau = 1; tau < W; ++tau) {
            float s = 0.f;
            for (int i = 0; i < W; ++i) { float d = lin[(size_t) i] - lin[(size_t) (i + tau)]; s += d * d; }
            running += s; diff[(size_t) tau] = running > 0.f ? s * (float) tau / running : 1.f;
        }
        const int minTau = (int) (sampleRate / 1000.0), maxTau = juce::jmin(W - 2, (int) (sampleRate / 60.0));
        int best = -1;
        for (int tau = minTau; tau < maxTau; ++tau)
            if (diff[(size_t) tau] < 0.15f) { while (tau + 1 < maxTau && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau; best = tau; break; }
        if (best < 0) { confidence = 0.f; return; }
        float a = diff[(size_t) best - 1], b = diff[(size_t) best], c = diff[(size_t) best + 1];
        float den = a + c - 2.f * b; float t = (float) best + (std::abs(den) > 1e-9f ? 0.5f * (a - c) / den : 0.f);
        frequency = (float) (sampleRate / t); confidence = 1.f - b;
    }
};

// ---------- Pitch shifter de duas cabeças com crossfade ----------
class PitchShifter {
public:
    void prepare(double sr) { size = 8192; buf.assign((size_t) size, 0.f); w = 0; phase = 0.f; win = (float) (sr * 0.035); }
    float process(float x, float ratio) {
        buf[(size_t) w] = x;
        phase += (1.f - ratio) / win; phase -= std::floor(phase);
        float out = 0.f;
        for (int k = 0; k < 2; ++k) {
            float p = std::fmod(phase + 0.5f * (float) k, 1.f);
            float d = 2.f + p * win;
            float rp = (float) w - d; while (rp < 0.f) rp += (float) size;
            int i0 = (int) rp; float fr = rp - (float) i0; int i1 = (i0 + 1) % size;
            float s = buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
            out += s * std::sin(juce::MathConstants<float>::pi * p);
        }
        w = (w + 1) % size; return out;
    }
private:
    std::vector<float> buf; int size = 8192, w = 0; float phase = 0.f, win = 1500.f;
};

// ---------- Physical modeling: guia de onda (corda simpática / tubo ressonante) ----------
class Waveguide {
public:
    void prepare(double sr) { sampleRate = sr; line.assign(4096, 0.f); w = 0; lp = 0.f; }
    float process(float excite, float freq, float feedback, float damping) {
        float delay = juce::jlimit(2.f, 4000.f, (float) (sampleRate / juce::jmax(40.f, freq)));
        float rp = (float) w - delay; while (rp < 0.f) rp += 4096.f;
        int i0 = (int) rp; float fr = rp - (float) i0; int i1 = (i0 + 1) & 4095;
        float y = line[(size_t) i0] + fr * (line[(size_t) i1] - line[(size_t) i0]);
        lp += (1.f - damping) * (y - lp);               // filtro de perda (amortecimento)
        float v = excite + feedback * lp;
        if (! std::isfinite(v) || std::abs(v) < 1e-15f) v = 0.f;   // anti-denormal/NaN no loop
        line[(size_t) w] = juce::jlimit(-4.f, 4.f, v); w = (w + 1) & 4095; return y;
    }
private:
    std::vector<float> line; int w = 0; float lp = 0.f; double sampleRate = 44100.0;
};

class ResonanzMelodineProcessor : public juce::AudioProcessor {
public:
    ResonanzMelodineProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz Melodine"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::String noteParamId(int i) { return "note" + juce::String(i); }

    std::atomic<float> detectedHz { 0.f }, targetHz { 0.f }, gainReductionDb { 0.f };

private:
    float nearestAllowed(float midi) const;
    YinDetector yin; PitchShifter shifter[2]; Waveguide guides[3];
    float smoothedRatio = 1.f, currentTarget = 0.f, limEnv = 1.f, dcX[2] {}, dcY[2] {};
    double sr = 44100.0;
    std::array<std::atomic<float>*, 12> noteParams {};
};
