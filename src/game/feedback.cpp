#include "game/feedback.h"

#include <cmath>

#include "core/clock.h"

namespace g2 {

using namespace audio;
using namespace sim;

void Feedback::play(int sound, float gain, float pan, float pitch, float delay) {
    if (!sound_ || !mixer_) return;
    mixer_->play(sound, gain, clampv(pan, -1.0f, 1.0f), pitch, delay);
}

bool Feedback::every(float& last, float time, float gap) {
    if (time - last < gap && time >= last) return false;
    last = time;
    return true;
}

void Feedback::haptic(int kind, float) {
    if (!haptics_) return;
    // At most twelve a second of wall-clock time (GD 17), slow motion included: the oldest of the last twelve must be a
    // second old (1.05 s: the pulses go out with the next frame, a few ms later).
    const double now = nowSeconds();
    if (hapticTimes_[hapticHead_] != 0 && now - hapticTimes_[hapticHead_] < 1.05) return;
    hapticTimes_[hapticHead_] = now;
    hapticHead_ = (hapticHead_ + 1) % 12;
    if (pendingCount_ < 16) pending_[pendingCount_++] = kind;
}

int Feedback::takeHaptics(int* out, int max) {
    const int n = minv(max, pendingCount_);
    for (int i = 0; i < n; ++i) out[i] = pending_[i];
    pendingCount_ = 0;
    return n;
}

void Feedback::star(int k) { play(kSndStar0 + clampv(k, 0, 2), 0.7f, 0); }
void Feedback::uiTap() { play(kSndUiTap, 0.5f, 0); }
void Feedback::card() { play(kSndChime, 0.35f, 0.3f, 0.75f); }

void Feedback::setTide(const World& w, bool paused) {
    if (!mixer_) return;
    const double rel = double(w.tide) / double(maxv<i64>(1, w.def.P));
    const float x = rel > 1 ? float(std::log10(rel)) / 4.0f : 0.0f;
    mixer_->setIntensity(clampv(x, 0.0f, 1.0f));
    shots_ = paused ? 0 : w.s.n;
    // the flood bed: 10 shots a third, 100 two thirds, a thousand the whole
    mixer_->setFlood(shots_ > 0 && sound_ ? clampv(float(std::log10(1.0 + double(shots_))) / 3.0f, 0.0f, 1.0f) : 0.0f);
}

void Feedback::reset(const LevelDef& d) {
    for (int g = 0; g < d.gateCount; ++g) {
        gateKind_[g] = d.gates[g].kind;
        gateNoteAt_[g] = -1;
    }
    lastPip_ = lastChip_ = lastPop_ = lastThump_ = lastTink_ = lastPff_ = lastTick_ = lastZap_ = lastGateHaptic_ = lastHit_ = lastBoom_ =
        lastDiv_ = lastHeavy_ = lastGateSnd_ = lastBigGate_ = lastFormula_ = -10;
}

void Feedback::onTick(const World& w, float t) {
    auto pan = [](float x) { return x / 6.0f; };
    auto rnd = [&]() {
        rng_ = rng_ * 1664525u + 1013904223u;
        return float(rng_ >> 8) / 16777216.0f;
    };
    for (int i = 0; i < w.eventCount; ++i) {
        const Event& e = w.events[i];
        switch (e.type) {
            case kEvFire:  // droplets while the stream is small; past that the flood bed carries it
                if (shots_ < 60 && every(lastPip_, t, 0.11f))
                    play(kSndPip, 0.12f * (1.0f - float(shots_) / 60.0f), pan(w.launcherX), 0.95f + 0.1f * rnd());
                break;
            case kEvBarrelFire:
                if (e.a == kUCannon || e.a == kUMortar) {
                    if (every(lastBoom_, t, 0.12f)) play(kSndBoom, 0.35f, pan(w.launcherX), 1.3f + 0.2f * rnd());
                } else if (e.a == kURocket || e.a == kUComet) {
                    play(kSndWhoosh, 0.25f, pan(w.launcherX), 1.2f);
                } else if (e.a == kUArc || e.a == kUStatic) {
                    if (every(lastZap_, t, 0.08f)) play(kSndZap, 0.25f, pan(w.launcherX), 1.2f);
                } else if (e.a == kUFrostLance) {
                    if (every(lastTick_, t, 0.1f)) play(kSndFreeze, 0.18f, pan(w.launcherX), 1.4f);
                } else if (every(lastTick_, t, 0.08f)) {
                    play(kSndTick, 0.25f, pan(w.launcherX), 0.8f + 0.3f * rnd());
                }
                break;
            case kEvGatePass: {
                // A gate's sound is its own, not the band's (the owner, 2026-11-28: the music-tied notes were "kind of
                // annoying"): a crisp glass tick for a multiplier, a calculator's key click, a heavy gate's thump, and a
                // low chime under a big multiplier. Fixed pitches with a little jitter, at most twenty a second.
                const int g = clampv(e.a, 0, kMaxGates - 1);
                if (t - gateNoteAt_[g] < 0.09f && t >= gateNoteAt_[g]) break;
                gateNoteAt_[g] = t;
                if (every(lastGateHaptic_, t, 0.085f)) haptic(kHapticLight, t);
                if (!every(lastGateSnd_, t, 0.05f)) break;
                const float vel = minv(1.0f, 0.55f + 0.08f * float(e.b));
                const int kind = gateKind_[g];
                if (kind == kGHeavy) {
                    if (every(lastHeavy_, t, 0.25f)) play(kSndThump, 0.35f, pan(e.x), 0.8f);
                } else if (kind >= kGAdd && kind <= kGEquation) {
                    play(kSndTink, 0.15f * vel, pan(e.x), 1.2f + 0.05f * rnd());
                } else {
                    play(kSndTick, 0.2f * vel, pan(e.x), 1.3f + 0.06f * rnd());
                }
                if (e.v >= 10 && every(lastBigGate_, t, 0.45f)) play(kSndChime, 0.16f, pan(e.x), 0.7f);
                break;
            }
            case kEvGateDiv:  // the breath of a stream cut down
                if (e.b > 0 && every(lastDiv_, t, 0.12f)) play(kSndPff, 0.26f, pan(e.x), 0.85f + 0.06f * rnd());
                break;
            case kEvGateReveal: play(kSndChime, 0.4f, pan(e.x), 1.2f); break;
            case kEvGateChange:
                if (e.b == 5) play(kSndFreeze, 0.5f, pan(e.x));
                else if (e.b == 6) play(kSndChime, 0.45f, pan(e.x), 1.5f);
                else if (e.b == 8) {  // a temporary gate comes: a zap for a bad one, a bright bell for the rest
                    if (e.a >= 0 && e.a < w.def.gateCount && gateHurts(w.def.gates[e.a].kind)) play(kSndZap, 0.55f, pan(e.x), 0.7f);
                    else play(kSndChime, 0.45f, pan(e.x), 1.9f);
                } else if (e.b == 9) play(kSndWhoosh, 0.3f, pan(e.x), 1.3f);  // and goes
                else play(kSndCrack, 0.4f, pan(e.x), 1.2f);
                break;
            case kEvReservoir:
                if (every(lastTink_, t, 0.07f)) play(kSndTink, 0.25f, pan(e.x), 1.2f + 0.3f * rnd());
                break;
            case kEvHit:  // by what was hit: armour rings, a shield or a mirror hums, the null and the sponge swallow
                if (e.b == 1) {
                    if (every(lastHit_, t, 0.07f)) play(kSndClang, 0.22f, pan(e.x), 0.9f + 0.3f * rnd());
                } else if (e.b == 2 || e.b == 5) {
                    if (every(lastHit_, t, 0.08f)) play(kSndShield, 0.22f, pan(e.x), 0.9f + 0.2f * rnd());
                } else if (e.b == 3 || e.b == 4) {
                    if (every(lastHit_, t, 0.09f)) play(kSndPff, 0.25f, pan(e.x), 1.6f);
                } else if (e.b == 6) {
                    if (every(lastHit_, t, 0.08f)) play(kSndSplash, 0.15f, pan(e.x), 1.8f);
                } else if (every(lastChip_, t, 0.05f)) {
                    play(kSndChip, 0.22f, pan(e.x), 0.9f + 0.25f * rnd());
                }
                break;
            case kEvKill: {
                const bool big = (kEnemies[clampv(e.a, 0, kEKindsTotal - 1)].traits & kTBig) != 0;
                if (big) {
                    play(kSndShatterBig, 0.6f, pan(e.x));
                    play(kSndBoom, 0.4f, pan(e.x), 0.8f);
                    haptic(kHapticMedium, t);
                } else if (every(lastPop_, t, 0.045f)) {
                    play(kSndPopLow, 0.3f, pan(e.x), 0.9f + 0.3f * rnd());
                }
                break;
            }
            case kEvSplash:
                if (e.a == kUAcid || e.a == kUTidal) play(kSndSplash, 0.35f, pan(e.x));
                else if (every(lastBoom_, t, 0.07f)) play(kSndBoom, 0.45f, pan(e.x), 1.0f + 0.2f * rnd());
                break;
            case kEvChain:
                if (every(lastZap_, t, 0.06f)) play(kSndZap, 0.3f, pan(e.x), 1.0f + 0.3f * rnd());
                break;
            case kEvBeam:
                if (e.a == kUAirstrike) play(kSndWhoosh, 0.6f, pan(e.x), 0.8f), play(kSndBoom, 0.6f, pan(e.x), 0.9f, 0.2f);
                else if (every(lastZap_, t, 0.07f)) play(kSndLaser, e.a == kURailgun ? 0.5f : 0.25f, pan(e.x), e.a == kURailgun ? 0.7f : 1.3f);
                break;
            case kEvSpawn:
                if (kEnemies[clampv(e.a, 0, kEKindsTotal - 1)].traits & kTBig) play(kSndRoar, 0.35f, pan(e.x), 1.3f);
                break;
            case kEvEnemyAct:
                if (e.b == 7) play(kSndZap, 0.4f, pan(e.x), 0.7f);
                else if (e.b == 4) play(kSndSplash, 0.25f, pan(e.x), 1.4f);
                else if (e.b == 2) play(kSndLaser, 0.2f, pan(e.x), 2.0f);
                else if (e.b == 3 || e.b == 9) play(kSndPopLow, 0.3f, pan(e.x), 0.7f);
                break;
            case kEvPool: play(kSndSplash, 0.3f, pan(e.x), 0.8f); break;
            case kEvStrikeWarn:
                if (every(lastTick_, t, 0.25f)) play(kSndAlarm, 0.25f, pan(e.x));
                break;
            case kEvStrike:
                if (e.a == kStLightning) play(kSndZap, 0.6f, pan(e.x), 0.6f), play(kSndCrack, 0.5f, pan(e.x), 0.8f);
                else if (e.a == kStIcicle) play(kSndFreeze, 0.5f, pan(e.x));
                else if (e.a == kStAvalanche) play(kSndRumble, 0.6f, pan(e.x));
                else play(kSndBoom, 0.55f, pan(e.x), 0.85f);
                break;
            case kEvMountainHit:
                if (every(lastThump_, t, 0.11f)) {
                    const double share = double(e.v) / double(maxv<i64>(1, w.m.hpMax));
                    play(kSndThump, clampv(0.2f + float(share) * 60.0f, 0.2f, 0.6f), pan(e.x), 0.9f + 0.2f * rnd());
                }
                break;
            case kEvMountainStage:  // the crack, the chunks breaking away and landing
                play(kSndCrack, 0.8f, 0);
                play(kSndShatterBig, 0.7f, 0, 0.9f, 0.04f);
                play(kSndRumble, 0.6f, 0);
                play(kSndDebris, 0.6f, 0.2f * (rnd() - 0.5f), 0.9f + 0.2f * rnd(), 0.45f);
                if (mixer_) mixer_->duck(0.5f);
                haptic(kHapticMedium, t);
                break;
            case kEvMountainPhase:
                play(kSndRoar, 0.8f, 0);
                play(kSndRumble, 0.7f, 0, 0.8f);
                if (mixer_) mixer_->duck(0.8f);
                haptic(kHapticStrong, t);
                break;
            case kEvMountainMove:
                if (e.b == 0 && (e.a == kMvLightning || e.a == kMvLightWall)) play(kSndZap, 0.3f, 0, 0.8f);
                else if (e.b == 0 && (e.a == kMvAvalanche || e.a == kMvErupt)) play(kSndRumble, 0.4f, 0, 1.2f);
                break;
            case kEvPartHit:
                if (every(lastChip_, t, 0.06f)) play(kSndClang, 0.15f, pan(e.x), 0.7f);
                break;
            case kEvPartDown:
                play(kSndShatterBig, 0.6f, pan(e.x));
                play(kSndBoom, 0.5f, pan(e.x), 0.9f);
                haptic(kHapticMedium, t);
                break;
            case kEvCoreHit:
                play(kSndCoreHit, 0.75f, pan(e.x));
                haptic(kHapticStrong, t);
                break;
            case kEvWin:  // the mountain falls: rumble, the break, the chunks landing; the band resolves on its tonic
                play(kSndRumble, 0.8f, 0, 0.7f);
                play(kSndShatterBig, 0.8f, 0, 0.8f, 0.1f);
                play(kSndDebris, 0.7f, 0, 0.8f, 0.6f);
                play(kSndWinChord, 0.75f, 0, 1.0f, 0.5f);
                if (mixer_) mixer_->cadence(true), mixer_->duck(1.2f);
                haptic(kHapticWin, t);
                break;
            case kEvLose:
                play(kSndLose, 0.7f, 0);
                if (mixer_) mixer_->cadence(false);
                haptic(kHapticLose, t);
                break;
            case kEvGeodeAppear: play(kSndTink, 0.35f, pan(e.x), 1.5f); break;
            case kEvGeodeHit:
            case kEvRingCharge:
                if (every(lastTink_, t, 0.06f)) play(kSndTink, 0.25f, pan(e.x), 1.0f + 0.5f * rnd());
                break;
            case kEvPlateHit:
                if (every(lastTink_, t, 0.07f)) play(kSndClang, 0.15f, pan(e.x), 1.4f);
                break;
            case kEvPlateBreak: play(kSndShatterSmall, 0.5f, pan(e.x)); break;
            case kEvGeodeOpen:
            case kEvRingOpen:
                play(kSndGeodeOpen, 0.7f, pan(e.x));
                haptic(kHapticDouble, t);
                break;
            case kEvGeodeLost: play(kSndPff, 0.4f, pan(e.x), 0.6f); break;
            case kEvUpgrade: play(kSndChime, 0.55f, pan(e.x)); break;
            case kEvPowerUp:  // a power-up: a bright bell and a rush
                play(kSndChime, 0.5f, pan(e.x), 1.6f);
                play(kSndWhoosh, 0.35f, pan(e.x), 1.4f, 0.03f);
                haptic(kHapticLight, t);
                break;
            case kEvNova: play(kSndBoom, 0.25f, pan(e.x), 1.7f); break;
            case kEvPulse:  // PULSE: a deep boom and a rush up the lane
                play(kSndBoom, 0.6f, pan(e.x), 0.8f);
                play(kSndWhoosh, 0.5f, pan(e.x), 0.9f, 0.04f);
                haptic(kHapticStrong, t);
                break;
            case kEvBank: play(kSndTick, 0.18f, pan(e.x), 0.8f + 0.9f * float(e.v) / 100.0f); break;  // rising as it fills
            case kEvComet:
                play(kSndWhoosh, 0.5f, pan(e.x), 1.2f);
                play(kSndChime, 0.35f, pan(e.x), 1.3f, 0.05f);
                haptic(kHapticLight, t);
                break;
            case kEvCombo: play(kSndChime, 0.3f + 0.02f * float(e.a), 0, 0.9f + 0.08f * float(e.a)); break;
            case kEvComboBreak: if (e.a >= 5) play(kSndPff, 0.35f, 0, 0.7f); break;
            case kEvFormula:
                if (every(lastFormula_, t, 0.35f)) {
                    play(kSndChime, 0.4f, pan(e.x), 1.8f);
                    play(kSndTink, 0.3f, pan(e.x), 1.5f, 0.06f);
                }
                break;
            case kEvWave: play(kSndHorn, 0.45f, 0); break;
            case kEvTowerFire:
                if (every(lastTick_, t, 0.06f)) {
                    if (e.b == 4) play(kSndLaser, 0.15f, pan(e.x), 1.6f);
                    else if (e.b == 3) play(kSndZap, 0.18f, pan(e.x), 1.3f);
                    else if (e.b == 2) play(kSndWhoosh, 0.15f, pan(e.x), 1.6f);
                    else play(kSndTick, 0.22f, pan(e.x), 1.2f);
                }
                break;
            case kEvTowerHit: play(kSndClang, 0.25f, pan(e.x), 0.8f); break;
            case kEvTowerDown: play(kSndShatterSmall, 0.6f, pan(e.x), 0.8f); break;
            case kEvTowerUp: play(kSndClang, 0.4f, pan(e.x), 0.6f); break;
            case kEvAlly:
                if (e.b == 0) play(kSndThump, 0.5f, pan(e.x), 0.7f);
                else if (e.b == 3) play(kSndWhoosh, 0.35f, pan(e.x), 0.9f);
                else if (e.b == 4) play(kSndBoom, 0.7f, pan(e.x), 0.8f), play(kSndWhoosh, 0.5f, pan(e.x), 0.7f);
                else if (e.b == 2 && every(lastTick_, t, 0.08f)) play(kSndLaser, 0.12f, pan(e.x), 1.8f);
                break;
            case kEvPower:
                if (e.a == kUMeteor) play(kSndWhoosh, 0.5f, pan(e.x), 0.7f), play(kSndBoom, 0.8f, pan(e.x), 0.75f, 0.15f);
                else if (e.a == kUTidal) play(kSndSplash, 0.7f, 0, 0.6f);
                else if (e.a == kUSingularity) play(kSndRumble, 0.6f, pan(e.x), 1.6f);
                else if (e.a == kUTimeWarp) play(kSndFreeze, 0.5f, 0, 0.6f);
                else if (e.a == kUOverdrive) play(kSndChime, 0.4f, 0, 1.3f);
                else play(kSndBoom, 0.5f, pan(e.x));
                break;
            case kEvBlessing:
                play(kSndWinChord, 0.45f, 0, 1.5f);
                play(kSndChime, 0.5f, 0);
                break;
            case kEvBarrierHit:
                if (every(lastChip_, t, 0.07f)) play(kSndChip, 0.2f, pan(e.x), 0.8f);
                break;
            case kEvBarrierBreak: play(kSndShatterBig, 0.6f, pan(e.x), 1.1f); break;
            case kEvBarrierRise: play(kSndRumble, 0.35f, pan(e.x), 1.4f); break;
            case kEvMineBoom:
                if (every(lastBoom_, t, 0.06f)) play(kSndBoom, 0.5f, pan(e.x), 1.1f);
                break;
            case kEvSpikeHit:
                if (every(lastChip_, t, 0.08f)) play(kSndClang, 0.15f, pan(e.x), 1.6f);
                break;
            case kEvConvert: play(kSndPff, 0.3f, pan(e.x), 0.7f); break;
            case kEvDawn: play(kSndWinChord, 0.6f, 0, 0.75f); break;
            default: break;
        }
    }
}

}  // namespace g2
