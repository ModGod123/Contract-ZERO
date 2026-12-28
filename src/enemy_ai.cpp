// enemy_ai.cpp - perception, squad tactics and boss behaviour.
// Senses run on a staggered timer; movement and aiming run every frame. Attack "tokens" limit how many shoot at once, so groups
// take turns suppressing while others flank; difficulty changes senses, aim, tokens and coordination, never health.
#include "world.hpp"
#include "audio.hpp"

static float speedOf(const Char& c) { static const float S[] = {0, 88, 92, 92, 114, 62, 104, 120, 0}; float s = S[c.type]; if (c.boss == BOSS_IVES || c.boss == BOSS_ASHE) s = 122; if (c.boss == BOSS_HOLLOWAY) s = 74; if (c.boss == BOSS_ANVIL) s = 84; return s; }
static void shout(World& w, Char& c, const char* s, Color k = C_BONE) { if (c.ai.sayT > 0) return; c.ai.sayT = rng.r(3, 6); w.text(c.p + V2{0, -17}, s, k); audio.at(S_SHOUT, c.p, .55f, rng.r(.85f, 1.15f)); }

static bool follow(World& w, Char& c, V2 goal, float speed, float dt) {      // returns true on arrival
    AIState& a = c.ai; a.repath -= dt;
    if (dist(c.p, goal) < 7) { w.moveChar(c, {0, 0}, 10, dt); return true; }
    if ((a.path.empty() || a.repath <= 0 || dist(a.goal, goal) > 26) && w.pathBudget > 0) { w.pathBudget--; a.goal = goal; a.repath = rng.r(.8f, 1.5f); a.pi = 0; if (!w.findPath(c.p, goal, a.path)) { a.path.clear(); a.repath = 1.5f; w.moveChar(c, {0, 0}, 8, dt); return true; } }
    if (a.path.empty()) { w.moveChar(c, {0, 0}, 8, dt); return false; }
    while (a.pi < a.path.size() && dist(c.p, a.path[a.pi]) < (a.pi + 1 < a.path.size() ? 9.f : 6.f)) a.pi++;
    if (a.pi >= a.path.size()) { a.path.clear(); w.moveChar(c, {0, 0}, 10, dt); return true; }
    V2 d = norm(a.path[a.pi] - c.p), sep{}; for (auto& o : w.chars) if (o.get() != &c && o->up() && !o->isPlayer()) { V2 q = c.p - o->p; float L = len(q); if (L < 16 && L > .1f) sep += q * ((16 - L) / (16 * L)); }
    d = norm(d + sep * .7f); a.stuckT = len(c.v) < speed * .2f ? a.stuckT + dt : 0; if (a.stuckT > .7f) { a.stuckT = 0; a.repath = 0; a.path.clear(); d = rng.dir(); }
    w.moveChar(c, d * speed, 9, dt); a.look = d; return false;
}
static void turnTo(Char& c, float ang, float rate, float dt) { c.face = wrapPi(c.face + clampf(angDiff(ang, c.face), -rate * dt, rate * dt)); }

static bool findCover(World& w, Char& c, V2 threat, float want, V2& out) {
    float best = 1e9f; bool ok = false;
    for (int i = 0; i < 20; i++) {
        V2 q = c.p + rng.dir() * rng.r(16, 130); int x = int(q.x / TILE), y = int(q.y / TILE); if (!w.walkable(x, y)) continue; q = {(x + .5f) * TILE, (y + .5f) * TILE};
        bool hard = !w.los(threat, q), soft = !hard && physRay(w.phys, q, q + norm(threat - q) * 20.f, CAT_LOW).hit; if (!hard && !soft) continue;
        bool taken = false; for (auto& o : w.chars) if (o.get() != &c && o->alive() && o->ai.hasCover && dist(o->ai.coverPos, q) < 18) taken = true; if (taken) continue;
        float s = dist(c.p, q) + std::fabs(dist(q, threat) - want) * .6f + (soft ? -25.f : 0); if (dist(q, threat) < 40) s += 200; if (s < best) { best = s; out = q; ok = true; }
    }
    return ok;
}
static V2 flankPoint(World& w, Char& c, V2 t) {                               // come at the target from roughly 90 degrees off the squad's line
    V2 d = norm(c.p - t); float side = c.id & 1 ? 1.f : -1.f; for (float a : {1.6f, 1.2f, 2.2f, .8f}) { V2 q = w.nearestWalkable(t + rot(d, side * a) * 95.f); if (dist(q, t) > 40 && w.los(q, t)) return q; } return w.nearestWalkable(t + d * 80.f);
}

void World::updateAI(Char& c, float dt) {
    AIState& a = c.ai; const DiffDef& D = DIFFS[difficulty()]; a.sayT -= dt; a.modeT += dt; a.dodgeT -= dt; a.nadeT -= dt; a.lostT += dt; a.special -= dt; a.fearT = std::max(0.f, a.fearT - dt * .25f);
    if (cheats.aiOff && c.hostile()) { moveChar(c, {0, 0}, 10, dt); a.burstT = 0; return; }
    if (c.st != CS_STAND) return;
    if (c.type == CT_DUMMY) { if (cfg.trainKind == 1) a.home = V2{lvl.w * TILE * .5f, 31 * TILE} + V2{std::sin(time * .9f + c.id * 2) * 80, std::cos(time * .6f + c.id) * 50}; return; }
    // ---- civilians
    if (c.type == CT_CIV) {
        for (auto& n : noises) if (n.kind != 0 && dist(n.p, c.p) < n.r && a.mode != AI_FLEE) { a.mode = AI_FLEE; a.modeT = 0; shout(*this, c, pick<const char*>({"RUN!", "OH GOD!", "GET DOWN!"}, rng.i(3))); }
        if (a.mode == AI_FLEE) { if (a.path.empty() || follow(*this, c, a.goal, 128, dt)) { V2 q = randomWalkable(c.p + norm(c.p - pl->p) * 160.f, 140); a.path.clear(); a.repath = 0; if (pathBudget > 0) { pathBudget--; findPath(c.p, q, a.path); a.goal = q; a.pi = 0; a.repath = 3; } } if (len(c.v) > 5) turnTo(c, angOf(c.v), 9, dt); if (a.modeT > 14) a.mode = AI_IDLE; }
        else moveChar(c, (a.home - c.p) * 2.f, 5, dt);
        return;
    }
    if (c.disarmed > 0 && c.boss) c.disarmed = std::max(0.f, c.disarmed - dt);
    if (c.flash > 0 || c.stagger > .15f) { moveChar(c, c.flash > 0 ? rng.dir() * 30.f : V2{0, 0}, 6, dt); a.burstT = 0; c.crouch = false; return; }

    // ---- who are we fighting
    Char* t = pl; if (cheats.infight) { t = nullptr; float b = 420; for (auto& o : chars) if (o.get() != &c && o->hostile() && o->alive()) { float d = dist(o->p, c.p); if (d < b) { b = d; t = o.get(); } } a.target = t; if (t) { a.aware = 1; if (a.mode != AI_COMBAT) { a.mode = AI_COMBAT; a.modeT = 0; } a.lastPos = t->p; a.lostT = 0; } }
    else a.target = nullptr;
    bool ghost = !cheats.infight && (cheats.invisible || cheats.ignorePlayer || cheats.noDetect);
    if (!t || !t->alive() || (ghost && t->isPlayer())) { a.sees = false; if (a.mode == AI_COMBAT || a.mode == AI_SEARCH || a.mode == AI_RETREAT) a.mode = a.patrol.empty() ? AI_IDLE : AI_PATROL; a.aware = 0; }
    // ---- senses, ~10 Hz per enemy
    float skill = (.7f + c.skill * .4f) / std::max(.1f, cheats.reaction > 0 ? 1.f : 1.f), reactMul = 1.f / std::max(.1f, cheats.reaction);
    a.think -= dt;
    if (a.think <= 0) {
        float step = .1f - a.think; a.think = .08f + rng.f() * .05f;
        if (t && t->alive() && !(ghost && t->isPlayer())) {
            V2 d = t->hitPos() - c.p; float L = len(d), view = 250 * D.view * (t->crouch ? .62f : 1) * (a.mode == AI_COMBAT ? 1.35f : 1), cone = a.mode == AI_COMBAT ? 2.f : 1.1f;
            bool in = L < view && (std::fabs(angDiff(angOf(d), c.face)) < cone || L < 22); a.sees = in && !inSmoke(c.p, t->hitPos()) && los(c.p, t->hitPos());
            if (a.sees && t->isPlayer() && t->cover && t->crouch && !t->aiming && std::fabs(t->lean) < .3f && physRay(phys, c.p, t->p, CAT_LOW).hit && L > 40 && a.mode != AI_COMBAT) a.sees = false;
            if (a.sees) { a.aware = std::min(1.f, a.aware + step * (2.2f - 1.5f * L / view) / (D.react * 1.15f) * skill); a.lastPos = t->p; a.lostT = 0; if (t->isPlayer() && a.aware >= 1) { lastKnown = t->p; lastKnownT = 0; } }
            else if (a.mode < AI_COMBAT) a.aware = std::max(0.f, a.aware - step * .12f);
        }
        if (!ghost) for (auto& n : noises) if (n.src != &c && !(n.src && n.src->hostile() && n.kind != 3) && dist(n.p, c.p) < n.r * D.view && a.mode < AI_COMBAT) {
            bool loud = n.kind == 1 || n.kind == 3; a.aware = std::max(a.aware, loud ? .75f : .45f); if (a.mode != AI_INVESTIGATE || loud) { if (a.mode != AI_INVESTIGATE) shout(*this, c, loud ? pick<const char*>({"SHOTS FIRED!", "GUNFIRE!", "WHAT WAS THAT?!"}, rng.i(3)) : pick<const char*>({"HM?", "WHO'S THERE?", "HEARD SOMETHING."}, rng.i(3))); a.mode = AI_INVESTIGATE; a.goal = nearestWalkable(n.p + rng.dir() * 14.f); a.home = a.home; a.modeT = -D.react; a.path.clear(); a.lastPos = n.p; } }
        if (a.aware >= 1 && a.mode < AI_COMBAT && a.sees) {
            a.mode = AI_COMBAT; a.modeT = 0; a.react = D.react * reactMul / skill * rng.r(.8f, 1.2f); shout(*this, c, pick<const char*>({"CONTACT!", "THERE HE IS!", "IT'S ZERO!", "ON HIM!"}, rng.i(4)), C_RED);
            for (auto& o : chars) if (o.get() != &c && o->hostile() && o->alive() && o->ai.mode < AI_COMBAT && dist(o->p, c.p) < 90 + 170 * D.coordination) { o->ai.mode = AI_COMBAT; o->ai.aware = 1; o->ai.modeT = 0; o->ai.react = D.react * reactMul * rng.r(1.1f, 1.8f); o->ai.lastPos = lastKnown; }
        }
    }
    float sp = speedOf(c);
    // ---- calm states
    if (a.mode == AI_IDLE || a.mode == AI_PATROL) {
        c.crouch = false; c.aim = toward(c.aim, 0, dt * 3); if (a.sees && a.aware > .3f && t) { turnTo(c, angOf(t->p - c.p), 4, dt); moveChar(c, {0, 0}, 8, dt); if (a.aware > .5f) shout(*this, c, "HEY. YOU."); return; }
        if (!a.patrol.empty()) { if (a.patWait > 0) { a.patWait -= dt; moveChar(c, {0, 0}, 8, dt); c.face += std::sin(time * 1.3f + c.id) * dt * .8f; } else if (follow(*this, c, a.patrol[a.patI], sp * .45f, dt)) { a.patI = (a.patI + 1) % a.patrol.size(); a.patWait = rng.r(1, 2.6f); a.path.clear(); } else if (len(c.v) > 6) turnTo(c, angOf(c.v), 5, dt); }
        else if (dist(c.p, a.home) > 10) { if (!follow(*this, c, a.home, sp * .5f, dt) && len(c.v) > 6) turnTo(c, angOf(c.v), 5, dt); } else { moveChar(c, {0, 0}, 8, dt); turnTo(c, a.homeFace + std::sin(time * .5f + c.id * 1.9f) * .7f, 1.6f, dt); }
        return;
    }
    c.aim = toward(c.aim, 1, dt * 5);
    if (a.mode == AI_INVESTIGATE || a.mode == AI_SEARCH) {
        c.crouch = false; alert = std::max(alert, 1);
        if (a.modeT < 0) { moveChar(c, {0, 0}, 8, dt); turnTo(c, angOf(a.lastPos - c.p), 6, dt); return; }
        if (follow(*this, c, a.goal, sp * (a.mode == AI_SEARCH ? .75f : .62f), dt)) { c.face += std::sin(time * 2.4f + c.id) * dt * 2.4f; a.pauseT -= dt; if (a.pauseT <= 0) { a.pauseT = rng.r(.9f, 1.8f); a.goal = randomWalkable(a.lastPos, 110); a.path.clear(); a.repath = 0; } } else if (len(c.v) > 6) turnTo(c, angOf(c.v), 6, dt);
        if (a.modeT > (a.mode == AI_SEARCH ? 16 : 11)) { a.mode = a.patrol.empty() ? AI_IDLE : AI_PATROL; a.modeT = 0; a.path.clear(); a.aware = 0; shout(*this, c, pick<const char*>({"NOTHING.", "LOST HIM.", "MUST BE RATS."}, rng.i(3))); }
        return;
    }
    // ---- fighting
    combatT = 4; alert = 2; if (!t) return; if (a.react > 0) a.react -= dt;
    const bool gun = isGun(c.g().w) && c.disarmed <= 0; V2 tp = a.sees ? t->hitPos() : a.lastPos; if (!a.sees && lastKnownT < a.lostT && D.coordination > .5f && t->isPlayer()) { tp = a.lastPos = lastKnown; }          // radioed position
    float L = dist(c.p, tp), aggr = D.aggression * cheats.aggression; WClass wc = c.wd().cls;
    if (a.lostT > 5 && lastKnownT > 5 && t->isPlayer()) { a.mode = AI_SEARCH; a.modeT = 0; a.goal = nearestWalkable(a.lastPos); a.path.clear(); c.crouch = false; shout(*this, c, "FIND HIM."); return; }

    // elites read your aim and slip it
    bool nimble = c.type == CT_ELITE || c.boss == BOSS_PROXY || c.boss == BOSS_CASS || c.boss == BOSS_AUREL || c.boss == BOSS_ASHE || c.boss == BOSS_JUNO || c.boss == BOSS_IVES;
    if (nimble && a.dodgeT <= 0 && a.sees && t->isPlayer() && std::fabs(angDiff(angOf(c.p - t->p), t->face)) < .14f && (t->kickV > .3f || t->aiming) && rng.chance(dt * 5 * aggr)) { V2 s = perp(norm(t->p - c.p)) * (rng.chance(.5f) ? 1.f : -1.f); if (!physRay(phys, c.p, c.p + s * 50.f, SOLID).hit && walkable(int((c.p.x + s.x * 44) / TILE), int((c.p.y + s.y * 44) / TILE))) { setState(c, CS_ROLL, .42f, s); c.iframes = .26f; a.dodgeT = mix(4.5f, 1.8f, sat(aggr / 1.3f)); audio.at(S_ROLL, c.p, .6f); return; } }

    // boss set pieces
    if (c.boss) {
        float hpk = c.hp / c.maxHp; if (a.phase == 0 && hpk < .55f) { a.phase = 1; if (c.boss == BOSS_CASS || c.boss == BOSS_TELLER || c.boss == BOSS_HOLLOWAY || c.boss == BOSS_JUNO) { if (!cheats.noReinf) spawnReinforcements(2); shout(*this, c, "GET IN HERE!", C_RED); } if (c.boss == BOSS_PROXY) { c.gun[1] = {W_SMG2, 36, 999}; c.cur = 1; shout(*this, c, "SLOPPY.", C_RED); } if (c.boss == BOSS_ASHE) c.skill += .4f; }
        if (c.boss == BOSS_PROXY && a.phase == 1 && hpk < .28f) { a.phase = 2; c.gun[2].w = W_SWORD; c.cur = 2; c.disarmed = 0; shout(*this, c, "ENOUGH.", C_RED); }
        if (c.boss == BOSS_ANVIL || c.boss == BOSS_ASHE || (c.boss == BOSS_IVES) || (c.boss == BOSS_PROXY && a.phase == 2)) {      // telegraphed charge; whiffing into a wall leaves her open
            if (a.special > 0 && a.phase >= 10) { float k = a.special; if (k > .75f) { moveChar(c, dirOf(c.face) * -14.f, 10, dt); turnTo(c, angOf(tp - c.p), 7, dt); c.crouch = true; if (rng.chance(dt * 30)) particle(PK_DUST, c.p, rng.dir() * 20.f, 1, 5, .5f, 5, rgb(0xb0a890, 120)); }
                else { c.crouch = false; V2 f = dirOf(c.face); moveChar(c, f * (c.boss == BOSS_ANVIL ? 300.f : 340.f), 22, dt); if (dist(t->p, c.p) < c.r + t->r + 4 && t->iframes <= 0 && t->up()) { damage(*t, c.boss == BOSS_ANVIL ? 34 : 26, f, DM_MELEE, &c, 60); if (t->alive() && !(t->isPlayer() && cheats.noRagdoll)) knockdown(*t, f * 210.f, false); audio.at(c.boss == BOSS_ANVIL ? S_BLUNT : S_SLASH, t->p); addShake(.5f); a.special = 0; }
                    if (physRay(phys, c.p, c.p + f * (c.r + 5), CAT_WALL | CAT_PROP).hit) { a.special = 0; c.stagger = 1.7f; audio.at(S_BODY, c.p); addShake(.6f); text(c.p + V2{0, -18}, "OPEN", C_AMBER, true); } }
                if (a.special <= 0) { a.phase -= 10; a.special = -.01f; a.dodgeT = 2; } return; }
            if (a.phase >= 10) a.phase -= 10;
            if (a.sees && L > 50 && L < 190 && a.special < -3.2f / aggr && t->up()) { a.special = 1.35f; a.phase += 10; shout(*this, c, c.boss == BOSS_ANVIL ? "MOVE!" : "...", C_RED); return; }
        }
    }
    // retreat when hurt or frightened
    if (a.mode != AI_RETREAT && !c.boss && c.type != CT_HEAVY && c.type != CT_ELITE && ((c.hp < c.maxHp * .35f && gun) || a.fearT > 3.4f) && a.modeT > 1 && rng.chance(dt * 1.2f / aggr)) { a.mode = AI_RETREAT; a.modeT = 0; a.hasCover = findCover(*this, c, t->p, L + 90, a.coverPos); shout(*this, c, pick<const char*>({"FALL BACK!", "I'M HIT!", "COVER ME!"}, rng.i(3)), C_AMBER); }
    if (a.mode == AI_RETREAT) { c.crouch = false; bool there = !a.hasCover || follow(*this, c, a.coverPos, sp * 1.12f, dt); if (len(c.v) > 6 && !there) turnTo(c, angOf(c.v), 9, dt); if (there) { c.crouch = true; moveChar(c, {0, 0}, 8, dt); turnTo(c, angOf(tp - c.p), 6, dt); startReload(c); } if (a.modeT > 4.5f || (there && a.sees && L < 90)) { a.mode = AI_COMBAT; a.modeT = 0; a.fearT = 0; a.hasCover = false; } return; }
    // call it in
    if (a.mode == AI_CALL) { moveChar(c, {0, 0}, 8, dt); c.crouch = true; if (a.modeT > 2.4f) { a.mode = AI_COMBAT; a.modeT = 0; c.crouch = false; if (reinfT < 0 && reinfLeft > 0 && !cheats.noReinf) { reinfT = 8 / D.reinforce; reinfLeft--; say(LK_TAC, "Copy. Units on the way to you."); } } return; }
    if (cfg.mission < 10 && !a.called && reinfLeft > 0 && reinfT < 0 && !cheats.noReinf && c.type != CT_THUG && !c.boss && a.modeT > 5 && !a.sees && L > 90 && rng.chance(dt * .25f * D.reinforce)) { a.called = true; a.mode = AI_CALL; a.modeT = 0; shout(*this, c, "SEND BACKUP!", C_AMBER); audio.at(S_RADIO, c.p); return; }

    // ---- melee fighters
    if (!gun) {
        c.crouch = false; if (c.disarmed > 0 && c.gun[0].w == W_FISTS && c.gun[1].w == W_FISTS) for (size_t i = 0; i < items.size(); i++) if (items[i].kind == IT_WEAPON && isGun(items[i].w) && !items[i].hot && items[i].z <= 0 && dist(items[i].p, c.p) < 60 && dist(items[i].p, t->p) > 40) { if (follow(*this, c, items[i].p, sp, dt) || dist(items[i].p, c.p) < 9) { giveWeapon(c, items[i].w, std::max(1, items[i].ammo), 999, false); c.disarmed = 0; items.erase(items.begin() + i); a.path.clear(); } return; }
        bool turn = tokens < D.tokens || c.atkT > 0 || c.boss; float reach = std::max(17.f, c.wd().reach * .8f);
        if (a.sees && L < reach + 6) { turnTo(c, angOf(tp - c.p), 9, dt); moveChar(c, {0, 0}, 9, dt); if (a.react <= 0 && turn && c.atkT <= 0 && a.pauseT <= 0 && t->up()) { startMelee(c, rng.chance(.25f)); a.pauseT = (c.boss ? .25f : .55f) * rng.r(.8f, 1.5f) / aggr; } a.pauseT -= dt; }
        else if (!turn && L < 60) { V2 d = norm(tp - c.p); moveChar(c, perp(d) * ((c.id & 1) ? 34.f : -34.f), 6, dt); turnTo(c, angOf(d), 7, dt); }      // circle until there is an opening
        else { a.pauseT = 0; follow(*this, c, tp, sp * 1.08f, dt); if (a.sees) turnTo(c, angOf(tp - c.p), 8, dt); else if (len(c.v) > 6) turnTo(c, angOf(c.v), 8, dt); }
        return;
    }
    // ---- shooters
    float turnRate = 5.2f + 3 * c.skill; turnTo(c, a.sees || a.hasCover || len(c.v) < 20 ? angOf(tp - c.p) : angOf(c.v), turnRate, dt);
    if (c.g().mag <= 0 && c.reloadT <= 0) { startReload(c); a.burstT = 0; if (!a.hasCover) a.hasCover = findCover(*this, c, tp, L, a.coverPos); if (rng.chance(.5f)) shout(*this, c, "RELOADING!"); }
    // role, re-dealt every few seconds
    a.coverT -= dt; if (a.coverT <= 0) {
        a.coverT = rng.r(2.4f, 4.2f); float r = rng.f(); bool brave = c.type == CT_HEAVY || wc == WC_SHOTGUN || c.boss == BOSS_HOLLOWAY;
        a.role = brave ? AR_PUSH : r < D.coordination * .45f ? AR_FLANK : r < D.coordination * .45f + aggr * .28f ? AR_PUSH : r < .8f ? AR_HOLD : AR_SUPPRESS;
        if (c.boss == BOSS_JUNO || c.g().w == W_MARKSMAN) a.role = AR_HOLD;
        a.hasCover = a.role == AR_HOLD || a.role == AR_SUPPRESS ? findCover(*this, c, tp, wc == WC_RIFLE ? 170 : 115, a.coverPos) : false; if (a.role == AR_FLANK) { a.coverPos = flankPoint(*this, c, tp); if (rng.chance(.4f)) shout(*this, c, "FLANKING!"); } a.path.clear(); a.repath = 0; a.peek = false; a.pauseT = 0;
    }
    float want = wc == WC_SHOTGUN ? 52 : wc == WC_SMG ? 84 : 118; if (c.type == CT_HEAVY) want = 62;
    // movement
    if (c.reloadT > 0 && a.hasCover) { if (follow(*this, c, a.coverPos, sp, dt)) c.crouch = true; else c.crouch = false; }
    else if (a.hasCover) {
        a.pauseT -= dt; bool at_ = dist(c.p, a.coverPos) < 9;
        if (!a.peek) { if (!at_) { c.crouch = false; follow(*this, c, a.coverPos, sp, dt); } else { moveChar(c, {0, 0}, 10, dt); c.crouch = c.cover = true; if (a.pauseT <= 0) { a.peek = true; a.pauseT = rng.r(1.1f, 2.2f); a.path.clear(); } } }
        else { c.crouch = false; if (a.sees) moveChar(c, {0, 0}, 9, dt); else follow(*this, c, tp, sp * .7f, dt); if (a.pauseT <= 0) { a.peek = false; a.pauseT = rng.r(.6f, 1.5f) / aggr; a.path.clear(); } }
    } else if (a.role == AR_FLANK && dist(c.p, a.coverPos) > 14) { c.crouch = false; follow(*this, c, a.coverPos, sp * 1.05f, dt); }
    else { c.crouch = false; if (!a.sees || L > want + 14) follow(*this, c, tp, sp * (a.sees ? .72f : .9f), dt); else if (L < want - 24) { V2 bk = norm(c.p - tp); if (walkable(int((c.p.x + bk.x * 16) / TILE), int((c.p.y + bk.y * 16) / TILE))) moveChar(c, bk * sp * .6f, 7, dt); else moveChar(c, perp(bk) * sp * .5f, 7, dt); } else { V2 d = perp(norm(tp - c.p)) * ((int(time * .7f + c.id) & 1) ? 1.f : -1.f); if (walkable(int((c.p.x + d.x * 14) / TILE), int((c.p.y + d.y * 14) / TILE))) moveChar(c, d * sp * .42f, 6, dt); else moveChar(c, {0, 0}, 6, dt); } }
    // grenades flush out anyone sitting still
    if (c.gun[3].mag > 0 && isThrow(c.gun[3].w) && a.nadeT <= 0 && a.lostT > .9f && a.lostT < 6 && L > 75 && L < 230 && !physRay(phys, c.p, c.p + norm(tp - c.p) * 40.f, CAT_WALL).hit) { V2 g = a.goal; a.goal = tp; throwItem(c, c.gun[3].w, angOf(tp - c.p), 1); a.goal = g; c.gun[3].mag--; a.nadeT = rng.r(7, 12); shout(*this, c, c.gun[3].w == W_FLASH ? "FLASH OUT!" : "GRENADE!", C_RED); return; }
    // fire control
    float aimOff = std::fabs(angDiff(angOf(tp - c.p), c.face)); bool canSee = a.sees && a.react <= 0 && c.reloadT <= 0; bool sniper = c.g().w == W_MARKSMAN || c.g().w == W_MAGNUM;
    if (sniper) { if (!canSee) { a.burstT = 0; } else { a.burstT += dt; turnTo(c, angOf(tp - c.p), 2.4f, dt); if (a.burstT > (1.05f - .3f * sat(aggr - .5f)) && aimOff < .1f && c.fireCd <= 0) { tryFire(c, c.face); a.burstT = 0; a.react = .7f / aggr; } } return; }
    if (a.burstT <= 0 && canSee && aimOff < .3f && (tokens < D.tokens || c.boss || L < 60)) { a.burstT = wc == WC_SHOTGUN || wc == WC_REVOLVER ? .5f : wc == WC_PISTOL ? rng.r(.5f, 1.f) : rng.r(.35f, .8f); tokens++; }
    if (a.burstT > 0) {
        a.burstT -= dt; bool supp = a.role == AR_SUPPRESS && !a.sees && a.lostT < 1.6f;
        if ((canSee || supp) && aimOff < .35f) {
            float err = D.aimErr / std::max(.1f, cheats.accuracy) / (.6f + .4f * c.skill) * (1 + len(t->v) / 170 + (t->st == CS_ROLL ? 1.4f : 0)) * (a.modeT < 1.2f ? 1.5f : 1); float cad = wc == WC_PISTOL ? .24f : wc == WC_REVOLVER ? .55f : 0; float lead = L / 900; float ang = angOf(tp + t->v * lead * .6f * D.coordination - c.p) + (rng.f() + rng.f() - 1) * err;
            if (c.fireCd <= 0 && tryFire(c, ang) && cad > 0) c.fireCd = std::max(c.fireCd, cad * rng.r(.9f, 1.4f) / aggr);
        }
        if (a.burstT <= 0) a.react = std::max(a.react, rng.r(.35f, .95f) / aggr * (c.boss ? .6f : 1));
    }
}
