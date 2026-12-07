#pragma once
#include <cmath>
#include <random>

namespace reed_detail
{
    constexpr double kPi = 3.14159265358979323846;
}

// Modelo físico de palheta livre (free reed) acoplada a câmara de ar.
// Palheta: oscilador massa-mola amortecido excitado pela diferença de pressão.
// Fluxo de ar pela fenda (Bernoulli): u = w * h(x) * sqrt(2|dp|/rho) * sign(dp).
// Som radiado ~ derivada do fluxo (monopolo), filtrado pela câmara.
struct FreeReed
{
    double fs = 48000, w0 = 0, zeta = 0.004, x = 0, v = 0, pc = 0, lastU = 0;
    double chamberC = 0.9;   // compliância/acoplamento da câmara
    void setFreq (double f, double sr) { fs = sr; w0 = 2.0 * reed_detail::kPi * f; }
    void reset() { x = v = pc = lastU = 0; }
    inline double tick (double pBellows)
    {
        const double dt = 1.0 / fs;
        double dp = pBellows - pc;                        // queda de pressão na palheta
        double force = dp * 0.6;                          // pressão -> força normalizada
        double a = force - 2.0 * zeta * w0 * v - w0 * w0 * x;
        v += a * dt; x += v * dt;                         // Euler simplético (estável)
        // limite físico: a palheta bate/atravessa a fenda (não-linearidade suave)
        double xn = x * w0 * w0 * 0.08;
        double gap = 0.02 + std::fabs (std::tanh (xn));   // abertura efetiva da fenda
        if (x * w0 * w0 * 0.08 < -0.0) gap *= 0.85;       // assimetria do deslocamento
        double u = gap * std::sqrt (std::fabs (dp) + 1e-9) * (dp >= 0 ? 1.0 : -1.0);
        pc += (u - pc * 0.02) * chamberC * dt * 2000.0;   // câmara da palheta (integrador com perda)
        double out = (u - lastU) * fs * 0.0005;           // radiação ~ du/dt
        lastU = u;
        return out;
    }
};

struct Biquad
{
    double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    void bandpass (double f, double q, double fs)
    {
        double w = 2*reed_detail::kPi*f/fs, al = std::sin(w)/(2*q), c = std::cos(w), a0 = 1+al;
        b0 = al/a0; b1 = 0; b2 = -al/a0; a1 = -2*c/a0; a2 = (1-al)/a0;
    }
    void lowpass (double f, double q, double fs)
    {
        double w = 2*reed_detail::kPi*f/fs, al = std::sin(w)/(2*q), c = std::cos(w), a0 = 1+al;
        b0 = (1-c)/2/a0; b1 = (1-c)/a0; b2 = b0; a1 = -2*c/a0; a2 = (1-al)/a0;
    }
    inline double tick (double in)
    { double y = b0*in + z1; z1 = b1*in - a1*y + z2; z2 = b2*in - a2*y; return y; }
};
