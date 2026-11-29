#pragma once
// The game (TECH_SPEC 7): screens, the world, the view, feedback and their drawing. App drives it.

#include "audio/mixer.h"
#include "core/args.h"
#include "game/feedback.h"
#include "game/hud.h"
#include "game/input.h"
#include "game/refresh.h"
#include "game/save.h"
#include "game/ui.h"
#include "game/view.h"
#include "gfx/renderer.h"
#include "sim/bots.h"
#include "sim/levels.h"
#include "sim/world.h"

namespace g2 {

struct GameEnv {
    int frameW = 0, frameH = 0;
    float dpScale = 1;
    SafeArea safe;
    bool android = false;
    float refreshHz = 60;
};

enum class Screen { Home, Play, Pause, Win, Lose, Settings, Levels, Armory, Endless, Draft };
const char* screenName(Screen s);

// ENDLESS's curses (GD 13): each a burden with its reward.
enum Curse : u8 { kCurseDivide, kCurseArmor, kCurseSwift, kCurseHeavy, kCurseCount };

class Game {
public:
    bool init(const Args& args, const GameEnv& env);
    bool initGraphics();
    void destroyGraphics();
    void resize(const GameEnv& env);

    void pointer(const PointerEvent& e);
    void key(Key k, bool down);
    void background();
    void foreground();

    void tick();                         // one fixed 1/60 s step
    void update(float dt, float alpha);  // once a frame
    void frameShown(float intervalSeconds);
    void render(unsigned fbo, int w, int h);

    bool quitRequested() const { return quit_; }
    int exitCode() const { return exitCode_; }
    int wisps() const { return world_.s.n; }
    int glooms() const { return world_.e.n; }
    int particles() const { return view_.particlesAlive(); }
    float lastTickSeconds() const { return lastTick_; }
    int drawCalls() const { return renderer_.lastDrawCalls(); }
    audio::Mixer& mixer() { return mixer_; }
    int lintProblems() const { return lintProblems_; }
    bool lintRan() const { return lintRan_; }
    int hapticsSent() const { return hapticsSent_; }
    int hapticPeakPerSecond() const { return hapticPeak_; }

private:
    // ---- levels, runs and screens
    void loadDef(const sim::LevelDef& d, u64 noise);
    void enterLevel(int number, bool fade, bool play = false);
    void startRun(bool daily);
    void enterStage(bool fade);
    void applyRun();             // the run's build, core and curses on the stage just loaded
    void startPlaying();
    void setScreen(Screen s);
    void finishLevel(bool won);
    void stageCleared();
    void runOver();
    void makeDraft();
    void takeDraft(int i);
    void saveNow();
    void applySettings();
    int effectiveTier() const;
    void reloadGraphics();
    void meetThings();           // first meetings this tick become cards
    // sub: an optional second line under it (an upgrade's effect); with one the banner stays 1.8 s, else 1.1 s.
    void pushBanner(const char* text, u32 color = kGold, const char* sub = nullptr);
    void pushCard(int kind, int id);
    // ---- drawing
    void drawScreens(float dt);
    void drawPlayHud();
    void drawHome(float dt);
    void drawPause();
    void drawResult(bool won);
    void drawSettings(float dt);
    void drawLevels();
    void drawArmory(float dt);
    void drawEndless();
    void drawDraft();
    void drawCards();
    void drawHint();
    void showHint(int id);
    // ---- pictures, benchmarks and tests
    bool setupPicture(const char* name);
    void setupBenchFlood();
    void flowStep();
    void tap(float x, float y);
    void runHashes();

    Args args_;
    GameEnv env_;
    Layout layout_;
    bool quit_ = false;
    int exitCode_ = 0;
    float lastTick_ = 0;
    float alpha_ = 1;
    int frameIndex_ = 0;

    sim::World world_;
    sim::Bot bot_;
    bool useBot_ = false;
    View view_;
    Renderer renderer_;
    FrameDraw fd_;
    UiBatch labels_, uiBatch_;
    Ui ui_;
    bool graphicsReady_ = false;
    int tierProbe_ = 1;       // the first-launch probe's pick (0 Low, 1 Medium, 2 High)
    int tierNow_ = 1;
    audio::Mixer mixer_;
    Feedback feedback_;
    SaveData save_;
    char savePath_[512] = "";
    bool saveEnabled_ = true;

    enum class Mode { Debug, Play, Picture, BenchFlood } mode_ = Mode::Play;
    Screen screen_ = Screen::Home;
    Screen settingsReturn_ = Screen::Home;
    Screen armoryReturn_ = Screen::Home;
    float screenTime_ = 0;
    float resultTime_ = 0;
    bool worldTicks_ = false;
    float resumeRamp_ = 1;
    float tickBudget_ = 0;
    float simSpeed_ = 1;       // the last tick's speed (0: the world held): the render's interpolation follows it
    int level_ = 1;
    bool endless_ = false;     // the world holds an ENDLESS or DAILY stage
    bool coldStart_ = true;
    float titleFade_ = 1;
    int stars_ = 0;
    bool crown_ = false;
    int starsLanded_ = 0;
    int mvp_ = -1;             // the upgrade that dealt the most damage (0: plain wisps)
    char advice_[64] = "";
    float fadeOut_ = 0, fadeIn_ = 1;
    int pendingLevel_ = 0;
    bool pendingPlay_ = false, pendingStage_ = false;
    float dropT_ = 1;          // HOME to play: the camera's drop (0..1)
    int hint_ = -1;
    float hintTime_ = 0;
    float holdProgress_ = 0;
    bool confirmReset_ = false;
    int firingTicks_ = 0, divPasses_ = 0, mulPasses_ = 0;
    // banners: one at a time for 1.1 s; the others wait their turn
    char bannerQueue_[4][40] = {}, bannerQueueSub_[4][40] = {};
    u32 bannerQueueColor_[4] = {};
    int bannerQueued_ = 0;
    char bannerNow_[40] = "", bannerSubNow_[40] = "";
    u32 bannerColor_ = kGold;
    float bannerLeft_ = 0, bannerLife_ = 1.1f;
    // cards (GD 14.4)
    struct Card {
        u8 kind = 0, id = 0;
        float t = 0;
    };
    Card cards_[6];
    int cardCount_ = 0;
    // the tray
    float trayPunch_[sim::kUCount] = {};
    u8 trayOrder_[sim::kUCount] = {};
    int trayCount_ = 0;
    HudState::Fly fly_[4];
    float coreFlash_ = 0;
    float tidePunch_ = 0;
    int lastCore_ = 10;
    // screens' state
    int levelsWorld_ = 0;      // the LEVELS screen's world (0-9)
    int levelsPage_ = 0;       // 0: 1-30, 1: 31-60
    int armoryTab_ = 0;        // 0 upgrades, 1 enemies, 2 mountains
    int armoryPage_ = 0;
    int armorySel_ = 1;
    int armoryShownKind_ = -1, armoryShownId_ = -1;
    float homeNoteT_ = 0;      // HOME's "ENDLESS opens after level 10" note
    // ENDLESS: the run lives in save_.run; the draft's offers
    u8 offers_[3] = {};
    int offerCount_ = 0;
    int draftsLeft_ = 0;
    bool curseDraft_ = false;
    u8 curseOffers_[2] = {};
    char nextLine_[64] = "";   // NEXT: the next stage's enemies
    bool runEnded_ = false;
    int runStageEnded_ = 0;
    bool pausePressed_ = false;
    int lintProblems_ = 0;
    bool lintRan_ = false;
    static constexpr int kHapticRing = 24;
    double hapticRing_[kHapticRing] = {};
    int hapticsSent_ = 0, hapticPeak_ = 0;
    int levelFrames_ = 0, levelLate_ = 0;
    bool updateAsked_ = false;
    int updateOverride_ = 0;
    char pictureScreen_[24] = "";

    // Player input (GD 4): the oldest finger still down owns the gesture.
    static constexpr int kFingers = 6;
    i64 fingers_[kFingers] = {};
    int fingerCount_ = 0;
    i64 uiFingers_[kFingers] = {};
    int uiFingerCount_ = 0;
    float target_ = 0;
    bool keyLeft_ = false, keyRight_ = false, keyFire_ = false, keyCharge_ = false;
    bool pulseQueued_ = false;  // PULSE asked for (its button, a second finger), for the next tick
    u32 formulaShown_ = 0;      // the formula rows whose banner showed this level
    bool debugReadout_ = false;
    float frameMs_ = 16.7f;

    // The flow test (TECH_SPEC 8.4).
    int flowStep_ = 0;
    int flowWait_ = 0;
    int flowFailures_ = 0;
    int flowChecks_ = 0;
    bool flowTapPending_ = false;
    float flowX_ = 0, flowY_ = 0;
    i64 flowProduced_ = 0;
    float flowLauncher_ = 0;
};

}  // namespace g2
