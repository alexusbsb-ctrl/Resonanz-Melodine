#pragma once
#define _USE_MATH_DEFINES
#include <cmath>
#include <algorithm>
// Modelo fisico de palheta livre (free reed) de sanfona.
// Palheta = oscilador massa-mola com amortecimento; o fluxo de ar do fole
// injeta energia (amortecimento negativo dependente da pressao, Bernoulli),
// saturando de forma nao-linear. O som irradiado e o fluxo volumetrico
// u = A(y) * sqrt(p), com area de abertura dependente do deslocamento.
struct FreeReed
{
    double y = 0, v = 0, w = 0, zeta = 0.002, k = 1.0 / 44100.0;
    void prepare (double fs, double freq, double detuneCents)
    {
        k = 1.0 / (fs * 2.0); // 2 sub-passos por amostra
        w = 2.0 * 3.14159265358979323846 * freq * std::pow (2.0, detuneCents / 1200.0);
        y = 1e-3; v = 0;
    }
    float tick (double pressure)
    {
        double u = 0;
        for (int s = 0; s < 2; ++s)
        {
            const double mu = 2.0 * zeta * w - 0.06 * w * pressure * (1.0 - y * y * 4.0);
            v += k * (-w * w * y - mu * v);   // Euler semi-implicito (simpletico)
            y += k * v;
            y = std::clamp (y, -1.0, 1.0);
            const double area = 0.02 + std::abs (y);           // fenda da palheta
            u += area * std::sqrt (std::max (0.0, pressure)) * (y >= 0 ? 1.0 : -0.6);
        }
        return (float) (u * 0.5);
    }
};
