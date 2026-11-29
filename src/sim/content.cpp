#include "sim/content.h"

namespace g2::sim {

// clang-format off
// name, line, family, world, rate[3], power[3], radius, speed, flags, extra[3] (docs/CONTENT.md 2; the verbs in
// world_upgrade.cpp say what each number means for each family).
const UpgradeDef kUpgrades[kUCount] = {
    {"WISP", "The lantern's light", kFamLantern, 0, {0,0,0}, {0,0,0}, 0, 0, 0, {0,0,0}},
    // ---- world 1
    {"TWIN LANTERN", "Another lantern pours beside yours", kFamLantern, 1, {0,0,0}, {0,0,0}, 0, 0, 0, {2,3,4}},
    {"QUICKFIRE", "The lantern fires faster", kFamLantern, 1, {1.8f,2.4f,3.0f}, {0,0,0}, 0, 0, 0, {0,0,0}},
    {"SENTRY TURRET", "A turret guards the low lane", kFamTower, 1, {10,10,15}, {0.5f,0.5f,0.5f}, 16, 30, kSfAir, {1,2,2}},
    {"CANNON", "Cannonballs that burst on crowds", kFamBarrel, 1, {1.2f,1.6f,2.0f}, {10,10,10}, 1.4f, 6, kSfSplash, {1,1,1}},
    {"WARD", "The core heals; a ring pops the near enemies", kFamBlessing, 1, {0,0,0}, {20,20,20}, 14, 0, 0, {4,4,4}},
    // ---- world 2
    {"RADIANT", "Every shot is heavier", kFamLantern, 2, {0,0,0}, {2,3,4}, 0, 0, 0, {0,0,0}},
    {"EMBER", "Hits set enemies burning", kFamCharm, 2, {0,0,0}, {0.4f,0.5f,0.6f}, 1, 0, 0, {0,0,1}},
    {"TUNGSTEN", "Darts that punch through armour", kFamBarrel, 2, {3,4,5}, {3,3,3}, 0, 16, kSfPierceArmor | kSfResist, {0.5f,0.5f,0.5f}},
    {"MINEFIELD", "Mines wait in the middle lane", kFamTower, 2, {3,3,3}, {10,12,14}, 3, 0, 0, {8,12,16}},
    {"COMET", "A comet with five seconds of light", kFamBlessing, 2, {0,0,0}, {5,5,5}, 0, 9, 0, {0,0,0}},
    // ---- world 3
    {"FROST LANCE", "Ice shards that slow and freeze", kFamBarrel, 3, {3,3.5f,4}, {2,2,2}, 0, 11, kSfChill | kSfAir, {1.5f,1.5f,2.5f}},
    {"KINDLE", "Multiply gates count more", kFamGatecraft, 3, {0,0,0}, {1.15f,1.3f,1.5f}, 0, 0, 0, {0,0,1}},
    {"SPIKE BARRICADE", "A thorn wall holds the low lane", kFamTower, 3, {0,0,1}, {6,8,10}, 0, 0, 0, {40,60,60}},
    {"FANFIRE", "The lantern fires a fan", kFamLantern, 3, {3,5,7}, {0,0,0}, 10, 0, 0, {0,0,0}},
    {"SCATTERGUN", "Close bursts of pellets", kFamBarrel, 3, {1.5f,1.5f,2}, {0.25f,0.25f,0.3f}, 22, 13, kSfCone | kSfAir, {8,10,10}},
    // ---- world 4
    {"ACID SPITTER", "Globs that eat armour", kFamBarrel, 4, {2,2,2}, {3,3,3}, 1, 9, kSfAcid, {2,4,4}},
    {"PURIFY", "Divide gates weaken", kFamGatecraft, 4, {0,0,0}, {0,0,0}, 0, 0, 0, {1,2,3}},
    {"SHRAPNEL", "Spent shots burst into fragments", kFamCharm, 4, {3,4,5}, {0.35f,0.35f,0.35f}, 0, 9, 0, {0,0,0}},
    {"GLAIVE", "Discs that fly out and back", kFamBarrel, 4, {1,1.4f,1.4f}, {8,8,8}, 0, 10, kSfReturn, {22,22,28}},
    {"METEOR CALL", "Meteors fall on crowds", kFamPower, 4, {7,5,4}, {60,60,60}, 2.5f, 0, 0, {3,3,3}},
    // ---- world 5
    {"ARC CASTER", "Lightning that chains", kFamBarrel, 5, {2,2,3}, {3,3,3}, 3, 14, kSfChain | kSfAir | kSfPhaseHit, {4,6,6}},
    {"TESLA COIL", "A coil zaps everything near", kFamTower, 5, {2,2,2}, {3,3,3}, 9, 0, kSfAir, {4,6,6}},
    {"ROCKET POD", "Rockets that seek", kFamBarrel, 5, {1.5f,2,2}, {6,6,6}, 0.8f, 11, kSfHoming | kSfAir | kSfSplash, {1,1,2}},
    {"FLAK TOWER", "Shoots down flyers and missiles", kFamTower, 5, {2.5f,2.5f,4}, {3,3,3}, 1.5f, 0, kSfAir, {22,28,28}},
    {"AIRSTRIKE", "Jets strafe the lane", kFamPower, 5, {8,6,5}, {30,30,30}, 0.75f, 0, kSfAir, {0,0,0}},
    // ---- world 6
    {"SAWBLADE", "Blades that bounce up the lane", kFamBarrel, 6, {1,1.4f,1.4f}, {8,8,8}, 0, 9, kSfBounce, {6,6,8}},
    {"RICOCHET", "Shots bounce off the edges", kFamCharm, 6, {0,0,0}, {0,0,0}, 0, 0, 0, {1,2,3}},
    {"TIDAL SURGE", "A wave pushes enemies back", kFamPower, 6, {12,10,8}, {5,5,5}, 0, 0, 0, {6,8,10}},
    {"GUARDIAN GOLEM", "A golem holds the front", kFamAlly, 6, {1,1,2}, {20,30,30}, 2, 2.2f, 0, {40,60,60}},
    {"WIDEN", "Every gate is wider", kFamGatecraft, 6, {0,0,0}, {1.25f,1.45f,1.65f}, 0.2f, 0, 0, {0,0,0}},
    // ---- world 7
    {"RAILGUN", "A beam that splits at gates", kFamBarrel, 7, {0.333f,0.4545f,0.667f}, {4,4,4}, 0.3f, 0, kSfBeam | kSfAir | kSfPierceArmor, {0,0,0}},
    {"LIGHTHOUSE", "A sweeping beam reveals all", kFamTower, 7, {0.25f,0.333f,0.5f}, {1.5f,1.5f,1.5f}, 0, 0, kSfAir, {3,3,3}},
    {"LUCKY STAR", "Some shots are stars", kFamCharm, 7, {0,0,0}, {0.08f,0.12f,0.16f}, 0, 0, 0, {10,10,10}},
    {"GOLDEN TOUCH", "The next gate turns gold", kFamGatecraft, 7, {10,7,5}, {2,2,2}, 0, 0, 0, {6,6,6}},
    {"PHASING", "Shots pass through the first enemy", kFamCharm, 7, {1,2,3}, {0,0,0}, 0, 0, 0, {0,0,0}},
    // ---- world 8
    {"MORTAR", "Shells lobbed over everything", kFamBarrel, 8, {0.8f,1.1f,1.1f}, {8,10,12}, 1.8f, 12, kSfLob | kSfSplash, {1,1,2}},
    {"LIGHT KNIGHTS", "Knights charge up the lane", kFamAlly, 8, {8,6,4}, {3.5f,3.5f,3.5f}, 0, 5, 0, {6,6,6}},
    {"DRONE WING", "Drones guard the lantern", kFamAlly, 8, {3,5,7}, {2,2,2}, 10, 0, kSfAir, {4,4,4}},
    {"CHAINLINK", "Each gate in a row adds power", kFamGatecraft, 8, {0,0,0}, {0.25f,0.4f,0.6f}, 0, 0, 0, {0,0,0}},
    {"OVERDRIVE", "Bursts of triple fire", kFamLantern, 8, {12,9,6}, {3,3,3}, 0, 0, 0, {4,4,4}},
    // ---- world 9
    {"PLASMA ORB", "Orbs that pull enemies in", kFamBarrel, 9, {0.5f,0.625f,0.833f}, {30,30,30}, 2.5f, 3, kSfPull, {1.5f,1.5f,1.5f}},
    {"SINGULARITY", "A black hole on the crowd", kFamPower, 9, {14,11,8}, {10,10,10}, 4, 0, kSfAir, {3,3,3}},
    {"TIME WARP", "Enemies slow to a crawl and take more", kFamPower, 9, {14,12,10}, {0.3f,0.3f,0.3f}, 0, 0, 0, {6,7,8}},
    {"LASER SENTINEL", "A beam that melts the toughest", kFamTower, 9, {1,2,2}, {2,2,2}, 22, 0, kSfAir | kSfPierceArmor, {8,8,12}},
    {"MOMENTUM", "Shots grow as they fly", kFamCharm, 9, {0,0,0}, {0.015f,0.025f,0.035f}, 10, 0, 0, {0,0,0}},
    // ---- world 10
    {"PHOENIX", "A firebird burns the edges", kFamAlly, 10, {10,8,6}, {8,8,8}, 1.2f, 14, kSfAir, {60,60,60}},
    {"BLAST CORE", "Kills explode", kFamCharm, 10, {0,0,0}, {0.4f,0.6f,0.8f}, 1.5f, 0, 0, {0,0,0}},
    {"STATIC", "Hits spark to neighbours", kFamCharm, 10, {2,1,1}, {0.6f,0.6f,0.9f}, 3, 0, kSfAir | kSfPhaseHit, {3,3,3}},
    {"PRISM SPIRE", "A crystal splits passing shots", kFamTower, 10, {3,3,5}, {0.6f,0.6f,0.6f}, 8, 12, kSfAir, {2.5f,3,3.5f}},
    {"RALLY", "A burst of light; towers fire double", kFamBlessing, 10, {0,0,0}, {100,100,100}, 0, 0, 0, {6,6,6}},
};

// name, line, world, verb, bite, pack, hp (x U), armor (x P), speed, radius, shield (x U), traits, p[4]
const EnemyDef kEnemies[kEKindsTotal] = {
    {"", "", 0, kVWalk, 0, 0, 1, 0, 0, 0.3f, 0, 0, {0,0,0,0}},
    // ---- world 1: Dawnreach
    {"GLOOM", "The gloom's crowd", 1, kVWalk, 1, 1, 1, 0, 3.2f, 0.30f, 0, 0, {0.8f,0,0,0}},
    {"SKITTER", "Fast, in packs", 1, kVRun, 1, 10, 1, 0, 5.5f, 0.24f, 0, 0, {0.5f,0,0,0}},
    {"BRUTE", "Big and slow", 1, kVWalk, 3, 1, 25, 0, 2.0f, 0.70f, 0, kTBig, {0.6f,0,0,0}},
    {"SHIELDBEARER", "Its shield takes hits from the front", 1, kVWalk, 1, 4, 4, 0, 2.6f, 0.42f, 12, kTShield, {0.7f,0,0,0}},
    {"CARRIER", "Kill it to take its upgrade", 1, kVCarry, 2, 1, 12, 0, 2.4f, 0.55f, 0, kTBig, {0.5f,0,0,0}},
    // ---- world 2: Emberdeep
    {"CINDER IMP", "Leaps over the stream", 2, kVLeap, 1, 6, 2, 0, 4.0f, 0.30f, 0, 0, {1.2f,2.5f,0,0}},
    {"SHELLBACK", "Armoured: weak shots bounce off", 2, kVWalk, 2, 6, 10, 3, 2.4f, 0.48f, 0, 0, {0.6f,0,0,0}},
    {"MAGMA BLOATER", "Bursts into lava that eats shots", 2, kVWalk, 2, 2, 8, 0, 1.8f, 0.60f, 0, kTPoolOnDeath, {0.6f,2.5f,4,0}},
    {"FIRE WEAVER", "Heals the enemies near it", 2, kVSupport, 1, 1, 6, 0, 2.2f, 0.42f, 0, kTNoBurn, {3,0.08f,0.5f,0}},
    {"EMBER RUNNER", "Leaves a trail that burns shots", 2, kVRun, 1, 5, 3, 0, 5.0f, 0.30f, 0, kTNoBurn | kTTrail, {0.4f,2,0,0}},
    // ---- world 3: Frostveil
    {"FROST WRAITH", "Fades in and out of the world", 3, kVWalk, 1, 4, 4, 0, 2.8f, 0.40f, 0, kTPhase, {0.6f,3,0,0}},
    {"ICE GOLEM", "Huge, armoured, unstoppable", 3, kVWalk, 5, 1, 60, 2, 1.4f, 0.95f, 0, kTBig | kTNoSlow | kTNoKnock | kTFrostTrail, {0.4f,0,0,0}},
    {"YETI CHARGER", "Charges down the lane", 3, kVCharge, 3, 2, 15, 0, 1.5f, 0.65f, 0, kTBig, {4,10,9,0}},
    {"FROST SPITTER", "Spits ice at your towers", 3, kVShoot, 1, 2, 6, 0, 2.4f, 0.42f, 0, 0, {0.55f,1.5f,0,1}},
    {"SNOWBALL", "Bursts into a swarm of mites", 3, kVRoll, 1, 1, 6, 0, 2.6f, 0.70f, 0, 0, {0.5f,20,0,0}},
    // ---- world 4: Verdant Hollow
    {"SPORE MOTHER", "Breeds sporelings", 4, kVSummon, 2, 1, 20, 0, 1.6f, 0.75f, 0, kTBig, {3,3,kESporeling,0}},
    {"VINE CREEPER", "Turns your best gate into a divider", 4, kVSabotage, 1, 1, 12, 0, 2.0f, 0.45f, 0, 0, {0,0,0,0}},
    {"THORNBACK", "Regrows unless burned or corroded", 4, kVWalk, 2, 3, 18, 0, 2.2f, 0.55f, 0, kTRegen, {0.6f,0.15f,1.5f,0}},
    {"ROOT BURROWER", "Tunnels to the lantern", 4, kVBurrow, 2, 3, 10, 0, 2.6f, 0.45f, 0, 0, {13,0,0,0}},
    {"LEECH BLOOM", "Light shots feed it", 4, kVWalk, 3, 1, 20, 0, 1.0f, 0.80f, 0, kTAbsorb | kTBig, {0.4f,4,0,0}},
    // ---- world 5: Stormcrown
    {"STORM BAT", "Flies over the stream, dives at you", 5, kVFly, 1, 6, 2, 0, 4.5f, 0.32f, 0, kTAir, {0.4f,1,0,0}},
    {"THUNDERBIRD", "Drops lightning on your stream", 5, kVFly, 3, 1, 20, 1, 2.0f, 0.80f, 0, kTAir | kTBig, {0.25f,0,3,1.5f}},
    {"GALE SHAMAN", "Its gusts blow your stream aside", 5, kVField, 1, 1, 8, 0, 2.2f, 0.45f, 0, 0, {1,6,4,6}},
    {"SKY BARGE", "Drops glooms from the sky", 5, kVFly, 4, 1, 40, 0, 1.2f, 1.10f, 0, kTAir | kTBig, {0,0,5,8}},
    {"SPARK DRONE", "Flies at your towers and explodes", 5, kVHunt, 1, 3, 3, 0, 4.5f, 0.30f, 0, kTAir, {0,3,0,0}},
    // ---- world 6: Sunken Reef
    {"SHELL CRAB", "Armoured in front only", 6, kVSideways, 2, 3, 12, 4, 2.4f, 0.55f, 0, kTFrontArmor, {2.5f,0,0,0}},
    {"JELLY SPLITTER", "Splits in three, twice", 6, kVWalk, 1, 2, 9, 0, 2.0f, 0.55f, 0, kTSplit, {0.6f,3,2,0}},
    {"TIDECALLER", "Sends waves down the lane", 6, kVField, 1, 1, 15, 0, 2.0f, 0.50f, 0, 0, {2,0.7f,0.5f,6}},
    {"PEARL GUARD", "Shields its friends in a bubble", 6, kVSupport, 1, 1, 10, 0, 2.0f, 0.45f, 40, kTBubble, {3,8,0,0}},
    {"ANGLER", "Its lure bends your stream", 6, kVField, 2, 1, 14, 0, 1.8f, 0.55f, 0, 0, {0,4,3,0}},
    // ---- world 7: Prism Dunes
    {"MIRROR KNIGHT", "Reflects shots from the front", 7, kVWalk, 2, 2, 16, 0, 2.0f, 0.55f, 0, kTReflect, {0.6f,0.5f,0,0}},
    {"SAND WORM", "Surfaces in a line, swallowing shots", 7, kVBurrow, 4, 1, 80, 0, 2.0f, 0.90f, 0, kTBig, {14,3,6,0}},
    {"DUNE STALKER", "Unseen until it is close", 7, kVRun, 2, 3, 8, 0, 5.0f, 0.40f, 0, kTStealth, {0.6f,10,0,0}},
    {"GLASS GOLEM", "Shatters into running shards", 7, kVWalk, 4, 1, 40, 2, 1.6f, 0.85f, 0, kTBig | kTSplit, {0.5f,6,1,0}},
    {"MIRAGE CASTER", "Conjures false enemies", 7, kVSummon, 1, 1, 6, 0, 2.0f, 0.45f, 0, 0, {5,3,kEIllusion,0}},
    // ---- world 8: Brassworks
    {"COG PHALANX", "Marches in locked shield rows", 8, kVWalk, 1, 7, 6, 0, 1.8f, 0.45f, 15, kTShield | kTPhalanx, {0.3f,0,0,0}},
    {"STEAM TANK", "Armoured; shells your towers", 8, kVShoot, 5, 1, 120, 6, 1.2f, 1.00f, 0, kTBig | kTNoKnock, {0,4,0,2}},
    {"PISTON RAM", "Rams your towers and walls", 8, kVHunt, 3, 1, 25, 3, 2.0f, 0.65f, 0, kTNoKnock, {1,8,0,0}},
    {"CLOCKWORK SPIDER", "Walks the edges, drops time mines", 8, kVEdge, 1, 2, 8, 0, 2.6f, 0.45f, 0, 0, {3,2,0.4f,0}},
    {"REPAIR BOT", "Repairs the mountain", 8, kVRepair, 0, 2, 10, 0, 1.5f, 0.40f, 0, 0, {0.005f,0,0,0}},
    // ---- world 9: Voidmarch
    {"VOID NULL", "Every shot is one hit, however heavy", 9, kVWalk, 2, 2, 30, 0, 2.4f, 0.55f, 0, kTNull, {0.6f,0,0,0}},
    {"RIFT WALKER", "Blinks forward", 9, kVBlink, 2, 3, 12, 0, 2.2f, 0.45f, 0, 0, {3,6,0,0}},
    {"GRAVITY WELL", "Shots fall into orbit round it", 9, kVField, 2, 1, 25, 0, 1.6f, 0.70f, 0, 0, {4,3,0.2f,0}},
    {"STAR EATER", "Eats your best gate", 9, kVSabotage, 5, 1, 60, 2, 1.8f, 0.90f, 0, kTBig, {2,6,0,0}},
    {"ECLIPSE PRIEST", "Darkness weakens shots", 9, kVField, 1, 1, 10, 0, 2.0f, 0.45f, 0, 0, {3,4,0.5f,0}},
    // ---- world 10: Gloomheart
    {"GLOOM KNIGHT", "Armour and shield; nothing slows it", 10, kVWalk, 5, 1, 150, 5, 2.5f, 0.80f, 30, kTBig | kTShield | kTNoSlow | kTNoKnock, {0.4f,0,0,0}},
    {"HYDRA", "Kill all three heads at once", 10, kVWalk, 5, 1, 90, 0, 1.8f, 0.95f, 0, kTBig | kTHeads, {0.5f,3,0,0}},
    {"SOUL REAPER", "Hunts your towers and allies", 10, kVHunt, 3, 1, 30, 2, 4.0f, 0.55f, 0, 0, {1,0,0.25f,0}},
    {"CORRUPTOR", "Turns your shots into glooms", 10, kVField, 2, 1, 20, 0, 1.6f, 0.55f, 0, 0, {5,3,0.1f,0}},
    {"THE DREAD", "A giant that breeds glooms", 10, kVSummon, 10, 1, 500, 4, 1.0f, 1.40f, 0, kTBig | kTNoSlow | kTNoKnock, {4,6,kEGloom,0}},
    // ---- children and summons
    {"MITE", "", 3, kVRun, 1, 1, 0.2f, 0, 4.5f, 0.18f, 0, 0, {0.6f,0,0,0}},
    {"SPORELING", "", 4, kVRun, 1, 1, 0.5f, 0, 4.0f, 0.22f, 0, 0, {0.6f,0,0,0}},
    {"SHARD", "", 7, kVRun, 1, 1, 1, 0, 6.0f, 0.25f, 0, 0, {0.3f,0,0,0}},
    {"ILLUSION", "", 7, kVWalk, 0, 1, 0.01f, 0, 2.4f, 0.40f, 0, 0, {0.6f,0,0,0}},
    {"REFLECTION", "", 7, kVWalk, 1, 1, 1, 0, 3.6f, 0.26f, 0, 0, {0.8f,0,0,0}},
};

#define MV(t, a, b, c, d) MoveDef{t, {a, b, c, d}}
#define M0 MoveDef{kMvNone, {0, 0, 0, 0}}
#define NOPH {0, 0, 0, 0}, {{M0, M0}, {M0, M0}, {M0, M0}, {M0, M0}}
// name, line, world, titan, part type, part count, part share, moves[3], phaseAt[4], adds[4][2]
const MountainDef kMountains[51] = {
    {"", "", 0, false, kPartNone, 0, 0, {M0, M0, M0}, NOPH},
    // ---- world 1
    {"THE OLD SPIRE", "A peak that sends the gloom", 1, false, kPartCave, 1, 0.06f, {M0, M0, M0}, NOPH},
    {"TWIN PEAKS", "Two summits; strike each on its side", 1, false, kPartCave, 2, 0.05f, {MV(kMvTwin,0,0,0,0), M0, M0}, NOPH},
    {"THE HIVE", "Sends more as it breaks; caves stop it", 1, false, kPartCave, 3, 0.06f, {MV(kMvHive,1,0,0,0), M0, M0}, NOPH},
    {"THE BASTION", "Nests fire on your stream", 1, false, kPartNest, 2, 0.08f, {MV(kMvNests,2,1.2f,1.0f,0), M0, M0}, NOPH},
    {"TITAN · DUSKMAW", "The maw of the first land", 1, true, kPartNest, 2, 0.07f, {MV(kMvNests,2,1.4f,1.0f,0), M0, M0},
     {0.66f, 0.33f, 0, 0}, {{MV(kMvThorns,0.06f,0,1,0), MV(kMvSwarm,kEBrute,2,0,0)}, {MV(kMvWalk,0.5f,0,8,0), MV(kMvSwarm,kESkitter,12,5,0)}, {M0, M0}, {M0, M0}}},
    // ---- world 2
    {"THE CALDERA", "Erupts lava on the lane", 2, false, kPartVent, 1, 0.10f, {MV(kMvErupt,5,10,2,4), M0, M0}, NOPH},
    {"FORGE GATE", "Forges a divider across the lane", 2, false, kPartForge, 1, 0.10f, {MV(kMvForge,3,4,0,0), M0, M0}, NOPH},
    {"ASH CRAG", "Ash clouds darken the lane", 2, false, kPartVent, 2, 0.05f, {MV(kMvAsh,15,5,1.3f,0), M0, M0}, NOPH},
    {"EMBER COLOSSUS", "It walks toward you", 2, false, kPartArm, 2, 0.06f, {MV(kMvWalk,0.25f,6,0,0), MV(kMvNests,2,1.6f,0.8f,0), M0}, NOPH},
    {"TITAN · CINDERKING", "King of the burning deep", 2, true, kPartVent, 3, 0.06f, {MV(kMvErupt,5,9,2,4), M0, M0},
     {0.66f, 0.33f, 0, 0}, {{MV(kMvFlameWave,8,0,0,0), M0}, {MV(kMvLavaPaths,2.2f,0,0,0), M0}, {M0, M0}, {M0, M0}}},
    // ---- world 3
    {"THE GLACIER", "Its ice slows your shots", 3, false, kPartNone, 0, 0, {MV(kMvIce,8,0.6f,0,0), M0, M0}, NOPH},
    {"THE CITADEL", "A turning shield with gaps", 3, false, kPartPylon, 3, 0.05f, {MV(kMvRing,2,1.5f,1.2f,0), M0, M0}, NOPH},
    {"AVALANCHE PEAK", "Avalanches sweep the lane", 3, false, kPartNone, 0, 0, {MV(kMvAvalanche,20,0,0,0), M0, M0}, NOPH},
    {"REGROWTH CRYSTAL", "Regrows unless you keep hitting", 3, false, kPartSpur, 3, 0.04f, {MV(kMvRegen,0.02f,2,0,0), M0, M0}, NOPH},
    {"TITAN · HOARFATHER", "The frozen father", 3, true, kPartHorn, 2, 0.06f, {MV(kMvIce,8,0.6f,0,0), M0, M0},
     {0.66f, 0.33f, 0, 0}, {{MV(kMvFreezeRows,15,6,0,0), M0}, {MV(kMvAvalanche,12,0,0,0), MV(kMvSwarm,kEIceGolem,2,12,0)}, {M0, M0}, {M0, M0}}},
    // ---- world 4
    {"BRAMBLE KEEP", "Thorn walls grow across the lane", 4, false, kPartNone, 0, 0, {MV(kMvThorns,0.03f,12,0.5f,0), M0, M0}, NOPH},
    {"SPORE HIVE", "Spores turn your light to gloom", 4, false, kPartPod, 2, 0.05f, {MV(kMvSpores,4,2,0.1f,0), M0, M0}, NOPH},
    {"ROOTHOLD", "Roots choke your gates", 4, false, kPartRoot, 2, 0.06f, {MV(kMvRoots,8,5,0,0), M0, M0}, NOPH},
    {"TOTEM GROVE", "Totems make enemies stronger", 4, false, kPartTotem, 3, 0.06f, {MV(kMvTotems,1,1.2f,0.02f,0), M0, M0}, NOPH},
    {"TITAN · THE ELDERWOOD", "The oldest tree walks", 4, true, kPartTotem, 3, 0.05f, {MV(kMvTotems,1,1.2f,0.02f,0), M0, M0},
     {0.66f, 0.33f, 0, 0}, {{MV(kMvSwarm,kEVineCreeper,2,10,0), MV(kMvRoots,8,5,0,0)}, {MV(kMvWalk,0.35f,0,10,0), MV(kMvSpores,3,2,0.1f,0)}, {M0, M0}, {M0, M0}}},
    // ---- world 5
    {"FLOATING ISLE", "Drifts across the sky", 5, false, kPartNone, 0, 0, {MV(kMvDrift,3,8,0,0), M0, M0}, NOPH},
    {"STORM SPIRE", "Lightning strikes the lane", 5, false, kPartRod, 2, 0.05f, {MV(kMvLightning,2,4,1.5f,0), M0, M0}, NOPH},
    {"SKY HARBOR", "Launches flyers", 5, false, kPartDock, 2, 0.07f, {MV(kMvDocks,10,6,0,0), M0, M0}, NOPH},
    {"WIND TEMPLE", "Winds push your stream aside", 5, false, kPartBell, 2, 0.05f, {MV(kMvWind,2,3,8,0), M0, M0}, NOPH},
    {"TITAN · THE THUNDERHEAD", "The storm that thinks", 5, true, kPartRod, 2, 0.05f, {MV(kMvDrift,3,9,0,0), M0, M0},
     {0.66f, 0.33f, 0, 0}, {{MV(kMvLightning,2,4,1.5f,0), MV(kMvDocks,12,6,0,0)}, {MV(kMvLightWall,12,0,0,0), M0}, {M0, M0}, {M0, M0}}},
    // ---- world 6
    {"TIDE MOUNTAIN", "Tides wash your stream back", 6, false, kPartNone, 0, 0, {MV(kMvTide,8,0.5f,0.1f,0), M0, M0}, NOPH},
    {"CORAL WARREN", "Six caves; clear them all", 6, false, kPartCave, 6, 0.04f, {MV(kMvWarren,2,0,0,0), M0, M0}, NOPH},
    {"PEARL FORTRESS", "A bubble that keeps coming back", 6, false, kPartNone, 0, 0, {MV(kMvBubble,0.12f,10,0,0), M0, M0}, NOPH},
    {"WHIRLPOOL ATOLL", "A whirlpool flings your shots", 6, false, kPartNone, 0, 0, {MV(kMvWhirl,3,3,0,0), M0, M0}, NOPH},
    {"TITAN · THE LEVIATHAN SHELL", "The shell beneath the sea", 6, true, kPartHinge, 2, 0.06f, {MV(kMvTide,8,0.5f,0.1f,0), M0, M0},
     {0.66f, 0.33f, 0, 0}, {{MV(kMvShell,8,3,9,1), M0}, {MV(kMvDrift,3,10,0,0), MV(kMvSwarm,kEPearlGuard,2,12,0)}, {M0, M0}, {M0, M0}}},
    // ---- world 7
    {"MIRROR SPIRE", "Its face reflects; strike the sides", 7, false, kPartNone, 0, 0, {MV(kMvMirror,0.4f,0,0,0), M0, M0}, NOPH},
    {"SANDGLASS", "Time runs fast, then slow", 7, false, kPartBulb, 2, 0.05f, {MV(kMvSandglass,10,1.5f,0.6f,0), M0, M0}, NOPH},
    {"PRISM ARRAY", "Strike the lit facet", 7, false, kPartNone, 0, 0, {MV(kMvPrism,5,2,0.5f,3), M0, M0}, NOPH},
    {"DUNE FORTRESS", "Sand walls slide before it", 7, false, kPartNone, 0, 0, {MV(kMvSandWalls,2,0.04f,0,0), M0, M0}, NOPH},
    {"TITAN · THE SUNGLASS SPHINX", "The riddle of the dunes", 7, true, kPartDisc, 2, 0.06f, {MV(kMvPrism,5,2,0.5f,3), M0, M0},
     {0.66f, 0.33f, 0, 0}, {{MV(kMvMirage,3,3,0,0), M0}, {MV(kMvSunbeam,10,0,0,0), M0}, {M0, M0}, {M0, M0}}},
    // ---- world 8
    {"CLOCK TOWER", "Its chime hastens the gloom", 8, false, kPartGear, 3, 0.04f, {MV(kMvChime,12,1.5f,3,0), M0, M0}, NOPH},
    {"THE ARMORY", "Forges armour onto enemies", 8, false, kPartForge, 2, 0.06f, {MV(kMvArmory,2,0,0,0), M0, M0}, NOPH},
    {"LAYERED KEEP", "Walls within walls", 8, false, kPartNone, 0, 0, {MV(kMvLayers,20,0,0,0), M0, M0}, NOPH},
    {"STEAM CANNON", "A cannon shells your towers", 8, false, kPartBarrel, 1, 0.10f, {MV(kMvCannon,6,2,0,0), M0, M0}, NOPH},
    {"TITAN · THE GRAND ENGINE", "The machine at the heart of the works", 8, true, kPartGear, 3, 0.04f, {MV(kMvCannon,6,2,0,0), M0, M0},
     {0.66f, 0.33f, 0, 0}, {{MV(kMvGears,2,6,0,0), M0}, {MV(kMvSwarm,kEPistonRam,2,12,0), MV(kMvShell,0,4,10,3)}, {M0, M0}, {M0, M0}}},
    // ---- world 9
    {"GRAVITY PEAK", "Pulls, then pushes", 9, false, kPartNone, 0, 0, {MV(kMvGravity,6,1.3f,1.3f,0.5f), M0, M0}, NOPH},
    {"RIFT GATE", "Rifts open mid-lane", 9, false, kPartAnchor, 2, 0.06f, {MV(kMvRifts,2,0,0,0), M0, M0}, NOPH},
    {"NULL MONOLITH", "Light shots die near it", 9, false, kPartEmitter, 2, 0.05f, {MV(kMvNull,6,10,0,0), M0, M0}, NOPH},
    {"SHADOW TWIN", "Strike the real one", 9, false, kPartNone, 0, 0, {MV(kMvShadow,5,0.1f,0,0), M0, M0}, NOPH},
    {"TITAN · THE STARLESS CROWN", "The crown of the dark between stars", 9, true, kPartAnchor, 2, 0.05f, {MV(kMvGravity,6,1.3f,1.3f,0.5f), M0, M0},
     {0.66f, 0.33f, 0, 0}, {{MV(kMvRifts,2,0,0,0), MV(kMvNull,5,10,0,0)}, {MV(kMvEatRow,10,3,4,0), M0}, {M0, M0}, {M0, M0}}},
    // ---- world 10
    {"HEART OF GLOOM", "It beats; strike between beats", 10, false, kPartNone, 0, 0, {MV(kMvHeart,2,0.05f,6,1.5f), M0, M0}, NOPH},
    {"CORRUPTED CITADEL", "Corruption flips your gates", 10, false, kPartSpire, 2, 0.05f, {MV(kMvCorrupt,12,2,5,0), M0, M0}, NOPH},
    {"THE MAW", "Inhales, then exhales", 10, false, kPartNone, 0, 0, {MV(kMvMaw,4,3,2,0.2f), M0, M0}, NOPH},
    {"THRONE OF ASH", "Every wave is elite", 10, false, kPartBrazier, 3, 0.05f, {MV(kMvThrone,0,0,0,0), M0, M0}, NOPH},
    {"TITAN · THE GLOOMHEART", "The heart of all the gloom", 10, true, kPartBrazier, 4, 0.04f, {MV(kMvHeart,2,0.05f,6,1.5f), M0, M0},
     {0.8f, 0.6f, 0.4f, 0.2f}, {{MV(kMvErupt,5,9,2,4), MV(kMvRing,2,1.5f,1.2f,0)}, {MV(kMvLightning,2,4,1.5f,0), MV(kMvSwarm,kEGloomKnight,1,15,0)},
                                {MV(kMvCorrupt,12,2,5,0), MV(kMvTide,8,0.5f,0.1f,0)}, {MV(kMvLightWall,10,0,0,0), MV(kMvMaw,4,3,2,0.2f)}}},
};
#undef MV
#undef M0
#undef NOPH

// name, line, enemies, upgrades, mountains, P, fight, margin, novice, maxMul, maxDiv, maxHeavy
// Margins: worlds 1 and 2 raised (0.40 -> 0.90, 0.32 -> 0.60) on 2026-11-28, the owner: "the default enemies seem to be
// too strong" (the bake makes the enemy the strongest greedy beats with this margin to spare).
const WorldDef kWorldDefs[kWorlds] = {
    {"DAWNREACH", "A causeway over a sea of cloud", {1, 2, 3, 4, 5}, {1, 2, 3, 4, 5}, {1, 2, 3, 4, 5}, 1, 0.15f, 0.90f, 0.9f, 5, 3, 0},
    {"EMBERDEEP", "A bridge over rivers of fire", {6, 7, 8, 9, 10}, {6, 7, 8, 9, 10}, {6, 7, 8, 9, 10}, 2, 0.17f, 0.60f, 0.9f, 10, 5, 3},
    {"FROSTVEIL", "Ice-glass under the aurora", {11, 12, 13, 14, 15}, {11, 12, 13, 14, 15}, {11, 12, 13, 14, 15}, 5, 0.19f, 0.26f, 0.7f, 10, 5, 3},
    {"VERDANT HOLLOW", "Roots through a glowing jungle", {16, 17, 18, 19, 20}, {16, 17, 18, 19, 20}, {16, 17, 18, 19, 20}, 10, 0.21f, 0.22f, 0.7f, 20, 10, 5},
    {"STORMCROWN", "Sky islands in the storm", {21, 22, 23, 24, 25}, {21, 22, 23, 24, 25}, {21, 22, 23, 24, 25}, 20, 0.23f, 0.18f, 0.7f, 20, 10, 5},
    {"SUNKEN REEF", "A drowned causeway", {26, 27, 28, 29, 30}, {26, 27, 28, 29, 30}, {26, 27, 28, 29, 30}, 50, 0.25f, 0.15f, 0.5f, 30, 10, 5},
    {"PRISM DUNES", "Glass dunes and mirages", {31, 32, 33, 34, 35}, {31, 32, 33, 34, 35}, {31, 32, 33, 34, 35}, 100, 0.27f, 0.12f, 0.5f, 30, 20, 10},
    {"BRASSWORKS", "A city of clockwork", {36, 37, 38, 39, 40}, {36, 37, 38, 39, 40}, {36, 37, 38, 39, 40}, 200, 0.29f, 0.10f, 0.5f, 50, 20, 10},
    {"VOIDMARCH", "A road of light through the void", {41, 42, 43, 44, 45}, {41, 42, 43, 44, 45}, {41, 42, 43, 44, 45}, 500, 0.32f, 0.08f, 0.3f, 50, 20, 10},
    {"GLOOMHEART", "The heart of the gloom", {46, 47, 48, 49, 50}, {46, 47, 48, 49, 50}, {46, 47, 48, 49, 50}, 1000, 0.35f, 0.06f, 0.3f, 50, 20, 10},
};
// clang-format on

const char* familyName(int f) {
    static const char* const kNames[kFamCount] = {"LANTERN", "BARREL", "TOWER", "ALLY", "CHARM", "GATECRAFT", "POWER", "BLESSING"};
    return f >= 0 && f < kFamCount ? kNames[f] : "";
}

int worldOfLevel(int level) {
    if (level < 1) level = 1;
    if (level <= kCampaignLevels) return (level - 1) / kLevelsPerWorld;
    // Beyond 600: 61-600 again, mirrored, in the next world's dressing (GD 12.2).
    const int k = (level - kCampaignLevels - 1) % (kCampaignLevels - kLevelsPerWorld);
    return ((k + kLevelsPerWorld) / kLevelsPerWorld + 1) % kWorlds;
}

int localOfLevel(int level) {
    if (level < 1) level = 1;
    if (level <= kCampaignLevels) return (level - 1) % kLevelsPerWorld + 1;
    const int k = (level - kCampaignLevels - 1) % (kCampaignLevels - kLevelsPerWorld);
    return (k + kLevelsPerWorld) % kLevelsPerWorld + 1;
}

// The power-ups (PROGRESSION 3): name, line, seconds, the upgrade lent, the level each first comes at (about every second
// level from 6, never on a headline's teach level: 11, 14, 17, 23, 27, 33, 36, 43, 47, 53, 63, 73, 83), its orb's light.
// The table is in id order, not unlock order (TURBO and DRIFT came last and open early).
const PowerUpDef kPowerUpDefs[kPowerUps] = {
    {"", "", 0, kUNone, 0, 0},
    {"RAPID FIRE", "FIRE TWICE AS FAST", 8, kUNone, 6, 0x7CFFB0},
    {"GIANT WISPS", "SHOTS TWICE AS STRONG", 8, kUNone, 7, 0xFFD060},
    {"TWIN LANTERN", "A SECOND LANTERN", 8, kUTwinLantern, 9, 0xFFE8A0},
    {"FANFIRE", "A FAN OF STREAMS", 8, kUFanfire, 10, 0xFFC070},
    {"RADIANT", "HEAVIER SHOTS", 8, kURadiant, 12, 0xFFF0C0},
    {"KINDLE", "GATES COUNT MORE", 8, kUKindle, 13, 0x60F0FF},
    {"WIDE GATES", "EVERY GATE WIDER", 8, kUWiden, 15, 0x60D0FF},
    {"PIERCING", "SHOTS PASS THROUGH", 8, kUPhasing, 16, 0xD0A0FF},
    {"BOUNCY", "SHOTS BOUNCE BACK", 8, kURicochet, 19, 0xA0FFE0},
    {"HEAL", "THREE PIPS BACK", 0, kUNone, 20, 0xFF80B0},
    {"SHIELD", "NO BITES", 6, kUNone, 21, 0xFF90D0},
    {"SLOW-MO", "THE SWARM CRAWLS", 6, kUNone, 22, 0xB0B0FF},
    {"GOLDEN GATES", "EVERY GATE GOLDEN", 6, kUNone, 24, 0xFFD040},
    {"HOMING", "SHOTS SEEK ENEMIES", 8, kUNone, 26, 0xFFA0FF},
    {"EXPLOSIVE", "SHOTS BURST", 8, kUNone, 25, 0xFF8040},
    {"FROST WISPS", "HITS FREEZE", 8, kUNone, 29, 0x90D8FF},
    {"EMBER", "HITS BURN", 8, kUEmber, 30, 0xFF6030},
    {"CHAIN SPARK", "HITS ARC ON", 8, kUNone, 31, 0xA0C0FF},
    {"ACID", "HITS EAT ARMOUR", 8, kUNone, 32, 0x90FF50},
    {"STARFALL", "EVERY SHOT A STAR", 6, kUNone, 34, 0xFFF080},
    {"COMET TRAIN", "COMETS IN THE STREAM", 8, kUNone, 35, 0xFFE0B0},
    {"NO TRAPS", "TRAPS DO NO HARM", 8, kUNone, 37, 0x80FFC0},
    {"CALC OVERDRIVE", "GATES COUNT DOUBLE", 8, kUNone, 39, 0x9AA4FF},
    {"PURIFY", "DIVIDERS HALVE", 8, kUPurify, 40, 0xC0FFF0},
    {"CHAINLINK", "GATES IN A ROW ADD", 8, kUChainlink, 41, 0x80E0FF},
    {"SHRAPNEL", "SPENT SHOTS BURST", 8, kUShrapnel, 42, 0xFFB080},
    {"MOMENTUM", "SHOTS GROW AS THEY FLY", 8, kUMomentum, 44, 0xFFD0A0},
    {"WAVE STREAM", "THE STREAM SNAKES", 8, kUNone, 46, 0x80FFFF},
    {"NOVA", "A RING EVERY SECOND", 8, kUNone, 48, 0xFFFFFF},
    {"MAGNET", "THE SWARM DRIFTS IN", 6, kUNone, 49, 0xFF70A0},
    {"CANNON", "A CANNON ABOARD", 8, kUCannon, 50, 0xFF9040},
    {"TUNGSTEN", "ARMOUR-PIERCING DARTS", 8, kUTungsten, 51, 0xC0C0D0},
    {"FROST LANCE", "ICE SHARDS", 8, kUFrostLance, 52, 0x90E0FF},
    {"SCATTERGUN", "CLOSE BURSTS", 8, kUScatter, 54, 0xFFC080},
    {"GLAIVE", "DISCS OUT AND BACK", 8, kUGlaive, 56, 0xFFE090},
    {"ARC CASTER", "CHAINING LIGHTNING", 8, kUArc, 58, 0xA0B0FF},
    {"ROCKET POD", "SEEKING ROCKETS", 8, kURocket, 59, 0xFF7050},
    {"SAWBLADE", "BOUNCING BLADES", 8, kUSaw, 61, 0xE0E0F0},
    {"RAILGUN", "A BEAM THAT SPLITS", 8, kURailgun, 62, 0x70C0FF},
    {"MORTAR", "SHELLS OVER ALL", 8, kUMortar, 65, 0xFFA060},
    {"PLASMA ORB", "ORBS PULL THEM IN", 8, kUPlasma, 67, 0xC080FF},
    {"METEOR STORM", "METEORS, NOW", 0, kUMeteor, 69, 0xFF6040},
    {"AIRSTRIKE", "JETS STRAFE, NOW", 0, kUAirstrike, 71, 0xFFC040},
    {"TIDAL SURGE", "A WAVE PUSHES BACK", 0, kUTidal, 74, 0x60C0FF},
    {"BLACK HOLE", "A SINGULARITY, NOW", 0, kUSingularity, 76, 0x8060FF},
    {"SENTRY PAIR", "TWO TURRETS", 10, kUSentry, 79, 0xFFD080},
    {"DRONE WING", "DRONES GUARD YOU", 10, kUDrones, 81, 0xA0FFFF},
    {"LIGHT KNIGHTS", "KNIGHTS CHARGE, NOW", 0, kUKnights, 86, 0xFFF0D0},
    {"OVERDRIVE", "TRIPLE FIRE BURSTS", 8, kUOverdrive, 90, 0xFF80FF},
    {"FRENZY", "EVERYTHING AT ONCE", 5, kUNone, 95, 0xFFFFFF},
    {"TURBO", "SHOTS AT 4X SPEED", 8, kUNone, 18, 0xFFFF50},
    {"DRIFT", "SLOW SHOTS, DOUBLE HITS", 8, kUNone, 45, 0x8C9CFF},
};

const char* upgradeShort(int u) {
    static const char* const kShort[kUCount] = {
        "",                      // WISP
        "+1 LANTERN",            // TWIN LANTERN
        "FASTER FIRE RATE",      // QUICKFIRE
        "TURRET BUILT",          // SENTRY TURRET
        "CANNON MOUNTED",        // CANNON
        "CORE HEALED",           // WARD
        "HEAVIER SHOTS",         // RADIANT
        "BURNING HITS",          // EMBER
        "ARMOUR-PIERCING DARTS", // TUNGSTEN
        "MINES LAID",            // MINEFIELD
        "COMET STRIKE",          // COMET
        "FREEZING SHARDS",       // FROST LANCE
        "BIGGER MULTIPLIERS",    // KINDLE
        "THORN WALL",            // SPIKE BARRICADE
        "SPREAD SHOT",           // FANFIRE
        "PELLET BURSTS",         // SCATTERGUN
        "ACID GLOBS",            // ACID SPITTER
        "WEAKER DIVIDES",        // PURIFY
        "SHOTS BURST",           // SHRAPNEL
        "RETURNING DISCS",       // GLAIVE
        "METEOR SHOWER",         // METEOR CALL
        "CHAIN LIGHTNING",       // ARC CASTER
        "ZAPS NEAR ENEMIES",     // TESLA COIL
        "HOMING ROCKETS",        // ROCKET POD
        "ANTI-AIR TOWER",        // FLAK TOWER
        "AIR SUPPORT",           // AIRSTRIKE
        "BOUNCING BLADES",       // SAWBLADE
        "BOUNCING SHOTS",        // RICOCHET
        "PUSHBACK WAVE",         // TIDAL SURGE
        "GOLEM GUARD",           // GUARDIAN GOLEM
        "WIDER GATES",           // WIDEN
        "RAIL BEAM",             // RAILGUN
        "SWEEPING BEAM",         // LIGHTHOUSE
        "STAR SHOTS",            // LUCKY STAR
        "GOLDEN GATE",           // GOLDEN TOUCH
        "PIERCING SHOTS",        // PHASING
        "LOBBED SHELLS",         // MORTAR
        "KNIGHTS CHARGE",        // LIGHT KNIGHTS
        "GUARD DRONES",          // DRONE WING
        "GATE COMBOS",           // CHAINLINK
        "TRIPLE-FIRE BURSTS",    // OVERDRIVE
        "PULLING ORBS",          // PLASMA ORB
        "BLACK HOLE",            // SINGULARITY
        "SLOW TIME",             // TIME WARP
        "MELTING LASER",         // LASER SENTINEL
        "GROWING SHOTS",         // MOMENTUM
        "FIREBIRD",              // PHOENIX
        "EXPLODING KILLS",       // BLAST CORE
        "SPARKING HITS",         // STATIC
        "SPLITTING CRYSTAL",     // PRISM SPIRE
        "TOWERS FIRE DOUBLE",    // RALLY
    };
    return kShort[u < 0 || u >= kUCount ? 0 : u];
}

}  // namespace g2::sim
