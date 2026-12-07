#pragma once
#include "DspUtil.h"
namespace rs {
// Caixa de madeira + grade: ressonancias formantes estereo, sem atrasos ou reverberacao.
class BodyResonator {
public:
    void prepare (float sr) {
        static const float f[nb] = { 180, 420, 950, 1850, 3100, 4700 };
        static const float q[nb] = { 2.5f, 3.0f, 4.0f, 4.5f, 5.0f, 4.0f };
        for (int i = 0; i < nb; ++i) {
            bL[i].setBandpass (f[i], q[i], sr);
            bR[i].setBandpass (f[i] * 1.03f, q[i], sr);
            bL[i].reset();
            bR[i].reset();
        }
        grille.setCutoff (6500.0f, sr);
        grille.reset();
    }
    void setAmount (float a) { amt = a; }
    void process (float in, float& outL, float& outR) noexcept {
        static const float g[nb] = { 0.9f, 0.8f, 0.6f, 0.45f, 0.3f, 0.2f };
        float rl = 0, rr = 0;
        for (int i = 0; i < nb; ++i) { rl += g[i] * bL[i].process (in); rr += g[i] * bR[i].process (in); }
        float dry = grille.process (in);
        outL = dry + amt * 1.6f * rl;
        outR = dry + amt * 1.6f * rr;
    }
private:
    static constexpr int nb = 6;
    Biquad bL[nb], bR[nb]; OnePole grille; float amt = 0.5f;
};
}
