#include "dsp/BodyResonator.h"

#include <cmath>
#include <iostream>

namespace {
constexpr int bandCount = 6;
constexpr float sampleRate = 48000.0f;
constexpr int sampleCount = 4096;
constexpr float tolerance = 1.0e-6f;

class DirectBodyReference {
public:
    void prepare() {
        static const float frequencies[bandCount] = { 180, 420, 950, 1850, 3100, 4700 };
        static const float qualities[bandCount] = { 2.5f, 3.0f, 4.0f, 4.5f, 5.0f, 4.0f };
        for (int i = 0; i < bandCount; ++i) {
            left[i].setBandpass (frequencies[i], qualities[i], sampleRate);
            right[i].setBandpass (frequencies[i] * 1.03f, qualities[i], sampleRate);
        }
        grille.setCutoff (6500.0f, sampleRate);
    }

    void process (float input, float amount, float& outL, float& outR) {
        static const float gains[bandCount] = { 0.9f, 0.8f, 0.6f, 0.45f, 0.3f, 0.2f };
        float resonanceL = 0;
        float resonanceR = 0;
        for (int i = 0; i < bandCount; ++i) {
            resonanceL += gains[i] * left[i].process (input);
            resonanceR += gains[i] * right[i].process (input);
        }
        const float dry = grille.process (input);
        outL = dry + amount * 1.6f * resonanceL;
        outR = dry + amount * 1.6f * resonanceR;
    }

private:
    rs::Biquad left[bandCount];
    rs::Biquad right[bandCount];
    rs::OnePole grille;
};

float testInput (int index) {
    return index == 0 ? 1.0f : 0.0f;
}

bool bodyAtZeroOutputsOnlyDrySignal() {
    rs::BodyResonator body;
    rs::OnePole dryReference;
    body.prepare (sampleRate);
    body.setAmount (0.0f);
    dryReference.setCutoff (6500.0f, sampleRate);

    for (int i = 0; i < sampleCount; ++i) {
        const float input = testInput (i);
        const float expected = dryReference.process (input);
        float actualL = 0;
        float actualR = 0;
        body.process (input, actualL, actualR);
        if (std::fabs (actualL - expected) > tolerance || std::fabs (actualR - expected) > tolerance) {
            std::cerr << "Corpo em zero alterou o sinal direto na amostra " << i << ".\n";
            return false;
        }
    }
    return true;
}

bool bodyAtMaximumHasNoDelayedCopies() {
    rs::BodyResonator body;
    DirectBodyReference reference;
    body.prepare (sampleRate);
    body.setAmount (1.0f);
    reference.prepare();

    for (int i = 0; i < sampleCount; ++i) {
        const float input = testInput (i);
        float expectedL = 0;
        float expectedR = 0;
        float actualL = 0;
        float actualR = 0;
        reference.process (input, 1.0f, expectedL, expectedR);
        body.process (input, actualL, actualR);
        if (std::fabs (actualL - expectedL) > tolerance || std::fabs (actualR - expectedR) > tolerance) {
            std::cerr << "Copia atrasada detectada na amostra " << i
                      << " (" << (1000.0f * static_cast<float> (i) / sampleRate) << " ms).\n";
            return false;
        }
    }
    return true;
}

bool bodyOutputRemainsFinite() {
    for (const float amount : { 0.0f, 0.5f, 1.0f }) {
        rs::BodyResonator body;
        body.prepare (sampleRate);
        body.setAmount (amount);
        for (int i = 0; i < sampleCount; ++i) {
            float outL = 0;
            float outR = 0;
            body.process (testInput (i), outL, outR);
            if (! std::isfinite (outL) || ! std::isfinite (outR)) {
                std::cerr << "Saida nao finita com Corpo em " << amount << ".\n";
                return false;
            }
        }
    }
    return true;
}
} // namespace

int main() {
    int failures = 0;
    const struct {
        const char* name;
        bool (*run)();
    } tests[] = {
        { "Corpo em zero mantem apenas o sinal direto", bodyAtZeroOutputsOnlyDrySignal },
        { "Corpo maximo nao produz copias atrasadas", bodyAtMaximumHasNoDelayedCopies },
        { "Saida permanece finita em todos os niveis de Corpo", bodyOutputRemainsFinite },
    };

    for (const auto& test : tests) {
        const bool passed = test.run();
        std::cout << (passed ? "PASS: " : "FAIL: ") << test.name << '\n';
        if (! passed)
            ++failures;
    }
    return failures == 0 ? 0 : 1;
}
