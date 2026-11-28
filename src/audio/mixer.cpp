#include "audio/mixer.h"

#include <cmath>
#include <cstring>

namespace g2::audio {

namespace {

constexpr float kEffectsGain = 0.28f;  // the flood render lands near -16 LUFS (LOOK_AND_SOUND 5.5: -14 +-2 with the music)
constexpr float kMusicGain = 0.62f;
constexpr float kGateGain = 0.42f;  // the gates' notes: a sixteen-a-second arpeggio sits under the hits

}  // namespace

void Mixer::init(int sampleRate, int world) {
    rate_ = sampleRate;
    bank_.build(sampleRate);
    band_.init(sampleRate);
    band_.setSong(world, false);
    hall_.init(sampleRate, 2.4f, 5200.0f, 22.0f);
    for (Voice& v : voices_) v.sound = -1;
    const float R = float(sampleRate);
    lowSplit_.set(120.0f, 0.7f, R);
    harmHp_.set(170.0f, 0.7f, R);
    bedN_[0].s = 0xA11CE5u;
    bedN_[1].s = 0xB0B5EEDu;
    grainRng_.s = 0xC0FFEEu;
}

void Mixer::setWorld(int world, bool boss) {
    Command c;
    c.type = 5;
    c.a = float(world);
    c.b = boss ? 1.0f : 0.0f;
    push(c);
}

bool Mixer::push(const Command& c) {
    const u32 h = head_.load(std::memory_order_relaxed);
    const u32 t = tail_.load(std::memory_order_acquire);
    if (h - t >= u32(kRing)) {
        dropped_.fetch_add(1);
        return false;
    }
    ring_[h % kRing] = c;
    head_.store(h + 1, std::memory_order_release);
    return true;
}

void Mixer::play(int sound, float gain, float pan, float pitch, float delay) {
    Command c;
    c.type = 0;
    c.sound = u8(sound);
    c.gain = gain;
    c.pan = pan;
    c.pitch = pitch;
    c.delay = delay;
    push(c);
}

void Mixer::gateNote(int rung, float vel, float pan, int kind, bool chord) {
    Command c;
    c.type = 3;
    c.sound = u8(clampv(rung, 0, 10));
    c.gain = vel;
    c.pan = pan;
    c.a = float(kind);
    c.b = chord ? 1.0f : 0.0f;
    push(c);
}

void Mixer::cadence(bool win) {
    Command c;
    c.type = 4;
    c.a = win ? 1.0f : 0.0f;
    push(c);
}

void Mixer::duck(float seconds) {
    Command c;
    c.type = 1;
    c.a = seconds;
    push(c);
}

void Mixer::setEnabled(bool effects, bool music) {
    Command c;
    c.type = 2;
    c.a = effects ? 1.0f : 0.0f;
    c.b = music ? 1.0f : 0.0f;
    push(c);
}

void Mixer::start(const Command& c) {
    const int s = c.sound;
    if (s < 0 || s >= kSndCount || !effectsOn_) return;
    const SoundInfo& info = soundInfo(s);
    int count = 0, oldestSame = -1, freeV = -1, oldest = -1;
    u32 oldestSameAge = ~0u, oldestAge = ~0u;
    for (int i = 0; i < kVoices; ++i) {
        const Voice& v = voices_[i];
        if (v.sound < 0) {
            if (freeV < 0) freeV = i;
            continue;
        }
        if (v.sound == s) {
            ++count;
            if (v.age < oldestSameAge) oldestSameAge = v.age, oldestSame = i;
        }
        if (v.age < oldestAge) oldestAge = v.age, oldest = i;
    }
    const int slot = count >= int(info.limit) ? oldestSame : (freeV >= 0 ? freeV : oldest);
    if (slot < 0) return;
    // A tonal sound moves into the band's key (the nearer way, within half an octave).
    float pitch = c.pitch;
    if (info.keyMidi) {
        int d = (band_.keyRoot() - int(info.keyMidi)) % 12;
        if (d < 0) d += 12;
        if (d > 6) d -= 12;
        pitch *= std::exp2(float(d) / 12.0f);
    }
    Voice& v = voices_[slot];
    v.sound = s;
    v.pos = 0;
    v.step = pitch * float(bank_.rate()) / float(rate_);
    const float a = (clampv(c.pan, -1.0f, 1.0f) + 1.0f) * 0.25f * 3.14159265f;
    const float g = c.gain * kEffectsGain;
    v.gl = g * std::cos(a);
    v.gr = g * std::sin(a);
    v.send = info.send;
    v.delay = int(c.delay * float(rate_));
    v.age = ++voiceAge_;
}

void Mixer::mix(float* out, int frames) {
    // Commands from the game thread.
    u32 t = tail_.load(std::memory_order_relaxed);
    const u32 h = head_.load(std::memory_order_acquire);
    while (t != h) {
        const Command& c = ring_[t % kRing];
        switch (c.type) {
            case 0: start(c); break;
            case 1:
                duckTarget_ = 0.5f;  // -6 dB
                duckHold_ = c.a;
                break;
            case 2:
                effectsOn_ = c.a > 0.5f;
                musicOn_ = c.b > 0.5f;
                break;
            case 3:
                if (effectsOn_) band_.gateNote(c.sound, c.gain, c.pan, int(c.a), c.b > 0.5f);
                break;
            case 4: band_.cadence(c.a > 0.5f); break;
            case 5: band_.setSong(int(c.a), c.b > 0.5f); break;
            default: break;
        }
        ++t;
    }
    tail_.store(t, std::memory_order_release);
    // Any length (the offline renders ask for seconds at once): chunks of at most kChunk frames.
    for (int done = 0; done < frames; done += kChunk) mixChunk(out + done * 2, minv(kChunk, frames - done));
    musicLevelOut_.store(musicLevel_, std::memory_order_relaxed);
    mixCalls_.fetch_add(1, std::memory_order_relaxed);
}

// The flood bed: air rushing through two band-passes whose centres wander apart (left and right), and a glitter of
// high pings on the band's chord, both growing with the stream.
void Mixer::bed(float* out, float* send, int frames, float gain) {
    const float R = float(rate_);
    const float want = clampv(flood_.load(std::memory_order_relaxed), 0.0f, 1.0f);
    const float glide = 1.0f - std::exp(-float(frames) / (0.35f * R));
    floodNow_ += (want - floodNow_) * glide;
    const float x = floodNow_;
    if (x < 1e-3f) return;
    bedLfo_ += float(frames) / R * 0.07f;
    if (bedLfo_ >= 1.0f) bedLfo_ -= 1.0f;
    const float wob = sines().at(bedLfo_);
    bedF_[0].set(1700.0f + 2300.0f * x + 500.0f * wob, 1.3f, R);
    bedF_[1].set(1900.0f + 2300.0f * x - 500.0f * wob, 1.3f, R);
    const float rush = 0.07f * std::pow(x, 0.8f) * gain;
    const float rate = 3.0f + 34.0f * x;  // glitter pings a second
    for (int i = 0; i < frames; ++i) {
        bedTiny_ = -bedTiny_;
        const float l = bedF_[0].band(bedN_[0].next() + bedTiny_) * bedF_[0].k * rush;
        const float r = bedF_[1].band(bedN_[1].next() + bedTiny_) * bedF_[1].k * rush;
        out[2 * i] += l, out[2 * i + 1] += r;
        send[2 * i] += l * 0.2f, send[2 * i + 1] += r * 0.2f;
        grainClock_ -= 1.0f / R;
        if (grainClock_ <= 0) {
            const float u = (grainRng_.next() + 1.0f) * 0.5f;
            grainClock_ = -std::log(maxv(1e-4f, u)) / rate;  // exponential gaps: an even sparkle, never a rhythm
            Grain* gr = nullptr;
            for (Grain& g : grains_)
                if (g.amp < 1e-4f) {
                    gr = &g;
                    break;
                }
            if (gr) {
                const int k = int((grainRng_.next() + 1.0f) * 4.0f) % 8;
                gr->ph = 0;
                gr->inc = midiToHz(float(band_.glitterNote(k))) / R;
                gr->amp = 0.018f * (0.4f + 0.6f * (grainRng_.next() + 1.0f) * 0.5f) * (0.4f + 0.6f * x) * gain;
                gr->decay = std::exp(-1.0f / ((0.03f + 0.05f * (grainRng_.next() + 1.0f) * 0.5f) * R));
                const float a = (grainRng_.next() + 1.0f) * 0.25f * 3.14159265f;
                gr->gl = std::cos(a);
                gr->gr = std::sin(a);
            }
        }
        for (Grain& g : grains_) {
            if (g.amp < 1e-4f) continue;
            const float v = sines().at(g.ph) * g.amp;
            g.ph += g.inc;
            if (g.ph >= 1.0f) g.ph -= 1.0f;
            g.amp *= g.decay;
            out[2 * i] += v * g.gl, out[2 * i + 1] += v * g.gr;
            send[2 * i] += v * g.gl * 0.5f, send[2 * i + 1] += v * g.gr * 0.5f;
        }
    }
}

// The master: a gentle glue (2.5:1 over -14 dBFS, 8 ms attack, 150 ms release), the bass enhancer (the mono low band,
// saturated, its harmonics above 170 Hz mixed back), and the limiter (samples held at -1.5 dBFS so the overs between
// them stay under -1 dBFS; instant attack, ~100 ms release).
void Mixer::master(float* out, int frames) {
    const float R = float(rate_);
    const float det = 1.0f - std::exp(-1.0f / (0.01f * R));
    const float atk = 1.0f - std::exp(-16.0f / (0.008f * R)), rel = 1.0f - std::exp(-16.0f / (0.15f * R));
    const float thr = 0.2f;  // -14 dBFS
    const float limRel = 1.0f - std::exp(-1.0f / (0.1f * R));
    const float dcA = 1.0f - std::exp(-kTwoPi * 12.0f / R);
    for (int i = 0; i < frames; ++i) {
        float l = out[2 * i], r = out[2 * i + 1];
        // a DC blocker (a saturated kick leans to one side)
        dcL_ += (l - dcL_) * dcA, dcR_ += (r - dcR_) * dcA;
        l -= dcL_, r -= dcR_;
        // the bass enhancer
        const float m = (l + r) * 0.5f;
        const float low = lowSplit_.low(m + bedTiny_);
        const float harm = harmHp_.high(softClip(low * 3.0f) * 0.5f);
        l += harm * 0.35f, r += harm * 0.35f;
        // the glue
        const float e = l * l + r * r;
        compEnv_ += (e * 0.5f - compEnv_) * det;
        if ((i & 15) == 0) {
            const float level = std::sqrt(compEnv_);
            float g = 1.0f;
            if (level > thr) g = std::pow(level / thr, 1.0f / 2.5f - 1.0f);
            compGain_ += (g - compGain_) * (g < compGain_ ? atk : rel);
        }
        const float makeUp = 1.26f;  // +2 dB
        l *= compGain_ * makeUp, r *= compGain_ * makeUp;
        // the limiter
        const float peak = std::fmax(std::fabs(l), std::fabs(r));
        if (peak * limGain_ > 0.841f) limGain_ = 0.841f / peak;
        else limGain_ += (1.0f - limGain_) * limRel;
        out[2 * i] = l * limGain_;
        out[2 * i + 1] = r * limGain_;
    }
}

void Mixer::mixChunk(float* out, int frames) {
    const size_t bytes = sizeof(float) * 2 * size_t(frames);
    std::memset(out, 0, bytes);
    std::memset(music_, 0, bytes);
    std::memset(musicSend_, 0, bytes);
    std::memset(fx_, 0, bytes);
    std::memset(send_, 0, bytes);
    const float R = float(rate_);
    const float dt = float(frames) / R;
    // the duck under big moments
    if (duckHold_ > 0) {
        duckHold_ -= dt;
        if (duckHold_ <= 0) duckTarget_ = 1.0f;
    }
    duck_ += (duckTarget_ - duck_) * minv(1.0f, dt / 0.05f);
    // MUSIC and SOUND glide to their switches in about 0.1 s (no click); silent, the band is let be.
    const float glide = 1.0f - std::exp(-float(frames) / (0.1f * R));
    musicLevel_ += ((musicOn_ ? 1.0f : 0.0f) - musicLevel_) * glide;
    fxLevel_ += ((effectsOn_ ? 1.0f : 0.0f) - fxLevel_) * glide;
    const bool musicSilent = !musicOn_ && musicLevel_ < 1e-3f;
    const bool fxSilent = !effectsOn_ && fxLevel_ < 1e-3f;
    // the band: the music and the gates' notes
    band_.setIntensity(intensity_.load(std::memory_order_relaxed));
    if (!(musicSilent && fxSilent)) band_.render(music_, musicSend_, fx_, send_, frames);  // fx_: the gates' notes
    const float mg = kMusicGain * duck_ * musicLevel_;
    for (int i = 0; i < frames * 2; ++i) {
        out[i] += music_[i] * mg + fx_[i] * fxLevel_ * kGateGain;
        send_[i] = send_[i] * fxLevel_ * kGateGain + musicSend_[i] * mg;
    }
    // the one-shots
    int inUse = 0;
    for (Voice& v : voices_) {
        if (v.sound < 0) continue;
        ++inUse;
        const Sound& s = bank_.get(v.sound);
        int i = 0;
        if (v.delay > 0) {
            const int d = minv(v.delay, frames);
            v.delay -= d;
            i = d;
        }
        for (; i < frames; ++i) {
            const int k = int(v.pos);
            if (k + 1 >= s.len) {
                v.sound = -1;
                break;
            }
            const float f = v.pos - float(k);
            const float x = (s.data[k] + (s.data[k + 1] - s.data[k]) * f) * fxLevel_;
            out[i * 2] += x * v.gl;
            out[i * 2 + 1] += x * v.gr;
            send_[i * 2] += x * v.gl * v.send;
            send_[i * 2 + 1] += x * v.gr * v.send;
            v.pos += v.step;
        }
    }
    voicesInUse_.store(inUse);
    // the flood bed (an effect)
    if (!fxSilent) bed(out, send_, frames, kEffectsGain * fxLevel_);
    // the hall
    hall_.process(send_, out, frames);
    if (tone_.load()) {
        const double step = 440.0 * 6.283185307179586 / double(rate_);
        for (int i = 0; i < frames; ++i) {
            const float s = 0.12f * float(std::sin(tonePhase_));
            tonePhase_ += step;
            if (tonePhase_ > 6.283185307179586) tonePhase_ -= 6.283185307179586;
            out[i * 2] += s;
            out[i * 2 + 1] += s;
        }
    }
    master(out, frames);
}

}  // namespace g2::audio
