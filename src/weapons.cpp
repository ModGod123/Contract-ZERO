#include "weapons.hpp"

const char* ATTACH_NAME[4] = {"Suppressor", "Laser sight", "Compensator", "Extended magazine"};
const char* CLASS_NAME[9] = {"Hands", "Pistol", "Revolver", "Submachine gun", "Shotgun", "Rifle", "Blade", "Blunt", "Throwable"};
const char* SKIN_NAME[4] = {"Factory", "Brass", "Oxblood", "Bone"};
const Color SKIN_TINT[4] = {WHITE, {255, 214, 130, 255}, {255, 120, 110, 255}, {255, 250, 232, 255}};

//  name            blurb                                                class        dmg  rpm mag res reload spread recoil range speed pel auto shell knock price reach
const WeaponDef WEAPONS[W_COUNT] = {
    {"Bare Hands", "Always loaded.", WC_FISTS, 14, 170, 0, 0, 0, 0, 0, 0, 0, 0, false, false, 42, 0, 19},
    {"Kestrel 9", "Fifteen polite requests.", WC_PISTOL, 24, 380, 15, 90, 1.15f, .020f, .035f, 420, 950, 1, false, false, 24, 0, 0},
    {"Marrow .45", "Slower. Nobody complains twice.", WC_PISTOL, 36, 290, 8, 56, 1.25f, .022f, .065f, 420, 900, 1, false, false, 38, 900, 0},
    {"Codicil .38", "Six small amendments.", WC_REVOLVER, 48, 190, 6, 48, 2.0f, .014f, .085f, 480, 1000, 1, false, false, 46, 700, 0},
    {"Probate .500", "Settles estates in one motion.", WC_REVOLVER, 95, 95, 5, 25, 2.5f, .012f, .19f, 560, 1100, 1, false, false, 90, 2600, 0},
    {"Magpie", "Takes whatever glitters.", WC_SMG, 17, 820, 30, 150, 1.6f, .055f, .022f, 330, 880, 1, true, false, 15, 1200, 0},
    {"Rook PDW", "Tight, quick, square.", WC_SMG, 20, 700, 36, 180, 1.8f, .036f, .020f, 360, 940, 1, true, false, 17, 2400, 0},
    {"Gavel", "Order in the room.", WC_SHOTGUN, 14, 68, 6, 36, .48f, .13f, .13f, 230, 820, 8, false, true, 34, 1000, 0},
    {"Twin Clause", "Two barrels, one meaning.", WC_SHOTGUN, 17, 260, 2, 32, 1.5f, .18f, .2f, 200, 820, 9, false, false, 44, 1500, 0},
    {"Bailiff-12", "Clears the hallway on your behalf.", WC_SHOTGUN, 12, 250, 10, 50, 2.3f, .15f, .09f, 220, 820, 7, true, false, 26, 3400, 0},
    {"Arbiter", "Final and binding.", WC_RIFLE, 28, 620, 30, 120, 1.9f, .028f, .030f, 600, 1250, 1, true, false, 26, 2200, 0},
    {"Statute 7.62", "The letter of it.", WC_RIFLE, 46, 360, 20, 80, 2.2f, .018f, .060f, 700, 1350, 1, true, false, 44, 3200, 0},
    {"Long Proviso", "Applies at a distance.", WC_RIFLE, 110, 60, 5, 30, 2.6f, .003f, .16f, 1100, 1700, 1, false, false, 85, 3800, 0},
    {"Letter Opener", "For correspondence.", WC_BLADE, 38, 210, 0, 0, 0, 0, 0, 0, 0, 0, false, false, 20, 0, 20},
    {"Lead Pipe", "Plumbing, broadly.", WC_BLUNT, 42, 115, 0, 0, 0, 0, 0, 0, 0, 0, false, false, 95, 300, 26},
    {"Executor", "Carries out the will.", WC_BLADE, 78, 125, 0, 0, 0, 0, 0, 0, 0, 0, false, false, 40, 2800, 30},
    {"Estate Hammer", "Going once.", WC_BLUNT, 90, 66, 0, 0, 0, 0, 0, 0, 0, 0, false, false, 170, 1800, 28},
    {"Quill", "Balanced throwing blade.", WC_THROW, 85, 150, 1, 4, 0, .01f, 0, 320, 620, 1, false, false, 30, 0, 0},
    {"Lump Sum", "Fragmentation grenade.", WC_THROW, 130, 60, 1, 2, 0, .02f, 0, 260, 260, 1, false, false, 0, 600, 0},
    {"White Page", "Flash charge. Blinds and deafens.", WC_THROW, 5, 60, 1, 3, 0, .02f, 0, 260, 280, 1, false, false, 0, 500, 0},
    {"Bottle", "House red.", WC_THROW, 26, 120, 1, 1, 0, .02f, 0, 260, 420, 1, false, false, 70, 0, 0},
};

WeaponStats weaponStats(WId w, const WeaponMods& m) {
    const WeaponDef& d = WEAPONS[w];
    WeaponStats s{};
    s.dmg = d.dmg; s.interval = 60.f / d.rpm; s.reload = d.reload * (1 - .12f * m.reload);
    s.spread = d.spread * (1 - .14f * m.handling); s.recoil = d.recoil * (1 - .16f * m.handling);
    s.range = d.range; s.speed = d.speed; s.knock = d.knock; s.loud = isGun(w) ? (d.cls == WC_SHOTGUN || d.cls == WC_RIFLE ? 420.f : 330.f) : 0;
    s.mag = d.mag;
    if (isGun(w)) {
        if (w != W_DOUBLE) s.mag = int(std::ceil(d.mag * (1 + .15f * m.capacity + (m.attach & AT_EXTMAG ? .3f : 0))));
        if (m.attach & AT_COMP) s.recoil *= .65f;
        if (m.attach & AT_LASER) { s.spread *= .75f; s.laser = true; }
        if (m.attach & AT_SUPPRESSOR) { s.loud *= .28f; s.dmg *= .94f; s.suppressed = true; }
    }
    return s;
}
