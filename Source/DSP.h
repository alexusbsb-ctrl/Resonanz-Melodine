#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstring>

namespace rm {

static inline float sanitize (float x) noexcept
{
    if (! std::isfinite (x)) return 0.0f;           // NaN / Inf -> 0
    if (std::fabs (x) < 1.0e-20f) return 0.0f;      // flush denormals
    return x;
}

// ---------- Pitch detector (YIN, simplified) ----------
class PitchDetector
{
public:
    void prepare (double sr)
    {
        fs = sr; size = (int) std::pow (2.0, std::ceil (std::log2 (sr * 0.04)));
        buf.assign ((size_t) size, 0.0f); diff.assign ((size_t) size / 2, 0.0f); pos = 0; hop = 0; freq = 0.0f;
    }
    void push (float x)
    {
        buf[(size_t) pos] = x; pos = (pos + 1) % size;
        if (++hop >= size / 4) { hop = 0; analyse(); }
    }
    float getFrequency() const noexcept { return freq; }
private:
    void analyse()
    {
        const int W = size / 2; double energy = 0;
        for (int i = 0; i < size; ++i) energy += buf[(size_t) i] * buf[(size_t) i];
        if (energy / size < 1.0e-6) { freq = 0.0f; return; }
        auto s = [&] (int i) { return buf[(size_t) ((pos + i) % size)]; };
        const int minLag = std::max (2, (int) (fs / 1000.0)), maxLag = std::min (W - 1, (int) (fs / 60.0));
        diff[0] = 1.0f; double run = 0;
        for (int t = 1; t <= maxLag; ++t)
        {
            double d = 0;
            for (int i = 0; i < W; i += 2) { float v = s (i) - s (i + t); d += v * v; }
            run += d; diff[(size_t) t] = run > 0 ? (float) (d * t / run) : 1.0f;
        }
        int best = -1;
        for (int t = minLag; t < maxLag; ++t)
            if (diff[(size_t) t] < 0.15f) { while (t + 1 < maxLag && diff[(size_t) t + 1] < diff[(size_t) t]) ++t; best = t; break; }
        if (best < 0) { freq = 0.0f; return; }
        float a = diff[(size_t) best - 1], b = diff[(size_t) best], c = diff[(size_t) best + 1];
        float den = a - 2 * b + c, off = std::fabs (den) > 1e-9f ? 0.5f * (a - c) / den : 0.0f;
        freq = (float) (fs / (best + off));
    }
    double fs = 44100; int size = 2048, pos = 0, hop = 0; float freq = 0;
    std::vector<float> buf, diff;
};

// ---------- Granular dual-tap pitch shifter ----------
class PitchShifter
{
public:
    void prepare (double sr) { len = (int) (sr * 0.1); line.assign ((size_t) len, 0.0f); w = 0; phase = 0; win = (float) (sr * 0.04); }
    float process (float x, float ratio)
    {
        line[(size_t) w] = x;
        phase += (1.0f - ratio); if (phase < 0) phase += win; if (phase >= win) phase -= win;
        float p2 = phase + win * 0.5f; if (p2 >= win) p2 -= win;
        float g1 = std::sin (3.14159265f * phase / win), g2 = std::sin (3.14159265f * p2 / win);
        float y = read (phase + 2.0f) * g1 * g1 + read (p2 + 2.0f) * g2 * g2;
        w = (w + 1) % len; return y;
    }
private:
    float read (float d) const
    {
        float r = (float) w - d; while (r < 0) r += (float) len;
        int i0 = (int) r; float f = r - (float) i0; int i1 = (i0 + 1) % len;
        return line[(size_t) i0] + f * (line[(size_t) i1] - line[(size_t) i0]);
    }
    std::vector<float> line; int len = 4410, w = 0; float phase = 0, win = 1764;
};

// ---------- Physical model: damped digital waveguide (string / tube) ----------
class Waveguide
{
public:
    void prepare (double sr) { fs = sr; line.assign ((size_t) (sr / 20.0) + 4, 0.0f); w = 0; lp = 0; ap = 0; apIn = 0; }
    void setFrequency (float f) { if (f > 20.0f) delay = std::clamp ((float) fs / f, 2.0f, (float) line.size() - 3); }
    float process (float excite, float decay, float bright, float dispersion)
    {
        float r = (float) w - delay; while (r < 0) r += (float) line.size();
        int i0 = (int) r; float fr = r - (float) i0; int i1 = (i0 + 1) % (int) line.size();
        float out = line[(size_t) i0] + fr * (line[(size_t) i1] - line[(size_t) i0]);
        lp += bright * (out - lp);                                   // loss filter
        float y = dispersion * (lp - ap) + apIn; apIn = lp; ap = y;  // allpass dispersion (stiffness)
        line[(size_t) w] = sanitize (excite + decay * y);
        w = (w + 1) % (int) line.size();
        return out;
    }
private:
    double fs = 44100; std::vector<float> line; int w = 0; float delay = 100, lp = 0, ap = 0, apIn = 0;
};

// ---------- Safety: soft clipper + look-ahead-free peak limiter ----------
class SafetyLimiter
{
public:
    void prepare (double sr) { rel = (float) std::exp (-1.0 / (0.08 * sr)); env = 1.0f; }
    float process (float x, float ceiling) noexcept
    {
        x = sanitize (x);
        float a = std::fabs (x), target = a > ceiling ? ceiling / a : 1.0f;
        env = target < env ? target : target + rel * (env - target);   // instant attack, smooth release
        float y = x * env;
        y = ceiling * std::tanh (y / ceiling * 1.2f) / std::tanh (1.2f); // soft clip
        y = std::clamp (y, -ceiling, ceiling);                          // hard safety clip
        return sanitize (y);
    }
private:
    float env = 1.0f, rel = 0.999f;
};

} // namespace rm
