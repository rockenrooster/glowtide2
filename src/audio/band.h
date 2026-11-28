#pragma once
// The band (LOOK_AND_SOUND 5.2, 5.3): GLOWTIDE 2's music, played live on the audio thread from song data. Every world
// has its own song: a key and a mode, a tempo, an eight-bar progression, an arpeggio, a groove and a motif; a Titan
// plays the song's darker variant. The tide sets how much of the band plays: the pad alone when calm, then the prism
// arpeggio, the bass, the kick, the hats, the snare, the fills and, at a full flood, the beacon lead. Every gate the
// flood passes sounds a prism note from the chord the band is on, on the next thirty-second note, so the flood plays an
// arpeggio in key and in time (one note a slot: about sixteen a second at most).
//
// Voices: the aurora pad (two detuned saws a note, a low-pass that opens with the tide), the prism (two-operator FM
// glass, sent through a ping-pong delay), the bass (a sub and a saw through a closing filter, ducked by the kick), the
// drums (kick, snare, hats, toms, a crash and its swell), the beacon lead and, for a Titan, the brass. No allocation,
// lock or log on the audio thread (the delay's lines are made in init).

#include <atomic>

#include "audio/dsp.h"
#include "core/types.h"

namespace g2::audio {

struct Song;

class Band {
public:
    void init(int rate);
    // Audio thread (the mixer's commands).
    void setSong(int world, bool titan);       // at the next bar line
    void setIntensity(float x) { want_ = x; }  // below 0: HUSH (the pad alone); 0..1 the tide
    // A gate's note: rung 0..10 up the chord, vel 0..1, pan -1..1; kind 0 a pass (chord: the rung and the two above
    // it), 1 a divide (muted, an octave down), 2 a heavy gate (a deep strike).
    void gateNote(int rung, float vel, float pan, int kind, bool chord);
    void cadence(bool win);  // a win resolves on the tonic with a crash; a loss sinks the band for a few seconds
    // Adds n frames (stereo, interleaved): the music and its reverb send, the gates' notes (an effect) and theirs.
    void render(float* music, float* musicSend, float* fx, float* fxSend, int frames);
    // Audio thread: a note of the chord the band is on, k 0..7 up two octaves from C6 or above (the flood's glitter).
    int glitterNote(int k) const;
    // Any thread: the song's tonic (MIDI, C3..B3) for the tonal one-shots.
    int keyRoot() const { return keyRoot_.load(std::memory_order_relaxed); }
    // Tests: the world playing, whether its Titan variant, the bar.
    int world() const { return nowWorld_; }
    bool titan() const { return titan_; }
    int bar() const { return bar_; }

private:
    struct Fm {
        bool on = false;
        float pc = 0, pm = 0, inc = 0, ratio = 2, idx = 0, idxDecay = 1, amp = 0, ampDecay = 1, att = 1, attInc = 1;
        float gl = 0, gr = 0, echo = 0, send = 0;
        bool fx = false;  // a gate's note: on the effects' bus
        u32 age = 0;
    };
    struct PadSlot {
        Saw a[4], b[4];
        float incA[4] = {}, incB[4] = {};
        int n = 0;
        float env = 0, target = 0;
    };
    struct Drum {
        bool on = false;
        u8 kind = 0;  // 0 kick, 1 snare, 2 closed hat, 3 open hat, 4 tom, 5 crash, 6 swell
        float t = 0, vel = 0, ph = 0, f0 = 0, gl = 0.7f, gr = 0.7f, send = 0, len = 1;
        float e1 = 1, e2 = 1, k1 = 1, k2 = 1, knock = 0;  // two envelopes and their decay a sample; the kick's knock phase
        Svf f;
        Noise n;
    };
    struct Pending {
        int rung = -1;
        float vel = 0, pan = 0;
        int kind = 0;
        bool chord = false;
    };

    void step();
    void control();
    void flushGate();
    void startPad(int degree);
    void playFm(float midi, float vel, float pan, float ratio, float index, float decay, float echo, float send, bool fx = false);
    void playBass(float midi, float vel);
    void playDrum(int kind, float vel, float f0 = 0, float pan = 0, float len = 1);
    void playLead(float midi, float vel);
    void playBrass(int degree);
    void chordTones(int degree, int out[4]) const;  // semitones above the tonic, ascending (root, then within 14)
    int scaleNote(int degree) const;
    int chordBase(int lo) const;  // the chord's root moved into [lo, lo + 12)
    float level() const;          // the layers' tide: the tide, a Titan's floor, HUSH
    void applySong();

    int rate_ = 48000;
    float R_ = 48000;
    const Song* song_ = nullptr;
    bool titan_ = false;
    int wantWorld_ = 1, nowWorld_ = 1;
    bool wantTitan_ = false, songPending_ = false;
    std::atomic<int> keyRoot_{50};
    double stepLen_ = 6000, stepPos_ = 0;
    bool halfDone_ = false;
    int step_ = -1;  // sixteenths since the song began
    int bar_ = -1;
    float want_ = 0, xs_ = 0;  // the tide asked for, smoothed
    int chord_ = -1;           // the bar's chord (a scale degree)
    int tones_[4] = {0, 4, 7, 12};
    int cadenceBars_ = 0;
    float sink_ = 0;  // 1 just after a loss, falling to 0: the band's filter closed and its level down
    float gateRecent_ = 0;  // how many gates' notes lately (a quarter each, fading over 0.6 s)
    float tiny_ = 1e-12f;

    Fm fm_[18];
    u32 fmAge_ = 0;
    PadSlot pad_[2];
    int padNow_ = 0;
    Svf padF_[2];
    float padAtk_ = 0, padRel_ = 0, padLfo_ = 0;
    // bass
    bool bassOn_ = false;
    float bassPh_ = 0, bassInc_ = 0, bassEnv_ = 0, bassAmp_ = 0, bassDecay_ = 1, bassCut_ = 0;
    Saw bassSaw_;
    Svf bassF_;
    // lead
    bool leadOn_ = false;
    float leadPh_ = 0, leadInc_ = 0, leadTarget_ = 0, leadEnv_ = 0, leadGate_ = 0, leadT_ = 0, vibPh_ = 0;
    // brass (a Titan)
    PadSlot brass_;
    Svf brassF_[2];
    float brassT_ = 99, brassE_ = 0, brassK_ = 1;
    Drum drums_[14];
    float duck_ = 0, duckDecay_ = 1;  // the kick's sidechain
    Pending pending_[4];
    Noise rng_;
    PingPong echo_;
    int ctrl_ = 0;
};

}  // namespace g2::audio
