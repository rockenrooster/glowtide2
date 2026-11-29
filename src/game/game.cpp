#include "game/game.h"

#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "core/clock.h"
#include "core/log.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "gfx/gl.h"
#include "platform/platform.h"

namespace g2 {

using namespace sim;

namespace {

int todayDate() {
    const std::time_t t = std::time(nullptr);
    std::tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    return (lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday;
}

const char* kCurseText[kCurseCount][2] = {
    {"\xC3\xB7 GATES ARE DOUBLED", "EVERY BARREL RANKS UP"},
    {"ENEMIES +1 ARMOUR", "CHOOSE TWO UPGRADES"},
    {"ENEMIES ARE FASTER", "THE CORE HEALS 3"},
    {"MOUNTAINS +25% HEALTH", "TWO UPGRADES RANK UP"},
};

const char* kHints[] = {
    "HOLD AND DRAG",
    "EVERY SHOT THAT PASSES IS MULTIPLIED",
    "SHOOT THE CRYSTAL TO WIN ITS UPGRADE",
    "\xC3\xB7 GATES DIVIDE YOUR STREAM",
    "HEAVY GATES MAKE EACH SHOT STRONGER",
    "GUARD YOUR LANTERN",
};

}  // namespace

// The upgrades that answer an enemy best (CT 3's counters, by trait): the draft leans on them, the lose tip names them.
int countersOf(int kind, u8* out, int max) {
    const EnemyDef& D = kEnemies[clampv(kind, 0, kEKindsTotal - 1)];
    u8 list[8];
    int n = 0;
    auto add = [&](int u) {
        if (n < 8) list[n++] = u8(u);
    };
    if (D.traits & kTAir) add(kUFlak), add(kUSentry), add(kURailgun);
    if ((D.traits & kTFrontArmor) || D.armor > 0) add(kUTungsten), add(kURailgun), add(kUAcid);
    if (D.traits & kTShield) add(kUFanfire), add(kURicochet), add(kUMortar);
    if (D.traits & (kTPhase | kTStealth)) add(kUStatic), add(kULighthouse), add(kUPhasing);
    if (D.traits & kTAbsorb) add(kUCannon), add(kURailgun);
    if (D.traits & kTNull) add(kUQuickfire), add(kUScatter), add(kUStatic);
    if (D.traits & kTReflect) add(kUMortar), add(kUMeteor);
    if (D.traits & kTRegen) add(kUEmber), add(kUAcid);
    if (D.traits & kTSplit) add(kUCannon), add(kURocket), add(kUTesla);
    if (D.traits & kTBig) add(kURailgun), add(kUTungsten), add(kUMortar);
    if (n == 0 && D.speed > 4.0f) add(kUMinefield), add(kUSpikes), add(kUFrostLance);
    if (n == 0) add(kUCannon), add(kUTesla), add(kUSentry);
    const int c = minv(n, max);
    for (int i = 0; i < c; ++i) out[i] = list[i];
    return c;
}

// The next stage's main enemy kind, and the strip naming its kinds over the draft's cards. (A function of its own with
// the stage in static scratch: inlined into makeDraft with a LevelDef on the stack, NDK r29's clang crashes.)
__attribute__((noinline)) int nextStageKind(u32 seed, int stage, int worlds, char* line, size_t n) {
    static LevelDef next;  // ceiling: one game thread
    next = makeStage(seed, stage, worlds);
    int kind = next.baseKind;
    for (int w = 0; w < next.waveCount; ++w)
        if (next.waves[w].kind != kEGloom) kind = next.waves[w].kind;
    char a[32], b[32];
    fontSafe(kEnemies[kind].name, a, sizeof a);
    fontSafe(kEnemies[next.baseKind].name, b, sizeof b);
    if (kind != next.baseKind) std::snprintf(line, n, "NEXT: %s, %s", b, a);
    else std::snprintf(line, n, "NEXT: %s", a);
    return kind;
}

const char* curseText(int c, int part) { return kCurseText[clampv(c, 0, kCurseCount - 1)][part ? 1 : 0]; }
const char* hintText(int id) { return id >= 0 && id < int(sizeof kHints / sizeof kHints[0]) ? kHints[id] : ""; }

const char* screenName(Screen s) {
    static const char* const names[] = {"HOME", "PLAY", "PAUSE", "WIN", "LOSE", "SETTINGS", "LEVELS", "ARMORY", "ENDLESS", "DRAFT"};
    return names[int(s)];
}

bool Game::init(const Args& args, const GameEnv& env) {
    args_ = args;
    env_ = env;
    layout_ = {env.frameW, env.frameH, env.dpScale, env.safe};
    // The save lives in the preferences path; pictures, tests and benchmarks never touch it.
    saveEnabled_ = !args.fresh && !args.picture[0] && std::strncmp(args.scenario, "bench_", 6) && !args.bot[0];
    if (char* pref = SDL_GetPrefPath("glowtide2", "glowtide2")) {
        std::snprintf(savePath_, sizeof savePath_, "%ssave.txt", pref);
        SDL_free(pref);
    }
    if (saveEnabled_ && savePath_[0]) {
        platform::restoreFile(savePath_);  // a browser: the save kept in localStorage
        if (!loadSave(savePath_, save_)) G2_LOG("save: none or damaged at %s; defaults", savePath_);
        else G2_LOG("save: level %d (reached %d), %d stars, %d crowns, endless best %d", save_.level, save_.reached, save_.totalStars(),
                    save_.crowns(), save_.endlessBest);
    }
    if (args.reduceEffects) save_.reduceFlashing = true;
    {
        const double t0 = nowSeconds();
        mixer_.init(48000, 1);
        G2_LOG("audio: sound bank built in %.0f ms", (nowSeconds() - t0) * 1000.0);
    }
    feedback_.init(&mixer_);
    mixer_.setTone(args.tone);
    applySettings();
    if (save_.refresh60 && env.refreshHz > 61.0f && args.fps <= 0.0f) {
        G2_LOG("refresh: the save asks for 60 Hz (an earlier level was late at %.0f Hz)", double(env.refreshHz));
        platform::requestRefreshRate(60.0f);
        env_.refreshHz = 60.0f;
    }
    if (!std::strcmp(args.scenario, "sim_hash")) {
        mode_ = Mode::Debug;
        runHashes();
        quit_ = true;
        return true;
    }
    if (args.picture[0]) {
        mode_ = Mode::Picture;
        if (!setupPicture(args.picture)) {
            G2_ERR("unknown picture %s", args.picture);
            return false;
        }
        return true;
    }
    if (!std::strcmp(args.scenario, "bench_flood")) {
        mode_ = Mode::BenchFlood;
        setupBenchFlood();
        return true;
    }
    mode_ = Mode::Play;
    if (args.stage > 0) {  // --stage N: an ENDLESS run from stage N (tests and pictures)
        save_.run = EndlessRun{};
        save_.run.active = true;
        save_.run.seed = args.seed >= 0 ? u32(args.seed) : 7u;
        save_.run.stage = args.stage;
        save_.run.worlds = args.world > 0 ? clampv(args.world - 1, 0, kWorlds - 1) : kWorlds - 1;  // --world W: W worlds reached
        enterStage(false);
    } else {
        level_ = args.level > 0 ? args.level : maxv(1, save_.level);
        enterLevel(level_, false);
    }
    if (args.bot[0]) {
        const int p = botByName(args.bot);
        if (p >= 0) {
            bot_.reset(p, args.seed >= 0 ? u64(args.seed) : 1u);
            useBot_ = true;
        } else {
            G2_WARN("unknown bot %s", args.bot);
        }
    } else if (!std::strcmp(args.scenario, "bench_play")) {
        bot_.reset(kBotGreedy, 1);
        useBot_ = true;
    }
    if (useBot_) {
        coldStart_ = false;
        startPlaying();
    }
    if (args.flowTest) {
        coldStart_ = false;
        flowStep_ = 1;
    }
    return true;
}

void Game::applySettings() {
    mixer_.setEnabled(save_.sound, save_.music);
    feedback_.setEnabled(save_.sound, save_.haptics);
    view_.reduceFlashing = save_.reduceFlashing;
    view_.damageNumbers = save_.damageNumbers;
}

void Game::saveNow() {
    if (!saveEnabled_ || !savePath_[0]) return;
    if (!writeSave(savePath_, save_)) G2_WARN("save: could not write %s", savePath_);
    else platform::persistFile(savePath_);
}

int Game::effectiveTier() const {
    if (args_.tier >= 0) return clampv(args_.tier, 0, 2);
    if (save_.quality > 0) return save_.quality - 1;
    return tierProbe_;
}

// ---- levels and runs -------------------------------------------------------------------------------------------
void Game::loadDef(const LevelDef& d, u64 noise) {
    const double t0 = nowSeconds();
    world_.rankMax = endless_ ? 5 : 3;
    world_.init(d, noise);
    world_.rankMax = endless_ ? 5 : 3;
    feedback_.reset(d);
    const double t1 = nowSeconds();
    if (graphicsReady_) view_.loadLevel(renderer_, d);
    view_.reset(world_, layout_, tierNow_);
    mixer_.setWorld(d.world + 1, d.kind == kTitan);
    G2_LOG("level %d (stage %d, world %d, %s, mountain %d) loaded in %.1f ms (meshes %.1f ms)", d.number, d.stage, d.world + 1, kindName(d.kind),
           d.mountain, (nowSeconds() - t0) * 1000.0, (nowSeconds() - t1) * 1000.0);
    target_ = 0;
    worldTicks_ = false;
    fingerCount_ = 0;
    levelFrames_ = levelLate_ = 0;
    firingTicks_ = divPasses_ = mulPasses_ = 0;
    bannerQueued_ = 0;
    bannerNow_[0] = 0;
    bannerSubNow_[0] = 0;
    bannerLeft_ = 0;
    cardCount_ = 0;
    trayCount_ = 0;
    for (float& p : trayPunch_) p = 0;
    for (HudState::Fly& f : fly_) f.t = 1;
    coreFlash_ = tidePunch_ = 0;
    lastCore_ = world_.core;
    mvp_ = -1;
    runEnded_ = false;
    dropT_ = 1;
    view_.lift = 1;
}

void Game::enterLevel(int number, bool fade, bool play) {
    if (fade && graphicsReady_ && mode_ == Mode::Play) {
        fadeOut_ = 0.18f;
        pendingLevel_ = number;
        pendingPlay_ = play;
        pendingStage_ = false;
        return;
    }
    endless_ = false;
    level_ = clampv(number, 1, 100000);
    LevelDef d = makeLevel(level_);
    if (args_.world > 0) d.world = clampv(args_.world - 1, 0, kWorlds - 1);  // --world: another world's dressing
    loadDef(d, args_.seed >= 0 ? u64(args_.seed) : 0u);
    if (save_.level != level_ && mode_ == Mode::Play) {
        save_.level = level_;
        saveNow();
    }
    setScreen(Screen::Home);
    fadeIn_ = fade ? 0.0f : 1.0f;
    if (play) startPlaying();
}

void Game::startRun(bool daily) {
    EndlessRun& r = save_.run;
    r = EndlessRun{};
    r.active = true;
    r.daily = daily;
    if (daily) {
        r.seed = u32(hash64(u64(todayDate())) & 0xFFFFFFFFu);  // the same run for everyone today
        r.worlds = kWorlds - 1;
    } else {
        r.seed = u32(hash64(u64(nowSeconds() * 1000.0)) & 0xFFFFFFFFu) | 1u;
        r.worlds = clampv(worldOfLevel(maxv(1, save_.reached - 1)), 0, kWorlds - 1);
    }
    r.stage = 1;
    r.core = 10;
    saveNow();
    G2_TAG("G2LIFE", "run: %s, seed %u, worlds %d", daily ? "DAILY" : "ENDLESS", r.seed, r.worlds + 1);
    enterStage(true);
}

void Game::enterStage(bool fade) {
    if (fade && graphicsReady_ && mode_ == Mode::Play) {
        fadeOut_ = 0.18f;
        pendingStage_ = true;
        pendingPlay_ = true;
        return;
    }
    const EndlessRun& r = save_.run;
    endless_ = true;
    LevelDef d = makeStage(r.seed, r.stage, r.worlds);
    // Curses that change the lane or the mountain (GD 13): every one taken stacks.
    for (int k = 0; k < r.curses[kCurseDivide]; ++k)
        for (int g = 0; g < d.gateCount; ++g)
            if (d.gates[g].kind == kGDiv) d.gates[g].k = minv(40, d.gates[g].k * 2);
    for (int k = 0; k < r.curses[kCurseHeavy]; ++k) d.H = i64(minv(double(d.H) * 1.25, 4.0e17));
    loadDef(d, 0);
    applyRun();
    setScreen(Screen::Home);
    fadeIn_ = fade ? 0.0f : 1.0f;
    startPlaying();
}

void Game::applyRun() {
    const EndlessRun& r = save_.run;
    world_.rankMax = 5;
    for (int u = 1; u < kUCount; ++u)
        for (int k = 0; k < r.ranks[u]; ++k) world_.grant(u);
    world_.core = clampv(r.core, 1, world_.coreMax);
    lastCore_ = world_.core;
    // the curses that change the enemy hold for the whole stage (the mountain's tick starts its bonuses from them)
    world_.runArmor = i64(r.curses[kCurseArmor]) * maxv<i64>(1, world_.def.P);
    world_.runSpeed = 1.0f;
    for (int k = 0; k < r.curses[kCurseSwift]; ++k) world_.runSpeed *= 1.15f;
    world_.enemyArmorBonus = world_.runArmor, world_.enemySpeedBonus = world_.runSpeed;
    world_.eventCount = 0;  // the build arrives silently
    trayCount_ = 0;
    for (int u = 1; u < kUCount; ++u)
        if (world_.ranks[u] && trayCount_ < HudState::kTray) trayOrder_[trayCount_++] = u8(u);
}

void Game::setScreen(Screen s) {
    if (s != screen_ && mode_ == Mode::Play) G2_TAG("G2LIFE", "screen %s -> %s", screenName(screen_), screenName(s));
    if ((screen_ == Screen::Armory) != (s == Screen::Armory) && graphicsReady_) view_.showcase(renderer_, 0, 0);
    screen_ = s;
    screenTime_ = 0;
    pausePressed_ = false;
    confirmReset_ = false;
}

void Game::startPlaying() {
    if (screen_ != Screen::Home && screen_ != Screen::Draft) return;
    setScreen(Screen::Play);
    worldTicks_ = true;
    titleFade_ = coldStart_ ? 1.0f : 0.0f;
    coldStart_ = false;
    resumeRamp_ = 1;
    dropT_ = 0;
    const LevelDef& d = world_.def;
    if (!endless_ && level_ == 1) showHint(0);
    char b[48];
    if (endless_) {
        std::snprintf(b, sizeof b, "STAGE %d", d.stage);
        pushBanner(b);
        if (d.kind == kTitan) pushBanner(kMountains[d.mountain].name, kRose);
    } else {
        if (d.local == 1) {
            char name[40];
            fontSafe(kWorldDefs[d.world].name, name, sizeof name);
            std::snprintf(b, sizeof b, "WORLD %d  %s", d.world + 1, name);
            pushBanner(b);
        }
        switch (d.kind) {
            case kFortress: pushBanner("FORTRESS", kRose); break;
            case kTitan: pushBanner(kMountains[d.mountain].name, kRose); break;
            case kHoldout: pushBanner("HOLD UNTIL DAWN"); break;
            case kGauntlet: pushBanner("CLEAR EVERY WAVE"); break;
            case kFestival: pushBanner("LANTERN FESTIVAL"); break;
            default: break;
        }
    }
    // First meetings that are there from the start: the mountain's form and the lane's gate kinds.
    if (d.hasMountain() && d.mountain >= 1 && d.mountain <= 50 && !save_.met(3, d.mountain)) pushCard(3, d.mountain);
    for (int g = 0; g < d.gateCount; ++g) {
        const int k = d.gates[g].kind;
        if (k != kGMul && !save_.met(4, k)) pushCard(4, k);
    }
    formulaShown_ = 0;
    // the mechanics (PROGRESSION 2), as cards in the gate cards' space from 20 on
    if (d.ability && !save_.met(4, 20)) pushCard(4, 20);
    if (d.overcharge && !save_.met(4, 21)) pushCard(4, 21);
    if (d.formulaCount && !save_.met(4, 22)) pushCard(4, 22);
    for (int k = 0; k < d.geodeCount; ++k)  // a power-up new to the player, before its orb comes
        if (d.geodes[k].kind == kGeodeBoost && d.geodes[k].power && !save_.met(5, d.geodes[k].power)) pushCard(5, d.geodes[k].power);
}

void Game::finishLevel(bool won) {
    resultTime_ = 0;
    starsLanded_ = 0;
    // The one-way 60 Hz fallback (TECH_SPEC 5.10), decided on this level's frames.
    if (mode_ == Mode::Play && !save_.refresh60 && shouldFallBackTo60(env_.refreshHz, levelFrames_, levelLate_)) {
        G2_TAG("G2LIFE", "refresh: %d of %d frames were late at %.0f Hz: 60 Hz from now on", levelLate_, levelFrames_, double(env_.refreshHz));
        save_.refresh60 = true;
        platform::requestRefreshRate(60.0f);
        env_.refreshHz = 60.0f;
    }
    // The MVP: the upgrade that dealt the most damage (0 the plain wisps).
    mvp_ = 0;
    for (int u = 1; u < kUCount; ++u)
        if (world_.damageBy[u] > world_.damageBy[mvp_]) mvp_ = u;
    if (!won) {  // the light goes out; at a win the wisps stay, hop and turn round to cheer at dawn (GLOWTIDE's)
        view_.dissolve(world_);
        world_.s.n = 0;
    }
    if (endless_) {
        if (won) stageCleared();
        else runOver();
        return;
    }
    const LevelDef& d = world_.def;
    if (won) {
        const float t = world_.time(), T = d.targetT;
        stars_ = t <= T ? 3 : t <= 1.3f * T ? 2 : 1;
        if (d.kind == kHoldout) stars_ = world_.core >= 8 ? 3 : world_.core >= 5 ? 2 : 1;
        if (d.kind == kFestival) {
            const int shown = maxv(1, world_.upgradesShown);
            stars_ = world_.upgradesOpened * 10 >= shown * 8 ? 3 : world_.upgradesOpened * 2 >= shown ? 2 : 1;
        }
        crown_ = world_.core >= world_.coreMax && d.kind != kFestival;
        if (level_ >= 1 && level_ <= kCampaignLevels) {
            u8& s = save_.stars[level_ - 1];
            s = u8(maxv(int(s & 3), stars_) | ((s & 4) || crown_ ? 4 : 0));
        }
        save_.reached = maxv(save_.reached, level_ + 1);
        save_.level = level_ + 1;
        setScreen(Screen::Win);
        G2_TAG("G2LIFE", "level %d won in %.1f s (%d stars%s), MVP %s", level_, double(t), stars_, crown_ ? ", crown" : "",
               kUpgrades[mvp_].name);
    } else {
        stars_ = 0;
        crown_ = false;
        int worst = 0;
        for (int k = 1; k < kEKindsTotal; ++k)
            if (world_.pipsLostTo[k] > world_.pipsLostTo[worst]) worst = k;
        const float fired = float(firingTicks_) / maxv(1.0f, float(world_.tickCount));
        char name[40];
        if (fired < 0.5f) {
            std::snprintf(advice_, sizeof advice_, "HOLD TO POUR A STEADY STREAM");
        } else if (world_.m.walking && world_.m.loseZ > 0 && world_.m.faceZ <= world_.m.loseZ) {
            std::snprintf(advice_, sizeof advice_, "BRING IT DOWN BEFORE IT ARRIVES");
        } else if (worst > 0) {
            u8 c[3];
            const int n = countersOf(worst >= kECount ? kEGloom : worst, c, 2);
            fontSafe(kEnemies[worst].name, name, sizeof name);
            if (n >= 2) std::snprintf(advice_, sizeof advice_, "%s: TRY %s OR %s", name, kUpgrades[c[0]].name, kUpgrades[c[1]].name);
            else std::snprintf(advice_, sizeof advice_, "%s GOT THROUGH", name);
        } else if (divPasses_ > mulPasses_ / 3) {
            std::snprintf(advice_, sizeof advice_, "STEER CLEAR OF THE \xC3\xB7 GATES");
        } else {
            std::snprintf(advice_, sizeof advice_, "KEEP THE STREAM ON THE BIGGEST GATES");
        }
        setScreen(Screen::Lose);
        G2_TAG("G2LIFE", "level %d lost at %.1f s: %s", level_, double(world_.time()), advice_);
    }
    saveNow();
}

void Game::stageCleared() {
    EndlessRun& r = save_.run;
    i64 dealt = 0;
    for (int u = 0; u < kUCount; ++u) dealt += world_.damageBy[u];
    r.damage += dealt;
    r.peakTide = maxv<long long>(r.peakTide, world_.peakTide);
    for (int u = 1; u < kUCount; ++u)
        if (kUpgrades[u].family != kFamBlessing) r.ranks[u] = u8(maxv<int>(r.ranks[u], world_.ranks[u]));
    r.core = minv(world_.coreMax, world_.core + 1);  // each stage cleared gives back a pip
    const int cleared = r.stage;
    ++r.stage;
    if (!r.daily && cleared > save_.endlessBest) {
        save_.endlessBest = cleared;
        save_.endlessBestDamage = r.damage;
        std::memcpy(save_.endlessBestBuild, r.ranks, sizeof r.ranks);
    }
    if (r.daily) save_.recordDaily(todayDate(), cleared);
    curseDraft_ = cleared % 10 == 0;
    draftsLeft_ = 1;
    makeDraft();
    stars_ = 0;
    setScreen(Screen::Win);
    saveNow();
    G2_TAG("G2LIFE", "run: stage %d cleared (damage %lld, core %d)", cleared, (long long)r.damage, r.core);
}

void Game::runOver() {
    EndlessRun& r = save_.run;
    i64 dealt = 0;
    for (int u = 0; u < kUCount; ++u) dealt += world_.damageBy[u];
    r.damage += dealt;
    r.peakTide = maxv<long long>(r.peakTide, world_.peakTide);
    runStageEnded_ = r.stage;
    r.active = false;
    runEnded_ = true;
    const int cleared = r.stage - 1;
    if (!r.daily && (cleared > save_.endlessBest || (cleared == save_.endlessBest && r.damage > save_.endlessBestDamage))) {
        save_.endlessBest = cleared;
        save_.endlessBestDamage = r.damage;
        std::memcpy(save_.endlessBestBuild, r.ranks, sizeof r.ranks);
    }
    if (r.daily) save_.recordDaily(todayDate(), cleared);
    setScreen(Screen::Lose);
    saveNow();
    G2_TAG("G2LIFE", "run: over at stage %d", r.stage);
}

void Game::makeDraft() {
    const EndlessRun& r = save_.run;
    Rng rng(u64(r.seed) ^ hash64(u64(r.stage) * 7919u + u64(draftsLeft_) * 31u + (curseDraft_ ? 5u : 0u)), 33);
    if (curseDraft_) {
        const int a = rng.rangei(0, kCurseCount - 1);
        int b = rng.rangei(0, kCurseCount - 2);
        if (b >= a) ++b;
        curseOffers_[0] = u8(a);
        curseOffers_[1] = u8(b);
        offerCount_ = 0;
        return;
    }
    // The pool: every upgrade of the worlds reached that can still rank up (blessings come from crystals only); a run that
    // has ranked those up draws on the next worlds' as well (the owner, 2026-11-28: ENDLESS "just freezes" after stage 11:
    // a run of one world had all four of its upgrades at V, and the draft had no card to take).
    u8 pool[kUCount];
    int n = 0;
    for (int reach = r.worlds + 1; n < 3 && reach <= kWorlds; ++reach) {
        n = 0;
        for (int u = 1; u < kUCount; ++u) {
            const UpgradeDef& U = kUpgrades[u];
            if (U.family == kFamBlessing || int(U.world) > reach || r.ranks[u] >= 5) continue;
            pool[n++] = u8(u);
        }
    }
    offerCount_ = 0;
    // One card answers the next stage's enemy (GD 13): a counter of its main kind, if one is in the pool.
    u8 c[8];
    const int nc = countersOf(nextStageKind(r.seed, r.stage, r.worlds, nextLine_, sizeof nextLine_), c, 8);
    const int first = nc > 0 ? int(rng.next() % u32(nc)) : 0;
    for (int k = 0; k < nc && offerCount_ == 0; ++k) {
        const u8 want = c[(first + k) % nc];
        for (int i = 0; i < n; ++i)
            if (pool[i] == want) {
                offers_[offerCount_++] = want;
                pool[i] = pool[--n];
                break;
            }
    }
    while (offerCount_ < 3 && n > 0) {
        const int i = int(rng.next() % u32(n));
        offers_[offerCount_++] = pool[i];
        pool[i] = pool[--n];
    }
}

void Game::takeDraft(int i) {
    EndlessRun& r = save_.run;
    if (curseDraft_) {
        const int c = curseOffers_[clampv(i, 0, 1)];
        r.curses[c] = u8(minv(9, r.curses[c] + 1));
        curseDraft_ = false;
        switch (c) {
            case kCurseDivide:
                for (int u = 1; u < kUCount; ++u)
                    if (kUpgrades[u].family == kFamBarrel && r.ranks[u]) r.ranks[u] = u8(minv(5, r.ranks[u] + 1));
                break;
            case kCurseArmor: draftsLeft_ = 2; break;
            case kCurseSwift: r.core = minv(10, r.core + 3); break;
            case kCurseHeavy: {
                Rng rng(u64(r.seed) + u64(r.stage), 9);
                for (int k = 0; k < 2; ++k) {
                    u8 held[kUCount];
                    int nh = 0;
                    for (int u = 1; u < kUCount; ++u)
                        if (r.ranks[u] && r.ranks[u] < 5) held[nh++] = u8(u);
                    if (nh) ++r.ranks[held[rng.next() % u32(nh)]];
                }
                break;
            }
            default: break;
        }
        makeDraft();
        saveNow();
        return;
    }
    if (offerCount_ > 0) {
        const int u = offers_[clampv(i, 0, offerCount_ - 1)];
        r.ranks[u] = u8(minv(5, r.ranks[u] + 1));
        save_.meet(2, u);
    }
    --draftsLeft_;
    if (draftsLeft_ > 0) {
        makeDraft();
        saveNow();
        return;
    }
    saveNow();
    enterStage(true);
}

// ---- banners, cards, hints -------------------------------------------------------------------------------------
void Game::pushBanner(const char* text, u32 color, const char* sub) {
    char safe[40], safeSub[40] = "";
    fontSafe(text, safe, sizeof safe);
    if (sub && sub[0]) fontSafe(sub, safeSub, sizeof safeSub);
    if (bannerLeft_ <= 0 && bannerQueued_ == 0) {
        std::snprintf(bannerNow_, sizeof bannerNow_, "%s", safe);
        std::snprintf(bannerSubNow_, sizeof bannerSubNow_, "%s", safeSub);
        bannerColor_ = color;
        bannerLife_ = bannerLeft_ = safeSub[0] ? 1.8f : 1.1f;
    } else if (bannerQueued_ < 4) {
        std::snprintf(bannerQueue_[bannerQueued_], sizeof bannerQueue_[0], "%s", safe);
        std::snprintf(bannerQueueSub_[bannerQueued_], sizeof bannerQueueSub_[0], "%s", safeSub);
        bannerQueueColor_[bannerQueued_++] = color;
    }
}

void Game::pushCard(int kind, int id) {
    if (save_.met(kind, id)) return;
    save_.meet(kind, id);
    for (int i = 0; i < cardCount_; ++i)
        if (cards_[i].kind == kind && cards_[i].id == id) return;
    if (cardCount_ >= 6) return;
    cards_[cardCount_++] = Card{u8(kind), u8(id), 0};
}

void Game::showHint(int id) {
    if (id < 0 || id >= 32 || (save_.hints & (1u << id))) return;
    save_.hints |= 1u << id;
    hint_ = id;
    hintTime_ = 3.2f;
}

void Game::meetThings() {
    // Enemies: the first of a kind on the lane (the fifty; children wear a parent's look).
    for (int i = 0; i < world_.e.n; ++i) {
        const int k = world_.e.kind[i];
        if (k > 0 && k < kECount && !save_.met(1, k)) pushCard(1, k);
    }
    for (int r = 0; r < world_.def.ringCount; ++r)
        if (world_.ringState[r] == 1 && !save_.met(2, world_.def.rings[r].upgrade)) pushCard(2, world_.def.rings[r].upgrade);
}

// ---- graphics ----------------------------------------------------------------------------------------------------
bool Game::initGraphics() {
    // The first-launch probe (TECH_SPEC 5.9): the GPU names the tier; QUALITY overrides it.
    const char* gr = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    tierProbe_ = 2;
    if (platform::isWeb()) tierProbe_ = 1;
    if (platform::isAndroid() && gr) {
        tierProbe_ = 1;
        if (const char* a = std::strstr(gr, "Adreno")) {
            int n = 0;
            for (const char* c = a; *c; ++c)
                if (*c >= '0' && *c <= '9') {
                    n = std::atoi(c);
                    break;
                }
            tierProbe_ = n >= 700 ? 2 : n >= 640 ? 1 : 0;
        }
    }
    tierNow_ = effectiveTier();
    if (!renderer_.init(env_.frameW, env_.frameH, tierNow_)) return false;
    if (!view_.initGraphics(renderer_)) return false;
    graphicsReady_ = true;
    if (mode_ != Mode::Debug) {
        view_.loadLevel(renderer_, world_.def);
        view_.reset(world_, layout_, tierNow_);
        if (screen_ == Screen::Home) view_.lift = 1;
    }
    G2_LOG("graphics: %s, probe tier %d, tier %d", gr ? gr : "?", tierProbe_, tierNow_);
    checkGl("Game::initGraphics");
    return true;
}

void Game::destroyGraphics() {
    renderer_.destroy();
    view_.lostGraphics();
    graphicsReady_ = false;
}

void Game::reloadGraphics() {
    if (!graphicsReady_) return;
    destroyGraphics();
    initGraphics();
}

void Game::resize(const GameEnv& env) {
    env_ = env;
    if (save_.refresh60 && args_.fps <= 0.0f) env_.refreshHz = minv(env_.refreshHz, 60.0f);
    layout_ = {env.frameW, env.frameH, env.dpScale, env.safe};
    view_.resize(layout_);
}

// ---- input -------------------------------------------------------------------------------------------------------
void Game::pointer(const PointerEvent& e) {
    auto removeFrom = [](i64* list, int& n, i64 id) {
        for (int i = 0; i < n; ++i)
            if (list[i] == id) {
                for (int j = i; j + 1 < n; ++j) list[j] = list[j + 1];
                --n;
                return true;
            }
        return false;
    };
    if (mode_ == Mode::Debug) return;
    if (e.type == PtrType::Down) {
        // UI first: a touch that begins on a control belongs to the UI until it ends.
        if (ui_.pointerDown(e.id, e.x, e.y)) {
            if (uiFingerCount_ < kFingers) uiFingers_[uiFingerCount_++] = e.id;
            return;
        }
        if (screen_ == Screen::Home) startPlaying();
        if (screen_ == Screen::Play && fingerCount_ >= 1) pulseQueued_ = true;  // a second finger: PULSE
        if (screen_ == Screen::Play && fingerCount_ < kFingers) fingers_[fingerCount_++] = e.id;
        return;
    }
    if (e.type == PtrType::Move) {
        ui_.pointerMove(e.id, e.x, e.y);
        // Relative drag (GD 4.1): only the owner (the oldest finger still down) moves the aim.
        if (fingerCount_ && fingers_[0] == e.id && screen_ == Screen::Play) {
            const float ppm = view_.cam.pixelsPerMetre(V3(world_.launcherX, 0, 0.2f));
            target_ = clampv(target_ + e.dx / maxv(1.0f, ppm) * tune.dragGain, world_.aimMin(), world_.aimMax());
        }
        return;
    }
    if (removeFrom(uiFingers_, uiFingerCount_, e.id)) {
        ui_.pointerUp(e.id, e.x, e.y);
        return;
    }
    removeFrom(fingers_, fingerCount_, e.id);
}

void Game::key(Key k, bool down) {
    switch (k) {
        case Key::Back:
            if (!down) break;
            if (mode_ != Mode::Play) {
                quit_ = true;
                break;
            }
            switch (screen_) {
                case Screen::Play: setScreen(Screen::Pause); break;
                case Screen::Pause:
                    setScreen(Screen::Play);
                    resumeRamp_ = 0;
                    break;
                case Screen::Settings: setScreen(settingsReturn_); break;
                case Screen::Levels:
                case Screen::Endless: setScreen(Screen::Home); break;
                case Screen::Armory: setScreen(armoryReturn_); break;
                case Screen::Home: quit_ = true; break;
                case Screen::Draft: break;  // a choice must be made
                case Screen::Win:
                    if (endless_) setScreen(Screen::Draft);
                    else enterLevel(level_ + 1, true);
                    break;
                case Screen::Lose:
                    if (endless_) enterLevel(save_.level, true);
                    else enterLevel(level_, true);
                    break;
            }
            break;
        case Key::Pause:
            if (down && screen_ == Screen::Play) setScreen(Screen::Pause);
            break;
        case Key::Left: keyLeft_ = down; break;
        case Key::Right: keyRight_ = down; break;
        case Key::Fire:
            keyFire_ = down;
            if (down && screen_ == Screen::Home) startPlaying();
            break;
        case Key::Charge: keyCharge_ = down; break;
        case Key::Debug:
            if (down) debugReadout_ = !debugReadout_;
            break;
    }
}

void Game::background() {
    G2_TAG("G2LIFE", "game: paused");
    if (mode_ == Mode::Play && screen_ == Screen::Play) setScreen(Screen::Pause);
    fingerCount_ = uiFingerCount_ = 0;
    saveNow();
}

void Game::foreground() { G2_TAG("G2LIFE", "game: resumed on %s", screenName(screen_)); }

// ---- the tick ----------------------------------------------------------------------------------------------------
void Game::tick() {
    const double t0 = nowSeconds();
    if (mode_ == Mode::Debug) {
        lastTick_ = 0;
        return;
    }
    if (args_.flowTest) flowStep();
    const bool ticking = mode_ == Mode::BenchFlood || (worldTicks_ && screen_ == Screen::Play);
    if (!ticking) {
        lastTick_ = 0;
        simSpeed_ = 0;
        return;
    }
    // Time runs slower after RESUME (0.5 s ramp) and in a hit-stop or the fall's slow motion; never for a card (the
    // owner: the hints slowed the game "like it's not on purpose"). The render follows the slower clock (update).
    float speed = 1.0f;
    if (resumeRamp_ < 1.0f) {
        resumeRamp_ = minv(1.0f, resumeRamp_ + 1.0f / 30.0f);
        speed *= resumeRamp_;
    }
    speed *= view_.timeScale();
    simSpeed_ = speed;
    if (speed < 0.999f) {
        tickBudget_ += speed;
        if (tickBudget_ < 1.0f) {
            lastTick_ = 0;
            return;
        }
        tickBudget_ -= 1.0f;
    } else {
        tickBudget_ = 0;
    }
    Input in;
    if (mode_ == Mode::BenchFlood || useBot_) {
        in = bot_.act(world_);
    } else {
        if (keyLeft_) target_ -= 9.0f / 60.0f;
        if (keyRight_) target_ += 9.0f / 60.0f;
        target_ = clampv(target_, world_.aimMin(), world_.aimMax());
        in.aimX = target_;
        in.firing = fingerCount_ > 0 || keyFire_ || save_.autoFire;
        in.ability = pulseQueued_;
        in.charge = keyCharge_ || ui_.holding("#CHARGE");  // OVERCHARGE: while held
    }
    pulseQueued_ = false;
    if (in.firing) ++firingTicks_;
    world_.tick(in);
    view_.onTick(world_);
    feedback_.onTick(world_, view_.now());
    char b[48];
    for (int i = 0; i < world_.eventCount; ++i) {
        const Event& ev = world_.events[i];
        switch (ev.type) {
            case kEvGatePass: {
                mulPasses_ += ev.b;
                const int k = world_.gateKindNow(clampv(ev.a, 0, kMaxGates - 1));
                showHint(k == kGHeavy ? 4 : 1);
                break;
            }
            case kEvGateDiv:
                divPasses_ += ev.b;
                if (ev.b > 0) showHint(3);
                break;
            case kEvTideMark: {
                char num[24];
                formatShortNum(ev.v, num, sizeof num);
                std::snprintf(b, sizeof b, "FLOOD \xC3\x97%s", num);
                pushBanner(b, kAqua);
                tidePunch_ = 1;
                break;
            }
            case kEvGeodeAppear: {
                showHint(2);
                const int u = clampv(ev.b, 0, kUCount - 1);
                if (u > 0 && !save_.met(2, u)) pushCard(2, u);
                break;
            }
            case kEvGeodeOpen:
            case kEvRingOpen: {
                float sx, sy;
                if (view_.cam.project(V3(ev.x, 1.4f, ev.z), sx, sy) > 0)
                    for (HudState::Fly& f : fly_) {
                        if (f.t < 1.0f) continue;
                        f.u = u8(clampv(ev.b, 0, kUCount - 1));
                        f.x0 = sx;
                        f.y0 = sy;
                        f.t = 0;
                        break;
                    }
                break;
            }
            case kEvCombo:
                if (ev.a >= 10) pushBanner("MAX COMBO", 0xFFE070, "EVERY SHOT HITS TWICE AS HARD");
                break;
            case kEvComboBreak:
                if (ev.a >= 5) pushBanner("COMBO BROKEN", kRose);
                break;
            case kEvFormula:  // the first time each formula row is run through in a level
                if (ev.a >= 0 && ev.a < 8 && !(formulaShown_ & (1u << ev.a))) {
                    formulaShown_ |= 1u << ev.a;
                    pushBanner("FORMULA \xC3\x97" "3", 0xFFE070, world_.def.formulas[ev.a].label);
                }
                break;
            case kEvPowerUp: {  // a power-up broken: its name and seconds, what it does (not kept in the tray)
                const int p = clampv(ev.a, 1, kPowerUps - 1);
                if (ev.v > 0) std::snprintf(b, sizeof b, "+%s %dS", kPowerUpDefs[p].name, int(ev.v));
                else std::snprintf(b, sizeof b, "+%s", kPowerUpDefs[p].name);
                pushBanner(b, kPowerUpDefs[p].color, kPowerUpDefs[p].line);
                pushCard(5, p);
                break;
            }
            case kEvUpgrade: {
                const int u = clampv(ev.a, 1, kUCount - 1);
                if (kUpgrades[u].family != kFamBlessing) {
                    bool have = false;
                    for (int t = 0; t < trayCount_; ++t) have = have || trayOrder_[t] == u;
                    if (!have && trayCount_ < HudState::kTray) trayOrder_[trayCount_++] = u8(u);
                }
                trayPunch_[u] = 1;
                static const char* const roman[6] = {"", "", " II", " III", " IV", " V"};
                std::snprintf(b, sizeof b, "+%s%s", kUpgrades[u].name, roman[clampv(ev.b, 0, 5)]);
                pushBanner(b, kGold, upgradeShort(u));
                break;
            }
            case kEvBlessing: pushBanner(kUpgrades[clampv(ev.a, 1, kUCount - 1)].name, kGold, upgradeShort(clampv(ev.a, 1, kUCount - 1))); break;
            case kEvWave:
                if (ev.v >= 6 || (kEnemies[clampv(ev.b, 0, kEKindsTotal - 1)].traits & kTBig)) {
                    std::snprintf(b, sizeof b, "WAVE %d", ev.a + 1);
                    pushBanner(b, 0xFFB0A0);
                }
                break;
            case kEvMountainPhase:
                std::snprintf(b, sizeof b, "PHASE %d", ev.a + 1);
                pushBanner(b, kRose);
                break;
            case kEvCoreHit:
                coreFlash_ = 1;
                showHint(5);
                break;
            case kEvDawn: pushBanner("DAWN!"); break;
            default: break;
        }
    }
    meetThings();
    if (world_.result != Result::None && (mode_ == Mode::Play || mode_ == Mode::Picture)) finishLevel(world_.result == Result::Win);
    if (world_.result != Result::None && mode_ == Mode::BenchFlood) {  // the flood never ends: the level starts over
        setupBenchFlood();
    }
    lastTick_ = float(nowSeconds() - t0);
}

void Game::frameShown(float intervalSeconds) {
    if (screen_ != Screen::Play || mode_ != Mode::Play) return;
    ++levelFrames_;
    if (lateFrame(intervalSeconds, env_.refreshHz)) ++levelLate_;
}

// ---- the frame ---------------------------------------------------------------------------------------------------
void Game::update(float dt, float alpha) {
    // The render's interpolation between the last two ticks. In slow motion the world ticks every few frames: follow
    // its own clock (the budget toward the next tick) or it shows the same tick for frames and then jumps, which reads
    // as a frame-rate drop; held (paused, a result), the last tick as it is.
    alpha_ = simSpeed_ <= 0.0f ? 1.0f : simSpeed_ < 0.999f ? clampv(tickBudget_ + alpha * simSpeed_, 0.0f, 1.0f) : alpha;
    frameMs_ = frameMs_ * 0.9f + dt * 1000.0f * 0.1f;
    if (mode_ == Mode::Debug) return;
    screenTime_ += dt;
    if (hintTime_ > 0) hintTime_ -= dt;
    bannerLeft_ -= dt;
    if (bannerLeft_ <= 0 && bannerQueued_ > 0) {
        std::snprintf(bannerNow_, sizeof bannerNow_, "%s", bannerQueue_[0]);
        std::snprintf(bannerSubNow_, sizeof bannerSubNow_, "%s", bannerQueueSub_[0]);
        bannerColor_ = bannerQueueColor_[0];
        for (int i = 1; i < bannerQueued_; ++i) {
            std::snprintf(bannerQueue_[i - 1], sizeof bannerQueue_[0], "%s", bannerQueue_[i]);
            std::snprintf(bannerQueueSub_[i - 1], sizeof bannerQueueSub_[0], "%s", bannerQueueSub_[i]);
            bannerQueueColor_[i - 1] = bannerQueueColor_[i];
        }
        --bannerQueued_;
        bannerLife_ = bannerLeft_ = bannerSubNow_[0] ? 1.8f : 1.1f;
    }
    // Cards: one at a time, 2.6 s each, the game at full speed under them.
    if (cardCount_ > 0 && (screen_ == Screen::Play || screen_ == Screen::Home)) {
        if (screen_ == Screen::Play) {
            if (cards_[0].t == 0) feedback_.card();
            cards_[0].t += dt;
            if (cards_[0].t >= 2.6f) {
                for (int i = 1; i < cardCount_; ++i) cards_[i - 1] = cards_[i];
                --cardCount_;
                saveNow();
            }
        }
    }
    for (HudState::Fly& f : fly_) f.t = minv(1.0f, f.t + dt / 0.45f);
    for (float& p : trayPunch_) p = maxv(0.0f, p - dt / 0.3f);
    coreFlash_ = maxv(0.0f, coreFlash_ - dt * 1.8f);
    tidePunch_ = maxv(0.0f, tidePunch_ - dt * 3.0f);
    if (titleFade_ > 0 && screen_ != Screen::Home) titleFade_ = maxv(0.0f, titleFade_ - dt / 0.4f);
    homeNoteT_ = maxv(0.0f, homeNoteT_ - dt);
    // Fades between levels: 180 ms out, enter, 180 ms in.
    if (fadeOut_ > 0) {
        fadeOut_ -= dt;
        if (fadeOut_ <= 0) {
            fadeOut_ = 0;
            if (pendingStage_) enterStage(false);
            else enterLevel(pendingLevel_, false, pendingPlay_);
            pendingStage_ = false;
            fadeIn_ = 0;
        }
    } else if (fadeIn_ < 1) {
        fadeIn_ = minv(1.0f, fadeIn_ + dt / 0.18f);
    }
    // HOME's raised shot drops to the play shot in 0.6 s (GD 14.3); the menus hold the raised one.
    const bool raised = screen_ == Screen::Home || screen_ == Screen::Levels || screen_ == Screen::Armory || screen_ == Screen::Endless ||
                        (screen_ == Screen::Settings && settingsReturn_ == Screen::Home);
    if (raised) view_.lift = minv(1.0f, view_.lift + dt / 0.5f);
    else {
        dropT_ = minv(1.0f, dropT_ + dt / 0.6f);
        view_.lift = minv(view_.lift, 1.0f - dropT_);
    }
    if (screen_ == Screen::Win || screen_ == Screen::Lose || screen_ == Screen::Draft) resultTime_ += dt;
    if (screen_ == Screen::Win && endless_ && resultTime_ > 2.2f) setScreen(Screen::Draft);
    // bench_play keeps playing: 3 s after the result the same level starts again.
    if (screen_ == Screen::Draft && endless_ && useBot_ && !args_.flowTest && resultTime_ > 1.0f && fadeOut_ <= 0) {  // a bot's ENDLESS run drafts by itself
        takeDraft(0);
    } else if ((screen_ == Screen::Win || screen_ == Screen::Lose || screen_ == Screen::Draft) && resultTime_ > 3.0f &&
        !std::strcmp(args_.scenario, "bench_play")) {
        if (screen_ == Screen::Draft) {
            takeDraft(0);
        } else {
            enterLevel(args_.level > 0 ? args_.level : level_, false);
            coldStart_ = false;
            bot_.reset(kBotGreedy, 1);
            startPlaying();
        }
    }
    const bool paused = screen_ == Screen::Pause || (screen_ == Screen::Settings && settingsReturn_ == Screen::Pause);
    view_.update(world_, dt, paused);
    feedback_.setTide(world_, paused);
    // Haptics the feedback asked for.
    int kinds[16];
    const int n = feedback_.takeHaptics(kinds, 16);
    for (int i = 0; i < n; ++i) {
        platform::haptic(kinds[i]);
        const double now = nowSeconds();
        hapticRing_[hapticsSent_ % kHapticRing] = now;
        ++hapticsSent_;
        int inLastSecond = 0;
        for (double t : hapticRing_)
            if (t > 0 && now - t < 1.0) ++inLastSecond;
        hapticPeak_ = maxv(hapticPeak_, inLastSecond);
    }
}

void Game::render(unsigned fbo, int w, int h) {
    ++frameIndex_;
    if (mode_ == Mode::Debug) {
        fd_ = FrameDraw{};
        fd_.scene = false;
        uiBatch_.clear();
        fd_.ui = &uiBatch_;
        renderer_.draw(fd_, fbo, w, h);
        return;
    }
    labels_.clear();
    const bool labelsOn = tune.labels > 0 && (screen_ == Screen::Play || screen_ == Screen::Pause);
    view_.build(world_, alpha_, fd_, labels_, layout_, labelsOn);
    fd_.scene = true;
    uiBatch_.clear();
    ui_.begin(&uiBatch_, layout_);
    if (!args_.noHud && mode_ != Mode::BenchFlood) drawScreens(frameMs_ / 1000.0f);
    if (debugReadout_ || tune.debugReadout > 0) {
        char buf[160];
        std::snprintf(buf, sizeof buf, "%.1f MS  S %d  E %d  FX %d  TICK %.2f MS  T%d", double(frameMs_), world_.s.n, world_.e.n,
                      view_.particlesAlive(), double(lastTick_ * 1000.0f), tierNow_);
        uiBatch_.text(buf, layout_.px(12), layout_.top() + layout_.px(130), layout_.px(14), rgba(kWhite), rgba(kInk), layout_.px(3));
    }
    // Between levels the picture dips under ink for a moment (180 ms out, 180 ms in).
    const float dip = fadeOut_ > 0 ? 1.0f - fadeOut_ / 0.18f : 1.0f - fadeIn_;
    if (dip > 0.01f) uiBatch_.rect(float(w) * 0.5f, float(h) * 0.5f, float(w) + 4, float(h) + 4, 0, rgba(0x05040C, u8(235 * clampv(dip, 0.0f, 1.0f))));
    ui_.end();
    if (args_.lint && args_.frames > 0) {
        lintRan_ = true;
        lintProblems_ = ui_.lint(layout_);
    }
    fd_.labels = &labels_;
    fd_.ui = &uiBatch_;
    fd_.uiOpacity = 1.0f;
    fd_.frameIndex = frameIndex_;
    renderer_.draw(fd_, fbo, w, h);
    checkGl("Game::render");
}

// ---- benchmarks, hashes ------------------------------------------------------------------------------------------
void Game::setupBenchFlood() {
    // The heaviest scene (TECH_SPEC 10.2): a late level, nothing can end it, greedy with a big build.
    const int lv = args_.level > 0 ? args_.level : 590;
    endless_ = false;
    level_ = lv;
    loadDef(makeLevel(lv), 0);
    world_.noDamage = true;
    static const u8 kBuild[] = {kUTwinLantern, kUQuickfire, kUCannon, kUTesla, kURocket, kUSentry, kUFanfire, kUArc, kUDrones, kUKnights};
    for (u8 u : kBuild) world_.grant(u), world_.grant(u);
    world_.eventCount = 0;
    bot_.reset(kBotGreedy, 1);
    useBot_ = true;
    screen_ = Screen::Play;
    worldTicks_ = true;
    view_.lift = 0;
    dropT_ = 1;
}

void Game::runHashes() {
    // The determinism hash on this device (TECH_SPEC 4.2): the same runs as glowtide2_headless --sim determinism.
    static const int kHash[] = {1, 3, 7, 10, 25, 60, 77, 130, 245, 300, 333, 420, 488, 555, 600};
    for (int n : kHash) {
        world_.init(makeLevel(n));
        Bot b;
        b.reset(kBotGreedy, 9);
        for (int t = 0; t < 1800 && world_.result == Result::None; ++t) world_.tick(b.act(world_));
        G2_TAG("G2SIM", "[hash] level %3d %016llx", n, (unsigned long long)world_.hash());
    }
}

}  // namespace g2
