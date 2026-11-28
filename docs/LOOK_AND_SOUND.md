# GLOWTIDE 2 — Look and sound

The brief for the art lead (PLAN 3) and the bar the owner set. The art lead owns every visual and audio decision inside
section 7's constraints and records its choices in `docs/ART_LOG.md`. Facts in this document (the owner's words,
budgets, formats, counts) are fixed; everything about taste is the art lead's.

---

## 1. The bar (the owner's words, 2026-11-27)

"Massively upgraded objects, actors, graphics, visuals, audio, particle effects (effort level: Crysis 10/10. See
Squadrant, Crumbkins). Glowtide 1 was a very simple game (1/10 in visual effort)." Then: "you can also add Lightwell and
Raveform to your visual/audio reference too." And for the screens: "amazing UI and UX but still simple."

The owner's references, on this PC:

| Game | Look at | What it shows |
|---|---|---|
| SQUADRANT | `..\Squadrant\docs\concept\look_B_animated.png` (the target the owner picked), `look_B_clean.png`, `docs\concept\sheet_worlds.jpg`, `captures\w3_3.1.png` (in-engine) | Lit 3D like an animated feature: real shadows, saturated light, bloom, sparks, flying debris, readable chunky silhouettes, glowing pickups |
| KITTEN SNACKS (folder `Crumbkins`) | `..\Crumbkins\docs\img\target_world1.jpg` ... `target_world5.jpg`, `kittens_fur.jpg`, `ui_kit.jpg` | Soft tactile stylized 3D, materials you want to touch, warm light, a clean friendly UI kit |
| LIGHTWELL | `..\Lightwell\docs\concept\concept_gameplay.png` | Neon glass with depth, reflections under the play area, sparkles, a dark field that makes light sing |
| RAVEFORM | `..\Raveform\docs\` and its captures; the game itself | Neon vector energy, rhythm in every pulse, generative music that rises with the action |
| GLOWTIDE | `..\Glowtide\docs\concept\concept_gameplay.png` | The layout and the idea (lantern, causeway, gates, a crowd of light, the enemy's base). Everything about its finish is what this game replaces |

---

## 2. Principles

1. **Light is the hero.** The player's tide is living light: thousands of warm motes that read as creatures, not dots.
   The flood lights what it touches (the light map, TS 5.7); gates are glass that the flood makes glow; the fall of a
   mountain is dawn.
2. **Real materials, lit.** Stone, ice, basalt, brass, coral, glass: shaded, shadowed, with baked occlusion and rim
   light. Nothing flat.
3. **Scale.** The mountain is colossal: it rises out of frame above the lane's end. Titans are bigger still and enter
   with a camera move.
4. **Readable first, then beautiful.** GD 15's rules bind: numbers on top and outlined, silhouettes by family, effects
   dim under labels, the player's warm against the enemy's dark. A frame full of everything still reads at arm's length
   on a 6-inch phone.
5. **Every world its own.** Palette, grade, sky, weather, materials, music: a screenshot names its world.
6. **Things change visibly when the game changes.** An upgrade bolts onto the lantern or rises from the lane; an enemy
   wears its trait (armour plates, a shield, a glow for regen, a halo for an elite); a mountain shows its damage.
7. **Original.** No other game's characters, shapes, names, sounds or interface.

### 2.6 Type

Display and UI type from a font already on this PC (no download without the owner's yes): Roboto Black from the
Android SDK (`platforms\android-29\data\fonts\`, GLOWTIDE's), or SQUADRANT's stencil vector font, or another the art
lead finds on the PC with a licence that allows shipping. Numbers are the most important type in the game: big, bold,
tabular, outlined, with a glow.

---

## 3. Worlds

CT 6 gives each world's land, sky, accent and music mood. The art lead turns each into a look row
(`design/worlds.json`: palette, grade, fog, sun, sky, weather, props, lane material) and a kit. World 1 is the look
target (P1); the others follow a world ahead of the code.

---

## 4. The asset list

Counts are what the game needs; how each looks is the art lead's.

### 4.1 Shared (pack A1, with world 1)

| Asset | Notes |
|---|---|
| The lantern | The player's cannon-lamp on its rail; 10 pip lights; idle, fire, recoil, hit, gain-an-upgrade animations; four can stand side by side |
| 12 barrel attachments | One per BARREL upgrade (CT 2), each a part that bolts onto the lantern with its own fire animation and muzzle effect; any four together must read |
| 8 towers | One per TOWER upgrade; rise-from-the-lane, fire, hit, destroyed, rebuild |
| 4 allies | Golem, knight, drone, phoenix: animated |
| Shots | The wisp in five power tiers (GD 4.3); each BARREL's ammunition (cannonball, dart, shard, pellet, glob, disc, bolt, rocket, saw, beam, shell, orb) with its trail |
| Gates | Eight kinds (CT 1): frames, glass, labels' plates; ×20 and above more ornate; their hit, pass, burst and crack states |
| Lane objects | Barrier, bumper, snuffer, sliding wall, side door, current, portal pair, armory ring, reservoir tank |
| Geodes | Plain, shielded, choice pair, vault, runner; the opening; an icon socket showing the upgrade inside |
| Effects | The effect atlases (fire, smoke, spark, flash, shard, ring, dust, splash, glow, motes, weather) and the effect recipes for every event of GD 16 and every upgrade |
| UI kit | Panels, buttons (normal, pressed, disabled), icons for the 50 upgrades (family colours, rank pips), the 50 enemies and 50 mountains (Armory tiles), stars, crown, pips, banners, cards, the update pill; the app icon (adaptive layers) and the browser's icons |

### 4.2 Enemies (five a world)

Fifty kinds (CT 3). Swarm kinds as VAT meshes with impostor atlases (TS 5.4), big kinds as rigid-part meshes with clips
(TS 5.3). Each needs: walk or move, its verb's action (charge, leap, shoot, summon, sabotage...), hit flash, death, and
its traits visible (armour, shield, bubble, phase, stealth shimmer, absorb swell, null void, reflect sheen). Elite rims
and trait marks are shared.

### 4.3 Upgrades in action

Each of the fifty needs its moment on the lane: the barrel's fire and ammunition, the tower's attack, the ally's
moves, the charm's mark on every shot (embers, phase shimmer, star shots, static crackle), the gatecraft's change on the
gates (kindled, purified, golden, widened, chained), the power's strike (meteor, jets, tidal wave, black hole, slowed
time), the blessing's burst. A player must tell which upgrade did what from the picture.

### 4.4 Mountains (five a world)

Fifty (CT 4): each a chunked model (40-120 chunks, four damage states, emissive cracks, TS 5.6) in its world's style,
its parts as separate meshes (caves, nests, vents, pylons, totems, docks, forges, gears, mirrors...), the part's
working and destroyed looks, and the fall's choreography (which chunks go when). Titans also get an entrance and three
phase looks (five for THE GLOOMHEART).

### 4.5 Worlds

Per world: the lane's material set (up to four layers), props in three depth layers, the sky (gradient, clouds, sun or
moon, its feature: aurora, nebula, lightning, caustics...), weather particles, the grade, the decal set (scorch,
frost, acid, lava cooling, cracks in the world's look).

---

## 5. Sound

### 5.1 The bar

RAVEFORM and LIGHTWELL set it: music that rises with the action and plays in time with it; every action with a sound
that has weight; a flood that sounds like a flood, not like a thousand clicks. SQUADRANT's sample pack (made with
`..\Squadrant\tools\audio\make_sfx.py`) shows the method on this PC: sounds synthesized and processed offline by
Python into WAV files.

### 5.2 Music

Played by LIGHTWELL's band (TS 7.3) from song data: per world a song with intensity layers (calm, building, full
flood, Titan), ten Titan variants, a menu theme, ENDLESS's theme that climbs with the stage. Each world's song is in a
key and scale the pop ladder can sit on. The fall of a mountain resolves a cadence.

### 5.3 The pop ladder

GLOWTIDE's idea, grown: every gate a shot passes sounds a note from the band's current chord (TS 7.3), rising with
the factor; ×20 and above sound a chord; ÷ sounds a falling, muted note; heavy gates a deep strike. At most 16 notes a
second (TS 7.2): the flood becomes an arpeggio in key.

### 5.4 Effects

Every event in GD 16 and every upgrade, enemy and mountain verb has a sound. Families: gates (pass, burst, divide,
heavy, reservoir, mystery reveal, flip, charge, countdown), shots (per BARREL: fire, flight where it matters, impact),
impacts by material (flesh-of-gloom, armour ping, shield, bubble, stone, ice, metal, glass), enemies (a voice per kind:
spawn, verb, death), the mountain (hit bed, crack, part destroyed, strike warnings, each verb, the fall, the Titans'
roars and phase changes), towers and allies, powers and blessings, the core (pip lost, last pip warning), UI (tap,
back, card, star, crown, result, draft pick). Crowd sounds are beds scaled by count (TS 7.2), never one voice a unit.

### 5.5 Mix

Short-term loudness in play −14 LUFS ±2, true peak below −1 dBFS (`tools\wav_metrics.py`); music ducks under big
moments; nothing harsh above 8 kHz in sustained beds. The owner judges on a phone (PC runs are silent).

### 5.6 As built (2026-11-28, after the owner found the first build sounding like GLOWTIDE 1)

Nothing of GLOWTIDE 1's sound is left. Not LIGHTWELL's band either (that is RAVEFORM's club sound): GLOWTIDE 2 has its
own, cinematic and wide.

- **The band** (`src/audio/band.cpp`), live on the audio thread. Songs: DAWNREACH D lydian 104, EMBERDEEP E phrygian
  112, FROSTVEIL B dorian 96, VERDANT HOLLOW G mixolydian 100, STORMCROWN C minor 120, SUNKEN REEF A flat major 92,
  PRISM DUNES A phrygian dominant 108, BRASSWORKS B flat dorian 116, VOIDMARCH C sharp minor 88, GLOOMHEART D harmonic
  minor 124; each with eight bars of chords (triads with an added ninth or their seventh), a Titan variant in a darker
  mode, an arpeggio, a groove and a two-bar motif. Voices: the aurora pad (detuned saws; its filter opens with the
  tide), the prism (two-operator FM glass, each world its own colour; a dotted-eighth ping-pong delay), the bass (sub
  and saw, ducked by the kick), drums (kick with a knock, snare, hats, toms, crash and a swell into each eight bars),
  the beacon lead (the motif at a full flood) and the Titans' brass and taiko.
- **The tide's layers**: HUSH the pad alone; calm the pad and the arpeggio on quarters; then the bass (0.12), the kick
  (0.28), the hats (0.38), the snare (0.5), the arpeggio on sixteenths (0.58), fills (0.62), the motif (0.78). A Titan
  plays at 0.55 at least.
- **The pop ladder**: every gate pass sends a rung (its row and factor) to the band; on the next thirty-second the loudest
  waiting one sounds as a prism bell from the chord the band is on (x20 and up: three notes; a divide: muted, an octave
  down; a heavy gate: a deep strike). While the flood plays them, the band's arpeggio steps back to quarters.
- **The flood bed**: two band-passed rushes of air wandering apart (left, right) and a glitter of pings on the chord,
  growing with the stream's size; the lantern's droplet only while the stream is small.
- **One-shots** (`src/audio/synth.cpp`): 32 layered recipes (sweeps, FM, filtered noise, grit, glitter, bubbles,
  saw stacks, saturation), each with its voice limit and reverb send; the tonal ones (win chord, stars, tink, geode,
  chime, horn, lose) move into the song's key. Hits by material: the gloom's wet tap, armour's ring, a shield's hum,
  the null's swallow, a bubble's splash. The mountain: a stone thump per hit, a crack with grit and a creak at each
  threshold, the chunks landing (debris), the fall's rumble.
- **The mix**: one hall (an eight-line feedback delay network, 2.4 s) for everything; the master glues (2.5:1 over
  −14 dBFS), adds the lows' harmonics above 170 Hz for phone speakers, and limits under −1 dBFS. Renders: the flood
  −11.4 LUFS, the music alone −15 to −16, a Titan −13.6, true peaks −1.4 dBTP or lower.

---

## 6. Packs and their order

The art lead works one pack ahead of the code; the executor verifies each (`g2_check.py`, pictures, budgets) and wires
it in; a missing piece is a placeholder (PLAN 3).

| Pack | Contents | Needed by |
|---|---|---|
| A0 | The look target: one portrait frame of world 1 in play (rendered in Blender at 1080×2400), with a HUD mock; the palette and grade numbers | P1 (owner gate) |
| A1 + S1 | Shared assets (4.1) and world 1 complete: 5 enemies, 5 upgrades' looks, 5 mountains, the land; world 1's sounds and song, the UI sounds, the pop ladder | P1-P4 |
| A2-A5 + S2-S5 | Worlds 2-5 (4.2-4.5 for each) and their sounds and songs | P6 |
| A6 + S6 | ENDLESS's look (stage glide, draft and curse cards) and theme | P7 |
| A7-A11 + S7-S11 | Worlds 6-10 | P8 |
| A12 | Polish: the Armory's presentation, the world map, transitions, the icon's final | P9 |

---

## 7. Constraints (fixed)

- **Performance** (TS 10): the Motorola at Low is the gate. Budgets a world: lane and land under 120,000 triangles in
  view; a swarm kind 150-400 triangles (LOD 2 about 60); a big enemy 2,000-6,000; a mountain 30,000-60,000 across its
  chunks; a Titan up to 90,000. Textures at most 1024² (effect atlases 2048²), few per world. A VAT at most 256 frames
  × 512 vertices.
- **Formats** (TS 9.3): `.g2m`, `.g2a`, `.g2v`, PNG, 16-bit mono 48 kHz WAV, the band's song JSON. Every file passes
  `tools\art\g2_check.py`.
- **Sizes** (TS 9.4): a world's part of the pack at most 8 MB; shared at most 30 MB.
- **Readability** (GD 15) and **flash safety** (GD 18, the flash audit TS 11).
- **No downloads** of assets, fonts, samples or tools without the owner's yes (PLAN 0.6). Blender 5.2, Python (numpy,
  PIL) and the existing generators on this PC are the tools.
- **PC runs are silent** (audio is judged from offline renders and on phones) and on 4 cores (Blender with `-t 4`).
- **Original** (PLAN 0.5).
- The art lead never edits code, never commits, never pushes (PLAN 3).
