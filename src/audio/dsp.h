#pragma once
// Small DSP pieces shared by the bank (one-shots baked at start), the band (music played live) and the mixer (the
// reverb, the delay, the master): noise, a state-variable filter, band-limited saws, a sine table, a soft clip, a
// stereo hall (a feedback delay network) and a ping-pong delay. Nothing here allocates after init.

#include <cmath>
#include <vector>

#include "core/types.h"

namespace g2::audio {

constexpr float kTwoPi = 6.283185307f;
constexpr float kPi = 3.14159265f;

inline float midiToHz(float midi) { return 440.0f * std::exp2((midi - 69.0f) / 12.0f); }

struct Noise {
    u32 s = 0x1234567u;
    float next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s & 0xFFFFFF) / float(0x7FFFFF) - 1.0f;
    }
};

// tanh-like saturation (a Pade fit, exact enough within +-3 and clamped there).
inline float softClip(float x) {
    x = x < -3.0f ? -3.0f : (x > 3.0f ? 3.0f : x);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// sin(2 pi phase) for a phase in [0, 1), from a table (live voices: cheaper than std::sin, exact to 1e-5).
struct SineTable {
    static constexpr int kSize = 2048;
    float t[kSize + 1];
    SineTable() {
        for (int i = 0; i <= kSize; ++i) t[i] = float(std::sin(6.283185307179586 * double(i) / double(kSize)));
    }
    float at(float phase) const {
        // kept inside the table: wrap01 rounds a tiny negative phase up to exactly 1 (one past the end, found by ASan),
        // and a NaN must not reach the int conversion (WebAssembly may trap on it)
        float x = phase * float(kSize);
        x = x >= 0.0f ? (x < float(kSize) ? x : float(kSize) - 0.0005f) : 0.0f;
        const int i = int(x);
        const float f = x - float(i);
        return t[i] + (t[i + 1] - t[i]) * f;
    }
};
inline const SineTable& sines() {
    static const SineTable s;
    return s;
}
inline float wrap01(float p) { return p - std::floor(p); }

// One-pole low-pass (y follows x with a cutoff in Hz) and its high-pass complement.
struct OnePole {
    float y = 0;
    static float coef(float hz, float rate) { return 1.0f - std::exp(-kTwoPi * hz / rate); }
    float low(float x, float a) { return y += (x - y) * a; }
    float high(float x, float a) { return x - low(x, a); }
};

// The topology-preserving state-variable filter (Cytomic's): low, band and high from one tick; stable when the cutoff
// moves every sample.
struct Svf {
    float ic1 = 0, ic2 = 0, k = 1.4f, a1 = 0, a2 = 0, a3 = 0;
    void set(float hz, float q, float rate) {
        hz = hz < 10.0f ? 10.0f : (hz > rate * 0.45f ? rate * 0.45f : hz);
        const float g = std::tan(kPi * hz / rate);
        k = 1.0f / (q < 0.3f ? 0.3f : q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void tick(float x, float& lp, float& bp, float& hp) {
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2;
        bp = v1;
        hp = x - k * v1 - v2;
    }
    float low(float x) {
        float l, b, h;
        tick(x, l, b, h);
        return l;
    }
    float band(float x) {
        float l, b, h;
        tick(x, l, b, h);
        return b;
    }
    float high(float x) {
        float l, b, h;
        tick(x, l, b, h);
        return h;
    }
};

// A saw with its step smoothed (polyBLEP): bright without the aliasing of a naive ramp.
inline float polyBlep(float t, float dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}
struct Saw {
    float ph = 0;
    float next(float inc) {
        const float v = 2.0f * ph - 1.0f - polyBlep(ph, inc);
        ph += inc;
        if (ph >= 1.0f) ph -= 1.0f;
        return v;
    }
};

// The hall every voice sends to: a pre-delay, a band limit, four allpass diffusers, then eight delay lines mixed by a
// Hadamard matrix with a loss per line for the decay and a damping low-pass in each; the two channels read different
// lines, so they come out decorrelated (wide). Allocates in init only.
class Hall {
public:
    void init(int rate, float seconds = 2.6f, float dampHz = 5200.0f, float preMs = 22.0f) {
        rate_ = float(rate);
        const float scale = rate_ / 48000.0f;
        static const int kLine[8] = {1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116};
        static const int kDiff[4] = {225, 341, 441, 556};
        for (int i = 0; i < 8; ++i) {
            const int n = int(float(kLine[i]) * 2.1f * scale);
            line_[i].assign(size_t(n), 0.0f);
            len_[i] = n;
            gain_[i] = std::pow(10.0f, -3.0f * float(n) / (seconds * rate_));
            damp_[i] = 0;
        }
        for (int i = 0; i < 4; ++i) {
            const int n = int(float(kDiff[i]) * scale);
            diff_[i].assign(size_t(n), 0.0f);
            dlen_[i] = n;
        }
        pre_.assign(size_t(preMs * 0.001f * rate_) + 1, 0.0f);
        dampA_ = OnePole::coef(dampHz, rate_);
        inHp_ = OnePole::coef(180.0f, rate_);
        inLp_ = OnePole::coef(9000.0f, rate_);
        for (int& p : lpos_) p = 0;
        for (int& p : dpos_) p = 0;
        prePos_ = 0;
    }
    // Adds the wet sound of n frames of the send (stereo, interleaved) into out (stereo, interleaved).
    void process(const float* send, float* out, int n) {
        if (line_[0].empty()) return;
        for (int i = 0; i < n; ++i) {
            tiny_ = -tiny_;  // keeps the network out of the denormal range in silence (-220 dB)
            float x = (send[2 * i] + send[2 * i + 1]) * 0.5f + tiny_;
            // pre-delay and band limit
            const float d = pre_[size_t(prePos_)];
            pre_[size_t(prePos_)] = x;
            prePos_ = prePos_ + 1 >= int(pre_.size()) ? 0 : prePos_ + 1;
            x = lp_.low(hp_.high(d, inHp_), inLp_);
            // diffusers (allpass, g 0.6)
            for (int k = 0; k < 4; ++k) {
                float& z = diff_[k][size_t(dpos_[k])];
                const float y = z - 0.6f * x;
                z = x + 0.6f * y;
                x = y;
                dpos_[k] = dpos_[k] + 1 >= dlen_[k] ? 0 : dpos_[k] + 1;
            }
            // the network
            float o[8];
            for (int k = 0; k < 8; ++k) o[k] = line_[k][size_t(lpos_[k])];
            // Hadamard 8 (three butterfly stages), scaled by 1/sqrt(8)
            float h[8];
            for (int k = 0; k < 8; k += 2) h[k] = o[k] + o[k + 1], h[k + 1] = o[k] - o[k + 1];
            for (int k = 0; k < 8; k += 4) {
                const float a = h[k], b = h[k + 1], c = h[k + 2], e = h[k + 3];
                h[k] = a + c, h[k + 1] = b + e, h[k + 2] = a - c, h[k + 3] = b - e;
            }
            for (int k = 0; k < 4; ++k) {
                const float a = h[k], b = h[k + 4];
                h[k] = a + b, h[k + 4] = a - b;
            }
            for (int k = 0; k < 8; ++k) {
                damp_[k] += (h[k] * 0.35355339f * gain_[k] - damp_[k]) * dampA_;
                line_[k][size_t(lpos_[k])] = damp_[k] + x * 0.5f + tiny_;
                lpos_[k] = lpos_[k] + 1 >= len_[k] ? 0 : lpos_[k] + 1;
            }
            out[2 * i] += (o[0] - o[2] + o[4] - o[6]) * 0.5f;
            out[2 * i + 1] += (o[1] - o[3] + o[5] - o[7]) * 0.5f;
        }
    }

private:
    float rate_ = 48000;
    std::vector<float> line_[8], diff_[4], pre_;
    int len_[8] = {}, lpos_[8] = {}, dlen_[4] = {}, dpos_[4] = {};
    float gain_[8] = {}, damp_[8] = {};
    float dampA_ = 0.5f, inHp_ = 0.02f, inLp_ = 0.6f, tiny_ = 1e-12f;
    OnePole hp_, lp_;
    int prePos_ = 0;
};

// A ping-pong delay: left feeds right feeds left, a low-pass in the loop. The time can change (the band's tempo).
class PingPong {
public:
    void init(int rate, float maxSeconds = 1.2f) {
        rate_ = float(rate);
        const int n = int(maxSeconds * rate_) + 2;
        l_.assign(size_t(n), 0.0f);
        r_.assign(size_t(n), 0.0f);
        pos_ = 0;
        a_ = OnePole::coef(3800.0f, rate_);
    }
    void setTime(float seconds) {
        const int n = int(l_.size());
        delay_ = clampv(int(seconds * rate_), 1, n - 1);
    }
    // One frame: the echoes out, the input (mono) in; the anti-denormal offset keeps the loop's filters out of the
    // denormal range when it falls silent.
    void tick(float in, float& outL, float& outR, float feedback) {
        if (l_.empty()) {
            outL = outR = 0;
            return;
        }
        const int len = int(l_.size());
        int rp = pos_ - delay_;
        if (rp < 0) rp += len;
        outL = l_[size_t(rp)];
        outR = r_[size_t(rp)];
        tiny_ = -tiny_;
        l_[size_t(pos_)] = fl_.low(in + outR * feedback + tiny_, a_);
        r_[size_t(pos_)] = fr_.low(outL * feedback + tiny_, a_);
        pos_ = pos_ + 1 >= len ? 0 : pos_ + 1;
    }

private:
    float rate_ = 48000;
    std::vector<float> l_, r_;
    int pos_ = 0, delay_ = 1000;
    float a_ = 0.4f, tiny_ = 1e-12f;
    OnePole fl_, fr_;
};

}  // namespace g2::audio
