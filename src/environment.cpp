// environment.cpp - props, doors, glass, alarms, light circuits, interaction prompts and Box2D contact reactions.
#include "world.hpp"
#include "audio.hpp"
#include "progression.hpp"

void World::hitProp(Prop& p, float dmg, V2 at_, V2 dir, Char* src) {
    if (p.dead) return; const PropDef& d = p.def(); p.lastHitBy = src; p.shake = .15f;
    if (p.objTag > 0 && !(p.type == P_LEDGER && cfg.mission == 3)) dmg = 0;                      // things the mission needs cannot be shot to pieces
    if (b2Body_IsValid(p.body) && (d.flags & PF_DYN) && !(d.flags & PF_NOCOL)) push(p.body, dir * std::min(dmg * 1.6f, 160.f), at_);
    Color c = shade(d.side, 1.5f); for (int i = 0; i < 3; i++) particle(PK_CHIP, at_, rot(dir * -1.f, rng.r(-1, 1)) * rng.r(20, 90), d.z * .7f, rng.r(10, 70), .7f, 1.1f, c);
    if (d.flags & PF_CAR && p.fuse <= 0) { p.used = true; p.fuse = -8; noise(p.p, 300, 2, src); audio.at(S_ALARM, p.p, .5f); if (src && src->isPlayer() && lastKnownT > 1 && dist(p.p, pl->p) < 200) lastKnown = p.p; }     // car alarm
    if (d.hp <= 0 || !(d.flags & (PF_BREAK | PF_EXPLODE))) return;
    p.hp -= dmg; if (p.hp > 0) return;
    if (d.flags & PF_EXPLODE) { if (p.fuse > 0) return; p.fuse = p.type == P_EXTING ? .01f : rng.r(.05f, .35f); return; }
    p.dead = true; if (b2Body_IsValid(p.body)) { b2DestroyBody(p.body); p.hasBody = false; }
    bool wood = d.flags & PF_WOOD; audio.at(p.type == P_BOTTLE || p.type == P_LAMP || p.type == P_VEND ? S_GLASS : wood ? S_WOOD : S_METAL, p.p, 1, rng.r(.85f, 1.1f)); noise(p.p, 140, 2, src);
    int n = std::min(26, int(d.w * d.h / 14) + 4); for (int i = 0; i < n; i++) { V2 q = p.p + rot({rng.r(-.5f, .5f) * d.w, rng.r(-.5f, .5f) * d.h}, p.ang); particle(p.type == P_BOTTLE ? PK_SHARD : PK_CHIP, q, rng.dir() * rng.r(10, 90) + dir * 50.f, rng.r(2, d.z), rng.r(10, 90), rng.r(.8f, 1.8f), rng.r(1, 2.8f), shade(c, rng.r(.7f, 1.2f))); }
    for (int i = 0; i < 4; i++) particle(PK_DUST, p.p + rng.dir() * 6.f, rng.dir() * 14.f, 5, 6, .9f, 7, rgb(0x8a8478, 90));
    if (p.type == P_SOFA || p.type == P_ARMCHAIR) for (int i = 0; i < 16; i++) particle(PK_FEATHER, p.p, rng.dir() * rng.r(10, 60), 12, 10, 2, 1.3f, rgb(0xe0d8c8));
    if (p.type == P_SHELF || p.type == P_LEDGER) for (int i = 0; i < 14; i++) particle(PK_PAPER, p.p + rng.dir() * 8.f, rng.dir() * rng.r(10, 70), rng.r(8, 24), 20, 2.4f, 2, rgb(0xd8cca8));
    if (p.type == P_LEDGER) { fires.push_back({p.p, 7, 6}); if (src == pl) text(p.p + V2{0, -12}, "LEDGER BURNED", C_AMBER); }
    if (p.type == P_BREAKER) cutCircuit(1);
    if (d.flags & PF_LIGHT) sparks(p.p, dir * -1.f, 12);
    if (d.w > 12) rebuildNav();
}
void World::updateProps(float dt) {
    for (size_t i = 0; i < props.size(); i++) {
        Prop& p = *props[i]; if (p.dead) continue; const PropDef& d = p.def(); p.shake = std::max(0.f, p.shake - dt);
        if (p.hasBody && (d.flags & PF_DYN) && !(d.flags & PF_NOCOL) && b2Body_IsAwake(p.body)) { p.p = bodyPos(p.body); p.ang = bodyAng(p.body); physFriction(p.body, 150, 12, dt); Floor m = lvl.matAt(p.p); if (m == F_PIT || m == F_WATER) { p.dead = true; b2DestroyBody(p.body); p.hasBody = false; continue; } }
        if (p.fuse < 0) { p.fuse += dt; if (p.fuse > -.01f) p.fuse = 0; }
        else if (p.fuse > 0) { p.fuse -= dt; if (rng.chance(dt * 40)) particle(PK_FIRE, p.p, rng.dir() * 10.f, d.z, 40, .3f, 4, rgb(0xffa040)); if (p.fuse <= 0) { p.dead = true; V2 q = p.p; Char* s = p.lastHitBy; b2DestroyBody(p.body); p.hasBody = false;
            if (d.flags & PF_SMOKE) { smokes.push_back({q, 52, 7}); audio.at(S_FLASH, q, .6f, .6f); for (int k = 0; k < 30; k++) particle(PK_SMOKE, q, rng.dir() * rng.r(20, 90), 8, 8, rng.r(2, 4), 12, rgb(0xd0d4d8, 170)); for (auto& c : chars) if (c->alive() && dist(c->pos(), q) < 40) { c->stagger = std::max(c->stagger, 1.f); c->bal.hit(norm(c->pos() - q) * 60.f); } }
            else { explode(q, 92, 120, s); fires.push_back({q, 14, 7}); for (int k = 0; k < 3; k++) fires.push_back({q + rng.dir() * rng.r(12, 34), 7, rng.r(3, 6)}); } } }
    }
    for (auto& u : doors) { Door& d = *u; if (d.dead) continue; if (d.kickT > 0) d.kickT -= dt; float a = d.ang(); if (std::fabs(angDiff(a, d.lastAng)) > .05f) { if (std::fabs(angDiff(d.lastAng, d.baseAng)) < .04f && d.kickT <= 0) audio.at(S_DOOR, d.center(), .5f); d.lastAng = a; occVer++; } }
}
void World::hitDoor(Door& d, float dmg, V2 dir, Char* src) {
    if (d.dead) return; d.hp -= dmg * .4f; for (int i = 0; i < 4; i++) particle(PK_CHIP, d.center(), rot(dir, rng.r(-1, 1)) * rng.r(20, 100), 14, 40, .7f, 1.3f, rgb(0x9a6a40));
    push(d.body, dir * 30.f, d.center()); audio.at(S_WOOD, d.center(), .5f);
    if (d.hp <= 0 && (!d.locked || cheats.noRestrict)) { d.dead = true; b2DestroyBody(d.body); occVer++; rebuildNav(); for (int i = 0; i < 16; i++) particle(PK_CHIP, d.center() + rng.dir() * 6.f, dir * rng.r(30, 140) + rng.dir() * 30.f, rng.r(4, 24), rng.r(10, 80), 1.4f, rng.r(1.4f, 3), rgb(0x9a6a40)); audio.at(S_DOORKICK, d.hinge); }
}
void World::breakGlass(Glass& g, V2 at_, V2 dir) {
    if (g.broken) return; g.broken = true; b2DestroyBody(g.body); audio.at(S_GLASS, at_, 1, rng.r(.9f, 1.1f)); noise(at_, 190, 2, nullptr);
    V2 d = g.b - g.a; int n = int(len(d) * 1.1f); for (int i = 0; i < n; i++) { V2 q = g.a + d * rng.f(); float near = sat(1.4f - dist(q, at_) / 24); particle(PK_SHARD, q, dir * rng.r(20, 60 + 140 * near) + rng.dir() * 30.f, rng.r(2, 26), rng.r(-10, 50), rng.r(1.5f, 3), rng.r(.8f, 1.5f), rgb(0xc8e4ee, 210)); }
    rebuildNav();
}
void World::cutCircuit(int circ) { for (auto& l : lights) if (l.circuit == circ) l.on = false; if (circ == 1) for (auto& n : neons) n.on = false; audio.play(S_FOCUSOUT, .8f, .7f); for (auto& c : chars) if (c->hostile() && c->alive()) { c->ai.aware *= .5f; if (c->ai.mode == AI_COMBAT && !c->ai.sees) c->ai.mode = AI_SEARCH; } }
void World::raiseAlarm(V2 p) {
    if (alarmT <= 0) { audio.at(S_ALARM, p, .9f); alarmT = 14; } alert = 2; lastKnown = pl->p; lastKnownT = 0; noise(p, 480, 3, nullptr);
    if (reinfT < 0 && reinfLeft > 0 && !cheats.noReinf) { reinfT = 7; reinfLeft--; }
}

// ------------------------------------------------------------------ interaction
static bool useIsObjective(const World& w, const Prop& p) { return w.def && w.objI < w.def->obj.size() && !w.cfg.freeplay && (w.def->obj[w.objI].type == O_USE || w.def->obj[w.objI].type == O_CHOICE) && p.objTag > 0 && (w.def->obj[w.objI].tag == p.objTag || (w.def->obj[w.objI].type == O_CHOICE && p.objTag == w.def->obj[w.objI].tag + 1)); }
void World::findPrompt() {
    prompt.clear(); useProp = nullptr; useItem = -1; useDoor = nullptr; useChar = nullptr; if (!pl->up() || pl->holding) { if (pl->holding) prompt = "SHIELD"; return; }
    float best = 34; V2 f = dirOf(pl->face);
    for (auto& u : props) { Prop& p = *u; if (p.dead) continue; const PropDef& d = p.def(); bool obj = useIsObjective(*this, p); bool free = (p.type == P_ALARM || p.type == P_BREAKER) && (!p.used || cheats.unlEnv) && p.objTag == 0; bool lift = p.hasDest && (obj || p.used || cfg.freeplay || p.objTag == 9); if (!obj && !free && !lift) continue;
        V2 q = rot(pl->p - p.p, -p.ang); float L = std::hypot(std::max(0.f, std::fabs(q.x) - d.w * .5f), std::max(0.f, std::fabs(q.y) - d.h * .5f)) + (obj ? 0 : 6); if (L < std::min(best, 20.f + (obj ? 0 : 6))) { best = L; useProp = &p; } }
    if (useProp) { prompt = useProp->label.empty() ? (useProp->type == P_ALARM ? "Trigger alarm" : "Cut the lights") : useProp->label; return; }
    for (size_t i = 0; i < items.size(); i++) { Item& it = items[i]; if (it.z > 0 || it.hot || (it.kind != IT_WEAPON && it.kind != IT_FOLIO) || (it.kind == IT_WEAPON && weaponsLocked)) continue; float L = dist(it.p, pl->p) - (it.kind == IT_FOLIO ? 6 : 0) + (dot(norm(it.p - pl->p), f) < 0 ? 4 : 0); if (L < best && L < 20) { best = L; useItem = int(i); } }
    if (useItem >= 0) { Item& it = items[useItem]; prompt = it.kind == IT_FOLIO ? "Read folio" : string("Take ") + WEAPONS[it.w].name; return; }
    for (auto& u : props) if (!u->dead && (u->def().flags & PF_DYN) && u->type != P_BARREL && !(u->def().flags & PF_NOCOL) && u->def().w < 14 && dist(u->p, pl->p) < 18 && dot(u->p - pl->p, f) > 0) { useProp = u.get(); prompt = string("Throw ") + u->def().name; return; }
}
void World::interact(Char& c, bool) {
    if (useProp) {
        Prop& p = *useProp; bool obj = useIsObjective(*this, p);
        if ((p.def().flags & PF_DYN) && !obj) {                                                       // hurl furniture
            V2 d = norm(aimAt - p.p); push(p.body, d * 420.f, p.p); p.lastHitBy = &c; p.shake = .6f; c.throwT = .34f; audio.at(S_THROW, c.p); return;
        }
        if (p.hasDest) { audio.play(S_LIFT); teleport(c, p.dest); p.used = true; for (auto& o : props) if (o->hasDest) o->used = true; if (!obj) return; }
        p.used = true; audio.at(S_UIOK, p.p); text(p.p + V2{0, -14}, p.label.empty() ? "DONE" : p.label, C_AMBER);
        if (p.type == P_ALARM && !obj) { raiseAlarm(p.p); lastKnown = p.p; } if (p.type == P_BREAKER) { if (cfg.mission == 6 && p.objTag) { float half = lvl.w * TILE * .5f; for (auto& l : lights) if (l.circuit == 2 && (l.p.x < half) == (p.p.x < half)) l.on = true; } else cutCircuit(1); }
        if (obj) { const Objective& o = def->obj[objI]; if (o.type == O_CHOICE) { choice = p.objTag == o.tag ? 1 : 2; if (choice == 2) for (int i = 0; i < 6; i++) fires.push_back({p.p + rng.dir() * 14.f, 9, 20}); objCount = 99; } else { objCount++; p.objTag = -p.objTag; } }
        return;
    }
    if (useItem >= 0) pickup(useItem);
}

// ------------------------------------------------------------------ contacts: thrown bodies, kicked doors, flying furniture
void World::physEvents() {
    b2ContactEvents ev = b2World_GetContactEvents(phys);
    struct Hit { PhysTag *a, *b; V2 p, n; float s; }; vector<Hit> hs;
    for (int i = 0; i < ev.hitCount && i < 64; i++) { auto& h = ev.hitEvents[i]; if (!b2Shape_IsValid(h.shapeIdA) || !b2Shape_IsValid(h.shapeIdB)) continue; hs.push_back({(PhysTag*)b2Shape_GetUserData(h.shapeIdA), (PhysTag*)b2Shape_GetUserData(h.shapeIdB), toW(h.point), {h.normal.x, h.normal.y}, h.approachSpeed * TILE}); }
    for (auto& h : hs) for (int k = 0; k < 2; k++) {
        PhysTag *a = k ? h.b : h.a, *b = k ? h.a : h.b; if (!a || !b) continue;
        if (a->kind == TAG_LIMB) {
            Char& c = *(Char*)a->ptr; if (h.s < 110) continue; audio.at(S_BODY, h.p, sat(h.s / 300));
            if (b->kind == TAG_WALL && b->ptr) { if (h.s > 120) breakGlass(*(Glass*)b->ptr, h.p, norm(c.rag.ragSafeVel())); }
            else if (b->kind == TAG_WALL || b->kind == TAG_PROP) { if (c.alive() && !(c.isPlayer() && cheats.noCollide)) damage(c, (h.s - 100) * .13f, {0, 0}, DM_WALL, c.isPlayer() ? nullptr : pl, 0); if (b->kind == TAG_PROP) hitProp(*(Prop*)b->ptr, h.s * .25f, h.p, h.n * (k ? -1.f : 1.f), &c); if (h.s > 170) { blood(h.p, h.n, .4f); addShake(.1f); } }
        } else if (a->kind == TAG_DOOR && b->kind == TAG_CHAR) {
            Door& d = *(Door*)a->ptr; Char& c = *(Char*)b->ptr; if (d.kickT <= 0 || &c == d.kickedBy || !c.alive() || c.ragOn) continue; V2 dir = d.kickedBy ? norm(c.p - d.kickedBy->p) : h.n; damage(c, 18, dir, DM_MELEE, d.kickedBy, 60); if (c.alive() && !(c.isPlayer() && cheats.noCollide)) { c.stagger = 1; if (c.build < 1.3f) knockdown(c, dir * 130.f, false); } d.kickT = 0; audio.at(S_BLUNT, c.p); addShake(.25f);
        }
    }
    // fast loose furniture hurts whoever it reaches
    for (auto& u : props) { Prop& p = *u; if (p.dead || !(p.def().flags & PF_DYN) || !p.hasBody || !p.lastHitBy || !b2Body_IsAwake(p.body)) continue; V2 v = bodyVel(p.body); float s = len(v); if (s < 130) continue;
        for (auto& cu : chars) { Char& c = *cu; if (&c == p.lastHitBy || !c.alive() || c.ragOn || c.iframes > 0 || c.vis < 0 || dist(c.p, p.p) > c.r + p.def().w * .5f + 4) continue; if (c.isPlayer() && cheats.noCollide) continue; V2 d = norm(v); damage(c, 10 + s * .06f, d, DM_MELEE, p.lastHitBy, 70); c.stagger = std::max(c.stagger, .8f); if (c.build < 1.3f && s > 220 && !c.isPlayer()) knockdown(c, d * 110.f, !c.alive()); audio.at(S_WOOD, c.p); push(p.body, v * -.7f, p.p); if (p.type != P_CRATE) hitProp(p, 40, p.p, d, p.lastHitBy); break; } }
    // bowling: a thrown body takes others down with it
    for (auto& u : chars) { Char& c = *u; if (!c.ragOn || c.downT > .7f || c.rag.speed() < 120) continue; for (auto& o2 : chars) { Char& o = *o2; if (&o == &c || o.isPlayer() || !o.hostile() || !o.up() || dist(o.p, c.pos()) > o.r + 7) continue; V2 d = norm(bodyVel(c.rag.body[0])); damage(o, 8, d, DM_WALL, pl, 40); if (o.alive() && o.build < 1.3f) knockdown(o, d * 90.f, false); audio.at(S_BODY, o.p); } }
}
