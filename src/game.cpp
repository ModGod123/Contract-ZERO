// game.cpp - screen flow, camera, cutscenes, checkpoints and mission results.
#include "game.hpp"
#include "audio.hpp"
#include "ui.hpp"

Game game;
const char* gradeName(int g) { static const char* N[] = {"-", "BREACH", "SETTLED", "CLEAN", "ZERO"}; return N[std::clamp(g, 0, 4)]; }

void Game::init() { loadState = loadProfile(); menuScene(); fade = 1; fadeT = 0; if (loadState == 2) note("SAVE WAS DAMAGED - RESTORED FROM BACKUP"); if (loadState == 3) note("SAVE WAS UNREADABLE - STARTED FRESH, OLD FILE KEPT"); }
void Game::go(Screen s) { screen = s; switched = true; ui::resetFocus(); scroll = 0; rebind = -1; }
void Game::confirm(const string& t, void (*fn)()) { confirmText = t; confirmFn = fn; confirmBack = screen; go(SC_CONFIRM); ui::focusOn("Cancel"); }
void Game::menuScene() {
    WorldCfg c; c.mission = 0; c.graphicsParticles = profile.set.effects; world.load(c, profile); world.deferred.clear(); world.playerInput = false; menuWorld = true; world.radio.clear();
    for (auto& ch : world.chars) if (!ch->isPlayer()) { b2DestroyBody(ch->body); } world.chars.erase(world.chars.begin() + 1, world.chars.end()); world.pl = world.chars[0].get();
    world.teleport(*world.pl, {37.4f * TILE, 24.6f * TILE}); world.pl->face = -2.4f; cam.p = cam.tgt = {33 * TILE, 23 * TILE}; cam.zoom = cam.zt = 1.9f; screen = SC_MENU; ui::resetFocus(); cs.on = false; mapOpen = false; fade = 1; ui::focusOn(profile.started ? "Continue" : "New Game");
}
void Game::startMission(int m, bool fp) {
    mission = m; freeplay = fp; menuWorld = false; cp.valid = false; cpObj = 999; WorldCfg c; c.mission = m; c.diff = profile.diff; c.freeplay = fp; c.graphicsParticles = profile.set.effects; c.trainKind = trainKind; c.trainCount = trainCount; world.load(c, profile);
    profile.started = true; saveProfile(); resSaved = false; lastHits = 0; mapOpen = mapPick = false; cam.p = cam.tgt = world.pl->p; cam.zoom = cam.zt = 1.6f; fade = 1; fadeT = 0; audio.sting = false; bossCardT = 0;
    if (fp || m >= 10 || MISSIONS[m].intro.empty()) { beginPlay(); return; }
    vector<Shot> s; if (m == 0) s = OPENING; for (auto& q : MISSIONS[m].intro) s.push_back(q); playCutscene(s, [] { game.beginPlay(); });
}
void Game::beginPlay() { world.playerInput = true; go(SC_PLAY); cam.tgt = world.pl->p; }
void Game::restart() { bool fp = freeplay; int m = mission; bool cpv = cp.valid; Checkpoint k = cp; (void)k; if (cpv && screen == SC_DEAD) { loadCheckpoint(); return; } startMission(m, fp); if (cs.on) { cs.on = false; beginPlay(); } }

// ------------------------------------------------------------------ checkpoints: taken at the start of every objective
void Game::saveCheckpoint() {
    if (freeplay || mission >= 10 || !world.pl->alive()) return; Checkpoint k; k.valid = true; k.mission = mission; k.objI = world.objI; k.pos = world.safeSpot; k.cur = world.pl->cur; k.folios = world.folioMask; k.stats = world.stats; k.isLocked = world.weaponsLocked; k.reinf = world.reinfLeft; for (int i = 0; i < 4; i++) { k.guns[i] = world.pl->gun[i]; k.locked[i] = world.lockedGuns[i]; }
    vector<int> alive; for (auto& c : world.chars) if (c->alive()) alive.push_back(c->id); int last = 0; for (auto& c : world.chars) last = std::max(last, c->id); for (int i = 2; i <= last; i++) if (std::find(alive.begin(), alive.end(), i) == alive.end()) k.dead.push_back(i); cp = k;
}
void Game::loadCheckpoint() {
    Checkpoint k = cp; WorldCfg c; c.mission = k.mission; c.diff = profile.diff; c.graphicsParticles = profile.set.effects; world.load(c, profile); static uint32_t retry = 1; rng.s += ++retry * 7717; mission = k.mission; auto& D = world.def->obj;
    auto drop = [&](int id) { for (auto it = world.chars.begin(); it != world.chars.end(); ++it) if ((*it)->id == id && !(*it)->isPlayer()) { b2DestroyBody((*it)->body); world.chars.erase(it); return; } }; for (int id : k.dead) drop(id);         // ids are assigned in load order, so they match
    for (size_t i = 0; i < k.objI; i++) { const Objective& o = D[i]; if (o.spawn) std::erase_if(world.deferred, [&](auto& d) { return d.group == o.spawn; }); if (o.type == O_KILLGROUP) { vector<int> ids; for (auto& ch : world.chars) if (ch->hostile() && ch->group == o.tag) ids.push_back(ch->id); for (int id : ids) drop(id); }
        if (o.unlock) for (auto& d : world.doors) if (d->key == o.unlock) { d->locked = false; b2RevoluteJoint_SetLimits(d->joint, -1.75f, 1.75f); }
        if (o.type == O_USE || o.type == O_DESTROY) for (auto& p : world.props) if (p->objTag == o.tag) { p->used = true; p->objTag = -p->objTag; if (o.type == O_DESTROY) { p->dead = true; b2DestroyBody(p->body); p->hasBody = false; } if (p->type == P_BREAKER) { if (k.mission == 6) { for (auto& l : world.lights) if (l.circuit == 2) l.on = true; } else world.cutCircuit(1); } } if (o.type == O_USE) for (auto& p : world.props) if (p->hasDest) p->used = true; }
    world.pl = world.chars[0].get(); world.radio.clear(); world.weaponsLocked = k.isLocked; for (int i = 0; i < 4; i++) { world.pl->gun[i] = k.guns[i]; world.pl->mods[i] = profile.mods[k.guns[i].w]; world.lockedGuns[i] = k.locked[i]; if (isGun(k.guns[i].w)) world.pl->gun[i].reserve = std::max(k.guns[i].reserve, WEAPONS[k.guns[i].w].mag * 2); } world.pl->cur = k.cur; world.stats = k.stats; world.folioMask = k.folios; world.foliosFound = __builtin_popcount(k.folios); std::erase_if(world.items, [&](auto& i) { return i.kind == IT_FOLIO && (k.folios >> i.id & 1); }); world.reinfLeft = k.reinf;
    world.rebuildNav(); world.teleport(*world.pl, world.nearestWalkable(k.pos)); world.safeSpot = world.pl->p; world.startObjective(k.objI); world.bossIntro = nullptr; cp = k; cpObj = k.objI; cam.p = world.pl->p; world.playerInput = true; menuWorld = false; go(SC_PLAY); fade = 1; fadeT = 0; mapOpen = false;
}

// ------------------------------------------------------------------ cutscenes
void Game::playCutscene(const vector<Shot>& s, void (*done)()) { cs = {}; cs.shots = s; cs.on = true; cs.done = done; world.playerInput = false; go(SC_CUTSCENE); cam.p = {s[0].x0 * TILE, s[0].y0 * TILE}; cam.zoom = s[0].zoom0; world.focusOn = false; audio.play(S_FOLIO, .4f); }
void Game::updateCutscene(float dt, const Input& in) {
    if (!cs.on) return; auto end = [&]() { cs.on = false; auto f = cs.done; if (f) f(); }; if (in.back) { end(); return; }
    Shot& s = cs.shots[cs.i]; float need = std::max(s.dur, s.text ? 1.4f + string(s.text).size() * .047f : 0.f); cs.t += dt; float u = smooth(cs.t / need); cam.p = mix(V2{s.x0, s.y0}, V2{s.x1, s.y1}, u) * TILE; cam.zoom = mix(s.zoom0, s.zoom1, u); size_t typed = size_t(cs.t * 34); if (s.who >= 0 && s.text && typed < string(s.text).size() && int(cs.t * 13) != int((cs.t - dt) * 13)) audio.play(S_BABBLE, .4f, s.who == LK_MARTA ? 1.25f : s.who == LK_ZERO ? .82f : .8f + (s.who * 37 % 10) * .06f);
    if (s.wx >= 0) { V2 g{s.wx * TILE, s.wy * TILE}; V2 d = g - world.pl->p; world.moveChar(*world.pl, len(d) > 4 ? norm(d) * 60.f : V2{0, 0}, 8, dt); }
    if (cs.t >= need || (in.skip && cs.t > .25f) || (in.click && cs.t > .25f)) { if (++cs.i >= cs.shots.size()) { end(); return; } cs.t = 0; Shot& n = cs.shots[cs.i]; if (n.who == N_NARR) audio.play(S_STAMP, .25f, .8f); }
}

// ------------------------------------------------------------------ camera
void Game::updateCamera(float dt, const Input& in) {
    if (cs.on) return; if (menuWorld) { V2 d{33 * TILE + std::sin(t * .13f) * 40, 23 * TILE + std::cos(t * .1f) * 18}; cam.p = mix(cam.p, d, damp(1, dt)); cam.zoom = 1.75f + .1f * std::sin(t * .09f); return; }
    if (cheats.freeCam && screen == SC_PLAY) { V2 d{float(IsKeyDown(KEY_RIGHT)) - IsKeyDown(KEY_LEFT), float(IsKeyDown(KEY_DOWN)) - IsKeyDown(KEY_UP)}; cam.p += d * (260 * dt); cam.zoom = mix(cam.zoom, 1.6f * cheats.zoom / cheats.fov, damp(6, dt)); return; }
    Char& p = *world.pl; V2 m = (in.mouse - V2{VW / 2.f, VH / 2.f}) / cam.zoom; float pull = p.aiming ? .42f : .17f; bool sniper = p.g().w == W_MARKSMAN && p.aiming; if (sniper) pull = .8f; V2 want = p.pos() + m * pull + p.v * .12f; float z = 1.6f * profile.set.zoom * (p.aiming && !sniper ? 1.05f : 1) * (world.combatT > 0 ? .97f : 1) * (1 + .08f * world.focusK);
    if (cheats.cineCam) { V2 c = p.pos(); int n = 1; for (auto& e : world.chars) if (e->hostile() && e->alive() && dist(e->p, p.p) < 190 && world.los(e->p, p.p)) { c += e->p; n++; } want = mix(p.pos(), c / float(n), .6f); z *= n > 1 ? 1.12f : 1.3f; }
    if (world.fin.id >= 0) { want = mix(want, world.fin.v ? mix(p.p, world.fin.v->pos(), .5f) : p.p, .7f); z *= cheats.noKillcam ? 1.05f : 1.28f; } else if (world.killcam > 0 && !cheats.noKillcam) { want = mix(want, world.killcamP, .55f); z *= 1.22f; }
    z *= cheats.zoom / cheats.fov; float r = world.fin.id >= 0 || world.killcam > 0 ? 9 : 7; cam.tgt = want; cam.p = mix(cam.p, want, damp(cheats.cineCam ? 3 : r, dt)); cam.zoom = mix(cam.zoom, z, damp(5, dt));
}

// ------------------------------------------------------------------ results
void Game::finishMission() {
    if (resSaved) return; resSaved = true; const MissionDef& d = MISSIONS[mission]; Stats& s = world.stats; int g = 1; float acc = s.shots ? s.hits / float(s.shots) : 1; if (s.time < d.par * 1.4f) g++; if (s.dmgTaken < 160) g++; if (s.finishers + s.disarms >= 6 && acc > .35f && s.dmgTaken < 90) g++; g = std::min(g, 4); resGrade = g; resPay = missionPay(mission, world.difficulty(), g) + s.finishers * 15 + s.headshots * 10;
    profile.marks = std::min(9999999, profile.marks + resPay); profile.done |= 1u << mission; profile.unlocked = std::max(profile.unlocked, std::min(10, mission + 2)); profile.folios |= (world.folioMask & 3u) << (mission * 2); profile.grade[mission] = std::max(profile.grade[mission], g); if (profile.best[mission] <= 0 || s.time < profile.best[mission]) profile.best[mission] = s.time; if (mission == 9) profile.ending = std::max(1, world.choice); saveProfile();
}

void Game::update(float dt, Input& in) {
    t += dt; ui::clock = t; fade = toward(fade, fadeT, dt * 1.6f); toastT -= dt; hitMark -= dt;
    if (in.cheatKey && rebind < 0) { cheatMenu.toggle(); in = Input{}; }
    bool wasOpen = cheatMenu.open; cheatMenu.update(in, dt); if (wasOpen || cheatMenu.open) { V2 m = in.mouse; in = Input{}; in.mouse = m; }                // nothing leaks through to the game
    audio.slow = world.focusK * (screen == SC_PLAY ? 1 : 0); audio.ear = cam.p; audio.master = profile.set.master; audio.music = profile.set.music; audio.fx = profile.set.fx; audio.rain = world.lvl.rain; audio.crowd = world.lvl.crowd && world.alert < 2 ? 1 : .15f * world.lvl.crowd; audio.traffic = world.lvl.traffic; audio.wind = world.lvl.snow + (mission == 5 || mission == 7 ? .4f : 0);
    if (menuWorld) { audio.wantTrack = 0; audio.intensity = .18f; audio.boss = false; } else if (screen == SC_CUTSCENE) { audio.wantTrack = world.lvl.music; audio.intensity = .1f; } else { bool boss = false, elite = false; for (auto& c : world.chars) if (c->alive() && c->hostile() && c->ai.mode >= AI_COMBAT) { boss |= c->boss != 0; elite |= c->type == CT_ELITE || c->type == CT_HEAVY; } float w = !world.pl->alive() ? 0 : world.alert == 2 ? (elite || boss ? .95f : .68f) : world.alert == 1 ? .36f : .12f; if (world.complete) w = .05f; audio.intensity = toward(audio.intensity, w, dt * .5f); audio.boss = boss; audio.wantTrack = world.lvl.music; }
    if (world.lvl.thunder && std::fmod(world.time, 17.f) < dt * 2 && world.time > 5) audio.play(S_THUNDER, .5f, rng.r(.85f, 1.1f));
    if (cheatMenu.open) return;
    if (menuWorld) world.update(dt, Input{}); updateCamera(dt, in);
    if (screen == SC_CUTSCENE) { world.update(dt, Input{}); updateCutscene(dt, in); return; }
    if (screen != SC_PLAY && screen != SC_DEAD) return;
    if (screen == SC_DEAD) { world.playerInput = false; world.update(dt * .6f, Input{}); return; }
    if (in.back) { if (mapOpen) { mapOpen = mapPick = false; } else { go(SC_PAUSE); audio.play(S_UIBACK); } return; }
    if (in.hit[A_MAP]) { mapOpen = !mapOpen; mapPick = false; audio.play(S_FOLIO, .4f); } mapK = toward(mapK, mapOpen ? 1 : 0, dt * 6);
    if (mapPick) return;                                                               // choosing a teleport target pauses the action
    Input pass = in; if (mapOpen) { bool k[4] = {in.down[A_UP], in.down[A_DOWN], in.down[A_LEFT], in.down[A_RIGHT]}; pass = Input{}; pass.mouse = in.mouse; for (int i = 0; i < 4; i++) pass.down[A_UP + i] = k[i]; }
    world.playerInput = true; world.aimAt = cam.toWorld(in.mouse); world.update(dt, pass);
    if (world.stats.hits > lastHits) { hitMark = .12f; lastHits = world.stats.hits; }
    lowHp = mix(lowHp, world.pl->alive() ? sat(1 - world.pl->hp / (world.pl->maxHp * .4f)) : 0, damp(4, dt)); if (lowHp > .3f && std::fmod(t, .95f) < dt) audio.play(S_HEART, lowHp * .7f);
    if (world.objI != cpObj && !world.complete && world.pl->up() && world.objI < world.def->obj.size()) { cpObj = world.objI; saveCheckpoint(); }
    // boss introduction: once, the moment the fight starts
    Char* bi = world.bossIntro; world.bossIntro = nullptr; if (!bi) for (auto& c : world.chars) if (c->boss && c->alive() && !c->intro && c->ai.mode == AI_COMBAT && c->ai.sees) bi = c.get();
    if (bi && !bi->intro && bi->alive() && world.fin.id < 0) { bi->intro = true; bossCard = bi->name; bossCardT = 3; audio.play(S_STING, .7f, .7f); for (auto& c : world.chars) if (c->boss && c->group == bi->group) c->intro = true; if (mission < 10 && !freeplay) { V2 b = bi->p / TILE, p = world.pl->p / TILE; Shot a{p.x, p.y, b.x, b.y, 1.4f, 2.1f, 2.6f, bi->look, nullptr}; playCutscene({a}, [] { game.beginPlay(); }); cs.boss = true; return; } }
    bossCardT -= dt;
    if (world.complete && world.endT > 1.4f) { finishMission(); if (mission == 9) { playCutscene(world.choice == 2 ? ENDING_BURN : ENDING_SIGN, [] { game.go(SC_RESULTS); }); } else if (!MISSIONS[mission].outro.empty()) playCutscene(MISSIONS[mission].outro, [] { game.go(SC_RESULTS); }); else go(SC_RESULTS); return; }
    if (world.failed && world.endT > 1.5f) { if (mission == M_SURVIVAL) { int d = profile.diff; newScore = world.stats.score > profile.hiScore[d]; newWave = world.wave > profile.hiWave[d]; profile.hiScore[d] = std::max(profile.hiScore[d], world.stats.score); profile.hiWave[d] = std::max(profile.hiWave[d], world.wave); profile.marks = std::min(9999999, profile.marks + world.stats.score / 25); saveProfile(); } go(SC_DEAD); }
}
