// cheats.hpp - live cheat state read directly by the gameplay systems, and the override menu's interface.
#pragma once
#include "core.hpp"

struct Cheats {
    // player
    bool god = false, infHealth = false, infAmmo = false, noReload = false, infStamina = false, infFocus = false, oneHit = false, fastMove = false, fastAttack = false, moreDmg = false, noRecoil = false, perfectAcc = false,
        invisible = false, noDetect = false, noRagdoll = false, superJump = false, slowMove = false;
    // weapon
    bool explosive = false, incendiary = false, ricochet = false, infMags = false, maxDmg = false;
    // enemy
    bool freezeEnemies = false, ignorePlayer = false, infight = false, aiOff = false, noReinf = false;
    float aggression = 1, accuracy = 1, enemyHealth = 1, reaction = 1;
    // world
    bool noTimers = false, noRestrict = false, unlTakedowns = false, unlFinishers = false, unlEnv = false, noFall = false, noCollide = false, freezeWorld = false; float timeScale = 1;
    // visual
    bool cineCam = false, freeCam = false, permaSlow = false, noHitstop = false, dmgNumbers = false, hpBars = false, noWeaponFx = false, noBlood = false, noKillcam = false, revealMap = false;
    float zoom = 1, shake = 1, fov = 1, slowInt = .25f;
    // custom
    float health = 100, damage = 1, move = 1; float enemyDiff = -1;       // -1 = mission difficulty
};
extern Cheats cheats;

enum CheatKind : uint8_t { CK_TOGGLE, CK_SLIDER, CK_BUTTON, CK_PICK };
struct CheatEntry { int tab; const char* key; const char* label; CheatKind kind; bool* b = nullptr; float* f = nullptr; float lo = 0, hi = 1, def = 0, step = .1f; void (*act)() = nullptr; bool confirm = false; const char* const* names = nullptr; int nameCount = 0; };
const vector<CheatEntry>& cheatTable();
bool cheatsActive(); int  cheatsActiveCount(); void cheatsReset(); void cheatsAll(bool on);
string cheatsSerialize(); void cheatsDeserialize(const string& s);

struct CheatMenu {
    bool open = false, locked = false; string code; float wrongT = 0; int padSel = 4;      // locked: the keypad is showing, not the menu
    float k = 0, cool = 0; int tab = 0, sel = 0; float scroll = 0; string confirmMsg; void (*confirmAct)() = nullptr; int confirmSel = 1; string note; float noteT = 0; int presetSlot = 0;
    void toggle(); void update(const Input& in, float dt); void draw(); void updatePad(const Input& in, float dt); void drawPad(); void press(int key); static bool matches(const string& s);
};
extern CheatMenu cheatMenu;
