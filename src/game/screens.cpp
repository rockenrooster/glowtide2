// The screens (GAME_DESIGN 14), the pictures and the flow test (TECH_SPEC 8.4).
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

#include "build_stamp.h"
#include "core/log.h"
#include "core/tuning.h"
#include "game/game.h"
#include "platform/platform.h"

namespace g2 {

using namespace sim;

const char* curseText(int c, int part);  // game.cpp
const char* hintText(int id);
int countersOf(int kind, u8* out, int max);

namespace {

Rect centered(const Layout& L, float cy, float wDp, float hDp) {
    const float w = L.px(wDp), h = L.px(hDp);
    return {L.cx() - w * 0.5f, cy - h * 0.5f, w, h};
}

void pauseGlyph(UiBatch& b, const Rect& r, const Layout& L) {
    b.rect(r.cx() - L.px(6), r.cy(), L.px(6), L.px(20), L.px(3), rgba(kWhite));
    b.rect(r.cx() + L.px(6), r.cy(), L.px(6), L.px(20), L.px(3), rgba(kWhite));
}

void cogGlyph(UiBatch& b, const Rect& r, const Layout& L) {
    for (int k = 0; k < 4; ++k)
        b.rectRotated(r.cx(), r.cy(), L.px(28), L.px(7), L.px(2.5f), 0.785398f * float(k), rgba(kWhite));
    b.rect(r.cx(), r.cy(), L.px(19), L.px(19), L.px(9.5f), rgba(kWhite));
    b.rect(r.cx(), r.cy(), L.px(7), L.px(7), L.px(3.5f), rgba(kInk));
}

const char* gateLine(int k) {
    switch (k) {
        case kGDiv: return "DIVIDES YOUR STREAM: STEER AROUND IT";
        case kGHeavy: return "EVERY SHOT THAT PASSES GROWS STRONGER";
        case kGReservoir: return "SHOOT IT FULL: IT POURS OUT LIGHT";
        case kGMystery: return "ITS FACTOR SHOWS WHEN YOU REACH IT";
        case kGFlip: return "IT FLIPS BETWEEN \xC3\x97 AND \xC3\xB7";
        case kGCharge: return "IT GROWS AS LIGHT POURS THROUGH";
        case kGCountdown: return "IT COUNTS DOWN AS SHOTS PASS";
        case kGAdd: return "ADDS POWER TO EVERY SHOT THAT PASSES";
        case kGSub: return "TAKES POWER FROM EVERY SHOT: WEAK ONES DIE";
        case kGPow: return "RAISES EACH SHOT'S POWER: ADD BEFORE IT";
        case kGRoot: return "SHRINKS A STRONG SHOT TO ITS SQUARE ROOT";
        case kGLog: return "SHRINKS A STRONG SHOT TO ITS DIGIT COUNT";
        case kGPi: return "EVERY SHOT TURNS INTO 3.14 SHOTS' WORTH";
        case kGFact: return "A SHOT OF 4 BECOMES 4\xC3\x97" "3\xC3\x97" "2\xC3\x97" "1: 24";
        case kGEquation: return "EACH SHOT'S POWER IS ITS X: SOME ARE TRAPS, SOME JACKPOTS";
        default: return "EVERY SHOT THAT PASSES IS MULTIPLIED";
    }
}

const char* roman(int r) {
    static const char* const k[6] = {"", "I", "II", "III", "IV", "V"};
    return k[clampv(r, 0, 5)];
}

// A pill of ink behind a line of text over the scene.
void pill(UiBatch& b, const Layout& L, const char* s, float y, float sizeDp, float a = 1.0f) {
    const float w = UiBatch::textWidth(s, L.px(sizeDp)) + L.px(28);
    b.rect(L.cx(), y, w, L.px(sizeDp + 16), L.px((sizeDp + 16) * 0.5f), rgba(kInk, u8(200 * a)));
}

}  // namespace

// ---- the HUD -----------------------------------------------------------------------------------------------------
void Game::drawPlayHud() {
    const World& w = world_;
    const LevelDef& d = w.def;
    HudState hs;
    if (endless_) std::snprintf(hs.title, sizeof hs.title, "STAGE %d", d.stage);
    else std::snprintf(hs.title, sizeof hs.title, "LEVEL %d", level_);
    hs.kind = d.kind;
    if (d.hasMountain()) {
        if (w.m.hp2Max > 0) {
            hs.goal = float(double(maxv<i64>(0, w.m.hp)) / double(maxv<i64>(1, w.m.hpMax)));
            hs.goal2 = float(double(maxv<i64>(0, w.m.hp2)) / double(maxv<i64>(1, w.m.hp2Max)));
        } else {
            hs.goal = float(double(maxv<i64>(0, w.m.hp)) / double(maxv<i64>(1, w.m.hpMax)));
        }
        hs.goalNumber = maxv<i64>(0, w.m.hp) + maxv<i64>(0, w.m.hp2);
        const MountainDef& M = kMountains[clampv(int(d.mountain), 1, 50)];
        if (M.titan) {
            for (int k = 0; k < 4; ++k) hs.notch[k] = M.phaseAt[k];
        } else {
            hs.notch[0] = 0.75f, hs.notch[1] = 0.5f, hs.notch[2] = 0.25f;
        }
    } else {
        hs.goal = w.goalLeft();
    }
    int done = 0;
    for (int k = 0; k < d.waveCount; ++k) done += w.waveDone[k] ? 1 : 0;
    hs.waveCount = d.waveCount;
    hs.waveNow = minv(done + 1, d.waveCount);
    hs.core = w.core;
    hs.coreMax = w.coreMax;
    hs.coreFlash = coreFlash_;
    hs.tide = w.tide;
    hs.tidePunch = tidePunch_;
    std::snprintf(hs.banner, sizeof hs.banner, "%s", bannerNow_);
    std::snprintf(hs.bannerSub, sizeof hs.bannerSub, "%s", bannerSubNow_);
    hs.bannerTime = bannerLeft_;
    hs.bannerLife = bannerLife_;
    hs.bannerColor = bannerColor_;
    for (int t = 0; t < trayCount_ && hs.trayCount < HudState::kTray; ++t) {
        const int u = trayOrder_[t];
        if (!w.ranks[u]) continue;
        hs.trayU[hs.trayCount] = u8(u);
        hs.trayRank[hs.trayCount] = w.ranks[u];
        hs.trayPunch[hs.trayCount] = trayPunch_[u];
        ++hs.trayCount;
    }
    for (int i = 0; i < 4; ++i) hs.fly[i] = fly_[i];
    hs.opacity = screen_ == Screen::Pause ? 0.45f : 1.0f;
    drawHud(uiBatch_, layout_, hs);
    if (screen_ != Screen::Play) return;
    ui_.note(hudTideRect(layout_, w.tide), "#TIDE");
    for (int i = 0; i < hs.trayCount; ++i) ui_.note(hudTrayChip(layout_, i), "#TRAY");
    const Rect pr = hudPauseRect(layout_);
    if (ui_.button("#PAUSE", pr, Ui::kRound)) {
        feedback_.uiTap();
        setScreen(Screen::Pause);
    }
    pauseGlyph(uiBatch_, pr, layout_);
    if (w.def.ability) {  // PULSE (PROGRESSION 2): its button, the charge filling round it, a glow when it is ready
        const Rect pb = hudPulseRect(layout_);
        if (ui_.button("#PULSE", pb, Ui::kRound) && w.pulseCharge >= 1.0f) pulseQueued_ = true;
        const float c = w.pulseCharge, ready = c >= 1.0f ? 0.6f + 0.4f * std::sin(screenTime_ * 6.0f) : 0.0f;
        const int segs = 24;
        for (int k = 0; k < segs; ++k) {
            if (float(k) / float(segs) >= c) break;
            const float a = -1.5708f + 6.2832f * (float(k) + 0.5f) / float(segs);
            uiBatch_.rectRotated(pb.cx() + std::cos(a) * pb.w * 0.47f, pb.cy() + std::sin(a) * pb.w * 0.47f, layout_.px(7), layout_.px(4),
                                 layout_.px(1.5f), a + 1.5708f, rgba(c >= 1.0f ? 0xFFF0A0 : 0x9FE8FF));
        }
        if (ready > 0) uiBatch_.rect(pb.cx(), pb.cy(), pb.w * 0.62f, pb.w * 0.62f, pb.w * 0.31f, rgba(0xFFF0A0, u8(90 * ready)));
        uiBatch_.text("PULSE", pb.cx(), pb.cy(), layout_.px(13), rgba(c >= 1.0f ? kWhite : kMuted), rgba(kInk), layout_.px(2), Align::Center);
    }
    if (w.def.overcharge) {  // OVERCHARGE: held, the fire stops and charges (the ring fills); let go, the comet
        const Rect cb = hudChargeRect(layout_);
        ui_.button("#CHARGE", cb, Ui::kRound);
        const float c = clampv(w.bankT / 3.0f, 0.0f, 1.0f);
        const int segs = 24;
        for (int k = 0; k < segs; ++k) {
            if (float(k) / float(segs) >= c) break;
            const float a = -1.5708f + 6.2832f * (float(k) + 0.5f) / float(segs);
            uiBatch_.rectRotated(cb.cx() + std::cos(a) * cb.w * 0.47f, cb.cy() + std::sin(a) * cb.w * 0.47f, layout_.px(7), layout_.px(4),
                                 layout_.px(1.5f), a + 1.5708f, rgba(c >= 1.0f ? 0xFFF0A0 : 0xFFB040));
        }
        const bool held = ui_.holding("#CHARGE");
        uiBatch_.text(held && c >= 1.0f ? "LET GO" : "CHARGE", cb.cx(), cb.cy(), layout_.px(12), rgba(held ? kInk : kWhite),
                      rgba(held ? kWhite : kInk), layout_.px(2), Align::Center);
    }
    if (w.comboShown >= 2) {  // the combo: its count and the damage it adds, over the tide
        char cb[32];
        std::snprintf(cb, sizeof cb, "COMBO %d  \xC3\x97%.1f", w.comboShown, double(1.0f + 0.1f * float(minv(w.comboShown, 10))));
        const float size = layout_.px(16.0f + float(minv(w.comboShown, 10)));
        uiBatch_.text(cb, layout_.left() + layout_.px(16), layout_.bottom() - layout_.px(96), size,
                      rgba(w.comboShown >= 10 ? 0xFFE070 : 0xFFFFFF), rgba(kInk), layout_.px(3), Align::Left);
    }
    drawHint();
    drawCards();
}

void Game::drawHint() {
    if (hint_ < 0 || hintTime_ <= 0 || screen_ != Screen::Play) return;
    if (cardCount_ > 0 && cards_[0].t > 0) return;  // a card holds the tip strip
    const float a = minv(1.0f, hintTime_ / 0.3f) * minv(1.0f, (3.2f - hintTime_) / 0.25f);
    const char* s = hintText(hint_);
    const float size = layout_.px(14);
    const float w = UiBatch::textWidth(s, size) + layout_.px(28);
    const float y = hudTipY(layout_) + layout_.px(15);  // the tip strip under the HUD's top rows, slim
    uiBatch_.rect(layout_.cx(), y, w, layout_.px(30), layout_.px(15), rgba(kInk, u8(200 * a)), rgba(kGold, u8(130 * a)), layout_.px(1.2f));
    uiBatch_.text(s, layout_.cx(), y, size, rgba(kWhite, u8(255 * a)), rgba(kInk, 0), 0, Align::Center);
}

void Game::drawCards() {
    if (cardCount_ <= 0 || cards_[0].t <= 0) return;
    const Card& c = cards_[0];
    char name[40], line[96];
    const char* header = "NEW";
    u32 accent = kGold;
    switch (c.kind) {
        case 1:
            header = "NEW ENEMY";
            accent = 0xFF8AA0;
            fontSafe(kEnemies[c.id].name, name, sizeof name);
            fontSafe(kEnemies[c.id].line, line, sizeof line);
            break;
        case 2:
            header = "NEW UPGRADE";
            accent = familyColor(kUpgrades[c.id].family);
            fontSafe(kUpgrades[c.id].name, name, sizeof name);
            fontSafe(kUpgrades[c.id].line, line, sizeof line);
            break;
        case 3:
            header = kMountains[c.id].titan ? "A TITAN" : "NEW MOUNTAIN";
            accent = kRose;
            fontSafe(kMountains[c.id].name, name, sizeof name);
            fontSafe(kMountains[c.id].line, line, sizeof line);
            break;
        case 5: {
            const PowerUpDef& P = kPowerUpDefs[clampv(int(c.id), 1, kPowerUps - 1)];
            header = "NEW POWER-UP";
            accent = P.color;
            fontSafe(P.name, name, sizeof name);
            if (P.seconds) std::snprintf(line, sizeof line, "%s FOR %d SECONDS", P.line, int(P.seconds));
            else fontSafe(P.line, line, sizeof line);
            break;
        }
        default:
            if (c.id >= 20) {  // a mechanic (PROGRESSION 2)
                static const char* const kNames[] = {"PULSE", "OVERCHARGE", "FORMULA ROWS"};
                static const char* const kLines[] = {"TAP WITH A SECOND FINGER (OR THE BUTTON): A WAVE CLEARS THE LOW LANE",
                                                     "HOLD CHARGE: YOUR FIRE STOPS AND CHARGES. LET GO: ONE BIG COMET",
                                                     "THROUGH A WHOLE ROW IN ORDER: THREE TIMES AS HARD"};
                const int m = clampv(int(c.id) - 20, 0, 2);
                header = "NEW";
                accent = 0xFFF0A0;
                fontSafe(kNames[m], name, sizeof name);
                fontSafe(kLines[m], line, sizeof line);
                break;
            }
            header = "NEW GATE";
            accent = kAqua;
            fontSafe(gateKindName(c.id), name, sizeof name);
            fontSafe(gateLine(c.id), line, sizeof line);
            break;
    }
    drawCard(uiBatch_, layout_, header, name, line, accent, c.t, 2.6f);
}

// ---- HOME --------------------------------------------------------------------------------------------------------
void Game::drawHome(float dt) {
    (void)dt;
    const Layout& L = layout_;
    char buf[64];
    // The game's name across the upper third (cold start, fading as the level starts).
    if (coldStart_ || titleFade_ > 0) {
        const float a = coldStart_ ? minv(1.0f, screenTime_ / 0.6f) : titleFade_;
        const float size = L.px(64);
        const float y = float(L.h) * 0.24f;
        const float wT = UiBatch::textWidth("GLOWTIDE", size), w2 = UiBatch::textWidth("2", size * 1.25f);
        const float x0 = L.cx() - (wT + L.px(14) + w2) * 0.5f;
        uiBatch_.text("GLOWTIDE", x0, y, size, rgba(kGold, u8(255 * a)), rgba(0x5A2A08, u8(255 * a)), L.px(5), Align::Left, true, L.px(6));
        uiBatch_.text("2", x0 + wT + L.px(14), y - L.px(4), size * 1.25f, rgba(kRose, u8(255 * a)), rgba(0x3A0A28, u8(255 * a)), L.px(5),
                      Align::Left, true, L.px(6));
    }
    // Top: the stars and crowns (left), settings (right).
    const float top = L.top() + L.px(8);
    std::snprintf(buf, sizeof buf, "%d", save_.totalStars());
    const float sw = UiBatch::textWidth(buf, L.px(19)) + L.px(52);
    const float chipX = L.left() + L.px(12);
    uiBatch_.rect(chipX + sw * 0.5f, top + L.px(24), sw, L.px(40), L.px(20), rgba(kInk, 205), rgba(kGold, 120), L.px(1));
    uiBatch_.star(chipX + L.px(22), top + L.px(24), L.px(10), rgba(kGold));
    uiBatch_.text(buf, chipX + L.px(38), top + L.px(24), L.px(19), rgba(kWhite), rgba(kInk, 0), 0, Align::Left);
    const Rect cog = hudPauseRect(L);
    if (ui_.button("#SETTINGS", cog, Ui::kRound)) {
        feedback_.uiTap();
        settingsReturn_ = Screen::Home;
        setScreen(Screen::Settings);
        return;
    }
    cogGlyph(uiBatch_, cog, L);
    // The updater (docs/RELEASE_PIPELINE.md): a gold pill while a newer release exists.
    if (!updateAsked_ && G2_BUILD_NUMBER > 0) {
        updateAsked_ = true;
        platform::checkForUpdate();
    }
    const int latest = updateOverride_ > 0 ? updateOverride_ : platform::latestBuild();
    if (latest > G2_BUILD_NUMBER && (G2_BUILD_NUMBER > 0 || updateOverride_ > 0)) {
        const float progress = platform::updateProgress();
        if (progress >= 0) std::snprintf(buf, sizeof buf, "DOWNLOADING %d%%", int(progress * 100.0f + 0.5f));
        else std::snprintf(buf, sizeof buf, "UPDATE: BUILD %d", latest);
        const float w = UiBatch::textWidth(buf, L.px(19)) + L.px(48);
        const Rect r{L.cx() - w * 0.5f, top + L.px(60), w, L.px(48)};
        if (ui_.button(buf, r, Ui::kPrimary, 0.8f) && progress < 0) {
            feedback_.uiTap();
            platform::startUpdate();
        }
    }
    // The level's line: its world and kind.
    const LevelDef& d = world_.def;
    char wn[40];
    fontSafe(kWorldDefs[d.world].name, wn, sizeof wn);
    const char* kind = d.kind == kFortress ? "  FORTRESS" : d.kind == kTitan ? "  TITAN" : d.kind == kHoldout ? "  HOLDOUT"
                     : d.kind == kGauntlet ? "  GAUNTLET" : d.kind == kFestival ? "  FESTIVAL" : "";
    std::snprintf(buf, sizeof buf, "WORLD %d  %s%s", d.world + 1, wn, kind);
    const float playY = L.bottom() - L.px(196);
    pill(uiBatch_, L, buf, playY - L.px(66), 16);
    uiBatch_.text(buf, L.cx(), playY - L.px(66), L.px(16), rgba(kGold), rgba(kInk, 0), 0, Align::Center);
    // PLAY, big; under it ENDLESS, ARMORY, LEVELS.
    std::snprintf(buf, sizeof buf, "PLAY  LEVEL %d", level_);
    if (ui_.button(buf, centered(L, playY, 300, 76), Ui::kPrimary, 1.05f)) {
        feedback_.uiTap();
        startPlaying();
        return;
    }
    const float rowY = playY + L.px(94);
    const float avail = minv(L.px(360), L.right() - L.left() - L.px(24));
    const float bw = (avail - L.px(20)) / 3.0f;
    const float x0 = L.cx() - avail * 0.5f;
    const bool endlessOpen = save_.reached > 10;
    const char* names[3] = {"ENDLESS", "ARMORY", "LEVELS"};
    for (int k = 0; k < 3; ++k) {
        const Rect r{x0 + float(k) * (bw + L.px(10)), rowY - L.px(28), bw, L.px(56)};
        if (ui_.button(names[k], r, Ui::kSecondary, 0.82f)) {
            feedback_.uiTap();
            if (k == 0) {
                if (endlessOpen) setScreen(Screen::Endless);
                else homeNoteT_ = 2.5f;
            } else if (k == 1) {
                armoryReturn_ = Screen::Home;
                armoryShownKind_ = -1;
                setScreen(Screen::Armory);
            } else {
                levelsWorld_ = clampv(worldOfLevel(level_), 0, kWorlds - 1);
                levelsPage_ = localOfLevel(level_) > 30 ? 1 : 0;
                setScreen(Screen::Levels);
            }
            return;
        }
    }
    if (!endlessOpen || homeNoteT_ > 0) {
        const float a = homeNoteT_ > 0 ? 1.0f : 0.75f;
        uiBatch_.text("ENDLESS OPENS AFTER LEVEL 10", L.cx(), rowY + L.px(46), L.px(14), rgba(homeNoteT_ > 0 ? kGold : kMuted, u8(255 * a)),
                      rgba(kInk, u8(220 * a)), L.px(2), Align::Center);
    }
    // A first touch anywhere off the buttons starts the level (GD 14.2).
    const float pulse = 0.7f + 0.3f * std::sin(screenTime_ * 3.5f);
    uiBatch_.text("TOUCH ANYWHERE TO PLAY", L.cx(), float(L.h) * 0.4f, L.px(18), rgba(kWhite, u8(220 * pulse)), rgba(kInk, u8(220 * pulse)),
                  L.px(3), Align::Center);
}

void Game::drawPause() {
    const Layout& L = layout_;
    uiBatch_.text("PAUSED", L.cx(), float(L.h) * 0.28f, L.px(44), rgba(kWhite), rgba(kInk), L.px(4), Align::Center);
    float y = float(L.h) * 0.42f;
    if (ui_.button("RESUME", centered(L, y, 260, 66), Ui::kPrimary)) {
        feedback_.uiTap();
        setScreen(Screen::Play);
        resumeRamp_ = 0;
        tickBudget_ = 0;
        return;
    }
    y += L.px(80);
    if (!endless_) {
        if (ui_.button("RESTART", centered(L, y, 240, 56))) {
            feedback_.uiTap();
            enterLevel(level_, true, true);
            return;
        }
        y += L.px(68);
    }
    if (ui_.button("SETTINGS", centered(L, y, 240, 56))) {
        feedback_.uiTap();
        settingsReturn_ = Screen::Pause;
        setScreen(Screen::Settings);
        return;
    }
    y += L.px(68);
    if (ui_.button("HOME", centered(L, y, 240, 56))) {
        feedback_.uiTap();
        saveNow();  // a run is kept at its stage's start
        enterLevel(endless_ ? save_.level : level_, true);
        return;
    }
    if (endless_) ui_.text("THE RUN WAITS AT THIS STAGE", L.cx(), y + L.px(48), 14, kMuted);
}

// ---- results -----------------------------------------------------------------------------------------------------
void Game::drawResult(bool won) {
    const Layout& L = layout_;
    const LevelDef& d = world_.def;
    char buf[96];
    if (endless_ && won) {  // a stage cleared: a moment for the fall, then the draft
        if (resultTime_ < 0.8f) return;
        const float in = minv(1.0f, (resultTime_ - 0.8f) / 0.25f);
        std::snprintf(buf, sizeof buf, "STAGE %d CLEARED", save_.run.stage - 1);
        uiBatch_.text(buf, L.cx(), float(L.h) * 0.3f, L.px(40), rgba(kGold, u8(255 * in)), rgba(0x5A2A08, u8(255 * in)), L.px(4), Align::Center);
        uiBatch_.text("+1 PIP", L.cx(), float(L.h) * 0.3f + L.px(44), L.px(20), rgba(0x8CF8FF, u8(255 * in)), rgba(kInk, u8(255 * in)), L.px(3),
                      Align::Center);
        return;
    }
    const float appear = won ? 1.6f : 1.0f;
    if (resultTime_ < appear) return;
    const float t = resultTime_ - appear;
    const float in = minv(1.0f, t / 0.22f);
    const float scale = 0.92f + 0.08f * in;
    ui_.opacity = in;
    auto mvpLine = [&](float y) {
        if (mvp_ < 0) return;
        char num[24];
        formatShortNum(world_.damageBy[mvp_], num, sizeof num);
        std::snprintf(buf, sizeof buf, "MVP  %s  %s", kUpgrades[mvp_].name, num);
        pill(uiBatch_, L, buf, y, 17, in);
        const float tw = UiBatch::textWidth(buf, L.px(17));
        if (mvp_ > 0) drawUpgradeIcon(uiBatch_, mvp_, L.cx() - tw * 0.5f - L.px(26), y, L.px(26), in);
        ui_.text(buf, L.cx(), y, 17, kGold);
    };
    if (endless_) {  // the run's end
        uiBatch_.text("RUN OVER", L.cx(), float(L.h) * 0.2f, L.px(48) * scale, rgba(kWhite, u8(255 * in)), rgba(0x4A1030, u8(255 * in)), L.px(4.5f),
                      Align::Center);
        std::snprintf(buf, sizeof buf, "STAGE %d", runStageEnded_);
        uiBatch_.text(buf, L.cx(), float(L.h) * 0.29f, L.px(36), rgba(kGold, u8(255 * in)), rgba(0x5A2A08, u8(255 * in)), L.px(4), Align::Center);
        const int best = save_.run.daily ? save_.dailyBestOn(save_.dailyDate[0]) : save_.endlessBest;
        std::snprintf(buf, sizeof buf, "%s BEST: %d STAGES", save_.run.daily ? "TODAY'S" : "YOUR", best);
        ui_.text(buf, L.cx(), float(L.h) * 0.29f + L.px(40), 16, kMuted);
        // the build
        int n = 0;
        for (int u = 1; u < kUCount; ++u) n += save_.run.ranks[u] ? 1 : 0;
        const float s = L.px(34), gap = L.px(6);
        const int perRow = maxv(1, int((L.right() - L.left() - L.px(24)) / (s + gap)));
        int i = 0;
        for (int u = 1; u < kUCount; ++u) {
            if (!save_.run.ranks[u]) continue;
            const int row = i / perRow, col = i % perRow;
            const int inRow = minv(perRow, n - row * perRow);
            const float x = L.cx() - float(inRow) * (s + gap) * 0.5f + (s + gap) * (float(col) + 0.5f);
            const float y = float(L.h) * 0.42f + float(row) * (s + gap);
            uiBatch_.rect(x, y, s, s, L.px(8), rgba(kInk, u8(220 * in)), rgba(familyColor(kUpgrades[u].family), u8(160 * in)), L.px(1));
            drawUpgradeIcon(uiBatch_, u, x, y, s * 0.7f, in);
            ++i;
        }
        char tide[24], dmg[24];
        formatShortNum(save_.run.peakTide, tide, sizeof tide);
        formatShortNum(save_.run.damage, dmg, sizeof dmg);
        std::snprintf(buf, sizeof buf, "BIGGEST TIDE %s   DAMAGE %s", tide, dmg);
        const float statsY = float(L.h) * 0.42f + float((n + perRow - 1) / perRow) * (s + gap) + L.px(16);
        pill(uiBatch_, L, buf, statsY, 16, in);
        ui_.text(buf, L.cx(), statsY, 16, kWhite);
        mvpLine(statsY + L.px(40));
        if (ui_.button("AGAIN", centered(L, L.bottom() - L.px(150), 280, 74), Ui::kPrimary, 1.2f)) {
            feedback_.uiTap();
            startRun(save_.run.daily);
        } else if (ui_.button("HOME", centered(L, L.bottom() - L.px(66), 200, 56))) {
            feedback_.uiTap();
            enterLevel(save_.level, true);
        }
        ui_.opacity = 1;
        return;
    }
    if (won) {
        const float drop = (1.0f - in) * L.px(-40);
        const char* title = d.kind == kTitan ? "TITAN FALLEN!" : d.kind == kHoldout ? "DAWN!" : d.kind == kFestival ? "FESTIVAL!" : "CLEARED!";
        uiBatch_.text(title, L.cx(), float(L.h) * 0.22f + drop, L.px(52) * scale, rgba(kGold, u8(255 * in)), rgba(0x5A2A08, u8(255 * in)), L.px(5),
                      Align::Center);
        for (int k = 0; k < 3; ++k) {
            const float landAt = 0.2f + 0.25f * float(k);
            const float x = L.cx() + float(k - 1) * L.px(78);
            const float y = float(L.h) * 0.33f - (k == 1 ? L.px(14) : 0.0f);
            uiBatch_.star(x, y, L.px(34), rgba(kInk, u8(200 * in)), rgba(kWhite, u8(40 * in)), L.px(2));
            if (k < stars_ && t >= landAt) {
                const float s = minv(1.0f, (t - landAt) / 0.18f);
                const float pop = s < 1.0f ? 1.3f - 0.3f * s : 1.0f;
                uiBatch_.star(x, y, L.px(30) * pop, rgba(kGold), rgba(0x5A2A08), L.px(3));
                if (starsLanded_ <= k) {
                    starsLanded_ = k + 1;
                    feedback_.star(k);
                }
            }
        }
        if (crown_ && t > 1.0f) ui_.text("CROWN: NO PIP LOST", L.cx(), float(L.h) * 0.33f + L.px(52), 17, kGold);
        char tide[32];
        formatShortNum(world_.peakTide, tide, sizeof tide);
        if (d.kind == kFestival)
            std::snprintf(buf, sizeof buf, "UPGRADES %d/%d   TIDE %s", world_.upgradesOpened, world_.upgradesShown, tide);
        else
            std::snprintf(buf, sizeof buf, "TIME %.1f S   TIDE %s", double(world_.time()), tide);
        pill(uiBatch_, L, buf, float(L.h) * 0.45f, 18, in);
        ui_.text(buf, L.cx(), float(L.h) * 0.45f, 18, kWhite);
        mvpLine(float(L.h) * 0.45f + L.px(44));
        if (level_ % kLevelsPerWorld == 0 && level_ <= kCampaignLevels) {
            std::snprintf(buf, sizeof buf, "WORLD %d IS FREE", worldOfLevel(level_) + 1);
            ui_.text(buf, L.cx(), float(L.h) * 0.45f + L.px(88), 20, kAqua);
        }
        if (ui_.button("NEXT", centered(L, L.bottom() - L.px(150), 280, 74), Ui::kPrimary, 1.2f)) {
            feedback_.uiTap();
            enterLevel(level_ + 1, true, true);
        } else if (ui_.button("RETRY", {L.cx() - L.px(158), L.bottom() - L.px(94), L.px(150), L.px(56)})) {
            feedback_.uiTap();
            enterLevel(level_, true, true);
        } else if (ui_.button("HOME", {L.cx() + L.px(8), L.bottom() - L.px(94), L.px(150), L.px(56)})) {
            feedback_.uiTap();
            enterLevel(level_ + 1, true);
        }
    } else {
        uiBatch_.text("SNUFFED OUT", L.cx(), float(L.h) * 0.28f, L.px(48) * scale, rgba(kWhite, u8(255 * in)), rgba(0x4A1030, u8(255 * in)),
                      L.px(4.5f), Align::Center);
        if (advice_[0]) {
            char lines[2][64];
            const int n = wrapLines(advice_, L.px(16), L.right() - L.left() - L.px(60), lines, 2);
            for (int i = 0; i < n; ++i) {
                const float y = float(L.h) * 0.37f + float(i) * L.px(34);
                pill(uiBatch_, L, lines[i], y, 16, in);
                ui_.text(lines[i], L.cx(), y, 16, 0xFFD0E8);
            }
        }
        if (ui_.button("RETRY", centered(L, L.bottom() - L.px(150), 280, 74), Ui::kPrimary, 1.2f)) {
            feedback_.uiTap();
            enterLevel(level_, true, true);
        } else if (ui_.button("HOME", centered(L, L.bottom() - L.px(66), 200, 56))) {
            feedback_.uiTap();
            enterLevel(level_, true);
        }
    }
    ui_.opacity = 1;
}

// ---- SETTINGS ----------------------------------------------------------------------------------------------------
void Game::drawSettings(float dt) {
    const Layout& L = layout_;
    const float usable = L.bottom() - L.top();
    uiBatch_.rect(L.cx(), (L.top() + L.bottom()) * 0.5f, L.right() - L.left() - L.px(16), usable - L.px(16), L.px(24), rgba(kInk, 236),
                  rgba(kWhite, 40), L.px(1));
    float y = L.top() + L.px(40);
    ui_.text("SETTINGS", L.cx(), y, 30, kWhite);
    // A short screen (under 700 dp) pairs the four short switches two to a row.
    const bool compact = usable / L.dp < 700.0f;
    const float rowH = compact ? 48 : 52, gap = usable / L.dp > 760 ? 10.0f : 8.0f;
    y += L.px(50);
    bool changed = false;
    struct Sw {
        const char* name;
        bool* v;
    } sws[] = {{"SOUND", &save_.sound},           {"MUSIC", &save_.music},
               {"HAPTICS", &save_.haptics},       {"AUTO-FIRE", &save_.autoFire},
               {"REDUCE FLASHING", &save_.reduceFlashing}, {"DAMAGE NUMBERS", &save_.damageNumbers}};
    for (int i = 0; i < 6; ++i) {
        Sw& s = sws[i];
        if (compact && i < 4) {
            const float half = (330.0f - 10.0f) * 0.5f;
            const float x0 = L.cx() - L.px(165) + float(i % 2) * L.px(half + 10.0f);
            const float room = L.px(half - 56 - 46);
            const float scale = minv(1.0f, room / maxv(1.0f, UiBatch::textWidth(s.name, L.px(19))));
            if (ui_.toggle(s.name, {x0, y - L.px(rowH * 0.5f), L.px(half), L.px(rowH)}, *s.v, scale)) changed = true;
            if (i % 2 == 1) y += L.px(rowH + gap);
            continue;
        }
        if (ui_.toggle(s.name, centered(L, y, 330, rowH), *s.v)) changed = true;
        y += L.px(rowH + gap);
    }
    if (changed) {
        feedback_.uiTap();
        applySettings();
        saveNow();
    }
    // QUALITY: AUTO (the probe's pick), LOW, MEDIUM, HIGH; a change rebuilds the renderer.
    static const char* const tiers[3] = {"LOW", "MEDIUM", "HIGH"};
    const Rect qr = centered(L, y, 330, rowH);
    if (ui_.button("#QUALITY", qr)) {
        feedback_.uiTap();
        const int before = effectiveTier();
        save_.quality = (save_.quality + 1) % 4;
        saveNow();
        if (effectiveTier() != before) reloadGraphics();
    }
    char q[48];
    if (save_.quality == 0) std::snprintf(q, sizeof q, "QUALITY: AUTO (%s)", tiers[clampv(tierProbe_, 0, 2)]);
    else std::snprintf(q, sizeof q, "QUALITY: %s", tiers[save_.quality - 1]);
    uiBatch_.text(q, qr.cx(), qr.cy(), L.px(19), rgba(kWhite), rgba(kInk, 0), 0, Align::Center);
    y += L.px(rowH + gap + 4);
    if (!confirmReset_) {
        if (ui_.holdButton("HOLD TO RESET PROGRESS", centered(L, y, 330, rowH), 1.0f, dt, holdProgress_)) confirmReset_ = true;
    } else {
        if (ui_.button("CONFIRM RESET", {L.cx() - L.px(169), y - L.px(rowH * 0.5f), L.px(184), L.px(rowH)})) {
            const SaveData keep = save_;
            save_ = SaveData();
            save_.sound = keep.sound;
            save_.music = keep.music;
            save_.haptics = keep.haptics;
            save_.autoFire = keep.autoFire;
            save_.reduceFlashing = keep.reduceFlashing;
            save_.damageNumbers = keep.damageNumbers;
            save_.quality = keep.quality;
            saveNow();
            confirmReset_ = false;
            settingsReturn_ = Screen::Home;
            enterLevel(1, true);
            return;
        }
        if (ui_.button("CANCEL", {L.cx() + L.px(25), y - L.px(rowH * 0.5f), L.px(144), L.px(rowH)})) confirmReset_ = false;
    }
    y += L.px(rowH * 0.5f + 22);
    char ver[64];
    if (G2_BUILD_NUMBER > 0) std::snprintf(ver, sizeof ver, "VERSION %s BUILD %d (%s)", G2_VERSION, G2_BUILD_NUMBER, G2_COMMIT);
    else std::snprintf(ver, sizeof ver, "VERSION %s (%s)", G2_VERSION, G2_COMMIT);
    for (char* c = ver; *c; ++c) *c = char(std::toupper(static_cast<unsigned char>(*c)));
    ui_.text(ver, L.cx(), y, 14, kMuted);
    if (!compact) {
        y += L.px(20);
        ui_.text("ART, SOUND AND MUSIC MADE IN CODE", L.cx(), y, 14, kMuted);
        y += L.px(20);
        ui_.text("FONT ROBOTO (APACHE 2.0)  SDL 3 (ZLIB)", L.cx(), y, 14, kMuted);
    }
    const float backY = minv(L.bottom() - L.px(44), y + L.px(60));
    if (ui_.button("BACK", centered(L, backY, 220, 56), Ui::kPrimary)) {
        feedback_.uiTap();
        setScreen(settingsReturn_);
    }
}

// ---- LEVELS (with the world strip) -------------------------------------------------------------------------------
void Game::drawLevels() {
    const Layout& L = layout_;
    const float usable = L.bottom() - L.top();
    uiBatch_.rect(L.cx(), (L.top() + L.bottom()) * 0.5f, L.right() - L.left() - L.px(16), usable - L.px(16), L.px(24), rgba(kInk, 236),
                  rgba(kWhite, 40), L.px(1));
    char buf[48], wn[40];
    const int wI = clampv(levelsWorld_, 0, kWorlds - 1);
    float y = L.top() + L.px(38);
    std::snprintf(buf, sizeof buf, "WORLD %d", wI + 1);
    ui_.text(buf, L.cx(), y, 28, kWhite);
    fontSafe(kWorldDefs[wI].name, wn, sizeof wn);
    ui_.text(wn, L.cx(), y + L.px(28), 17, kGold);
    const float side = L.px(76);
    if (ui_.button("PREV", {L.left() + L.px(16), y - L.px(10), side, L.px(48)}, Ui::kSecondary, 0.8f)) {
        feedback_.uiTap();
        levelsWorld_ = (wI + kWorlds - 1) % kWorlds;
    }
    if (ui_.button("NEXT", {L.right() - L.px(16) - side, y - L.px(10), side, L.px(48)}, Ui::kSecondary, 0.8f)) {
        feedback_.uiTap();
        levelsWorld_ = (wI + 1) % kWorlds;
    }
    // The ten lands: each lights up as its Titan falls (left out on a short screen: the grid needs the room).
    y += L.px(62);
    if (usable / L.dp >= 620.0f) {
        for (int k = 0; k < kWorlds; ++k) {
            const float x = L.cx() + (float(k) - 4.5f) * L.px(26);
            const bool freed = save_.starsOf((k + 1) * kLevelsPerWorld) > 0;
            const float r = k == wI ? L.px(9) : L.px(6);
            uiBatch_.rect(x, y, r * 2, r * 2, r, rgba(freed ? kGold : 0x3A3A66), k == wI ? rgba(kWhite) : Rgba{0, 0, 0, 0}, L.px(2));
        }
        y += L.px(34);
    }
    const float halfW = L.px(110);
    if (ui_.button("1-30", {L.cx() - halfW - L.px(5), y - L.px(24), halfW, L.px(48)}, levelsPage_ == 0 ? Ui::kPrimary : Ui::kSecondary, 0.8f)) {
        feedback_.uiTap();
        levelsPage_ = 0;
    }
    if (ui_.button("31-60", {L.cx() + L.px(5), y - L.px(24), halfW, L.px(48)}, levelsPage_ == 1 ? Ui::kPrimary : Ui::kSecondary, 0.8f)) {
        feedback_.uiTap();
        levelsPage_ = 1;
    }
    y += L.px(40);
    // Thirty levels, six a row.
    const float gap = L.px(8);
    const float cellW = minv(L.px(56), (L.right() - L.left() - L.px(48) - 5 * gap) / 6.0f);
    const float gridW = 6 * cellW + 5 * gap, gx0 = L.cx() - gridW * 0.5f;
    const float pitch = minv(L.px(68), (L.bottom() - L.px(84) - y) / 5.0f);
#if defined(G2_DEV)
    const bool allOpen = true;
#else
    const bool allOpen = false;
#endif
    for (int i = 0; i < 30; ++i) {
        const int local = levelsPage_ * 30 + i + 1;
        const int lv = wI * kLevelsPerWorld + local;
        const Rect r{gx0 + float(i % 6) * (cellW + gap), y + float(i / 6) * pitch, cellW, L.px(48)};
        std::snprintf(buf, sizeof buf, "%d", lv);
        const bool open = allOpen || lv <= save_.reached;
        const bool here = lv == level_;
        const u32 edge = local == kLevelsPerWorld ? kRose : local % 10 == 0 ? kGold : 0;
        if (open) {
            if (ui_.button(buf, r, here ? Ui::kPrimary : Ui::kSecondary, lv >= 100 ? 0.72f : 0.85f)) {
                feedback_.uiTap();
                enterLevel(lv, true);
                return;
            }
            if (edge) uiBatch_.rect(r.cx(), r.cy(), r.w + L.px(4), r.h + L.px(4), L.px(18), Rgba{0, 0, 0, 0}, rgba(edge), L.px(2));
        } else {
            uiBatch_.rect(r.cx(), r.cy(), r.w, r.h, L.px(16), rgba(0x1A1A3A, 200), rgba(edge ? edge : kWhite, 50), L.px(1));
            uiBatch_.text(buf, r.cx(), r.cy(), L.px(lv >= 100 ? 14 : 16), rgba(0x6A6A90), rgba(kInk, 0), 0, Align::Center);
        }
        const int got = save_.starsOf(lv);
        for (int k = 0; k < 3; ++k)
            uiBatch_.star(r.cx() + float(k - 1) * L.px(12), r.y + r.h + L.px(8), L.px(5), k < got ? rgba(save_.crownOf(lv) ? 0xFFF0A0 : kGold)
                                                                                                  : rgba(kWhite, 40));
    }
    if (ui_.button("BACK", centered(L, L.bottom() - L.px(40), 220, 56), Ui::kPrimary)) {
        feedback_.uiTap();
        setScreen(Screen::Home);
    }
}

// ---- ARMORY ------------------------------------------------------------------------------------------------------
void Game::drawArmory(float dt) {
    (void)dt;
    const Layout& L = layout_;
    static const char* const tabs[3] = {"UPGRADES", "ENEMIES", "MOUNTAINS"};
    const float avail = minv(L.px(360), L.right() - L.left() - L.px(24));
    const float tw = (avail - L.px(16)) / 3.0f, tx0 = L.cx() - avail * 0.5f;
    const float top = L.top() + L.px(8);
    for (int k = 0; k < 3; ++k)
        if (ui_.button(tabs[k], {tx0 + float(k) * (tw + L.px(8)), top, tw, L.px(48)}, k == armoryTab_ ? Ui::kPrimary : Ui::kSecondary, 0.72f)) {
            feedback_.uiTap();
            armoryTab_ = k;
            armoryPage_ = 0;
            armorySel_ = 1;
        }
    const int kind = armoryTab_ + 1 == 1 ? 2 : armoryTab_ + 1 == 2 ? 1 : 3;  // save kinds: 1 enemy, 2 upgrade, 3 mountain
    const bool met = save_.met(kind, armorySel_);
    if (graphicsReady_ && (armoryShownKind_ != kind || armoryShownId_ != armorySel_)) {
        armoryShownKind_ = kind;
        armoryShownId_ = armorySel_;
        view_.showcase(renderer_, met ? kind : 0, armorySel_);
    }
    // The detail: under the turning model.
    const float panelTop = float(L.h) * 0.36f;
    const float bottomBar = L.bottom() - L.px(72);
    uiBatch_.rect(L.cx(), (panelTop + L.bottom()) * 0.5f, L.right() - L.left() - L.px(16), L.bottom() - panelTop - L.px(8), L.px(24),
                  rgba(kInk, 232), rgba(kWhite, 40), L.px(1));
    char name[40], line[96], info[64];
    const int world = kind == 2 ? kUpgrades[armorySel_].world : kind == 1 ? kEnemies[armorySel_].world : kMountains[armorySel_].world;
    if (met) {
        if (kind == 2) {
            fontSafe(kUpgrades[armorySel_].name, name, sizeof name);
            fontSafe(kUpgrades[armorySel_].line, line, sizeof line);
            char fam[24];
            fontSafe(familyName(kUpgrades[armorySel_].family), fam, sizeof fam);
            std::snprintf(info, sizeof info, "WORLD %d  %s", world, fam);
        } else if (kind == 1) {
            const EnemyDef& E = kEnemies[armorySel_];
            fontSafe(E.name, name, sizeof name);
            fontSafe(E.line, line, sizeof line);
            u8 c[2];
            const int n = countersOf(armorySel_, c, 2);
            if (n >= 2) std::snprintf(info, sizeof info, "WORLD %d  BEST: %s, %s", world, kUpgrades[c[0]].name, kUpgrades[c[1]].name);
            else std::snprintf(info, sizeof info, "WORLD %d", world);
        } else {
            const MountainDef& M = kMountains[armorySel_];
            fontSafe(M.name, name, sizeof name);
            fontSafe(M.line, line, sizeof line);
            std::snprintf(info, sizeof info, "WORLD %d%s", world, M.titan ? "  TITAN" : "");
        }
    } else {
        std::snprintf(name, sizeof name, "NOT MET YET");
        std::snprintf(line, sizeof line, "IT WAITS SOMEWHERE IN WORLD %d", world);
        info[0] = 0;
        uiBatch_.text("?", L.cx(), float(L.h) * 0.2f, L.px(96), rgba(0x2A2A50), rgba(kInk), L.px(4), Align::Center);
    }
    float y = panelTop + L.px(30);
    ui_.text(name, L.cx(), y, 22, met ? kWhite : kMuted);
    if (info[0]) ui_.text(info, L.cx(), y + L.px(26), 14, kGold);
    char lines[2][64];
    const int nl = wrapLines(line, L.px(15), L.right() - L.left() - L.px(48), lines, 2);
    for (int i = 0; i < nl; ++i) ui_.text(lines[i], L.cx(), y + L.px(50) + float(i) * L.px(19), 15, 0xD8D8F0);
    // The grid: five a row, as many rows (five at most) as fit 48 dp tiles; pages of what fits.
    const float gap = L.px(8);
    const float gridH = bottomBar - (y + L.px(96));
    const int rows = clampv(int((gridH + gap) / (L.px(48) + gap)), 2, 5), perPage = rows * 5;
    const int pages = (50 + perPage - 1) / perPage;
    armoryPage_ = clampv(armoryPage_, 0, pages - 1);
    const float cell = minv(L.px(52), minv((L.right() - L.left() - L.px(48) - 4 * gap) / 5.0f, (gridH - float(rows - 1) * gap) / float(rows)));
    const float gw = 5 * cell + 4 * gap, gx0 = L.cx() - gw * 0.5f, gy0 = y + L.px(94);
    for (int i = 0; i < perPage; ++i) {
        const int id = armoryPage_ * perPage + i + 1;
        if (id > 50) break;
        const Rect r{gx0 + float(i % 5) * (cell + gap), gy0 + float(i / 5) * (cell + gap), cell, cell};
        char lab[8];
        std::snprintf(lab, sizeof lab, "#A%d", id);
        const bool m = save_.met(kind, id);
        if (ui_.button(lab, r, id == armorySel_ ? Ui::kPrimary : Ui::kSecondary)) {
            feedback_.uiTap();
            armorySel_ = id;
        }
        if (!m) {
            uiBatch_.text("?", r.cx(), r.cy(), L.px(20), rgba(id == armorySel_ ? kInk : 0x6A6A90), rgba(kInk, 0), 0, Align::Center);
        } else if (kind == 2) {
            drawUpgradeIcon(uiBatch_, id, r.cx(), r.cy(), cell * 0.62f);
        } else {
            std::snprintf(lab, sizeof lab, "%d", id);
            const u32 col = kind == 1 ? 0xFF8AA0 : kMountains[id].titan ? kRose : 0xC8B8A8;
            uiBatch_.text(lab, r.cx(), r.cy(), L.px(17), rgba(id == armorySel_ ? kInk : col), rgba(kInk, 0), 0, Align::Center);
        }
    }
    const float by = L.bottom() - L.px(40);
    {  // the next page's range
        const int nextPage = (armoryPage_ + 1) % pages;
        char lab[12];
        std::snprintf(lab, sizeof lab, "%d-%d", nextPage * perPage + 1, minv(50, (nextPage + 1) * perPage));
        if (ui_.button(lab, {L.left() + L.px(20), by - L.px(28), L.px(100), L.px(56)}, Ui::kSecondary, 0.8f)) {
            feedback_.uiTap();
            armoryPage_ = nextPage;
        }
    }
    if (ui_.button("BACK", {L.right() - L.px(20) - L.px(150), by - L.px(28), L.px(150), L.px(56)}, Ui::kPrimary)) {
        feedback_.uiTap();
        setScreen(armoryReturn_);
    }
}

// ---- ENDLESS -----------------------------------------------------------------------------------------------------
void Game::drawEndless() {
    const Layout& L = layout_;
    const float usable = L.bottom() - L.top();
    uiBatch_.rect(L.cx(), (L.top() + L.bottom()) * 0.5f, L.right() - L.left() - L.px(16), usable - L.px(16), L.px(24), rgba(kInk, 236),
                  rgba(kWhite, 40), L.px(1));
    char buf[64];
    float y = L.top() + L.px(40);
    ui_.text("ENDLESS", L.cx(), y, 30, kWhite);
    const EndlessRun& r = save_.run;
    // ENDLESS TIDE
    y += L.px(58);
    ui_.text("ENDLESS TIDE", L.cx(), y, 24, kGold);
    std::snprintf(buf, sizeof buf, "BEST: %d STAGES", save_.endlessBest);
    ui_.text(buf, L.cx(), y + L.px(28), 16, kWhite);
    ui_.text("MOUNTAIN AFTER MOUNTAIN, UPGRADES TO V", L.cx(), y + L.px(50), 14, kMuted);
    y += L.px(100);
    if (r.active && !r.daily) {
        std::snprintf(buf, sizeof buf, "CONTINUE STAGE %d", r.stage);
        if (ui_.button(buf, centered(L, y, 300, 64), Ui::kPrimary, 0.9f)) {
            feedback_.uiTap();
            enterStage(true);
            return;
        }
        if (ui_.button("NEW RUN", centered(L, y + L.px(70), 200, 52))) {
            feedback_.uiTap();
            startRun(false);
            return;
        }
        y += L.px(70);
    } else if (ui_.button("START ENDLESS", centered(L, y, 300, 64), Ui::kPrimary, 0.9f)) {
        feedback_.uiTap();
        startRun(false);
        return;
    }
    // DAILY TIDE
    y += L.px(80);
    ui_.text("DAILY TIDE", L.cx(), y, 24, kAqua);
    int today = 0;
    {
        const std::time_t t = std::time(nullptr);
        std::tm lt{};
#ifdef _WIN32
        localtime_s(&lt, &t);
#else
        localtime_r(&t, &lt);
#endif
        today = (lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday;
    }
    std::snprintf(buf, sizeof buf, "TODAY'S BEST: %d STAGES", save_.dailyBestOn(today));
    ui_.text(buf, L.cx(), y + L.px(28), 16, kWhite);
    // the last fourteen days, oldest on the left
    const float bw = L.px(14), bg = L.px(6), bh = L.px(36);
    const float sx = L.cx() - (14 * bw + 13 * bg) * 0.5f;
    int most = 1;
    for (int i = 0; i < 14; ++i) most = maxv(most, save_.dailyBest[i]);
    for (int i = 0; i < 14; ++i) {
        const int k = 13 - i;
        const float hgt = save_.dailyDate[k] ? maxv(L.px(3), bh * float(save_.dailyBest[k]) / float(most)) : L.px(3);
        const float x = sx + float(i) * (bw + bg) + bw * 0.5f;
        uiBatch_.rect(x, y + L.px(48) + bh - hgt * 0.5f, bw, hgt, L.px(3), rgba(save_.dailyDate[k] ? kAqua : 0x3A3A66));
    }
    y += L.px(116);
    const bool dailyOn = r.active && r.daily && r.seed == u32(hash64(u64(today)) & 0xFFFFFFFFu);
    if (ui_.button(dailyOn ? "CONTINUE DAILY" : "START DAILY", centered(L, y, 300, 64), Ui::kPrimary, 0.9f)) {
        feedback_.uiTap();
        if (dailyOn) enterStage(true);
        else startRun(true);
        return;
    }
    if (ui_.button("BACK", centered(L, minv(L.bottom() - L.px(40), y + L.px(84)), 220, 56))) {
        feedback_.uiTap();
        setScreen(Screen::Home);
    }
}

// ---- DRAFT and CURSE ---------------------------------------------------------------------------------------------
void Game::drawDraft() {
    const Layout& L = layout_;
    const float in = minv(1.0f, screenTime_ / 0.3f);
    uiBatch_.rect(L.cx(), float(L.h) * 0.5f, float(L.w), float(L.h), 0, rgba(0x05040C, u8(120 * in)));
    char buf[96];
    float y = L.top() + L.px(70);
    const float cw = minv(L.px(340), L.right() - L.left() - L.px(24));
    if (curseDraft_) {
        ui_.text("A CURSE, AND ITS REWARD", L.cx(), y, 26, kRose);
        ui_.text("YOU MUST TAKE ONE", L.cx(), y + L.px(30), 15, kMuted);
        for (int i = 0; i < 2; ++i) {
            const Rect r{L.cx() - cw * 0.5f, y + L.px(70) + float(i) * L.px(132), cw, L.px(116)};
            char lab[8];
            std::snprintf(lab, sizeof lab, "#CARD%d", i);
            if (ui_.button(lab, r)) {
                feedback_.uiTap();
                takeDraft(i);
                return;
            }
            const int c = curseOffers_[i];
            ui_.text(curseText(c, 0), r.cx(), r.y + L.px(34), 20, 0xFF8AA0);
            ui_.text("REWARD", r.cx(), r.y + L.px(64), 14, kMuted);
            ui_.text(curseText(c, 1), r.cx(), r.y + L.px(88), 19, kGold);
        }
        return;
    }
    std::snprintf(buf, sizeof buf, "STAGE %d CLEARED", save_.run.stage - 1);
    ui_.text(buf, L.cx(), y - L.px(10), 18, kMuted);
    ui_.text(draftsLeft_ > 1 ? "CHOOSE AN UPGRADE (1 OF 2)" : "CHOOSE AN UPGRADE", L.cx(), y + L.px(22), 24, kGold);
    ui_.text(nextLine_, L.cx(), y + L.px(52), 15, 0xFFB0A0);
    if (offerCount_ == 0) {  // every upgrade there is at V: nothing to choose, the run goes on
        const Rect r{L.cx() - cw * 0.5f, y + L.px(84), cw, L.px(64)};
        if (ui_.button("CONTINUE", r, Ui::kPrimary)) {
            feedback_.uiTap();
            takeDraft(0);
            return;
        }
    }
    for (int i = 0; i < offerCount_; ++i) {
        const int u = offers_[i];
        const Rect r{L.cx() - cw * 0.5f, y + L.px(84) + float(i) * L.px(124), cw, L.px(110)};
        char lab[8];
        std::snprintf(lab, sizeof lab, "#CARD%d", i);
        if (ui_.button(lab, r)) {
            feedback_.uiTap();
            takeDraft(i);
            return;
        }
        const u32 fc = familyColor(kUpgrades[u].family);
        uiBatch_.rect(r.x + L.px(44), r.cy(), L.px(64), L.px(64), L.px(14), rgba(0x1A1A3A), rgba(fc, 200), L.px(2));
        drawUpgradeIcon(uiBatch_, u, r.x + L.px(44), r.cy(), L.px(44));
        const float tx = r.x + L.px(88);
        char nm[40], ln[96];
        fontSafe(kUpgrades[u].name, nm, sizeof nm);
        fontSafe(kUpgrades[u].line, ln, sizeof ln);
        const int have = save_.run.ranks[u];
        std::snprintf(buf, sizeof buf, "%s", have ? roman(have + 1) : "NEW");
        uiBatch_.text(nm, tx, r.y + L.px(28), L.px(20), rgba(kWhite), rgba(kInk), L.px(2), Align::Left);
        uiBatch_.text(buf, r.x + r.w - L.px(16), r.y + L.px(28), L.px(17), rgba(fc), rgba(kInk), L.px(2), Align::Right);
        char lines[2][64];
        const int nl = wrapLines(ln, L.px(14), r.w - L.px(104), lines, 2);
        for (int k = 0; k < nl; ++k)
            uiBatch_.text(lines[k], tx, r.y + L.px(58) + float(k) * L.px(18), L.px(14), rgba(0xD8D8F0), rgba(kInk, 0), 0, Align::Left);
    }
}

// ---- all screens -------------------------------------------------------------------------------------------------
void Game::drawScreens(float dt) {
    if (screen_ == Screen::Play || screen_ == Screen::Pause) drawPlayHud();
    // The core-hit pulse at the screen's edges (GD 16), never full-screen.
    if (coreFlash_ > 0) {
        const float a = coreFlash_ * (save_.reduceFlashing ? 0.5f : 1.0f);
        const float e = layout_.px(22);
        const Rgba c = rgba(0xFF3050, u8(150 * a));
        uiBatch_.rect(float(layout_.w) * 0.5f, e * 0.5f, float(layout_.w), e, 0, c);
        uiBatch_.rect(float(layout_.w) * 0.5f, float(layout_.h) - e * 0.5f, float(layout_.w), e, 0, c);
        uiBatch_.rect(e * 0.5f, float(layout_.h) * 0.5f, e, float(layout_.h), 0, c);
        uiBatch_.rect(float(layout_.w) - e * 0.5f, float(layout_.h) * 0.5f, e, float(layout_.h), 0, c);
    }
    switch (screen_) {
        case Screen::Home: drawHome(dt); break;
        case Screen::Pause: drawPause(); break;
        case Screen::Win: drawResult(true); break;
        case Screen::Lose: drawResult(false); break;
        case Screen::Settings: drawSettings(dt); break;
        case Screen::Levels: drawLevels(); break;
        case Screen::Armory: drawArmory(dt); break;
        case Screen::Endless: drawEndless(); break;
        case Screen::Draft: drawDraft(); break;
        default: break;
    }
}

// ---- pictures (TECH_SPEC 8.2): a scene set up by name; the app captures --frames ---------------------------------
bool Game::setupPicture(const char* name) {
    std::snprintf(pictureScreen_, sizeof pictureScreen_, "%s", name);
    const int lv = args_.level > 0 ? args_.level : 1;
    auto runHeadless = [&](bool fire, float untilGoal) {
        Bot b;
        b.reset(kBotGreedy, 3);
        for (int t = 0; t < 60 * 300 && world_.result == Result::None; ++t) {
            world_.tick(fire ? b.act(world_) : Input{});
            if (untilGoal > 0 && world_.goalLeft() < untilGoal) break;
        }
    };
    coldStart_ = false;
    save_.reached = 600;
    if (!std::strcmp(name, "home")) {
        coldStart_ = true;
        enterLevel(lv, false);
        return true;
    }
    if (!std::strcmp(name, "levels") || !std::strcmp(name, "settings") || !std::strcmp(name, "armory") || !std::strcmp(name, "endless")) {
        enterLevel(lv, false);
        save_.metEnemy = save_.metUpgrade = save_.metMountain = ~u64(0);
        save_.endlessBest = 23;
        for (int i = 0; i < 14; ++i) save_.dailyDate[i] = 20261100 + 27 - i, save_.dailyBest[i] = 5 + (i * 7) % 13;
        for (int i = 0; i < 90; ++i) save_.stars[i] = u8(1 + i % 3);
        armorySel_ = args_.seed > 0 ? int(args_.seed) : 4;
        armoryTab_ = clampv(args_.recipe, 0, 2);
        if (name[0] == 'l') {
            levelsWorld_ = worldOfLevel(lv);
            setScreen(Screen::Levels);
        } else if (name[0] == 's') {
            setScreen(Screen::Settings);
        } else if (name[0] == 'a') {
            armoryShownKind_ = -1;
            setScreen(Screen::Armory);
        } else {
            setScreen(Screen::Endless);
        }
        return true;
    }
    if (!std::strcmp(name, "play") || !std::strcmp(name, "showcase") || !std::strcmp(name, "pause") || !std::strcmp(name, "fall") ||
        !std::strcmp(name, "card") || !std::strcmp(name, "quickfire") || !std::strcmp(name, "comets")) {
        enterLevel(lv, false);
        if (name[0] != 'c') {  // "card": a fresh save, so the first meetings show their cards
            save_.metEnemy = save_.metUpgrade = save_.metMountain = ~u64(0);
            save_.metGate = ~0u;
            save_.metPower = ~u64(0);
        }
        if (!std::strcmp(name, "showcase")) {
            static const u8 kBuild[] = {kUTwinLantern, kUCannon, kUTungsten, kUSentry, kUTesla, kURocket, kUGolem, kUKnights, kUDrones};
            for (u8 u : kBuild) world_.grant(u);
            world_.grant(kUTwinLantern), world_.grant(kUTwinLantern);  // TWIN LANTERN III: the arms on both sides
            world_.eventCount = 0;
            trayCount_ = 0;
            for (u8 u : kBuild)
                if (kUpgrades[u].family != kFamBlessing) trayOrder_[trayCount_++] = u;
        }
        if (!std::strcmp(name, "fall")) runHeadless(true, 0.05f);
        if (!std::strcmp(name, "comets")) world_.grantPower(kPwComets);  // every sixth shot a comet (OVERCHARGE's look)
        if (!std::strcmp(name, "quickfire")) {  // QUICKFIRE II just taken: its banner, its effect line, the stream's tint
            world_.grant(kUQuickfire);
            world_.grant(kUQuickfire);
            world_.eventCount = 0;
            trayOrder_[0] = kUQuickfire;
            trayCount_ = 1;
            pushBanner("+QUICKFIRE II", kGold, upgradeShort(kUQuickfire));
        }
        bot_.reset(kBotGreedy, 3);
        useBot_ = true;
        startPlaying();
        if (!std::strcmp(name, "pause")) {
            runHeadless(true, 0.6f);
            setScreen(Screen::Pause);
        }
        return true;
    }
    if (!std::strcmp(name, "win") || !std::strcmp(name, "lose")) {
        enterLevel(lv, false);
        startPlaying();
        runHeadless(name[0] == 'w', 0);
        finishLevel(world_.result == Result::Win);
        return true;
    }
    if (!std::strcmp(name, "draft") || !std::strcmp(name, "curse") || !std::strcmp(name, "runover")) {
        save_.run = EndlessRun{};
        save_.run.active = true;
        save_.run.seed = 11;
        save_.run.stage = name[0] == 'c' ? 10 : 3;
        save_.run.worlds = kWorlds - 1;
        save_.run.ranks[kUCannon] = 2;
        save_.run.ranks[kUSentry] = 1;
        save_.run.ranks[kUTesla] = 1;
        enterStage(false);
        if (name[0] == 'r') {
            runHeadless(false, 0);
            finishLevel(false);
        } else {
            runHeadless(true, 0);
            finishLevel(world_.result == Result::Win);
            setScreen(Screen::Draft);
        }
        return true;
    }
    return false;
}

// ---- the flow test: synthetic touches, found by label ------------------------------------------------------------
void Game::tap(float x, float y) {
    PointerEvent d{PtrType::Down, 77, x, y, 0, 0};
    pointer(d);
    flowTapPending_ = true;
    flowX_ = x;
    flowY_ = y;
}

void Game::flowStep() {
    if (flowTapPending_) {
        PointerEvent u{PtrType::Up, 77, flowX_, flowY_, 0, 0};
        pointer(u);
        flowTapPending_ = false;
        return;
    }
    ++flowWait_;
    auto check = [&](bool ok, const char* name) {
        ++flowChecks_;
        if (!ok) ++flowFailures_;
        G2_TAG("FLOW", "%s %s", ok ? "ok" : "FAIL", name);
    };
    auto tapLabel = [&](const char* label) {
        const UiControl* c = ui_.find(label);
        if (!c) return false;
        tap(c->r.cx(), c->r.cy());
        return true;
    };
    auto next = [&]() {
        ++flowStep_;
        flowWait_ = 0;
    };
    const float cx = layout_.cx(), cy = float(layout_.h) * 0.42f;
    switch (flowStep_) {
        case 1:
            if (savePath_[0]) {
                std::snprintf(savePath_ + std::strlen(savePath_) - std::strlen("save.txt"), 32, "flow_save.txt");
                std::remove(savePath_);
            }
            saveEnabled_ = savePath_[0] != 0;
            save_ = SaveData();
            applySettings();
            enterLevel(1, false);
            check(screen_ == Screen::Home && level_ == 1, "starts on HOME at level 1");
            bot_.reset(kBotGreedy, 1);
            useBot_ = true;
            tap(cx, cy);
            next();
            break;
        case 2:
            check(screen_ == Screen::Play, "a touch on HOME starts the level");
            next();
            break;
        case 3:
            if (screen_ == Screen::Win && resultTime_ > 2.6f) {
                check(true, "level 1 won by the greedy bot");
                check(stars_ >= 1 && save_.starsOf(1) >= 1, "the win keeps its stars");
                check(tapLabel("NEXT"), "the result shows NEXT");
                next();
            } else if (flowWait_ > 60 * 120) {
                check(false, "level 1 won by the greedy bot");
                next();
            }
            break;
        case 4:
            if (flowWait_ > 40) {
                check(screen_ == Screen::Play && level_ == 2, "NEXT goes straight into level 2");
                check(tapLabel("#PAUSE"), "the HUD has a pause button");
                next();
            }
            break;
        case 5:
            if (flowWait_ > 2) {
                check(screen_ == Screen::Pause, "pause opens PAUSE");
                check(tapLabel("RESTART"), "PAUSE shows RESTART");
                next();
            }
            break;
        case 6:
            if (flowWait_ > 40) {
                check(screen_ == Screen::Play && level_ == 2 && world_.tickCount < 40, "RESTART starts the level again");
                useBot_ = false;  // nobody pours: the enemy wins
                next();
            }
            break;
        case 7:
            if (screen_ == Screen::Lose && resultTime_ > 1.6f) {
                check(true, "a lantern that never fires loses");
                check(tapLabel("RETRY"), "LOSE shows RETRY");
                next();
            } else if (flowWait_ > 60 * 200) {
                check(false, "a lantern that never fires loses");
                next();
            }
            break;
        case 8:
            if (flowWait_ > 40) {
                check(screen_ == Screen::Play && level_ == 2, "RETRY plays the level again");
                check(tapLabel("#PAUSE"), "pause again");
                next();
            }
            break;
        case 9:
            if (flowWait_ > 2) {
                check(tapLabel("HOME"), "PAUSE shows HOME");
                next();
            }
            break;
        case 10:
            if (flowWait_ > 40) {
                check(screen_ == Screen::Home && level_ == 2, "PAUSE's HOME goes to HOME");
                check(tapLabel("#SETTINGS"), "HOME has a settings button");
                next();
            }
            break;
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16: {
            static const char* names[6] = {"SOUND", "MUSIC", "HAPTICS", "AUTO-FIRE", "REDUCE FLASHING", "DAMAGE NUMBERS"};
            bool* vals[6] = {&save_.sound, &save_.music, &save_.haptics, &save_.autoFire, &save_.reduceFlashing, &save_.damageNumbers};
            const int k = flowStep_ - 11;
            static bool before = false;
            const int offFor = k == 1 ? 64 : 4;
            if (flowWait_ == 2) {
                check(screen_ == Screen::Settings, "SETTINGS is open");
                before = *vals[k];
                check(tapLabel(names[k]), names[k]);
            } else if (flowWait_ == 2 + offFor) {
                check(*vals[k] != before, "a switch changes its setting");
                if (k == 0 && !save_.sound) {
                    const int pushed = mixer_.pushed();
                    feedback_.uiTap();
                    feedback_.star(0);
                    check(mixer_.pushed() == pushed, "SOUND off: no command reaches the mixer");
                }
                if (k == 1 && !save_.music && mixer_.mixCalls() > 0) check(mixer_.musicLevel() < 0.01f, "MUSIC off: the bed is silent within a second");
                tapLabel(names[k]);
            } else if (flowWait_ == 6 + offFor) {
                check(*vals[k] == before, "and changes it back");
                next();
            }
            break;
        }
        case 17: {
            static int before = 0;
            if (flowWait_ == 2) {
                before = save_.quality;
                check(tapLabel("#QUALITY"), "SETTINGS has QUALITY");
            } else if (flowWait_ == 6) {
                check(save_.quality == (before + 1) % 4 && graphicsReady_, "QUALITY steps and the renderer follows");
                for (int k = 0; k < 3; ++k) save_.quality = (save_.quality + 1) % 4;
                reloadGraphics();
                check(save_.quality == before, "QUALITY back to where it was");
                tapLabel("BACK");
                next();
            }
            break;
        }
        case 18:
            if (flowWait_ > 2) {
                check(screen_ == Screen::Home, "BACK returns to HOME");
                check(tapLabel("LEVELS"), "HOME shows LEVELS");
                next();
            }
            break;
        case 19:
            if (flowWait_ == 2) {
                check(screen_ == Screen::Levels, "LEVELS opens the level picker");
                check(tapLabel("NEXT"), "the picker turns to the next world");
            } else if (flowWait_ == 5) {
                check(levelsWorld_ == 1, "NEXT shows world 2");
                save_.reached = maxv(save_.reached, 62);
            } else if (flowWait_ == 8) {
                check(tapLabel("62"), "world 2 shows level 62");
                next();
            }
            break;
        case 20:
            if (flowWait_ > 40) {
                check(screen_ == Screen::Home && level_ == 62, "a level's button goes to its HOME");
                check(tapLabel("ARMORY"), "HOME shows ARMORY");
                next();
            }
            break;
        case 21:
            if (flowWait_ == 2) {
                check(screen_ == Screen::Armory, "ARMORY opens");
                check(tapLabel("ENEMIES"), "ARMORY has an ENEMIES tab");
            } else if (flowWait_ == 5) {
                check(armoryTab_ == 1, "the tab changes");
                check(tapLabel("#A3"), "a tile can be picked");
            } else if (flowWait_ == 8) {
                check(armorySel_ == 3, "the tile is picked");
                check(tapLabel("BACK"), "ARMORY shows BACK");
                next();
            }
            break;
        case 22:
            if (flowWait_ == 2) {
                check(screen_ == Screen::Home, "ARMORY's BACK returns to HOME");
                save_.reached = maxv(save_.reached, 11);
                check(tapLabel("ENDLESS"), "HOME shows ENDLESS");
            } else if (flowWait_ == 5) {
                check(screen_ == Screen::Endless, "ENDLESS opens after level 10");
                check(tapLabel("START ENDLESS"), "ENDLESS shows START");
                bot_.reset(kBotGreedy, 5);
                useBot_ = true;
                next();
            }
            break;
        case 23:
            if (screen_ == Screen::Draft && screenTime_ > 0.5f) {
                check(endless_ && offerCount_ == 3, "stage 1 cleared: the draft offers three upgrades");
                flowProduced_ = offers_[0];
                check(tapLabel("#CARD0"), "a draft card can be taken");
                next();
            } else if (screen_ == Screen::Lose || flowWait_ > 60 * 200) {
                check(false, "stage 1 cleared: the draft offers three upgrades");
                next();
            }
            break;
        case 24:
            if (flowWait_ > 40) {
                check(endless_ && screen_ == Screen::Play && world_.def.stage == 2, "the draft goes on to stage 2");
                check(world_.rank(int(flowProduced_)) >= 1, "the drafted upgrade is on the lantern");
                {  // a run whose reached worlds' upgrades are all at V still has cards (ENDLESS froze on an empty draft)
                    const EndlessRun keep = save_.run;
                    save_.run.worlds = 0;
                    for (int u = 1; u < kUCount; ++u)
                        if (kUpgrades[u].world <= 1) save_.run.ranks[u] = 5;
                    const bool curse = curseDraft_;
                    curseDraft_ = false;
                    makeDraft();
                    check(offerCount_ == 3, "a run with its upgrades at V still has three cards to draft");
                    curseDraft_ = curse;
                    save_.run = keep;
                }
                check(tapLabel("#PAUSE"), "a stage can pause");
                next();
            }
            break;
        case 25:
            if (flowWait_ > 2) {
                check(tapLabel("HOME"), "the stage's PAUSE shows HOME");
                next();
            }
            break;
        case 26:
            if (flowWait_ > 40) {
                check(screen_ == Screen::Home && !endless_, "HOME leaves the run");
                SaveData again;
                const bool loaded = savePath_[0] && loadSave(savePath_, again);
                check(loaded && again.run.active && again.run.stage == 2, "the save keeps the run at stage 2");
                check(loaded && again.starsOf(1) >= 1 && again.reached >= 2, "the save keeps the stars and the level");
                next();
            }
            break;
        case 27:
            G2_TAG("FLOW", "done: %d checks, %d failed", flowChecks_, flowFailures_);
            if (savePath_[0]) std::remove(savePath_);
            quit_ = true;
            exitCode_ = flowFailures_ ? 6 : 0;
            next();
            break;
        default: break;
    }
}

}  // namespace g2
