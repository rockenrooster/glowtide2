#include "game/save.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace g2 {

int SaveData::totalStars() const {
    int t = 0;
    for (u8 s : stars) t += s & 3;
    return t;
}

int SaveData::crowns() const {
    int t = 0;
    for (u8 s : stars) t += (s & 4) ? 1 : 0;
    return t;
}

bool SaveData::met(int kind, int id) const {
    if (id < 0 || id >= 64) return false;
    switch (kind) {
        case 1: return (metEnemy >> id) & 1u;
        case 2: return (metUpgrade >> id) & 1u;
        case 3: return (metMountain >> id) & 1u;
        case 4: return id < 32 && ((metGate >> id) & 1u);
        case 5: return (metPower >> id) & 1u;
        default: return false;
    }
}

void SaveData::meet(int kind, int id) {
    if (id < 0 || id >= 64) return;
    switch (kind) {
        case 1: metEnemy |= u64(1) << id; break;
        case 2: metUpgrade |= u64(1) << id; break;
        case 3: metMountain |= u64(1) << id; break;
        case 4: if (id < 32) metGate |= 1u << id; break;
        case 5: metPower |= u64(1) << id; break;
        default: break;
    }
}

void SaveData::recordDaily(int date, int stage) {
    for (int i = 0; i < 14; ++i)
        if (dailyDate[i] == date) {
            if (stage > dailyBest[i]) dailyBest[i] = stage;
            return;
        }
    for (int i = 13; i > 0; --i) dailyDate[i] = dailyDate[i - 1], dailyBest[i] = dailyBest[i - 1];
    dailyDate[0] = date;
    dailyBest[0] = stage;
}

int SaveData::dailyBestOn(int date) const {
    for (int i = 0; i < 14; ++i)
        if (dailyDate[i] == date) return dailyBest[i];
    return 0;
}

namespace {

// A row of small numbers as digits (ranks, stars): '0' + value.
void digits(char* out, size_t cap, const u8* v, int n) {
    int last = 0;
    for (int i = 0; i < n; ++i)
        if (v[i]) last = i + 1;
    int o = 0;
    for (int i = 0; i < last && size_t(o + 1) < cap; ++i) out[o++] = char('0' + (v[i] > 9 ? 9 : v[i]));
    out[o] = 0;
}

bool undigits(const char* s, u8* v, int n, int maxV) {
    for (int i = 0; s[i]; ++i) {
        if (s[i] < '0' || s[i] - '0' > maxV) return false;
        if (i < n) v[i] = u8(s[i] - '0');
    }
    return true;
}

}  // namespace

bool loadSave(const char* path, SaveData& out) {
    out = SaveData();
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    char line[1400];
    bool ok = true;
    SaveData s;
    while (std::fgets(line, sizeof line, f)) {
        char* eq = std::strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char* v = eq + 1;
        v[std::strcspn(v, "\r\n")] = 0;
        const char* k = line;
        auto num = [&](long lo, long hi, int& dst) {
            char* end = nullptr;
            const long n = std::strtol(v, &end, 10);
            if (end == v || n < lo || n > hi) ok = false;
            else dst = int(n);
        };
        auto big = [&](long long& dst) {
            char* end = nullptr;
            const long long n = std::strtoll(v, &end, 10);
            if (end == v || n < 0) ok = false;
            else dst = n;
        };
        auto hex = [&](u64& dst) {
            char* end = nullptr;
            dst = std::strtoull(v, &end, 16);
            if (end == v) ok = false;
        };
        auto flag = [&](bool& dst) {
            if (!std::strcmp(v, "1")) dst = true;
            else if (!std::strcmp(v, "0")) dst = false;
            else ok = false;
        };
        if (!std::strcmp(k, "version")) num(1, 1000, s.version);
        else if (!std::strcmp(k, "level")) num(1, 100000, s.level);
        else if (!std::strcmp(k, "reached")) num(1, 100000, s.reached);
        else if (!std::strcmp(k, "stars")) ok = ok && undigits(v, s.stars, sim::kCampaignLevels, 7);
        else if (!std::strcmp(k, "sound")) flag(s.sound);
        else if (!std::strcmp(k, "music")) flag(s.music);
        else if (!std::strcmp(k, "haptics")) flag(s.haptics);
        else if (!std::strcmp(k, "autofire")) flag(s.autoFire);
        else if (!std::strcmp(k, "reduce_flashing")) flag(s.reduceFlashing);
        else if (!std::strcmp(k, "damage_numbers")) flag(s.damageNumbers);
        else if (!std::strcmp(k, "quality")) num(0, 3, s.quality);
        else if (!std::strcmp(k, "refresh60")) flag(s.refresh60);
        else if (!std::strcmp(k, "hints")) {
            char* end = nullptr;
            s.hints = u32(std::strtoul(v, &end, 10));
            if (end == v) ok = false;
        } else if (!std::strcmp(k, "met_enemy")) hex(s.metEnemy);
        else if (!std::strcmp(k, "met_upgrade")) hex(s.metUpgrade);
        else if (!std::strcmp(k, "met_mountain")) hex(s.metMountain);
        else if (!std::strcmp(k, "met_gate")) {
            u64 g = 0;
            hex(g);
            s.metGate = u32(g);
        } else if (!std::strcmp(k, "met_power")) hex(s.metPower);
        else if (!std::strcmp(k, "endless_best")) num(0, 1000000, s.endlessBest);
        else if (!std::strcmp(k, "endless_damage")) big(s.endlessBestDamage);
        else if (!std::strcmp(k, "endless_build")) ok = ok && undigits(v, s.endlessBestBuild, sim::kUCount, 5);
        else if (!std::strncmp(k, "daily", 5) && k[5] >= '0' && k[5] <= '9') {
            const int i = std::atoi(k + 5);
            int date = 0, best = 0;
            if (i < 0 || i >= 14 || std::sscanf(v, "%d,%d", &date, &best) != 2) ok = false;
            else s.dailyDate[i] = date, s.dailyBest[i] = best;
        } else if (!std::strcmp(k, "run")) {
            int active = 0, daily = 0, stage = 1, core = 10, worlds = 0;
            unsigned seed = 1;
            long long dmg = 0, peak = 0;
            char ranks[96] = "", curses[16] = "";
            if (std::sscanf(v, "%d,%d,%u,%d,%d,%d,%lld,%lld,%95[0-9],%15[0-9]", &active, &daily, &seed, &stage, &core, &worlds, &dmg, &peak,
                            ranks, curses) < 8) {
                ok = false;
            } else {
                s.run.active = active != 0;
                s.run.daily = daily != 0;
                s.run.seed = seed;
                s.run.stage = stage < 1 ? 1 : stage;
                s.run.core = core;
                s.run.worlds = worlds;
                s.run.damage = dmg;
                s.run.peakTide = peak;
                ok = ok && undigits(ranks, s.run.ranks, sim::kUCount, 5) && undigits(curses, s.run.curses, 8, 9);
            }
        }
    }
    std::fclose(f);
    if (!ok) return false;
    if (s.reached < s.level) s.reached = s.level;
    out = s;
    return true;
}

bool writeSave(const char* path, const SaveData& s) {
    char tmp[600];
    std::snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE* f = std::fopen(tmp, "wb");
    if (!f) return false;
    char stars[sim::kCampaignLevels + 1], build[sim::kUCount + 1], ranks[sim::kUCount + 1], curses[9];
    digits(stars, sizeof stars, s.stars, sim::kCampaignLevels);
    digits(build, sizeof build, s.endlessBestBuild, sim::kUCount);
    digits(ranks, sizeof ranks, s.run.ranks, sim::kUCount);
    digits(curses, sizeof curses, s.run.curses, 8);
    std::fprintf(f,
                 "version=%d\nlevel=%d\nreached=%d\nstars=%s\nsound=%d\nmusic=%d\nhaptics=%d\nautofire=%d\nreduce_flashing=%d\n"
                 "damage_numbers=%d\nquality=%d\nrefresh60=%d\nhints=%u\nmet_enemy=%llx\nmet_upgrade=%llx\nmet_mountain=%llx\nmet_gate=%x\n"
                 "met_power=%llx\nendless_best=%d\nendless_damage=%lld\nendless_build=%s\n",
                 s.version, s.level, s.reached, stars, s.sound, s.music, s.haptics, s.autoFire, s.reduceFlashing, s.damageNumbers,
                 s.quality, s.refresh60, s.hints, (unsigned long long)s.metEnemy, (unsigned long long)s.metUpgrade,
                 (unsigned long long)s.metMountain, s.metGate, (unsigned long long)s.metPower, s.endlessBest, s.endlessBestDamage, build);
    for (int i = 0; i < 14; ++i)
        if (s.dailyDate[i]) std::fprintf(f, "daily%d=%d,%d\n", i, s.dailyDate[i], s.dailyBest[i]);
    // Empty digit rows are written as "0" so the reader's pattern always has something to match.
    std::fprintf(f, "run=%d,%d,%u,%d,%d,%d,%lld,%lld,%s,%s\n", s.run.active, s.run.daily, s.run.seed, s.run.stage, s.run.core,
                 s.run.worlds, s.run.damage, s.run.peakTide, ranks[0] ? ranks : "0", curses[0] ? curses : "0");
    const bool ok = std::fflush(f) == 0;
    std::fclose(f);
    if (!ok) return false;
#ifdef _WIN32
    std::remove(path);  // rename does not replace on Windows; on Android it does, atomically
#endif
    return std::rename(tmp, path) == 0;
}

}  // namespace g2
