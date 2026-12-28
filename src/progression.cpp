#include "progression.hpp"
#include "missions.hpp"

Profile profile;
const UpgradeDef UPGRADES[UP_COUNT] = {{"Constitution", "+20 maximum health per level", 500}, {"Wind", "+20 maximum stamina per level", 400}, {"Composure", "+30 focus capacity per level", 600}, {"Second Wind", "Focus returns faster, more from kills", 600}, {"Sure Hands", "Faster reloads, swaps, strikes, tighter aim", 700}, {"Light Feet", "Faster movement, shorter and safer rolls", 500}};
const int OUTFIT_COST[6] = {0, 600, 900, 1200, 700, 2500};
int weaponUpgradeCost(WId w, int lv) { return 150 + WEAPONS[w].price / 5 + lv * 220; }
int attachCost(int i) { return pick<int>({500, 450, 400, 550}, i); }
int skinCost(int i) { return i * 350; }
static bool pay(int c) { if (profile.marks < c) return false; profile.marks -= c; return true; }
bool buyWeapon(WId w) { if (profile.owned[w] || !pay(WEAPONS[w].price)) return false; profile.owned[w] = true; saveProfile(); return true; }
bool buyMod(WId w, int k) { WeaponMods& m = profile.mods[w]; int& v = k == 0 ? m.handling : k == 1 ? m.reload : m.capacity; if (!isGun(w) || !profile.owned[w] || v >= 3 || !pay(weaponUpgradeCost(w, v))) return false; v++; saveProfile(); return true; }
bool buyAttach(WId w, int i) { WeaponMods& m = profile.mods[w]; if (!isGun(w) || !profile.owned[w] || (m.attach >> i & 1) || !pay(attachCost(i))) return false; m.attach |= 1 << i; saveProfile(); return true; }
bool buySkin(WId w, int i) { WeaponMods& m = profile.mods[w]; if (!profile.owned[w] || m.skin == i || !pay(skinCost(i))) return false; m.skin = i; saveProfile(); return true; }
bool buyUpgrade(int u) { int& v = profile.up[u]; if (v >= UP_MAX || !pay(UPGRADES[u].cost * (v + 1))) return false; v++; saveProfile(); return true; }
bool buyOutfit(int o) { if (!profile.outfits[o]) { if (!pay(OUTFIT_COST[o])) return false; profile.outfits[o] = true; } profile.outfit = o; saveProfile(); return true; }
void unlockAllWeapons() { for (auto& o : profile.owned) o = true; }
void unlockAllAttach() { for (int w = 0; w < W_COUNT; w++) if (isGun(WId(w))) profile.mods[w].attach = AT_ALL; }
void unlockAllMissions() { profile.unlocked = 10; }
void unlockAllOutfits() { for (auto& o : profile.outfits) o = true; }
void maxUpgrades() { for (auto& u : profile.up) u = UP_MAX; for (int w = 0; w < W_COUNT; w++) if (isGun(WId(w))) { auto& m = profile.mods[w]; m.handling = m.reload = m.capacity = 3; } }
int missionPay(int m, int diff, int grade) { return int(MISSIONS[m].pay * (.7f + .25f * diff) * (.8f + .15f * grade)); }
