#include "audio/synth.h"

#include <cmath>

#include "audio/dsp.h"

namespace g2::audio {

float midiHz(float midi) { return midiToHz(midi); }

namespace {

using Buf = std::vector<float>;
constexpr double kTau = 6.283185307179586;

Buf buffer(float seconds, int rate) { return Buf(size_t(seconds * float(rate)) + 1, 0.0f); }

void normalize(Buf& b, float peak) {
    float m = 0;
    for (float v : b) m = std::fmax(m, std::fabs(v));
    if (m <= 0) return;
    const float k = peak / m;
    for (float& v : b) v *= k;
}

// The last few milliseconds fade to silence, so no sound ends on a step.
void fadeTail(Buf& b, float R, float ms = 12.0f) {
    const size_t n = minv(b.size(), size_t(ms * 0.001f * R));
    for (size_t i = 0; i < n; ++i) b[b.size() - 1 - i] *= float(i) / float(n);
}

void mixIn(Buf& b, const Buf& c, float gain) {
    for (size_t i = 0; i < b.size() && i < c.size(); ++i) b[i] += c[i] * gain;
}

// Saturation after normalizing to 1: the louder k, the denser (a body a phone's small speaker can still carry).
void drive(Buf& b, float k) {
    normalize(b, 1.0f);
    for (float& v : b) v = softClip(v * k);
}

inline float envAD(float t, float a, float d) { return (t < a ? t / a : 1.0f) * std::exp(-t / d); }

// An attack then an exponential decay, a sample at a time (no exp per sample).
struct EnvAD {
    float a, e = 1, k;
    int n = 0, na;
    EnvAD(float att, float dec, float R) : a(att), k(std::exp(-1.0f / (dec * R))), na(maxv(1, int(att * R))) {}
    float next() {
        const float v = (n < na ? float(n) / float(na) : 1.0f) * e;
        ++n;
        e *= k;
        return v;
    }
};
inline float tsin(double ph) { return sines().at(float(ph - std::floor(ph))); }

// The span a layer starting at `start` with attack a and decay d is worth computing (down 60 dB).
inline size_t layerEnd(const Buf& b, float R, float start, float a, float d) {
    return minv(b.size(), size_t((start + a + 7.0f * d) * R));
}

// A sine gliding from f0 toward f1 (time constant tau), attack a, decay d, from `start` seconds.
void sweep(Buf& b, float R, float f0, float f1, float tau, float a, float d, float start, float gain) {
    double ph = 0;
    const size_t s0 = size_t(start * R), end = layerEnd(b, R, start, a, d);
    EnvAD env(a, d, R);
    float g = 1.0f;
    const float gk = std::exp(-1.0f / (tau * R));
    for (size_t i = s0; i < end; ++i) {
        ph += double(f1 + (f0 - f1) * g) / double(R);
        g *= gk;
        b[i] += gain * tsin(ph) * env.next();
    }
}

// Two-operator FM: a carrier at f, a modulator at f x ratio whose index falls from i0 (time constant tauI): bells,
// glass, metal and mallets by the ratio.
void fm(Buf& b, float R, float f, float ratio, float i0, float tauI, float a, float d, float start, float gain) {
    double pc = 0, pm = 0;
    const size_t s0 = size_t(start * R), end = layerEnd(b, R, start, a, d);
    EnvAD env(a, d, R);
    float idx = i0 / float(kTau);  // in cycles
    const float ik = std::exp(-1.0f / (tauI * R));
    for (size_t i = s0; i < end; ++i) {
        b[i] += gain * tsin(pc + double(idx * tsin(pm))) * env.next();
        idx *= ik;
        pc += double(f) / double(R);
        pm += double(f * ratio) / double(R);
    }
}

enum { kLow, kBand, kHigh };
// Noise through a state-variable filter whose cutoff glides from fc0 toward fc1 (time constant tau).
void noise(Buf& b, float R, int mode, float fc0, float fc1, float tau, float q, float a, float d, float start, float gain, u32 seed) {
    Noise n;
    n.s = seed * 2654435761u + 1u;
    Svf f;
    const size_t s0 = size_t(start * R), end = layerEnd(b, R, start, a, d);
    EnvAD env(a, d, R);
    float g = 1.0f;
    const float gk16 = std::exp(-16.0f / (tau * R));
    for (size_t i = s0; i < end; ++i) {
        if (((i - s0) & 15) == 0) {
            f.set(fc1 + (fc0 - fc1) * g, q, R);
            g *= gk16;
        }
        float lp, bp, hp;
        f.tick(n.next(), lp, bp, hp);
        const float y = mode == kLow ? lp : (mode == kBand ? bp * f.k : hp);
        b[i] += gain * y * env.next();
    }
}

// Grit: n tiny bursts of noise (0.5 to 3 ms), dense at first and thinning over `spread` seconds, high-passed.
void cracks(Buf& b, float R, int n, float start, float spread, float hpHz, float gain, u32 seed) {
    Buf g(b.size(), 0.0f);
    Noise r;
    r.s = seed * 2654435761u + 7u;
    auto u01 = [&]() { return (r.next() + 1.0f) * 0.5f; };
    for (int k = 0; k < n; ++k) {
        const float u = u01(), v = u01(), w = u01();
        const float t0 = start + spread * u * u;
        const int len = maxv(2, int((0.0005f + 0.0025f * v) * R));
        const float amp = (0.35f + 0.65f * w) * std::exp(-(t0 - start) / (spread * 0.5f + 1e-4f));
        const size_t s0 = size_t(t0 * R);
        for (int j = 0; j < len && s0 + size_t(j) < g.size(); ++j) {
            const float e = 1.0f - float(j) / float(len);
            g[s0 + size_t(j)] += r.next() * amp * e * e;
        }
    }
    Svf f;
    f.set(hpHz, 0.7f, R);
    for (size_t i = 0; i < b.size(); ++i) b[i] += gain * f.high(g[i]);
}

// Glitter: n short pings at random pitches between fLo and fHi, spread over `spread` seconds.
void sparkle(Buf& b, float R, int n, float start, float spread, float fLo, float fHi, float gain, u32 seed) {
    Noise r;
    r.s = seed * 2654435761u + 3u;
    auto u01 = [&]() { return (r.next() + 1.0f) * 0.5f; };
    for (int k = 0; k < n; ++k) {
        const float t0 = start + spread * u01();
        const float f = fLo * std::pow(fHi / fLo, u01());
        const float d = 0.02f + 0.05f * u01();
        fm(b, R, f, 2.0f, 0.6f, 0.02f, 0.001f, d, t0, gain * (0.4f + 0.6f * u01()));
    }
}

// Bubbles: n sine chirps rising, spread over `spread` seconds.
void bubbles(Buf& b, float R, int n, float start, float spread, float gain, u32 seed) {
    Noise r;
    r.s = seed * 2654435761u + 5u;
    auto u01 = [&]() { return (r.next() + 1.0f) * 0.5f; };
    for (int k = 0; k < n; ++k) {
        const float t0 = start + spread * u01();
        const float f = 280.0f + 520.0f * u01();
        sweep(b, R, f, f * 2.3f, 0.018f, 0.001f, 0.022f, t0, gain * (0.4f + 0.6f * u01()));
    }
}

// A stack of three detuned saws on each note, through a low-pass opening from lp0 to lp1 (time constant tau): attack
// a, held `hold` seconds, released over `rel`. glide: semitones the whole stack slides by over glideT seconds;
// vibrato in Hz and depth (a ratio).
void sawPad(Buf& b, float R, const float* midis, int n, float cents, float lp0, float lp1, float tau, float a, float hold, float rel,
            float start, float gain, float vibHz = 0, float vib = 0, float glide = 0, float glideT = 1) {
    Saw saws[24];
    float hz[24];
    int ns = 0;
    for (int k = 0; k < n && ns + 3 <= 24; ++k)
        for (int d = -1; d <= 1; ++d) {
            hz[ns] = midiHz(midis[k]) * std::exp2(float(d) * cents / 1200.0f);
            saws[ns].ph = float(ns) * 0.137f;
            ++ns;
        }
    Svf f;
    const size_t s0 = size_t(start * R), end = minv(b.size(), size_t((start + a + hold + 7.0f * rel) * R));
    const float relK = std::exp(-1.0f / (rel * R));
    float relE = 1.0f, m = 1.0f;
    for (size_t i = s0; i < end; ++i) {
        const float t = float(i - s0) / R;
        float env = 1.0f;
        if (t < a) env = t / a;
        else if (t >= a + hold) env = relE, relE *= relK;
        if (((i - s0) & 15) == 0) {
            f.set(lp1 + (lp0 - lp1) * std::exp(-t / tau), 0.8f, R);
            m = (1.0f + vib * sines().at(wrap01(vibHz * t))) * std::exp2(glide * minv(1.0f, t / glideT) / 12.0f);
        }
        float x = 0;
        for (int k = 0; k < ns; ++k) x += saws[k].next(hz[k] * m / R);
        b[i] += gain * f.low(x) * env / float(ns);
    }
}

}  // namespace

const SoundInfo& soundInfo(int id) {
    static const SoundInfo kInfo[kSndCount] = {
        {4, 0.15f, 0},   // pip
        {6, 0.05f, 0},   // tick
        {3, 0.15f, 0},   // pff
        {6, 0.05f, 0},   // chip
        {3, 0.25f, 0},   // shatter small
        {2, 0.40f, 0},   // shatter big
        {3, 0.12f, 0},   // thump
        {2, 0.35f, 0},   // crack
        {6, 0.15f, 0},   // pop low
        {2, 0.25f, 0},   // core hit
        {1, 0.45f, 60},  // win chord
        {1, 0.40f, 60}, {1, 0.40f, 60}, {1, 0.40f, 60},  // stars
        {1, 0.40f, 60},  // lose
        {3, 0.08f, 0},   // UI tap
        {4, 0.25f, 60},  // tink
        {2, 0.40f, 60},  // geode open
        {4, 0.25f, 0},   // boom
        {4, 0.15f, 0},   // zap
        {4, 0.20f, 0},   // laser
        {3, 0.25f, 0},   // whoosh
        {4, 0.20f, 0},   // clang
        {2, 0.30f, 0},   // rumble
        {1, 0.35f, 0},   // roar
        {3, 0.25f, 0},   // splash
        {2, 0.40f, 60},  // chime
        {2, 0.15f, 0},   // alarm
        {3, 0.35f, 0},   // freeze
        {1, 0.40f, 57},  // horn (on A)
        {3, 0.15f, 0},   // shield
        {2, 0.30f, 0},   // debris
    };
    return kInfo[clampv(id, 0, kSndCount - 1)];
}

void Bank::build(int rate) {
    rate_ = rate;
    const float R = float(rate);
    auto make = [&](int id, Buf&& v, float peak) {
        fadeTail(v, R);
        normalize(v, peak);
        store_[id] = std::move(v);
        s_[id] = {store_[id].data(), int(store_[id].size())};
    };
    {  // pip: a droplet of light: a sine falling 1900 -> 1150 Hz, a softer mallet an octave and a half under, a breath of air
        auto b = buffer(0.16f, rate);
        sweep(b, R, 1900, 1150, 0.012f, 0.0015f, 0.045f, 0, 1.0f);
        fm(b, R, 575, 2.0f, 1.2f, 0.02f, 0.002f, 0.035f, 0, 0.35f);
        noise(b, R, kHigh, 6000, 6000, 1, 0.7f, 0.001f, 0.012f, 0, 0.12f, 11);
        make(kSndPip, std::move(b), 0.5f);
    }
    {  // tick: two clicks of a mechanism and a small metal ping
        auto b = buffer(0.12f, rate);
        noise(b, R, kBand, 2600, 2600, 1, 2.0f, 0.0005f, 0.004f, 0, 1.0f, 21);
        noise(b, R, kBand, 3400, 3400, 1, 2.0f, 0.0005f, 0.005f, 0.018f, 0.8f, 22);
        fm(b, R, 1720, 1.41f, 1.5f, 0.01f, 0.001f, 0.03f, 0.018f, 0.25f);
        make(kSndTick, std::move(b), 0.55f);
    }
    {  // pff: a muffled breath falling, a soft sine sinking under it
        auto b = buffer(0.36f, rate);
        noise(b, R, kLow, 3200, 280, 0.06f, 0.9f, 0.008f, 0.11f, 0, 1.0f, 31);
        sweep(b, R, 520, 160, 0.07f, 0.006f, 0.12f, 0, 0.45f);
        make(kSndPff, std::move(b), 0.55f);
    }
    {  // chip: a wet dark tap on the gloom
        auto b = buffer(0.13f, rate);
        sweep(b, R, 260, 110, 0.015f, 0.001f, 0.03f, 0, 1.0f);
        noise(b, R, kLow, 1800, 400, 0.01f, 0.8f, 0.0005f, 0.018f, 0, 0.6f, 41);
        noise(b, R, kBand, 950, 700, 0.02f, 4.0f, 0.001f, 0.025f, 0.002f, 0.35f, 42);
        make(kSndChip, std::move(b), 0.5f);
    }
    {  // shatter small: grit and two glass partials over a thud
        auto b = buffer(0.55f, rate);
        cracks(b, R, 34, 0, 0.14f, 1800, 1.0f, 51);
        fm(b, R, 2240, 2.76f, 1.8f, 0.05f, 0.001f, 0.16f, 0.004f, 0.35f);
        fm(b, R, 3170, 2.76f, 1.4f, 0.04f, 0.001f, 0.11f, 0.012f, 0.25f);
        sweep(b, R, 160, 70, 0.03f, 0.001f, 0.07f, 0, 0.6f);
        make(kSndShatterSmall, std::move(b), 0.75f);
    }
    {  // shatter big: a saturated boom, a long crunch, glass and sparks, a dusty tail
        auto b = buffer(1.6f, rate);
        sweep(b, R, 120, 38, 0.08f, 0.002f, 0.38f, 0, 1.0f);
        noise(b, R, kLow, 2600, 180, 0.15f, 0.7f, 0.002f, 0.45f, 0, 0.6f, 61);
        drive(b, 2.2f);
        auto c = buffer(1.6f, rate);
        cracks(c, R, 90, 0.005f, 0.38f, 1600, 1.0f, 62);
        sparkle(c, R, 14, 0.03f, 0.5f, 1800, 5200, 0.35f, 63);
        fm(c, R, 1568, 3.5f, 2.0f, 0.12f, 0.001f, 0.6f, 0.02f, 0.25f);
        normalize(c, 1.0f);
        mixIn(b, c, 0.75f);
        make(kSndShatterBig, std::move(b), 0.95f);
    }
    {  // thump: stone struck
        auto b = buffer(0.32f, rate);
        sweep(b, R, 110, 52, 0.03f, 0.002f, 0.09f, 0, 1.0f);
        noise(b, R, kLow, 1200, 300, 0.02f, 0.7f, 0.001f, 0.045f, 0, 0.55f, 71);
        cracks(b, R, 8, 0.002f, 0.04f, 2500, 0.3f, 72);
        drive(b, 1.6f);
        make(kSndThump, std::move(b), 0.85f);
    }
    {  // crack: a split, a run of grit, a creak and a low boom
        auto b = buffer(0.9f, rate);
        noise(b, R, kHigh, 1500, 1500, 1, 0.7f, 0.0003f, 0.004f, 0, 1.0f, 81);
        cracks(b, R, 70, 0.002f, 0.25f, 1200, 1.0f, 82);
        fm(b, R, 170, 1.5f, 4.0f, 0.08f, 0.01f, 0.2f, 0.01f, 0.45f);
        sweep(b, R, 90, 42, 0.1f, 0.003f, 0.3f, 0, 0.8f);
        make(kSndCrack, std::move(b), 0.9f);
    }
    {  // pop low: the gloom gulps, and the light sparkles where it was
        auto b = buffer(0.4f, rate);
        sweep(b, R, 320, 85, 0.03f, 0.001f, 0.06f, 0, 1.0f);
        noise(b, R, kLow, 900, 250, 0.03f, 1.2f, 0.001f, 0.05f, 0, 0.35f, 91);
        fm(b, R, 2093, 2.0f, 1.0f, 0.03f, 0.001f, 0.09f, 0.025f, 0.32f);
        fm(b, R, 3136, 2.0f, 0.8f, 0.03f, 0.001f, 0.07f, 0.045f, 0.22f);
        make(kSndPopLow, std::move(b), 0.6f);
    }
    {  // core hit: two low tones beating, a tritone ringing, a hard edge
        auto b = buffer(0.7f, rate);
        sweep(b, R, 90, 70, 0.05f, 0.002f, 0.28f, 0, 1.0f);
        sweep(b, R, 96, 74, 0.05f, 0.002f, 0.28f, 0, 0.9f);
        fm(b, R, 466, 1.0f, 3.0f, 0.1f, 0.002f, 0.32f, 0, 0.45f);
        noise(b, R, kLow, 2500, 500, 0.05f, 0.7f, 0.001f, 0.1f, 0, 0.6f, 101);
        drive(b, 2.6f);
        make(kSndCoreHit, std::move(b), 0.9f);
    }
    {  // win chord (in C): bells rolled upward over a swelling stack, a shower of sparks
        auto b = buffer(3.3f, rate);
        const float bell[6] = {60, 67, 72, 76, 79, 86};
        for (int k = 0; k < 6; ++k) fm(b, R, midiHz(bell[k]), 3.5f, 1.6f, 0.25f, 0.002f, 0.55f + 0.1f * float(k), 0.06f * float(k), 0.5f);
        const float pad[4] = {48, 55, 60, 64};
        sawPad(b, R, pad, 4, 9.0f, 500, 3200, 0.6f, 0.4f, 1.0f, 0.5f, 0, 0.9f);
        sparkle(b, R, 26, 0.15f, 1.4f, 2000, 7000, 0.18f, 111);
        make(kSndWinChord, std::move(b), 0.9f);
    }
    const float stars[3] = {88, 91, 96};  // E6, G6, C7
    for (int k = 0; k < 3; ++k) {
        auto b = buffer(1.2f, rate);
        fm(b, R, midiHz(stars[k]), 3.5f, 1.8f, 0.15f, 0.001f, 0.2f, 0, 1.0f);
        fm(b, R, midiHz(stars[k] - 12.0f), 2.0f, 0.8f, 0.1f, 0.001f, 0.14f, 0, 0.35f);
        sparkle(b, R, 6, 0.01f, 0.25f, 3000, 8000, 0.12f, u32(120 + k));
        make(kSndStar0 + k, std::move(b), 0.7f);
    }
    {  // lose: a dark minor chord sinking a minor third as its filter closes, a low drone under it
        auto b = buffer(2.8f, rate);
        const float ch[3] = {48, 51, 55};
        sawPad(b, R, ch, 3, 8.0f, 2200, 260, 0.7f, 0.08f, 0.9f, 0.45f, 0, 1.0f, 4.5f, 0.003f, -3.0f, 1.6f);
        sweep(b, R, midiHz(36), midiHz(33), 0.8f, 0.1f, 0.9f, 0, 0.5f);
        make(kSndLose, std::move(b), 0.7f);
    }
    {  // UI tap: a crisp glass tick
        auto b = buffer(0.09f, rate);
        fm(b, R, 2350, 1.0f, 0.9f, 0.01f, 0.0005f, 0.018f, 0, 1.0f);
        noise(b, R, kHigh, 7000, 7000, 1, 0.7f, 0.0002f, 0.002f, 0, 0.25f, 131);
        make(kSndUiTap, std::move(b), 0.42f);
    }
    {  // tink (C6): a glass tap
        auto b = buffer(0.5f, rate);
        fm(b, R, midiHz(84), 2.76f, 1.4f, 0.05f, 0.0008f, 0.07f, 0, 1.0f);
        make(kSndTink, std::move(b), 0.45f);
    }
    {  // geode open (C): a crack, then C6 E6 G6 C7 rising in bells, glittering
        auto b = buffer(1.4f, rate);
        cracks(b, R, 40, 0, 0.12f, 2000, 0.9f, 141);
        const float run[4] = {84, 88, 91, 96};
        for (int k = 0; k < 4; ++k) fm(b, R, midiHz(run[k]), 3.5f, 1.5f, 0.12f, 0.001f, 0.18f, 0.04f + 0.05f * float(k), 0.6f);
        sparkle(b, R, 16, 0.08f, 0.6f, 2500, 8000, 0.15f, 142);
        make(kSndGeodeOpen, std::move(b), 0.85f);
    }
    {  // boom: a punch, a body falling into the sub, a dusty tail, saturated
        auto b = buffer(0.9f, rate);
        noise(b, R, kHigh, 3000, 3000, 1, 0.7f, 0.0002f, 0.003f, 0, 0.8f, 151);
        sweep(b, R, 170, 44, 0.04f, 0.001f, 0.25f, 0, 1.0f);
        noise(b, R, kLow, 2200, 200, 0.08f, 0.7f, 0.002f, 0.3f, 0, 0.55f, 152);
        drive(b, 2.4f);
        make(kSndBoom, std::move(b), 0.95f);
    }
    {  // zap: a buzzing arc (FM, its pitch jittering, gated in stutters), crackle over it
        auto b = buffer(0.3f, rate);
        Noise r;
        r.s = 161;
        double pc = 0, pm = 0;
        float jit = 1;
        const size_t hop = size_t(R * 0.002f);
        for (size_t i = 0; i < b.size(); ++i) {
            const float t = float(i) / R;
            if (i % hop == 0) jit = 1.0f + 0.25f * r.next();
            const double f = 180.0 * double(jit);
            pc += f / double(R);
            pm += f * 7.1 / double(R);
            const float v = float(std::sin(kTau * pc + 5.0 * std::sin(kTau * pm)));
            const float gate = std::sin(kTwoPi * 47.0f * t) > -0.3f ? 1.0f : 0.25f;
            b[i] = v * gate * envAD(t, 0.001f, 0.07f);
        }
        cracks(b, R, 30, 0, 0.16f, 3000, 0.7f, 162);
        make(kSndZap, std::move(b), 0.55f);
    }
    {  // laser: a saw sweeping down through a resonant band that follows it, a sine under it
        auto b = buffer(0.32f, rate);
        Saw s;
        Svf f;
        double ph = 0;
        for (size_t i = 0; i < b.size(); ++i) {
            const float t = float(i) / R;
            const float fr = 380.0f + 2800.0f * std::exp(-t / 0.045f);
            if ((i & 7) == 0) f.set(fr * 1.5f, 6.0f, R);
            const float x = s.next(fr / R);
            ph += double(fr) / double(R);
            b[i] = (f.band(x) * f.k + 0.4f * float(std::sin(kTau * ph))) * envAD(t, 0.001f, 0.09f);
        }
        make(kSndLaser, std::move(b), 0.5f);
    }
    {  // whoosh: air through a band that rises and falls, lower as it passes
        auto b = buffer(0.7f, rate);
        Noise n;
        n.s = 171;
        Svf f;
        for (size_t i = 0; i < b.size(); ++i) {
            const float u = float(i) / float(b.size());
            const float s = std::sin(kPi * u);
            if ((i & 15) == 0) f.set(350.0f + 4200.0f * s * s * (1.0f - 0.4f * u), 1.6f, R);
            b[i] = f.band(n.next()) * f.k * s * std::sqrt(s);
        }
        make(kSndWhoosh, std::move(b), 0.55f);
    }
    {  // clang: struck metal: two inharmonic FM partials and a click
        auto b = buffer(0.6f, rate);
        fm(b, R, 523, 2.41f, 4.0f, 0.06f, 0.0005f, 0.09f, 0, 1.0f);
        fm(b, R, 1311, 1.73f, 2.5f, 0.04f, 0.0005f, 0.05f, 0, 0.5f);
        noise(b, R, kHigh, 4000, 4000, 1, 0.7f, 0.0002f, 0.002f, 0, 0.5f, 181);
        make(kSndClang, std::move(b), 0.45f);
    }
    {  // rumble: deep stone on the move: dark noise, a sub, rocks falling in it
        auto b = buffer(2.2f, rate);
        noise(b, R, kLow, 170, 110, 1, 0.6f, 0.08f, 0.32f, 0, 4.0f, 191);
        sweep(b, R, 46, 34, 0.4f, 0.05f, 0.3f, 0, 0.5f);
        cracks(b, R, 40, 0.05f, 1.2f, 900, 0.18f, 192);
        drive(b, 1.8f);
        make(kSndRumble, std::move(b), 0.9f);
    }
    {  // roar: two saws a fifth apart, wobbling, through a vowel that opens, breath under them, saturated
        auto b = buffer(1.7f, rate);
        Saw s1, s2;
        Svf f1, f2;
        Noise n;
        n.s = 201;
        for (size_t i = 0; i < b.size(); ++i) {
            const float t = float(i) / R, u = t / 1.7f;
            const float open = std::sin(kPi * u);
            const float f = 55.0f * (1.0f + 0.03f * std::sin(kTwoPi * 6.5f * t)) * (1.0f + 0.08f * open);
            const float x = s1.next(f / R) + 0.7f * s2.next(f * 1.5f / R) + 0.15f * n.next();
            if ((i & 15) == 0) {
                f1.set(450.0f + 450.0f * open, 5.0f, R);
                f2.set(1100.0f + 500.0f * open, 6.0f, R);
            }
            const float y = f1.band(x) * f1.k + 0.6f * f2.band(x) * f2.k + 0.25f * x;
            const float env = minv(1.0f, t / 0.12f) * (u < 0.7f ? 1.0f : (1.0f - u) / 0.3f);
            b[i] = y * env;
        }
        drive(b, 2.0f);
        make(kSndRoar, std::move(b), 0.85f);
    }
    {  // splash: a wash of liquid, bubbles rising in it
        auto b = buffer(0.6f, rate);
        noise(b, R, kLow, 2800, 380, 0.08f, 0.8f, 0.003f, 0.08f, 0, 1.0f, 211);
        bubbles(b, R, 10, 0.01f, 0.35f, 0.5f, 212);
        make(kSndSplash, std::move(b), 0.6f);
    }
    {  // chime (C): C5 E5 G5 C6 rolled upward in bells, glitter, a soft swell under them
        auto b = buffer(1.6f, rate);
        const float run[4] = {72, 76, 79, 84};
        for (int k = 0; k < 4; ++k) fm(b, R, midiHz(run[k]), 3.5f, 1.4f, 0.15f, 0.001f, 0.22f, 0.06f * float(k), 0.6f);
        const float pad[2] = {60, 67};
        sawPad(b, R, pad, 2, 7.0f, 600, 2400, 0.3f, 0.25f, 0.3f, 0.25f, 0, 0.5f);
        sparkle(b, R, 12, 0.1f, 0.6f, 3000, 8000, 0.12f, 221);
        make(kSndChime, std::move(b), 0.75f);
    }
    {  // alarm: two tones, twice
        auto b = buffer(0.5f, rate);
        for (int k = 0; k < 4; ++k) fm(b, R, k % 2 ? 740.0f : 988.0f, 1.0f, 1.2f, 1.0f, 0.004f, 0.03f, 0.11f * float(k), 0.8f);
        make(kSndAlarm, std::move(b), 0.5f);
    }
    {  // freeze: ice: high bells scattered, a hiss, a crystal ringing
        auto b = buffer(0.8f, rate);
        sparkle(b, R, 30, 0, 0.45f, 2800, 7500, 0.6f, 231);
        noise(b, R, kHigh, 5000, 5000, 1, 0.7f, 0.15f, 0.08f, 0, 0.35f, 232);
        fm(b, R, 1976, 3.01f, 2.0f, 0.2f, 0.002f, 0.12f, 0, 0.4f);
        make(kSndFreeze, std::move(b), 0.6f);
    }
    {  // horn (on A): a low brass swell, a fifth and an octave, a slow vibrato, a drum under its start
        auto b = buffer(1.9f, rate);
        const float n3[3] = {45, 52, 57};
        sawPad(b, R, n3, 3, 6.0f, 300, 2000, 0.5f, 0.25f, 0.9f, 0.25f, 0, 1.0f, 5.0f, 0.004f);
        sweep(b, R, 120, 50, 0.06f, 0.002f, 0.3f, 0, 0.6f);
        make(kSndHorn, std::move(b), 0.65f);
    }
    {  // shield: a ringing hum with a fast tremble
        auto b = buffer(0.4f, rate);
        Saw s;
        Svf f;
        f.set(1000.0f, 3.0f, R);
        double pc = 0, pm = 0;
        for (size_t i = 0; i < b.size(); ++i) {
            const float t = float(i) / R;
            const double fr = 760.0 * (1.0 + 0.02 * std::sin(kTau * 28.0 * double(t)));
            pc += fr / double(R);
            pm += fr * 1.5 / double(R);
            const float ring = float(std::sin(kTau * pc + 3.0 * std::exp(-double(t) / 0.08) * std::sin(kTau * pm)));
            const float hum = f.band(s.next(95.0f / R)) * f.k;
            b[i] = (ring + 0.5f * hum) * envAD(t, 0.002f, 0.12f);
        }
        make(kSndShield, std::move(b), 0.45f);
    }
    {  // debris: stones landing one after another over a low settle
        auto b = buffer(1.3f, rate);
        Noise r;
        r.s = 251;
        auto u01 = [&]() { return (r.next() + 1.0f) * 0.5f; };
        for (int k = 0; k < 14; ++k) {
            const float t0 = 0.9f * std::pow(u01(), 1.6f), f = 140.0f + 260.0f * u01();
            const float amp = (0.4f + 0.6f * u01()) * std::exp(-t0 / 0.6f);
            sweep(b, R, f * 1.6f, f, 0.01f, 0.0005f, 0.04f, t0, amp);
            noise(b, R, kLow, 2500, 600, 0.01f, 0.7f, 0.0003f, 0.015f, t0, amp * 0.6f, u32(252 + k));
        }
        sweep(b, R, 60, 40, 0.2f, 0.01f, 0.4f, 0, 0.4f);
        make(kSndDebris, std::move(b), 0.7f);
    }
}

}  // namespace g2::audio
