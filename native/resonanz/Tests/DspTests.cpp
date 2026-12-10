#include "Safety.h"
#include "Pitch.h"
#include "VocalTract.h"
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

void require(bool condition, const char* name) { if (!condition) throw std::runtime_error(name); }
int main() {
    using namespace resonanz;
    require(finiteSample(std::numeric_limits<float>::quiet_NaN()) == 0, "NaN must become silence");
    require(finiteSample(std::numeric_limits<float>::infinity()) == 0, "Infinity must become silence");
    require(finiteSample(std::numeric_limits<float>::denorm_min()) == 0, "Denormals must become silence");
    require(finiteSample(0.5f) == 0.5f, "Ordinary audio must survive");
    for (double rate : {44100.0, 48000.0, 96000.0, 192000.0}) {
        SafetyOutput safety; safety.prepare(rate);
        std::vector<float> left(16384), right(16384);
        for (size_t i = 0; i < left.size(); ++i) { left[i] = i % 2 ? 100.0f : -100.0f; right[i] = left[i] * 0.5f; }
        left[5] = std::numeric_limits<float>::quiet_NaN(); right[7] = std::numeric_limits<float>::infinity();
        left[9] = std::numeric_limits<float>::denorm_min();
        float* channels[] {left.data(), right.data()};
        safety.process(channels, 2, static_cast<int>(left.size()), -1);
        const float limit = std::pow(10.0f, -1.0f / 20.0f);
        for (size_t i = 0; i < left.size(); ++i) {
            require(std::isfinite(left[i]) && std::isfinite(right[i]), "Limiter output must be finite");
            require(std::abs(left[i]) <= limit && std::abs(right[i]) <= limit, "Limiter/clipper must respect -1 dBFS ceiling");
            require(std::fpclassify(left[i]) != FP_SUBNORMAL, "Output must have no denormals");
        }
        require(left[5] == 0 && right[7] == 0 && left[9] == 0, "Invalid output samples must be zero");
        PitchDetector detector; detector.prepare(rate);
        for (int i = 0; i < static_cast<int>(rate * 0.3); ++i) detector.push(0.3f * std::sin(static_cast<float>(2 * 3.141592653589793 * 220 * i / rate)));
        require(std::abs(detector.frequency() - 220) < 2, "YIN must detect 220 Hz within 2 Hz");
        detector.reset();
        for (int i = 0; i < static_cast<int>(rate * 0.3); ++i) detector.push(0.3f * std::sin(static_cast<float>(2 * 3.141592653589793 * 80 * i / rate)));
        require(std::abs(detector.frequency() - 80) < 2, "YIN must detect low voice at 80 Hz at every supported test rate");
        detector.reset(); for (int i = 0; i < 8192; ++i) detector.push(0);
        require(detector.frequency() == 0, "Silence must be unvoiced");
        VocalTract model; model.prepare(rate);
        for (float length : {12.0f, 17.0f, 24.0f}) {
            model.setLength(length);
            for (int i = 0; i < 100000; ++i) {
                float x = i == 0 ? 1.0f : 0.0f;
                require(std::isfinite(model.process(0, x, 0.35f)), "Physical model must remain stable");
            }
        }
    }
    require(nearestScaleNote(61.1f, 0, 1) == 62, "C major must correct C sharp upward to D");
    require(nearestScaleNote(63.1f, 0, 2) == 63, "C minor must preserve E flat");
    require(nearestScaleNote(69.4f, 0, 0) == 69, "Chromatic must round to nearest semitone");
    std::cout << "PASS: NaN, infinity, denormals, linked limiter/clipper, YIN, scales, physical model (44.1/48/96/192 kHz)\n";
}
