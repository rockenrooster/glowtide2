# GLOWTIDE 2

![GLOWTIDE 2: HOME, the first level, a flood in world 9, the dunes of world 7, the Armory](docs/media/screens.jpg)

The sequel to GLOWTIDE: a one-thumb portrait game for Android and the browser. Hold and drag to aim a lantern that
pours light up a causeway; gates multiply the stream into a flood (up to ×50, and ÷20 waits for the careless), and the
flood brings down the colossal mountain at the causeway's end while the enemy's crowds march down to meet you.

- **600 levels in ten worlds**, each with its own land, sky, weather, music, five enemies, five upgrades and five
  mountains. Every tenth level a Fortress, every sixtieth a Titan; holdouts until dawn, gauntlets of waves, lantern
  festivals.
- **50 upgrades, none useless**: cannons, tungsten darts, tesla coils, rockets, railguns, sentry turrets, minefields,
  a golem, knights, drones, a phoenix, meteor storms, black holes, gate magic and more. Shoot the crystals that drift
  down the lane to win them; each one answers some enemies better than others.
- **50 enemies** that each ask for a different answer: armoured beetles, shield walls, leapers, burrowers, flyers,
  healers, splitters, gate saboteurs, mirror knights, void creatures, giants.
- **50 kinds of mountain**, from a lone spire to walking fortresses, shields that turn, mirrors, maws and storm clouds.
  They crack, shed chunks and fall with dawn breaking over the land.
- **ENDLESS TIDE**: mountain after mountain, upgrades to rank V, a draft of three after every stage, curses with
  rewards every tenth, a Titan every fifth. **DAILY TIDE**: the same run for everyone today.
- Every model, effect, sound and the music are made in code (signed-distance models, a synthesized band that builds
  with your flood).

**Download for Android:** [the latest build](https://github.com/rockenrooster/glowtide2/releases/latest/download/glowtide2.apk)
(Android 10 or later, 64-bit ARM, OpenGL ES 3.0). On the phone, open the downloaded file; Android asks once to allow
installs from the browser. Every push to `main` builds a new release ([all builds](https://github.com/rockenrooster/glowtide2/releases)),
and the game shows an UPDATE button on its home screen when a newer one is out.

**In a browser (iPhone, iPad, a PC):** https://rockenrooster.github.io/glowtide2/ — the same game built with Emscripten
for WebAssembly and WebGL 2. A phone goes full screen at the first touch; on an iPhone, Share, then Add to Home Screen,
gives it the whole screen. Progress is kept in the browser.

## Building

C++20, SDL 3, OpenGL ES 3.0. Windows with PowerShell 7 is the development host (the scripts in `scripts\`); GitHub's Linux
runner builds the releases (`.github/workflows/release.yml`).

| Task | Command |
|---|---|
| Third-party sources (SDL, pinned) | `scripts\fetch-deps.ps1` (Linux: `scripts/fetch-deps.sh`) |
| Desktop build and tests | `scripts\build-desktop.ps1 -Config dev`, `scripts\test.ps1` |
| The APK | `scripts\build-android.ps1 -Config dev\|release` |
| The browser build, and its publish to GitHub Pages | `scripts\build-web.ps1`, `scripts\publish-pages.ps1` |

`CLAUDE.md` lists every command; `docs/PLAN.md`, `docs/GAME_DESIGN.md`, `docs/CONTENT.md`, `docs/TECH_SPEC.md` and
`docs/LOOK_AND_SOUND.md` are the design; `docs/PROGRESS.md` records what was built, measured and decided.

## Licences

GLOWTIDE 2's own code and assets carry no licence yet (all rights reserved). Third-party: SDL 3 (zlib), Roboto (Apache
2.0, only a baked atlas ships).
