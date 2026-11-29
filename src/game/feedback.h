#pragma once
// Feedback (GAME_DESIGN 16, 17): the simulation's events become sounds for the mixer and haptic pulses, with rate limits.
// No graphics: the headless tool renders audio through it too.

#include "audio/mixer.h"
#include "sim/world.h"

namespace g2 {

enum HapticKind { kHapticLight = 0, kHapticMedium = 1, kHapticStrong = 2, kHapticWin = 3, kHapticLose = 4, kHapticDouble = 5 };

class Feedback {
public:
    void init(audio::Mixer* mixer) { mixer_ = mixer; }
    void setEnabled(bool sound, bool haptics) {
        sound_ = sound;
        haptics_ = haptics;
    }
    void reset(const sim::LevelDef& d);  // a new level: the gate rows for the pop ladder
    // After each tick; `time` is the view's clock in seconds.
    void onTick(const sim::World& w, float time);
    void star(int k);  // a star lands on the result screen (0..2)
    void uiTap();
    void card();       // a first meeting's card slides in
    // Each frame: the music's intensity follows the tide, the flood bed the stream's size (silent while paused).
    void setTide(const sim::World& w, bool paused);

    // Haptic requests since the last call (the platform plays them).
    int takeHaptics(int* out, int max);

private:
    void play(int sound, float gain, float pan, float pitch = 1.0f, float delay = 0.0f);
    bool every(float& last, float time, float gap);
    void haptic(int kind, float time);

    audio::Mixer* mixer_ = nullptr;
    bool sound_ = true, haptics_ = true;
    u8 gateKind_[sim::kMaxGates] = {};
    float gateNoteAt_[sim::kMaxGates] = {};
    float lastPip_ = -1, lastChip_ = -1, lastPop_ = -1, lastThump_ = -1, lastTink_ = -1, lastPff_ = -1, lastTick_ = -1,
          lastZap_ = -1, lastGateHaptic_ = -1, lastHit_ = -1, lastBoom_ = -1, lastDiv_ = -1, lastHeavy_ = -1,
          lastGateSnd_ = -1, lastBigGate_ = -1, lastFormula_ = -1;
    int shots_ = 0;  // the stream's size at the last setTide
    double hapticTimes_[12] = {};  // wall clock, seconds
    int hapticHead_ = 0;
    int pending_[16] = {};
    int pendingCount_ = 0;
    u32 rng_ = 12345;
};

}  // namespace g2
