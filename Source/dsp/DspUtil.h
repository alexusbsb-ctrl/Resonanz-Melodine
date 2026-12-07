#pragma once
#include <cmath>
#include <cstdint>
namespace rs {
constexpr float kPi = 3.14159265358979f;
// Zera denormals/NaN/Inf em variaveis de estado.
inline float sanitize (float x) noexcept {
    if (! std::isfinite (x)) return 0.0f;
    return std::fabs (x) < 1.0e-20f ? 0.0f : x;
}
struct Noise { // xorshift branco [-1,1]
    uint32_t s = 22222u;
    float next() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) s * (2.0f / 4294967295.0f) - 1.0f; }
};
struct OnePole { // passa-baixas simples
    float a = 0, z = 0;
    void setCutoff (float fc, float sr) noexcept { a = std::exp (-2.0f * kPi * fc / sr); }
    float process (float x) noexcept { z = sanitize (x + a * (z - x)); return z; }
    void reset() noexcept { z = 0; }
};
struct Biquad { // bandpass/peak RBJ
    float b0=0,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    void setBandpass (float f, float q, float sr) noexcept {
        float w = 2*kPi*f/sr, al = std::sin (w)/(2*q), a0 = 1+al;
        b0 = al/a0; b1 = 0; b2 = -al/a0; a1 = -2*std::cos (w)/a0; a2 = (1-al)/a0;
    }
    float process (float x) noexcept {
        float y = b0*x + z1; z1 = sanitize (b1*x - a1*y + z2); z2 = sanitize (b2*x - a2*y); return y;
    }
    void reset() noexcept { z1 = z2 = 0; }
};
}
