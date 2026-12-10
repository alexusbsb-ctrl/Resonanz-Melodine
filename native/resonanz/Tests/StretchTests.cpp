#include <signalsmith-stretch/signalsmith-stretch.h>
#include "Pitch.h"
#include <array>
#include <iostream>
#include <stdexcept>

int main() {
    constexpr int block = 256;
    constexpr double rate = 48000;
    signalsmith::stretch::SignalsmithStretch<float> stretch;
    stretch.configure(1, 1920, 480, true);
    stretch.setTransposeSemitones(12);
    std::array<float, block> input {}, output {};
    const float* inputs[] {input.data()}; float* outputs[] {output.data()};
    resonanz::PitchDetector detector; detector.prepare(rate);
    for (int offset = 0; offset < 48000; offset += block) {
        for (int i = 0; i < block; ++i) input[static_cast<size_t>(i)] = 0.3f * std::sin(static_cast<float>(2 * 3.141592653589793 * 220 * (offset + i) / rate));
        stretch.process(inputs, block, outputs, block);
        for (float x : output) {
            if (!std::isfinite(x)) throw std::runtime_error("Pitch shifter produced nonfinite audio");
            detector.push(x);
        }
    }
    if (std::abs(detector.frequency() - 440.0f) >= 3.0f) throw std::runtime_error("+12 semitones must shift 220 Hz to 440 Hz within 3 Hz");
    std::cout << "PASS: Signalsmith Stretch 220 Hz -> " << detector.frequency() << " Hz; latency " << stretch.inputLatency() + stretch.outputLatency() << " samples\n";
}