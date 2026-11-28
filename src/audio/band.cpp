#include "audio/band.h"

#include <cmath>

namespace g2::audio {

namespace {

constexpr i8 kRest = -100, kHold = -101;
enum Mode : u8 { kIonian, kDorian, kPhrygian, kLydian, kMixolydian, kAeolian, kHarmonicMinor, kPhrygianDominant };
const u8 kModes[8][7] = {
    {0, 2, 4, 5, 7, 9, 11},  // ionian
    {0, 2, 3, 5, 7, 9, 10},  // dorian
    {0, 1, 3, 5, 7, 8, 10},  // phrygian
    {0, 2, 4, 6, 7, 9, 11},  // lydian
    {0, 2, 4, 5, 7, 9, 10},  // mixolydian
    {0, 2, 3, 5, 7, 8, 10},  // aeolian
    {0, 2, 3, 5, 7, 8, 11},  // harmonic minor
    {0, 1, 4, 5, 7, 8, 10},  // phrygian dominant
};

// Arpeggios: sixteen steps of chord tones (0..3; +4 an octave up).
const i8 kArps[5][16] = {
    {0, 1, 2, 3, 4, 3, 2, 1, 0, 1, 2, 3, 4, 5, 6, 5},  // rise
    {0, 4, 1, 4, 2, 4, 1, 4, 0, 4, 2, 5, 3, 5, 2, 4},  // pulse
    {0, 2, 1, 3, 2, 4, 3, 5, 4, 6, 5, 7, 6, 4, 5, 3},  // pendulum
    {7, 6, 5, 4, 6, 5, 4, 3, 5, 4, 3, 2, 4, 3, 2, 1},  // cascade
    {0, 2, 4, 6, 7, 5, 3, 1, 0, 3, 5, 7, 6, 4, 2, 1},  // waves
};

// Grooves: a bar of sixteenths for the kick, the snare, the hats and the bass.
struct Groove {
    u16 kick, snare, hat, bass;
};
constexpr u16 pat(const char* s) {
    u16 m = 0;
    for (int i = 0; i < 16; ++i)
        if (s[i] == 'x') m = u16(m | (1u << (15 - i)));
    return m;
}
const Groove kGrooves[4] = {
    {pat("x...x...x...x..."), pat("....x.......x..."), pat("..x...x...x...x."), pat("x.....x.x.....x.")},  // drive
    {pat("x.........x....."), pat("........x......."), pat("x.x.x.x.x.x.x.x."), pat("x.........x.....")},  // half time
    {pat("x.....x...x....."), pat("....x.......x..x"), pat("x.xxx.xxx.xxx.xx"), pat("x.....x...x..x..")},  // broken
    {pat("x..x..x.x..x..x."), pat("....x.......x..."), pat("x...x...x...x..."), pat("x..x..x.x..x..x.")},  // march
};

}  // namespace

// A world's song: its tonic (a pitch class), mode and tempo; eight bars of chords (scale degrees, 0 the tonic); the
// Titan's mode and chords; the arpeggio and the grooves; the beacon's motif (scale degrees on eighths over two bars,
// 7 an octave up); the prism's colour (the FM ratio: 1 organ, 1.41 and 2.76 glass, 2 mallet, 3.01 chime, 3.5 bell);
// how bright the pad is at a calm tide.
struct Song {
    const char* name;
    float bpm;
    u8 root, mode;
    i8 prog[8];
    u8 titanMode;
    i8 titanProg[8];
    u8 arp, groove, titanGroove;
    i8 motif[16];
    float ratio, bright;
};

namespace {
constexpr i8 R = kRest, H = kHold;
const Song kSongs[10] = {
    {"DAWNREACH: D lydian, sunrise", 104, 2, kLydian, {0, 1, 5, 4, 0, 1, 2, 4}, kAeolian, {0, 5, 2, 6, 0, 5, 3, 4}, 0, 0, 3,
     {4, H, 5, H, 7, H, 6, 4, 2, H, 4, H, 1, H, 0, R}, 3.5f, 0.5f},
    {"EMBERDEEP: E phrygian, heat", 112, 4, kPhrygian, {0, 1, 0, 6, 0, 1, 5, 6}, kPhrygianDominant, {0, 1, 6, 1, 0, 1, 6, 0}, 2, 2, 3,
     {0, 1, 0, R, 4, 3, 1, H, 0, 1, 3, 4, 5, H, 4, R}, 2.0f, 0.4f},
    {"FROSTVEIL: B dorian, glass and air", 96, 11, kDorian, {0, 3, 2, 6, 0, 3, 4, 6}, kAeolian, {0, 5, 6, 4, 0, 5, 6, 4}, 3, 1, 3,
     {7, H, H, 6, 4, H, 3, H, 4, H, H, 2, 1, H, H, R}, 1.41f, 0.65f},
    {"VERDANT HOLLOW: G mixolydian, woods", 100, 7, kMixolydian, {0, 6, 3, 0, 0, 6, 5, 3}, kDorian, {0, 6, 3, 0, 0, 2, 6, 3}, 1, 2, 3,
     {0, 2, 4, H, 5, 4, 2, H, 6, H, 4, 2, 0, H, H, R}, 2.0f, 0.5f},
    {"STORMCROWN: C minor, the storm", 120, 0, kAeolian, {0, 5, 2, 6, 0, 5, 3, 4}, kHarmonicMinor, {0, 5, 3, 4, 0, 5, 3, 4}, 0, 0, 3,
     {0, H, 4, H, 7, H, 6, 4, 5, H, 4, 2, 4, H, H, R}, 3.5f, 0.55f},
    {"SUNKEN REEF: A flat major, the deep", 92, 8, kIonian, {3, 4, 2, 5, 3, 4, 0, 0}, kAeolian, {0, 5, 6, 0, 0, 5, 3, 6}, 4, 1, 3,
     {4, H, 2, H, 1, H, 2, 4, 5, H, 4, H, 2, H, H, R}, 3.01f, 0.6f},
    {"PRISM DUNES: A phrygian dominant, heat haze", 108, 9, kPhrygianDominant, {0, 1, 0, 6, 0, 1, 3, 0}, kPhrygianDominant,
     {0, 1, 6, 1, 0, 3, 1, 0}, 2, 2, 3, {0, 1, 2, 1, 0, H, 4, H, 5, 4, 2, 1, 0, H, H, R}, 2.76f, 0.55f},
    {"BRASSWORKS: B flat dorian, machines", 116, 10, kDorian, {0, 3, 0, 6, 0, 3, 4, 6}, kAeolian, {0, 5, 6, 4, 0, 5, 6, 4}, 1, 0, 3,
     {0, R, 0, 2, R, 4, R, 3, 0, R, 0, 2, 4, 3, 2, R}, 1.0f, 0.45f},
    {"VOIDMARCH: C sharp minor, the dark", 88, 1, kAeolian, {0, 4, 5, 3, 0, 4, 5, 6}, kPhrygian, {0, 1, 0, 6, 0, 1, 5, 1}, 3, 3, 3,
     {4, H, H, 3, 2, H, H, R, 3, H, 2, H, 0, H, H, R}, 1.41f, 0.35f},
    {"GLOOMHEART: D harmonic minor, the end", 124, 2, kHarmonicMinor, {0, 5, 3, 4, 0, 5, 6, 4}, kHarmonicMinor,
     {0, 0, 5, 5, 3, 3, 4, 4}, 0, 0, 3, {7, H, 6, H, 5, H, 4, H, 5, 4, 3, H, 4, H, H, R}, 3.5f, 0.5f},
};

inline float coefFor(float seconds, float rate) { return 1.0f - std::exp(-1.0f / (seconds * rate)); }
inline float decayFor(float seconds, float rate) { return std::exp(-1.0f / (seconds * rate)); }

}  // namespace

void Band::init(int rate) {
    rate_ = rate;
    R_ = float(rate);
    padAtk_ = coefFor(0.35f, R_);
    padRel_ = coefFor(0.7f, R_);
    bassDecay_ = decayFor(0.38f, R_);
    duckDecay_ = decayFor(0.16f, R_);
    echo_.init(rate, 1.2f);
    rng_.s = 0x51ED27u;
    wantWorld_ = nowWorld_ = 1;
    wantTitan_ = titan_ = false;
    applySong();
    stepPos_ = stepLen_ - 1.0;
    for (Drum& d : drums_) d.n.s = 0x9E3779B9u ^ u32(&d - drums_);
}

void Band::applySong() {
    song_ = &kSongs[(maxv(1, wantWorld_) - 1) % 10];
    nowWorld_ = wantWorld_;
    titan_ = wantTitan_;
    songPending_ = false;
    stepLen_ = double(R_) * 60.0 / double(song_->bpm) / 4.0;
    keyRoot_.store(48 + song_->root, std::memory_order_relaxed);
    echo_.setTime(float(stepLen_ * 3.0) / R_);  // a dotted eighth
}

void Band::setSong(int world, bool titan) {
    if (world == nowWorld_ && titan == titan_ && !songPending_) return;
    wantWorld_ = world;
    wantTitan_ = titan;
    songPending_ = true;
}

int Band::scaleNote(int degree) const {
    const u8* m = kModes[titan_ ? song_->titanMode : song_->mode];
    const int oct = degree >= 0 ? degree / 7 : -((6 - degree) / 7);
    return int(m[degree - oct * 7]) + 12 * oct;
}

void Band::chordTones(int degree, int out[4]) const {
    const int r = scaleNote(degree);
    const int third = scaleNote(degree + 2) - r, fifth = scaleNote(degree + 4) - r;
    const int seventh = scaleNote(degree + 6) - r, ninth = scaleNote(degree + 8) - r - 12;
    // the colour: an added ninth over a plain triad, else its seventh (minor, or major over a major third), else the octave
    int colour = 12;
    if (ninth == 2 && fifth == 7) colour = 2;
    else if (seventh == 10 || (seventh == 11 && third == 4)) colour = seventh;
    int t[4] = {0, third, fifth, colour};
    for (int a = 1; a < 4; ++a)
        for (int b = a; b > 0 && t[b] < t[b - 1]; --b) {
            const int x = t[b];
            t[b] = t[b - 1];
            t[b - 1] = x;
        }
    for (int k = 0; k < 4; ++k) out[k] = r + t[k];
}

int Band::chordBase(int lo) const {
    int b = keyRoot_.load(std::memory_order_relaxed) + tones_[0];
    while (b < lo) b += 12;
    while (b >= lo + 12) b -= 12;
    return b;
}

float Band::level() const {
    if (want_ < 0) return -1.0f;
    float x = xs_;
    if (titan_) x = maxv(x, 0.55f);
    return x;
}

void Band::startPad(int degree) {
    int t[4];
    chordTones(degree, t);
    const int third = scaleNote(degree + 2) - t[0], fifth = scaleNote(degree + 4) - t[0];
    int colour = 12;
    for (int k = 1; k < 4; ++k) {
        const int d = t[k] - t[0];
        if (d == 2 || d == 10 || d == 11) colour = d;
    }
    // open voicing: the root, its fifth, the third an octave up, the colour above
    int base = keyRoot_.load(std::memory_order_relaxed) + t[0];
    while (base < 48) base += 12;
    while (base >= 60) base -= 12;
    const int notes[4] = {base, base + fifth, base + third + 12, base + (colour == 2 ? 14 : (colour == 12 ? 12 + fifth : colour))};
    pad_[padNow_].target = 0;
    padNow_ ^= 1;
    PadSlot& p = pad_[padNow_];
    p.n = 4;
    for (int k = 0; k < 4; ++k) {
        const float hz = midiToHz(float(notes[k]));
        p.incA[k] = hz * 0.99596f / R_;  // -7 cents
        p.incB[k] = hz * 1.00405f / R_;  // +7 cents
    }
    p.target = 1;
}

void Band::playFm(float midi, float vel, float pan, float ratio, float index, float decay, float echo, float send, bool fx) {
    Fm* v = nullptr;
    for (Fm& f : fm_)
        if (!f.on) {
            v = &f;
            break;
        }
    if (!v) {  // the quietest goes: a loud tail cut short would click
        float lo = 1e9f;
        for (Fm& f : fm_)
            if (f.amp < lo) lo = f.amp, v = &f;
    }
    const float hz = midiToHz(midi);
    if (!v || hz > R_ * 0.2f) return;
    v->on = true;
    v->pc = v->pm = 0;
    v->inc = hz / R_;
    v->ratio = ratio;
    v->idx = index * (0.55f + 0.45f * vel);
    v->idxDecay = decayFor(0.09f + 0.1f * decay, R_);
    v->amp = vel;
    v->ampDecay = decayFor(decay, R_);
    v->att = 0;
    v->attInc = 1.0f / (0.0015f * R_);
    const float a = (clampv(pan, -1.0f, 1.0f) + 1.0f) * 0.25f * kPi;
    v->gl = std::cos(a);
    v->gr = std::sin(a);
    v->echo = echo;
    v->send = send;
    v->fx = fx;
    v->age = ++fmAge_;
}

void Band::playBass(float midi, float vel) {
    bassOn_ = true;
    bassInc_ = midiToHz(midi) / R_;
    bassEnv_ = vel;
    bassCut_ = 1.0f;
}

void Band::playDrum(int kind, float vel, float f0, float pan, float len) {
    Drum* d = nullptr;
    for (Drum& x : drums_)
        if (!x.on) {
            d = &x;
            break;
        }
    if (!d) {  // the oldest goes
        float tMax = -1;
        for (Drum& x : drums_)
            if (x.t > tMax) tMax = x.t, d = &x;
    }
    d->on = true;
    d->kind = u8(kind);
    d->t = 0;
    d->vel = vel;
    d->ph = 0;
    d->f0 = f0;
    d->len = len;
    const float a = (clampv(pan, -1.0f, 1.0f) + 1.0f) * 0.25f * kPi;
    d->gl = std::cos(a);
    d->gr = std::sin(a);
    d->f = Svf{};
    d->e1 = d->e2 = 1.0f;
    d->knock = 0;
    auto k = [&](float a, float b) { d->k1 = decayFor(a, R_), d->k2 = decayFor(b, R_); };
    switch (kind) {
        case 0: d->send = 0.04f, k(0.24f, 0.03f); break;  // body; pitch and knock
        case 1: d->f.set(1900.0f, 0.8f, R_), d->send = 0.28f, k(0.05f, 0.13f); break;  // body; noise
        case 2: d->f.set(7600.0f, 0.7f, R_), d->send = 0.08f, k(0.035f, 1.0f); break;
        case 3: d->f.set(7600.0f, 0.7f, R_), d->send = 0.08f, k(0.2f, 1.0f); break;
        case 4: d->send = 0.22f, k(0.3f, 0.08f); break;  // body; pitch
        case 5: d->f.set(4800.0f, 0.6f, R_), d->send = 0.35f, k(1.1f, 1.0f); break;
        default: d->f.set(3200.0f, 0.7f, R_), d->send = 0.3f, k(1.0f, 1.0f); break;
    }
    if (kind == 0) duck_ = 1.0f;
}

void Band::playLead(float midi, float vel) {
    leadTarget_ = midiToHz(midi) / R_;
    if (!leadOn_ || leadEnv_ < 0.02f) leadInc_ = leadTarget_;
    leadOn_ = true;
    leadGate_ = vel;
    leadT_ = 0;
}

void Band::playBrass(int degree) {
    int t[4];
    chordTones(degree, t);
    int base = keyRoot_.load(std::memory_order_relaxed) + t[0];
    while (base < 40) base += 12;
    while (base >= 52) base -= 12;
    int fifth = 7;
    for (int k = 1; k < 4; ++k)
        if (t[k] - t[0] >= 6 && t[k] - t[0] <= 8) fifth = t[k] - t[0];
    const int notes[3] = {base, base + fifth, base + 12};
    brass_.n = 3;
    for (int k = 0; k < 3; ++k) {
        const float hz = midiToHz(float(notes[k]));
        brass_.incA[k] = hz * 0.9971f / R_;
        brass_.incB[k] = hz * 1.0029f / R_;
    }
    brassT_ = 0;
    brassE_ = 1.0f;
    brassK_ = decayFor(1.4f, R_);
}

void Band::gateNote(int rung, float vel, float pan, int kind, bool chord) {
    // Kept for the next thirty-second; when the slots are full the softest goes.
    int slot = -1;
    for (int i = 0; i < 4; ++i)
        if (pending_[i].rung < 0) {
            slot = i;
            break;
        }
    if (slot < 0) {
        float lo = 2;
        for (int i = 0; i < 4; ++i)
            if (pending_[i].vel < lo) lo = pending_[i].vel, slot = i;
        if (vel <= lo) return;
    }
    pending_[slot] = {clampv(rung, 0, 10), clampv(vel, 0.0f, 1.0f), pan, kind, chord};
}

void Band::flushGate() {
    int best = -1;
    float bv = -1;
    for (int i = 0; i < 4; ++i)
        if (pending_[i].rung >= 0 && pending_[i].vel > bv) bv = pending_[i].vel, best = i;
    if (best < 0) return;
    const Pending p = pending_[best];
    for (Pending& q : pending_) q.rung = -1;
    gateRecent_ = minv(3.0f, gateRecent_ + 0.25f);
    const int base = chordBase(60);
    auto note = [&](int r) { return float(base + (tones_[r % 4] - tones_[0]) + 12 * (r / 4)); };
    const float v = 0.3f + 0.5f * p.vel;
    if (p.kind == 1) {  // a divide: muted and an octave down
        playFm(note(p.rung) - 12.0f, v * 0.7f, p.pan, 1.0f, 0.7f, 0.1f, 0.12f, 0.12f, true);
    } else if (p.kind == 2) {  // a heavy gate: a deep strike on the chord's root
        playFm(note(0) - 24.0f, v, p.pan, 1.41f, 2.6f, 0.9f, 0.05f, 0.35f, true);
    } else {
        playFm(note(p.rung), v, p.pan, 3.5f, 1.9f, 0.5f, 0.3f, 0.3f, true);
        if (p.chord) {
            playFm(note(p.rung + 2), v * 0.8f, p.pan - 0.2f, 3.5f, 1.7f, 0.55f, 0.3f, 0.3f, true);
            playFm(note(p.rung + 4), v * 0.7f, p.pan + 0.2f, 3.5f, 1.5f, 0.6f, 0.3f, 0.3f, true);
        }
    }
}

void Band::cadence(bool win) {
    if (win) {
        // The fall: crash, kick and a low tom together, the tonic for two bars, the brass on it.
        cadenceBars_ = 3;
        playDrum(5, 0.9f);
        playDrum(0, 1.0f);
        playDrum(4, 0.8f, 98.0f);
        chord_ = 0;
        chordTones(0, tones_);
        startPad(0);
        playBrass(0);
        xs_ = minv(xs_, 0.5f);
    } else {
        sink_ = 1.0f;
        playDrum(4, 0.6f, 65.0f);
        xs_ = 0;
    }
}

void Band::step() {
    ++step_;
    const int s = step_ % 16;
    if (s == 0) {
        ++bar_;
        if (songPending_) applySong();
        int chord = (titan_ ? song_->titanProg : song_->prog)[bar_ % 8];
        if (cadenceBars_ > 0) {
            --cadenceBars_;
            chord = 0;
        }
        if (chord != chord_) {
            chord_ = chord;
            chordTones(chord_, tones_);
            startPad(chord_);
        }
        const float xb = level();
        if (titan_ && xb > 0.25f) playBrass(chord_);
        if (bar_ % 8 == 0 && xb > 0.6f) playDrum(5, 0.45f);
    }
    const float x = level();
    if (x < 0) return;  // HUSH: the pad alone
    const Groove& g = kGrooves[titan_ ? song_->titanGroove : song_->groove];
    const u16 bit = u16(1u << (15 - s));
    // the prism arpeggio: quarters when calm, eighths, then sixteenths; while the flood plays the gates' notes it steps
    // back to quarters, softer (the flood is the arpeggio then)
    const bool yield = gateRecent_ > 0.5f;
    const int every = yield || x < 0.22f ? 4 : (x < 0.58f ? 2 : 1);
    if (s % every == 0 && cadenceBars_ < 2) {
        const i8 a = kArps[song_->arp][s];
        const int base = chordBase(55);
        const float midi = float(base + (tones_[a & 3] - tones_[0]) + 12 * (a >> 2));
        const float accent = s % 4 == 0 ? 1.0f : 0.72f;
        const float pan = (s & 1 ? 0.35f : -0.35f) * (s & 2 ? 1.0f : 0.6f);
        playFm(midi, (0.2f + 0.22f * x) * accent * (yield ? 0.6f : 1.0f), pan, song_->ratio, 1.3f, 0.32f + 0.25f * (1.0f - x), 0.4f, 0.25f);
    }
    // the bass: the bar's root, then the groove's line
    if (x > 0.12f && ((x > 0.35f && (g.bass & bit)) || s == 0 || (s == 8 && x > 0.2f))) {
        const bool up = x > 0.6f && (s == 6 || s == 14);
        playBass(float(chordBase(40) + (up ? 12 : 0)), 0.55f + 0.3f * x);
    }
    // drums
    if (x > 0.28f && ((x > 0.42f && (g.kick & bit)) || s == 0 || s == 8)) playDrum(0, 0.65f + 0.35f * x);
    if (x > 0.38f && (g.hat & bit)) playDrum(2, (s % 4 == 2 ? 0.5f : 0.32f) * (0.6f + 0.4f * x), 0, s & 4 ? 0.3f : -0.3f);
    if (x > 0.75f && s == 14) playDrum(3, 0.3f, 0, 0.35f);
    if (x > 0.5f && (g.snare & bit)) playDrum(1, 0.55f + 0.35f * x);
    if (x > 0.62f && bar_ % 4 == 3 && s >= 12) {
        static const float kTom[4] = {196.0f, 164.0f, 131.0f, 98.0f};
        playDrum(4, 0.45f, kTom[s - 12], 0.5f - 0.33f * float(s - 12));
    }
    if (titan_ && (s == 0 || s == 3 || s == 6 || s == 10)) playDrum(4, 0.5f, 110.0f, 0.0f);
    if (x > 0.6f && bar_ % 8 == 7 && s == 0) playDrum(6, 0.3f, 0, 0, float(stepLen_ * 16.0) / R_);
    // the beacon: the motif over the first two bars of each four
    if (x > 0.78f && s % 2 == 0) {
        if (bar_ % 4 < 2) {
            const i8 m = song_->motif[(bar_ % 2) * 8 + s / 2];
            if (m == kRest) leadGate_ = 0;
            else if (m != kHold) playLead(float(keyRoot_.load(std::memory_order_relaxed) + 12 + scaleNote(m)), 0.5f);
        } else {
            leadGate_ = 0;
        }
    } else if (x <= 0.78f) {
        leadGate_ = 0;
    }
}

void Band::control() {
    const float dt = 32.0f / R_;
    const float target = want_ < 0 ? 0.0f : want_;
    xs_ += (target - xs_) * minv(1.0f, dt / (target > xs_ ? 1.2f : 2.5f));
    sink_ = maxv(0.0f, sink_ - dt / 5.0f);
    gateRecent_ *= std::exp(-dt / 0.6f);
    padLfo_ += dt * 0.11f;
    if (padLfo_ >= 1.0f) padLfo_ -= 1.0f;
    const float x = maxv(0.0f, level());
    const float open = clampv(song_->bright * 0.45f + x * 0.75f, 0.0f, 1.2f);
    const float cut = (220.0f + 2800.0f * open) * (1.0f + 0.15f * sines().at(padLfo_)) * (1.0f - 0.75f * sink_);
    padF_[0].set(cut, 0.75f, R_);
    padF_[1].set(cut, 0.75f, R_);
    bassCut_ *= std::exp(-dt / 0.09f);
    bassF_.set(150.0f + 1500.0f * bassCut_, 1.1f, R_);
    const float bc = 350.0f + 2600.0f * minv(1.0f, brassT_ / 0.15f) * std::exp(-brassT_ / 0.9f);
    brassF_[0].set(bc, 0.9f, R_);
    brassF_[1].set(bc, 0.9f, R_);
}

int Band::glitterNote(int k) const { return chordBase(84) + (tones_[k & 3] - tones_[0]) + 12 * ((k >> 2) & 1); }

void Band::render(float* out, float* send, float* fxOut, float* fxSend, int frames) {
    if (!song_) return;
    const SineTable& S = sines();
    const float invR = 1.0f / R_;
    const float leadGlide = coefFor(0.04f, R_), leadAtk = coefFor(0.012f, R_), leadRel = coefFor(0.14f, R_);
    const float bassGlide = coefFor(0.003f, R_);
    for (int i = 0; i < frames; ++i) {
        // the sequencer: a step on each sixteenth, the gates' notes on each thirty-second
        stepPos_ += 1.0;
        if (!halfDone_ && stepPos_ >= stepLen_ * 0.5) {
            halfDone_ = true;
            flushGate();
        }
        if (stepPos_ >= stepLen_) {
            stepPos_ -= stepLen_;
            halfDone_ = false;
            step();
            flushGate();
        }
        if ((ctrl_++ & 31) == 0) control();
        tiny_ = -tiny_;
        float l = 0, r = 0, sl = 0, sr = 0, echoIn = 0, fl = 0, fr = 0, fsl = 0, fsr = 0;
        const float duckGain = 1.0f - 0.5f * duck_;
        duck_ *= duckDecay_;
        // the pad
        float pl = 0, pr = 0;
        for (PadSlot& p : pad_) {
            p.env += (p.target - p.env) * (p.target > p.env ? padAtk_ : padRel_);
            if (p.env < 1e-5f && p.target == 0) {
                p.env = 0;
                continue;
            }
            float a = 0, b = 0;
            for (int k = 0; k < p.n; ++k) a += p.a[k].next(p.incA[k]), b += p.b[k].next(p.incB[k]);
            pl += a * p.env;
            pr += b * p.env;
        }
        pl = padF_[0].low(pl + tiny_) * 0.11f * duckGain;
        pr = padF_[1].low(pr + tiny_) * 0.11f * duckGain;
        l += pl, r += pr, sl += pl * 0.35f, sr += pr * 0.35f;
        // the prism (the arpeggio and the gates)
        for (Fm& f : fm_) {
            if (!f.on) continue;
            f.att = minv(1.0f, f.att + f.attInc);
            const float m = S.at(f.pm) * f.idx * 0.15915494f;
            const float v = S.at(wrap01(f.pc + m)) * f.amp * f.att * duckGain;
            f.pc += f.inc;
            if (f.pc >= 1.0f) f.pc -= 1.0f;
            f.pm += f.inc * f.ratio;
            if (f.pm >= 1.0f) f.pm -= std::floor(f.pm);
            f.amp *= f.ampDecay;
            f.idx *= f.idxDecay;
            if (f.amp < 1e-4f) f.on = false;
            echoIn += v * f.echo * 0.5f;
            if (f.fx) {
                fl += v * f.gl * 0.5f, fr += v * f.gr * 0.5f;
                fsl += v * f.gl * f.send * 0.5f, fsr += v * f.gr * f.send * 0.5f;
            } else {
                l += v * f.gl * 0.5f, r += v * f.gr * 0.5f;
                sl += v * f.gl * f.send * 0.5f, sr += v * f.gr * f.send * 0.5f;
            }
        }
        // the bass
        if (bassOn_) {
            const float x = S.at(bassPh_) * 0.7f + bassSaw_.next(bassInc_) * 0.6f;
            bassPh_ += bassInc_;
            if (bassPh_ >= 1.0f) bassPh_ -= 1.0f;
            bassAmp_ += (bassEnv_ - bassAmp_) * bassGlide;  // a new note's step smoothed over ~3 ms (no click)
            const float y = softClip(bassF_.low(x + tiny_) * 1.8f) * bassAmp_ * 0.32f * duckGain;
            bassEnv_ *= bassDecay_;
            if (bassEnv_ < 1e-4f && bassAmp_ < 1e-4f) bassOn_ = false, bassAmp_ = 0;
            l += y, r += y;
        }
        // the beacon
        if (leadOn_) {
            leadInc_ += (leadTarget_ - leadInc_) * leadGlide;
            leadT_ += invR;
            vibPh_ += 5.5f * invR;
            if (vibPh_ >= 1.0f) vibPh_ -= 1.0f;
            const float vib = 1.0f + 0.006f * minv(1.0f, leadT_ / 0.25f) * S.at(vibPh_);
            leadPh_ += leadInc_ * vib;
            if (leadPh_ >= 1.0f) leadPh_ -= 1.0f;
            leadEnv_ += (leadGate_ - leadEnv_) * (leadGate_ > leadEnv_ ? leadAtk : leadRel);
            const float v = (S.at(leadPh_) + 0.25f * S.at(wrap01(leadPh_ * 2.0f)) + 0.1f * S.at(wrap01(leadPh_ * 3.0f))) * leadEnv_ * 0.16f;
            if (leadGate_ == 0 && leadEnv_ < 1e-4f) leadOn_ = false;
            l += v * 0.8f, r += v * 0.8f;
            echoIn += v * 0.5f;
            sl += v * 0.3f, sr += v * 0.3f;
        }
        // the brass (a Titan)
        if (brassT_ < 4.0f) {
            const float env = minv(1.0f, brassT_ / 0.08f) * brassE_;
            brassE_ *= brassK_;
            float a = 0, b = 0;
            for (int k = 0; k < brass_.n; ++k) a += brass_.a[k].next(brass_.incA[k]), b += brass_.b[k].next(brass_.incB[k]);
            const float yl = brassF_[0].low(a + tiny_) * env * 0.12f, yr = brassF_[1].low(b + tiny_) * env * 0.12f;
            brassT_ += invR;
            l += yl, r += yr, sl += yl * 0.3f, sr += yr * 0.3f;
        }
        // the drums
        for (Drum& d : drums_) {
            if (!d.on) continue;
            const float t = d.t;
            float y = 0, lp, bp, hp;
            switch (d.kind) {
                case 0: {  // kick: a sine falling 180 -> 52 Hz, a knock at 190 Hz and a click, saturated
                    d.ph += (52.0f + 128.0f * d.e2) * invR;
                    if (d.ph >= 1.0f) d.ph -= 1.0f;
                    d.knock += 190.0f * invR;
                    if (d.knock >= 1.0f) d.knock -= 1.0f;
                    y = S.at(d.ph) * d.e1 + 0.35f * S.at(d.knock) * d.e2 + (t < 0.002f ? d.n.next() * 0.5f * (1.0f - t / 0.002f) : 0.0f);
                    y = softClip(y * 1.8f) * d.vel * 0.38f;
                    if (t > 1.3f) d.on = false;
                    break;
                }
                case 1: {  // snare: a body at 185 Hz and noise through a band
                    d.ph += 185.0f * invR;
                    if (d.ph >= 1.0f) d.ph -= 1.0f;
                    d.f.tick(d.n.next(), lp, bp, hp);
                    y = (S.at(d.ph) * 0.6f * d.e1 + bp * d.f.k * 0.9f * d.e2) * d.vel * 0.3f;
                    if (t > 0.9f) d.on = false;
                    break;
                }
                case 2:
                case 3: {  // hats: high noise, closed or open
                    d.f.tick(d.n.next(), lp, bp, hp);
                    y = hp * d.e1 * d.vel * 0.12f;
                    if (t > (d.kind == 2 ? 0.3f : 1.3f)) d.on = false;
                    break;
                }
                case 4: {  // tom: a sine falling to 62% of its pitch
                    d.ph += d.f0 * (0.62f + 0.38f * d.e2) * invR;
                    if (d.ph >= 1.0f) d.ph -= 1.0f;
                    y = (S.at(d.ph) * d.e1 + (t < 0.003f ? d.n.next() * 0.3f : 0.0f)) * d.vel * 0.35f;
                    y = softClip(y * 1.4f);
                    if (t > 1.8f) d.on = false;
                    break;
                }
                case 5: {  // crash: bright noise ringing out
                    d.f.tick(d.n.next(), lp, bp, hp);
                    y = hp * d.e1 * minv(1.0f, t / 0.002f) * d.vel * 0.11f;
                    if (t > 6.0f) d.on = false;
                    break;
                }
                default: {  // swell: noise rising into the downbeat
                    d.f.tick(d.n.next(), lp, bp, hp);
                    const float u = t / d.len;
                    y = hp * u * u * u * d.vel * 0.12f;
                    if (u >= 1.0f) d.on = false;
                    break;
                }
            }
            d.t += invR;
            d.e1 *= d.k1;
            d.e2 *= d.k2;
            l += y * d.gl, r += y * d.gr;
            sl += y * d.gl * d.send, sr += y * d.gr * d.send;
        }
        // the prism's echoes (a dotted eighth, ping-pong)
        float el, er;
        echo_.tick(echoIn, el, er, 0.42f);
        l += el * 0.55f, r += er * 0.55f;
        sl += el * 0.25f, sr += er * 0.25f;
        const float g = 1.0f - 0.45f * sink_;
        out[2 * i] += l * g;
        out[2 * i + 1] += r * g;
        send[2 * i] += sl * g;
        send[2 * i + 1] += sr * g;
        fxOut[2 * i] += fl;
        fxOut[2 * i + 1] += fr;
        fxSend[2 * i] += fsl;
        fxSend[2 * i + 1] += fsr;
    }
}

}  // namespace g2::audio
