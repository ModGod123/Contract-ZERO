// character.cpp - shared body logic for everyone: movement, falling, ragdoll hand-over, status effects, procedural animation.
#include "world.hpp"
#include "audio.hpp"

V2 Char::muzzlePos() const {
    static const float L[] = {0, 8, 9, 9, 9.5f, 15, 15, 20, 17, 20, 21, 21, 22};
    V2 h = xy(sk.ha[1]); if (len(h) < 1) h = p;
    return h + dirOf(sk.wyaw) * (isGun(gun[cur].w) ? L[gun[cur].w] * .85f : 6.f);
}
static void filter(Char& c, uint64_t mask) { b2ShapeId s; if (b2Body_GetShapes(c.body, &s, 1)) { b2Filter f = b2Shape_GetFilter(s); if (f.maskBits != mask) { f.maskBits = mask; b2Shape_SetFilter(s, f); } } }

void World::teleport(Char& c, V2 p) {
    if (c.ragOn) recover(c);
    c.p = p; c.v = {}; c.elev = lvl.elevAt(p); c.tailInit = false; if (c.hasBody) b2Body_SetTransform(c.body, toB(p), b2MakeRot(0)); if (c.hasBody) b2Body_SetLinearVelocity(c.body, {0, 0});
    c.sk = solveSkel(c.pose, p, c.face, 0, c.build);
}
void World::setState(Char& c, CState s, float dur, V2 dir) { c.st = s; c.stT = 0; c.stDur = dur; c.stDir = dir; if (s == CS_STAND) c.vaultProp = nullptr; }

void World::knockdown(Char& c, V2 vel, bool dead) {
    if (c.isPlayer() && cheats.noRagdoll && !dead) return;
    if (c.holding) releaseHeld(c, false);
    if (c.heldBy) { c.heldBy->holding = nullptr; c.heldBy = nullptr; }
    c.reloadT = 0; c.atkT = 0; c.useScript = false; c.throwT = 0;
    if (!c.ragOn) {
        V2 fall = len(c.bal.lean) > 1.5f ? c.bal.lean : vel;
        c.from = c.sk; c.blendT = 0; c.blendDur = .26f;
        c.rag.create(phys, c.sk, vel * .7f + c.v * .5f, fall, &c, std::sqrt(c.build)); c.ragOn = true; b2Body_Disable(c.body);
    } else c.rag.impulse(c.rag.pos(), vel);
    c.downT = 0; c.settled = false; c.bal = {};
    if (dead) { c.st = CS_DEAD; c.rag.goal = RG_LIMP; } else { setState(c, CS_DOWN); c.rag.goal = RG_BRACE; }
    c.rag.tone = dead ? .55f : 1;
}
void World::recover(Char& c) {                                 // ragdoll -> get-up animation
    if (!c.ragOn) return;
    V2 q = c.rag.pos(); c.from = c.sk; c.blendT = 0; c.blendDur = .3f;
    float ang = bodyAng(c.rag.body[Ragdoll::TORSO]); c.rag.destroy(); c.ragOn = false;
    V2 s = nearestWalkable(q); if (dist(s, q) < 14 && !lvl.isSolid(int(q.x / TILE), int(q.y / TILE)) && walkable(int(q.x / TILE), int(q.y / TILE))) s = q;
    c.p = s; c.face = c.isPlayer() ? c.face : ang; c.v = {}; c.elev = lvl.elevAt(s);
    b2Body_SetTransform(c.body, toB(s), b2MakeRot(0)); b2Body_Enable(c.body); b2Body_SetLinearVelocity(c.body, {0, 0});
    if (c.alive()) setState(c, CS_GETUP, c.isPlayer() ? .42f : .62f);
}
void World::moveChar(Char& c, V2 want, float accel, float dt) {
    if (dt <= 0) { if (!c.isPlayer() && c.hasBody && b2Body_IsEnabled(c.body)) b2Body_SetLinearVelocity(c.body, {0, 0}); return; }
    c.v = c.v + (want - c.v) * damp(accel, dt);
    if (!c.isPlayer() && c.hasBody && b2Body_IsEnabled(c.body)) b2Body_SetLinearVelocity(c.body, toB(c.v));
}

void World::updateChar(Char& c, float dt) {
    if (dt <= 0 && !c.isPlayer()) { if (c.hasBody && !c.ragOn && b2Body_IsEnabled(c.body)) b2Body_SetLinearVelocity(c.body, {0, 0}); return; }
    auto dec = [&](float& t) { t = std::max(0.f, t - dt); };
    dec(c.fireCd); dec(c.stagger); dec(c.disarmed); dec(c.flash); dec(c.iframes); dec(c.muzzle); dec(c.comboT); dec(c.chainT); dec(c.landT); dec(c.swapT); dec(c.dropT); c.hurtT += dt; c.stT += dt;
    c.recoil *= 1 - damp(9, dt); c.bloom *= 1 - damp(5.5f, dt); c.kickV *= 1 - damp(16, dt);
    if (c.throwT > 0) dec(c.throwT);
    if (c.reloadT > 0) { float was = c.reloadT; c.reloadT -= dt; float u0 = 1 - was / c.reloadDur, u1 = 1 - c.reloadT / c.reloadDur; auto cross_ = [&](float k) { return u0 < k && u1 >= k; }; const WeaponDef& d = c.wd();
        if (!d.shellReload) { if (cross_(.1f)) { audio.at(d.cls == WC_REVOLVER || c.g().w == W_DOUBLE ? S_CYL : S_MAGOUT, c.p, .6f); if (d.cls == WC_REVOLVER || c.g().w == W_DOUBLE) for (int i = 0; i < std::min(6, d.mag); i++) particle(PK_CASING, xy(c.sk.ha[1]), rng.dir() * rng.r(10, 40), 14, 20, 3, 1, rgb(0xd8a848)); else particle(PK_MAG, xy(c.sk.ha[1]), dirOf(c.face + 1.5f) * 30.f, 14, 10, 3, 1.4f, rgb(0x202228)); } if (cross_(.6f)) audio.at(S_MAGIN, c.p, .7f); if (cross_(.8f)) audio.at(S_RACK, c.p, .6f); } else if (cross_(.5f)) audio.at(S_SHELL, c.p, .7f);
        if (c.reloadT <= 0) finishReload(c); }
    if (c.burn > 0 && c.alive()) { dec(c.burn); if (rng.chance(dt * 22)) particle(PK_FIRE, c.pos() + rng.dir() * 4.f, rng.dir() * 6.f, 14, 30, .4f, 4, rgb(0xff9040)); damage(c, 16 * dt, {0, 0}, DM_FIRE, nullptr, 0); }

    // --- ragdoll phase
    if (c.ragOn) {
        c.p = c.rag.pos(); c.downT += dt; c.blendT += dt;
        Floor m = lvl.matAt(c.p); bool gone = (m == F_PIT || m == F_WATER) && c.downT > .12f;
        if (gone) {
            if (m == F_WATER) { audio.at(S_SPLASH, c.p); for (int i = 0; i < 24; i++) particle(PK_CHIP, c.p, rng.dir() * rng.r(20, 90), 2, rng.r(60, 140), .6f, 1.4f, rgb(0xa8d0e0)); }
            if (c.isPlayer() && c.alive()) { damage(c, cheats.noFall ? 0 : 30, {0, 0}, DM_FALL, nullptr, 0); if (c.alive()) { teleport(c, safeSpot); setState(c, CS_STAND); return; } }
            else { if (c.alive()) damage(c, 9999, {0, 0}, DM_FALL, c.hurtT < 4 ? pl : nullptr, 0); if (c.ragOn) { c.rag.destroy(); c.ragOn = false; } c.settled = true; c.vis = -1; c.p = {-9999, -9999}; return; }   // vis -1: fell out of the level, never drawn
        }
        if (!c.alive()) {
            c.dead_t += dt; c.rag.tone = std::max(0.f, c.rag.tone - dt * .8f); c.rag.update(dt);
            if (c.dead_t > .6f && !c.counted) { c.counted = true; if (!cheats.noBlood) decal(DK_POOL, xy(c.sk.chest), rng.r(-PI, PI), rng.r(.75f, 1.15f)); }
            if ((c.rag.restT > .8f && c.dead_t > 1.5f) || c.dead_t > 7) { c.sk = c.rag.read(); c.rag.destroy(); c.ragOn = false; c.settled = true; return; }
        } else {
            c.rag.goal = c.downT < .5f ? RG_BRACE : c.hurtT < .5f ? RG_CURL : c.type == CT_CIV ? RG_CURL : RG_CRAWL; c.rag.tone = std::min(1.f, c.rag.tone + dt); c.rag.update(dt);
            float need = c.isPlayer() ? .55f : mix(2.1f, 1.f, sat(c.skill / 1.5f)) + (c.stagger > 0 ? .5f : 0);
            if (c.downT > need && c.rag.speed() < 40) { c.rag.goal = RG_PUSHUP; if (c.downT > need + .22f) recover(c); }
        }
        if (c.ragOn) { Skel r = c.rag.read(); float u = sat(c.blendT / c.blendDur); c.sk = u < 1 ? mixSkel(c.from, r, u * u) : r; }
        if (c.look <= LK_ZERO_FORMAL || LOOKS[c.look].coatTails) animateChar(c, dt);
        return;
    }
    if (c.settled) return;

    // --- balance: an inverted pendulum pushed around by hits and hard acceleration
    if (c.st == CS_STAND || c.st == CS_GETUP) {
        float str = c.build * c.build * (c.isPlayer() ? 1.7f : .75f + .35f * c.skill) * (c.crouch ? 1.5f : 1) * (c.stagger > 0 ? .7f : 1);
        if (c.bal.update(dt, str, {0, 0}) && c.type != CT_DUMMY) { if (c.isPlayer() && cheats.noRagdoll) c.bal = {}; else { V2 l = c.bal.lean; audio.at(S_BODY, c.p, .8f); knockdown(c, norm(l) * 60.f + c.bal.vel * .5f, false); return; } }
    } else c.bal = {};

    // --- timed states
    uint64_t mask = SOLID | CAT_CHAR | (c.elev ? 0 : CAT_LEDGE);
    if (c.st == CS_ROLL) mask &= ~uint64_t(CAT_CHAR); if (c.st == CS_VAULT) mask = CAT_WALL | CAT_PROP | CAT_DOOR; if (c.st == CS_HELD || c.st == CS_SCRIPT) mask = CAT_WALL;
    filter(c, mask);
    switch (c.st) {
        case CS_ROLL: { float u = c.stT / c.stDur; moveChar(c, c.stDir * (c.isPlayer() ? 205.f : 180.f) * (1.15f - .6f * u), 40, dt); if (u >= 1) setState(c, CS_STAND); break; }
        case CS_SLIDE: { float u = c.stT / c.stDur; moveChar(c, c.stDir * mix(235.f, 80.f, u), 30, dt); if (rng.chance(dt * 40)) particle(PK_DUST, c.p, c.stDir * -20.f, 1, 6, .4f, 4, rgb(0x8a8880, 110));
            for (auto& o : chars) if (o.get() != &c && o->hostile() && o->up() && dist(o->p, c.p) < c.r + o->r + 3) { damage(*o, 14, c.stDir, DM_MELEE, &c, 0); if (o->build < 1.3f) knockdown(*o, c.stDir * 90.f, !o->alive()); audio.at(S_KICK, o->p); addShake(.25f); }
            if (u >= 1) setState(c, CS_STAND); break; }
        case CS_VAULT: { float u = c.stT / c.stDur; c.v = c.stDir; if (!c.isPlayer()) b2Body_SetLinearVelocity(c.body, toB(c.v)); c.z = std::sin(sat(u) * PI) * (cheats.superJump && c.isPlayer() ? 34 : 9); if (u >= 1) { c.z = 0; c.v = c.v * .5f; audio.at(S_STEPH, c.p, 1, .8f); if (cheats.superJump && c.isPlayer() && c.stDur > .6f) { addShake(.7f); audio.at(S_BODY, c.p); for (auto& o : chars) if (o.get() != &c && o->hostile() && o->up() && dist(o->p, c.p) < 46) { damage(*o, 30, norm(o->p - c.p), DM_MELEE, &c, 0); knockdown(*o, norm(o->p - c.p) * 160.f, !o->alive()); } } setState(c, CS_STAND); } break; }
        case CS_GETUP: moveChar(c, {0, 0}, 12, dt); if (c.stT > c.stDur) setState(c, CS_STAND); break;
        default: break;
    }
    // --- elevation, drops and pits
    if (c.st != CS_VAULT) {
        int e = lvl.elevAt(c.p); bool st = lvl.stairAt(c.p);
        if (e != c.elev) { if (e < c.elev && !st && !lvl.stairAt(c.p - norm(c.v) * 12.f) && c.st != CS_SCRIPT) { c.landT = .3f; audio.at(S_BODY, c.p, .6f); if (c.st != CS_ROLL && !(c.isPlayer() && cheats.noFall)) { damage(c, 8, {0, 0}, DM_FALL, c.hurtT < 2 ? pl : nullptr, 0); c.stagger = std::max(c.stagger, .3f); if (!c.isPlayer() && c.hurtT < .6f && c.alive()) knockdown(c, c.v, false); } } c.elev = e; }
        Floor m = lvl.matAt(c.p);
        if ((m == F_PIT || m == F_WATER) && c.st != CS_SCRIPT && !c.ragOn) { knockdown(c, c.v * .8f, !c.alive()); return; }
        if (c.isPlayer() && c.up() && m != F_PIT && m != F_WATER && walkable(int(c.p.x / TILE), int(c.p.y / TILE))) { bool near = false; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { Floor q = lvl.matAt(c.p + V2{i * 14.f, j * 14.f}); near |= q == F_PIT || q == F_WATER; } if (!near) safeSpot = c.p; }
    }
    if (c.type == CT_DUMMY) { moveChar(c, (c.ai.home - c.p) * 4.f, 8, dt); c.hp = std::min(c.maxHp, c.hp + dt * 60); }
    updateMelee(c, dt);
    // --- footsteps
    float sp = len(c.v);
    if (c.up() && c.st != CS_VAULT && sp > 14) {
        c.footDist += sp * dt; float stride = mix(15.f, 26.f, sat(sp / 150));
        c.gait += sp * dt / stride * PI;
        if (c.footDist > stride) { c.footDist = 0; Floor f = lvl.matAt(c.p); int s = f == F_CARPET || f == F_OFFICE || f == F_GRASS || f == F_CANVAS ? int(S_STEPS) : f == F_GRATE || f == F_DOCK ? int(S_STEPM) : (f == F_ASPHALT || f == F_SIDEWALK) && lvl.rain > 0 ? int(S_STEPW) : int(S_STEPH); float v = c.crouch ? .12f : sp > 115 ? .6f : .3f; audio.at(Snd(s), c.p, v * (c.isPlayer() ? .8f : .6f), rng.r(.9f, 1.1f)); if (c.isPlayer() && !c.crouch) noise(c.p, sp > 115 ? 110 : 52, 0, &c); }
    }
    animateChar(c, dt);
}

// ------------------------------------------------------------------ animation
void World::animateChar(Char& c, float dt) {
    // coat tails: two short verlet chains hanging from the hips
    auto tails = [&]() {
        if (!LOOKS[c.look].coatTails) return;
        V2 back = dirOf(c.ragOn ? bodyAng(c.rag.body[Ragdoll::TORSO]) : c.face) * -1.f, side = perp(back);
        for (int i = 0; i < 2; i++) {
            V2 root = xy(c.sk.pelvis) + side * (i ? -2.4f : 2.4f) + back * 1.f; auto& t = c.tail[i];
            if (!c.tailInit || dist(t[0], root) > 40) { t[0] = root; t[1] = root + back * 4.f; t[2] = root + back * 8.f; }
            t[0] = root; for (int k = 1; k < 3; k++) { t[k] += (back * (c.ragOn ? 4.f : 16.f) - c.v * .05f + side * std::sin(time * 9 + i * 2 + k) * len(c.v) * .05f) * dt; V2 d = t[k] - t[k - 1]; float L = len(d), mx = 4.6f; if (L > mx) t[k] = t[k - 1] + d * (mx / L); if (!c.ragOn && L < 2.2f) t[k] = t[k - 1] + norm(d + back * .1f) * 2.2f; }
        }
        c.tailInit = true;
    };
    if (c.ragOn) { tails(); return; }
    float sp = len(c.v), run = sat(sp / 150); V2 ld = sp > 8 ? rot(norm(c.v), -c.face) : V2{0, 0};
    c.crouchK = mix(c.crouchK, c.crouch && c.st == CS_STAND ? 1.f : 0.f, damp(14, dt));
    Pose p; poseGait(p, c.gait, run, ld, c.crouchK);
    const WeaponDef& w = c.wd(); WClass wc = c.disarmed > 0 && !isGun(c.g().w) ? WC_FISTS : w.cls; if (isThrow(c.g().w)) wc = WC_FISTS;
    float raise = c.aim * (c.sprint && sp > 110 ? .15f : 1);
    Pose hold = p; poseHold(hold, wc, c.g().w, raise);
    for (int i = 0; i < 2; i++) { p.hand[i] = hold.hand[i]; p.hand[i].z -= c.crouchK * 7.4f; p.hand[i].x += c.crouchK * 2; }
    float tw = p.twist; p.twist = hold.twist + tw * (1 - raise * .6f); p.wang = hold.wang;
    if (raise < .5f && run > .1f) { float s = std::sin(c.gait) * run * 3.4f * (1 - raise); p.hand[0].x -= s; p.hand[1].x += s * (isLong(c.g().w) ? .3f : 1); }
    // idle life
    float br = std::sin(time * 2.1f + c.id * 1.7f); p.chest.z += br * .35f; p.hand[0].z += br * .4f; p.hand[1].z += br * .4f; if (sp < 6 && c.type != CT_DUMMY) { p.chest.x += std::sin(time * .8f + c.id) * .4f; p.twist += std::sin(time * .6f + c.id * 2.3f) * .05f; }
    if (c.lean != 0) { float l = c.lean * 9; p.chest.y += l; p.head.y += l * 1.15f; p.hand[0].y += l; p.hand[1].y += l; p.pelvis.y += l * .35f; }
    if (c.reloadT > 0) poseReload(p, w.cls, c.g().w, 1 - c.reloadT / c.reloadDur);
    if (c.swapT > 0) { float k = std::sin(sat(c.swapT / .24f) * PI); p.hand[1] = mix(p.hand[1], V3{-1, 5, 12}, k); p.wang += k * 1.4f; }
    if (c.g().w == W_PUMP && c.fireCd > .15f && c.reloadT <= 0) { float k = std::sin(sat((c.fireCd - .15f) / .55f) * PI); p.hand[0].x -= 3.6f * k; }
    if (c.kickV > .01f) { float k = c.kickV; p.hand[1].x -= 3.4f * k; p.hand[0].x -= 3.2f * k; p.hand[1].z += 1.6f * k; p.chest.x -= 1.2f * k; p.head.x -= .8f * k; p.twist += .1f * k; p.wang += c.recoil * .5f; }
    if (c.throwT > 0) { float u = 1 - c.throwT / .34f; p.hand[1] = u < .45f ? mix(p.hand[1], V3{-6, 6, 25}, smooth(u / .45f)) : mix(V3{-6, 6, 25}, V3{13, 1, 17}, smooth((u - .45f) / .25f)); p.twist = u < .45f ? .6f : -.6f; }
    if (c.atkT > 0) poseAttack(p, c.atk, 1 - c.atkT / c.atkDur);
    if (c.holding) { p.hand[0] = {6.4f, 2, 20}; p.twist = .3f; }
    if (c.stagger > 0 && c.st == CS_STAND) { float k = sat(c.stagger * 3); p.head.x -= 2.6f * k; p.chest.x -= 1.2f * k; p.hand[0] = mix(p.hand[0], V3{6, -3, 20}, k * .6f); p.wang += .7f * k; }
    if (c.flash > 0) { float k = sat(c.flash); p.hand[0] = mix(p.hand[0], V3{5, -1.6f, 25}, k); p.hand[1] = mix(p.hand[1], V3{5, 2.4f, 24}, k); p.head.z -= 2 * k; }
    if (c.st == CS_HELD) { p.hand[0] = {5, -1, 21}; p.hand[1] = {5, 1.4f, 21}; p.chest.x -= 1.5f; p.head.x -= 2.4f; p.pelvis.x += 1.5f; }
    if (c.type == CT_CIV && c.ai.mode == AI_FLEE) { p.hand[0] = {3, -3.4f, 25}; p.hand[1] = {3, 3.4f, 25}; p.head.z -= 2; }
    if (c.boss == BOSS_NONE && c.type == CT_CIV && c.ai.mode == AI_IDLE && lvl.crowd) { float b = std::sin(time * 6.6f + c.id); p.pelvis.z += b * .8f; p.hand[0] = {5, -4, 20 + 4 * b}; p.hand[1] = {5, 4, 20 - 4 * b}; p.twist = b * .3f; }
    if (c.landT > 0) { float k = std::sin(sat(c.landT / .3f) * PI); p.pelvis.z -= 5 * k; p.chest.z -= 6 * k; p.head.z -= 6.6f * k; }
    if (c.st == CS_ROLL) { Pose t = p; poseTumble(t, sat(c.stT / c.stDur), rot(c.stDir, -c.face)); float a = c.aim * (c.kickV > .02f || c.aiming ? .85f : 0); for (int i = 0; i < 2; i++) t.hand[i] = mix(t.hand[i], p.hand[i], a); t.wang = p.wang; p = t; }
    if (c.st == CS_SLIDE) poseSlide(p, sat(c.stT / c.stDur));
    if (c.st == CS_VAULT) { float k = std::sin(sat(c.stT / c.stDur) * PI); V2 d = rot(norm(c.stDir), -c.face); p.pelvis.x += d.x * 2 * k; for (int i = 0; i < 2; i++) p.foot[i] = mix(p.foot[i], V3{-d.x * 6 + (i ? 4.f : 0), (i ? 1 : -1) * 3 - d.y * 6, 7}, k); p.hand[0] = mix(p.hand[0], V3{d.x * 7, -5 + d.y * 7, 4}, k); p.chest.x += d.x * 5 * k; p.chest.y += d.y * 5 * k; p.head.x += d.x * 7 * k; p.head.y += d.y * 7 * k; }
    if (c.st == CS_GETUP) poseGetUp(p, sat(c.stT / c.stDur));
    // balance lean, applied in world space
    V2 l = rot(c.bal.lean, -c.face); p.chest.x += l.x; p.chest.y += l.y; p.head.x += l.x * 1.4f; p.head.y += l.y * 1.4f; p.pelvis.x += l.x * .35f; p.pelvis.y += l.y * .35f;
    if (len(l) > 2) { p.foot[c.id & 1].x += l.x * .7f; p.foot[c.id & 1].y += l.y * .7f; }          // catch step
    if (c.useScript) p = c.scriptPose;
    float rate = c.useScript ? 26 : c.atkT > 0 || c.kickV > .1f ? 60 : c.st == CS_ROLL || c.st == CS_VAULT ? 45 : 22;
    c.pose = blendPose(c.pose, p, damp(rate, dt));
    Skel s = solveSkel(c.pose, c.p, c.face, c.z, c.build);
    if (c.blendDur > 0) { c.blendT += dt; float u = c.blendT / c.blendDur; if (u < 1) s = mixSkel(c.from, s, smooth(u)); else c.blendDur = 0; }
    c.sk = s; tails();
}
