#pragma once
#include "DspUtil.h"
namespace rs {
// Caixa de madeira + grade: banco de ressonancias formantes e pequena reverberacao de caixa (estereo).
class BodyResonator {
public:
    void prepare (float sr) {
        static const float f[nb] = { 180, 420, 950, 1850, 3100, 4700 };
        static const float q[nb] = { 2.5f, 3.0f, 4.0f, 4.5f, 5.0f, 4.0f };
        for (int i = 0; i < nb; ++i) { bL[i].setBandpass (f[i], q[i], sr); bR[i].setBandpass (f[i] * 1.03f, q[i], sr); }
        grille.setCutoff (6500.0f, sr);
        dL = (int) (0.0131f * sr); dR = (int) (0.0173f * sr);
        for (auto& s : bufL) s = 0; for (auto& s : bufR) s = 0; idx = 0;
    }
    void setAmount (float a) { amt = a; }
    void process (float in, float& outL, float& outR) noexcept {
        static const float g[nb] = { 0.9f, 0.8f, 0.6f, 0.45f, 0.3f, 0.2f };
        float rl = 0, rr = 0;
        for (int i = 0; i < nb; ++i) { rl += g[i] * bL[i].process (in); rr += g[i] * bR[i].process (in); }
        float dry = grille.process (in);
        float l = dry + amt * 1.6f * rl, r = dry + amt * 1.6f * rr;
        // caixa: duas linhas de atraso cruzadas curtas
        float eL = bufL[(idx - dL + N) % N], eR = bufR[(idx - dR + N) % N];
        bufL[idx] = sanitize (l + 0.35f * eR); bufR[idx] = sanitize (r + 0.35f * eL);
        idx = (idx + 1) % N;
        outL = l + amt * 0.25f * eL; outR = r + amt * 0.25f * eR;
    }
private:
    static constexpr int nb = 6, N = 8192;
    Biquad bL[nb], bR[nb]; OnePole grille; float amt = 0.5f;
    float bufL[N] {}, bufR[N] {}; int idx = 0, dL = 500, dR = 700;
};
}
