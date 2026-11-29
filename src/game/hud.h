#pragma once
// The HUD and the screens' shared drawing (GAME_DESIGN 14, 15): dp units inside the safe area.

#include "game/input.h"
#include "gfx/text.h"

namespace g2 {

struct Layout {
    int w = 1, h = 1;
    float dp = 1;
    SafeArea safe;
    float px(float dpv) const { return dpv * dp; }
    float top() const { return safe.top; }
    float bottom() const { return float(h) - safe.bottom; }
    float left() const { return safe.left; }
    float right() const { return float(w) - safe.right; }
    float cx() const { return (left() + right()) * 0.5f; }
};

// Ink panels, white text, the accent colours.
constexpr u32 kInk = 0x0E0E2C;
constexpr u32 kWhite = 0xFFFFFF;
constexpr u32 kGold = 0xFFC654;
constexpr u32 kRose = 0xFF60D6;
constexpr u32 kAqua = 0x60F0FF;
constexpr u32 kMuted = 0xA0A0C8;

struct Rect {
    float x, y, w, h;  // pixels, top-left
    bool contains(float px, float py) const { return px >= x && px <= x + w && py >= y && py <= y + h; }
    float cx() const { return x + w * 0.5f; }
    float cy() const { return y + h * 0.5f; }
};

struct HudState {
    char title[24] = "";       // LEVEL 37, STAGE 12
    u8 kind = 0;               // the level's kind (sim::LevelKind)
    float goal = 1;            // the goal bar: the mountain's share left; a holdout's night left; a gauntlet's waves left
    float goal2 = -1;          // a twin's second summit (-1: none)
    long long goalNumber = -1; // the big number over the bar (the mountain's health; -1: none)
    float notch[4] = {};       // marks on the bar (thresholds, a Titan's phases); 0 = none
    int waveNow = 0, waveCount = 0;
    int core = 10, coreMax = 10;
    float coreFlash = 0;
    long long tide = 0;
    float tidePunch = 0;
    char banner[40] = "";
    char bannerSub[40] = "";  // its second line (an upgrade's effect), or empty
    float bannerTime = 0;     // seconds left
    float bannerLife = 1.1f;  // of how many
    u32 bannerColor = kGold;
    static constexpr int kTray = 12;
    int trayCount = 0;
    u8 trayU[kTray] = {}, trayRank[kTray] = {};
    float trayPunch[kTray] = {};
    struct Fly {  // an upgrade's icon flying from its crystal to the tray (0.45 s)
        u8 u = 0;
        float x0 = 0, y0 = 0, t = 1;
    };
    Fly fly[4];
    bool pausePressed = false;
    float opacity = 1;
};

// The pause button's touch rectangle (48 dp), the tray's chip `i`, the tide counter.
Rect hudPauseRect(const Layout& L);
Rect hudPulseRect(const Layout& L);  // PULSE's button, over the tide on the left
float hudTipY(const Layout& L);  // the top of the tip strip under the HUD's top rows (hints, first-meeting cards)
Rect hudChargeRect(const Layout& L);  // OVERCHARGE's CHARGE button (held), over PULSE's
Rect hudTrayChip(const Layout& L, int i);
Rect hudTideRect(const Layout& L, long long tide);
// An upgrade's icon: its family's glyph in its family's colour.
u32 familyColor(int family);
void drawUpgradeIcon(UiBatch& ui, int upgrade, float cx, float cy, float size, float alpha = 1.0f);
void drawHud(UiBatch& ui, const Layout& L, const HudState& s);
// A first meeting's card (GD 14.4): `t` seconds since it appeared, `life` its full time; slides in from the right.
void drawCard(UiBatch& ui, const Layout& L, const char* header, const char* name, const char* line, u32 accent, float t, float life);
void formatThousands(long long v, char* buf, int n);
void formatShortNum(long long v, char* buf, int n);  // 12.4K, 3.1M, 7.0B
// Upper-cases into `out` and drops characters the font lacks (it holds capitals, digits and . , : ! ? ' - + % / ( ) × ÷).
void fontSafe(const char* in, char* out, int n);
// Breaks `text` into at most `maxLines` lines no wider than `width` at `size`; returns the count.
int wrapLines(const char* text, float size, float width, char lines[][64], int maxLines);

}  // namespace g2
