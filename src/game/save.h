#pragma once
// The save (TECH_SPEC 8): save.txt in the preferences path, key=value lines, written atomically (tmp + rename). A
// missing or damaged file means defaults and never stops the game.

#include "core/types.h"
#include "sim/content.h"

namespace g2 {

// An ENDLESS or DAILY run in progress, kept at the start of every stage (GD 13: quit and resume mid-run).
struct EndlessRun {
    bool active = false;
    bool daily = false;
    u32 seed = 1;
    int stage = 1;
    int core = 10;
    int worlds = 0;               // the furthest world the campaign has reached (0-9) when the run began
    u8 ranks[sim::kUCount] = {};  // the build
    u8 curses[8] = {};            // how many times each curse was taken
    long long damage = 0;
    long long peakTide = 0;
};

struct SaveData {
    int version = 2;
    int level = 1;    // the level HOME shows
    int reached = 1;  // the furthest level open
    u8 stars[sim::kCampaignLevels] = {};  // bits 0-1 the best stars, bit 2 the crown (a win with every pip)
    bool sound = true, music = true, haptics = true, autoFire = false, reduceFlashing = false, damageNumbers = true;
    int quality = 0;   // 0 AUTO, 1 LOW, 2 MEDIUM, 3 HIGH
    bool refresh60 = false;  // the one-way 60 Hz fallback (TECH_SPEC 5.10)
    u32 hints = 0;     // bit per hint shown
    // First meetings (GD 14.4): a card the first time, the Armory's entries after.
    u64 metEnemy = 0, metUpgrade = 0, metMountain = 0;
    u32 metGate = 0;
    u64 metPower = 0;  // power-ups met (their cards shown)
    // ENDLESS TIDE and DAILY TIDE (GD 13).
    int endlessBest = 0;
    long long endlessBestDamage = 0;
    u8 endlessBestBuild[sim::kUCount] = {};
    int dailyDate[14] = {}, dailyBest[14] = {};  // the last 14 days played, newest first (date as YYYYMMDD)
    EndlessRun run;

    int totalStars() const;
    int crowns() const;
    int starsOf(int level) const { return level >= 1 && level <= sim::kCampaignLevels ? stars[level - 1] & 3 : 0; }
    bool crownOf(int level) const { return level >= 1 && level <= sim::kCampaignLevels && (stars[level - 1] & 4); }
    bool met(int kind, int id) const;  // kind: 1 enemy, 2 upgrade, 3 mountain, 4 gate kind, 5 power-up
    void meet(int kind, int id);
    void recordDaily(int date, int stage);
    int dailyBestOn(int date) const;
};

bool loadSave(const char* path, SaveData& out);  // false (and defaults) if missing or damaged
bool writeSave(const char* path, const SaveData& s);

}  // namespace g2
