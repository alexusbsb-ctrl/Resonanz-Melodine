#pragma once
#include "DspUtil.h"
#include <vector>
#include <algorithm>
namespace rs {
// Cadeia de protecao: NaN/Inf -> DC block -> limiter lookahead -> soft clip tanh -> clamp +-1
class SafetyLimiter {
public:
    void prepare (float sr, int channels) {
        la = std::max (16, (int) (0.0015f * sr));
        buf.assign ((size_t) channels, std::vector<float> ((size_t) la, 0.0f));
        dcX.assign ((size_t) channels, 0.0f); dcY.assign ((size_t) channels, 0.0f);
        rel = std::exp (-1.0f / (0.08f * sr)); gain = 1; pos = 0;
    }
    int latency() const { return la; }
    void setCeilingDb (float db) { ceiling = std::pow (10.0f, db / 20.0f); }
    void setEnabled (bool e) { enabled = e; }
    void process (float* const* ch, int numCh, int n) noexcept {
        for (int i = 0; i < n; ++i) {
            float peak = 0;
            for (int c = 0; c < numCh; ++c) {
                float x = ch[c][i];
                if (! std::isfinite (x)) x = 0;
                float y = x - dcX[(size_t) c] + 0.9995f * dcY[(size_t) c];
                dcX[(size_t) c] = x; dcY[(size_t) c] = sanitize (y);
                buf[(size_t) c][(size_t) pos] = y;
                for (float s : buf[(size_t) c]) peak = std::max (peak, std::fabs (s));
            }
            float target = (enabled && peak > ceiling) ? ceiling / peak : 1.0f;
            gain = target < gain ? target : target + rel * (gain - target);
            int rd = (pos + 1) % la;
            for (int c = 0; c < numCh; ++c) {
                float y = buf[(size_t) c][(size_t) rd] * gain;
                if (enabled) y = ceiling * std::tanh (y / ceiling * 0.98f) / std::tanh (0.98f);
                y = sanitize (y);
                ch[c][i] = std::clamp (y, -1.0f, 1.0f);
            }
            pos = rd;
        }
    }
private:
    std::vector<std::vector<float>> buf; std::vector<float> dcX, dcY;
    int la = 64, pos = 0; float rel = 0.999f, gain = 1, ceiling = 0.966f; bool enabled = true;
};
}
