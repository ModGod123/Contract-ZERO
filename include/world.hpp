// world.hpp - all simulation state. World is pure gameplay: it never touches the window, so it can run headless in tests.
#pragma once
#include "anim.hpp"
#include "cheats.hpp"
#include "missions.hpp"

struct World; struct Char; struct Prop;

// ------------------------------------------------------------------ level
struct Level {
    int w = 0, h = 0;
    vector<uint8_t> solid, mat, elev, stair;           // per tile
    struct Rect { int x, y, w, h; };
    vector<Rect> wallRects;
    struct Seg { V2 a, b; };
    vector<Seg> segs;                                  // wall outline, for light and sight polygons
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    bool isSolid(int x, int y) const { return !in(x, y) || solid[y * w + x]; }
    Floor matAt(V2 p) const { int x = int(std::floor(p.x / TILE)), y = int(std::floor(p.y / TILE)); return in(x, y) ? Floor(mat[y * w + x]) : F_NONE; }
    int elevAt(V2 p) const { int x = int(std::floor(p.x / TILE)), y = int(std::floor(p.y / TILE)); return in(x, y) ? elev[y * w + x] : 0; }
    bool stairAt(V2 p) const { int x = int(std::floor(p.x / TILE)), y = int(std::floor(p.y / TILE)); return in(x, y) && stair[y * w + x]; }
    V2 spawn{}, exit{};
    // look
    Color ambient{40, 44, 64, 255}, grade{255, 255, 255, 255}, fogCol{60, 70, 100, 255}; float fog = .25f, rain = 0, snow = 0; WallTex wt = WT_BRICK; int music = 0; bool crowd = false, traffic = false; bool thunder = false;
};

struct Light { V2 p; float z = 22, r = 120, intensity = 1; Color c{255, 220, 170, 255}; float ang = 0, cone = 0 /*half angle, 0 = omni*/; int flicker = 0 /*0 none 1 faulty 2 neon 3 strobe 4 colour cycle*/; float phase = 0; int circuit = 0; Prop* owner = nullptr; bool on = true; bool shadows = true;
    vector<V2> poly; int polyVer = -1; float cur = 1; };
struct Neon { string text; V2 p; float ang; Color c; float size; float flick = 0; bool on = true; };

struct Prop { PropType type; V2 p; float ang = 0; float hp = 0; b2BodyId body{}; bool hasBody = false, dead = false, used = false; PhysTag tag{}; int circuit = 0; string label; int objTag = 0; float fuse = 0, shake = 0; Char* lastHitBy = nullptr; V2 dest{}; bool hasDest = false;
    const PropDef& def() const { return PROPS[type]; } };
struct Door { V2 hinge; float baseAng, len = 16; b2BodyId body{}; b2JointId joint{}; PhysTag tag{}; int key = 0; bool locked = false, dead = false; float hp = 90, lastAng = 0; Char* kickedBy = nullptr; float kickT = 0; float ang() const { return bodyAng(body); } V2 center() const { return bodyPos(body); } };
struct Glass { V2 a, b; b2BodyId body{}; PhysTag tag{}; bool broken = false; };
struct Bullet { V2 p, v, origin; float dmg, knock, life, dist = 0, range; Char* owner; WId w; int bounces = 0; bool low = false, explosive = false, incendiary = false, whizzed = false; int team = 0; };
struct Particle { V2 p, v; float z, vz, life, max, size, rot, vr; Color c; uint8_t kind; };      // kinds below
enum { PK_SPARK, PK_BLOOD, PK_DUST, PK_CASING, PK_SHARD, PK_SMOKE, PK_FIRE, PK_CHIP, PK_FLASH, PK_FEATHER, PK_PAPER, PK_MAG };
struct Decal { V2 p; float rot, size; uint8_t kind; Color c; float grow; };
enum { DK_BLOOD, DK_HOLE, DK_SCORCH, DK_CASING, DK_SHARD, DK_CHIP, DK_POOL, DK_CRACK, DK_STEP };
enum ItemKind : uint8_t { IT_WEAPON, IT_AMMO, IT_HEALTH, IT_FOLIO, IT_KEY };
struct Item { ItemKind kind; V2 p, v{}; float z = 0, vz = 0, rot = 0, vr = 0; WId w = W_FISTS; int ammo = 0, reserve = 0, id = 0; bool taken = false; float t = 0; Char* thrownBy = nullptr; bool hot = false; float fuse = 0; };
struct Fire { V2 p; float r, life; };
struct FloatText { V2 p; string s; Color c; float t, max; bool big; };
struct Noise { V2 p; float r; int kind; float t; Char* src; };          // kind 0 steps, 1 gunfire, 2 melee/impact, 3 explosion/alarm
struct Smoke { V2 p; float r, life; };

// ------------------------------------------------------------------ characters
enum CharType : uint8_t { CT_PLAYER, CT_GUARD, CT_THUG, CT_TAC, CT_ELITE, CT_HEAVY, CT_BOSS, CT_CIV, CT_DUMMY };
enum BossId : uint8_t { BOSS_NONE, BOSS_CASS, BOSS_AUREL, BOSS_IVES, BOSS_HOLLOWAY, BOSS_ANVIL, BOSS_TELLER, BOSS_JUNO, BOSS_ASHE, BOSS_PROXY, BOSS_COUNT };
enum CState : uint8_t { CS_STAND, CS_ROLL, CS_SLIDE, CS_VAULT, CS_DOWN, CS_GETUP, CS_HELD /*human shield*/, CS_SCRIPT /*finisher or cutscene*/, CS_DEAD };
struct Gun { WId w = W_FISTS; int mag = 0, reserve = 0; };

enum AIMode : uint8_t { AI_IDLE, AI_PATROL, AI_INVESTIGATE, AI_COMBAT, AI_SEARCH, AI_RETREAT, AI_FLEE, AI_CALL };
extern const char* AI_NAME[8];
enum AIRole : uint8_t { AR_HOLD, AR_PUSH, AR_FLANK, AR_SUPPRESS };
struct AIState {
    AIMode mode = AI_IDLE; AIRole role = AR_HOLD; float aware = 0, react = 0, think = 0, modeT = 0, burstT = 0, pauseT = 0, coverT = 0, stuckT = 0, sayT = 0, blind = 0, dodgeT = 0, repath = 0, fearT = 0, nadeT = 0, special = 0, lostT = 0;
    V2 goal{}, home{}, coverPos{}, lastPos{}, look{}; float homeFace = 0; bool hasCover = false, sees = false, everSaw = false, peek = false, called = false;
    vector<V2> path; size_t pi = 0; vector<V2> patrol; size_t patI = 0; float patWait = 0; int phase = 0; Char* target = nullptr;
};

struct Char {
    CharType type = CT_GUARD; BossId boss = BOSS_NONE; int look = 0; string name; int id = 0; int group = 0;
    V2 p{}, v{}, wish{}; float z = 0, vz = 0, face = 0, r = 5.4f; int elev = 0; float dropT = 0;
    float hp = 100, maxHp = 100, armor = 0, stam = 100, maxStam = 100, build = 1, skill = 1;
    CState st = CS_STAND; float stT = 0, stDur = 0; V2 stDir{}; Prop* vaultProp = nullptr;
    Gun gun[4]; int cur = 0;                       // slot 0 sidearm, 1 primary, 2 melee, 3 throwable
    WeaponMods mods[4];
    float fireCd = 0, reloadT = 0, reloadDur = 0, recoil = 0, bloom = 0, aim = 0 /*0..1 raised*/, muzzle = 0, swapT = 0; float kickV = 0;
    AttackKind atk = AK_JAB; float atkT = 0, atkDur = 0; bool atkHit = false; int combo = 0; float comboT = 0, chainT = 0;
    float stagger = 0, disarmed = 0, burn = 0, flash = 0, hurtT = 9, iframes = 0, throwT = 0, landT = 0;
    bool crouch = false, cover = false, aiming = false, sprint = false; float lean = 0, crouchK = 0;
    Char* holding = nullptr; Char* heldBy = nullptr;
    b2BodyId body{}; bool hasBody = false; PhysTag tag{};
    Balance bal; Ragdoll rag; bool ragOn = false; float downT = 0; bool settled = false;
    Pose pose, scriptPose; bool useScript = false; float gait = 0, footDist = 0; Skel sk{}, from{}; float blendT = 0, blendDur = 0;
    V2 tail[2][3]{}; bool tailInit = false; float vis = 0;       // coat tails; player sight fade
    AIState ai; b2BodyId dummy{}; bool friendlyFire = false, intro = false; float dead_t = 0; bool counted = false; V2 lastHitDir{1, 0};
    bool alive() const { return st != CS_DEAD; }
    bool up() const { return st == CS_STAND || st == CS_ROLL || st == CS_SLIDE || st == CS_VAULT; }
    bool isPlayer() const { return type == CT_PLAYER; }
    bool hostile() const { return type >= CT_GUARD && type <= CT_BOSS; }
    Gun& g() { return gun[cur]; }
    const WeaponDef& wd() const { return WEAPONS[gun[cur].w]; }
    WeaponStats ws() const { return weaponStats(gun[cur].w, mods[cur]); }
    V2 pos() const { return ragOn ? rag.pos() : p; }
    V2 hitPos() const { return pos() + (ragOn ? V2{0, 0} : perp(dirOf(face)) * lean * 9.f); }
    V2 muzzlePos() const;
};

enum DmgKind : uint8_t { DM_BULLET, DM_MELEE, DM_BLAST, DM_FIRE, DM_FALL, DM_WALL, DM_FINISH };

struct FinisherRun { int id = -1; float t = 0; int phase = 0; Char* v = nullptr; V2 origin{}, env{}; float ang = 0; Prop* prop = nullptr; bool fired = false; vector<int> recent; float cd = 0, envCd = 0; };
struct Stats { int kills = 0, headshots = 0, finishers = 0, shots = 0, hits = 0, melee = 0, disarms = 0; float dmgTaken = 0, time = 0; int score = 0, wave = 0; };

struct DiffDef { const char* name; float react, aimErr, view, aggression, dmg, coordination, reinforce; int tokens; };
extern const DiffDef DIFFS[4];

struct SpawnDef { CharType t; V2 p; float face; WId w; int group; BossId boss; int look; vector<V2> patrol; };

struct WorldCfg { int mission = 0; int diff = 1; bool freeplay = false; int graphicsParticles = 2; int trainKind = 0 /*0 static 1 moving 2 guards 3 tactical 4 elites*/, trainCount = 3; };
enum SpecialMission { M_SAFEHOUSE = 10, M_TRAINING = 11, M_SURVIVAL = 12, M_TOTAL = 13 };

struct RadioLine { int who; string text; float t = 0, dur = 0; };

struct World {
    WorldCfg cfg; Level lvl; b2WorldId phys{}; bool physOn = false;
    vector<std::unique_ptr<Char>> chars; Char* pl = nullptr; int nextId = 1;
    vector<std::unique_ptr<Prop>> props; vector<std::unique_ptr<Door>> doors; vector<std::unique_ptr<Glass>> glass;
    vector<Bullet> bullets; vector<Particle> parts; size_t partI = 0; vector<Decal> decals; size_t decalI = 0;
    vector<Item> items; vector<Light> lights; vector<Light> flashes; vector<Neon> neons; vector<Fire> fires; vector<Smoke> smokes; vector<FloatText> texts; vector<Noise> noises;
    int occVer = 0;
    // time
    float time = 0, wdt = 0, tscale = 1, focus = 100, focusMax = 100, focusK = 0, hitstop = 0, shake = 0, killcam = 0, flashScreen = 0, slowReq = 1; bool focusOn = false; V2 shakeV{}; V2 camKick{}; V2 killcamP{};
    // squad knowledge
    V2 lastKnown{}; float lastKnownT = 99; int alert = 0 /*0 calm 1 suspicious 2 combat*/; int tokens = 0; float alarmT = 0; float reinfT = -1; int reinfLeft = 2; float combatT = 0; bool bossSeen = false;
    // mission
    const MissionDef* def = nullptr; size_t objI = 0; int objCount = 0; float objTimer = 0; bool complete = false, failed = false; float endT = 0; V2 safeSpot{};
    vector<RadioLine> radio; vector<string> keys; int foliosFound = 0; uint32_t folioMask = 0; int marksFound = 0;
    vector<SpawnDef> deferred;                        // groups that enter when an objective calls for them
    bool weaponsLocked = false; Gun lockedGuns[4];
    int lastHurt = 0;                                 // DmgKind of the last hit on the player
    int choice = 0;                                   // ending: 1 sign, 2 burn
    Char* bossIntro = nullptr;
    FinisherRun fin; Stats stats; V2 aimAt{}; bool playerInput = true;
    string prompt; Prop* useProp = nullptr; int useItem = -1; Door* useDoor = nullptr; Char* useChar = nullptr;
    // survival / training
    V2 safeHaz{}; int wave = 0; float waveT = 3; int waveLeft = 0; vector<V2> spawns; int trainMode = 0;
    vector<vector<int8_t>> navDummy; vector<uint8_t> nav; float navT = 0; int pathBudget = 0; int aiFrame = 0;
    b2BodyId groundBody{};

    ~World() { clear(); }
    void clear();
    void load(const WorldCfg& c, const struct Profile& prof);
    void update(float dt, const Input& in);           // dt = real frame time
    void buildPhysics(); void rebuildNav();

    // characters
    Char* spawn(CharType t, V2 pos, float face, WId w, BossId boss = BOSS_NONE, int look = -1);
    void  removeCorpses(size_t keep);
    void  updateChar(Char& c, float dt); void updatePlayer(Char& c, float dt, float rdt, const Input& in); void updateAI(Char& c, float dt);
    void  moveChar(Char& c, V2 want, float accel, float dt);
    void  animateChar(Char& c, float dt);
    void  setState(Char& c, CState s, float dur = 0, V2 dir = {});
    void  knockdown(Char& c, V2 vel, bool dead); void recover(Char& c);
    void  teleport(Char& c, V2 p);

    // combat
    bool  tryFire(Char& c, float ang); void startReload(Char& c); void finishReload(Char& c); bool switchTo(Char& c, int slot);
    void  damage(Char& c, float d, V2 dir, DmgKind k, Char* src, float knock, bool head = false);
    void  kill(Char& c, V2 dir, Char* src, DmgKind k);
    void  startMelee(Char& c, bool heavy); void updateMelee(Char& c, float dt);
    void  explode(V2 p, float r, float dmg, Char* src); void flashbang(V2 p, Char* src);
    void  updateBullets(float dt); void updateItems(float dt); void hitProp(Prop& pr, float dmg, V2 at, V2 dir, Char* src); void breakGlass(Glass& g, V2 at, V2 dir); void hitDoor(Door& d, float dmg, V2 dir, Char* src);
    void  dropWeapon(Char& c, V2 vel); void throwItem(Char& c, WId w, float ang, float power); void giveWeapon(Char& c, WId w, int mag, int reserve, bool drop);
    void  pickup(int i);
    // gun-fu
    Char* meleeTarget(Char& c, float reach, float arc); bool tryGrab(Char& c); void releaseHeld(Char& c, bool shove); bool tryFinisher(Char& c, bool force = false); void updateFinisher(float dt);
    // environment
    void  updateProps(float dt); void interact(Char& c, bool instant = false); void findPrompt(); void raiseAlarm(V2 p); void cutCircuit(int circ); void physEvents();
    // mission
    void  updateMission(float dt); void startObjective(size_t i); void finishObjective(); void say(int who, const string& s); void spawnGroup(int group); void updateSurvival(float dt); void updateTraining(float dt); void spawnReinforcements(int n);
    V2    objectivePos() const; int aliveInGroup(int g) const; int hostilesAlive() const;
    // helpers
    bool  los(V2 a, V2 b, bool glassBlocks = false) const; bool inSmoke(V2 a, V2 b) const;
    bool  walkable(int x, int y) const { return lvl.in(x, y) && nav[y * lvl.w + x] == 0; }
    bool  findPath(V2 a, V2 b, vector<V2>& out); V2 nearestWalkable(V2 p) const; V2 randomWalkable(V2 near, float r);
    void  noise(V2 p, float r, int kind, Char* src);
    void  particle(uint8_t kind, V2 p, V2 v, float z, float vz, float life, float size, Color c); void decal(uint8_t kind, V2 p, float rot, float size, Color c = WHITE);
    void  blood(V2 p, V2 dir, float amt); void sparks(V2 p, V2 n, int k); void text(V2 p, const string& s, Color c, bool big = false); void addShake(float a) { shake = std::min(shake + a, 1.6f); }
    void  light(V2 p, float r, Color c, float in, float z = 18);
    int   difficulty() const;
};
constexpr int N_NARR = -1;                         // narrator speaker id
extern World world;
void levelBuild(int mission, World& w);            // levels.cpp
void visibility(const World& w, V2 o, float r, float extend, vector<V2>& out);   // sight / light polygon
