// progression.hpp - persistent player profile: currency, unlocks, upgrades, settings. Saved by save_system.cpp.
#pragma once
#include "core.hpp"
#include "weapons.hpp"

enum Upgrade { UP_HEALTH, UP_STAMINA, UP_FOCUS, UP_REGEN, UP_HANDS, UP_FEET, UP_COUNT };
constexpr int UP_MAX = 4;
struct UpgradeDef { const char* name; const char* desc; int cost; };
extern const UpgradeDef UPGRADES[UP_COUNT];
extern const int OUTFIT_COST[6];

struct Settings {
    int resolution = 0; bool fullscreen = false, vsync = true; int fpsLimit = 1; int quality = 2, lighting = 2, shadows = 2, effects = 2;
    float shake = 1, zoom = 1, master = .8f, music = .7f, fx = .85f;
    bool subtitles = true, highContrast = false, reduceFlash = false, bigText = false, aimAssist = false, toggleCrouch = false, hitMarkers = true; int colorblind = 0;
};
struct Profile {
    int marks = 0; int unlocked = 1; uint32_t done = 0; float best[10]{}; int grade[10]{};
    bool owned[W_COUNT]{}; WeaponMods mods[W_COUNT]; int loadout[4] = {W_PISTOL, W_FISTS, W_KNIFE, W_TKNIFE};
    bool outfits[6]{true}; int outfit = 0; int up[UP_COUNT]{};
    uint32_t folios = 0; int hiScore[5]{}, hiWave[5]{}; int diff = 1; int ending = 0; bool started = false;
    Settings set; int bind[A_COUNT];
    bool cheatPersist = true; string cheats; string preset[4];
    Profile() { owned[W_FISTS] = owned[W_PISTOL] = owned[W_KNIFE] = owned[W_TKNIFE] = true; for (int i = 0; i < A_COUNT; i++) bind[i] = ACT_DEFAULT[i]; }
    int folioCount() const { return __builtin_popcount(folios); }
};
extern Profile profile;
// save_system.cpp
bool saveProfile(); int loadProfile();                       // load: 0 none, 1 ok, 2 restored from backup, 3 corrupt (fresh start, bad file kept)
void resetProgress(bool keepSettings);
string saveDir(); extern string saveDirOverride;
string serializeProfile(const Profile& p); bool deserializeProfile(const string& s, Profile& p);
// progression.cpp
int  weaponUpgradeCost(WId w, int level); int attachCost(int idx); int skinCost(int idx);
bool buyWeapon(WId w); bool buyMod(WId w, int which /*0 handling 1 reload 2 capacity*/); bool buyAttach(WId w, int idx); bool buySkin(WId w, int idx); bool buyUpgrade(int u); bool buyOutfit(int o);
void unlockAllWeapons(); void unlockAllAttach(); void unlockAllMissions(); void unlockAllOutfits(); void maxUpgrades();
int  missionPay(int mission, int diff, int grade);
