#pragma once
// The mixer (TECH_SPEC 6, LOOK_AND_SOUND 5): 32 voices of baked one-shots, the band (the music, played live), the flood
// bed (the stream's own sound), one hall every source sends to, and the master: a gentle compressor, a bass enhancer
// for small speakers (the lows saturated into harmonics a phone can play) and a soft limiter under -1 dBFS. Pure code:
// no SDL. The game thread sends commands through a lock-free single-producer single-consumer ring; the audio thread
// mixes. The callback never locks, allocates or logs.

#include <atomic>

#include "audio/band.h"
#include "audio/dsp.h"
#include "audio/synth.h"

namespace g2::audio {

struct Command {
    u8 type = 0;   // 0 play, 1 duck, 2 settings, 3 gate note, 4 cadence, 5 song
    u8 sound = 0;  // play: the sound; gate note: the rung
    float gain = 1, pan = 0, pitch = 1, delay = 0;  // delay in seconds
    float a = 0, b = 0;
};

class Mixer {
public:
    static constexpr int kVoices = 32;
    void init(int sampleRate, int world = 1);
    // Game thread. The world whose song plays and whether a Titan's variant (the band moves at its next bar line).
    void setWorld(int world, bool boss);
    bool push(const Command& c);  // false if the ring is full (the command is dropped and counted)
    void play(int sound, float gain, float pan, float pitch = 1.0f, float delay = 0.0f);
    // A gate's note on the band's chord (Band::gateNote): an effect, heard with SOUND on even when MUSIC is off.
    void gateNote(int rung, float vel, float pan, int kind, bool chord);
    void cadence(bool win);
    void duck(float seconds);
    void setEnabled(bool effects, bool music);
    void setIntensity(float x) { intensity_.store(x); }  // 0..1 from the tide; below 0 the pad alone (HUSH)
    void setFlood(float x) { flood_.store(x); }          // 0..1: how big the stream is (the flood bed)
    void setTone(bool on) { tone_.store(on); }
    int dropped() const { return dropped_.load(); }
    int pushed() const { return int(head_.load()); }  // commands accepted since init (tests)
    // The music bed's current level (0 silent .. 1) and how many times the audio thread has mixed (checks).
    float musicLevel() const { return musicLevelOut_.load(std::memory_order_relaxed); }
    int mixCalls() const { return mixCalls_.load(std::memory_order_relaxed); }
    int voicesInUse() const { return voicesInUse_.load(); }
    int keyRoot() const { return band_.keyRoot(); }
    // Audio thread.
    void mix(float* stereo, int frames);
    const Bank& bank() const { return bank_; }
    const Band& band() const { return band_; }

private:
    struct Voice {
        int sound = -1;
        float pos = 0, step = 1;
        float gl = 0, gr = 0, send = 0;
        int delay = 0;
        u32 age = 0;
    };
    struct Grain {
        float ph = 0, inc = 0, amp = 0, decay = 1, gl = 0, gr = 0;
    };
    void start(const Command& c);
    void mixChunk(float* out, int frames);
    void bed(float* out, float* send, int frames, float gain);
    void master(float* out, int frames);

    Bank bank_;
    Band band_;
    Hall hall_;
    int rate_ = 48000;
    Voice voices_[kVoices];
    static constexpr int kRing = 512;
    Command ring_[kRing];
    std::atomic<u32> head_{0}, tail_{0};
    std::atomic<int> dropped_{0}, voicesInUse_{0};
    std::atomic<float> intensity_{0}, flood_{0};
    std::atomic<bool> tone_{false};
    bool effectsOn_ = true, musicOn_ = true;
    float duck_ = 1, duckTarget_ = 1, duckHold_ = 0;
    u32 voiceAge_ = 0;
    double tonePhase_ = 0;
    static constexpr int kChunk = 1024;
    float musicLevel_ = 1, fxLevel_ = 1;
    std::atomic<float> musicLevelOut_{1};
    std::atomic<int> mixCalls_{0};
    float music_[kChunk * 2] = {}, musicSend_[kChunk * 2] = {}, send_[kChunk * 2] = {}, fx_[kChunk * 2] = {};
    // the flood bed
    float floodNow_ = 0, bedLfo_ = 0, grainClock_ = 0, bedTiny_ = 1e-12f;
    Svf bedF_[2];
    Noise bedN_[2], grainRng_;
    Grain grains_[10];
    // the master
    float compEnv_ = 0, compGain_ = 1, limGain_ = 1, dcL_ = 0, dcR_ = 0;
    Svf lowSplit_, harmHp_;
};

}  // namespace g2::audio
