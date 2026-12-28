// mission_runtime.cpp - objectives, radio, reinforcements, survival waves and the training arena.
#include "world.hpp"
#include "audio.hpp"
#include "progression.hpp"

void World::say(int who, const string& s) { if (s.empty()) return; RadioLine r{who, s}; r.dur = 1.6f + s.size() * .052f; radio.push_back(r); }
int World::aliveInGroup(int g) const { int n = 0; for (auto& c : chars) n += c->hostile() && c->alive() && c->group == g; for (auto& d : deferred) n += d.group == g; return n; }
int World::hostilesAlive() const { int n = 0; for (auto& c : chars) n += c->hostile() && c->alive(); return n; }

void World::startObjective(size_t i) {
    objI = i; objCount = 0; objTimer = 0; const Objective& o = def->obj[i];
    if (o.unlock) { for (auto& d : doors) if (d->key == o.unlock && d->locked) { d->locked = false; if (!d->dead) b2RevoluteJoint_SetLimits(d->joint, -1.75f, 1.75f); } rebuildNav(); }
    if (o.spawn) spawnGroup(o.spawn);
    for (auto& l : o.onStart) say(l.who, l.text);
    if (weaponsLocked && i >= 5) { weaponsLocked = false; for (int s = 0; s < 4; s++) if (lockedGuns[s].w != W_FISTS) pl->gun[s] = lockedGuns[s]; pl->cur = pl->gun[1].w != W_FISTS ? 1 : 0; audio.play(S_PICKUP); text(pl->p + V2{0, -16}, "WEAPONS RETURNED", C_AMBER, true); }
}
void World::finishObjective() {
    const Objective& o = def->obj[objI]; for (auto& l : o.onDone) say(l.who, l.text); audio.play(S_STAMP, .7f); stats.score += 250;
    if (cfg.mission == 4 && objI == 0 && !cheats.noRestrict) { weaponsLocked = true; releaseHeld(*pl, false); for (int s = 0; s < 4; s++) { lockedGuns[s] = pl->gun[s]; pl->gun[s] = Gun{}; } pl->cur = 2; pl->reloadT = 0; }
    if (objI + 1 < def->obj.size()) startObjective(objI + 1); else { objI++; complete = true; endT = 0; audio.play(S_STING); audio.sting = true; }
}
V2 World::objectivePos() const {
    if (!def || cfg.freeplay || objI >= def->obj.size()) return {-1, -1}; const Objective& o = def->obj[objI];
    if (o.type == O_REACH) return {o.x * TILE, o.y * TILE};
    float b = 1e9f; V2 r{-1, -1};
    if (o.type == O_USE || o.type == O_DESTROY || o.type == O_CHOICE) { for (auto& p : props) if (!p->dead && (p->objTag == o.tag || (o.type == O_CHOICE && p->objTag == o.tag + 1)) && dist(p->p, pl->p) < b) { b = dist(p->p, pl->p); r = p->p; } }
    if (o.type == O_KILLGROUP) for (auto& c : chars) if (c->alive() && c->hostile() && c->group == o.tag && dist(c->pos(), pl->p) < b) { b = dist(c->pos(), pl->p); r = c->pos(); }
    return r;
}
void World::spawnReinforcements(int n) {
    int m = cfg.mission; CharType t = m >= 5 ? CT_TAC : m == 0 || m == 3 ? CT_THUG : CT_GUARD;
    for (int i = 0; i < n; i++) { V2 q = pl->p; for (int k = 0; k < 30; k++) { V2 c = randomWalkable(pl->p + rng.dir() * rng.r(230, 380), 40); if (dist(c, pl->p) > 190 && !los(pl->p, c)) { vector<V2> path; if (findPath(c, pl->p, path)) { q = c; break; } } } if (dist(q, pl->p) < 100) continue;
        Char* e = spawn(t, q, 0, pick<WId>({W_SMG, W_PISTOL, W_PUMP, W_RIFLE}, rng.i(t == CT_TAC ? 4 : 3))); e->ai.mode = AI_COMBAT; e->ai.aware = 1; e->ai.lastPos = pl->p; e->ai.react = .6f; }
    lastKnown = pl->p; lastKnownT = 0;
}
void World::updateMission(float dt) {
    alarmT = std::max(0.f, alarmT - dt); if (alarmT > 0 && std::fmod(alarmT, 1.4f) < dt) audio.play(S_ALARM, .25f);
    if (reinfT > 0) { reinfT -= dt; if (reinfT <= 0) { reinfT = -1; if (!cheats.noReinf && !complete) { spawnReinforcements(2 + (difficulty() >= 2)); say(LK_TAC, "Backup on site. Moving to his position."); } } }
    if (combatT <= 0) alert = std::min(alert, 1); bool any = false; for (auto& c : chars) any |= c->alive() && c->hostile() && c->ai.mode >= AI_INVESTIGATE; if (!any) alert = 0;
    if (failed || complete) { endT += dt > 0 ? dt : 0; return; }
    if (cfg.mission == M_SURVIVAL) { updateSurvival(dt); return; }
    if (cfg.mission == M_TRAINING) { updateTraining(dt); return; }
    if (cfg.freeplay || def->obj.empty()) return;
    const Objective& o = def->obj[objI]; bool done = false; auto left = [&](int tag) { int n = 0; for (auto& p : props) n += !p->dead && p->objTag == tag; return n; };
    switch (o.type) {
        case O_REACH: done = dist(pl->p, {o.x * TILE, o.y * TILE}) < 26 && pl->up(); break;
        case O_KILLGROUP: done = aliveInGroup(o.tag) == 0; break;
        case O_USE: done = left(o.tag) == 0; break;
        case O_DESTROY: done = left(o.tag) == 0; break;
        case O_SURVIVE: done = cheats.noTimers || objTimer >= o.time; break;
        case O_CHOICE: done = choice != 0; break;
    }
    if (!done && o.limit > 0 && !cheats.noTimers && objTimer > o.limit) { say(LK_MARTA, "The gate's down. I'm sorry, dear."); pl->hp = 0; kill(*pl, {0, 1}, nullptr, DM_FALL); return; }
    if (done) finishObjective();
}

// ------------------------------------------------------------------ survival
void World::updateSurvival(float dt) {
    static float hazard = 12; int alive = hostilesAlive();
    if (waveLeft > 0) {
        waveT -= dt; int cap = std::min(5 + wave, 16);
        if (waveT <= 0 && alive < cap) {
            waveT = std::max(.35f, 1.1f - wave * .05f); waveLeft--; V2 s = spawns[rng.i(int(spawns.size()))]; for (int k = 0; k < 6 && dist(s, pl->p) < 170; k++) s = spawns[rng.i(int(spawns.size()))];
            float r = rng.f(); CharType t = CT_THUG; WId w = pick<WId>({W_PISTOL, W_KNIFE, W_PIPE, W_REVOLVER, W_SMG}, rng.i(3 + std::min(2, wave / 2)));
            bool eliteWave = wave % 4 == 0; if (eliteWave && r < .7f) { t = CT_ELITE; w = pick<WId>({W_PISTOL45, W_SMG2, W_SWORD, W_MAGNUM}, rng.i(4)); } else if (wave > 6 && r < .14f) { t = CT_HEAVY; w = pick<WId>({W_PUMP, W_AUTOSG}, rng.i(2)); } else if (wave > 4 && r < .45f) { t = CT_TAC; w = pick<WId>({W_SMG, W_RIFLE, W_PUMP}, rng.i(3)); } else if (wave > 1 && r < .75f) { t = CT_GUARD; w = pick<WId>({W_PISTOL, W_SMG, W_PUMP}, rng.i(3)); }
            Char* e = nullptr; if (wave % 5 == 0 && waveLeft == 0) { static const BossId B[] = {BOSS_CASS, BOSS_HOLLOWAY, BOSS_ANVIL, BOSS_ASHE, BOSS_PROXY}; static const WId BW[] = {W_SMG2, W_AUTOSG, W_HAMMER, W_SWORD, W_PISTOL45}; int k = (wave / 5 - 1) % 5; e = spawn(CT_BOSS, s, 0, BW[k], B[k]); say(N_NARR, e->name + " has come to collect."); } else e = spawn(t, s, 0, w);
            e->ai.mode = AI_COMBAT; e->ai.aware = 1; e->ai.lastPos = pl->p; e->ai.react = .5f; lastKnown = pl->p; lastKnownT = 0;
        }
    } else if (alive == 0) {
        waveT -= dt; if (waveT <= 0) {
            if (wave > 0) stats.score += 400 * wave; wave++; stats.wave = wave; waveLeft = 3 + int(wave * 1.5f); waveT = 1.5f; text(pl->p + V2{0, -34}, wave % 5 == 0 ? fmt("WAVE %d - COLLECTOR", wave) : wave % 4 == 0 ? fmt("WAVE %d - ELITES", wave) : fmt("WAVE %d", wave), C_AMBER, true); audio.play(S_STAMP);
            V2 c{32 * TILE, 25 * TILE}; items.push_back({IT_AMMO, randomWalkable(c, 90)}); if (wave > 1) items.push_back({IT_HEALTH, randomWalkable(c, 90)}); Item it{IT_WEAPON, randomWalkable(c, 100)}; it.w = pick<WId>({W_SMG, W_PUMP, W_RIFLE, W_SMG2, W_AUTOSG, W_BATTLE, W_MAGNUM, W_SWORD, W_GRENADE, W_TKNIFE}, rng.i(std::min(10, 3 + wave))); it.ammo = isThrow(it.w) ? 2 : WEAPONS[it.w].mag; it.reserve = WEAPONS[it.w].mag * 2; items.push_back(it);
        }
    } else { waveT = 4; for (auto& c : chars) if (c->hostile() && c->alive()) { c->ai.lostT = std::min(c->ai.lostT, 1.f); if (c->ai.mode != AI_COMBAT && c->ai.mode != AI_RETREAT) { c->ai.mode = AI_COMBAT; c->ai.lastPos = pl->p; } } lastKnownT = 0; lastKnown = pl->p; }
    if (wave >= 3) { hazard -= dt; if (hazard < 1.2f && hazard + dt >= 1.2f) { safeHaz = randomWalkable(pl->p, 60); text(safeHaz, "!", C_RED, true); audio.at(S_FIRE, safeHaz, .8f); } if (hazard < 1.2f && rng.chance(dt * 40)) sparks(safeHaz, rng.dir(), 1); if (hazard <= 0) { hazard = std::max(5.f, 14.f - wave * .5f); audio.at(S_GLASS, safeHaz); for (int i = 0; i < 5; i++) fires.push_back({safeHaz + rng.dir() * rng.r(0, 20), 10, rng.r(4, 6)}); light(safeHaz, 160, rgb(0xff8030), 2.2f); } }   // petrol bombs from the rooftops
}
void World::updateTraining(float dt) {
    int n = 0; for (auto& c : chars) n += c->group == 77 && c->alive();
    waveT -= dt; if (n < cfg.trainCount && waveT <= 0) {
        waveT = 1.2f; V2 q = randomWalkable({31 * TILE, 32 * TILE}, 80); CharType t = cfg.trainKind < 2 ? CT_DUMMY : cfg.trainKind == 2 ? CT_GUARD : cfg.trainKind == 3 ? CT_TAC : CT_ELITE;
        Char* e = spawn(t, q, PI, cfg.trainKind < 2 ? W_FISTS : pick<WId>({W_PISTOL, W_SMG, W_KNIFE, W_PUMP}, rng.i(4))); e->group = 77; e->ai.home = q;
    }
    if (pl->alive()) { pl->hp = std::min(pl->maxHp, pl->hp + dt * 12); for (int s = 0; s < 2; s++) if (isGun(pl->gun[s].w)) pl->gun[s].reserve = std::max(pl->gun[s].reserve, WEAPONS[pl->gun[s].w].mag * 2); if (pl->gun[3].w == W_FISTS || pl->gun[3].mag <= 0) pl->gun[3] = {W_TKNIFE, 3, 0}; }
}
