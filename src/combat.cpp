// combat.cpp - firing, projectiles, melee, damage, explosions, dropped and thrown weapons.
#include "world.hpp"
#include "audio.hpp"
#include "progression.hpp"

static bool isPl(Char* c) { return c && c->isPlayer(); }

void World::startReload(Char& c) {
    Gun& g = c.g(); if (!isGun(g.w) || c.reloadT > 0 || c.atkT > 0 || g.mag >= c.ws().mag || g.reserve <= 0 || !c.up() || c.holding) return;
    c.reloadDur = c.reloadT = c.ws().reload * (c.isPlayer() ? 1 - .06f * profile.up[UP_HANDS] : 1.15f);
}
void World::finishReload(Char& c) {
    Gun& g = c.g(); c.reloadT = 0; int cap = c.ws().mag, need = cap - g.mag; bool inf = !c.isPlayer() || cheats.infAmmo;
    int take = std::min(c.wd().shellReload ? 1 : need, g.reserve); g.mag += take; if (!inf) g.reserve -= take;
    if (c.wd().shellReload && g.mag < cap && g.reserve > 0) startReload(c); else if (c.wd().shellReload) audio.at(S_RACK, c.p, .8f);
}
bool World::switchTo(Char& c, int s) {
    if (s == c.cur || s < 0 || s > 3 || (c.gun[s].w == W_FISTS && s != 2) || (s == 3 && c.gun[3].mag <= 0) || c.atkT > 0 || (c.st == CS_SCRIPT)) return false;
    c.cur = s; c.reloadT = 0; c.swapT = .24f * (1 - .1f * (c.isPlayer() ? profile.up[UP_HANDS] : 0)); c.fireCd = c.swapT * .7f; audio.at(S_RACK, c.p, .3f, 1.3f); return true;
}
bool World::tryFire(Char& c, float ang) {
    if (c.fireCd > 0 || c.atkT > 0 || c.throwT > 0 || !(c.up()) || c.st == CS_VAULT || c.flash > .3f) return false;
    Gun& g = c.g(); if (isMelee(g.w)) { startMelee(c, false); return true; }
    if (isThrow(g.w)) { if (g.mag <= 0) return false; throwItem(c, g.w, ang, 1); if (!(c.isPlayer() && cheats.infAmmo)) g.mag--; if (g.mag <= 0) switchTo(c, c.gun[0].w != W_FISTS ? 0 : 2); return true; }
    if (c.disarmed > 0) return false;
    if (c.reloadT > 0) { if (c.wd().shellReload && g.mag > 0) c.reloadT = 0; else return false; }
    const bool me = c.isPlayer(); WeaponStats s = c.ws(); const WeaponDef& d = c.wd();
    if (me && cheats.noReload && g.mag <= 0 && (g.reserve > 0 || cheats.infAmmo)) { int t = cheats.infAmmo ? s.mag : std::min(s.mag, g.reserve); g.mag = t; if (!cheats.infAmmo) g.reserve -= t; }
    if (g.mag <= 0) { if (me) audio.play(S_DRY, .6f); c.fireCd = .25f; startReload(c); return false; }
    if (!(me && cheats.infMags)) g.mag--;
    c.fireCd = s.interval * (me && cheats.fastAttack ? .5f : 1); c.aim = std::max(c.aim, .85f);
    V2 m = c.muzzlePos(); if (physRay(phys, c.p, m + dirOf(ang) * 2.f, CAT_WALL | CAT_PROP | CAT_DOOR | (c.crouch ? 0 : CAT_LOW)).hit || dist(m, c.p) > 40) m = c.p + dirOf(ang) * 4.f;
    float sp = s.spread + c.bloom * .5f + len(c.v) / 150 * .035f * (c.aiming ? .5f : 1); if (c.aiming) sp *= .45f; if (c.crouch) sp *= .75f; if (c.holding) sp *= 1.3f; if (c.st == CS_ROLL || c.st == CS_SLIDE) sp *= 1.4f; if (me) sp *= 1 - .07f * profile.up[UP_HANDS];
    bool perfect = me && cheats.perfectAcc; float rec = me && cheats.noRecoil ? 0 : s.recoil; if (!me) rec *= .4f;
    float dm = s.dmg; if (me) { if (cheats.moreDmg) dm *= 2.5f; if (cheats.maxDmg) dm *= 6; dm *= cheats.damage; }
    for (int i = 0; i < d.pellets; i++) {
        float a = ang + (perfect ? 0 : (rng.f() + rng.f() - 1) * sp) + c.recoil * (perfect ? 0 : 1);
        Bullet b{}; b.p = b.origin = m; b.v = dirOf(a) * (s.speed * rng.r(.94f, 1.04f)); b.dmg = dm; b.knock = s.knock; b.range = s.range * rng.r(.9f, 1.1f); b.life = 2; b.owner = &c; b.w = g.w; b.team = me ? 0 : 1; b.low = c.crouch && c.cover && std::fabs(c.lean) < .2f && !c.aiming;
        if (me) { b.explosive = cheats.explosive && i % 3 == 0; b.incendiary = cheats.incendiary; b.bounces = cheats.ricochet ? 4 : 0; }
        bullets.push_back(b);
    }
    c.recoil += rec * (rng.chance(.5f) ? 1 : -.8f); c.bloom += rec * .8f; c.kickV = std::min(1.f, .45f + s.knock / 90); c.muzzle = .05f;
    audio.at(s.suppressed ? S_SUPP : Snd(int(S_SHOT0) + int(g.w) - 1), c.p, me ? 1 : .8f, rng.r(.95f, 1.05f));
    if (!cheats.noWeaponFx) {
        float big = d.cls == WC_SHOTGUN || g.w == W_MAGNUM || g.w == W_MARKSMAN ? 1.5f : 1;
        particle(PK_FLASH, m, dirOf(ang) * 30.f, 19, 0, .05f, (s.suppressed ? 4 : 9) * big, rgb(0xffe0a0)); if (!s.suppressed) light(m + dirOf(ang) * 6.f, 125 * big, rgb(0xffc070), 1.7f, 20);
        for (int i = 0; i < 2 + int(big * 2); i++) particle(PK_SPARK, m, rot(dirOf(ang), rng.r(-.35f, .35f)) * rng.r(80, 240), 19, 0, .09f, .8f, rgb(0xffd890)); particle(PK_SMOKE, m, dirOf(ang) * 26.f, 19, 6, .7f, 4, rgb(0x9a9aa0, 70));
    }
    if (d.cls != WC_REVOLVER && g.w != W_DOUBLE) particle(PK_CASING, xy(c.sk.ha[1]), rot(dirOf(ang), 1.6f + rng.r(-.3f, .3f)) * rng.r(35, 70), 19, rng.r(30, 70), 3, 1, d.cls == WC_SHOTGUN ? rgb(0xc03a30) : rgb(0xe0b050));
    noise(c.p, s.loud, 1, &c); c.v -= dirOf(ang) * s.knock * .25f;
    if (me) { stats.shots++; addShake((.10f + s.knock * .0028f)); camKick -= dirOf(ang) * (1.2f + s.knock * .045f); }
    return true;
}

// ------------------------------------------------------------------ projectiles
void World::updateBullets(float dt) {
    for (size_t i = 0; i < bullets.size(); i++) {
        Bullet b = bullets[i]; float left = len(b.v) * dt; b.life -= dt; bool dead = b.life <= 0 || b.dist > b.range * 1.5f;
        for (int guard = 0; guard < 8 && left > .05f && !dead; guard++) {
            V2 dir = norm(b.v), to = b.p + dir * left;
            RayHit h = physRay(phys, b.p, to, CAT_WALL | CAT_PROP | CAT_DOOR | CAT_GLASS | CAT_ITEM); float f = h.hit ? h.frac : 1;
            // low cover: bullets pass over furniture unless it shields someone crouched right behind it, or it is what you aimed at
            RayHit lo = physRay(phys, b.p, to, CAT_LOW); bool lowStop = false;
            if (lo.hit && lo.frac < f && lo.tag && lo.tag->kind == TAG_PROP) {
                Prop& pr = *(Prop*)lo.tag->ptr; int fl = pr.def().flags; float od = dist(b.origin, lo.p);
                if (b.low && od < 30) lowStop = true; else if ((fl & PF_EXPLODE) || pr.type == P_LEDGER) lowStop = true;
                else if (isPl(b.owner) && dist(aimAt, pr.p) < std::max(pr.def().w, pr.def().h) * .5f) lowStop = true;
                else if (od > 26) for (auto& c : chars) if (c.get() != b.owner && c->alive() && c->crouch && c->st == CS_STAND && dist(c->hitPos(), lo.p) < 40 && dot(c->hitPos() - lo.p, dir) > 0 && !(c->aiming && c->isPlayer() && std::fabs(c->lean) > .5f)) { lowStop = true; break; }
                if (lowStop) { h = lo; f = lo.frac; }
            }
            Char* hit = nullptr; float hf = f, off = 0;
            for (auto& u : chars) {
                Char& c = *u; if (&c == b.owner || c.vis < 0 || (!c.alive() && !(c.ragOn && c.dead_t < 1.2f)) || c.iframes > 0) continue;
                if (b.team == 1 && !c.isPlayer() && !c.heldBy && !cheats.infight && !(b.owner && b.owner->ai.target == &c)) continue;
                if (c.heldBy == b.owner && b.owner) continue;
                V2 q = c.hitPos() - b.p; float t = dot(q, dir); if (t < -c.r || t > left * hf + c.r) continue; float pd = std::fabs(cross(dir, q)), R = c.ragOn ? 6.5f : c.r + 1.4f; if (pd > R) continue;
                float at_ = std::max(0.f, (t - std::sqrt(R * R - pd * pd)) / left); if (at_ < hf) { hf = at_; hit = &c; off = pd; }
            }
            if (hit) {
                V2 p = b.p + dir * (left * hf); float fall = b.dist > b.range ? sat(1.6f - b.dist / b.range) : 1; bool head = !hit->ragOn && off < 2.1f && rng.chance(isPl(b.owner) ? (b.owner->aiming ? .7f : .4f) : .08f) && WEAPONS[b.w].pellets == 1;
                if (isPl(b.owner)) stats.hits++;
                float dm = b.dmg * fall * (head ? 2.4f : 1);
                if (b.explosive) explode(p, 46, 60, b.owner); if (b.incendiary) { hit->burn = std::max(hit->burn, 2.5f); }
                if (hit->ragOn) hit->rag.impulse(p, dir * b.knock * 1.5f);
                bool arm = hit->armor > 0 && !head; damage(*hit, dm, dir, DM_BULLET, b.owner, b.knock, head);
                if (arm) { sparks(p, dir * -1.f, 5); audio.at(S_METAL, p, .5f, 1.3f); } else { blood(p, dir, sat(dm / 60)); audio.at(head ? S_HEAD : S_FLESH, p, .8f, rng.r(.9f, 1.1f)); }
                if (b.w == W_MARKSMAN || b.w == W_MAGNUM || b.w == W_BATTLE) { b.p = p + dir * 14.f; b.dist += 14; left = left * (1 - hf) - 14; b.dmg *= .6f; b.origin = b.p; continue; }    // heavy rounds carry on through
                dead = true; b.p = p; break;
            }
            if (h.hit && f < 1) {
                b.p = h.p; b.dist += left * f; left *= 1 - f; PhysTag* tg = h.tag;
                bool isGlass = tg && tg->kind == TAG_WALL && tg->ptr;
                if (isGlass) { breakGlass(*(Glass*)tg->ptr, h.p, dir); b.p += dir * 2.f; b.dmg *= .9f; continue; }
                if (tg && tg->kind == TAG_PROP) { Prop& pr = *(Prop*)tg->ptr; bool bottle = pr.type == P_BOTTLE; hitProp(pr, b.dmg, h.p, dir, b.owner); if (bottle) { b.p += dir * 2.f; continue; } }
                if (tg && tg->kind == TAG_DOOR) hitDoor(*(Door*)tg->ptr, b.dmg, dir, b.owner);
                if (b.explosive) { explode(h.p, 46, 60, b.owner); dead = true; break; }
                if (b.incendiary && rng.chance(.5f)) fires.push_back({h.p + h.n * 4.f, 5, 2.2f});
                if (!(tg && tg->kind == TAG_DOOR)) { sparks(h.p, h.n, WEAPONS[b.w].pellets > 1 ? 2 : 5); if (rng.chance(.5f)) decal(DK_HOLE, h.p + h.n * -1.4f, 0, 1); for (int k = 0; k < 2; k++) particle(PK_CHIP, h.p, rot(h.n, rng.r(-.8f, .8f)) * rng.r(20, 80), 16, rng.r(0, 60), .6f, 1, rgb(0x8a847a)); particle(PK_DUST, h.p, h.n * 14.f, 16, 4, .5f, 3, rgb(0x9a948a, 120)); }
                float graze = std::fabs(dot(dir, h.n)); bool rico = b.bounces > 0 || (graze < .32f && b.bounces == 0 && WEAPONS[b.w].pellets == 1 && rng.chance(.5f));
                if (rico && !(tg && tg->kind == TAG_DOOR)) { b.v = b.v - h.n * (2 * dot(b.v, h.n)); b.v = b.v * .85f; b.p = h.p + h.n * 1.f; b.origin = b.p; if (b.bounces > 0) { b.bounces--; if (!b.bounces) b.bounces = -1; } else { b.dmg *= .5f; b.bounces = -1; } b.whizzed = false; audio.at(S_RICO, h.p, .6f, rng.r(.85f, 1.2f)); continue; }
                audio.at(tg && tg->kind == TAG_PROP && (((Prop*)tg->ptr)->def().flags & PF_METAL) ? S_METAL : S_WOOD, h.p, .28f, rng.r(1, 1.5f)); dead = true; break;
            }
            b.p = to; b.dist += left; left = 0;
        }
        if (!isPl(b.owner) && !b.whizzed && pl->alive() && dist(b.p, pl->p) < 22) { b.whizzed = true; audio.play(S_SWISH, .3f, 2); if (focusK < .1f) focus = std::min(focusMax, focus + 1.5f); }
        if (dead) { bullets[i] = bullets.back(); bullets.pop_back(); i--; } else bullets[i] = b;
    }
}

// ------------------------------------------------------------------ damage
void World::damage(Char& c, float d, V2 dir, DmgKind k, Char* src, float knock, bool head) {
    if (!c.alive() || d < 0) { if (!c.alive() && c.ragOn && knock > 0) c.rag.impulse(c.rag.pos(), dir * knock); return; }
    const bool me = c.isPlayer(), byMe = isPl(src);
    if (me) {
        if (k == DM_WALL && cheats.noCollide) return; if (k == DM_FALL && cheats.noFall) return;
        d *= k == DM_FALL ? 1 : DIFFS[difficulty()].dmg * (cfg.mission < 10 ? .62f + .042f * cfg.mission : .85f);        // the campaign ramps up; elites late on hit at full weight
        lastHurt = k; if (c.st == CS_SCRIPT) d *= .25f; if (cheats.god) d = 0;
        if (cheats.infHealth) { c.hp = c.maxHp; }
        stats.dmgTaken += d;
    } else {
        if (byMe) { if (cheats.oneHit) { d = 99999; } }
        d /= std::max(.05f, cheats.enemyHealth);
        if (c.type == CT_CIV && src && !byMe) d *= .3f;
    }
    if (c.armor > 0 && (k == DM_BULLET || k == DM_BLAST) && !(head && c.type != CT_TAC && c.type != CT_HEAVY)) { float a = std::min(c.armor, d * .65f); c.armor -= a; d -= a; if (c.armor <= 0) { sparks(c.p, dir, 14); audio.at(S_METAL, c.p, .8f, .7f); } }
    if (k == DM_MELEE && c.type == CT_HEAVY) d *= .6f;
    c.hp -= d; if (d > 0) c.hurtT = 0; c.lastHitDir = len(dir) > .1f ? dir : c.lastHitDir;
    if (knock > 0) { c.bal.hit(dir * knock * (k == DM_BULLET ? 1.15f : 1) / (c.build * c.build) * (me ? .55f : 1)); if (!me && c.ragOn) c.rag.impulse(c.pos(), dir * knock * .4f); if (!c.ragOn) c.v += dir * knock * .35f / c.build; }
    if (!me && d > 4 && k != DM_FIRE) { float s = d / c.maxHp * (c.boss ? .35f : c.type == CT_ELITE || c.type == CT_HEAVY ? .7f : 1.5f) + (k == DM_MELEE ? (c.type == CT_HEAVY || c.boss ? .14f : .5f) : .08f); c.stagger = std::max(c.stagger, std::min(s, 1.3f)); }
    if (me && d > 0) { addShake(.18f + d * .012f); if (rng.chance(.5f)) audio.at(S_GRUNT, c.p, .7f, rng.r(.9f, 1)); if (c.holding && rng.chance(.0f)) releaseHeld(c, false); }
    if (cheats.dmgNumbers && d >= 1) text(c.pos() + V2{rng.r(-4, 4), -12}, fmt("%d", int(std::min(d, 9999.f))), head ? C_AMBER : me ? C_RED : C_BONE, head);
    if (!me && c.hostile()) {
        AIState& a = c.ai; if (src) { a.aware = 1; if (a.mode != AI_COMBAT && a.mode != AI_FLEE && a.mode != AI_RETREAT) { a.mode = AI_COMBAT; a.react = .25f; a.modeT = 0; } if (byMe && !cheats.ignorePlayer && !cheats.invisible) { a.lastPos = src->p; lastKnown = src->p; lastKnownT = 0; } if (!byMe && cheats.infight) a.target = src; }
        if (rng.chance(.3f)) audio.at(S_GRUNT, c.p, .5f, rng.r(.8f, 1.15f));
    } else if (c.type == CT_CIV) { c.ai.mode = AI_FLEE; }
    if (byMe && !me) focus = std::min(focusMax, focus + (k == DM_MELEE ? 3.f : 1.2f) * (1 + .25f * profile.up[UP_REGEN]));
    if (c.type == CT_DUMMY) { if (!cheats.dmgNumbers) text(c.pos() + V2{0, -12}, fmt("%d", int(d)), head ? C_AMBER : C_BONE, head); if (c.hp < 1) { c.hp = c.maxHp; stats.kills++; text(c.pos(), "DOWN", C_AMBER, true); } return; }
    if (c.hp <= 0) { if (me && (cheats.god || cheats.infHealth)) { c.hp = c.maxHp; return; } if (head && byMe) stats.headshots++; kill(c, dir, src, k); }
}
void World::kill(Char& c, V2 dir, Char* src, DmgKind k) {
    if (!c.alive()) return;
    c.hp = 0; const bool byMe = isPl(src); float kn = k == DM_BLAST ? 260 : k == DM_MELEE ? 130 : k == DM_BULLET ? 85 : 40;
    if (c.holding) releaseHeld(c, false);
    if (!c.isPlayer()) dropWeapon(c, dir * 40.f + rng.dir() * 25.f);
    knockdown(c, dir * kn, true); c.st = CS_DEAD; c.dead_t = 0; c.counted = false; c.ai.sees = false;
    if (c.isPlayer()) { failed = true; endT = 0; focusOn = false; killcam = .9f; killcamP = c.p; audio.play(S_STING, .8f, .6f); return; }
    if (c.hostile()) {
        if (byMe || (src == nullptr && dist(c.lastHitDir, V2{0, 0}) > 0 && c.hurtT < 5)) { stats.kills++; stats.score += (c.boss ? 1500 : c.type == CT_ELITE || c.type == CT_HEAVY ? 350 : 120) * (cfg.mission == M_SURVIVAL ? 1 + wave / 5 : 1); focus = std::min(focusMax, focus + 13 * (1 + .25f * profile.up[UP_REGEN])); pl->stam = std::min(pl->maxStam, pl->stam + 12); }
        if (byMe && k == DM_BULLET) hitstop = std::max(hitstop, cheats.noHitstop ? 0 : .022f);
        for (auto& o : chars) if (o.get() != &c && o->hostile() && o->alive() && dist(o->p, c.p) < 130 && los(o->p, c.p)) {      // witnesses react
            AIState& a = o->ai; a.aware = std::max(a.aware, .8f); if (a.mode <= AI_INVESTIGATE) { a.mode = AI_INVESTIGATE; a.goal = c.p; a.modeT = 0; }
            if (o->type == CT_GUARD || o->type == CT_THUG) a.fearT += c.boss ? 3 : 1.3f; if (a.sayT <= 0 && rng.chance(.5f)) { text(o->p + V2{0, -16}, pick<const char*>({"MAN DOWN!", "HE'S DOWN!", "THEY GOT HIM!"}, rng.i(3)), C_AMBER); a.sayT = 3; audio.at(S_SHOUT, o->p, .6f, rng.r(.85f, 1.15f)); }
        }
        if (cfg.mission == M_SURVIVAL && rng.chance(.16f)) items.push_back({rng.chance(.5f) ? IT_HEALTH : IT_AMMO, c.p});
        else if (cfg.mission < 10 && !c.boss && rng.chance(.12f)) items.push_back({IT_AMMO, c.p});
        if (byMe && hostilesAlive() == 0 && !cheats.noKillcam && k != DM_FINISH) { killcam = .55f; killcamP = c.p; }
        if (c.boss) { killcam = 1.1f; killcamP = c.p; audio.play(S_STING, 1); }
    }
    if (rng.chance(.4f)) audio.at(S_GRUNT, c.p, .7f, rng.r(.6f, .8f));
}

// ------------------------------------------------------------------ melee
Char* World::meleeTarget(Char& c, float reach, float arc) {
    Char* best = nullptr; float bs = 1e9f;
    for (auto& u : chars) { Char& o = *u; if (&o == &c || !o.alive() || o.heldBy || o.vis < 0) continue; if (c.isPlayer() ? o.type == CT_CIV : !(o.isPlayer() || (cheats.infight && c.ai.target == &o))) continue;
        V2 d = o.pos() - c.p; float L = len(d); if (L > reach + o.r) continue; float a = std::fabs(angDiff(angOf(d), c.face)); if (a > arc && L > 9) continue; float s = L + a * 12 + (o.ragOn ? 10 : 0); if (s < bs) { bs = s; best = &o; } }
    return best;
}
void World::startMelee(Char& c, bool heavy) {
    if (c.atkT > 0 || !(c.st == CS_STAND || c.st == CS_ROLL || c.st == CS_SLIDE) || c.holding || c.flash > .3f) return;
    const bool me = c.isPlayer(); if (me && !cheats.infStamina) { if (c.stam < 5) return; c.stam -= heavy ? 12 : 6; }
    c.reloadT = 0; WClass w = c.disarmed > 0 ? WC_FISTS : c.wd().cls; if (c.comboT <= 0) c.combo = 0; int n = c.combo++;
    if (w == WC_FISTS || w == WC_THROW) c.atk = AttackKind(heavy ? AK_KICK : pick<int>({AK_JAB, AK_CROSS, AK_HOOK, AK_ELBOW, AK_KICK}, n % 5));
    else if (w == WC_BLADE) c.atk = AttackKind(heavy ? AK_STAB : pick<int>({AK_SLASH, AK_BACKSLASH, AK_STAB}, n % 3));
    else if (w == WC_BLUNT) c.atk = AttackKind(heavy || n % 3 == 2 ? AK_OVERHEAD : AK_SWING);
    else c.atk = AttackKind(isLong(c.g().w) ? pick<int>({AK_BUTT, AK_KICK, AK_BUTT}, n % 3) : pick<int>({AK_ELBOW, AK_BUTT, AK_KICK}, n % 3));      // gun in hand: strike with it
    if (c.st != CS_STAND) setState(c, CS_STAND);
    const AttackDef& a = ATTACKS[c.atk]; float speed = me ? 1 + .08f * profile.up[UP_HANDS] : c.boss ? .95f : .78f; if (me && cheats.fastAttack) speed *= 1.9f; if (c.g().w == W_HAMMER) speed *= .75f; if (c.g().w == W_SWORD) speed *= 1.05f;
    c.atkDur = c.atkT = a.dur / speed; c.atkHit = false; c.comboT = c.atkT + .45f;
    if (Char* t = meleeTarget(c, a.reach + (me ? 26 : 8), 1.1f)) { float ta = angOf(t->pos() - c.p); if (me) c.face = angMix(c.face, ta, .7f); float gap = dist(t->pos(), c.p) - 12; c.v += dirOf(ta) * clampf(gap * 9, 0, a.lunge * 1.9f); }          // close the distance, so chains flow target to target
    else c.v += dirOf(c.face) * a.lunge * .7f;
    audio.at(S_SWISH, c.p, .5f, w == WC_BLUNT ? .7f : rng.r(.95f, 1.2f));
}
void World::updateMelee(Char& c, float dt) {
    if (c.atkT <= 0) return;
    const AttackDef& a = ATTACKS[c.atk]; c.atkT -= dt; float u = 1 - c.atkT / c.atkDur;
    if (!c.atkHit && u >= a.hitAt) {
        c.atkHit = true; const bool me = c.isPlayer(); WClass w = c.disarmed > 0 ? WC_FISTS : c.wd().cls; bool armed = (w == WC_BLADE || w == WC_BLUNT) && c.atk != AK_KICK;
        const WeaponDef& wd = WEAPONS[armed ? c.g().w : W_FISTS]; float reach = std::max(a.reach, armed ? wd.reach : 0.f), dm = wd.dmg * a.dmg, kn = wd.knock * a.knock; bool wide = c.atk == AK_SWING || c.atk == AK_SLASH || c.atk == AK_BACKSLASH || c.atk == AK_HOOK;
        if (me) { if (cheats.moreDmg) dm *= 2.5f; dm *= cheats.damage; } else dm *= c.boss ? .55f : .6f;
        V2 f = dirOf(c.face); int hits = 0;
        for (auto& up : chars) {
            Char& o = *up; if (&o == &c || !o.alive() || o.vis < 0 || o.heldBy == &c) continue; if (me ? o.type == CT_CIV : !(o.isPlayer() || (cheats.infight && c.ai.target == &o))) continue;
            V2 d = o.pos() - c.p; float L = len(d); if (L > reach + o.r * .6f || (std::fabs(angDiff(angOf(d), c.face)) > (wide ? 1.25f : .8f) && L > 9) || o.iframes > 0) continue; if (hits && !wide) break; if (!los(c.p, o.pos(), true)) continue;
            hits++; V2 dir = norm(d + f * 6.f); bool kick = c.atk == AK_KICK;
            if (o.isPlayer() && o.atkT > 0 && !o.atkHit && rng.chance(.5f)) { sparks(mix(c.p, o.p, .5f), perp(dir), 8); audio.at(S_METAL, o.p, .7f); c.stagger = .5f; continue; }       // clash
            damage(o, o.ragOn ? dm * 1.4f : dm, dir, DM_MELEE, &c, kn); audio.at(w == WC_BLADE && armed ? S_SLASH : w == WC_BLUNT && armed ? S_BLUNT : kick ? S_KICK : S_PUNCH, o.p, .9f, rng.r(.92f, 1.08f));
            if (armed && w == WC_BLADE) blood(o.pos(), dir, .8f); else if (rng.chance(.4f)) blood(o.pos(), dir, .3f);
            if (me) { stats.melee++; if (!cheats.noHitstop) hitstop = std::max(hitstop, armed ? .05f : .035f); addShake(.16f); c.chainT = .7f; } else if (o.isPlayer()) addShake(.3f);
            if (o.alive() && !o.ragOn && ((kick || (armed && w == WC_BLUNT && c.atk == AK_OVERHEAD)) && o.build < 1.3f && !(o.isPlayer() && !c.boss) && !(o.boss && !rng.chance(.35f)))) knockdown(o, dir * (kick ? 150.f : 120.f), false);
        }
        if (c.atk == AK_KICK || hits == 0) {                                                     // doors, glass and furniture take the hit instead
            for (auto& d : doors) if (!d->dead && dist(d->center(), c.p) < 21 && dot(d->center() - c.p, f) > -2) { hitDoor(*d, 55, f, &c); d->kickedBy = &c; d->kickT = .5f; push(d->body, f * 420.f, d->center() + dirOf(d->ang()) * 5.f); audio.at(S_DOORKICK, d->center()); addShake(.2f); noise(c.p, 150, 2, &c); break; }
            RayHit h = physRay(phys, c.p, c.p + f * reach, CAT_GLASS | CAT_LOW | CAT_PROP | CAT_ITEM); if (h.hit && h.tag) { if (h.tag->kind == TAG_PROP) { Prop& p = *(Prop*)h.tag->ptr; hitProp(p, dm * .8f, h.p, f, &c); if (!p.dead && b2Body_IsValid(p.body)) push(p.body, f * (c.atk == AK_KICK ? 210.f : 110.f), h.p); } else if (h.tag->ptr) breakGlass(*(Glass*)h.tag->ptr, h.p, f); }
        }
        noise(c.p, 70, 2, &c);
    }
    if (c.atkT < 0) c.atkT = 0;
}

// ------------------------------------------------------------------ explosions
void World::explode(V2 p, float r, float dmg, Char* src) {
    addShake(1.1f * sat(1 - dist(p, pl->p) / 420) + .1f); audio.at(S_EXPLODE, p, 1, rng.r(.9f, 1.08f)); noise(p, 520, 3, src);
    if (!cheats.noWeaponFx) { light(p, r * 3.4f, rgb(0xffa050), 3.4f, 30); for (int i = 0; i < 26; i++) particle(PK_FIRE, p + rng.dir() * rng.r(0, r * .3f), rng.dir() * rng.r(20, r * 2.2f), rng.r(4, 20), rng.r(0, 60), rng.r(.25f, .7f), rng.r(6, 15), rgb(0xffa040)); for (int i = 0; i < 12; i++) particle(PK_SMOKE, p + rng.dir() * rng.r(0, r * .4f), rng.dir() * rng.r(5, 50), 14, 10, rng.r(1.2f, 2.6f), rng.r(9, 20), rgb(0x2c2a30, 190)); sparks(p, rng.dir(), 24); sparks(p, rng.dir(), 24); }
    decal(DK_SCORCH, p, rng.r(-PI, PI), r / 46);
    b2ExplosionDef e = b2DefaultExplosionDef(); e.position = toB(p); e.radius = r * .8f / TILE; e.falloff = r * .5f / TILE; e.impulsePerLength = 5; e.maskBits = CAT_PROP | CAT_LOW | CAT_LIMB | CAT_DOOR; b2World_Explode(phys, &e);
    for (size_t i = 0; i < chars.size(); i++) {
        Char& c = *chars[i]; if (c.vis < 0) continue; V2 d = c.pos() - p; float L = len(d); if (L > r + c.r) continue; if (L > 14 && physRay(phys, p, c.pos(), CAT_WALL).hit) continue;
        float k = sat(1.15f - L / r); V2 dir = L > .5f ? d / L : rng.dir(); if (!c.alive()) { if (c.ragOn) c.rag.impulse(c.pos(), dir * 260.f * k); continue; }
        damage(c, dmg * k * (c.isPlayer() && src == &c ? .5f : 1), dir, DM_BLAST, src, 0); if (c.alive() && k > .3f && c.build < 1.3f && c.type != CT_DUMMY) knockdown(c, dir * 260.f * k, false); else if (c.ragOn) c.rag.impulse(c.pos(), dir * 200.f * k);
    }
    for (auto& g : glass) if (!g->broken && dist(mix(g->a, g->b, .5f), p) < r * 1.5f) breakGlass(*g, mix(g->a, g->b, .5f), norm(mix(g->a, g->b, .5f) - p));
    for (size_t i = 0; i < props.size(); i++) if (!props[i]->dead && dist(props[i]->p, p) < r) hitProp(*props[i], dmg * sat(1.2f - dist(props[i]->p, p) / r), props[i]->p, norm(props[i]->p - p), src);
}
void World::flashbang(V2 p, Char* src) {
    audio.at(S_FLASH, p); light(p, 260, WHITE, 4.5f, 30); noise(p, 420, 3, src); for (int i = 0; i < 8; i++) particle(PK_SMOKE, p, rng.dir() * 30.f, 6, 8, 1.4f, 9, rgb(0xd0d4d8, 130));
    for (auto& c : chars) if (c->alive()) { float d = dist(c->pos(), p); if (d > 150 || !los(p, c->pos())) continue; if (c->isPlayer()) { if (std::fabs(angDiff(angOf(p - c->p), c->face)) < 1.5f) flashScreen = sat(1.3f - d / 150); } else { c->flash = 2.6f * sat(1.3f - d / 150) * (c->boss ? .4f : 1); c->ai.blind = c->flash; c->reloadT = 0; } }
}

// ------------------------------------------------------------------ dropped and thrown things
void World::dropWeapon(Char& c, V2 vel) {
    Gun& g = c.g(); if (g.w == W_FISTS || isThrow(g.w)) return;
    Item i{IT_WEAPON, xy(c.sk.ha[1]), vel}; if (lvl.isSolid(int(i.p.x / TILE), int(i.p.y / TILE))) i.p = c.p; i.z = 14; i.vz = 40; i.rot = c.sk.wyaw; i.vr = rng.r(-12, 12); i.w = g.w; i.ammo = g.mag; i.reserve = c.isPlayer() ? g.reserve : isGun(g.w) ? WEAPONS[g.w].mag : 0;
    items.push_back(i); g = Gun{}; if (!c.isPlayer()) c.cur = 2;
}
void World::throwItem(Char& c, WId w, float ang, float power) {
    const WeaponDef& d = WEAPONS[w]; Item i{IT_WEAPON, c.p + dirOf(ang) * 6.f}; float tgt = c.isPlayer() ? dist(aimAt, c.p) : dist(c.ai.goal, c.p);
    bool nade = w == W_GRENADE || w == W_FLASH; float sp = nade ? clampf(tgt * 1.7f, 90, 340) : d.speed > 0 ? d.speed : 380; i.v = dirOf(ang) * (sp * power) + c.v * .3f; i.z = 19; i.vz = nade ? 70 : 24; i.rot = ang; i.vr = w == W_TKNIFE ? 0 : 16; i.w = w; i.hot = true; i.thrownBy = &c; i.fuse = w == W_GRENADE ? 1.7f : w == W_FLASH ? 1.2f : 0; i.ammo = w == W_TKNIFE ? 1 : isGun(w) ? c.g().mag : 0;
    items.push_back(i); c.throwT = .34f; c.fireCd = .4f; audio.at(S_THROW, c.p, .7f);
}
void World::updateItems(float dt) {
    for (size_t k = 0; k < items.size(); k++) {
        Item it = items[k]; it.t += dt;
        if (it.z > 0 || len(it.v) > 2) {
            V2 np = it.p + it.v * dt; RayHit h = physRay(phys, it.p, np, CAT_WALL | CAT_PROP | CAT_DOOR | CAT_GLASS | (it.z < 9 ? CAT_LOW : 0));
            if (h.hit) { if (h.tag && h.tag->kind == TAG_WALL && h.tag->ptr && len(it.v) > 120) { breakGlass(*(Glass*)h.tag->ptr, h.p, norm(it.v)); it.v = it.v * .8f; it.p = np; } else { if (h.tag && h.tag->kind == TAG_PROP && it.hot && it.fuse <= 0) hitProp(*(Prop*)h.tag->ptr, 20, h.p, norm(it.v), it.thrownBy); it.p = h.p + h.n * 1.5f; it.v = (it.v - h.n * (2 * dot(it.v, h.n))) * .35f; if (it.hot && it.fuse <= 0) { audio.at(it.w == W_BOTTLE ? S_GLASS : S_METAL, it.p, .6f); it.hot = false; if (it.w == W_BOTTLE) it.taken = true; } } } else it.p = np;
            it.vz -= 320 * dt; it.z += it.vz * dt; it.rot += it.vr * dt;
            if (it.hot && it.fuse <= 0) for (auto& u : chars) { Char& c = *u; if (&c == it.thrownBy || !c.alive() || c.iframes > 0 || c.vis < 0 || c.type == CT_CIV || (it.thrownBy && !it.thrownBy->isPlayer() && !c.isPlayer()) || dist(c.pos(), it.p) > c.r + 3.5f) continue;
                V2 dir = norm(it.v); const WeaponDef& d = WEAPONS[it.w]; bool thrown = isThrow(it.w); float dm = thrown ? d.dmg : isMelee(it.w) ? d.dmg * .8f : 18; if (isPl(it.thrownBy)) dm *= cheats.damage * (cheats.moreDmg ? 2.5f : 1);
                damage(c, dm, dir, DM_MELEE, it.thrownBy, thrown ? d.knock : 80); c.stagger = std::max(c.stagger, c.boss ? .3f : .9f); audio.at(it.w == W_BOTTLE ? S_GLASS : it.w == W_TKNIFE ? S_STAB : S_BLUNT, c.p); if (it.w == W_TKNIFE) blood(c.pos(), dir, .7f);
                if (it.w == W_BOTTLE) { it.taken = true; for (int i = 0; i < 9; i++) particle(PK_SHARD, it.p, rng.dir() * rng.r(20, 90), 16, 40, 1.5f, 1, rgb(0x60b080)); } it.hot = false; it.v = it.v * -.15f; it.vz = 20; break; }
            if (it.z <= 0) { it.z = 0; if (it.vz < -50) { it.vz *= -.35f; it.v = it.v * .6f; it.vr *= .5f; audio.at(it.w == W_BOTTLE && it.hot ? S_GLASS : S_METAL, it.p, .25f, 1.3f); if (it.w == W_BOTTLE && it.hot) it.taken = true; if (!isThrow(it.w) || it.fuse <= 0) it.hot = false; } else { it.vz = 0; it.v = it.v * (1 - damp(7, dt)); it.vr = 0; it.hot = it.hot && it.fuse > 0; } }
            Floor m = lvl.matAt(it.p); if (it.z <= 0 && (m == F_PIT || m == F_WATER) && it.kind == IT_WEAPON) it.taken = true;
        }
        if (it.fuse > 0) { it.fuse -= dt; if (it.fuse <= 0) { it.taken = true; Char* s = it.thrownBy; if (it.w == W_GRENADE) explode(it.p, 88, WEAPONS[W_GRENADE].dmg, s); else flashbang(it.p, s); } }
        items[k] = it;
        if (!it.taken && it.z <= 0 && it.fuse <= 0 && pl->up() && dist(pl->p, it.p) < 13) {                  // walk-over pickups
            if (it.kind == IT_HEALTH && pl->hp < pl->maxHp) { pl->hp = std::min(pl->maxHp, pl->hp + 45); items[k].taken = true; audio.play(S_HEAL); text(pl->p + V2{0, -14}, "+45", C_GREEN); }
            else if (it.kind == IT_AMMO) { bool any = false; for (int s = 0; s < 2; s++) if (isGun(pl->gun[s].w)) { int mx = WEAPONS[pl->gun[s].w].reserve; if (pl->gun[s].reserve < mx) { pl->gun[s].reserve = std::min(mx, pl->gun[s].reserve + WEAPONS[pl->gun[s].w].mag * 2); any = true; } } if (any) { items[k].taken = true; audio.play(S_PICKUP); text(pl->p + V2{0, -14}, "AMMO", C_AMBER); } }
            else if (it.kind == IT_WEAPON && it.w == pl->gun[isSidearm(it.w) ? 0 : isGun(it.w) ? 1 : isMelee(it.w) ? 2 : 3].w && (isGun(it.w) || isThrow(it.w)) && it.t > .5f && !weaponsLocked) { Gun& g = pl->gun[isSidearm(it.w) ? 0 : isGun(it.w) ? 1 : 3]; if (isThrow(it.w)) { if (g.mag < WEAPONS[it.w].reserve + 2) { g.mag += std::max(1, it.ammo); items[k].taken = true; audio.play(S_PICKUP, .7f); } } else if (g.reserve < WEAPONS[it.w].reserve) { g.reserve = std::min(WEAPONS[it.w].reserve, g.reserve + it.ammo + it.reserve); items[k].taken = true; audio.play(S_PICKUP, .7f); } }
        }
    }
    std::erase_if(items, [](auto& i) { return i.taken; });
}
void World::giveWeapon(Char& c, WId w, int mag, int res, bool drop) {
    int s = isSidearm(w) ? 0 : isGun(w) ? 1 : isMelee(w) ? 2 : 3; Gun& g = c.gun[s];
    if (drop && g.w != W_FISTS && !isThrow(g.w) && g.w != w) { int keep = c.cur; c.cur = s; dropWeapon(c, dirOf(c.face) * 30.f); c.cur = keep; }
    int extra = g.w == w ? g.reserve : 0; g = {w, mag, res + extra}; c.mods[s] = c.isPlayer() ? profile.mods[w] : WeaponMods{}; c.cur = s; c.reloadT = 0; c.swapT = .24f;
}
void World::pickup(int i) {
    if (i < 0 || i >= int(items.size())) return; Item it = items[i];
    if (it.kind == IT_FOLIO) { folioMask |= 1u << it.id; foliosFound++; audio.play(S_FOLIO); items.erase(items.begin() + i); if (def && it.id < 2) say(N_NARR, def->folio[it.id]); return; }
    if (it.kind != IT_WEAPON || weaponsLocked) return;
    items.erase(items.begin() + i); if (isThrow(it.w)) { Gun& g = pl->gun[3]; if (g.w == it.w) g.mag += std::max(1, it.ammo); else g = {it.w, std::max(1, it.ammo), 0}; } else giveWeapon(*pl, it.w, it.ammo, it.reserve, true);
    audio.play(S_PICKUP);
}
