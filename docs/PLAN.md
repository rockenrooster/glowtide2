# GLOWTIDE 2 — Master Plan

Status: written 2026-11-27 by a planning session (Opus 5.5). **Nothing is built**: only `docs/` and a short
`CLAUDE.md` exist. The owner asked for a plan first. Section 2's decisions are proposals; the ones marked
**OWNER** need the owner's word before the phase that depends on them starts.

| Doc | What it holds | When to read |
|---|---|---|
| `PLAN.md` (this) | The game in one page, decisions, roles, phases, rules, risks, questions | Start of every session |
| `GAME_DESIGN.md` ("GD") | Rules and numbers: lane, stream, gates, damage, enemies, mountains, upgrades, levels, endless, screens, juice | By section, as a phase names it |
| `CONTENT.md` ("CT") | The 50 upgrades, 50 enemies, 50 mountains, the gate catalogue, the ten worlds | P2 onward |
| `TECH_SPEC.md` ("TS") | The fork, simulation, renderer, audio, content pack, tools, bake, performance contract | By section |
| `LOOK_AND_SOUND.md` ("LS") | The visual and audio bar, references, per-world looks, the asset and sound lists | P1, P4, every content phase |
| `PHASES.md` | One work order per phase: tasks, exit checks, owner checkpoint | The phase at hand |
| `PROGRESS.md` | Created in P0: phase status, measurements, deviations, choices made for the owner | Start and end of every session |

---

## 0. Executor briefing

1. **You cannot see motion or hear sound.** Verify with numbers, pictures, strips and offline renders. The owner is
   the eyes, ears and thumbs. Never report that something looks, sounds or feels good unless the owner said so.
2. **This is a big game on purpose, built from small parts.** The owner asked for scale ("50 types", "Crysis 10/10",
   "much more EPIC"). Scale comes from data, not from special cases: an upgrade, enemy, mountain, gate, level or world
   is a row in a design table read by a small set of verbs in code (TS 3). Inside that, the usual rules hold: no
   abstraction with one user, no scaffolding for later, reuse what the sibling games already solved. A deliberate
   shortcut with a known ceiling gets a `// ceiling:` comment naming the limit and the upgrade path.
3. **De-risk first.** Three things can sink it: the frame rate (a flood of 3,000 shots, 1,200 enemies, a breaking
   mountain and full effects on the floor phone), a look that is not at the bar the owner set, and an upgrade list
   with dead picks. P1 proves the first two before gameplay is built on them; the worth test (GD 12.3) guards the
   third from P2 on.
4. **Specs are starting values; the contracts are not.** Numbers in GD, CT and TS are first guesses; measurement, the
   bots and the owner's play override them (log each change in `PROGRESS.md`). Section 2's decisions, the
   performance contract (TS 10) and the balance contracts (GD 12) change only with the owner's OK.
5. **Original game.** GLOWTIDE 2 is the sequel to the owner's own GLOWTIDE. Its genre (multiplier-gate crowd games)
   is a reference for feel only: no other game's names, characters, art, sounds, interface, level layouts or
   trademarks. Every name in CT is ours.
6. **Permissions.** Downloads (libraries, fonts, tools, samples), creating the GitHub repository, pushing, GitHub
   Pages, Netlify, firewall rules and anything device-wide each need the owner's yes in the session. The release key
   is the owner's to make. List name, source, version, licence and size before asking for a download.
7. **The owner's standing rules** (their CLAUDE.md files and memory): short chat replies; prefer `rg`; small focused
   changes; no destructive git or shell commands; never revert changes you did not make; a manual backup under
   `D:\Stuff\DevFolder\_backups\Glowtide2\` before a major or breaking change; builds and tests only when they verify
   something; measure before optimizing; UI readable, space-efficient, with clear high-contrast pressed states.
8. **PC rules.** Every game run on this PC is **silent** (`--silent`) and **off screen** (`--offscreen`), on **at most
   4 CPU cores** (`scripts\env.ps1`). Never open a game build in the app's browser pane or Chrome on the PC unless the
   owner asks. **No local web server** while the owner's ban stands (2026-11-27: the PC crashed three times; "only apk
   from now on, until the webserver causing the crashing is fixed"): web checks wait for the owner's word.
9. **Shared test devices** (section 6): other sessions use the same phones. Follow section 6 to the letter and put it
   in every brief that touches a device.
10. **Siblings are sources, never targets.** `..\Glowtide\`, `..\Squadrant\`, `..\Lightwell\`, `..\Raveform\`,
    `..\Crumbkins\`, `..\Papermarch\`: read and copy (TS 1 says what), never edit, build or commit inside them. The one
    exception is the shared device lock folder `..\Raveform\captures\locks\`.

---

## 1. The game in one page (for the owner)

**GLOWTIDE 2** keeps what made GLOWTIDE work and makes everything else bigger.

- **Same thumb.** Hold anywhere to pour light, drag to aim. Gates multiply the stream into a flood; the flood breaks
  the enemy. Playing within two seconds of opening the app; next level is one tap.
- **Mountains instead of a spire.** Every level ends at a colossal fortress-mountain that you bring down. There are
  **50 kinds of mountain** (five in each of ten worlds, the fifth a world's Titan): some shoot at your stream, some
  walk at you, some drift, freeze the lane, spit lava, hide behind shields, mirror your shots, or rebuild themselves.
  They crack, shed chunks and collapse in a slow-motion finale with dawn breaking over the land.
- **Gates up to ×50 and ÷20.** Plus new gates: heavy gates that make each shot stronger instead of more numerous,
  reservoirs that pour out bonus light, mystery gates, gates that flip, charge up or count down. Numbers climb into
  the millions and billions by the last world.
- **50 upgrades, none useless.** Cannons, tungsten darts, lightning, rockets, railguns, sentry turrets, tesla coils,
  minefields, a golem, a phoenix, meteor storms, black holes, gate magic and more. You win them in the level by
  shooting the crystals that drift toward you (like GLOWTIDE's geodes) and from enemies that carry them. Every
  upgrade must measurably help clear a level about as much as adding a turret does; the game's bots test this for
  every upgrade, and each one also has enemies it is best against.
- **50 enemies.** Five new kinds in each world: armoured beetles that shrug off weak shots, shield walls, leapers,
  burrowers, flyers, healers, splitters, gate saboteurs, mirror knights, void creatures that eat heavy shots, and
  elite giants. Each one asks for a different answer, so the upgrades matter.
- **600 levels in ten worlds** (60 each), each world with its own land, sky, weather, music, enemies, upgrades and
  mountains. Every tenth level is a Fortress, every sixtieth a Titan. The last world is the most intense: screen-wide
  floods, constant fire, the hardest mountains.
- **ENDLESS TIDE**, a new mode: mountain after mountain, your upgrades stacking higher than the campaign allows, a
  pick of three upgrades after each mountain, a Titan every fifth, a curse-and-reward choice every tenth; your best
  run is kept. **DAILY TIDE**: the same, with one shared run a day.
- **The look and sound of the owner's best games** (Squadrant, Kitten Snacks, Lightwell, Raveform): real lit 3D,
  shadows, glowing glass, reflections, light shafts, heat haze, thousands of particles, destruction; music for every
  world that rises with your flood; every gate, hit and collapse with its own sound.
- **Simple, beautiful screens.** One big PLAY button, a world map that lights up as you free each land, an Armory of
  the 150 things you have met (upgrades, enemies, mountains) with 3D models, a level picker. No shop, no currency, no
  ads, no energy, no pop-ups.
- **Phone app and browser game.** An Android APK with the in-app updater like your other games, and a browser build
  for iPhones (published only when you say).

---

## 2. Decisions

| # | Topic | Proposal | Status |
|---|---|---|---|
| D1 | Name | GLOWTIDE 2 (the owner's); package `dev.glowtide2.game` | Owner's name; id proposed |
| D2 | Who makes what | **Opus 5.5 does all**: code, art and sound, with no subagents (the owner, 2026-11-27: "Opus does all", then the goal "finish the project. no subagents. pubic github repo. Android APK and github pages webapp") | **Owner's** |
| D3 | "50 mountains" | Read as: 50 kinds of mountain/base, like the 50 upgrades and 50 enemies (CT 4). The owner set the goal without changing it, so the executor builds 50 | Taken (the owner may still trim) |
| D4 | Orientation, input | Portrait; one thumb: hold to pour, relative drag to aim; auto-fire setting. No other control in play but pause. Every upgrade acts on its own | Proposed (GLOWTIDE's, kept) |
| D5 | Structure | 600 campaign levels: ten worlds of 60. ENDLESS TIDE and DAILY TIDE from level 10. A world brings 5 enemies, 5 upgrades, 5 mountains | Proposed |
| D6 | Engine | C++20, SDL 3.4.20, OpenGL ES 3.0 / WebGL 2. Fork of SQUADRANT's engine shell (lit 3D renderer, tiers, content pack, sample audio, platform, updater, web shell), GLOWTIDE's crowd simulation, bots and level bake, LIGHTWELL's band for music (TS 1) | Proposed |
| D7 | Quality | Three tiers (Low, Medium, High) picked by a first-launch probe; one simulation for all tiers. 60 FPS P95 on the Motorola at Low, at native resolution (TS 10) | Proposed |
| D8 | Platforms | Android arm64 APK (minSdk 29, targetSdk 36) with the in-app updater; browser build (WebAssembly + WebGL 2) for iPhones. Windows desktop build for development only | Proposed |
| D9 | Money, network | No ads, purchases, currency, accounts or analytics. Internet only for the updater (GLOWTIDE's) | Proposed |
| D10 | Assets | Made by the executor **in code**: meshes built at start-up from signed-distance shapes (creatures, mountains with their break chunks, the lantern, gates, towers, props), animation computed in the vertex shader per part, effects procedural in shaders, every sound and the music synthesized (GLOWTIDE's synth, LIGHTWELL's band). No asset pipeline, no downloads; the font is one already on this PC (LS 2.6). See TS 9.5 | Executor's (follows D2) |
| D11 | Repository, release | Local git from P0; the public GitHub repository `rockenrooster/glowtide2` with the release pipeline and GitHub Pages (the owner's goal, 2026-11-27). No Netlify | **Owner's** |
| D12 | Save | New save (nothing carries over from GLOWTIDE). Local only | Proposed |

---

## 3. Roles

- **Opus 5.5 (the executor) does all** (D2): code, art, sound, tests, the bake, device checks, `PROGRESS.md`. **No
  subagents.** Wherever the other documents say "the art lead", read "the executor": LS is its brief, and its visual
  and audio choices go in `PROGRESS.md` ("Look and sound choices").
- **The owner** plays, listens, and says yes or no to what section 2 and briefing rule 6 reserve. The owner's goal
  (2026-11-27) asks for the finished game: the executor does not stop at the checkpoints of section 5 to wait for
  answers; it records what each checkpoint would ask in `PROGRESS.md` ("For the owner") and goes on.

---

## 4. Architecture at a glance

```
 touch ─▶ input ─▶ sim tick (60 Hz, deterministic) ─▶ events ─▶ view (actors, fx, lights, camera, HUD) ─▶ renderer ─▶ screen
                     │  stream, gates, damage, enemies,             │                                          │
                     │  mountains, upgrades, waves                  └─▶ audio events ─▶ mixer + band ─▶ speakers
   content pack ─────┘  (design tables + assets, read at start)
```

| Layer | Choice (TS has the detail) |
|---|---|
| Simulation `src/sim` | GLOWTIDE's crowd rules grown: shots and enemies in fixed pools, a uniform grid, power as 64-bit integers, about 15 enemy verbs, 15 mountain verbs and 10 upgrade verbs driven by design rows. No allocation after start, no clock but the tick, bit-identical on Windows, Android and the browser |
| Renderer `src/gfx` | SQUADRANT's forward HDR renderer grown: shadows, binned effect lights, bloom, tone map and grade, FXAA, particles from atlases; new: crowds as instanced meshes with baked vertex animation and far impostors, mountain destruction from pre-broken chunks, emissive reflections on the causeway, light shafts, glass gates, heat haze |
| Audio `src/audio` | SQUADRANT's sample mixer (buses, duck, limiter) plus LIGHTWELL's band for adaptive music; the pop ladder tied to the band's chord |
| Content | Design tables and assets packed by `tools/content.py` into one pack the game reads at start (TS 9) |
| Tools | Pictures and strips, a headless simulation tool, bots, the level bake, the worth test, the flash audit, the layout lint, offline audio |

---

## 5. Phases

`PHASES.md` holds each phase's work order. Sizes are relative. Every phase ends with its exit checks, the
benchmark on the Motorola and the tablet (from P1), `PROGRESS.md`, a short note to the owner on what to try, and its
owner checkpoint; while waiting, continue with work that does not depend on the answer.

| Phase | Size | Outcome | Owner checkpoint |
|---|---|---|---|
| P0 Fork and bootstrap | M | The new repository builds and runs on the PC, an APK installs and launches on a phone; pictures, strips, benchmarks, the content pack and the test runner work | Local git yes |
| P1 Look and performance proof (**gate**) | XL | The art lead's look target for world 1; the engine renders it with a full flood, a full enemy crowd, a breaking mountain and every effect class, inside the contract on the Motorola at Low and on the 12R at High | **Does it look like the bar?** |
| P2 The core | L | The real rules: stream, every gate kind, the damage model, waves, mountains with parts, the core; world 1's 5 enemies, 5 upgrades, 5 mountains; bots; determinism; levels 1-10 playable on a phone | **Is it fun for a minute?** |
| P3 Screens and flow | M | Home, world map, level picker, HUD, cards, results, pause, settings, Armory, save, haptics, updater; flow test and layout lint | Simple and clear? |
| P4 Sound | M | Mixer, buses, the band, world 1's music, the pop ladder, every world-1 sound | Ears on the phone |
| P5 The level machine | L | Recipes, the level calendar, the no-repeat rule, the bake with the balance and worth contracts; world 1 (levels 1-60) baked and accepted | Play 20 levels |
| P6 Worlds 2-5 | XL | 20 enemies, 20 upgrades, 20 mountains, four worlds' art, music and sound; levels 61-300 baked | Each world on the phone |
| P7 ENDLESS TIDE | M | The mode, the draft, curses, Titans, DAILY TIDE, records | Is a run fun for 15 minutes? |
| P8 Worlds 6-10 | XL | The last 25 of each; levels 301-600 baked; the finale tuned for intensity | Each world; the ending |
| P9 Polish and release | L | Juice pass, flash audit, accessibility, the device matrix on every phone, the browser build, the repository and release pipeline (owner's yes) | Sign-off |

Order: P0 → P1 → P2, then P3 and P4 (P4 touches `src/audio` and call sites only), then P5 → P6 → P7 → P8 → P9. The
art lead works one pack ahead of the code from P1 on (`LS` 6 lists the packs); code never waits on art: a
placeholder holds the place.

---

## 6. Shared test devices

| Name | Device | Serial | Role |
|---|---|---|---|
| `moto` | Motorola One 5G Ace (Snapdragon 750G, Adreno 619, 1080×2400, 60 Hz) | `ZY22BXMJG3` (second unit `ZY22BZ8BDZ`) | **The contract is graded here (Low tier)** |
| `tablet` | Galaxy Tab A11+ (Mali-G615, 1200×1920, 90 Hz) | `R5GL362BEHX`, `R5GL362AKGK`, `R5GL362AGPA` | Mali driver, Medium |
| `op12r` | OnePlus 12R (Adreno 740, 1264×2780, 120 Hz), Wi-Fi adb | `a0e622a5` | High at 120 Hz. Use only when the owner says it is free |
| `s25` | Galaxy S25 Ultra (Android 17), Wi-Fi adb | `R5CYA2CTX2Z` | High; Secure Folder: pass `--user 0` to `pm` and `adb install` |

Rules (the owner's, shared with every session on this PC):

1. Nothing device-wide: no `adb kill-server`/`start-server`, reboot, `logcat -c`, settings changes, or touching any
   package but `dev.glowtide2.game` (and its `.dev` twin). Every adb command passes `-s <serial>`.
2. Before launching, capturing or sending keys, check the foreground app; if someone else's app is in front, wait or
   use another device. Never start our activity over another app.
3. Take the lock `D:\Stuff\DevFolder\Android_Games\Raveform\captures\locks\<hardware serial>.lock` (first word
   `glowtide2-<phase>`, then the time); a lock under 30 minutes old with another first word means busy. Delete it
   when done. Never stop a device script mid-step (it leaves a stale lock).
4. Keep runs short; force-stop only our package after a run; keep the screen awake during long runs yourself (save
   and restore `screen_off_timeout`), as the owner asked.
5. A benchmark counts only if the app kept focus for the whole run. Numbers come from shared phones: say so.
6. Pairing codes and on-device prompts are the owner's to answer. Phones keep their sound.

---

## 7. Risks

| # | Risk | Level | Answer |
|---|---|---|---|
| 1 | Frame rate on the Adreno 619 with 3,000 shots, 1,200 enemies, a breaking mountain and full effects | High | P1 gate; tiers; crowds as instanced animated meshes with impostors past the middle of the lane; the cut order (TS 10.4). The simulation caps are the same on every tier |
| 2 | The look misses the bar | High | A rendered look target before any gameplay; the owner judges it next to the reference games; the art lead owns the fix |
| 3 | Dead upgrades: some of the 50 never worth picking | High | The worth test (GD 12.3) runs in every bake: each upgrade must reach at least 0.7 of a sentry turret's gain on average and win its niche; failures are retuned, not shipped |
| 4 | Content volume: 150 kinds of thing with art and sound | High | Data rows over code; shared rigs and kits; elites and world styling multiply variety; placeholders never block code; the art lead works a pack ahead |
| 5 | Numbers explode (×50 chains on ×50 chains) | Medium | 64-bit power; past the crowd cap power grows instead of count (GD 4.3); health and mountain sizes come from the bake, not by hand |
| 6 | Readability: a screen full of everything | Medium | GD 11's rules: gate labels and health numbers always on top and outlined; enemy silhouettes by family; effects dim under labels; the layout lint |
| 7 | Level balance across 600 levels and an endless mode | Medium | Bots and the bake with written contracts (GD 12); the owner plays at every content checkpoint |
| 8 | Determinism across PC, Android and WebAssembly with a much bigger rule set | Medium | GLOWTIDE's rules (no libm beyond `sqrt`/`floor`, `-ffp-contract=off`, fixed iteration order) and its hash test every phase |
| 9 | Download, APK and memory size with 3D art for ten worlds | Medium | Vertex-coloured meshes, few textures, per-world packs; budgets in TS 9.4 |
| 10 | Photosensitivity with this much light | Safety | No full-screen flash above three a second; REDUCE FLASHING; the flash audit (TS 11) |
| 11 | Shared phones disturbed or disturbing | Medium | Section 6 |
| 12 | Scope creep | Medium | The out-of-scope list (section 9) |

---

## 8. Open questions for the owner

Answered 2026-11-27: Opus does all (D2); finish the project with a public GitHub repository, the APK and a GitHub
Pages web app (D11). Still the owner's to change at any time: D3 (50 kinds of mountain).

Smaller defaults the executor takes unless the owner says otherwise: ENDLESS opens at level 10; the font is Roboto
Black from the Android SDK (as GLOWTIDE) or the art lead's choice among fonts already on this PC; English only; web
port 8099 if the local server ban is lifted.

---

## 9. Out of scope (not scheduled)

Multiplayer, online leaderboards, cloud saves, accounts, purchases, ads, daily rewards, energy, a currency or shop,
cosmetic skins, iOS app (the browser build covers iPhones), localisation, gamepad support, a level editor, carrying
GLOWTIDE's save over.

---

## 10. Sources read while planning (2026-11-27)

GLOWTIDE's `PLAN.md`, `GAME_DESIGN.md`, `VARIETY_DESIGN.md`, `PROGRESS.md`, `CLAUDE.md` and source tree;
SQUADRANT's `TECH_SPEC.md`, `CLAUDE.md`, concept and in-engine pictures, source tree; LIGHTWELL's and RAVEFORM's
`CLAUDE.md` and pictures; KITTEN SNACKS's target pictures; the owner's memory notes. File names in TS 1 were read on
this date and must be checked again when copying.
