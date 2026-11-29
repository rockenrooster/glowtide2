# GLOWTIDE 2 — notes for Claude sessions

Read `docs/PROGRESS.md` first (status, what was built, measured and decided for the owner), then `docs/PLAN.md` (the
briefing, decisions, rules) and by section `GAME_DESIGN.md`, `CONTENT.md`, `TECH_SPEC.md`, `LOOK_AND_SOUND.md`.
The owner's goal (2026-11-27): "finish the project. no subagents. pubic github repo. Android APK and github pages
webapp". **Opus does all**: code, art and sound, no subagents, no Fable.

## Commands (PowerShell 7, repo root; every script dot-sources `scripts\env.ps1`, which confines to 4 cores)

| Task | Command |
|---|---|
| Third-party sources (SDL from a sibling checkout, Khronos headers from the NDK; no download) | `scripts\fetch-deps.ps1` |
| Build desktop (`dev` = RelWithDebInfo, the one used day to day) | `scripts\build-desktop.ps1 -Config dev` |
| Run desktop (silent and off screen unless `-Sound` / `-Watch`) | `scripts\run-desktop.ps1 -Config dev -NoBuild [-AppArgs '...'] [-Screenshot x.png] [-Frames N]` |
| A picture of a scene: `home`, `play`, `showcase` (a big build), `fall`, `pause`, `win`, `lose`, `levels`, `settings`, `armory`, `endless`, `draft`, `curse`, `runover` | `scripts\run-desktop.ps1 -Config dev -NoBuild -AppArgs '--picture play --level 300 --fresh' -Screenshot captures\g2\x.png -Frames 900` |
| Review sheet of screenshots side by side | `python -I -B tools\montage.py out.png a.png b.png [--height 900]` |
| Flow test (73 checks: play, win, lose, pause, settings, QUALITY, LEVELS, ARMORY, ENDLESS and the draft, the save) | `scripts\run-desktop.ps1 -Config dev -NoBuild -AppArgs '--flow-test'` (exit 6 on a failure) |
| A sanitizer (ASan + UBSan) build of the tests, the headless tool and the game, in `build\desktop-asan` (run its exes directly after `. scripts\env.ps1`) | `scripts\build-desktop.ps1 -Config dev -Sanitize`; `cmake --build build\desktop-asan --target glowtide2` |
| Unit tests and determinism | `build\desktop-dev\glowtide2_tests.exe`; `glowtide2_headless --sim determinism` |
| A level described, played by a bot, traced (`--upgrade U`: the worth test's run, geodes shut and U given at 15% of T; `-1` nothing) | `glowtide2_headless --sim describe\|run\|trace --level N [--bot greedy\|novice\|podless\|drafter] [--seeds K] [--upgrade U]` |
| The bake (writes the table; levels 1-100 about 10 minutes, all 600 about two hours; past the tutorial it sizes each level to its slack on the difficulty curve, PROGRESSION 6) | `glowtide2_headless --sim bake --from 1 --to 600 --jobs 4 --out src\sim\levels_baked.inc --report captures\levels\bake_report.md` |
| Every level winnable (greedy, 3 runs each, passes on 2; `verifyfix` eases the ones that fail, past the tutorial until greedy also wins two in three with the level's slack missed, and writes the table with `--out`); `--miss F` on run and trace loses that share of the wisps (PROGRESSION 6) | `glowtide2_headless --sim verify\|verifyfix --from 1 --to 600 --jobs 4 [--out src\sim\levels_baked.inc]` |
| The worth test (each upgrade against SENTRY TURRET; about 10 minutes; `captures\levels\worth.txt`) and ENDLESS runs | `glowtide2_headless --sim worth --jobs 4 > captures\levels\worth.txt 2> captures\levels\worth_detail.txt`, `--sim endless` |
| After a bake: the Titans it could not fit (or that came out a burst), then `verifyfix`, then ENDLESS's stage scales (each reads the table compiled into the tool: rebuild between them); then the novice on Titan 60, the first boss (build 34 needed a hand row for it) | `--sim titantune --list 480,540,600 --out src\sim\levels_baked.inc`; `--sim stagescales > src\sim\stage_scales.inc`; `--sim run --level 60 --bot novice --seeds 6` |
| Offline audio (the PC stays silent): a scene into a WAV, its numbers, its picture | `glowtide2_headless --render-audio flood\|music\|titan\|worlds\|gates\|sfx\|ui\|win\|lose --out captures\audio\x.wav [--seconds S] [--level N] [--world W] [--boss]`; `python -I -B tools\wav_metrics.py x.wav`; `python -I -B tools\spectrogram.py x.wav x.png [--px-per-s 60]` |
| The APK (`dev` debuggable; `release` for GitHub) | `scripts\build-android.ps1 -Config dev\|release` |
| The device checks on the PC emulator (the owner, 2026-11-28: use an emulator, not the 12R): boot AVD `Glowtide2_API35` (`-port 5600 -no-window -no-audio -gpu swiftshader_indirect`), then set the `qemu-system-x86_64-headless` process's affinity to `$G2_CPU_MASK` (it does not inherit it; only that process: another session's emulator may run), then the suite; `adb -s emulator-5600 emu kill` after | `scripts\emulator-suite-android.ps1` (log in `captures\emulator\suite.log`) |
| Install and launch on a device (shared phones: see below) | `scripts\deploy-android.ps1 -Serial moto\|tablet\|<serial> -NoBuild` |
| The browser build -> `build\web\site\` (Emscripten from `D:\Stuff\DevFolder\emsdk`, read only) | `scripts\build-web.ps1` |
| Publish the browser build to GitHub Pages (https://rockenrooster.github.io/glowtide2/) | `scripts\publish-pages.ps1 [-Build]` |
| App icon layers and the web icons | `python -I -B tools\make_icon.py` |
| Release APK on GitHub: every push to `main` publishes `build-<commit count>`, signed with the release key from build 20 (the in-app updater installs each over the last) | `gh run watch -R rockenrooster/glowtide2`; `gh release download -R rockenrooster/glowtide2 -p glowtide2.apk` |
| The release key: made 2026-11-28 with `-Generate` (`keys\glowtide2-release.keystore` + `.password.txt`, gitignored; never print, copy or commit them; the owner backs them up); `-SecretsOnly` puts it on GitHub again | `scripts\release-key.ps1 [-Generate] [-SecretsOnly] [-NoBuild]` |

App arguments (desktop argv; Android's `args` intent extra on debuggable builds): `--level N`, `--stage N` (an ENDLESS run
from stage N), `--tier 0|1|2`, `--bot greedy|novice|podless|drafter`, `--picture name`, `--screenshot x.png`, `--frames N`,
`--strip K`, `--seed S`, `--world N`, `--fresh`, `--flow-test`, `--lint`, `--scenario bench_idle|bench_flood|bench_play|sim_hash`,
`--silent`, `--offscreen`, `--set name=value`. Exit codes: 0 ok, 1 start-up failed, 2 bad arguments, 3 GL errors,
4 benchmark invalid, 5 capture failed, 6 flow test failed, 7 a lint failed.

## Owner's rules (they hold for every run)

- **PC runs are silent and off screen** (`--silent --offscreen`; the scripts pass them), **at most 4 CPU cores**.
- **No local web server** (the owner, 2026-11-27, after PC crashes): never `serve-web.ps1`; never open a game build in a
  browser on the PC unless the owner asks.
- **Shared phones** (PLAN 6): every adb command with `-s <serial>`; nothing device-wide; check the foreground app first
  (never launch over another app, the owner's Claude app included); the lock file in
  `D:\Stuff\DevFolder\Android_Games\Raveform\captures\locks\`; force-stop only `dev.glowtide2.game`. The S25 needs
  `--user 0` for `pm` and `adb install`. The OnePlus 12R units only when the owner says they are free.
- Pushes: `git -c http.sslBackend=schannel -c http.sslcainfo= ...` (the global gitconfig names a missing CA file).
- **The APK and the web app always match** (the owner, 2026-11-28: "Always keep them in parity"): every push to `main`
  (a release build-N) is followed at once by `scripts\publish-pages.ps1 -Build` from the same committed tree, before
  src is edited again (the web build compiles the working tree).
- Never edit, build or commit inside a sibling game's folder. Short chat replies. An original game. Commits end with
  `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. `keys/` is gitignored: never commit, copy or print a key.
- C++ string literals with escapes (`\xC3\x97`) are edited with the Edit or Write tools, never through a bash heredoc.

## Conventions

C++20, no exceptions, no RTTI, warnings are errors. `src/sim` is deterministic (no wall clock, no libm beyond
`sqrt`/`floor`, `-ffp-contract=off`, no allocation after `World::init`). OpenGL ES 3.0; shaders `#version 300 es` with
the prelude, validated by glslangValidator at build time and embedded. No heap allocation in the frame. The font holds
capitals, digits and `.,:!?'-+%/()×÷` (UI text goes through `fontSafe()`), plus `²³√π`, a lowercase `x` and `=` for the
gate labels drawn in the world (`tools\bake_font.py` draws ² and ³ from the digits, without its corner rounding, which
erases thin strokes).
