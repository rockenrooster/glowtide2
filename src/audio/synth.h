#pragma once
// GLOWTIDE 2's one-shot sounds (LOOK_AND_SOUND 5.4), synthesized once at start-up from layered recipes into mono float
// buffers: light is glass, air and bells; the gloom is dark, wet and low; stone and metal have grit and ring. Each
// sound has its voice limit, its share of the hall (the reverb send) and, when it is tonal, the key it was baked in, so
// the mixer can move it into the band's key. The music is not here: the band (band.h) plays it live.

#include <vector>

#include "core/types.h"

namespace g2::audio {

enum SoundId {
    kSndPip,          // the lantern fires: a droplet of light (sparse: the flood bed carries a big stream)
    kSndTick,         // a barrel fires: a small mechanism
    kSndPff,          // a dividing gate, a null hit, a loss: a muffled falling breath
    kSndChip,         // a hit on the gloom: a wet dark tap
    kSndShatterSmall, // a plate or a tower breaks: glass and grit
    kSndShatterBig,   // a big one dies: a boom under glass and sparks
    kSndThump,        // the mountain is hit: stone
    kSndCrack,        // the mountain cracks: a split, grit and a creak
    kSndPopLow,       // the gloom dissolves in the light: a dark gulp, then a sparkle
    kSndCoreHit,      // the lantern is bitten: a heavy, dissonant hit
    kSndWinChord,     // a shimmering chord of bells over a swell (tonal)
    kSndStar0, kSndStar1, kSndStar2,  // three bells (tonal)
    kSndLose,         // a dark swell that falls
    kSndUiTap,        // a crisp glass tick
    kSndTink,         // a geode is hit: a glass tap (tonal)
    kSndGeodeOpen,    // a crack and a rising run of glass (tonal)
    kSndBoom,         // cannon, mortar, meteor, mines: a punch, a body and a tail
    kSndZap,          // tesla, arcs, chains, static: an electric buzz and crackle
    kSndLaser,        // railgun, laser, lighthouse: a resonant sweep
    kSndWhoosh,       // rockets, the phoenix, an airstrike, a comet
    kSndClang,        // armour: struck metal
    kSndRumble,       // an avalanche, a phase: deep stone
    kSndRoar,         // a Titan, a giant: a growl through a vowel
    kSndSplash,       // acid, the tide, pools: liquid and bubbles
    kSndChime,        // an upgrade gained: a rising run of bells (tonal)
    kSndAlarm,        // a strike is coming: two tones
    kSndFreeze,       // frost, ice: crystals and hiss
    kSndHorn,         // a wave arrives: a low horn swelling
    kSndShield,       // a shield or a reflection: a ringing hum
    kSndDebris,       // the mountain's broken chunks land: a stone clatter
    kSndCount
};

struct Sound {
    const float* data = nullptr;
    int len = 0;
};

// Per sound: how many voices at once, its reverb send (0..1), and the MIDI note of the key it was baked in (0: not
// tonal; tonal sounds are moved to the band's key by the mixer, within half an octave).
struct SoundInfo {
    u8 limit;
    float send;
    u8 keyMidi;
};
const SoundInfo& soundInfo(int id);

class Bank {
public:
    void build(int sampleRate);
    const Sound& get(int id) const { return s_[id]; }
    int rate() const { return rate_; }

private:
    int rate_ = 48000;
    std::vector<float> store_[kSndCount];
    Sound s_[kSndCount];
};

float midiHz(float midi);

}  // namespace g2::audio
