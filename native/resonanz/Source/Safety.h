#pragma once
#include <algorithm>
#include <cmath>

namespace resonanz {
inline float finiteSample(float x) noexcept {
    if (!std::isfinite(x) || std::abs(x) < 1.0e-20f) return 0.0f;
    return std::clamp(x, -16.0f, 16.0f);
}
// Linked-channel, zero-lookahead sample-peak limiter + last-resort hard clipper.
// This is not an oversampled/true-peak limiter.
class SafetyOutput {
public:
    void prepare(double sampleRate) noexcept {
        release = std::exp(-1.0f / static_cast<float>(std::max(8000.0, sampleRate) * 0.08));
        reset();
    }
    void reset() noexcept { gain = 1.0f; reduction = 0.0f; }
    void process(float* const* data, int channels, int samples, float ceilingDb) noexcept {
        const float db = std::isfinite(ceilingDb) ? std::clamp(ceilingDb, -12.0f, -0.1f) : -1.0f;
        const float ceiling = std::pow(10.0f, db / 20.0f);
        for (int i = 0; i < samples; ++i) {
            float peak = 0.0f;
            for (int c = 0; c < channels; ++c) {
                data[c][i] = finiteSample(data[c][i]);
                peak = std::max(peak, std::abs(data[c][i]));
            }
            const float target = peak > ceiling ? ceiling / peak : 1.0f;
            gain = target < gain ? target : std::min(target, release * gain + (1.0f - release));
            if (!std::isfinite(gain)) gain = 0.0f;
            for (int c = 0; c < channels; ++c)
                data[c][i] = finiteSample(std::clamp(data[c][i] * gain, -ceiling, ceiling));
        }
        reduction = -20.0f * std::log10(std::max(gain, 1.0e-9f));
    }
    float gainReductionDb() const noexcept { return reduction; }
private:
    float gain = 1.0f, release = 0.999f, reduction = 0.0f;
};
}
