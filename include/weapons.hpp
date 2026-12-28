// weapons.hpp - weapon table, per-weapon upgrades/attachments and the resolved stats used in combat.
#pragma once
#include "core.hpp"

enum WId : uint8_t { W_FISTS, W_PISTOL, W_PISTOL45, W_REVOLVER, W_MAGNUM, W_SMG, W_SMG2, W_PUMP, W_DOUBLE, W_AUTOSG, W_RIFLE, W_BATTLE, W_MARKSMAN,
    W_KNIFE, W_PIPE, W_SWORD, W_HAMMER, W_TKNIFE, W_GRENADE, W_FLASH, W_BOTTLE, W_COUNT };
enum WClass : uint8_t { WC_FISTS, WC_PISTOL, WC_REVOLVER, WC_SMG, WC_SHOTGUN, WC_RIFLE, WC_BLADE, WC_BLUNT, WC_THROW };
enum Attach { AT_SUPPRESSOR = 1, AT_LASER = 2, AT_COMP = 4, AT_EXTMAG = 8, AT_ALL = 15 };
extern const char* ATTACH_NAME[4];
extern const char* CLASS_NAME[9];
extern const char* SKIN_NAME[4];
extern const Color SKIN_TINT[4];

struct WeaponDef {
    const char* name; const char* blurb; WClass cls;
    float dmg, rpm; int mag, reserve; float reload, spread /*rad*/, recoil /*rad per shot*/, range, speed; int pellets; bool autofire, shellReload;
    float knock; int price; float reach;   // reach: melee only
};
extern const WeaponDef WEAPONS[W_COUNT];

struct WeaponMods { int handling = 0, reload = 0, capacity = 0, attach = 0, skin = 0; };   // each level 0..3
struct WeaponStats { float dmg, interval, reload, spread, recoil, range, speed, knock, loud; int mag; bool laser, suppressed; };
WeaponStats weaponStats(WId w, const WeaponMods& m);

inline bool isGun(WId w) { return w >= W_PISTOL && w <= W_MARKSMAN; }
inline bool isMelee(WId w) { return w == W_FISTS || (w >= W_KNIFE && w <= W_HAMMER); }
inline bool isThrow(WId w) { return w >= W_TKNIFE; }
inline bool isSidearm(WId w) { return w >= W_PISTOL && w <= W_MAGNUM; }
inline bool isLong(WId w) { return w >= W_SMG && w <= W_MARKSMAN; }
