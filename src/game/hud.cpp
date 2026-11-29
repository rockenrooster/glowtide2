#include "game/hud.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "sim/level.h"

namespace g2 {

void formatThousands(long long v, char* buf, int n) {
    char tmp[32];
    std::snprintf(tmp, sizeof tmp, "%lld", v < 0 ? 0LL : v);
    const int len = int(std::strlen(tmp));
    int o = 0;
    for (int i = 0; i < len && o < n - 1; ++i) {
        buf[o++] = tmp[i];
        const int rest = len - 1 - i;
        if (rest > 0 && rest % 3 == 0 && o < n - 1) buf[o++] = ',';
    }
    buf[o] = 0;
}

void formatShortNum(long long v, char* buf, int n) {
    const double a = double(v < 0 ? -v : v);
    const char* sign = v < 0 ? "-" : "";
    if (a < 10000) std::snprintf(buf, size_t(n), "%s%lld", sign, (long long)a);
    else if (a < 1e6) std::snprintf(buf, size_t(n), "%s%.1fK", sign, a / 1e3);
    else if (a < 1e9) std::snprintf(buf, size_t(n), "%s%.1fM", sign, a / 1e6);
    else if (a < 1e12) std::snprintf(buf, size_t(n), "%s%.1fB", sign, a / 1e9);
    else if (a < 1e15) std::snprintf(buf, size_t(n), "%s%.1fT", sign, a / 1e12);
    else std::snprintf(buf, size_t(n), "%s%.1fQ", sign, a / 1e15);
}

void fontSafe(const char* in, char* out, int n) {
    int o = 0;
    for (const char* s = in; *s && o < n - 1;) {
        const unsigned char c = static_cast<unsigned char>(*s);
        if (c >= 0x80) {  // keep the signs the font has (× ÷ ² ³ π √); drop other multi-byte characters
            const unsigned char c1 = static_cast<unsigned char>(s[1]);
            const bool two = (c == 0xC3 && (c1 == 0x97 || c1 == 0xB7)) || (c == 0xC2 && (c1 == 0xB2 || c1 == 0xB3)) || (c == 0xCF && c1 == 0x80);
            const bool root = c == 0xE2 && c1 == 0x88 && static_cast<unsigned char>(s[2]) == 0x9A;
            if (two && o < n - 2) out[o++] = s[0], out[o++] = s[1];
            if (root && o < n - 3) out[o++] = s[0], out[o++] = s[1], out[o++] = s[2];
            ++s;
            while ((static_cast<unsigned char>(*s) & 0xC0) == 0x80) ++s;
            continue;
        }
        char ch = char(c);
        if (ch >= 'a' && ch <= 'z') ch = char(ch - 'a' + 'A');
        if (ch == ';') ch = ',';
        if (ch == '"') ch = '\'';
        const bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || std::strchr(" .,:!?'-+%/()", ch);
        if (ok) out[o++] = ch;
        ++s;
    }
    out[o] = 0;
}

int wrapLines(const char* text, float size, float width, char lines[][64], int maxLines) {
    int count = 0;
    char cur[64] = "";
    const char* s = text;
    while (*s && count < maxLines) {
        while (*s == ' ') ++s;
        if (!*s) break;
        const char* e = s;
        while (*e && *e != ' ') ++e;
        char word[64];
        const int wl = int(minv<long long>(62, e - s));
        std::memcpy(word, s, size_t(wl));
        word[wl] = 0;
        char trial[128];
        std::snprintf(trial, sizeof trial, cur[0] ? "%s %s" : "%s%s", cur, word);
        if (cur[0] && UiBatch::textWidth(trial, size) > width) {
            std::snprintf(lines[count++], 64, "%s", cur);
            std::snprintf(cur, sizeof cur, "%s", word);
        } else {
            std::snprintf(cur, sizeof cur, "%s", trial);
        }
        s = e;
    }
    if (cur[0] && count < maxLines) std::snprintf(lines[count++], 64, "%s", cur);
    return count;
}

u32 familyColor(int family) {
    switch (family) {
        case sim::kFamLantern: return 0xFFD25A;
        case sim::kFamBarrel: return 0xFF8A3C;
        case sim::kFamTower: return 0x5AE8FF;
        case sim::kFamAlly: return 0x7CFF7A;
        case sim::kFamCharm: return 0xFF6AD8;
        case sim::kFamGatecraft: return 0xB98CFF;
        case sim::kFamPower: return 0xFF5050;
        default: return 0xFFF4D8;  // blessings
    }
}

void drawUpgradeIcon(UiBatch& ui, int u, float cx, float cy, float s, float alpha) {
    if (u <= 0 || u >= sim::kUCount) return;
    const int fam = sim::kUpgrades[u].family;
    const Rgba c = rgba(familyColor(fam), u8(255 * alpha));
    const Rgba ink = rgba(kInk, u8(255 * alpha));
    const float k = s;  // the icon spans about -0.5..0.5 of s
    auto box = [&](float u0, float v0, float u1, float v1, float r = 0.04f) {
        ui.rect(cx + (u0 + u1) * 0.5f * k, cy - (v0 + v1) * 0.5f * k, (u1 - u0) * k, (v1 - v0) * k, r * k, c);
    };
    auto bar = [&](float ua, float va, float ub, float vb, float th) {
        const float du = ub - ua, dv = vb - va;
        ui.rectRotated(cx + (ua + ub) * 0.5f * k, cy - (va + vb) * 0.5f * k, std::sqrt(du * du + dv * dv) * k, th * k, th * 0.5f * k,
                       -std::atan2(dv, du), c);
    };
    switch (fam) {
        case sim::kFamLantern:  // a lantern: a cap, a glowing body, a foot
            box(-0.12f, 0.2f, 0.12f, 0.3f);
            box(-0.2f, -0.2f, 0.2f, 0.18f, 0.08f);
            ui.rect(cx, cy, 0.18f * k, 0.18f * k, 0.09f * k, ink);
            box(-0.26f, -0.32f, 0.26f, -0.22f);
            break;
        case sim::kFamBarrel:  // a barrel aimed up the lane on its round mount
            bar(-0.18f, -0.18f, 0.24f, 0.24f, 0.2f);
            ui.rect(cx - 0.14f * k, cy + 0.16f * k, 0.3f * k, 0.3f * k, 0.15f * k, c);
            break;
        case sim::kFamTower:  // a tower: a shaft, a wide head, a light
            box(-0.1f, -0.32f, 0.1f, 0.12f);
            box(-0.26f, 0.08f, 0.26f, 0.22f);
            ui.rect(cx, cy - 0.3f * k, 0.16f * k, 0.16f * k, 0.08f * k, c);
            break;
        case sim::kFamAlly:  // a figure
            ui.rect(cx, cy - 0.2f * k, 0.22f * k, 0.22f * k, 0.11f * k, c);
            box(-0.2f, -0.34f, 0.2f, 0.06f, 0.12f);
            break;
        case sim::kFamCharm:  // a gem
            ui.rectRotated(cx, cy, 0.42f * k, 0.42f * k, 0.04f * k, 0.785398f, c);
            ui.rectRotated(cx, cy, 0.16f * k, 0.16f * k, 0.02f * k, 0.785398f, ink);
            break;
        case sim::kFamGatecraft:  // a gate: two posts, a lintel
            box(-0.28f, -0.3f, -0.16f, 0.22f);
            box(0.16f, -0.3f, 0.28f, 0.22f);
            box(-0.32f, 0.18f, 0.32f, 0.3f);
            break;
        case sim::kFamPower:  // a bolt
            bar(0.12f, 0.32f, -0.08f, 0.0f, 0.12f);
            bar(-0.1f, 0.02f, 0.1f, 0.02f, 0.12f);
            bar(0.08f, 0.02f, -0.12f, -0.32f, 0.12f);
            break;
        default:  // a blessing: a halo over a light
            ui.rect(cx, cy, 0.56f * k, 0.56f * k, 0.28f * k, Rgba{0, 0, 0, 0}, c, 0.09f * k);
            ui.rect(cx, cy, 0.18f * k, 0.18f * k, 0.09f * k, c);
            break;
    }
}

Rect hudPauseRect(const Layout& L) {
    const float s = L.px(48);
    return {L.right() - L.px(12) - s, L.top() + L.px(8), s, s};
}

Rect hudPulseRect(const Layout& L) {
    const float s = L.px(66);
    return {L.left() + L.px(14), L.bottom() - L.px(118) - s, s, s};
}

Rect hudChargeRect(const Layout& L) {
    const Rect p = hudPulseRect(L);
    return {p.x, p.y - L.px(14) - p.h, p.w, p.h};
}

Rect hudTrayChip(const Layout& L, int i) {
    // Three a row from the right, rows stacking upward over the gesture inset.
    const float s = L.px(46), gap = L.px(6);
    const float x = L.right() - L.px(12) - s - float(i % 3) * (s + gap);
    const float y = L.bottom() - L.px(30) - s - float(i / 3) * (s + gap + L.px(8));
    return {x, y, s, s};
}

Rect hudTideRect(const Layout& L, long long tide) {
    char buf[32];
    formatShortNum(tide, buf, sizeof buf);
    const float tw = UiBatch::textWidth(buf, L.px(24)) + L.px(62), h = L.px(48);
    const float ty = L.bottom() - L.px(30) - h;
    return {L.left() + L.px(12), ty, tw, h};
}

void drawHud(UiBatch& ui, const Layout& L, const HudState& s) {
    const float op = s.opacity;
    const Rgba ink = rgba(kInk, u8(205 * op));
    const Rgba edge = rgba(kWhite, u8(46 * op));
    const Rgba white = rgba(kWhite, u8(255 * op));
    const Rgba inkStroke = rgba(kInk, u8(255 * op));
    const float top = L.top() + L.px(8);
    const float rowH = L.px(48);
    char buf[48];
    // Row 1: the level chip, the mountain's big number, the pause button (drawn by the game as a control).
    const float textSize = L.px(19);
    const float chipW = UiBatch::textWidth(s.title, textSize) + L.px(30);
    const float chipX = L.left() + L.px(12);
    ui.rect(chipX + chipW * 0.5f, top + rowH * 0.5f, chipW, L.px(40), L.px(20), ink, edge, L.px(1));
    ui.text(s.title, chipX + chipW * 0.5f, top + rowH * 0.5f, textSize, white, inkStroke, 0, Align::Center);
    const Rect pr = hudPauseRect(L);
    if (s.goalNumber >= 0) {
        formatShortNum(s.goalNumber, buf, sizeof buf);
        const float x = (chipX + chipW + pr.x) * 0.5f;
        ui.text(buf, x, top + rowH * 0.5f, L.px(30), rgba(0xFFE6F4, u8(255 * op)), rgba(0x3A0A28, u8(255 * op)), L.px(4), Align::Center);
    }
    // Row 2: the goal bar across the top, its notches.
    const float bx0 = L.left() + L.px(14), bx1 = L.right() - L.px(14);
    const float bh = L.px(12), by = top + rowH + L.px(12);
    auto bar = [&](float x0, float x1, float frac, u32 fill, u32 shine) {
        ui.rect((x0 + x1) * 0.5f, by, x1 - x0, bh, bh * 0.5f, ink, edge, L.px(1));
        const float inner = (x1 - x0 - L.px(4)) * clampv(frac, 0.0f, 1.0f);
        if (inner > L.px(2)) {
            ui.rect(x0 + L.px(2) + inner * 0.5f, by, inner, bh - L.px(4), (bh - L.px(4)) * 0.5f, rgba(fill, u8(255 * op)));
            ui.rect(x0 + L.px(2) + inner * 0.5f, by - L.px(1.5f), maxv(0.0f, inner - L.px(4)), L.px(2.5f), L.px(1.2f), rgba(shine, u8(200 * op)));
        }
    };
    if (s.goal2 >= 0) {
        const float mid = (bx0 + bx1) * 0.5f;
        bar(bx0, mid - L.px(4), s.goal, kRose, 0xFFAAE8);
        bar(mid + L.px(4), bx1, s.goal2, kRose, 0xFFAAE8);
    } else {
        const bool night = s.kind == sim::kHoldout, festival = s.kind == sim::kFestival, gauntlet = s.kind == sim::kGauntlet;
        bar(bx0, bx1, s.goal, night ? 0xFFB45A : festival ? kGold : gauntlet ? 0xC080FF : kRose,
            night ? 0xFFE2A8 : festival ? 0xFFE9B0 : gauntlet ? 0xE0C8FF : 0xFFAAE8);
        for (float f : s.notch) {
            if (f <= 0 || f >= 1) continue;
            const float x = bx0 + L.px(2) + (bx1 - bx0 - L.px(4)) * f;
            ui.rect(x, by, L.px(3), bh + L.px(6), L.px(1.5f), rgba(kWhite, u8(220 * op)), rgba(kInk, u8(200 * op)), L.px(1));
        }
    }
    // Row 3: the core's pips (centre) and the wave chip (right).
    const float py = by + L.px(20);
    const float pip = L.px(9), gap = L.px(5);
    const int cm = clampv(s.coreMax, 1, 12);
    const float pw = float(cm) * pip + float(cm - 1) * gap;
    for (int k = 0; k < cm; ++k) {
        const float x = L.cx() - pw * 0.5f + pip * 0.5f + float(k) * (pip + gap);
        const bool full = k < s.core;
        const float flash = (k == s.core && s.coreFlash > 0) ? s.coreFlash : 0.0f;
        ui.rectRotated(x, py, pip * (1.0f + flash * 0.6f), pip * (1.0f + flash * 0.6f), L.px(1.5f), 0.785398f,
                       full ? rgba(0x8CF8FF, u8(255 * op)) : rgba(flash > 0 ? 0xFF4060 : kInk, u8((flash > 0 ? 255 * flash : 170) * op)));
    }
    if (s.waveCount > 0) {
        std::snprintf(buf, sizeof buf, "WAVE %d/%d", minv(s.waveNow, s.waveCount), s.waveCount);
        const float w = UiBatch::textWidth(buf, L.px(15)) + L.px(20);
        ui.rect(bx1 - w * 0.5f, py, w, L.px(26), L.px(13), ink, edge, L.px(1));
        ui.text(buf, bx1 - w * 0.5f, py, L.px(15), white, inkStroke, 0, Align::Center);
    }
    // The tide counter, bottom left.
    formatShortNum(s.tide, buf, sizeof buf);
    const float punch = 1.0f + 0.3f * s.tidePunch;
    const Rect tr = hudTideRect(L, s.tide);
    const float ts = L.px(24) * punch;
    ui.rect(tr.cx(), tr.cy(), tr.w, tr.h * punch, tr.h * 0.5f * punch, ink, rgba(kGold, u8(150 * op)), L.px(1.5f));
    ui.star(tr.x + L.px(26), tr.cy(), L.px(11) * punch, rgba(kGold, u8(255 * op)));
    ui.text(buf, tr.x + L.px(44), tr.cy(), ts, white, inkStroke, 0, Align::Left);
    // The upgrade tray: a chip an upgrade held, its icon and its rank as pips.
    for (int i = 0; i < s.trayCount && i < HudState::kTray; ++i) {
        const Rect r = hudTrayChip(L, i);
        const float p = 1.0f + 0.25f * s.trayPunch[i];
        const u32 fc = familyColor(sim::kUpgrades[s.trayU[i]].family);
        ui.rect(r.cx(), r.cy(), r.w * p, r.h * p, L.px(12) * p, ink, rgba(fc, u8(200 * op)), L.px(1.5f));
        drawUpgradeIcon(ui, s.trayU[i], r.cx(), r.cy() - L.px(3), L.px(30) * p, op);
        const int rk = clampv(int(s.trayRank[i]), 1, 5);
        for (int k = 0; k < rk; ++k)
            ui.rect(r.cx() + (float(k) - float(rk - 1) * 0.5f) * L.px(7), r.y + r.h - L.px(5), L.px(5), L.px(5), L.px(2.5f), rgba(fc, u8(255 * op)));
    }
    // Icons on their way from a crystal to the tray.
    for (const HudState::Fly& f : s.fly) {
        if (f.t >= 1.0f || !f.u) continue;
        int slot = 0;
        for (int i = 0; i < s.trayCount; ++i)
            if (s.trayU[i] == f.u) slot = i;
        const Rect r = hudTrayChip(L, slot);
        const float e = f.t * f.t * (3.0f - 2.0f * f.t);
        const float x = f.x0 + (r.cx() - f.x0) * e, y = f.y0 + (r.cy() - f.y0) * e - L.px(70) * 4.0f * f.t * (1.0f - f.t);
        drawUpgradeIcon(ui, f.u, x, y, L.px(52 - 22 * e), op);
    }
    // The banner: one at a time.
    if (s.bannerTime > 0 && s.banner[0]) {
        const float life = maxv(0.5f, s.bannerLife);
        const float a = minv(1.0f, s.bannerTime / 0.25f) * minv(1.0f, (life - s.bannerTime) / 0.12f + 0.2f);
        const float size = L.px(34) * (1.0f + 0.15f * maxv(0.0f, s.bannerTime - (life - 0.2f)) / 0.2f);
        const u8 al = u8(255 * clampv(a, 0.0f, 1.0f) * op);
        const float y = float(L.h) * 0.34f;
        ui.text(s.banner, L.cx(), y, size, rgba(s.bannerColor, al), rgba(0x2A1004, al), maxv(3.0f, size * 0.1f), Align::Center);
        if (s.bannerSub[0]) {  // what it does, under it
            const float sub = L.px(22);
            ui.text(s.bannerSub, L.cx(), y + size * 0.62f + sub * 0.7f, sub, rgba(0xFFF4DC, al), rgba(0x2A1004, al), maxv(2.0f, sub * 0.12f),
                    Align::Center);
        }
    }
}

float hudTipY(const Layout& L) { return L.top() + L.px(100); }

void drawCard(UiBatch& ui, const Layout& L, const char* header, const char* name, const char* line, u32 accent, float t, float life) {
    // A slim banner in the tip strip under the HUD's top rows (the owner, 2026-11-28: the tips were "a little too
    // intrusive ... put them at the very top of the screen"): down from under the bars over 0.25 s, held, then up and
    // away over the last 0.3 s. Header and name on one line, the line under them.
    const float in = minv(1.0f, t / 0.25f);
    const float out = clampv((life - t) / 0.3f, 0.0f, 1.0f);
    const float e = (1.0f - (1.0f - in) * (1.0f - in)) * out;
    const float w = L.right() - L.left() - L.px(24), h = L.px(58);
    const float cx = (L.left() + L.right()) * 0.5f;
    const float cy = hudTipY(L) + h * 0.5f - (1.0f - e) * L.px(16);
    const u8 a = u8(255 * e);
    ui.rect(cx, cy, w, h, L.px(14), rgba(kInk, u8(225 * e)), rgba(accent, a), L.px(1.5f), L.px(6));
    const float tx = cx - w * 0.5f + L.px(14);
    const float hw = UiBatch::textWidth(header, L.px(12));
    ui.text(header, tx, cy - L.px(13), L.px(12), rgba(accent, a), rgba(kInk, 0), 0, Align::Left);
    ui.text(name, tx + hw + L.px(10), cy - L.px(13), L.px(17), rgba(kWhite, a), rgba(kInk, a), L.px(2), Align::Left);
    char lines[2][64];
    const int n = wrapLines(line, L.px(12), w - L.px(28), lines, 2);
    for (int i = 0; i < n; ++i) ui.text(lines[i], tx, cy + L.px(8) + float(i) * L.px(13), L.px(12), rgba(0xD8D8F0, a), rgba(kInk, 0), 0, Align::Left);
}

}  // namespace g2
