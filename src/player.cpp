// player.cpp - turns input into movement, stance, shooting, gun-fu and interaction for ZERO.
#include "world.hpp"
#include "audio.hpp"
#include "progression.hpp"

static bool nearCover(World& w, Char& c) {
    for (int i = 0; i < 8; i++) if (physRay(w.phys, c.p, c.p + dirOf(i * PI / 4) * 17.f, CAT_WALL | CAT_LOW | CAT_PROP).hit) return true;
    return false;
}
void World::updatePlayer(Char& c, float dt, float rdt, const Input& in) {
    if (!c.alive()) return;
    const Settings& S = profile.set; static bool crouchLatch = false; bool script = !playerInput;
    if (cheats.infHealth) c.hp = c.maxHp;
    if (cheats.infStamina) c.stam = c.maxStam;
    static const float REST[4] = {.7f, .5f, .35f, .2f}; float rest = c.maxHp * REST[difficulty()]; if (c.hurtT > 5 && c.hp < rest) c.hp = std::min(rest, c.hp + dt * 7);          // catch your breath: only part of the bar comes back by itself
    // aim follows the mouse in real time, even while the world is slowed
    if (!script && c.st != CS_SCRIPT) {
        V2 d = aimAt - c.p; float want = len(d) > 3 ? angOf(d) : c.face;
        if (S.aimAssist) { float b = .16f; for (auto& u : chars) if (u->hostile() && u->alive() && u->vis > .3f) { float a = angOf(u->hitPos() - c.p); if (std::fabs(angDiff(a, want)) < b && los(c.p, u->hitPos())) { b = std::fabs(angDiff(a, want)); want = a; } } }
        if (c.atkT <= 0) c.face = angMix(c.face, want, damp(34, rdt));
    }
    if (c.st == CS_DOWN || c.st == CS_GETUP || c.st == CS_SCRIPT || c.ragOn) { if (c.st == CS_GETUP && in.hit[A_ROLL]) setState(c, CS_STAND); return; }
    V2 mv{float(in.down[A_RIGHT]) - in.down[A_LEFT], float(in.down[A_DOWN]) - in.down[A_UP]}; mv = norm(mv); bool moving = len(mv) > .1f;
    if (S.toggleCrouch) { if (in.hit[A_CROUCH]) crouchLatch = !crouchLatch; } else crouchLatch = in.down[A_CROUCH];
    c.aiming = in.down[A_AIM] && c.st != CS_VAULT;
    c.sprint = in.down[A_SPRINT] && moving && !c.aiming && !c.holding && c.stam > 1;
    if (in.hit[A_CROUCH] && c.sprint && c.st == CS_STAND && c.stam > 12 && len(c.v) > 90) { setState(c, CS_SLIDE, .52f, mv); if (!cheats.infStamina) c.stam -= 12; c.iframes = .12f; audio.at(S_ROLL, c.p, .7f, .8f); crouchLatch = false; }
    c.crouch = crouchLatch && c.st == CS_STAND && !c.sprint && !c.holding; c.cover = c.crouch && nearCover(*this, c);
    if (c.cover && !c.aiming && c.crouchK > .8f) c.stam = std::min(c.maxStam, c.stam + dt * 8);
    float ln = float(in.down[A_LEANR]) - in.down[A_LEANL]; if (ln != 0 && physRay(phys, c.p, c.p + perp(dirOf(c.face)) * ln * 13.f, CAT_WALL | CAT_PROP).hit) ln = 0; c.lean = mix(c.lean, c.st == CS_STAND ? ln : 0, damp(16, dt)); if (std::fabs(c.lean) < .02f) c.lean = 0;

    // --- roll, vault, dive
    if (in.hit[A_ROLL] && (c.st == CS_STAND || c.st == CS_SLIDE) && !c.holding) {
        V2 d = moving ? mv : dirOf(c.face); RayHit h = physRay(phys, c.p, c.p + d * 21.f, CAT_LOW | CAT_GLASS | CAT_WALL | CAT_PROP | CAT_DOOR);
        bool done = false; bool super = cheats.superJump;
        if (super) { V2 land = c.p; for (float t = 20; t <= 110; t += 6) { V2 q = c.p + d * t; if (lvl.isSolid(int(q.x / TILE), int(q.y / TILE)) || physRay(phys, c.p, q, CAT_WALL | CAT_DOOR | CAT_PROP).hit) break; if (walkable(int(q.x / TILE), int(q.y / TILE))) land = q; } if (dist(land, c.p) > 16) { setState(c, CS_VAULT, .62f, (land - c.p) / .62f); done = true; audio.at(S_ROLL, c.p, 1, .7f); } }
        else if (h.hit && h.tag && (h.tag->kind == TAG_PROP || h.tag->ptr) && h.tag->kind != TAG_DOOR && c.stam > 8) {
            bool gl = h.tag->kind == TAG_WALL; bool low = !gl && (((Prop*)h.tag->ptr)->def().flags & PF_LOW);
            if (gl || low) for (float t = 24; t <= 74 && !done; t += 4) { V2 q = c.p + d * t; if (lvl.isSolid(int(q.x / TILE), int(q.y / TILE))) break; if (!walkable(int(q.x / TILE), int(q.y / TILE))) continue; RayHit s = physRay(phys, q + d * 9.f, q - d * 7.f, CAT_LOW | CAT_GLASS | CAT_PROP); if (s.hit) continue; if (physRay(phys, c.p, q, CAT_WALL | CAT_DOOR | CAT_PROP).hit) break;
                float dur = .26f + t * .004f; setState(c, CS_VAULT, dur, d * (t / dur)); if (gl) { breakGlass(*(Glass*)h.tag->ptr, h.p, d); addShake(.3f); c.iframes = .2f; } done = true; if (!cheats.infStamina) c.stam -= 8; audio.at(S_ROLL, c.p, .6f, 1.2f); }
            if (gl && !done) { breakGlass(*(Glass*)h.tag->ptr, h.p, d); setState(c, CS_ROLL, .46f, d); c.iframes = .3f; done = true; }
        }
        if (!done && (c.stam >= 18 || cheats.infStamina)) { setState(c, CS_ROLL, .46f - .02f * profile.up[UP_FEET], d); c.iframes = .28f + .02f * profile.up[UP_FEET]; if (!cheats.infStamina) c.stam -= 18; c.atkT = 0; audio.at(S_ROLL, c.p, .8f); noise(c.p, 70, 0, &c); }
    }
    // --- locomotion
    float sp = c.sprint ? 146.f : c.crouch ? 50.f : c.holding ? 52.f : c.aiming ? 66.f : 98.f; sp *= 1 + .04f * profile.up[UP_FEET]; if (cheats.fastMove) sp *= 1.7f; sp *= cheats.move; if (c.reloadT > 0) sp *= .85f; if (c.stagger > 0) sp *= .55f; if (c.atkT > 0) sp *= .55f;
    if (c.sprint && !cheats.infStamina) c.stam = std::max(0.f, c.stam - dt * 15); else if (c.st == CS_STAND) c.stam = std::min(c.maxStam, c.stam + dt * (moving ? 15 : 24));
    if (c.st == CS_STAND) moveChar(c, mv * sp, c.atkT > 0 ? 7 : 15, dt);
    // --- weapon readiness
    static float readyT = 0; bool wantFire = in.down[A_FIRE]; readyT = wantFire || c.aiming || c.holding ? 2.2f : std::max(0.f, readyT - rdt); c.aim = toward(c.aim, readyT > 0 || combatT > 0 ? 1.f : 0.f, rdt * 7);
    for (int s = 0; s < 4; s++) if (in.hit[A_SLOT1 + s]) switchTo(c, s);
    if (in.wheel != 0) for (int k = 1; k < 4; k++) if (switchTo(c, (c.cur + (in.wheel > 0 ? 4 - k : k)) % 4)) break;
    if (in.hit[A_RELOAD]) startReload(c);
    // muzzle-corrected firing angle so shots converge on the cursor
    V2 mz = c.muzzlePos(); float ang = dist(aimAt, mz) > 26 && !S.aimAssist ? angOf(aimAt - mz) : c.face; if (std::fabs(angDiff(ang, c.face)) > .5f) ang = c.face;
    if (c.wd().autofire ? wantFire : in.hit[A_FIRE]) { if (isGun(c.g().w) || !isMelee(c.g().w)) tryFire(c, ang); else startMelee(c, c.sprint); }
    // --- gun-fu
    if (in.hit[A_FINISH] && !tryFinisher(c)) startMelee(c, true);
    if (c.st == CS_SCRIPT) return;
    if (in.hit[A_MELEE]) { if (c.holding) releaseHeld(c, true); else startMelee(c, c.sprint); }
    if (in.hit[A_GRAB]) tryGrab(c);
    if (in.hit[A_THROW] && c.throwT <= 0 && !c.holding) {
        if (c.gun[3].mag > 0 && c.gun[3].w != W_FISTS) { throwItem(c, c.gun[3].w, ang, 1); if (!cheats.infAmmo) c.gun[3].mag--; if (c.gun[3].mag <= 0 && c.cur == 3) switchTo(c, c.gun[0].w != W_FISTS ? 0 : 2); }
        else if (c.g().w != W_FISTS && !isThrow(c.g().w) && !weaponsLocked) { throwItem(c, c.g().w, ang, 1); c.g() = Gun{}; for (int s = 0; s < 3; s++) if (c.gun[s].w != W_FISTS) { switchTo(c, s); break; } }     // empty gun? throw the gun
    }
    if (in.hit[A_USE]) interact(c);
    // --- human shield
    if (Char* h = c.holding) {
        V2 f = dirOf(c.face); V2 want = c.p + f * 9.f; RayHit w = physRay(phys, c.p, want, CAT_WALL); if (w.hit) want = w.p; b2Body_SetTransform(h->body, toB(want), b2MakeRot(0)); b2Body_SetLinearVelocity(h->body, {0, 0}); h->p = want; h->v = c.v; h->face = c.face;
        if (!cheats.unlTakedowns && h->stT > 7 + 1.f * profile.up[UP_HANDS]) { releaseHeld(c, false); h->stagger = 0; c.stagger = .5f; text(h->p, "BROKE FREE", C_RED); }
        if (!h->alive()) { c.holding = nullptr; h->heldBy = nullptr; }
    }
}
