// cheat_menu.cpp - "CONTRACT: ZERO // SYSTEM OVERRIDE". One table drives the menu, persistence, presets, reset-all and the test bot.
#include "cheats.hpp"
#include "audio.hpp"
#include "game.hpp"
#include "ui.hpp"
#include <map>
#include <sstream>

Cheats cheats; CheatMenu cheatMenu;
static const char* TABS[] = {"PLAYER", "WEAPON", "ENEMY", "WORLD", "VISUAL", "PROGRESS", "PRESETS", "DIAG"};
enum { T_PLAYER, T_WEAPON, T_ENEMY, T_WORLD, T_VISUAL, T_PROG, T_PRESET, T_DIAG, T_N };
static float spawnW = W_RIFLE, spawnB = 0, marksSet = 5000, slot = 0;
static const char* WNAMES[W_COUNT]; static const char* BNAMES[] = {"Cass Vantry", "Aurel Lind", "Ives Lind", "Bram Holloway", "Mother Anvil", "The Teller", "Juno Falk", "Corrigan Ashe", "The Proxy"};
static const char* DNAMES[] = {"Mission", "Easy", "Normal", "Hard", "Elite"}; static float diffPick = 0; static const char* SNAMES[] = {"Slot 1", "Slot 2", "Slot 3", "Slot 4"};
static const WId BOSSW[] = {W_SMG2, W_REVOLVER, W_SWORD, W_AUTOSG, W_HAMMER, W_PISTOL45, W_MARKSMAN, W_SWORD, W_PISTOL45};
static bool live() { return world.pl && (game.screen == SC_PLAY || game.screen == SC_PAUSE); }
static void note(const string& s) { cheatMenu.note = s; cheatMenu.noteT = 2.4f; }
static bool need() { if (live()) return true; note("NO ACTIVE MISSION"); return false; }
static V2 ahead(float d) { return world.nearestWalkable(world.pl->p + rot(dirOf(world.pl->face), rng.r(-.6f, .6f)) * d); }
static void spawnFoe(CharType t, WId w, BossId b = BOSS_NONE) { if (!need()) return; Char* e = world.spawn(t, ahead(90), world.pl->face + PI, w, b); e->ai.mode = AI_COMBAT; e->ai.aware = 1; e->ai.react = 1; e->ai.lastPos = world.pl->p; note("SPAWNED " + (b ? e->name : string(t == CT_ELITE ? "ELITE" : t == CT_GUARD ? "ARMED GUARD" : "ENEMY"))); }
static void killIn(float r) { if (!need()) return; int n = 0; for (size_t i = 0; i < world.chars.size(); i++) { Char& c = *world.chars[i]; if (c.hostile() && c.alive() && dist(c.pos(), world.pl->p) < r) { world.kill(c, norm(c.pos() - world.pl->p), world.pl, DM_BLAST); n++; } } note(fmt("ELIMINATED %d", n)); }
static void tp(V2 p) { if (!need()) return; world.teleport(*world.pl, world.nearestWalkable(p)); if (world.pl->alive()) world.setState(*world.pl, CS_STAND); game.cam.p = world.pl->p; note("RELOCATED"); }

const vector<CheatEntry>& cheatTable() {
    static vector<CheatEntry> v; if (!v.empty()) return v;
    for (int i = 0; i < W_COUNT; i++) WNAMES[i] = WEAPONS[i].name;
    Cheats& c = cheats;
    auto T = [&](int t, const char* k, const char* l, bool& b) { v.push_back({t, k, l, CK_TOGGLE, &b}); };
    auto S = [&](int t, const char* k, const char* l, float& f, float lo, float hi, float def, float st) { v.push_back({t, k, l, CK_SLIDER, nullptr, &f, lo, hi, def, st}); };
    auto B = [&](int t, const char* l, void (*fn)(), bool conf = false) { v.push_back({t, "", l, CK_BUTTON}); v.back().act = fn; v.back().confirm = conf; };
    auto P = [&](int t, const char* l, float& f, const char* const* n, int cnt, void (*fn)()) { v.push_back({t, "", l, CK_PICK, nullptr, &f, 0, float(cnt - 1), 0, 1}); v.back().names = n; v.back().nameCount = cnt; v.back().act = fn; };
    // 13.2 player
    T(T_PLAYER, "god", "God mode", c.god); T(T_PLAYER, "infHealth", "Infinite health", c.infHealth); T(T_PLAYER, "infAmmo", "Infinite ammunition", c.infAmmo); T(T_PLAYER, "noReload", "No reload", c.noReload); T(T_PLAYER, "infStamina", "Infinite stamina", c.infStamina); T(T_PLAYER, "infFocus", "Unlimited focus energy", c.infFocus);
    T(T_PLAYER, "oneHit", "One-hit kills", c.oneHit); T(T_PLAYER, "fastMove", "Increased movement speed", c.fastMove); T(T_PLAYER, "fastAttack", "Increased attack speed", c.fastAttack); T(T_PLAYER, "moreDmg", "Increased damage", c.moreDmg); T(T_PLAYER, "noRecoil", "No weapon recoil", c.noRecoil); T(T_PLAYER, "perfectAcc", "Perfect accuracy", c.perfectAcc);
    T(T_PLAYER, "invisible", "Invisible to enemies", c.invisible); T(T_PLAYER, "noDetect", "Disable enemy detection", c.noDetect); T(T_PLAYER, "noRagdoll", "Disable player ragdoll", c.noRagdoll); T(T_PLAYER, "superJump", "Super jump (roll key)", c.superJump); T(T_PLAYER, "slowMove", "Slow-motion movement", c.slowMove);
    B(T_PLAYER, "Restore health and stamina", [] { if (!need()) return; Char& p = *world.pl; if (p.alive()) { p.hp = p.maxHp; p.stam = p.maxStam; world.focus = world.focusMax; note("RESTORED"); } });
    B(T_PLAYER, "Revive player", [] { if (!world.pl) return; Char& p = *world.pl; if (p.alive()) { note("STILL ALIVE"); return; } p.hp = p.maxHp; p.st = CS_DOWN; world.failed = false; world.endT = 0; if (p.settled) { p.settled = false; b2Body_Enable(p.body); } world.recover(p); if (p.st != CS_GETUP) world.setState(p, CS_STAND); world.teleport(p, world.nearestWalkable(p.p)); world.setState(p, CS_STAND); p.vis = 0; if (game.screen == SC_DEAD) game.go(SC_PLAY); note("REVIVED"); });
    // 13.3 weapon
    B(T_WEAPON, "Unlock every weapon", [] { unlockAllWeapons(); note("ALL WEAPONS UNLOCKED"); });
    P(T_WEAPON, "Spawn weapon", spawnW, WNAMES, W_COUNT, [] { if (!need()) return; WId w = WId(int(spawnW)); if (w == W_FISTS) return; Item i{IT_WEAPON, world.pl->p + dirOf(world.pl->face) * 14.f}; i.w = w; i.ammo = isThrow(w) ? 4 : WEAPONS[w].mag; i.reserve = WEAPONS[w].reserve; world.items.push_back(i); note(string("SPAWNED ") + WEAPONS[w].name); });
    P(T_WEAPON, "Switch to weapon now", spawnW, WNAMES, W_COUNT, [] { if (!need()) return; WId w = WId(int(spawnW)); if (w == W_FISTS) return; world.giveWeapon(*world.pl, w, isThrow(w) ? 6 : WEAPONS[w].mag, WEAPONS[w].reserve, false); note(string("EQUIPPED ") + WEAPONS[w].name); });
    B(T_WEAPON, "Give maximum ammunition", [] { if (!need()) return; for (int s = 0; s < 4; s++) { Gun& g = world.pl->gun[s]; if (isGun(g.w)) { g.mag = weaponStats(g.w, world.pl->mods[s]).mag; g.reserve = WEAPONS[g.w].reserve; } else if (isThrow(g.w)) g.mag = 9; } note("FULL LOAD"); });
    T(T_WEAPON, "explosive", "Explosive bullets", c.explosive); T(T_WEAPON, "incendiary", "Incendiary bullets", c.incendiary); T(T_WEAPON, "ricochet", "Ricochet bullets", c.ricochet); T(T_WEAPON, "infMags", "Infinite magazines", c.infMags); T(T_WEAPON, "maxDmg", "Maximum weapon damage", c.maxDmg);
    B(T_WEAPON, "Spawn throwable items", [] { if (!need()) return; int k = 0; for (WId w : {W_TKNIFE, W_GRENADE, W_FLASH, W_BOTTLE}) { Item i{IT_WEAPON, world.pl->p + dirOf(world.pl->face + (k++ - 1.5f) * .6f) * 18.f}; i.w = w; i.ammo = 3; world.items.push_back(i); } note("THROWABLES SPAWNED"); });
    B(T_WEAPON, "Unlock every attachment", [] { unlockAllAttach(); if (world.pl) for (int s = 0; s < 4; s++) if (isGun(world.pl->gun[s].w)) world.pl->mods[s].attach = AT_ALL; note("ALL ATTACHMENTS FITTED"); });
    // 13.4 enemy
    B(T_ENEMY, "Kill all enemies", [] { killIn(1e9f); }); B(T_ENEMY, "Eliminate nearby enemies", [] { killIn(150); });
    T(T_ENEMY, "freezeEnemies", "Freeze all enemies", c.freezeEnemies); T(T_ENEMY, "ignorePlayer", "Enemies ignore player", c.ignorePlayer); T(T_ENEMY, "infight", "Enemies attack each other", c.infight); T(T_ENEMY, "aiOff", "Disable enemy AI", c.aiOff); T(T_ENEMY, "noReinf", "Disable reinforcements", c.noReinf);
    B(T_ENEMY, "Spawn enemy", [] { spawnFoe(CT_THUG, pick<WId>({W_PISTOL, W_PIPE, W_SMG, W_PUMP}, rng.i(4))); }); B(T_ENEMY, "Spawn elite enemy", [] { spawnFoe(CT_ELITE, pick<WId>({W_PISTOL45, W_SMG2, W_SWORD}, rng.i(3))); }); B(T_ENEMY, "Spawn armed guard", [] { spawnFoe(CT_GUARD, pick<WId>({W_PISTOL, W_SMG, W_PUMP}, rng.i(3))); });
    P(T_ENEMY, "Spawn boss", spawnB, BNAMES, 9, [] { spawnFoe(CT_BOSS, BOSSW[int(spawnB)], BossId(int(spawnB) + 1)); });
    S(T_ENEMY, "aggression", "Enemy aggression", c.aggression, .1f, 3, 1, .1f); S(T_ENEMY, "accuracy", "Enemy accuracy", c.accuracy, .1f, 3, 1, .1f); S(T_ENEMY, "enemyHealth", "Enemy health", c.enemyHealth, .1f, 5, 1, .1f); S(T_ENEMY, "reaction", "Enemy reaction speed", c.reaction, .1f, 3, 1, .1f);
    // 13.5 world
    B(T_WORLD, "Teleport to mission start", [] { if (need()) tp(world.lvl.spawn); });
    B(T_WORLD, "Teleport to mission end", [] { if (!need()) return; V2 q = world.lvl.spawn; for (auto& o : world.def->obj) { if (o.type == O_REACH) q = {o.x * TILE, o.y * TILE}; else if (o.type == O_USE || o.type == O_CHOICE) for (auto& p : world.props) if (std::abs(p->objTag) == o.tag) q = p->p; } tp(q); });
    B(T_WORLD, "Teleport to safehouse", [] { game.startMission(M_SAFEHOUSE); cheatMenu.toggle(); });
    B(T_WORLD, "Teleport to map location...", [] { if (!need()) return; game.go(SC_PLAY); game.mapOpen = true; game.mapPick = true; cheatMenu.toggle(); });
    B(T_WORLD, "Skip current mission", [] { if (!need()) return; if (world.cfg.mission >= 10) { note("NOT A CAMPAIGN MISSION"); return; } profile.unlocked = std::max(profile.unlocked, std::min(10, world.cfg.mission + 2)); int m = world.cfg.mission; saveProfile(); game.startMission(m < 9 ? m + 1 : M_SAFEHOUSE); cheatMenu.toggle(); });
    B(T_WORLD, "Restart current mission", [] { if (!world.pl) return; game.restart(); cheatMenu.toggle(); }, true);
    B(T_WORLD, "Complete current mission", [] { if (!need()) return; if (world.cfg.mission >= 10 || world.cfg.freeplay) { note("NOTHING TO COMPLETE"); return; } if (!world.pl->alive()) { note("REVIVE FIRST"); return; } if (world.cfg.mission == 9 && !world.choice) world.choice = 1; world.objI = world.def->obj.size(); world.complete = true; world.endT = 0; note("MISSION COMPLETE"); });
    T(T_WORLD, "noTimers", "Disable mission timers", c.noTimers); T(T_WORLD, "noRestrict", "Disable mission restrictions", c.noRestrict); T(T_WORLD, "unlTakedowns", "Unlimited takedowns", c.unlTakedowns); T(T_WORLD, "unlFinishers", "Unlimited finishers", c.unlFinishers); T(T_WORLD, "unlEnv", "Unlimited environment use", c.unlEnv); T(T_WORLD, "noFall", "Disable fall damage", c.noFall); T(T_WORLD, "noCollide", "Disable collision damage", c.noCollide); T(T_WORLD, "freezeWorld", "Freeze the world", c.freezeWorld);
    S(T_WORLD, "timeScale", "Global time scale", c.timeScale, .1f, 3, 1, .1f);
    // 13.6 visual
    T(T_VISUAL, "cineCam", "Cinematic camera", c.cineCam); T(T_VISUAL, "freeCam", "Free camera (arrow keys)", c.freeCam); S(T_VISUAL, "zoom", "Camera zoom", c.zoom, .4f, 2.5f, 1, .1f); S(T_VISUAL, "shake", "Camera shake", c.shake, 0, 3, 1, .1f); S(T_VISUAL, "fov", "Field of view", c.fov, .6f, 1.8f, 1, .1f);
    T(T_VISUAL, "permaSlow", "Permanent slow motion", c.permaSlow); S(T_VISUAL, "slowInt", "Slow-motion intensity", c.slowInt, .05f, .8f, .25f, .05f); T(T_VISUAL, "noHitstop", "Disable hit-stop", c.noHitstop); T(T_VISUAL, "dmgNumbers", "Damage numbers", c.dmgNumbers); T(T_VISUAL, "hpBars", "Enemy health bars", c.hpBars); T(T_VISUAL, "noWeaponFx", "Disable weapon effects", c.noWeaponFx); T(T_VISUAL, "noBlood", "Disable blood and impacts", c.noBlood); T(T_VISUAL, "noKillcam", "Disable kill camera", c.noKillcam);
    // 13.7 progression
    B(T_PROG, "Unlock all missions", [] { unlockAllMissions(); note("ALL MISSIONS UNLOCKED"); }); B(T_PROG, "Unlock all weapons", [] { unlockAllWeapons(); note("ALL WEAPONS UNLOCKED"); }); B(T_PROG, "Unlock all outfits", [] { unlockAllOutfits(); note("ALL OUTFITS UNLOCKED"); }); B(T_PROG, "Max out upgrades", [] { maxUpgrades(); note("UPGRADES MAXED"); }); B(T_PROG, "Max out currency", [] { profile.marks = 9999999; note("MARKS MAXED"); });
    S(T_PROG, "", "Custom currency amount", marksSet, 0, 100000, 5000, 500); B(T_PROG, "Set currency to amount above", [] { profile.marks = int(marksSet); note(fmt("MARKS = %d", profile.marks)); }); B(T_PROG, "Unlock all collectibles", [] { profile.folios = 0xFFFFF; note("ALL FOLIOS FOUND"); }); T(T_PROG, "revealMap", "Reveal all mission locations", c.revealMap);
    B(T_PROG, "Reset mission progress", [] { profile.done = 0; profile.unlocked = 1; for (int i = 0; i < 10; i++) profile.best[i] = 0, profile.grade[i] = 0; saveProfile(); note("MISSION PROGRESS RESET"); }, true); B(T_PROG, "Reset player progression", [] { resetProgress(true); note("PROGRESSION RESET"); }, true);
    // 13.8 presets and custom values
    P(T_PRESET, "Preset slot", slot, SNAMES, 4, nullptr); B(T_PRESET, "Save preset to slot", [] { profile.preset[int(slot)] = cheatsSerialize(); saveProfile(); note(fmt("SAVED SLOT %d", int(slot) + 1)); }); B(T_PRESET, "Load preset from slot", [] { auto& p = profile.preset[int(slot)]; if (p.empty()) { note("SLOT IS EMPTY"); return; } cheatsReset(); cheatsDeserialize(p); note(fmt("LOADED SLOT %d", int(slot) + 1)); });
    B(T_PRESET, "Reset all cheats", [] { cheatsReset(); note("ALL CHEATS RESET"); }); B(T_PRESET, "Enable all cheats", [] { cheatsAll(true); note("EVERYTHING ON"); }, true); B(T_PRESET, "Disable all cheats", [] { cheatsAll(false); note("EVERYTHING OFF"); });
    T(T_PRESET, "", "Keep cheats between sessions", profile.cheatPersist);
    S(T_PRESET, "health", "Player health", c.health, 10, 1000, 100, 10); S(T_PRESET, "damage", "Damage multiplier", c.damage, .1f, 10, 1, .1f); S(T_PRESET, "move", "Movement speed", c.move, .3f, 3, 1, .1f); P(T_PRESET, "Enemy difficulty", diffPick, DNAMES, 5, nullptr); S(T_PRESET, "timeScale", "Game speed", c.timeScale, .1f, 3, 1, .1f);
    return v;
}
static bool counts(const CheatEntry& e) { return e.key[0] != 0; }
static bool active(const CheatEntry& e) { if (!counts(e)) return false; return e.kind == CK_TOGGLE ? *e.b : e.kind == CK_SLIDER ? std::fabs(*e.f - e.def) > .001f : false; }
int cheatsActiveCount() { int n = cheats.enemyDiff >= 0; bool ts = false; for (auto& e : cheatTable()) if (active(e)) { if (e.f == &cheats.timeScale) { if (ts) continue; ts = true; } n++; } return n; }
bool cheatsActive() { return cheatsActiveCount() > 0; }
void cheatsReset() { cheats = Cheats{}; diffPick = 0; if (world.pl && world.pl->alive()) { float m = 100 + profile.up[UP_HEALTH] * 20.f; world.pl->maxHp = m; world.pl->hp = std::min(world.pl->hp, m); } }
void cheatsAll(bool on) {
    // "all on" skips switches that would leave the game unplayable or cancel another cheat
    for (auto& e : cheatTable()) if (e.kind == CK_TOGGLE && counts(e)) { string k = e.key; bool skip = on && (k == "freezeWorld" || k == "freeCam" || k == "slowMove" || k == "permaSlow" || k == "freezeEnemies" || k == "aiOff" || k == "infight" || k.rfind("no", 0) == 0); if (skip && k != "noReload" && k != "noRecoil" && k != "noDetect" && k != "noRagdoll" && k != "noReinf" && k != "noTimers" && k != "noRestrict" && k != "noFall" && k != "noCollide") continue; *e.b = on; }
    if (!on) cheatsReset();
}
string cheatsSerialize() { std::ostringstream o; for (auto& e : cheatTable()) if (active(e)) o << e.key << ":" << (e.kind == CK_TOGGLE ? 1.f : *e.f) << ";"; if (cheats.enemyDiff >= 0) o << "enemyDiff:" << cheats.enemyDiff << ";"; return o.str(); }
void cheatsDeserialize(const string& s) {
    std::istringstream i(s); for (string t; std::getline(i, t, ';');) { size_t c = t.find(':'); if (c == string::npos) continue; string k = t.substr(0, c); float v = float(atof(t.c_str() + c + 1)); if (!std::isfinite(v)) continue; if (k == "enemyDiff") { cheats.enemyDiff = clampf(v, -1, 3); diffPick = cheats.enemyDiff + 1; continue; } for (auto& e : cheatTable()) if (counts(e) && k == e.key) { if (e.kind == CK_TOGGLE) *e.b = v != 0; else *e.f = clampf(v, e.lo, e.hi); } }
}

void CheatMenu::toggle() { if (cool > 0) return; open = !open; locked = open; code.clear(); wrongT = 0; padSel = 4; cool = .15f; confirmAct = nullptr; confirmMsg.clear(); audio.play(open ? S_GLITCH : S_UIBACK, .7f, open ? 1 : .8f); if (!open) saveProfile(); }

// ------------------------------------------------------------------ access keypad, shown every time the menu is called
static constexpr int PAD_CLEAR = 9, PAD_ZERO = 10, PAD_BACK = 11;                 // cells 0..8 are digits 1..9
static Rectangle padCell(int i) { return {265.f + (i % 3) * 38, 146.f + (i / 3) * 30, 34, 26}; }
static uint32_t codeHash(const string& s) { uint32_t h = 2166136261u; for (char c : "cz-override:" + s) h = (h ^ uint8_t(c)) * 16777619u; return h; }
static constexpr uint32_t CODE_HASH = 3078765822u;       // the digits are not spelled out here; a four-digit code deters, it does not secure
bool CheatMenu::matches(const string& s) { return codeHash(s) == CODE_HASH; }
void CheatMenu::press(int c) {
    if (wrongT > 0) return; if (c == PAD_CLEAR) code.clear(); else if (c == PAD_BACK) { if (!code.empty()) code.pop_back(); } else if (code.size() < 4) code += c == PAD_ZERO ? '0' : char('1' + c);
    audio.play(S_UIOK, .5f, 1.1f + .04f * c); if (code.size() < 4) return;
    if (matches(code)) { locked = false; code.clear(); k = .3f; audio.play(S_GLITCH, .8f); } else { wrongT = .7f; audio.play(S_DRY); audio.play(S_UIBACK, 1, .6f); }
}
void CheatMenu::updatePad(const Input& in, float dt) {
    if (wrongT > 0) { wrongT -= dt; if (wrongT <= 0) code.clear(); } if (in.back) { toggle(); return; }
    static V2 lm{}; for (int i = 0; i < 12; i++) if (CheckCollisionPointRec(in.mouse, padCell(i))) { if (len(in.mouse - lm) > .5f || in.click) padSel = i; if (in.click) { press(i); lm = in.mouse; return; } } lm = in.mouse;
    if (in.left) padSel = padSel / 3 * 3 + (padSel % 3 + 2) % 3; if (in.right) padSel = padSel / 3 * 3 + (padSel % 3 + 1) % 3; if (in.up) padSel = (padSel + 9) % 12; if (in.dn) padSel = (padSel + 3) % 12;
    for (char c : in.typed) if (c >= '0' && c <= '9' && locked) { padSel = c == '0' ? PAD_ZERO : c - '1'; press(padSel); } if (locked && in.bksp) press(PAD_BACK); else if (locked && in.ok) press(padSel);
}
void CheatMenu::drawPad() {
    using namespace ui; float e = smooth(k), sh = wrongT > 0 ? std::sin(wrongT * 60) * 4 * wrongT : 0, x = 250 + sh, h = 204 * e, y = 76 + (204 - h) / 2; rect(0, 0, VW, VH, Color{0, 0, 0, uint8_t(150 * e)}); rect(x, y, 140, h, rgb(0x121114)); frame(x, y, 140, h, wrongT > 0 ? C_RED : alpha(C_RED, .7f)); if (e < .95f) return;
    textC(x + 70, 86, wrongT > 0 ? "ACCESS DENIED" : "ENTER CODE", wrongT > 0 ? C_RED : C_DIM); for (int i = 0; i < 4; i++) { float cx = x + 22 + i * 26; bool on = i < int(code.size()); rect(cx, 104, 18, 24, rgb(0x1e1b20)); rect(cx, 127, 18, 1, on ? C_AMBER : C_LINE); if (on) rect(cx + 6, 113, 6, 6, wrongT > 0 ? C_RED : C_AMBER); }
    static const char* N[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "CLR", "0", "DEL"}; for (int i = 0; i < 12; i++) { Rectangle r = padCell(i); r.x += sh; bool f = i == padSel; rect(r.x, r.y, r.width, r.height, f ? rgb(0x5a181a) : rgb(0x242126)); rect(r.x, r.y, r.width, 1, f ? C_RED : rgb(0x3a353c)); float s = i < 9 || i == PAD_ZERO ? 2 : 1; textC(r.x + r.width / 2 + (s > 1), r.y + (s > 1 ? 6 : 9), N[i], f ? C_BONE : rgb(0xb8aea2), s); } textC(x + 70, 266, "ESC CLOSE", C_DIM);
}

static constexpr float X0 = 60, Y0 = 26, W0 = 520, H0 = 308, LY = 78, RH = 13; static constexpr int VIS = 17;
void CheatMenu::update(const Input& in, float dt) {
    cool = std::max(0.f, cool - dt); noteT -= dt; k = toward(k, open ? 1 : 0, dt * 5); if (!open) return; if (locked) { updatePad(in, dt); return; }
    auto rows = [&]() { vector<const CheatEntry*> r; for (auto& e : cheatTable()) if (e.tab == tab) r.push_back(&e); return r; };
    if (confirmAct) { if (in.left || in.right || in.up || in.dn || in.tab) confirmSel ^= 1; bool yes = in.click && CheckCollisionPointRec(in.mouse, {230, 190, 80, 16}), no = in.click && CheckCollisionPointRec(in.mouse, {330, 190, 80, 16}); if (in.ok) (confirmSel == 0 ? yes : no) = true; if (yes) { auto f = confirmAct; confirmAct = nullptr; audio.play(S_STAMP); f(); } else if (no || in.back) { confirmAct = nullptr; audio.play(S_UIBACK); } return; }
    if (in.back) { toggle(); return; }
    int pt = tab; if (in.tab || in.pgdn) tab = (tab + 1) % T_N; if (in.pgup) tab = (tab + T_N - 1) % T_N; for (int i = 0; i < T_N; i++) if (in.click && CheckCollisionPointRec(in.mouse, {X0 + 8 + i * 63, Y0 + 26, 62, 14})) tab = i; if (tab != pt) { sel = 0; scroll = 0; audio.play(S_UIMOVE); return; }
    auto r = rows(); if (r.empty()) return; int n = int(r.size()); int ps = sel; if (in.dn) sel = (sel + 1) % n; if (in.up) sel = (sel + n - 1) % n; if (in.wheel != 0) scroll = clampf(scroll - in.wheel * 2, 0, std::max(0, n - VIS));
    if (in.dn || in.up) { if (sel < scroll) scroll = float(sel); if (sel >= scroll + VIS) scroll = float(sel - VIS + 1); } int hov = -1; for (int i = 0; i < VIS && i + int(scroll) < n; i++) if (CheckCollisionPointRec(in.mouse, {X0 + 8, LY + i * RH, W0 - 16, RH})) hov = i + int(scroll); static V2 lm{}; if (hov >= 0 && (len(in.mouse - lm) > .5f || in.click || in.hold)) sel = hov; lm = in.mouse; if (ps != sel) audio.play(S_UIMOVE, .3f);
    const CheatEntry& e = *r[size_t(sel)]; bool go = in.ok || (in.click && hov == sel); float bx = X0 + W0 - 150, bw = 90;
    if (e.kind == CK_TOGGLE) { if (go || in.left || in.right) { *e.b = !*e.b; audio.play(S_UIOK, .7f, *e.b ? 1.2f : .85f); } }
    else if (e.kind == CK_SLIDER) { float o = *e.f; if (in.left) *e.f -= e.step; if (in.right) *e.f += e.step; if (in.hold && hov == sel && in.mouse.x > bx - 4 && in.mouse.x < bx + bw + 4) *e.f = e.lo + std::round((in.mouse.x - bx) / bw * (e.hi - e.lo) / e.step) * e.step; if (in.ok) *e.f = e.def; *e.f = clampf(*e.f, e.lo, e.hi); if (o != *e.f) { audio.play(S_UIMOVE, .4f); if (e.f == &cheats.health && world.pl) { world.pl->maxHp = cheats.health; world.pl->hp = cheats.health; } } }
    else if (e.kind == CK_PICK) { int nn = e.nameCount; bool arrowL = in.click && hov == sel && in.mouse.x > X0 + W0 - 190 && in.mouse.x < X0 + W0 - 175, arrowR = in.click && hov == sel && in.mouse.x > X0 + W0 - 24; if (in.left || arrowL) *e.f = float((int(*e.f) + nn - 1) % nn); else if (in.right || arrowR || (go && !e.act)) *e.f = float((int(*e.f) + 1) % nn); else if (go && e.act) { audio.play(S_UIOK); e.act(); } if (e.f == &diffPick) cheats.enemyDiff = diffPick - 1; }
    else if (go) { if (e.confirm) { confirmAct = e.act; confirmMsg = e.label; confirmSel = 1; audio.play(S_GLITCH, .5f); } else { audio.play(S_UIOK); e.act(); } }
}
void drawDiagnostics(float x, float y, float w);      // developer_tools.cpp
void CheatMenu::draw() {
    if (k <= 0) return; if (locked) { drawPad(); return; } using namespace ui; float e = smooth(k), t = ui::clock; float h = H0 * e, y = Y0 + (H0 - h) / 2; Color bg{18, 17, 20, uint8_t(238 * e)};
    rect(0, 0, VW, VH, Color{0, 0, 0, uint8_t(150 * e)}); rect(X0, y, W0, h, bg); frame(X0, y, W0, h, alpha(C_RED, .75f * e));
    if (e < .98f) { for (int i = 0; i < 14; i++) rect(X0 + rng.r(-20, 20), y + rng.f() * h, W0 * rng.f(), rng.r(1, 5), Color{214, 48, 44, uint8_t(rng.r(20, 110))}); return; }
    for (int i = 0; i < int(H0); i += 3) rect(X0 + 1, Y0 + i, W0 - 2, 1, Color{0, 0, 0, 34}); rect(X0 + 1, Y0 + std::fmod(t * 60, H0 - 2), W0 - 2, 2, Color{232, 158, 58, 14});
    bool gl = std::fmod(t, 4.7f) < .09f; float gx = gl ? rng.r(-3, 3) : 0; if (gl) text(X0 + 10 + gx + 2, Y0 + 9, "CONTRACT: ZERO // SYSTEM OVERRIDE", alpha(C_BLUE, .7f)); text(X0 + 10 + gx, Y0 + 9, "CONTRACT: ZERO // SYSTEM OVERRIDE", C_RED); if (std::fmod(t, 1.f) < .6f) rect(X0 + 212, Y0 + 9, 5, 7, C_RED); int n = cheatsActiveCount(); textR(X0 + W0 - 10, Y0 + 9, n ? fmt("%d ACTIVE", n) : "NONE ACTIVE", n ? C_AMBER : C_DIM);
    for (int i = 0; i < T_N; i++) { float x = X0 + 8 + i * 63; bool s = i == tab; if (s) rect(x, Y0 + 26, 62, 14, rgb(0x3a1416)); textC(x + 31, Y0 + 29, TABS[i], s ? C_AMBER : C_DIM); rect(x, Y0 + 40, 62, 1, s ? C_RED : C_LINE); }
    if (tab == T_DIAG) { drawDiagnostics(X0 + 14, LY, W0 - 28); textC(VW / 2.f, Y0 + H0 - 12, "TAB / PGUP / PGDN SECTION     ` CLOSE", C_DIM); return; }
    vector<const CheatEntry*> r; for (auto& c : cheatTable()) if (c.tab == tab) r.push_back(&c); int s0 = int(scroll), nn = int(r.size());
    for (int i = 0; i < VIS && i + s0 < nn; i++) {
        const CheatEntry& c = *r[size_t(i + s0)]; float yy = LY + i * RH; bool f = i + s0 == sel, on = active(c); if (f) { rect(X0 + 8, yy, W0 - 16, RH - 1, Color{120, 24, 26, 90}); rect(X0 + 8, yy, 2, RH - 1, C_RED); }
        text(X0 + 14, yy + 2, on ? "*" : c.kind == CK_BUTTON ? ">" : "-", on ? C_AMBER : C_DIM); text(X0 + 26, yy + 2, c.label, on ? C_AMBER : f ? C_BONE : rgb(0xa89e94)); float rx = X0 + W0 - 14;
        if (c.kind == CK_TOGGLE) { textR(rx, yy + 2, *c.b ? "[ ON ]" : "[ OFF ]", *c.b ? C_AMBER : C_DIM); } else if (c.kind == CK_SLIDER) { float bx = X0 + W0 - 150, u = (*c.f - c.lo) / (c.hi - c.lo); rect(bx, yy + 5, 90, 2, C_LINE); rect(bx, yy + 5, 90 * u, 2, on ? C_AMBER : C_RED); rect(bx + 90 * u - 1, yy + 2, 3, 8, C_BONE); textR(rx, yy + 2, c.hi > 50 ? fmt("%.0f", *c.f) : fmt("x%.2f", *c.f), on ? C_AMBER : C_DIM); } else if (c.kind == CK_PICK) { text(X0 + W0 - 186, yy + 2, "<", C_RED); textC(X0 + W0 - 102, yy + 2, c.names[std::clamp(int(*c.f), 0, c.nameCount - 1)], C_BONE); textR(rx, yy + 2, ">", C_RED); } else textR(rx, yy + 2, c.confirm ? "[ CONFIRM ]" : "[ EXECUTE ]", f ? C_AMBER : C_DIM);
    }
    if (nn > VIS) { float th = VIS * RH, bh = th * VIS / nn; rect(X0 + W0 - 5, LY, 2, th, C_LINE); rect(X0 + W0 - 5, LY + (th - bh) * scroll / float(nn - VIS), 2, bh, C_RED); }
    if (noteT > 0) text(X0 + 10, Y0 + H0 - 12, "> " + note, alpha(C_AMBER, noteT)); else textC(VW / 2.f, Y0 + H0 - 12, "ARROWS / MOUSE   ENTER SELECT   TAB SECTION   ` CLOSE", C_DIM);
    if (confirmAct) { rect(200, 140, 240, 78, rgb(0x141216)); frame(200, 140, 240, 78, C_RED); textC(320, 150, "CONFIRM", C_RED); textC(320, 166, confirmMsg + "?", C_BONE); for (int i = 0; i < 2; i++) { float x = i ? 330 : 230; rect(x, 190, 80, 16, confirmSel == i ? rgb(0x6a1a1c) : rgb(0x262228)); textC(x + 40, 194, i ? "CANCEL" : "PROCEED", confirmSel == i ? C_BONE : C_DIM); } }
}
