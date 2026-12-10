#pragma once
#include "Safety.h"
#include <array>

namespace resonanz {
// Modal physical model: three damped acoustic modes of a simplified closed/open tube.
// Mode frequencies follow f_n = (2n+1)c/(4L); the voice drives the resonators.
// It is an acoustic coloration model, not a full articulatory synthesis model.
class VocalTract {
public:
    void prepare(double rate) noexcept { sampleRate = std::max(8000.0, rate); setLength(17.0f); reset(); }
    void reset() noexcept { for (auto& channel : modes) for (auto& mode : channel) mode.y1 = mode.y2 = 0; }
    void setLength(float centimetres) noexcept {
        float length = std::isfinite(centimetres) ? std::clamp(centimetres, 12.0f, 24.0f) : 17.0f;
        for (int n = 0; n < 3; ++n) {
            double frequency = std::min((2 * n + 1) * 343.0 / (4 * length * 0.01), sampleRate * 0.4);
            double radius = std::exp(-3.141592653589793 * (100.0 + n * 75.0) / sampleRate);
            coefficients[static_cast<size_t>(n)] = {static_cast<float>(2 * radius * std::cos(2 * 3.141592653589793 * frequency / sampleRate)), static_cast<float>(radius * radius), static_cast<float>(1 - radius)};
        }
    }
    float process(int channel, float x, float amount) noexcept {
        if (channel < 0 || channel >= 2) return finiteSample(x);
        x = finiteSample(x);
        float wet = 0;
        for (size_t n = 0; n < 3; ++n) {
            auto& mode = modes[static_cast<size_t>(channel)][n];
            const auto& c = coefficients[n];
            float y = finiteSample(c.drive * x + c.feedback * mode.y1 - c.radiusSquared * mode.y2);
            mode.y2 = mode.y1; mode.y1 = y;
            wet += y / static_cast<float>(n + 1);
        }
        const float mix = std::isfinite(amount) ? std::clamp(amount, 0.0f, 0.35f) : 0;
        return finiteSample(x * (1 - mix) + wet * mix);
    }
private:
    struct State { float y1 = 0, y2 = 0; };
    struct Coeff { float feedback = 0, radiusSquared = 0, drive = 0; };
    std::array<std::array<State, 3>, 2> modes {};
    std::array<Coeff, 3> coefficients {};
    double sampleRate = 48000;
};
}
