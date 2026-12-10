#pragma once
#include "Safety.h"
#include <array>
#include <limits>

namespace resonanz {
inline int nearestScaleNote(float midi, int root, int scale) noexcept {
    if (!std::isfinite(midi)) return 69;
    static constexpr std::array<int, 7> major {0, 2, 4, 5, 7, 9, 11};
    static constexpr std::array<int, 7> minor {0, 2, 3, 5, 7, 8, 10};
    int best = static_cast<int>(std::round(std::clamp(midi, 0.0f, 127.0f)));
    if (scale == 0) return best;
    float distance = std::numeric_limits<float>::max();
    for (int note = 0; note <= 127; ++note) {
        int pc = ((note - root) % 12 + 12) % 12;
        const auto& intervals = scale == 1 ? major : minor;
        if (std::find(intervals.begin(), intervals.end(), pc) == intervals.end()) continue;
        float d = std::abs(midi - static_cast<float>(note));
        if (d < distance) { distance = d; best = note; }
    }
    return best;
}
// Streaming YIN detector, reduced to approximately 24 kHz with box averaging.
// Fixed memory, 70–1000 Hz, analysis every 256 downsampled input samples.
class PitchDetector {
public:
    void prepare(double rate) noexcept {
        decimation = std::max(1, static_cast<int>(std::round(rate / 24000.0)));
        sampleRate = rate / decimation;
        reset();
    }
    void reset() noexcept { ring.fill(0); write = filled = hop = phase = 0; sum = hz = confidence = 0; }
    void push(float input) noexcept {
        sum += finiteSample(input);
        if (++phase < decimation) return;
        ring[static_cast<size_t>(write)] = sum / static_cast<float>(decimation);
        phase = 0; sum = 0;
        write = (write + 1) % size;
        filled = std::min(size, filled + 1);
        if (++hop >= 256 && filled == size) { hop = 0; analyse(); }
    }
    float frequency() const noexcept { return hz; }
    float clarity() const noexcept { return confidence; }
private:
    static constexpr int size = 2048, window = 1024;
    std::array<float, size> ring {};
    std::array<float, 1024> difference {};
    int write = 0, filled = 0, hop = 0, phase = 0, decimation = 2;
    double sampleRate = 24000;
    float sum = 0, hz = 0, confidence = 0;
    float at(int i) const noexcept { return ring[static_cast<size_t>((write + i) % size)]; }
    void analyse() noexcept {
        float energy = 0;
        for (int i = 0; i < window; ++i) energy += at(i) * at(i);
        if (energy / window < 1.0e-6f) { hz = confidence = 0; return; }
        const int minLag = std::max(2, static_cast<int>(sampleRate / 1000.0));
        const int maxLag = std::min(1022, static_cast<int>(sampleRate / 70.0));
        float running = 0;
        difference[0] = 1;
        for (int lag = 1; lag <= maxLag; ++lag) {
            float d = 0;
            for (int i = 0; i < window; ++i) { float delta = at(i) - at(i + lag); d += delta * delta; }
            running += d;
            difference[static_cast<size_t>(lag)] = running > 0 ? d * static_cast<float>(lag) / running : 1.0f;
        }
        int candidate = 0;
        for (int lag = minLag; lag < maxLag; ++lag) {
            if (difference[static_cast<size_t>(lag)] < 0.15f) {
                while (lag + 1 < maxLag && difference[static_cast<size_t>(lag + 1)] < difference[static_cast<size_t>(lag)]) ++lag;
                candidate = lag; break;
            }
        }
        if (candidate == 0) { hz = confidence = 0; return; }
        float left = difference[static_cast<size_t>(candidate - 1)];
        float center = difference[static_cast<size_t>(candidate)];
        float right = difference[static_cast<size_t>(candidate + 1)];
        float denominator = left - 2 * center + right;
        float offset = std::abs(denominator) > 1.0e-10f ? 0.5f * (left - right) / denominator : 0;
        hz = static_cast<float>(sampleRate) / (static_cast<float>(candidate) + std::clamp(offset, -0.5f, 0.5f));
        confidence = 1 - center;
    }
};
}
