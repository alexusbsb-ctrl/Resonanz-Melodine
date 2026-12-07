#pragma once
#include "DspUtil.h"
namespace rs {
// Palheta livre: oscilador massa-mola auto-oscilante excitado pela pressao do fole.
// Deslocamento x passa pela fenda; o fluxo de ar depende da abertura (nao linear, assimetrico).
class Reed {
public:
    void prepare (float sampleRate) { sr = sampleRate; reset(); }
    void reset() { x = 0.001f; v = 0; dc = 0; }
    void setFrequency (float f) { w = 2.0f * kPi * f; float dt = 1.0f / sr; wdt = w * dt; }
    // pressure: 0..1
    float process (float pressure) noexcept {
        const float dt = 1.0f / sr;
        // amortecimento negativo proporcional a pressao (excitacao), limitado por termo cubico
        const float drive = 0.06f * pressure - 0.004f;
        const float acc = -w * w * x + w * (drive * 2.0f * (1.0f - 1.6f * x * x)) * v / (1.0f + std::fabs (v / (w + 1.0f)));
        v = sanitize (v + acc * dt);
        x = sanitize (x + v * dt);
        if (x > 1.2f) { x = 1.2f; v *= -0.3f; } else if (x < -1.2f) { x = -1.2f; v *= -0.3f; }
        // abertura efetiva da fenda: palheta assimetrica (lado de ataque abre mais)
        float open = x > 0 ? x : 0.35f * -x;
        float flow = pressure * open * (1.0f + 0.25f * x);
        dc = sanitize (dc + 0.0005f * (flow - dc));
        return flow - dc;
    }
private:
    float sr = 44100, w = 1000, wdt = 0, x = 0, v = 0, dc = 0;
};
}
