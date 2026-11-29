#pragma once
// The simulation (GAME_DESIGN 4-11, TECH_SPEC 3): deterministic at 60 Hz, structure of arrays, no allocation after the
// first init. The game, the headless tool, the bots, the bake and the tests all use it. Split by concern:
// world.cpp (the tick, shots, gates, hits), world_enemy.cpp, world_mountain.cpp, world_upgrade.cpp.

#include "core/mathx.h"
#include "core/rng.h"
#include "sim/level.h"

namespace g2::sim {

constexpr int kMaxShots = 3072;
constexpr int kMaxEnemies = 1280;
constexpr int kMaxEvents = 512;
constexpr int kMaxTowers = 8;
constexpr int kMaxMines = 16;
constexpr int kMaxKnights = 36;
constexpr int kMaxDrones = 8;
constexpr int kMaxProjectiles = 160;
constexpr int kMaxStrikes = 40;
constexpr int kMaxPools = 64;
constexpr int kMaxParts = 8;
constexpr int kMaxMoves = 12;
constexpr int kMaxBarrels = 4;
constexpr float kTick = 1.0f / 60.0f;

// ---- shots -----------------------------------------------------------------------------------------------------
enum ShotState : u16 {
    kSsBurn = 1u << 0,      // EMBER on this shot
    kSsStar = 1u << 1,      // LUCKY STAR
    kSsComet = 1u << 2,
    kSsReturning = 1u << 3, // a glaive on its way back
    kSsFragment = 1u << 4,  // SHRAPNEL's (no more fragments from it)
    kSsPrism = 1u << 5,     // a prism from the PRISM SPIRE (no more prisms from it)
    kSsLanded = 1u << 6,
    kSsOrbit = 1u << 7,     // caught by a gravity well
    kSsRally = 1u << 8,     // RALLY's burst: +1 at its next gate
    kSsGolden = 1u << 9,
    kSsDark = 1u << 10,     // an eclipse priest's darkness took half of it
    kSsSpent = 1u << 11,    // used up on an enemy, the mountain or its own splash: no fizzle when it goes
    kSsTurbo = 1u << 12,    // fired under TURBO (four times as fast)
    kSsDrift = 1u << 13,    // fired under DRIFT (half the speed)
};

struct Shots {
    int n = 0;
    float *x = nullptr, *z = nullptr, *xp = nullptr, *zp = nullptr;
    float *vx = nullptr;    // sideways push (fans), decays
    float *vz = nullptr;    // speed up the lane (negative: coming back)
    float *z0 = nullptr;    // where it started (MOMENTUM)
    float *tx = nullptr, *tz = nullptr;  // a lob's landing point, a homing shot's target, an orb's life
    i64 *power = nullptr;
    i64 *power0 = nullptr;  // its power when fired or cloned (SHRAPNEL's fragments)
    u64 *bits = nullptr;    // gates passed
    u32 *flags = nullptr;   // ShotFlag of its kind
    u16 *state = nullptr;   // ShotState
    u8 *kind = nullptr;     // 0 a wisp, else the barrel's UpgradeId
    u8 *aux = nullptr;      // bounces left, phasing left, chains
    u8 *hits = nullptr;     // hits so far (STATIC)
    u8 *chain = nullptr;    // multiply gates passed in a row (CHAINLINK)
    u8 *seed = nullptr;
    i32 *born = nullptr;
    u16 *lastEnemy = nullptr;  // the last enemy it hit (piercing shots hit each once)
};

// ---- enemies ---------------------------------------------------------------------------------------------------
enum EnemyState : u8 { kEsWalk, kEsDash, kEsLeap, kEsBurrowed, kEsSurfaced, kEsStopped, kEsAtGate, kEsFlyingUp, kEsSwoop, kEsDead };
enum EliteTrait : u8 { kElArmored = 1, kElRegrow = 2, kElSwift = 4, kElShielded = 8, kElSplitting = 16 };

struct Enemies {
    int n = 0;
    float *x = nullptr, *z = nullptr, *xp = nullptr, *zp = nullptr;
    float *vx = nullptr;      // sideways (steps in from a door, a crab's walk, knockback)
    float *push = nullptr;    // knockback still to apply (m up the lane)
    float *timer = nullptr;   // the verb's timer
    float *phase = nullptr;   // the verb's phase (animation, phase cycle)
    float *height = nullptr;  // flyers and leapers (view; air while > 0.4)
    float *chill = nullptr;   // seconds of chill left
    float *frozen = nullptr;
    float *burnT = nullptr, *acidT = nullptr;
    float *speedMul = nullptr;  // buffs this tick
    i64 *hp = nullptr, *hpMax = nullptr;
    i64 *shield = nullptr;    // front shield, or a pearl guard's bubble
    i64 *armor = nullptr;     // absolute (x P already)
    i64 *burn = nullptr, *acid = nullptr;  // per second
    i64 *hp2 = nullptr, *hp3 = nullptr;    // a hydra's other heads
    i32 *lastHit = nullptr;   // tick
    i32 *born = nullptr;
    u8 *kind = nullptr, *state = nullptr, *elite = nullptr, *chillN = nullptr, *gen = nullptr, *seed = nullptr, *carry = nullptr;
    u8 *flags = nullptr;      // kEfRevealed, kEfOnPath ...
    i16 *target = nullptr;    // a gate (saboteurs), a tower (hunters), -1 none
    u16 *group = nullptr;     // a phalanx row
};
enum EnemyFlag : u8 { kEfRevealed = 1, kEfHomed = 2, kEfStepping = 4, kEfBuffed = 8, kEfInBubble = 16, kEfSpawnedByWave = 32 };

// ---- the mountain ------------------------------------------------------------------------------------------------
struct Part {
    u8 type = 0;
    float x = 0;      // across the face
    i64 hp = 0, hpMax = 0;
    float timer = 0;  // its job's timer
    bool alive = false;
};

struct ActiveMove {
    MoveDef def;
    float t = 0;     // its timer
    float s = 0;     // a state value (a sweep's position, an on/off phase)
    int i = 0;       // a counter
};

struct Mountain {
    int form = 1;
    i64 hp = 1, hpMax = 1;       // the core (Twin: the left summit)
    i64 hp2 = 0, hp2Max = 0;     // Twin: the right summit
    int stage = 0;               // cracks shown, 0-3
    int phase = 0;               // a Titan's phases begun
    Part parts[kMaxParts];
    int partCount = 0;
    ActiveMove moves[kMaxMoves];
    int moveCount = 0;
    int baseMoves = 0;           // the moves it starts with (the finale's phases replace what came after them)
    float faceZ = 40;           // where shots strike it (the lane's end; less when it walks)
    float walked = 0;
    float driftX = 0;            // a drifting mountain's offset
    i64 bubble = 0, bubbleMax = 0;
    float bubbleT = 0;
    float ringPos = 0;           // the shield ring's turn (m along a loop of the face)
    int prismLit = 0;
    bool shellOpen = true;
    bool shadowReal = true;      // Shadow twin: is the left one real
    int layer = 0;               // Layered keep: walls broken
    float layerHitT = -1;
    float gravity = 1;           // +1 pull, -1 push
    bool inhale = false;
    float lastHitT = -10;
    int mirageReal = 0;          // which copy is real
    float mirageRevealT = -10;   // LIGHTHOUSE showed the real one at this time
    i64 forgeCarry = 0;          // the forge gate's carry
    float gearOffset = 0;        // the Grand Engine's gears slide every gate
    bool walking = false;
    float loseZ = 0;             // a walking mountain that reaches this line wins (0: none)
};

// ---- the player's side ----------------------------------------------------------------------------------------
struct Tower {
    u8 kind = 0;       // UpgradeId (0: empty)
    float x = 0, z = 0;
    float pips = 0, pipsMax = 0;
    float cool = 0;
    float angle = 0;   // a lighthouse's sweep, a laser's ramp
    float rebuild = 0;
    float life = 0;    // a power-up's tower: seconds left (0: it stays)
    i16 target = -1;
};

struct Mine {
    float x = 0, z = 0;
    float armIn = 0;  // seconds until armed
};

struct Ally {
    float x = 0, z = 0;
    float hp = 0, hpMax = 0;
    float cool = 0;
    float respawn = 0;
    bool alive = false;
};

struct Projectile {  // the enemy's
    float x = 0, z = 0, vx = 0, vz = 0;
    float tx = 0, tz = 0;
    u8 kind = 0;      // 0 spit, 1 shell, 2 bolt, 3 nest bolt
    i8 tower = -1;    // the tower it flies at (-1: the lantern, -2: a point on the stream)
    float pips = 1;
    bool alive = false;
};

enum StrikeKind : u8 { kStLava, kStLightning, kStShell, kStMeteor, kStAvalanche, kStIcicle };
struct Strike {
    float x = 0, z = 0, r = 1.5f;
    float warn = 0;   // seconds left before it lands
    u8 kind = 0;
    bool alive = false;
};

enum PoolKind : u8 { kPoolLava, kPoolAcid, kPoolFrost, kPoolTimeMine, kPoolSpore, kPoolCrater, kPoolTrail };
struct Pool {
    float x = 0, z = 0, r = 1;
    float life = 0;
    u8 kind = 0;
    bool alive = false;
};

// ---- input and events -------------------------------------------------------------------------------------------
struct Input {
    float aimX = 0;
    bool firing = false;
    bool ability = false;  // PULSE pressed this tick (a second finger, the HUD's button)
    bool charge = false;   // OVERCHARGE held (the HUD's CHARGE button, Shift): the fire stops and charges a comet
};

enum EventType : u8 {
    kEvFire,          // a = lanterns
    kEvBarrelFire,    // a = upgrade
    kEvGatePass,      // a = gate, b = passes this tick, v = the factor (x mean)
    kEvGateDiv,       // a = gate, b = shots snuffed
    kEvGateMath,      // a = gate, b = 1 when it made a shot weaker, v = a shot's power after it, in units of P
    kEvGateReveal,    // a = gate
    kEvGateChange,    // a = gate, b = 0 flip, 1 corrupted, 2 healed, 3 jammed, 4 eaten, 5 frozen, 6 golden, 7 root, 8 a hazard comes, 9 it goes
    kEvReservoir,     // a = gate, b = wisps poured this tick
    kEvHit,           // a = enemy kind, b = how (0 hurt, 1 armour, 2 shield, 3 null, 4 absorb, 5 reflect, 6 bubble)
    kEvKill,          // a = kind, b = elite, v = its full health
    kEvSplash,        // a = upgrade, b = radius in cm
    kEvChain,         // x,z to x2,z2; a = upgrade
    kEvBeam,          // x,z to x2,z2; a = upgrade (railgun, laser, lighthouse, airstrike)
    kEvSpawn,         // a = kind (big ones and summons), b = elite
    kEvEnemyAct,      // a = kind, b = what (0 dash, 1 leap, 2 blink, 3 summon, 4 spit, 5 burrow, 6 surface, 7 bolt, 8 drop, 9 split, 10 heal, 11 repair)
    kEvPool,          // a = PoolKind, b = radius cm
    kEvStrikeWarn,    // a = StrikeKind, b = radius cm
    kEvStrike,        // a = StrikeKind, b = radius cm
    kEvMountainHit,   // v = damage this tick, x = mean x
    kEvMountainStage, // a = 1, 2, 3 (75, 50, 25%)
    kEvMountainPhase, // a = the phase begun
    kEvMountainMove,  // a = MoveType, b = 0 starts / 1 ends
    kEvPartHit,       // a = part, v = damage
    kEvPartDown,      // a = part
    kEvCoreHit,       // a = pips, b = enemy kind
    kEvWin,
    kEvLose,
    kEvGeodeAppear,   // a = geode
    kEvGeodeHit,      // a = geode, v = damage
    kEvPlateHit,      // a = geode, v
    kEvPlateBreak,    // a = geode
    kEvGeodeOpen,     // a = geode, b = upgrade
    kEvGeodeLost,     // a = geode
    kEvRingCharge,    // a = ring, v = charge added
    kEvRingOpen,      // a = ring, b = upgrade
    kEvUpgrade,       // a = upgrade, b = its rank now
    kEvPowerUp,       // a = power-up, v = its seconds
    kEvNova,          // NOVA's ring round the lantern
    kEvPulse,         // PULSE: the wave of light from the lantern
    kEvBank,          // OVERCHARGE banking: v = the share banked (of 100)
    kEvComet,         // OVERCHARGE loosed: v = its power
    kEvCombo,         // the combo reached a step: a = its count
    kEvComboBreak,    // a bite broke the combo: a = what it was
    kEvFormula,       // a formula row completed: a = the row, b = shots through it this tick
    kEvWave,          // a = wave, b = kind, v = count
    kEvTowerFire,     // a = tower slot, x,z from, x2,z2 to
    kEvTowerHit,      // a = tower slot
    kEvTowerDown,     // a = tower slot
    kEvTowerUp,       // a = tower slot, b = kind
    kEvAlly,          // a = upgrade, b = what (0 smash, 1 knights out, 2 drone shot, 3 phoenix pass, 4 phoenix dive, 5 golem down)
    kEvPower,         // a = upgrade (meteor lands, airstrike, tidal surge, singularity opens, time warp)
    kEvBlessing,      // a = upgrade
    kEvTideMark,      // v = the mark
    kEvBarrierHit,    // a = barrier, v
    kEvBarrierBreak,  // a = barrier
    kEvBarrierRise,   // a = barrier
    kEvMineBoom,      // a = mine
    kEvSpikeHit,      // a = bites left
    kEvShotErased,    // a = how many this tick (fields, strikes, lava)
    kEvConvert,       // a = shots turned to glooms
    kEvDawn,
};

struct Event {
    u8 type;
    float x, z, x2, z2;
    i32 a, b;
    i64 v;
};

enum class Result : u8 { None, Win, Lose };

class World {
public:
    World() = default;
    ~World();
    World(const World&) = delete;
    World& operator=(const World&) = delete;

    void init(const LevelDef& def, u64 noiseSeed = 0);
    void tick(const Input& in);
    u64 hash() const;
    float time() const { return float(tickCount) * kTick; }

    // ---- queries for the view, bots and screens
    float lanternX(int k) const;
    int lanternCount() const;
    float aimMin() const;
    float aimMax() const;
    float fireRate() const;
    i64 wispPower() const;
    float shotRadius(int i) const;
    float enemyRadius(int i) const;
    bool enemyAir(int i) const;     // above the stream now
    bool enemyPhased(int i) const;
    bool enemyHidden(int i) const;  // stealth, not yet seen
    float goalLeft() const;         // the share of the goal still to go
    // An upgrade's rank: its own, or rank I while a boost orb's time runs.
    int rank(int upgrade) const {
        if (upgrade <= 0 || upgrade >= kUCount) return 0;
        return ranks[upgrade] ? ranks[upgrade] : (tickCount < boostUntil[upgrade] ? 1 : 0);
    }
    void grantBoost(int upgrade, float seconds = kBoostSeconds);  // rank I for that long (more time if one runs)
    // A power-up (content.h): its own effect while pw() holds, or an upgrade lent for its seconds.
    bool pw(int p) const { return p > 0 && p < kPowerUps && tickCount < pwUntil[p]; }
    // TURBO and DRIFT: the speed the lantern's wisps leave at, times tune.wispSpeed (a wisp keeps it to the end)
    float wispSpeedK() const { return (pw(kPwTurbo) ? 4.0f : 1.0f) * (pw(kPwDrift) ? 0.5f : 1.0f); }
    void grantPower(int p);
    void pulse();  // the active ability (PROGRESSION 2), if charged
    // The combo (PROGRESSION 2): a shot's chain is the good gates it passed in a row; it hits harder by a tenth a gate,
    // to twice at ten.
    float comboK(int i) const { return 1.0f + 0.1f * float(s.chain[i] < 10 ? s.chain[i] : 10); }
    i64 applyMath(int kind, int g, i64 p) const;  // a calculator gate on one shot's power (GateKind)
    // An upgrade's row index (its rank, I..III; the rows hold three) and the strength ranks IV and V add in ENDLESS.
    int ri(int upgrade) const { return clampv(rank(upgrade) - 1, 0, 2); }
    float over(int upgrade) const { return 1.0f + 0.4f * float(maxv(0, rank(upgrade) - 3)); }
    // MOMENTUM: shot i's power grows with the metres it has flown past the first ten
    float momentumK(int i) const;
    float gateFactorShown(int g) const;  // the factor on its label now (with KINDLE, GOLDEN TOUCH, sabotage)
    int gateKindNow(int g) const;
    float gateHwNow(int g) const;
    bool gateWorking(int g) const;
    float shotSpeedFactor(float x, float z) const;  // fields: ice, tide, gravity, time mines
    float enemySpeedFactor() const;
    bool timeWarped() const { return tickCount < warpUntil; }

    // Grants an upgrade (a geode, a ring, a carrier, ENDLESS's draft): its rank rises (to rankMax).
    void grant(int upgrade);
    int rankMax = 3;  // 5 in ENDLESS

    // Switches for the bake and the tests.
    bool noDamage = false;      // nothing hurts the mountain or the core
    bool enemyOff = false;
    float enemyScale = 1.0f;    // multiplies the enemy's flow and wave sizes (the margin probe)
    // The share of the lantern's wisps lost as they leave (the bake's "missed shots": PROGRESSION 6), spread evenly
    float missRate = 0;
    float missAcc = 0;
    bool wrap = false;

    LevelDef def;
    int tickCount = 0;
    float launcherX = 0;
    float shotCredit = 1;
    bool firing = false;
    bool charging = false;  // OVERCHARGE held this tick
    Shots s;
    Enemies e;
    Mountain m;

    // gates as they are now
    float gateX[kMaxGates] = {}, gateHw[kMaxGates] = {};
    i64 gateCarry[kMaxGates] = {};
    // A calculator gate's buffer: the shots it has taken this second (its x) and the tick the second began
    i64 gateBatchN[kMaxGates] = {};
    i32 gateBatchStart[kMaxGates] = {};
    i32 gateK[kMaxGates] = {};       // its factor now (charge, countdown)
    u8 gateKind[kMaxGates] = {};     // its kind now (mystery revealed, flip)
    i64 gateFill[kMaxGates] = {};    // charge: power through it; countdown: shots through it; reservoir: wisps left
    i32 gateSabotage[kMaxGates] = {};  // the enemy holding it (-1 none); its mode in gateSabMode
    u8 gateSabMode[kMaxGates] = {};  // 0 corrupt, 1 jam, 2 eat
    float gateEatT[kMaxGates] = {};
    u8 gateGone[kMaxGates] = {};     // eaten
    i32 gateOffUntil[kMaxGates] = {};  // roots, frozen rows
    i32 gateCorruptUntil[kMaxGates] = {};  // the citadel's flip
    i32 gateGoldUntil[kMaxGates] = {};
    u8 gateRevealed[kMaxGates] = {};
    i64 gatePassTotal[kMaxGates] = {};  // shots through it (the saboteurs' target)
    // other lane objects
    i64 barrierHealth[kMaxBarriers] = {};
    float barrierShift[kMaxBarriers] = {};
    float snufferX[kMaxSnuffers] = {};
    u8 geodeState[kMaxGeodes] = {};
    float geodeX[kMaxGeodes] = {}, geodeZ[kMaxGeodes] = {};
    i64 geodeHp[kMaxGeodes] = {}, geodeShield[kMaxGeodes] = {};
    u8 ringState[kMaxRings] = {};    // 0 waiting, 1 up, 2 opened
    i64 ringCharge[kMaxRings] = {};
    int waveDone[kMaxWaves] = {};
    // the player's side
    u8 ranks[kUCount] = {};
    i32 boostUntil[kUCount] = {};  // the tick a boost orb's upgrade ends
    i32 pwUntil[kPowerUps] = {};   // the tick each power-up's own effect ends
    i32 pwFired = 0;               // wisps fired while COMET TRAIN runs
    int comboShown = 0;            // the best chain in play (the HUD's combo)
    float pulseCharge = 1;         // PULSE: 0-1, full is ready
    float bankT = 0;               // OVERCHARGE: seconds of fire charged (3: full)
    i64 bank = 0;                  // OVERCHARGE: the power charged
    i8 formulaLast[kMaxGates] = {};  // the formula row a gate ends (-1: none)
    float novaT = 0;               // NOVA's next ring
    i64 damageBy[kUCount] = {};      // damage dealt by each upgrade this level (0: plain wisps)
    float upgradeT[kUCount] = {};    // each upgrade's own timer
    u8 barrels[kMaxBarrels] = {};
    int barrelCount = 0;
    float barrelCredit[kMaxBarrels] = {};
    Tower towers[kMaxTowers];
    Mine mines[kMaxMines];
    int mineCount = 0;
    float spikeHp = 0, spikeHpMax = 0;
    Ally golems[2];
    Ally knights[kMaxKnights];
    float droneAngle = 0, droneCool[kMaxDrones] = {};
    float phoenixT = -1;             // the firebird's pass, 0-1 (-1: not out)
    float overdriveUntil = 0;
    i32 warpUntil = 0;               // TIME WARP
    float singX = 0, singZ = 0;
    i32 singUntil = 0;
    float rallyUntil = 0;
    i64 faceBurn = 0;                // EMBER: the fire left on the mountain's face, burning out over a few seconds
    u32 staticHits = 0;              // STATIC: every Nth hit of the stream sparks
    bool goldArmed = false;          // GOLDEN TOUCH: the next gate the stream passes turns gold
    float fireSlowUntil = 0;         // a frost spitter's glob hit the lantern
    i64 enemyArmorBonus = 0;         // totems and ENDLESS's curse (x P already): added to every enemy's armour on a hit
    float enemySpeedBonus = 1;       // totems and ENDLESS's curse: every enemy's speed
    i64 runArmor = 0;                // ENDLESS's curses for the stage (the game sets them after init; the mountain's tick
    float runSpeed = 1;              // starts the bonuses from them each tick, the totems on top)
    float enemyRegenBonus = 0;       // totems: a share a second
    u8 waveEliteBonus = 0;           // the Throne of Ash
    // the enemy's side
    Projectile proj[kMaxProjectiles];
    Strike strikes[kMaxStrikes];
    Pool pools[kMaxPools];
    int core = 10, coreMax = 10;
    Result result = Result::None;
    int endTick = -1;

    // totals: the bake, the result screen
    i64 produced = 0, delivered = 0, spent = 0, cancelled = 0;
    i64 tide = 0, peakTide = 0;
    int peakShots = 0, peakEnemies = 0;
    int kills = 0;
    float lowestEnemyZ = 1e9f;
    bool coreHit = false;
    int pipsLostTo[kEKindsTotal] = {};
    int upgradesOpened = 0, upgradesShown = 0;

    Event events[kMaxEvents];
    int eventCount = 0;
    // Shots that died this tick on anything but an enemy or the mountain (a wall, a snuffer, lava, a strike, a trap
    // gate, a geode…): where, for the view's puff (the owner: "missing VFX for bullet destruction for hitting some
    // objects")
    static constexpr int kMaxFizzles = 32;
    float fizzleX[kMaxFizzles] = {}, fizzleZ[kMaxFizzles] = {};
    u8 fizzleKind[kMaxFizzles] = {};
    int fizzleCount = 0;

    // ---- internals shared by the parts of World (world_*.cpp)
    void addEvent(u8 type, float x, float z, i32 a = 0, i32 b = 0, i64 v = 0, float x2 = 0, float z2 = 0);
    int spawnEnemy(int kind, float x, float z, int elite = 0, int gen = 0);
    void killEnemy(int i, int byUpgrade);
    // A shot's power given to enemy i (GD 7.1): returns the power the shot loses. `upg` books the damage.
    i64 hitEnemy(int i, i64 power, u32 sflags, int upg, float fromX, float fromZ, bool phasing);
    void damageEnemy(int i, i64 dmg, int upg, bool pierceArmor = true);  // splash, towers, powers
    void splash(float x, float z, float r, i64 power, u32 sflags, int upg, int skip = -1);
    void chain(int from, i64 power, int jumps, float range, int upg);
    int nearestEnemy(float x, float z, float range, bool air, int skip = -1) const;
    int toughestEnemy(float x, float z, float range, bool air) const;
    int densestEnemy(float range, float* outX, float* outZ) const;
    int emitShot(float x, float z, i64 power, int kind, u32 sflags, float speed);
    void spendPips(int pips, int kind);
    void strike(float x, float z, float r, float warn, int kind);
    void addPool(float x, float z, float r, float life, int kind);
    void raiseWall(float z, float x0, float x1, i64 hp, float amp, float period);
    void gateSetSabotage(int g, int enemy, int mode);

private:
    // world.cpp
    void allocate();
    void fire();
    void moveShots(float dt);
    void gates();
    void lane();
    void shotsHitEnemies();
    void shotsHitMountain();
    void removeDeadShots();
    void finish();
    void buildGrid();
    void separate();
    int cellOf(float x, float z) const;
    // world_enemy.cpp
    void enemiesSpawn(float t);
    void enemiesThink(float dt);
    void enemiesMove(float dt);
    void enemiesStatus(float dt);
    void enemiesBite();
    void removeDeadEnemies();
    void spawnWave(int w);
    void projectiles(float dt);
    // world_mountain.cpp
    void mountainInit();
    void mountainTick(float dt);
    void mountainThresholds();
    void addMove(const MoveDef& d);
    i64 mountainTake(float x, i64 power, u32 sflags, int upg, bool* reflected);
    void strikesTick(float dt);
    void poolsTick(float dt);
    // world_upgrade.cpp
    void upgradesInit();
    void barrelsFire(float dt);
    void towersTick(float dt);
    void alliesTick(float dt);
    void powersTick(float dt);
    int placeTower(int kind);  // the socket, or -1
    void blessing(int kind);
    void onKill(int i, int upg);

public:
    // grid (shared with the upgrade and enemy parts)
    static constexpr float kCell = 1.0f;
    static constexpr int kGridW = 12;      // x in [-6, 6]
    static constexpr int kGridMaxH = 64;   // z in [-4, 60]
    int gridH_ = 0;
    int* sStart_ = nullptr;
    int* sOrder_ = nullptr;
    int* eStart_ = nullptr;
    int* eOrder_ = nullptr;

    Rng rng_;
private:
    float owed_ = 0;
    float packT_ = 0, lineT_ = 0;
    int doorNext_ = 0;
    int tideMark_ = 0;
    int capS_ = 3000, capE_ = 1200, reserve_ = 64;
    float smooth_ = 0.3f, fanKeep_ = 0.97f;
    float geodePrevZ_[kMaxGeodes] = {};
    int* cursor_ = nullptr;
    float *pushX_ = nullptr, *pushZ_ = nullptr, *sx_ = nullptr, *sz_ = nullptr, *sr_ = nullptr;
    bool allocated_ = false;
};

float easedWave(float p);  // -1 .. 1, eased at the turns (no sine in the tick)
float gateXAt(const Gate& g, float t);
float gateHwAt(const Gate& g, float t);
float planFlow(int plan, float t, float T);
// Deterministic sine and cosine (a polynomial; the same bits everywhere with -ffp-contract=off).
float dsin(float a);
float dcos(float a);

}  // namespace g2::sim
