#pragma once
#include "DspUtil.h"
namespace rs {
// Fole: pressao suavizada + turbulencia (ruido de ar) e leve tremor de mao.
class Bellows {
public:
    void prepare (float sr_) { sr = sr_; lp.setCutoff (8.0f, sr); nlp.setCutoff (1800.0f, sr); phase = 0; }
    void setTarget (float p) { target = p; }
    void setNoise (float n) { noiseAmt = n; }
    float pressure() const { return cur; }
    float noise() const { return lastNoise; }
    void tick() noexcept {
        phase += 2 * kPi * 4.7f / sr; if (phase > 2 * kPi) phase -= 2 * kPi;
        float trem = 1.0f + 0.008f * std::sin (phase);
        cur = lp.process (target) * trem;
        lastNoise = nlp.process (rng.next()) * noiseAmt * cur;
    }
private:
    float sr = 44100, target = 0.7f, cur = 0, noiseAmt = 0.1f, lastNoise = 0, phase = 0;
    OnePole lp, nlp; Noise rng;
};
}
