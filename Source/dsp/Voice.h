#pragma once
#include "Reed.h"
#include <cmath>
namespace rs {
// Registros: quais palhetas soam (16', 8' central, 8' baixo, 8' alto, 4')
struct Register { bool r16, m, l, h, r4; };
inline Register registerFor (int i) {
    switch (i) {
        case 0: return { true,  true,  false, false, false }; // Bandoneon
        case 1: return { true,  true,  true,  true,  true  }; // Master
        case 2: return { false, true,  true,  true,  false }; // Musette
        case 3: return { false, true,  false, false, false }; // Clarinete
        default:return { false, false, false, false, true  }; // Piccolo
    }
}
class Voice {
public:
    void prepare (float sr_) { sr = sr_; for (auto& r : reeds) r.prepare (sr); chamber.setBandpass (1000, 0.8f, sr); }
    void start (int note_, float vel, const Register& reg_, float detuneCents) {
        note = note_; velocity = vel; reg = reg_; active = true; releasing = false;
        float f = 440.0f * std::pow (2.0f, (note - 69) / 12.0f);
        float d = std::pow (2.0f, detuneCents / 1200.0f);
        reeds[0].setFrequency (f * 0.5f); reeds[1].setFrequency (f);
        reeds[2].setFrequency (f / d);  reeds[3].setFrequency (f * d); reeds[4].setFrequency (f * 2.0f);
        for (auto& r : reeds) r.reset();
        chamber.setBandpass (std::fmin (f * 3.0f, sr * 0.4f), 0.7f, sr);
        age = 0;
    }
    void release() { releasing = true; }
    bool isActive() const { return active; }
    int  getNote() const { return note; }
    bool isReleasing() const { return releasing; }
    int  getAge() const { return age; }
    void kill() { active = false; env = 0; }
    float process (float pressure, float airNoise, float atk, float rel) noexcept {
        float target = releasing ? 0.0f : 1.0f;
        float coef = releasing ? rel : atk;
        env = sanitize (env + coef * (target - env));
        if (releasing && env < 1.0e-4f) { active = false; return 0; }
        ++age;
        float p = pressure * (0.55f + 0.45f * velocity) * env + airNoise * 0.3f;
        float s = 0;
        if (reg.r16) s += 0.9f * reeds[0].process (p);
        if (reg.m)   s += reeds[1].process (p);
        if (reg.l)   s += 0.8f * reeds[2].process (p);
        if (reg.h)   s += 0.8f * reeds[3].process (p);
        if (reg.r4)  s += 0.6f * reeds[4].process (p);
        s = s * 0.7f + 0.3f * chamber.process (s);
        float out = sanitize (s * 0.6f);
        if (! std::isfinite (out)) { kill(); return 0; }
        return out;
    }
private:
    Reed reeds[5]; Biquad chamber; Register reg {};
    float sr = 44100, velocity = 1, env = 0; int note = -1, age = 0; bool active = false, releasing = false;
};
}
