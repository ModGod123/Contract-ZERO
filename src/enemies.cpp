// enemies.cpp - character archetypes, bosses and spawning.
#include "world.hpp"
#include "progression.hpp"

struct TypeDef { float hp, armor, build, skill; int looks[3]; int nLooks; };
static const TypeDef TYPES[] = {
    {100, 0, 1, 1, {LK_ZERO}, 1}, {85, 0, 1, .8f, {LK_GUARD, LK_GUARD2}, 2}, {78, 0, 1, .65f, {LK_THUG, LK_THUG2, LK_THUG3}, 3}, {100, 70, 1.08f, 1.1f, {LK_TAC}, 1},
    {135, 25, 1, 1.5f, {LK_ELITE, LK_ELITE2}, 2}, {330, 140, 1.38f, .8f, {LK_HEAVY}, 1}, {480, 60, 1, 1.5f, {LK_PROXY}, 1}, {40, 0, .95f, .3f, {LK_CIV1, LK_CIV2, LK_CIV3}, 3}, {260, 0, 1, 1, {LK_DUMMY}, 1}};
struct BossDef { const char* name; int look; float hp, armor, build; };
static const BossDef BOSSES[BOSS_COUNT] = {{"", 0, 0, 0, 1}, {"CASS VANTRY", LK_CASS, 360, 0, 1}, {"AUREL LIND", LK_AUREL, 300, 0, 1}, {"IVES LIND", LK_IVES, 380, 0, 1}, {"BRAM HOLLOWAY", LK_HOLLOWAY, 560, 160, 1.34f}, {"MOTHER ANVIL", LK_ANVIL, 620, 0, 1.36f},
    {"THE TELLER", LK_TELLER, 400, 80, 1}, {"JUNO FALK", LK_JUNO, 380, 0, .98f}, {"CORRIGAN ASHE", LK_ASHE, 540, 0, .98f}, {"THE PROXY", LK_PROXY, 760, 60, 1}};
const char* AI_NAME[8] = {"IDLE", "PATROL", "INVESTIGATE", "COMBAT", "SEARCH", "RETREAT", "FLEE", "CALLING"};

Char* World::spawn(CharType t, V2 pos, float face, WId w, BossId boss, int look) {
    auto up = std::make_unique<Char>(); Char& c = *up; const TypeDef& d = TYPES[t];
    c.type = t; c.boss = boss; c.id = nextId++; c.face = face; c.hp = c.maxHp = d.hp; c.armor = d.armor; c.build = d.build; c.skill = d.skill;
    c.look = look >= 0 ? look : d.looks[rng.i(d.nLooks)];
    if (boss) { const BossDef& b = BOSSES[boss]; c.name = b.name; c.look = b.look; c.hp = c.maxHp = b.hp; c.armor = b.armor; c.build = b.build; }
    c.r = 5.4f * std::sqrt(c.build);
    if (t != CT_PLAYER) {
        int slot = isSidearm(w) ? 0 : isGun(w) ? 1 : 2; c.cur = slot; c.gun[slot].w = w; if (isGun(w)) { c.gun[slot].mag = WEAPONS[w].mag; c.gun[slot].reserve = 999; }
        if (t == CT_TAC || t == CT_ELITE || boss) { c.gun[3].w = t == CT_TAC && rng.chance(.4f) ? W_FLASH : W_GRENADE; c.gun[3].mag = boss == BOSS_HOLLOWAY || boss == BOSS_PROXY ? 5 : rng.chance(.5f) ? 1 : 0; }
        c.ai.home = pos; c.ai.homeFace = face; c.ai.think = rng.f() * .4f; c.ai.nadeT = rng.r(4, 9);
    }
    c.pose.wang = 0; c.p = pos;
    c.tag = {TAG_CHAR, &c};
    c.body = physCircle(phys, pos, c.r, true, c.build * 1.2f, CAT_CHAR, SOLID | CAT_CHAR | CAT_LEDGE, &c.tag); c.hasBody = true;
    c.elev = lvl.elevAt(pos); teleport(c, pos);
    chars.push_back(std::move(up)); return chars.back().get();
}
void World::spawnGroup(int g) {
    for (size_t i = 0; i < deferred.size();) {
        if (deferred[i].group != g) { i++; continue; }
        SpawnDef d = deferred[i]; deferred.erase(deferred.begin() + i);
        Char* e = spawn(d.t, nearestWalkable(d.p), d.face, d.w, d.boss, d.look); e->group = g; e->ai.patrol = d.patrol;
        if (!cfg.freeplay && e->hostile()) { e->ai.mode = AI_COMBAT; e->ai.aware = 1; e->ai.react = .8f; lastKnown = pl->p; lastKnownT = 0; }   // reinforcements already know where you are
        if (d.boss && !bossSeen) bossIntro = e;
    }
}
