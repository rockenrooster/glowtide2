#include "tools/audio_render.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "audio/mixer.h"
#include "game/feedback.h"
#include "sim/bots.h"
#include "sim/levels.h"
#include "sim/world.h"

using namespace g2;

namespace {

constexpr int kRate = 48000;
constexpr int kTickFrames = kRate / 60;  // one simulation tick of sound

bool writeWav(const char* path, const std::vector<float>& stereo) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    const u32 frames = u32(stereo.size() / 2);
    const u32 dataBytes = frames * 4;
    auto u32le = [&](u32 v) { std::fwrite(&v, 4, 1, f); };
    auto u16le = [&](u16 v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f);
    u32le(36 + dataBytes);
    std::fwrite("WAVEfmt ", 1, 8, f);
    u32le(16);
    u16le(1);  // PCM
    u16le(2);
    u32le(kRate);
    u32le(kRate * 4);
    u16le(4);
    u16le(16);
    std::fwrite("data", 1, 4, f);
    u32le(dataBytes);
    std::vector<i16> pcm(stereo.size());
    for (size_t i = 0; i < stereo.size(); ++i) {
        const float x = stereo[i] < -1.0f ? -1.0f : (stereo[i] > 1.0f ? 1.0f : stereo[i]);
        pcm[i] = i16(std::lround(x * 32767.0f));
    }
    std::fwrite(pcm.data(), sizeof(i16), pcm.size(), f);
    std::fclose(f);
    return true;
}

// Mixes `frames` more frames of the mixer onto the end of `out`, in the device's 1024-frame buffers.
void mixInto(audio::Mixer& m, std::vector<float>& out, int frames) {
    for (int done = 0; done < frames; done += 1024) {
        const int n = minv(1024, frames - done);
        const size_t at = out.size();
        out.resize(at + size_t(n) * 2);
        m.mix(out.data() + at, n);
    }
}

// A fake event list: Feedback reads the world's events, so the result sounds go through the game's own mapping.
void sendEvent(Feedback& fb, sim::World& w, u8 type, float t) {
    w.eventCount = 1;
    w.events[0] = {type, 0, 0, 0, 0};
    fb.onTick(w, t);
    w.eventCount = 0;
}

// The flood: the greedy bot plays a level; every tick's events go through Feedback into the mixer, with the tide and
// the stream's size each frame, like the game. After a result the level starts again 3 s later.
std::vector<float> renderFlood(float seconds, int level) {
    static audio::Mixer m;
    const sim::LevelDef def = sim::makeLevel(level);
    m.init(kRate, def.world + 1);
    m.setWorld(def.world + 1, def.kind == sim::kTitan);
    Feedback fb;
    fb.init(&m);
    fb.reset(def);
    static sim::World w;
    sim::Bot bot;
    w.init(def, 1);
    bot.reset(sim::kBotGreedy, 1);
    std::vector<float> out;
    out.reserve(size_t(seconds * float(kRate)) * 2 + 4096);
    const int ticks = int(seconds * 60.0f);
    int restartAt = -1;
    for (int t = 0; t < ticks; ++t) {
        const float now = float(t) / 60.0f;
        if (w.result == sim::Result::None) {
            w.tick(bot.act(w));
            fb.onTick(w, now);
            if (w.result != sim::Result::None) restartAt = t + 180;
        } else if (t >= restartAt) {
            w.init(def, u64(t));
            bot.reset(sim::kBotGreedy, u64(t));
            fb.reset(def);
        }
        fb.setTide(w, w.result != sim::Result::None);
        const size_t at = out.size();
        out.resize(at + size_t(kTickFrames) * 2);
        m.mix(out.data() + at, kTickFrames);
    }
    return out;
}

}  // namespace

int renderAudio(const char* scene, const char* out, float seconds, int level, int world, bool boss) {
    if (!out) {
        std::fprintf(stderr, "--render-audio needs --out x.wav\n");
        return 2;
    }
    std::vector<float> pcm;
    static audio::Mixer m;
    if (!std::strcmp(scene, "flood")) {
        pcm = renderFlood(seconds > 0 ? seconds : 30.0f, level);
    } else if (!std::strcmp(scene, "music") || !std::strcmp(scene, "titan")) {
        // The band alone (no effects) for a world: "music" with the tide rising from calm to a full flood over the
        // length, so every layer comes in; "titan" the world's Titan variant at a strong tide.
        const bool titan = boss || !std::strcmp(scene, "titan");
        m.init(kRate, world);
        m.setWorld(world, titan);
        m.setEnabled(false, true);
        const float total = seconds > 0 ? seconds : 60.0f;
        const int frames = int(total * float(kRate));
        for (int done = 0; done < frames; done += 1024) {
            m.setIntensity(titan ? 0.75f : minv(1.0f, float(done) / float(frames) * 1.15f));
            mixInto(m, pcm, minv(1024, frames - done));
        }
    } else if (!std::strcmp(scene, "worlds")) {
        // Ten seconds of each world's song at a strong tide, one after another (the band moves at its bar lines).
        m.init(kRate, 1);
        m.setEnabled(false, true);
        m.setIntensity(0.7f);
        const float each = seconds > 0 ? seconds : 10.0f;
        for (int wv = 1; wv <= 10; ++wv) {
            m.setWorld(wv, false);
            mixInto(m, pcm, int(each * float(kRate)));
        }
    } else if (!std::strcmp(scene, "gates")) {
        // The prism over the band at a calm tide: the eleven rungs up the chord one a quarter second, then three chords,
        // a divide and a heavy gate.
        m.init(kRate, world);
        m.setWorld(world, false);
        m.setIntensity(0.15f);
        mixInto(m, pcm, kRate);
        for (int k = 0; k < 11; ++k) {
            m.gateNote(k, 0.8f, -0.6f + 0.12f * float(k), 0, false);
            mixInto(m, pcm, kRate / 4);
        }
        for (int k = 0; k < 3; ++k) {
            m.gateNote(2 * k, 0.9f, 0, 0, true);
            mixInto(m, pcm, kRate / 2);
        }
        m.gateNote(6, 0.8f, 0.3f, 1, false);
        mixInto(m, pcm, kRate / 2);
        m.gateNote(4, 0.9f, -0.3f, 2, false);
        mixInto(m, pcm, 2 * kRate);
    } else if (!std::strcmp(scene, "sfx")) {
        // Every one-shot in the bank, each followed by its own length and a breath (music off).
        m.init(kRate, world);
        m.setEnabled(true, false);
        mixInto(m, pcm, kRate / 4);
        for (int s = 0; s < audio::kSndCount; ++s) {
            m.play(s, 0.9f, 0);
            mixInto(m, pcm, m.bank().get(s).len + kRate / 3);
            std::printf("render-audio sfx: %2d at %.2f s\n", s, double(pcm.size() / 2) / double(kRate));
        }
    } else if (!std::strcmp(scene, "ui")) {
        m.init(kRate, world);
        m.setEnabled(true, false);
        Feedback fb;
        fb.init(&m);
        for (int k = 0; k < 4; ++k) {
            fb.uiTap();
            mixInto(m, pcm, int(0.35f * float(kRate)));
        }
        mixInto(m, pcm, int(0.4f * float(kRate)));
        for (int k = 0; k < 3; ++k) {  // the stars land 250 ms apart
            fb.star(k);
            mixInto(m, pcm, int(0.25f * float(kRate)));
        }
        mixInto(m, pcm, int(1.5f * float(kRate)));
    } else if (!std::strcmp(scene, "win") || !std::strcmp(scene, "lose")) {
        // Four seconds of the band at a strong tide, the result through Feedback (its duck and the cadence), the stars on
        // a win.
        const bool win = !std::strcmp(scene, "win");
        m.init(kRate, world);
        m.setWorld(world, false);
        m.setIntensity(0.7f);
        Feedback fb;
        fb.init(&m);
        static sim::World w;
        w.init(sim::makeLevel(5), 1);
        mixInto(m, pcm, 4 * kRate);
        sendEvent(fb, w, win ? sim::kEvWin : sim::kEvLose, 4.0f);
        m.setIntensity(0.2f);
        const float total = seconds > 0 ? seconds : 10.0f;
        if (win) {
            mixInto(m, pcm, int(1.6f * float(kRate)));
            for (int k = 0; k < 3; ++k) {
                fb.star(k);
                mixInto(m, pcm, int(0.25f * float(kRate)));
            }
        }
        const int left = int(total * float(kRate)) - int(pcm.size() / 2);
        if (left > 0) mixInto(m, pcm, left);
    } else {
        std::fprintf(stderr, "unknown scene %s (flood, music, titan, worlds, gates, sfx, ui, win, lose)\n", scene);
        return 2;
    }
    if (!writeWav(out, pcm)) return 1;
    std::printf("render-audio %s: %s (%.1f s)\n", scene, out, double(pcm.size() / 2) / double(kRate));
    return 0;
}
