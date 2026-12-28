// world.cpp - world lifetime, time scaling, navigation, sight, particles and the main simulation step.
#include "world.hpp"
#include "audio.hpp"
#include "progression.hpp"
#include <queue>

World world;
const DiffDef DIFFS[4] = {
    // name     react  aimErr view  aggr dmg  coord reinf tokens
    {"EASY",    .95f, .150f, .80f, .55f, .30f, .25f, .5f, 2},
    {"NORMAL",  .60f, .095f, 1.0f, .80f, .46f, .55f, 1.f, 3},
    {"HARD",    .38f, .060f, 1.2f, 1.0f, .70f, .85f, 1.3f, 4},
    {"ELITE",   .22f, .034f, 1.4f, 1.25f, 1.0f, 1.f, 1.6f, 6}};
int World::difficulty() const { return cheats.enemyDiff >= 0 ? std::clamp(int(cheats.enemyDiff + .5f), 0, 3) : cfg.diff; }

void World::clear() {
    if (physOn) { b2DestroyWorld(phys); physOn = false; }
    chars.clear(); props.clear(); doors.clear(); glass.clear(); bullets.clear(); parts.clear(); decals.clear(); items.clear(); lights.clear(); flashes.clear(); neons.clear(); fires.clear(); smokes.clear(); texts.clear(); noises.clear(); radio.clear(); keys.clear(); spawns.clear(); deferred.clear(); nav.clear();
    pl = nullptr; useProp = nullptr; useDoor = nullptr; useChar = nullptr; bossIntro = nullptr; lvl = Level{}; def = nullptr;
}
void World::load(const WorldCfg& c, const Profile& pr) {
    clear();
    // reset every scalar by rebuilding the object in place
    this->~World(); new (this) World();
    cfg = c; rng.s = 0xC0A7 + uint32_t(c.mission) * 7919;
    levelBuild(c.mission, *this);
    def = &MISSIONS[c.mission];
    buildPhysics();
    parts.reserve(3000); decals.reserve(1400);
    pl = spawn(CT_PLAYER, lvl.spawn, -PI / 2, W_FISTS, BOSS_NONE, pr.outfit);
    pl->maxHp = pl->hp = 100 + pr.up[UP_HEALTH] * 20; pl->maxStam = pl->stam = 100 + pr.up[UP_STAMINA] * 20; focusMax = 100 + pr.up[UP_FOCUS] * 30; focus = focusMax * .6f;
    if (cheats.health != 100) pl->maxHp = pl->hp = cheats.health;
    for (int i = 0; i < 4; i++) {
        WId w = WId(pr.loadout[i]); Gun& g = pl->gun[i]; g.w = w; pl->mods[i] = pr.mods[w];
        if (isGun(w)) { g.mag = pl->mods[i].attach || pl->mods[i].capacity ? weaponStats(w, pl->mods[i]).mag : WEAPONS[w].mag; g.reserve = WEAPONS[w].reserve; } else if (isThrow(w)) g.mag = WEAPONS[w].reserve;
    }
    pl->cur = 0; safeSpot = pl->p;
    for (auto it = deferred.begin(); it != deferred.end();) {
        if (it->group < 10) { Char* e = spawn(it->t, it->p, it->face, it->w, it->boss, it->look); e->group = it->group; e->ai.patrol = it->patrol; if (!it->patrol.empty()) e->ai.mode = AI_PATROL; it = deferred.erase(it); } else ++it;
    }
    if (c.freeplay) { while (!deferred.empty()) spawnGroup(deferred.front().group); }
    rebuildNav();
    for (int i = 0; i < 30; i++) { b2World_Step(phys, 1 / 60.f, 4); }
    for (auto& ch : chars) if (ch->hasBody) { ch->p = bodyPos(ch->body); }
    if (!cfg.freeplay && !def->obj.empty()) startObjective(0);
}

void World::buildPhysics() {
    phys = physCreate(); physOn = true;
    for (auto& r : lvl.wallRects) physBox(phys, {(r.x + r.w * .5f) * TILE, (r.y + r.h * .5f) * TILE}, {r.w * TILE * .5f, r.h * TILE * .5f}, 0, false, 0, CAT_WALL, ~0ull, nullptr);
    b2BodyDef gd = b2DefaultBodyDef(); groundBody = b2CreateBody(phys, &gd);
    // ledges: solid only for characters standing on the low side (see moveChar)
    for (int y = 0; y < lvl.h; y++) for (int x = 0; x < lvl.w; x++) if (lvl.elev[y * lvl.w + x] && !lvl.stair[y * lvl.w + x]) for (auto [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
        int nx = x + dx, ny = y + dy; if (lvl.isSolid(nx, ny) || lvl.elev[ny * lvl.w + nx] || lvl.stair[ny * lvl.w + nx]) continue;
        V2 c{(x + .5f + dx * .5f) * TILE, (y + .5f + dy * .5f) * TILE}; physBox(phys, c, dx ? V2{1, 8} : V2{8, 1}, 0, false, 0, CAT_LEDGE, CAT_CHAR, nullptr);
    }
    for (auto& up : props) {
        Prop& p = *up; const PropDef& d = p.def(); p.tag = {TAG_PROP, &p}; p.hp = d.hp;
        uint64_t cat = d.flags & PF_NOCOL ? CAT_ITEM : d.flags & PF_LOW ? CAT_LOW : CAT_PROP; bool dyn = (d.flags & PF_DYN) && !(d.flags & PF_NOCOL);
        uint64_t mask = d.flags & PF_NOCOL ? 0 : CAT_WALL | CAT_PROP | CAT_LOW | CAT_CHAR | CAT_LIMB | CAT_DOOR | CAT_GLASS;
        if (d.flags & PF_ROUND) { p.body = physCircle(phys, p.p, d.w * .5f, false, .9f, cat, mask, &p.tag); if (!dyn) b2Body_SetType(p.body, b2_staticBody); }
        else p.body = physBox(phys, p.p, {d.w * .5f, d.h * .5f}, p.ang, dyn, d.flags & PF_METAL ? 2.f : 1.1f, cat, mask, &p.tag);
        p.hasBody = true;
    }
    for (auto& up : doors) {
        Door& d = *up; d.tag = {TAG_DOOR, &d};
        V2 c = d.hinge + dirOf(d.baseAng) * (d.len * .5f);
        d.body = physBox(phys, c, {d.len * .5f, 1.5f}, d.baseAng, true, .7f, CAT_DOOR, CAT_CHAR | CAT_LIMB | CAT_PROP | CAT_LOW, &d.tag, true);
        b2RevoluteJointDef j = b2DefaultRevoluteJointDef(); j.bodyIdA = groundBody; j.bodyIdB = d.body; j.localAnchorA = toB(d.hinge); j.localAnchorB = toB({-d.len * .5f, 0}); j.referenceAngle = d.baseAng;
        j.enableLimit = true; j.lowerAngle = d.locked ? 0 : -1.75f; j.upperAngle = d.locked ? 0 : 1.75f; j.enableSpring = true; j.hertz = .55f; j.dampingRatio = .9f;
        d.joint = b2CreateRevoluteJoint(phys, &j);
    }
    for (auto& up : glass) { Glass& g = *up; g.tag = {TAG_WALL, &g}; V2 d = g.b - g.a; g.body = physBox(phys, mix(g.a, g.b, .5f), {len(d) * .5f, 1}, angOf(d), false, 0, CAT_GLASS, ~0ull, &g.tag); }
}

// ------------------------------------------------------------------ navigation
void World::rebuildNav() {
    nav.assign(lvl.w * lvl.h, 0);
    for (int i = 0; i < lvl.w * lvl.h; i++) if (lvl.solid[i] || lvl.mat[i] == F_PIT || lvl.mat[i] == F_WATER || lvl.mat[i] == F_NONE) nav[i] = 1;
    for (auto& up : props) {
        Prop& p = *up; const PropDef& d = p.def(); if (p.dead || (d.flags & PF_NOCOL) || ((d.flags & PF_DYN) && d.w < 14)) continue;
        float m = 3.6f, R = std::hypot(d.w, d.h) * .5f + m;
        for (int y = int((p.p.y - R) / TILE); y <= int((p.p.y + R) / TILE); y++) for (int x = int((p.p.x - R) / TILE); x <= int((p.p.x + R) / TILE); x++) if (lvl.in(x, y)) {
            V2 q = rot(V2{(x + .5f) * TILE, (y + .5f) * TILE} - p.p, -p.ang);
            if (d.flags & PF_ROUND ? len(q) < d.w * .5f + m : std::fabs(q.x) < d.w * .5f + m && std::fabs(q.y) < d.h * .5f + m) nav[y * lvl.w + x] = 2;
        }
    }
    for (auto& g : glass) if (!g->broken) for (float t = .1f; t < 1; t += .2f) { V2 q = mix(g->a, g->b, t); int x = int(q.x / TILE), y = int(q.y / TILE); if (lvl.in(x, y)) nav[y * lvl.w + x] = 3; }
    for (auto& d : doors) if (d->locked && !d->dead) { V2 q = d->hinge + dirOf(d->baseAng) * 8.f; int x = int(q.x / TILE), y = int(q.y / TILE); if (lvl.in(x, y)) nav[y * lvl.w + x] = 4; }
}
V2 World::nearestWalkable(V2 p) const {
    int cx = int(p.x / TILE), cy = int(p.y / TILE); if (walkable(cx, cy)) return p;
    float bd = 1e9f; V2 b = p;
    for (int r = 1; r < 9 && bd > 1e8f; r++) for (int y = cy - r; y <= cy + r; y++) for (int x = cx - r; x <= cx + r; x++) if (walkable(x, y)) { V2 q{(x + .5f) * TILE, (y + .5f) * TILE}; float d = dist(p, q); if (d < bd) { bd = d; b = q; } }
    return b;
}
V2 World::randomWalkable(V2 n, float r) { for (int i = 0; i < 24; i++) { V2 q = n + rng.dir() * rng.r(r * .3f, r); if (walkable(int(q.x / TILE), int(q.y / TILE))) return q; } return nearestWalkable(n); }
static bool clearWalk(const World& w, V2 a, V2 b) {
    V2 d = b - a; float L = len(d); if (L < 1) return true; V2 u = d / L, n = perp(u) * 5.2f; int e = w.lvl.elevAt(a);
    for (float t = 0; t <= L; t += 5) { V2 q = a + u * t; for (V2 o : {q + n, q - n}) if (!w.walkable(int(o.x / TILE), int(o.y / TILE))) return false; if (w.lvl.elevAt(q) != e || w.lvl.stairAt(q)) return false; }
    return true;
}
bool World::findPath(V2 a, V2 b, vector<V2>& out) {
    out.clear(); a = nearestWalkable(a); b = nearestWalkable(b); if (!walkable(int(a.x / TILE), int(a.y / TILE)) || !walkable(int(b.x / TILE), int(b.y / TILE))) return false;
    const int W = lvl.w, H = lvl.h, s = int(a.y / TILE) * W + int(a.x / TILE), g = int(b.y / TILE) * W + int(b.x / TILE);
    if (s == g || clearWalk(*this, a, b)) { out.push_back(b); return true; }
    static vector<float> G; static vector<int> P; static vector<uint8_t> C; G.assign(W * H, 1e9f); P.assign(W * H, -1); C.assign(W * H, 0);
    struct Nd { float f; int i; bool operator<(const Nd& o) const { return f > o.f; } }; std::priority_queue<Nd> q; G[s] = 0; q.push({0, s});
    int gx = g % W, gy = g / W;
    while (!q.empty()) {
        int i = q.top().i; q.pop(); if (C[i]) continue; C[i] = 1; if (i == g) break; int x = i % W, y = i / W;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (dx || dy) {
            int nx = x + dx, ny = y + dy; if (!walkable(nx, ny)) continue; int n = ny * W + nx;
            if (dx && dy && (!walkable(x + dx, y) || !walkable(x, y + dy))) continue;
            if (lvl.elev[n] != lvl.elev[i] && !lvl.stair[n] && !lvl.stair[i]) continue;
            if (dx && dy && (lvl.elev[y * W + nx] != lvl.elev[i] || lvl.elev[ny * W + x] != lvl.elev[i])) continue;
            float c = G[i] + (dx && dy ? 1.414f : 1); if (c < G[n]) { G[n] = c; P[n] = i; q.push({c + std::hypot(float(nx - gx), float(ny - gy)), n}); }
        }
    }
    if (P[g] < 0) return false;
    vector<V2> raw; for (int i = g; i != s; i = P[i]) raw.push_back({(i % W + .5f) * TILE, (i / W + .5f) * TILE});
    std::reverse(raw.begin(), raw.end()); raw.back() = b;
    V2 cur = a; for (size_t i = 0; i < raw.size();) { size_t j = i; while (j + 1 < raw.size() && j < i + 14 && clearWalk(*this, cur, raw[j + 1])) j++; out.push_back(raw[j]); cur = raw[j]; i = j + 1; }
    return true;
}

// ------------------------------------------------------------------ sight
bool World::los(V2 a, V2 b, bool glassBlocks) const { return !physRay(phys, a, b, CAT_WALL | CAT_PROP | CAT_DOOR | (glassBlocks ? CAT_GLASS : 0)).hit; }
bool World::inSmoke(V2 a, V2 b) const { for (auto& s : smokes) { V2 d = b - a; float L2 = dot(d, d), t = L2 > 1 ? sat(dot(s.p - a, d) / L2) : 0; if (dist(a + d * t, s.p) < s.r * .8f) return true; } return false; }

void visibility(const World& w, V2 o, float r, float ext, vector<V2>& out) {
    struct S { V2 a, d; }; static vector<S> sg; static vector<float> an; sg.clear(); an.clear(); out.clear();
    V2 lo = o - V2{r, r}, hi = o + V2{r, r};
    auto add = [&](V2 a, V2 b) { if (std::max(a.x, b.x) < lo.x || std::min(a.x, b.x) > hi.x || std::max(a.y, b.y) < lo.y || std::min(a.y, b.y) > hi.y) return; V2 d = b - a; float t0 = 0, t1 = 1; auto clip = [&](float p, float q) { if (std::fabs(p) < 1e-6f) return q >= 0; float r = q / p; if (p < 0) t0 = std::max(t0, r); else t1 = std::min(t1, r); return t0 <= t1; }; if (!clip(-d.x, a.x - lo.x) || !clip(d.x, hi.x - a.x) || !clip(-d.y, a.y - lo.y) || !clip(d.y, hi.y - a.y)) return; b = a + d * t1; a = a + d * t0; sg.push_back({a, b - a}); for (V2 p : {a, b}) { float t = angOf(p - o); an.push_back(t - .0002f); an.push_back(t); an.push_back(t + .0002f); } };
    for (auto& s : w.lvl.segs) add(s.a, s.b);
    for (auto& d : w.doors) if (!d->dead) { V2 c = d->center(), h = dirOf(d->ang()) * (d->len * .5f - 1); add(c - h, c + h); }
    V2 c[4] = {lo, {hi.x, lo.y}, hi, {lo.x, hi.y}}; for (int i = 0; i < 4; i++) { sg.push_back({c[i], c[(i + 1) & 3] - c[i]}); an.push_back(angOf(c[i] - o)); }
    std::sort(an.begin(), an.end()); an.erase(std::unique(an.begin(), an.end()), an.end());
    for (float t : an) {
        V2 d = dirOf(t); float best = 1e9f; bool wall = false; size_t n = sg.size();
        for (size_t i = 0; i < n; i++) { float den = cross(d, sg[i].d); if (std::fabs(den) < 1e-7f) continue; V2 q = sg[i].a - o; float u = cross(q, sg[i].d) / den; if (u <= 0 || u >= best) continue; float v = cross(q, d) / den; if (v >= -1e-4f && v <= 1.0001f) { best = u; wall = i + 4 < n; } }
        if (best < 1e8f) out.push_back(o + d * (best + (wall ? ext : 0)));
    }
}

// ------------------------------------------------------------------ effects
void World::noise(V2 p, float r, int kind, Char* src) { noises.push_back({p, r, kind, .12f, src}); }
void World::light(V2 p, float r, Color c, float in, float z) { if (flashes.size() > 24) return; Light l; l.p = p; l.r = r; l.c = c; l.intensity = in; l.z = z; flashes.push_back(std::move(l)); }
void World::particle(uint8_t kind, V2 p, V2 v, float z, float vz, float life, float size, Color c) {
    size_t cap = cfg.graphicsParticles == 0 ? 500 : cfg.graphicsParticles == 1 ? 1300 : 2800;
    Particle q{p, v, z, vz, life, life, size, rng.r(-PI, PI), rng.r(-9, 9), c, kind};
    if (parts.size() < cap) parts.push_back(q); else { parts[partI % cap] = q; partI++; }       // ring reuse: the pool never grows
}
void World::decal(uint8_t kind, V2 p, float r, float size, Color c) { size_t cap = 1300; Decal d{p, r, size, kind, c, kind == DK_POOL ? 0.f : 1.f}; if (decals.size() < cap) decals.push_back(d); else { decals[decalI % cap] = d; decalI++; } }
void World::blood(V2 p, V2 d, float amt) {
    if (cheats.noBlood) return;
    for (int i = 0; i < int(5 + amt * 9); i++) particle(PK_BLOOD, p, rot(d, rng.r(-.6f, .6f)) * rng.r(30, 170) * (.6f + amt * .5f), rng.r(9, 20), rng.r(-10, 70), 1.4f, rng.r(.7f, 1.7f), rgb(0x8c1014));
    if (rng.chance(.55f * amt)) decal(DK_BLOOD, p + d * rng.r(4, 16), rng.r(-PI, PI), rng.r(.3f, .55f) + amt * .2f);
}
void World::sparks(V2 p, V2 n, int k) { if (cheats.noWeaponFx) return; for (int i = 0; i < k; i++) particle(PK_SPARK, p, rot(n, rng.r(-1.1f, 1.1f)) * rng.r(50, 260), rng.r(8, 16), rng.r(0, 90), rng.r(.1f, .32f), rng.r(.5f, 1.1f), rgb(0xffd080)); }
void World::text(V2 p, const string& s, Color c, bool big) { if (texts.size() > 60) texts.erase(texts.begin()); texts.push_back({p, s, c, 0, big ? 1.5f : .9f, big}); }

// ------------------------------------------------------------------ step
void World::update(float dt, const Input& in) {
    if (!pl) return;
    dt = std::min(dt, 1 / 20.f);
    const bool script = !playerInput;
    // --- focus and time scale
    if (!script && in.hit[A_FOCUS] && pl->alive()) { if (focusOn) { focusOn = false; audio.play(S_FOCUSOUT); } else if (focus > 8 || cheats.infFocus) { focusOn = true; audio.play(S_FOCUSIN); } }
    if (focusOn) { if (!cheats.infFocus) focus -= dt * 24; else focus = focusMax; if (focus <= 0 || !pl->alive()) { focus = std::max(focus, 0.f); focusOn = false; audio.play(S_FOCUSOUT); } }
    else focus = std::min(focusMax, focus + dt * (1.2f + .8f * profile.up[UP_REGEN]));
    if (cheats.infFocus) focus = focusMax;
    focusK = toward(focusK, focusOn ? 1 : 0, dt * 6);
    float world_ = mix(1.f, cheats.slowInt, smooth(focusK)); if (cheats.permaSlow) world_ = std::min(world_, cheats.slowInt);
    float mine = mix(1.f, .62f, smooth(focusK)); if (cheats.permaSlow) mine = std::min(mine, .7f);
    if (killcam > 0) { killcam -= dt; if (!cheats.noKillcam) { world_ *= .22f; mine *= .3f; } }
    if (hitstop > 0) { hitstop -= dt; world_ *= .04f; mine *= .1f; }
    world_ *= cheats.timeScale; mine *= cheats.timeScale; if (cheats.slowMove) mine *= .5f;
    if (cheats.freezeWorld) world_ = 0;
    tscale = world_; wdt = dt * world_; float pdt = dt * mine;
    time += wdt; stats.time += wdt; if (!script && !cfg.freeplay) objTimer += wdt;
    shake = std::max(0.f, shake - dt * 3.2f); shakeV = rng.dir() * shake * shake * 5.f; camKick = camKick * (1 - damp(14, dt)); flashScreen = std::max(0.f, flashScreen - dt * 1.4f);
    combatT = std::max(0.f, combatT - wdt); lastKnownT += wdt;

    aiFrame++; pathBudget = 3; tokens = 0;
    for (auto& c : chars) if (c->alive() && c->hostile() && (c->atkT > 0 || c->ai.burstT > 0)) tokens++;
    findPrompt();
    // --- characters
    for (size_t i = 0; i < chars.size(); i++) {
        Char& c = *chars[i];
        if (c.isPlayer()) { if (c.st != CS_SCRIPT || fin.id < 0) updatePlayer(c, pdt, dt, script ? Input{} : in); updateChar(c, pdt); }
        else { float cdt = cheats.freezeEnemies && c.hostile() && c.alive() ? 0 : wdt; if (cdt > 0 && c.alive() && !script) updateAI(c, cdt); updateChar(c, cdt); }
    }
    updateFinisher(pdt > 0 ? pdt : wdt);
    // --- physics. The player moves on their own clock inside the same Box2D world, so velocity is scaled by the clock ratio.
    float step = std::max(wdt, dt * .04f), ratio = step > 0 ? pdt / step : 1;
    if (pl->hasBody && !pl->ragOn && b2Body_IsEnabled(pl->body)) b2Body_SetLinearVelocity(pl->body, toB(pl->v * ratio));
    b2World_Step(phys, step, 4);
    for (auto& u : chars) {
        Char& c = *u; if (!c.hasBody || c.ragOn || !b2Body_IsEnabled(c.body)) continue;
        V2 np = bodyPos(c.body); if (!std::isfinite(np.x)) np = c.p;
        if (!c.isPlayer() && step > 0) c.v = bodyVel(c.body); else if (pdt > 0) { V2 real = (np - c.p) / pdt; if (len(real) < len(c.v)) c.v = mix(c.v, real, .6f); }
        c.p = np;
    }
    physEvents();
    if (wdt > 0) { updateBullets(wdt); updateItems(wdt); updateProps(wdt); }
    // --- transient lists
    for (auto& p : parts) if (p.life > 0) {
        p.life -= wdt; bool g = p.kind == PK_BLOOD || p.kind == PK_CASING || p.kind == PK_SHARD || p.kind == PK_CHIP || p.kind == PK_SPARK || p.kind == PK_MAG;
        p.p += p.v * wdt; p.z += p.vz * wdt; if (g) p.vz -= 320 * wdt;
        if (p.kind == PK_SMOKE || p.kind == PK_FIRE || p.kind == PK_DUST) { p.v = p.v * (1 - damp(2.2f, wdt)); p.size += wdt * (p.kind == PK_SMOKE ? 9 : 3); } else if (p.kind == PK_PAPER || p.kind == PK_FEATHER) { p.vz = -12; p.v = p.v * (1 - damp(1.5f, wdt)); }
        if (p.kind == PK_CASING || p.kind == PK_SHARD || p.kind == PK_BLOOD || p.kind == PK_MAG) { int x = int(p.p.x / TILE), y = int(p.p.y / TILE); if (lvl.isSolid(x, y)) { p.p = p.p - p.v * wdt; p.v = p.v * -.3f; } }
        if (g && p.z <= 0) {
            p.z = 0;
            if (p.kind == PK_BLOOD) { if (rng.chance(.35f)) decal(DK_BLOOD, p.p, p.rot, .09f + p.size * .05f); p.life = 0; }
            else if (p.vz < -40 && p.kind != PK_SPARK) { p.vz *= -.4f; p.v = p.v * .55f; if (p.kind == PK_CASING) audio.at(S_CASING, p.p, .25f, rng.r(.9f, 1.2f)); }
            else { p.vz = 0; p.v = p.v * (1 - damp(9, wdt)); p.vr = 0; if (p.kind == PK_CASING || p.kind == PK_SHARD || p.kind == PK_MAG) { decal(p.kind == PK_SHARD ? DK_SHARD : DK_CASING, p.p, p.rot, p.size, p.c); p.life = 0; } }
        }
        p.rot += p.vr * wdt;
    }
    for (auto& d : decals) if (d.grow < 1) d.grow = std::min(1.f, d.grow + wdt * .16f);
    for (auto& t : texts) { t.t += dt; t.p.y -= dt * 10; } std::erase_if(texts, [](auto& t) { return t.t > t.max; });
    for (auto& n : noises) n.t -= wdt; std::erase_if(noises, [](auto& n) { return n.t <= 0; });
    for (auto& s : smokes) { s.life -= wdt; if (rng.chance(wdt * 14) && s.life > 1) particle(PK_SMOKE, s.p + rng.dir() * rng.r(0, s.r * .7f), rng.dir() * 6.f, 8, 3, 2.4f, 20, rgb(0xb8bcc0, 150)); } std::erase_if(smokes, [](auto& s) { return s.life <= 0; });
    for (auto& f : fires) {
        f.life -= wdt; if (rng.chance(wdt * 26)) particle(PK_FIRE, f.p + rng.dir() * rng.r(0, f.r), rng.dir() * 8.f, 2, rng.r(20, 50), rng.r(.3f, .7f), rng.r(4, 8), rgb(0xff9040)); if (rng.chance(wdt * 4)) particle(PK_SMOKE, f.p, rng.dir() * 6.f, 16, 14, 1.6f, 9, rgb(0x28242a, 120));
        for (auto& c : chars) if (c->alive() && dist(c->pos(), f.p) < f.r + 4) c->burn = std::max(c->burn, 1.2f);
    } std::erase_if(fires, [](auto& f) { return f.life <= 0; });
    // --- radio
    if (!radio.empty()) { auto& r = radio.front(); if (r.t == 0) audio.play(r.who == N_NARR ? Snd(S_STAMP) : Snd(S_RADIO), .5f); r.t += dt; if (r.t > r.dur) radio.erase(radio.begin()); }
    // --- lights
    for (auto& l : lights) {
        float tgt = l.on && !(l.owner && l.owner->dead) ? 1.f : 0.f;
        if (l.flicker == 1 && tgt > 0) tgt = std::sin(time * 9 + l.phase) + std::sin(time * 23 + l.phase * 3) > 1.35f ? .25f : 1; else if (l.flicker == 2) tgt *= .85f + .15f * std::sin(time * 50 + l.phase) * (std::sin(time * 1.7f + l.phase) > .8f ? 3 : .4f); else if (l.flicker == 3) tgt *= std::fmod(time * 3.2f, 1.f) < .3f ? 1.6f : .1f;
        else if (l.flicker == 4) { l.c = ColorFromHSV(std::fmod(time * 40 + l.phase * 70, 360.f), .75f, 1); tgt *= .65f + .5f * std::pow(1 - std::fmod(time * 2.1f, 1.f), 2.f); }
        l.cur = tgt > l.cur ? tgt : mix(l.cur, tgt, damp(18, dt));
        if (l.owner && !l.owner->dead && len(l.p - l.owner->p) > 1) { l.p = l.owner->p; l.polyVer = -1; }
    }
    for (auto& l : flashes) l.intensity -= wdt * 16 + dt * 2; std::erase_if(flashes, [](auto& l) { return l.intensity <= 0; });
    if (!script) updateMission(wdt);
    if (rng.chance(dt * .5f)) removeCorpses(cfg.mission == M_SURVIVAL ? 26 : 70);
}
void World::removeCorpses(size_t keep) {
    size_t dead = 0; for (auto& c : chars) dead += !c->alive() && c->settled;
    for (auto it = chars.begin(); it != chars.end() && dead > keep;) { Char& c = **it; if (!c.alive() && c.settled && &c != pl && fin.v != &c) { for (auto& o : chars) { if (o->ai.target == &c) o->ai.target = nullptr; } for (auto& n : noises) if (n.src == &c) n.src = nullptr; for (auto& b : bullets) if (b.owner == &c) b.owner = nullptr; for (auto& i : items) if (i.thrownBy == &c) i.thrownBy = nullptr; for (auto& p : props) if (p->lastHitBy == &c) p->lastHitBy = nullptr; for (auto& d : doors) if (d->kickedBy == &c) d->kickedBy = nullptr; if (bossIntro == &c) bossIntro = nullptr; if (useChar == &c) useChar = nullptr; if (c.hasBody) b2DestroyBody(c.body); it = chars.erase(it); dead--; } else ++it; }
}
