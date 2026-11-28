# GLOWTIDE 2 — Phases

One work order per phase. Each ends with its exit checks, `PROGRESS.md` updated (status, measurements, deviations,
choices made for the owner), a commit, a short note to the owner on what to try, and its owner checkpoint (PLAN 5).
From P1 on, every phase ends with `bench_flood` and `bench_play` on the Motorola and the tablet and the regression rule
(TS 10.4). The art lead's packs (LS 6) arrive one phase ahead; a missing one is a placeholder, never a stop.

---

## P0 — Fork and bootstrap (M)

**Needs:** the owner's yes to start and to a local git repository (PLAN 8).

1. Create `Glowtide2\` as TS 1 says: copy SQUADRANT's shell, rename (TS 1.1), remove the network, co-op and game
   files; bring GLOWTIDE's `src/sim` in as it is (it still builds G1's rules); bring LIGHTWELL's band. Record every
   copied file and its source commit in `PROGRESS.md`.
2. `git init` with `C:\Program Files\Git\cmd\git.exe`; `.gitignore` (build, captures, third_party, keys).
3. `scripts\fetch-deps.ps1`: SDL 3.4.20 from the local sibling checkout at the pinned commit; Khronos headers from the
   NDK. No downloads.
4. Portrait everywhere: the manifest, the web shell, the camera, the layout lint's frames.
5. An empty content pack with the design files' skeletons (`content.py --check` passes on them).
6. Desktop: build, run silent and off screen, a screenshot, a strip, `bench_idle`. Android: the APK builds, installs on
   the Motorola (`deploy-android.ps1`, the lock, foreground checks), launches, captures, `bench_idle`, 20 lifecycle
   cycles. Browser: it builds (not served: PLAN 0.8).
7. `CLAUDE.md` rewritten with the real commands; `PROGRESS.md` created.

**Exit:** all of step 6; `scripts\test.ps1` passes; G1's determinism hash runs on the PC and the Motorola and matches
(the simulation came along intact).

---

## P1 — The look and the performance proof (XL, **gate**)

**Needs:** P0; pack A0 (the look target) and the start of A1 from the art lead (or the executor, if D2 is no).

1. The renderer of TS 5: the frame's passes, crowds (shot impostors, VAT swarms, impostor cards), the mountain's
   chunks and states, the lane with decals and reflections, sky and weather, shafts, warp, glass gates, the light map,
   lights, effects from recipes, the composite with world 1's grade, the tiers and the first-launch probe.
2. A scripted **picture `look_target`** that rebuilds A0's frame with the engine: lane, gates (×5, ×50, ÷20, heavy),
   the flood at the cap, a full enemy crowd (swarms, a Brute, Shieldbearers), the mountain at 50% with a part
   breaking, a cannon and a tower in action, a geode, the HUD mock. Synthetic: no rules yet.
3. `bench_flood` as TS 10.2 defines it, synthetic.
4. Measure on the Motorola (Low), the tablet (Medium), the 12R or S25 (High) if the owner frees one. Apply the cut order
   (TS 5.11) only as far as needed. Settle `CAP_S` and `CAP_E` (GD 19) by measurement and the owner's eye.
5. Pictures for the owner: the engine's frame beside A0, on each device (`picture-android.ps1`), at each tier; a strip
   of the mountain breaking; a strip of a ×50 burst.

**Exit:** the contract (TS 10.1) on the Motorola at Low in `bench_flood`; the tablet at Medium; the High device if
available; zero heap allocations in the frame; no GL errors.
**Owner checkpoint (the gate):** does it look like the bar (LS 1)? Palette, font, the wisp, the mountain, the gates.
Do not build P2 on a look the owner has not accepted.

---

## P2 — The core (L)

**Needs:** P1 accepted; pack A1 (world 1's five enemies, five upgrades, five mountains) or placeholders.

1. The simulation of TS 3 on G1's base: 64-bit power, every gate kind of GD 5 (world 1 uses ×, ÷, +N; the rest built
   and unit-tested now), the damage model of GD 7 with every trait unit-tested (even those world 1 does not use), the
   verbs world 1 needs (walk, run, carry, shield), mountain parts and thresholds (GD 9), waves (GD 8.2), the core, win
   and lose, stars.
2. World 1's content as rows: E01-E05, U01-U05, M01-M05 (CT). The upgrade sources: geodes, rings, carriers, caches.
3. The view for all of it: actors, the mountain's cracks and fall, upgrades bolting on and rising, numbers, the
   camera's moves, juice (GD 16) for world 1's events.
4. Bots `greedy`, `podless`, `novice` (TS 3.7); determinism (the hash levels grown: one per kind of thing built).
5. Levels 1-10 hand-made (GD 12.3's world 1 calendar for its first ten).
6. A minimal HUD (health bar and number, tide, tray, pause) so a phone can play.

**Exit:** tests (every gate's arithmetic, every trait, every verb built), determinism on the PC, the Motorola and the
browser build's headless hash; `greedy` wins levels 1-10 on six seeds each; `bench_play` on level 10 inside the contract.
**Owner checkpoint:** play levels 1-10 on a phone. Is pouring, aiming and bringing a mountain down fun for a minute?
Drag feel, fire rate, how fast the flood builds, how the mountain falls. The most important checkpoint: do not build
P5's machine on a core the owner has not played.

---

## P3 — Screens and flow (M)

**Needs:** P2's core; the UI kit from A1 (or placeholders).

1. Every screen of GD 14: HOME (with the live scene), WORLD MAP, LEVELS, the full HUD, PAUSE, RESULT (with the MVP
   upgrade), LOSE (with the tip), ARMORY (live models), SETTINGS (with QUALITY), the cards (GD 14.4), transitions (GD
   14.3).
2. Save (TS 8), haptics (GD 17), the updater pill (G1's), the back key, accessibility settings (GD 18).
3. The flow test (every way in and out, by labels) and the layout lint at every frame size (TS 8).

**Exit:** the flow test and the lint pass on the PC and the Motorola; save survives a force-stop, the back key and a
cold start (`save-android.ps1`, `backkey-android.ps1`, `coldstart-android.ps1`); 20 lifecycle cycles.
**Owner checkpoint:** simple and clear? Anything confusing, small, slow?

---

## P4 — Sound (M; can run beside P3)

**Needs:** P2; pack S1.

1. The mixer, buses, duck and limiter; voice caps, rates and steal rules (TS 7.2); every world-1 event wired through
   `design/audio.json`.
2. The band with world 1's song, its intensity layers following the tide, the mountain and the waves; the Titan
   variant; the menu theme.
3. The pop ladder on the band's chord (LS 5.3).
4. Offline renders (TS 7.4) of: level 1's first minute, a Fortress threshold, the fall, a Titan's phase change, the UI
   set; their numbers.

**Exit:** `audio_wiring.py` clean; renders inside LS 5.5's numbers; the callback inside its budget on the Motorola;
no allocation in the callback.
**Owner checkpoint:** listen on the phone (the renders and the build). The ladder's timbre, the music's level, the
flood's sound: pleasant or busy?

---

## P5 — The level machine (L)

**Needs:** P2 to P4 accepted or in progress.

1. Recipes (GD 12.4): G1's twenty ported, the eight new, as data rows plus their builder functions; G1's lints and the
   new layout rules (GD 5.3).
2. The calendar (GD 12.3), kinds (GD 12.1), the no-repeat rule (GD 12.5).
3. The bake (TS 3.8) with every contract of GD 12.6: margin probe, novice line, threat, time; the worth test and the
   counter test (for what exists: world 1); the reports.
4. Bake world 1 (levels 1-60; 1-10 stay hand-made but are checked); Fortresses and the Titan with their scripts.

**Exit:** levels 1-60 accepted on every line; the worth table: U01-U05 pass against SENTRY TURRET; the variety report
clean; the bake's time recorded.
**Owner checkpoint:** play 20 levels (any; the level picker opens all in dev builds), then the Titan. Pace, variety,
difficulty, length. Name any level that felt unfair or dull.

---

## P6 — Worlds 2 to 5 (XL)

**Needs:** P5; packs A2-A5 and S2-S5, a world ahead.

Per world, in order (2, 3, 4, 5): its five enemies' verbs and rows, its five upgrades, its four forms and Titan, its
gate kinds, its look row and kit, its song and sounds, its calendar; then bake its sixty levels; then the worth and
counter tests over everything unlocked so far (retune rows that fail; rebake what they touch).

**Exit per world:** its levels accepted; worth and counter tables pass; `bench_play` on its heaviest level and its
Titan inside the contract on the Motorola; determinism with its hash levels.
**Owner checkpoint per world:** play it on the phone (at least its first ten levels, a Fortress and its Titan).

---

## P7 — ENDLESS TIDE (M)

**Needs:** P6 (worlds 1-5 give the mode enough to draw from); pack A6/S6.

1. The mode of GD 13 and TS 3.9: stages from the recipes at run time, the glide between stages, the draft and curse
   cards, ranks to V, Titans every fifth stage, the core carried over, the run saved at stage boundaries.
2. DAILY TIDE (the date's seed), its card with the last 14 days.
3. The `drafter` bot and `--sim endless` with GD 13's balance lines; `bench_endless`.

**Exit:** GD 13's lines over 20 seeds; `bench_endless` (stage 50, full build) inside the contract on the Motorola; a
quit and resume mid-run restores the stage.
**Owner checkpoint:** is a run fun for fifteen minutes? Draft choices meaningful?

---

## P8 — Worlds 6 to 10 (XL)

As P6 for worlds 6-10 (packs A7-A11, S7-S11), then the finale: world 10's Titan (five phases), the last ten levels'
intensity, the whole campaign's difficulty curve re-read from the bake's band tables. ENDLESS picks up the new forms,
enemies and upgrades.

**Exit:** levels 1-600 accepted; every upgrade passes the worth test and every enemy the counter test over the whole
game; the variety report clean over 600 levels; `bench_flood` re-run with world 10's heaviest scene.
**Owner checkpoint:** each world, then the ending.

---

## P9 — Polish and release (L)

1. Juice pass over every event (GD 16) with the art lead; the flash audit with and without REDUCE FLASHING.
2. Accessibility and safety (GD 18); the layout lint at every size again; text and words (`strings.json`) read once
   through for tone and length.
3. The device matrix (`matrix-android.ps1`) on every phone the owner frees; a 20-minute heat soak on the Motorola
   (`soak-android.ps1`) on world 10's heaviest level; memory and APK size against TS 9.4.
4. With the owner's yes: the public repository `rockenrooster/glowtide2`, the release key (the owner makes it), the
   release workflow (TS 13), the first signed release; the browser build on GitHub Pages (TS 12) once the owner lifts
   the local server ban or accepts an untested-by-server publish.
5. README and `docs/RELEASE_CHECKLIST.md` (G1's model).

**Exit:** the checklist complete; the owner's sign-off.

---

## After release (not scheduled)

The owner's notes from play decide what comes next. Ideas that fit if asked for: more ENDLESS curses and modifiers,
a "challenge of the week" from DAILY's seeds, more recipes, a photo mode for the fall.
