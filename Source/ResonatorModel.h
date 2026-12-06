#pragma once
#include <cmath>
#include <algorithm>

// Physical model: a damped mass-spring membrane (2nd-order mechanical oscillator)
//   m x'' + c x' + k x = F(t)
// discretised with the energy-preserving trapezoidal (TPT/SVF) scheme.
// The membrane is "excited" by the input; its stored energy (kinetic + potential)
// rises sharply only when the signal carries energy at its resonance,
// which is how sibilance is detected. The band-pass velocity output is the
// sibilant component that gets attenuated.
struct MembraneResonator
{
    double g = 0, k = 0, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;

    void set (double sampleRate, double freqHz, double q)
    {
        g  = std::tan (3.14159265358979323846 * std::min (freqHz, 0.45 * sampleRate) / sampleRate);
        k  = 1.0 / q;                       // damping c / sqrt(k*m)
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void reset() { ic1 = ic2 = 0; }

    // returns velocity (band-pass) ; outputs displacement (low-pass) for energy
    inline double process (double x, double& displacement)
    {
        const double v3 = x - ic2;
        const double v1 = a1 * ic1 + a2 * v3;
        const double v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0 * v1 - ic1;
        ic2 = 2.0 * v2 - ic2;
        displacement = v2;
        return v1;
    }
};

inline bool isBad (double v) { return ! std::isfinite (v); }
