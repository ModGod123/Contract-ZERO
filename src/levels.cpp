// levels.cpp - the handcrafted maps. Coordinates are tiles (16 px). Everything starts solid; rooms are carved out.
#include "world.hpp"

namespace {
struct LB {
    World& w; Level& L;
    explicit LB(World& ww) : w(ww), L(ww.lvl) {}
    static V2 T(float x, float y) { return {x * TILE, y * TILE}; }
    void begin(int W, int H) { L.w = W; L.h = H; L.solid.assign(W * H, 1); L.mat.assign(W * H, F_NONE); L.elev.assign(W * H, 0); L.stair.assign(W * H, 0); }
    template <class F> void each(int x, int y, int ww, int hh, F f) { for (int j = y; j < y + hh; j++) for (int i = x; i < x + ww; i++) if (L.in(i, j)) f(j * L.w + i); }
    void room(int x, int y, int ww, int hh, Floor m) { each(x, y, ww, hh, [&](int k) { L.solid[k] = 0; L.mat[k] = m; }); }
    void floor(int x, int y, int ww, int hh, Floor m) { each(x, y, ww, hh, [&](int k) { L.mat[k] = m; }); }
    void wall(int x, int y, int ww, int hh) { each(x, y, ww, hh, [&](int k) { L.solid[k] = 1; }); }
    void raise(int x, int y, int ww, int hh) { each(x, y, ww, hh, [&](int k) { L.elev[k] = 1; }); }
    void stairs(int x, int y, int ww, int hh) { each(x, y, ww, hh, [&](int k) { L.stair[k] = 1; }); }
    void doorway(int x, int y, bool horiz) { int k = y * L.w + x; L.solid[k] = 0; int n = horiz ? k - L.w : k - 1; L.mat[k] = L.mat[n] ? L.mat[n] : uint8_t(F_CONCRETE); }
    Door& leaf(V2 hinge, float ang, float ln, int key) { auto d = std::make_unique<Door>(); d->hinge = hinge; d->baseAng = ang; d->len = ln; d->key = key; d->locked = key > 0; w.doors.push_back(std::move(d)); return *w.doors.back(); }
    // 'h' = the door lies along x (you walk through it vertically)
    void door(int x, int y, char o, int key = 0) { doorway(x, y, o == 'h'); if (o == 'h') leaf(T(x, y + .5f), 0, 15.4f, key); else leaf(T(x + .5f, y), PI / 2, 15.4f, key); }
    void door2(int x, int y, char o, int key = 0) { bool h = o == 'h'; doorway(x, y, h); doorway(x + h, y + !h, h); if (h) { leaf(T(x, y + .5f), 0, 15.4f, key); leaf(T(x + 2, y + .5f), PI, 15.4f, key); } else { leaf(T(x + .5f, y), PI / 2, 15.4f, key); leaf(T(x + .5f, y + 2), -PI / 2, 15.4f, key); } }
    void gap(int x, int y, int ww, int hh, Floor m) { room(x, y, ww, hh, m); }
    void glass(int x, int y, int n, char o, Floor m = F_SIDEWALK) { for (int i = 0; i < n; i++) { int gx = x + (o == 'h' ? i : 0), gy = y + (o == 'v' ? i : 0); room(gx, gy, 1, 1, m); } for (int i = 0; i < n; i += 2) { int l = std::min(2, n - i); auto g = std::make_unique<Glass>(); g->a = o == 'h' ? T(x + i, y + .5f) : T(x + .5f, y + i); g->b = o == 'h' ? T(x + i + l, y + .5f) : T(x + .5f, y + i + l); w.glass.push_back(std::move(g)); } }
    Prop& prop(PropType t, float x, float y, float deg = 0, int tag = 0, const char* label = "") { auto p = std::make_unique<Prop>(); p->type = t; p->p = T(x, y); p->ang = deg * DEG2RAD; p->objTag = tag; p->label = label; w.props.push_back(std::move(p)); return *w.props.back(); }
    void row(PropType t, float x, float y, int n, float dx, float dy, float deg = 0) { for (int i = 0; i < n; i++) prop(t, x + dx * i, y + dy * i, deg); }
    void tableSet(float x, float y, int chairs = 4) { prop(P_ROUND, x, y); for (int i = 0; i < chairs; i++) { float a = i * 2 * PI / chairs + .5f; prop(P_CHAIR, x + std::cos(a) * 1.05f, y + std::sin(a) * 1.05f, a * RAD2DEG + 180); } prop(P_BOTTLE, x + .2f, y - .2f); }
    void deskSet(float x, float y, float deg = 0) { prop(P_DESK, x, y, deg); V2 o = rot({0, 1.05f}, deg * DEG2RAD); prop(P_CHAIR, x + o.x, y + o.y, deg - 90); }
    Light& light(float x, float y, float r, uint32_t c, float in = 1, int flick = 0, int circ = 0) { Light l; l.p = T(x, y); l.r = r * TILE; l.c = rgb(c); l.intensity = in; l.flicker = flick; l.circuit = circ; l.phase = rng.r(0, 50); w.lights.push_back(l); return w.lights.back(); }
    void spot(float x, float y, float r, uint32_t c, float in, float deg, float half, int circ = 0) { Light& l = light(x, y, r, c, in, 0, circ); l.ang = deg * DEG2RAD; l.cone = half * DEG2RAD; }
    void neon(const char* s, float x, float y, float deg, uint32_t c, float size = 1, float flick = 0) { w.neons.push_back({s, T(x, y), deg == 180 ? 0.f : deg * DEG2RAD, rgb(c), size, flick}); V2 n = rot({0, 1}, deg * DEG2RAD); light(x + n.x * .8f, y + n.y * .8f, 7.5f, c, 1.1f, flick > 0 ? 2 : 0); }
    void foe(CharType t, float x, float y, float deg, WId wp, int group = 0, vector<V2> pat = {}, BossId b = BOSS_NONE) { for (auto& q : pat) q = T(q.x, q.y); w.deferred.push_back({t, T(x, y), deg * DEG2RAD, wp, group, b, -1, pat}); }
    void boss(BossId b, float x, float y, float deg, WId wp, int group) { foe(CT_BOSS, x, y, deg, wp, group, {}, b); }
    void civ(float x, float y) { w.deferred.push_back({CT_CIV, T(x, y), rng.r(-PI, PI), W_FISTS, 0, BOSS_NONE, LK_CIV1 + rng.i(4), {}}); }
    void item(ItemKind k, float x, float y, WId wp = W_FISTS, int id = 0) { Item i{k, T(x, y)}; i.w = wp; i.id = id; i.rot = rng.r(-1, 1); if (k == IT_WEAPON) { i.ammo = WEAPONS[wp].mag; i.reserve = WEAPONS[wp].mag * 2; if (isThrow(wp)) i.ammo = wp == W_TKNIFE ? 3 : 1, i.reserve = 0; } w.items.push_back(i); }
    void folio(int id, float x, float y) { item(IT_FOLIO, x, y, W_FISTS, id); }
    void health(float x, float y) { item(IT_HEALTH, x, y); }
    void ammo(float x, float y) { item(IT_AMMO, x, y); }
    void start(float x, float y) { L.spawn = T(x, y); }
    void lamp(float x, float y, uint32_t c = 0xffcf90, float r = 9, int circ = 0) { prop(P_STREETLAMP, x, y); Light& l = light(x, y, r, c, 1.25f, 0, circ); l.z = 40; }
    void floorLamp(float x, float y, uint32_t c = 0xffc070, float r = 6.5f) { Prop& p = prop(P_LAMP, x, y); Light& l = light(x, y, r, c, 1.05f); l.owner = &p; l.z = 24; }
    void theme(uint32_t amb, uint32_t grade, uint32_t fogc, float fog, WallTex wt, int music, float rain = 0) { L.ambient = rgb(amb); L.grade = rgb(grade); L.fogCol = rgb(fogc); L.fog = fog; L.wt = wt; L.music = music; L.rain = rain; }
};

// 1 ---------------------------------------------------------------- Kessler Street
void m1(LB& b) {
    b.begin(92, 44); b.theme(0x262c44, 0xf2f4ff, 0x4a5878, .42f, WT_BRICK, 1, 1); b.L.traffic = true; b.L.thunder = true;
    b.room(2, 16, 88, 12, F_ASPHALT); b.floor(2, 16, 88, 2, F_SIDEWALK); b.floor(2, 26, 88, 2, F_SIDEWALK);
    // the clock shop
    b.room(6, 29, 14, 7, F_WOOD); b.room(6, 37, 14, 5, F_WOOD); b.door(9, 36, 'h'); b.door(8, 28, 'h'); b.glass(12, 28, 6, 'h', F_WOOD);
    b.prop(P_BENCHWORK, 16.5f, 37.6f); b.prop(P_CHAIR, 16.4f, 38.8f, -90); b.row(P_CLOCK, 7, 29.4f, 1, 0, 0); b.row(P_CLOCK, 19.4f, 30.6f, 3, 0, 1.6f, 90); b.prop(P_BAR, 13.5f, 33.2f); b.prop(P_ARMCHAIR, 7, 34.6f, -90); b.prop(P_SHELF, 7.2f, 41.6f); b.prop(P_SAFE, 19.2f, 41.2f); b.prop(P_BED, 11.5f, 40, 90); b.floorLamp(18.6f, 38.8f, 0xffc27a); b.floorLamp(6.8f, 32.4f); b.light(13, 31, 7, 0xffbe78, .9f);
    b.neon("CLOCKS", 15, 27.6f, 180, 0xffa040, 1, .1f);
    // diner
    b.room(10, 5, 16, 10, F_CHECKER); b.door(16, 15, 'h'); b.glass(18, 15, 6, 'h', F_CHECKER); b.room(27, 5, 8, 10, F_BATH); b.door(26, 9, 'v'); b.door(31, 15, 'h');
    b.prop(P_BAR, 14, 7.4f); b.prop(P_BAR, 17, 7.4f); b.row(P_STOOL, 12.6f, 8.8f, 5, 1.35f, 0); for (int i = 0; i < 3; i++) b.tableSet(12.4f + i * 4.6f, 12.2f, 3); b.prop(P_VEND, 25.2f, 6); b.light(17, 9, 9, 0xd8f0e0, 1, 1); b.light(31, 9, 7, 0xe8f4ff, .8f); b.row(P_SHELF, 29, 5.5f, 3, 2.1f, 0); b.prop(P_TABLE, 31, 10); b.neon("OPEN LATE", 21.5f, 16.3f, 0, 0xff3a5c, 1, .3f); b.health(33.6f, 13.6f);
    // alleys and courtyard
    b.room(38, 2, 4, 14, F_ASPHALT); b.gap(42, 5, 1, 3, F_CONCRETE); b.room(43, 2, 26, 10, F_CONCRETE); b.room(66, 12, 3, 4, F_ASPHALT);
    b.prop(P_DUMP, 39.4f, 3, 0); b.prop(P_DUMP, 46, 3, 0); b.prop(P_BIN, 41.2f, 12); b.prop(P_CRATE, 50, 6); b.prop(P_CRATE, 51.2f, 6.4f, 12); b.prop(P_PALLET, 56, 9); b.prop(P_BARREL, 58, 4); b.prop(P_BENCH, 62, 3); b.prop(P_PLANT, 64, 3); b.lamp(54, 3, 0xa8c0ff, 9); b.light(40, 8, 6, 0xff7040, .7f, 1); b.folio(0, 44.2f, 10.8f);
    // garage and yard
    b.room(40, 29, 22, 12, F_CONCRETE); b.gap(48, 28, 3, 1, F_CONCRETE); b.door(62, 34, 'v'); b.room(63, 29, 20, 12, F_ASPHALT); b.gap(72, 28, 4, 1, F_SIDEWALK);
    b.prop(P_CAR, 44, 34, 90); b.prop(P_BENCHWORK, 55, 29.6f); b.prop(P_BARREL, 59.6f, 30.4f); b.prop(P_BARREL, 60.4f, 31.2f); b.prop(P_SHELF, 42, 40.6f); b.prop(P_CRATE, 53, 38); b.prop(P_CRATE, 54.3f, 38.4f, 8); b.prop(P_EXTING, 47, 29.5f); b.light(46, 33, 8, 0xfff0c8, .9f, 1); b.light(56, 35, 8, 0xfff0c8, .9f); b.ammo(41.4f, 30);
    b.prop(P_BIGCRATE, 67, 31.6f); b.prop(P_BIGCRATE, 67, 38); b.prop(P_VAN, 78, 36, 20); b.lamp(73, 33, 0xffa858, 10); b.folio(1, 81.6f, 39.6f); b.health(64.2f, 39.6f);
    // street furniture: vans block the road, so the way is through the courtyard or the garage
    b.prop(P_VAN, 61, 18, 0); b.prop(P_VAN, 61, 21.95f, 180); b.prop(P_VAN, 61, 25.9f, 0);
    b.prop(P_CAR, 24, 19.2f, 90); b.prop(P_CAR, 33, 24.6f, -90); b.prop(P_CAR, 47, 19, 86); b.prop(P_CAR, 80, 19.1f, 90); b.prop(P_CAR, 86, 23.6f, 90, 1);
    for (float x : {5.f, 22.f, 36.f, 52.f, 70.f, 84.f}) b.lamp(x, x < 40 ? 26.4f : 17.4f, 0xffc080, 10);
    b.prop(P_HYDRANT, 20, 17.4f); b.prop(P_BIN, 28, 17); b.prop(P_BENCH, 30, 26.8f); b.prop(P_BIN, 58, 26.6f); b.neon("PAWN", 44, 16.4f, 0, 0x40c8ff, 1); b.neon("HOTEL", 76, 16.4f, 0, 0xff4060, 1, .15f); b.neon("GARAGE", 53.4f, 27.6f, 180, 0xffb040, 1);
    b.start(14.8f, 39);
    b.foe(CT_THUG, 8.5f, 24, 90, W_PIPE, 10); b.foe(CT_THUG, 14, 24, 90, W_PISTOL, 10); b.foe(CT_THUG, 17.6f, 25, 110, W_KNIFE, 10);
    b.foe(CT_THUG, 30, 21, 180, W_PISTOL, 2, {{30, 21}, {22, 22}}); b.foe(CT_THUG, 36, 24, 180, W_PISTOL, 2); b.foe(CT_THUG, 20, 11, 90, W_REVOLVER, 0); b.foe(CT_THUG, 30, 8, 90, W_KNIFE);
    b.foe(CT_THUG, 40, 9, 90, W_PUMP, 0); b.foe(CT_THUG, 49, 8, 180, W_PISTOL, 0, {{49, 8}, {60, 8}}); b.foe(CT_THUG, 63, 6, 180, W_SMG); b.foe(CT_THUG, 45, 31, -90, W_PISTOL); b.foe(CT_THUG, 57, 33, 180, W_PIPE); b.foe(CT_THUG, 58, 38, 180, W_PISTOL, 0, {{58, 38}, {50, 36}});
    b.foe(CT_THUG, 70, 35, 180, W_SMG, 0); b.foe(CT_THUG, 76, 21, 180, W_PISTOL, 3); b.foe(CT_THUG, 73, 25, 180, W_PUMP, 3); b.foe(CT_ELITE, 82, 22, 180, W_PISTOL45, 3);
}
// 2 ---------------------------------------------------------------- The Undertone
void m2(LB& b) {
    b.begin(70, 57); b.theme(0x2a1c3a, 0xfff0ff, 0x5a3080, .4f, WT_CONCRETE, 2); b.L.crowd = true;
    b.room(4, 51, 62, 4, F_ASPHALT); b.lamp(14, 54, 0xa0a0ff, 9); b.lamp(56, 54, 0xa0a0ff, 9); b.neon("UNDERTONE", 35, 51.4f, 0, 0xff40c0, 2); b.prop(P_CAR, 20, 52, 90); b.prop(P_CAR, 50, 52, 90);
    b.room(28, 42, 14, 8, F_CARPET); b.door2(34, 50, 'h'); b.room(20, 42, 7, 8, F_WOOD); b.door(27, 45, 'v'); b.row(P_SHELF, 22, 42.5f, 2, 2.2f, 0); b.prop(P_ARMCHAIR, 29.2f, 48.6f, -90); b.prop(P_ARMCHAIR, 40.6f, 48.6f, 90); b.prop(P_DESK, 38.8f, 44, 0); b.light(35, 46, 8, 0xff5088, 1); b.light(23, 46, 6, 0xffc080, .8f);
    b.room(16, 18, 38, 23, F_CLUB); b.door2(34, 41, 'h');
    b.raise(46, 18, 8, 23); b.floor(46, 18, 8, 23, F_CARPET); b.stairs(45, 28, 2, 3); b.each(45, 28, 1, 3, [&](int k) { b.L.elev[k] = 0; });
    b.prop(P_DJ, 32, 20.6f); b.prop(P_SPEAKER, 28.4f, 20); b.prop(P_SPEAKER, 35.8f, 20); b.prop(P_SPEAKER, 17, 38.6f, 90); b.prop(P_SPEAKER, 44, 39.6f, 180);
    b.prop(P_BAR, 18.4f, 26, 90); b.prop(P_BAR, 18.4f, 29, 90); b.prop(P_BAR, 18.4f, 32, 90); b.row(P_STOOL, 19.8f, 25, 7, 0, 1.35f); b.row(P_SHELF, 16.4f, 26, 3, 0, 2.1f, 90);
    for (int i = 0; i < 4; i++) { b.prop(P_SOFA, 53.3f, 20.6f + i * 5.4f, 90); b.prop(P_ROUND, 51.4f, 20.6f + i * 5.4f); b.prop(P_BOTTLE, 51.6f, 20.4f + i * 5.4f); }
    b.prop(P_ROUND, 24, 37); b.prop(P_ROUND, 40, 37); b.prop(P_ROUND, 41, 25);
    for (int i = 0; i < 4; i++) { Light& l = b.light(25 + i * 5.6f, 27 + (i % 2) * 7, 8.5f, 0xff30a0, 1.25f, 4, 1); l.phase = i * 1.7f; } b.light(18, 29, 7, 0x40d8ff, 1, 0, 1); b.light(50, 24, 7, 0xffa040, .9f, 0, 1); b.light(50, 35, 7, 0xffa040, .9f, 0, 1); b.light(32, 22, 7, 0x60ffe0, 1.2f, 3, 1);
    b.neon("LOW", 21.6f, 18.3f, 0, 0x30e0ff, 2); b.neon("END", 41.4f, 18.3f, 0, 0xff3090, 2);
    b.room(6, 28, 9, 12, F_BATH); b.door(15, 33, 'v'); b.wall(9, 28, 1, 5); b.wall(12, 28, 1, 5); b.light(10, 36, 7, 0xd8ffe8, .9f, 1); b.folio(0, 7.4f, 29.4f); b.health(13.6f, 29.4f);
    b.room(16, 13, 38, 4, F_CONCRETE); b.door(20, 17, 'h'); b.door(50, 17, 'h'); b.raise(48, 13, 6, 4); b.raise(50, 17, 1, 1); b.stairs(47, 13, 2, 4); b.each(47, 13, 1, 4, [&](int k) { b.L.elev[k] = 0; }); b.light(24, 15, 6, 0xff9050, .8f, 1); b.light(42, 15, 6, 0xff9050, .8f); b.prop(P_CRATE, 34, 13.8f); b.prop(P_EXTING, 38.5f, 13.4f);
    b.room(20, 3, 17, 9, F_CARPET); b.door2(28, 12, 'h'); b.prop(P_DESK, 28.6f, 5); b.prop(P_CHAIR, 28.6f, 4, 90); b.prop(P_SOFA, 22, 10.6f, 180); b.prop(P_PIANO, 34.6f, 6, 0); b.floorLamp(21, 4); b.floorLamp(36, 10.8f, 0xff70b0); b.light(28, 7, 9, 0xff60a0, 1); b.prop(P_STATUE, 24, 3.8f); b.prop(P_STATUE, 32, 3.8f);
    b.room(39, 3, 15, 9, F_CONCRETE); b.door(46, 12, 'h'); b.prop(P_BREAKER, 46, 3.4f, 0, 1, "Main breaker"); b.row(P_CRATE, 40.4f, 4, 3, 0, 1.2f); b.row(P_BARREL, 52, 4.4f, 2, .9f, .5f); b.row(P_SHELF, 42, 11.4f, 1, 0, 0); b.light(46, 7, 8, 0xe0e8ff, .9f, 1); b.ammo(53, 10.6f); b.folio(1, 40, 10.8f);
    b.room(55, 13, 4, 4, F_CONCRETE); b.door(54, 15, 'v'); b.room(59, 13, 3, 38, F_ASPHALT); b.light(60, 22, 7, 0xff7040, .8f, 1); b.light(60, 40, 7, 0x80a0ff, .8f); b.prop(P_DUMP, 60.6f, 30, 90); b.raise(55, 13, 4, 4); b.raise(54, 15, 1, 1); b.each(59, 13, 3, 4, [&](int k) { b.L.elev[k] = 1; }); b.stairs(59, 16, 3, 2);
    b.start(35, 53.4f);
    b.foe(CT_GUARD, 33, 48, 90, W_PISTOL); b.foe(CT_GUARD, 38, 45.6f, 90, W_PISTOL); b.foe(CT_GUARD, 23, 48, 0, W_KNIFE);
    b.foe(CT_GUARD, 22, 35, 0, W_PISTOL, 0, {{22, 35}, {22, 24}, {30, 24}}); b.foe(CT_GUARD, 40, 32, 180, W_SMG); b.foe(CT_GUARD, 50, 27, 180, W_SMG); b.foe(CT_GUARD, 50, 37, 180, W_PISTOL, 0, {{50, 37}, {49, 20}}); b.foe(CT_ELITE, 28, 23, 90, W_PISTOL45); b.foe(CT_GUARD, 10, 37, 0, W_REVOLVER);
    b.foe(CT_GUARD, 24, 15, 0, W_PUMP, 0, {{24, 15}, {44, 15}}); b.foe(CT_GUARD, 40, 15, 180, W_PISTOL); b.foe(CT_GUARD, 44, 9, 90, W_SMG); b.foe(CT_GUARD, 50, 6, 180, W_PISTOL);
    b.boss(BOSS_CASS, 28.6f, 7.4f, 90, W_SMG2, 5); b.foe(CT_ELITE, 23, 8, 40, W_SMG, 5); b.foe(CT_GUARD, 33, 9, 120, W_PUMP, 5);
    b.foe(CT_GUARD, 60, 26, -90, W_SMG, 11); b.foe(CT_GUARD, 60, 36, -90, W_PISTOL, 11);
    for (int i = 0; i < 14; i++) b.civ(24 + rng.f() * 18, 24 + rng.f() * 13); b.civ(50, 22.4f); b.civ(50.4f, 32);
}
// 3 ---------------------------------------------------------------- Hotel Meridian
void m3(LB& b) {
    b.begin(86, 50); b.theme(0x3a2a24, 0xfff6e4, 0x80603c, .22f, WT_PAPER, 3);
    b.room(3, 14, 30, 24, F_MARBLE); b.floor(12, 14, 12, 24, F_CARPET); b.room(10, 39, 16, 8, F_SIDEWALK); b.door2(17, 38, 'h'); b.L.rain = .0f;
    for (float x : {9.f, 26.f}) for (float y : {18.f, 25.f, 32.f}) b.prop(P_PILLAR, x, y);
    b.prop(P_FOUNTAIN, 18, 26); b.prop(P_BAR, 6, 22, 90); b.prop(P_BAR, 6, 25, 90); b.prop(P_TERMINAL, 4, 23.4f, 90); for (float y : {17.f, 31.f, 35.f}) { b.prop(P_SOFA, 30.6f, y, 90); b.prop(P_ROUND, 28.6f, y); } b.prop(P_ARMCHAIR, 6, 32, -90); b.prop(P_ARMCHAIR, 6, 35, -90); b.prop(P_PLANT, 4, 15); b.prop(P_PLANT, 32, 15); b.prop(P_PLANT, 4, 37); b.prop(P_PLANT, 32, 37);
    for (float x : {9.f, 26.f}) for (float y : {21.5f, 28.5f}) b.light(x, y, 8, 0xffc880, .95f); b.light(18, 18, 8, 0xffd8a0, .9f); b.light(18, 34, 8, 0xffd8a0, .9f); b.light(18, 43, 8, 0xffb060, .8f); b.neon("MERIDIAN", 18, 39.4f, 0, 0xffc060, 1);
    b.room(3, 3, 20, 10, F_PARQUET); b.door2(12, 13, 'h'); b.prop(P_PIANO, 6, 5.4f); b.prop(P_BAR, 14, 4.6f); b.prop(P_BAR, 17, 4.6f); b.row(P_STOOL, 13, 6, 5, 1.3f, 0); b.tableSet(8, 10); b.tableSet(13, 10); b.tableSet(19, 10.2f); b.light(8, 8, 8, 0xffa050, 1); b.light(17, 7, 8, 0xffa050, 1); b.folio(0, 21.8f, 4);
    b.room(24, 3, 9, 10, F_OFFICE); b.door(27, 13, 'h'); b.deskSet(27, 7); b.row(P_FILECAB, 25, 3.6f, 4, .8f, 0); b.prop(P_SAFE, 32, 4, 0, 1, "Key safe"); b.light(28, 8, 7, 0xe8f0ff, .9f); b.ammo(32, 12);
    Prop& e1 = b.prop(P_ELEV, 33.2f, 24.5f, 90, 2, "Service lift");
    // ninth floor
    b.room(40, 24, 41, 3, F_CARPET); b.room(40, 24, 3, 24, F_CARPET); int xs[4] = {44, 53, 62, 71}; int ws[4] = {8, 8, 8, 10};
    for (int i = 0; i < 4; i++) {
        b.room(xs[i], 14, ws[i], 9, i % 2 ? F_WOOD : F_PARQUET); b.door(xs[i] + 3, 23, 'h'); b.prop(P_BED, xs[i] + 6.8f, 15.4f, 0); b.floorLamp(xs[i] + 5, 14.7f); b.prop(P_ARMCHAIR, xs[i] + 1.2f, 15.4f, -45); b.prop(P_DESK, xs[i] + 6, 21.8f, 180); b.light(xs[i] + 3, 18, 6, 0xffb870, .7f);
        b.room(xs[i], 28, ws[i], 8, i % 2 ? F_PARQUET : F_WOOD); b.door(xs[i] + 4, 27, 'h'); b.prop(P_BED, xs[i] + 1.8f, 34.6f, 180); b.floorLamp(xs[i] + 4, 35.2f); b.prop(P_SOFA, xs[i] + 6, 35.2f, 180); b.light(xs[i] + 4, 31, 6, 0xffb870, .7f);
        b.neon(fmt("%d", 901 + i * 2), xs[i] + 5, 24.2f, 0, 0xffd090, 1); b.light(xs[i] + 2, 25.5f, 5, 0xffc080, .8f);
    }
    b.wall(52, 17, 1, 1); b.gap(52, 19, 1, 2, F_WOOD); b.health(80, 29); b.folio(1, 80.4f, 15); b.ammo(63, 21.6f);
    Prop& e2 = b.prop(P_ELEV, 81.2f, 25.5f, 90, 9, "Service lift"); e1.dest = LB::T(79.4f, 25.5f); e1.hasDest = true; e2.dest = LB::T(31.4f, 24.5f); e2.hasDest = true;
    // suite 909
    b.room(44, 38, 37, 9, F_CHECKER); b.floor(50, 40, 20, 5, F_CARPET); b.door2(43, 42, 'v'); b.prop(P_PIANO, 76, 40.4f, 90); b.prop(P_SOFA, 54, 40.4f); b.prop(P_SOFA, 54, 45, 180); b.prop(P_TABLE, 54, 42.7f); b.prop(P_SOFA, 64, 40.4f); b.prop(P_TABLE, 64, 42.6f); b.prop(P_STATUE, 48, 39); b.prop(P_STATUE, 48, 46); b.prop(P_PILLAR, 59, 40); b.prop(P_PILLAR, 59, 45); b.prop(P_PILLAR, 69, 40); b.prop(P_PILLAR, 69, 45); b.prop(P_BAR, 79.5f, 44, 90); b.prop(P_SAFE, 74, 46.2f, 0, 4, "Wall safe");
    b.light(50, 42, 9, 0xffd090, 1); b.light(62, 42, 9, 0xff9060, 1); b.light(75, 43, 9, 0xffd090, 1); b.glass(60, 47, 8, 'h', F_CHECKER); b.room(44, 48, 37, 1, F_PIT);
    b.light(41.5f, 36, 6, 0xffc080, .8f);
    b.start(18, 44);
    b.foe(CT_GUARD, 14, 30, 90, W_PISTOL, 0, {{14, 30}, {22, 30}, {22, 20}, {14, 20}}); b.foe(CT_GUARD, 8, 28, 0, W_PISTOL); b.foe(CT_GUARD, 28, 20, 180, W_SMG); b.foe(CT_GUARD, 28, 33, 180, W_PISTOL); b.foe(CT_GUARD, 16, 8, 90, W_REVOLVER); b.foe(CT_GUARD, 7, 7.6f, 0, W_PISTOL); b.foe(CT_GUARD, 27, 10.6f, 90, W_PUMP);
    b.foe(CT_GUARD, 70, 25.4f, 0, W_SMG, 0, {{70, 25.4f}, {46, 25.4f}}); b.foe(CT_GUARD, 55, 25, 0, W_PISTOL); b.foe(CT_GUARD, 57, 18, 90, W_PUMP); b.foe(CT_GUARD, 66, 32, -90, W_SMG); b.foe(CT_GUARD, 75, 18, 90, W_KNIFE); b.foe(CT_GUARD, 48, 32, -90, W_PISTOL); b.foe(CT_ELITE, 41.4f, 34, -90, W_PISTOL45); b.foe(CT_GUARD, 41.4f, 45, -90, W_SMG);
    b.boss(BOSS_AUREL, 62, 42.4f, 180, W_REVOLVER, 5); b.boss(BOSS_IVES, 66, 43.6f, 180, W_SWORD, 5);
    b.foe(CT_TAC, 43.5f + 3, 25.4f, 0, W_SMG, 12); b.foe(CT_TAC, 45, 25, 0, W_RIFLE, 12); b.foe(CT_TAC, 60, 25.4f, 180, W_SMG, 12);
    for (int i = 0; i < 5; i++) b.civ(6 + i * 5, 10.8f + (i % 2) * 8);
}
// 4 ---------------------------------------------------------------- Holloway Docks
void m4(LB& b) {
    b.begin(90, 54); b.theme(0x20303a, 0xeafcff, 0x50707c, .6f, WT_CONCRETE, 4, .8f);
    b.room(2, 39, 86, 13, F_DOCK); b.floor(2, 48, 86, 4, F_WATER); b.floor(40, 48, 5, 3, F_DOCK); b.lamp(10, 40.6f, 0xffb060, 10); b.lamp(34, 40.6f, 0xffb060, 10); b.lamp(58, 40.6f, 0xffb060, 10); b.lamp(80, 40.6f, 0xffb060, 10);
    b.prop(P_BIGCRATE, 20, 43, 90); b.prop(P_BIGCRATE, 28, 45); b.prop(P_BIGCRATE, 50, 44.6f, 90); b.prop(P_BIGCRATE, 66, 42.6f); b.prop(P_BIGCRATE, 66, 44.3f); b.row(P_PALLET, 73, 42, 3, 1.3f, .2f); b.row(P_BARREL, 25, 41, 3, .8f, .3f); b.prop(P_FORK, 44, 42, 30); b.neon("HOLLOWAY & SONS", 34, 39.4f, 0, 0x60d0ff, 1, .3f);
    b.room(10, 7, 50, 31, F_CONCRETE); b.gap(18, 38, 4, 1, F_CONCRETE); b.gap(46, 38, 4, 1, F_CONCRETE);
    b.raise(10, 7, 50, 4); b.floor(10, 7, 50, 4, F_GRATE); b.stairs(12, 10, 3, 2); b.stairs(55, 10, 3, 2); b.each(12, 11, 3, 1, [&](int k) { b.L.elev[k] = 0; }); b.each(55, 11, 3, 1, [&](int k) { b.L.elev[k] = 0; });
    for (int r = 0; r < 3; r++) for (int i = 0; i < 6; i++) if ((r * 7 + i * 3) % 5) b.prop(P_BIGCRATE, 16.4f + i * 7.4f, 15.6f + r * 6.4f, (i + r) % 3 ? 0 : 90);
    b.row(P_BARREL, 24, 13, 2, .8f, .2f); b.row(P_BARREL, 39, 26, 3, .8f, -.2f); b.row(P_BARREL, 52, 20, 2, .3f, .9f); b.row(P_BARREL, 14, 30, 2, .8f, .2f); b.prop(P_CRATE, 30, 33); b.prop(P_CRATE, 31.3f, 33.3f, 10); b.prop(P_CRATE, 44, 34); b.prop(P_FORK, 36, 34, -60); b.row(P_PALLET, 13, 35, 2, 1.4f, 0); b.prop(P_CRATE, 34, 12.6f); b.prop(P_EXTING, 22, 37.4f);
    b.light(18, 20, 13, 0xffe8c0, .9f, 1); b.light(33, 18, 13, 0xffe8c0, .9f); b.light(50, 24, 13, 0xffe8c0, .9f, 1); b.light(26, 31, 13, 0xffe8c0, .9f); b.light(42, 31, 13, 0xffe8c0, .9f); b.light(35, 9, 8, 0x80c0ff, .8f);
    b.prop(P_LEDGER, 14, 25, 0, 1, "Ledger"); b.prop(P_LEDGER, 46, 8.6f, 20, 1, "Ledger"); 
    b.room(62, 7, 15, 10, F_OFFICE); b.door(61, 13, 'v'); b.doorway(60, 13, false); b.deskSet(66, 10); b.deskSet(72, 10); b.row(P_FILECAB, 63, 7.6f, 6, .8f, 0); b.light(69, 11, 8, 0xe8f4ff, .9f); b.prop(P_LEDGER, 75.4f, 15, 0, 1, "Ledger"); b.folio(0, 76, 8); b.health(63, 15.8f);
    b.room(62, 19, 20, 19, F_GRATE); b.door2(69, 17, 'h'); b.gap(69, 18, 2, 1, F_CONCRETE); b.gap(60, 30, 2, 3, F_CONCRETE); b.row(P_SHELF, 65, 23, 3, 0, 4, 90); b.row(P_SHELF, 78, 23, 3, 0, 4, 90); b.floor(70, 24, 5, 6, F_PIT); b.light(66, 28, 8, 0x90d8ff, 1); b.light(78, 28, 8, 0x90d8ff, 1, 1); b.row(P_BARREL, 80, 36, 2, .9f, 0); b.folio(1, 80.6f, 20.4f); b.ammo(63.4f, 36.4f); b.gap(74, 38, 3, 1, F_GRATE);
    b.start(5, 42);
    b.foe(CT_THUG, 16, 44, 180, W_PISTOL); b.foe(CT_THUG, 31, 42, 180, W_SMG, 0, {{31, 42}, {17, 41}}); b.foe(CT_THUG, 20, 35, 90, W_PUMP); b.foe(CT_THUG, 28, 28, 180, W_PISTOL, 0, {{28, 28}, {44, 28}}); b.foe(CT_THUG, 36, 22, 90, W_SMG); b.foe(CT_THUG, 16, 28, 90, W_PIPE); b.foe(CT_THUG, 48, 34, 180, W_PISTOL); b.foe(CT_THUG, 28, 9, 90, W_MARKSMAN); b.foe(CT_THUG, 48, 9, 90, W_SMG, 0, {{48, 9}, {20, 9}}); b.foe(CT_HEAVY, 52, 28, 180, W_PUMP);
    b.foe(CT_THUG, 68, 13, 180, W_PISTOL); b.foe(CT_THUG, 74, 12, 180, W_SMG); b.foe(CT_THUG, 66, 33, 180, W_PISTOL); b.foe(CT_THUG, 77, 25, 180, W_PUMP);
    b.boss(BOSS_HOLLOWAY, 48, 43, 180, W_AUTOSG, 15); b.foe(CT_THUG, 54, 42, 180, W_SMG, 15); b.foe(CT_THUG, 40, 45, 180, W_PISTOL, 15); b.foe(CT_THUG, 58, 45, 180, W_PIPE, 15);
}
// 5 ---------------------------------------------------------------- The Anvil Room
void m5(LB& b) {
    b.begin(58, 62); b.theme(0x34241e, 0xffeee0, 0x704a34, .45f, WT_BRICK, 5); b.L.crowd = true;
    b.room(24, 53, 9, 6, F_CONCRETE); b.light(28, 56, 7, 0xffa060, .9f, 1); b.door(28, 52, 'h');
    b.room(18, 44, 21, 8, F_CONCRETE); b.light(24, 48, 7, 0xffb070, .9f); b.light(34, 48, 7, 0xffb070, .8f); b.prop(P_FILECAB, 19, 44.8f, 0, 1, "Weapon check"); b.row(P_FILECAB, 19.8f, 44.8f, 5, .8f, 0); b.prop(P_BENCH, 24, 51.2f); b.prop(P_BENCH, 33, 51.2f);
    b.room(6, 44, 11, 12, F_BATH); b.door(17, 48, 'v'); b.row(P_BENCH, 9, 48, 2, 4, 0, 90); b.light(11, 50, 7, 0xd8f4ff, .9f, 1); b.folio(0, 7.2f, 54.6f); b.health(15.6f, 45.2f);
    b.room(14, 14, 30, 29, F_CONCRETE); b.door2(27, 43, 'h');
    b.floor(22, 22, 14, 13, F_CANVAS); for (float x : {22.f, 36.f}) for (float y : {22.f, 35.f}) b.prop(P_POST, x, y); for (float y : {22.f, 35.f}) { b.prop(P_POST, 26.6f, y); b.prop(P_POST, 31.4f, y); } b.spot(29, 28.5f, 13, 0xfff0d0, 1.5f, 0, 181); b.light(17, 18, 7, 0xff5030, .9f); b.light(41, 18, 7, 0xff5030, .9f); b.light(17, 39, 7, 0xff5030, .9f); b.light(41, 39, 7, 0xff5030, .9f);
    b.row(P_BENCH, 16, 25, 3, 0, 3.6f, 90); b.row(P_BENCH, 42, 25, 3, 0, 3.6f, 90); b.row(P_BENCH, 24, 16, 3, 5, 0); b.prop(P_CRATE, 15, 41.6f); b.prop(P_CRATE, 42.8f, 41.6f); b.prop(P_WEIGHTS, 40, 41.6f); b.prop(P_WEIGHTS, 18.6f, 41.8f); b.prop(P_BARREL, 43, 15); b.neon("HOUSE RULES", 29, 14.4f, 0, 0xff4020, 2, .1f);
    b.item(IT_WEAPON, 40.6f, 16, W_PIPE); b.item(IT_WEAPON, 16, 16, W_HAMMER); b.item(IT_WEAPON, 17, 41, W_BOTTLE);
    b.room(46, 14, 10, 12, F_CARPET); b.door(45, 19, 'v'); b.wall(44, 14, 2, 12); b.doorway(44, 19, false); b.doorway(45, 19, false); b.deskSet(51, 18); b.prop(P_SAFE, 54.8f, 15); b.prop(P_SOFA, 50, 25, 180); b.floorLamp(47, 15); b.light(51, 20, 7, 0xffb060, 1); b.folio(1, 54.6f, 24.6f);
    b.room(2, 14, 11, 14, F_GRATE); b.door(13, 20, 'v'); b.floor(4, 21, 5, 5, F_PIT); b.light(7, 18, 7, 0xff6020, 1.1f, 1); b.row(P_BARREL, 3, 15, 2, .8f, .4f); b.ammo(11.6f, 26.6f);
    b.room(24, 3, 11, 10, F_CONCRETE); b.door2(29, 13, 'h', 2); b.light(29, 8, 8, 0xffe0b0, 1); b.row(P_CRATE, 25, 4, 2, 0, 1.3f); b.prop(P_LEDGER, 33, 4, 0, 6, "Bout ledger"); b.room(36, 3, 18, 4, F_CONCRETE); b.gap(35, 4, 1, 2, F_CONCRETE); b.light(46, 5, 7, 0x90b0ff, .9f);
    b.start(28.5f, 57);
    b.foe(CT_GUARD, 22, 49.6f, -20, W_PISTOL, 4); b.foe(CT_GUARD, 36, 48, 180, W_PISTOL, 4);
    b.foe(CT_THUG, 24, 19.6f, 60, W_FISTS, 10); b.foe(CT_THUG, 34, 19.6f, 120, W_FISTS, 10); b.foe(CT_THUG, 29, 18.6f, 90, W_PIPE, 10);
    b.foe(CT_THUG, 18, 30, 0, W_KNIFE, 11); b.foe(CT_THUG, 40, 30, 180, W_PIPE, 11); b.foe(CT_THUG, 29, 18.6f, 90, W_FISTS, 11); b.foe(CT_ELITE, 33, 18.6f, 90, W_KNIFE, 11);
    b.boss(BOSS_ANVIL, 29, 18.4f, 90, W_HAMMER, 12);
    b.foe(CT_GUARD, 51, 21, 180, W_SMG, 13); b.foe(CT_GUARD, 18, 16.6f, 0, W_PUMP, 13); b.foe(CT_GUARD, 40, 38, -90, W_SMG, 13); b.foe(CT_GUARD, 19, 38, -90, W_PISTOL, 13); b.foe(CT_GUARD, 29, 9, 90, W_PUMP, 13); b.foe(CT_TAC, 48, 5, 180, W_SMG, 13);
    for (int i = 0; i < 16; i++) { float a = i * .3927f; b.civ(29 + std::cos(a) * 11.4f, 28.5f + std::sin(a) * 11); }
}
// 6 ---------------------------------------------------------------- Calloway Actuarial, 41st floor
void m6(LB& b) {
    b.begin(82, 58); b.theme(0x2a3444, 0xeef6ff, 0x506888, .16f, WT_PANEL, 6);
    b.room(1, 1, 80, 56, F_PIT); b.wall(7, 7, 68, 44); b.room(8, 8, 66, 42, F_OFFICE);
    for (int x = 12; x < 70; x += 8) { b.glass(x, 7, 4, 'h', F_OFFICE); b.glass(x, 50, 4, 'h', F_OFFICE); } for (int y = 12; y < 46; y += 8) { b.glass(7, y, 4, 'v', F_OFFICE); b.glass(74, y, 4, 'v', F_OFFICE); }
    b.wall(35, 23, 12, 12); Prop& e = b.prop(P_ELEV, 41, 35.2f, 0, 5, "Express lift"); (void)e; b.prop(P_ELEV, 38, 22.8f, 180);
    b.floor(33, 21, 16, 2, F_MARBLE); b.floor(33, 35, 16, 5, F_MARBLE); b.floor(33, 21, 2, 19, F_MARBLE); b.floor(47, 21, 2, 19, F_MARBLE);
    for (int r = 0; r < 3; r++) for (int i = 0; i < 4; i++) { b.deskSet(12 + i * 5, 26 + r * 4.6f); if (i < 3) b.prop(P_PLANT, 14.5f + i * 5, 25.4f + r * 4.6f); }
    b.wall(8, 21, 23, 1); b.gap(14, 21, 2, 1, F_OFFICE); b.gap(26, 21, 2, 1, F_OFFICE); b.wall(19, 8, 1, 13); b.door(19, 16, 'v'); b.wall(31, 8, 1, 14); b.door(31, 12, 'v'); b.glass(8 + 1, 21, 4, 'h', F_OFFICE); b.glass(20, 21, 4, 'h', F_OFFICE);
    b.prop(P_TABLE, 12, 14); b.prop(P_TABLE, 13.7f, 14); for (int i = 0; i < 3; i++) { b.prop(P_CHAIR, 11.4f + i * 1.4f, 12.8f, 90); b.prop(P_CHAIR, 11.4f + i * 1.4f, 15.3f, -90); } b.prop(P_TERMINAL, 25, 11, 0, 1, "Policy terminal"); b.prop(P_SHELF, 22, 8.5f); b.prop(P_SHELF, 28, 8.5f); b.folio(0, 9, 9);
    // server room
    b.wall(50, 21, 24, 1); b.wall(50, 8, 1, 14); b.door(50, 15, 'v'); b.door(60, 21, 'h'); for (int i = 0; i < 6; i++) { b.prop(P_RACK, 54 + i * 3, 11); b.prop(P_RACK, 54 + i * 3, 17); } b.floor(51, 8, 23, 13, F_GRATE); b.prop(P_TERMINAL, 72, 14, 90, 2, "Core terminal"); b.light(56, 14, 8, 0x60a0ff, 1); b.light(67, 14, 8, 0x60a0ff, 1);
    b.prop(P_TERMINAL, 41, 11, 0, 1, "Policy terminal"); b.prop(P_SOFA, 36, 9, 0); b.prop(P_SOFA, 46, 9, 0); b.prop(P_VEND, 34, 20, 90); b.prop(P_ALARM, 33.2f, 27, 90); b.prop(P_ALARM, 48.8f, 27, -90);
    // executive side
    b.wall(56, 24, 1, 26); b.gap(56, 36, 1, 3, F_PARQUET); b.floor(57, 22, 17, 28, F_PARQUET); b.prop(P_DESK, 70, 36, 90); b.prop(P_ARMCHAIR, 72, 36, 90); b.prop(P_SOFA, 62, 25, 0); b.prop(P_TABLE, 62, 27); b.prop(P_STATUE, 59, 47); b.prop(P_STATUE, 59, 25); b.row(P_PLANT, 73, 23, 2, 0, 25); b.prop(P_POOL, 65, 44); b.floorLamp(73, 33); b.floorLamp(73, 39); b.prop(P_TERMINAL, 52.6f, 46, 0, 1, "Policy terminal"); b.deskSet(52, 40); b.deskSet(52, 28); b.folio(1, 72.6f, 48.6f);
    for (float x : {14.f, 24.f}) for (float y : {27.f, 34.f, 45.f}) b.light(x, y, 8, 0xd8ecff, .85f); b.light(13, 14, 7, 0xd8ecff, .8f); b.light(25, 14, 7, 0xd8ecff, .8f); b.light(41, 14, 8, 0xffe4c0, .9f); b.light(41, 38, 8, 0xffe4c0, .9f); b.light(41, 46, 8, 0xd8ecff, .8f); b.light(52, 34, 7, 0xd8ecff, .8f); b.light(64, 29, 8, 0xffb060, 1); b.light(66, 43, 8, 0xffb060, 1); b.light(52.6f, 44.5f, 6, 0xd8ecff, .8f);
    b.row(P_BENCH, 38, 48.4f, 2, 5, 0); b.prop(P_PLANT, 34, 48); b.health(9, 48.6f); b.ammo(47.6f, 47.8f); b.health(73, 9.2f); b.prop(P_EXTING, 32.4f, 36); b.prop(P_EXTING, 55.4f, 23);
    b.start(41, 37);
    b.foe(CT_GUARD, 41, 45, 90, W_PISTOL, 0, {{41, 45}, {30, 45}, {30, 38}}); b.foe(CT_GUARD, 16, 28, 0, W_PISTOL, 0, {{16, 28}, {28, 28}}); b.foe(CT_GUARD, 24, 37, 0, W_SMG); b.foe(CT_GUARD, 25, 17, 90, W_PISTOL); b.foe(CT_GUARD, 14, 17, 90, W_REVOLVER); b.foe(CT_GUARD, 44, 14, 90, W_SMG); b.foe(CT_GUARD, 37, 17, 90, W_PISTOL); b.foe(CT_GUARD, 53, 36, 180, W_PISTOL); b.foe(CT_GUARD, 53.6f, 48.4f, -90, W_PUMP);
    b.foe(CT_TAC, 57, 14, 180, W_SMG); b.foe(CT_TAC, 69, 12, 180, W_RIFLE); b.foe(CT_TAC, 64, 32, 180, W_RIFLE, 3); b.foe(CT_ELITE, 60, 42, 180, W_PISTOL45, 3);
    b.foe(CT_TAC, 38, 37, 90, W_SMG, 10); b.foe(CT_TAC, 44, 37, 90, W_SMG, 10); b.foe(CT_TAC, 40, 37, 90, W_RIFLE, 11); b.foe(CT_TAC, 43, 37, 90, W_PUMP, 11); b.foe(CT_TAC, 41, 38, 90, W_SMG, 11);
    b.boss(BOSS_TELLER, 68, 36, 180, W_PISTOL45, 5); b.foe(CT_TAC, 62, 40, 180, W_SMG, 5); b.foe(CT_TAC, 62, 31, 180, W_SMG, 5);
}
// 7 ---------------------------------------------------------------- Level Minus Six
void m7(LB& b) {
    b.begin(92, 46); b.theme(0x12141c, 0xf0fff4, 0x3a4c44, .5f, WT_CONCRETE, 7);
    b.room(3, 3, 40, 39, F_PARKING); b.room(49, 3, 40, 39, F_PARKING); b.gap(43, 6, 6, 5, F_PARKING); b.gap(43, 34, 6, 5, F_PARKING);
    for (int s = 0; s < 2; s++) for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) b.prop(P_PILLAR, 8 + s * 46 + i * 10, 8 + j * 9.5f);
    for (int s = 0; s < 2; s++) { float o = s * 46.f; for (int i = 0; i < 7; i++) { if ((i + s) % 3) b.prop(P_CAR, 6.6f + o + i * 5.2f, 4.9f, (i % 2) * 180.f); if ((i + s * 2) % 4) b.prop(P_CAR, 6.6f + o + i * 5.2f, 40, (i % 2) * 180.f + 180); } for (int i = 0; i < 4; i++) if ((i + s) % 4 != 1) { b.prop(P_CAR, 15.4f + o + i * 5.4f - (i > 1), 17.6f, 0); b.prop(P_CAR, 13 + o + i * 6, 27.6f, 180); } }
    b.prop(P_VAN, 23, 22.6f, 90); b.prop(P_VAN, 70, 22.6f, 90); b.row(P_BARREL, 41, 22, 2, .3f, .9f); b.row(P_BARREL, 51, 27, 2, .9f, .3f); b.prop(P_EXTING, 42.4f, 12); b.prop(P_EXTING, 50, 33);
    // booths
    b.wall(3, 17, 8, 9); b.room(4, 18, 6, 7, F_CONCRETE); b.door(10, 21, 'v'); b.prop(P_BREAKER, 4.3f, 21, 90, 1, "Generator A"); b.light(7, 21.5f, 5, 0xff4030, 1, 1); b.folio(0, 9, 24); b.ammo(5, 24);
    b.wall(81, 17, 8, 9); b.room(82, 18, 6, 7, F_CONCRETE); b.door(81, 21, 'v'); b.prop(P_BREAKER, 87.7f, 21, 90, 1, "Generator B"); b.light(85, 21.5f, 5, 0xff4030, 1, 1); b.health(83, 24);
    b.wall(43, 16, 6, 13); b.room(44, 17, 4, 11, F_OFFICE); b.door(48, 22, 'v'); b.deskSet(46, 19); b.light(46, 22, 6, 0xc0e0ff, .9f); b.folio(1, 45, 27); b.prop(P_ALARM, 47, 17.3f);
    for (float x : {13.f, 33.f, 59.f, 79.f}) for (float y : {12.6f, 32.f}) b.light(x, y, 9, 0xd8ffe0, 1.1f, 1, 2); for (auto& l : b.w.lights) if (l.circuit == 2) l.on = false;
    b.light(46, 8.5f, 6, 0xff3020, .8f, 2); b.light(46, 36.5f, 6, 0xff3020, .8f, 2); b.neon("EXIT", 88.4f, 32, 90, 0x40ff80, 1); b.prop(P_TURNSTILE, 86.5f, 30.6f, 90); b.neon("P-6", 23, 3.3f, 0, 0xffc040, 2); b.neon("P-6", 69, 3.3f, 0, 0xffc040, 2);
    b.start(5, 8);
    b.foe(CT_GUARD, 20, 13, 180, W_PISTOL, 0, {{20, 13}, {36, 13}}); b.foe(CT_GUARD, 30, 22, 180, W_SMG); b.foe(CT_GUARD, 14, 33, 0, W_PISTOL, 0, {{14, 33}, {38, 33}}); b.foe(CT_GUARD, 7.6f, 22, 0, W_PUMP); b.foe(CT_TAC, 38, 9, 180, W_SMG); b.foe(CT_TAC, 38, 36, 180, W_RIFLE);
    b.foe(CT_TAC, 54, 9, 180, W_SMG); b.foe(CT_GUARD, 62, 13, 180, W_PISTOL, 0, {{62, 13}, {80, 13}}); b.foe(CT_TAC, 60, 33, 180, W_RIFLE, 0, {{60, 33}, {78, 33}}); b.foe(CT_GUARD, 78, 21, 180, W_SMG); b.foe(CT_GUARD, 46, 25, -90, W_PISTOL); b.foe(CT_HEAVY, 73, 33, 180, W_PUMP);
    b.boss(BOSS_JUNO, 70, 13, 180, W_MARKSMAN, 15); b.foe(CT_TAC, 66, 32, 180, W_SMG, 15); b.foe(CT_TAC, 75, 12, 180, W_SMG, 15); b.foe(CT_TAC, 80, 32, 180, W_SMG, 16); b.foe(CT_TAC, 82, 35, 180, W_PUMP, 16);
}
// 8 ---------------------------------------------------------------- The Ashe estate
void m8(LB& b) {
    b.begin(96, 68); b.theme(0x2a3454, 0xf0f0ff, 0x50649c, .4f, WT_STONE, 8); b.L.snow = .0f;
    b.room(2, 34, 92, 32, F_GRASS); b.floor(44, 34, 8, 32, F_GRAVEL); b.floor(30, 46, 36, 8, F_GRAVEL); b.prop(P_FOUNTAIN, 48, 50); b.lamp(42, 60, 0xffd8a0, 9); b.lamp(54, 60, 0xffd8a0, 9); b.lamp(42, 40, 0xffd8a0, 9); b.lamp(54, 40, 0xffd8a0, 9); b.lamp(31, 50, 0xffd8a0, 8); b.lamp(65, 50, 0xffd8a0, 8);
    // hedge maze, west
    const char* maze[] = {"#########.####", "#...#.....#..#", "#.#.#.###.#.##", "#.#...#...#..#", "#.#####.####.#", "#.....#......#", "###.#.######.#", "#...#........#", "####.#########"};
    for (int j = 0; j < 9; j++) for (int i = 0; i < 14; i++) if (maze[j][i] == '#') { b.prop(P_HEDGE, 5.5f + i * 1.5f, 38.5f + j * 1.5f); } b.folio(0, 14, 45.3f); b.light(14, 45, 7, 0x80a0ff, .7f);
    b.row(P_HEDGE, 68, 38, 12, 1.05f, 0); b.row(P_HEDGE, 68, 62, 12, 1.05f, 0); b.row(P_HEDGE, 30, 62, 8, 1.05f, 0); b.row(P_STATUE, 72, 44, 3, 5, 0); b.row(P_STATUE, 72, 56, 3, 5, 0); b.row(P_BENCH, 74.5f, 50, 2, 5, 0); b.floor(70, 47, 16, 6, F_WATER); b.row(P_BENCH, 36, 44.6f, 2, 22, 0); b.lamp(88, 50, 0xffd8a0, 9); b.light(78, 50, 8, 0x60a0ff, .9f);
    // the house
    b.room(38, 18, 20, 15, F_CHECKER); b.door2(47, 33, 'h'); b.floor(46, 18, 4, 15, F_CARPET); b.prop(P_PILLAR, 42, 22); b.prop(P_PILLAR, 54, 22); b.prop(P_PILLAR, 42, 29); b.prop(P_PILLAR, 54, 29); b.prop(P_STATUE, 39.4f, 19.4f); b.prop(P_STATUE, 56.6f, 19.4f); b.light(48, 25, 11, 0xffd090, 1.15f); b.prop(P_CLOCK, 39, 31, -90); b.glass(40, 33, 4, 'h', F_CHECKER); b.glass(52, 33, 4, 'h', F_CHECKER);
    b.room(18, 18, 19, 15, F_PARQUET); b.door(37, 25, 'v'); b.row(P_SHELF, 20, 18.5f, 4, 2.4f, 0); b.row(P_SHELF, 32.8f, 18.5f, 2, 2.2f, 0); b.row(P_SHELF, 20, 32.4f, 4, 2.4f, 0, 180); for (int i = 0; i < 3; i++) { b.prop(P_SHELF, 22 + i * 4.6f, 23, 90); b.prop(P_SHELF, 22 + i * 4.6f, 27.6f, 90); } b.prop(P_SAFE, 18.9f, 25, 0, 1, "Ashe's safe"); b.prop(P_ARMCHAIR, 34, 30, 200); b.floorLamp(35.6f, 31.4f); b.floorLamp(19, 20.4f); b.light(27, 25.4f, 9, 0xffb060, .95f); b.folio(1, 19, 31); b.glass(29, 33, 6, 'h', F_PARQUET);
    b.room(59, 18, 19, 15, F_WOOD); b.door(58, 25, 'v'); for (int i = 0; i < 4; i++) b.prop(P_TABLE, 64.2f + i * 1.65f, 25.5f); for (int i = 0; i < 5; i++) { b.prop(P_CHAIR, 63.7f + i * 1.5f, 24, 90); b.prop(P_CHAIR, 63.7f + i * 1.5f, 27, -90); } b.prop(P_PIANO, 75, 21); b.prop(P_BAR, 62, 18.6f); b.light(67, 25, 9, 0xffa850, 1); b.floorLamp(76.6f, 31.4f); b.glass(64, 33, 6, 'h', F_WOOD); b.health(76.6f, 30);
    b.room(18, 7, 19, 10, F_CARPET); b.door(30, 17, 'h'); b.prop(P_BED, 22, 9.2f); b.floorLamp(24.6f, 8); b.prop(P_SOFA, 32, 8); b.prop(P_DESK, 34, 15.6f, 180); b.light(28, 12, 8, 0xff9070, .9f); b.ammo(19, 15.6f);
    // conservatory
    b.room(38, 3, 40, 14, F_BATH); b.door2(47, 17, 'h'); for (int x = 40; x < 76; x += 6) b.glass(x, 2, 4, 'h', F_BATH); b.room(38, 1, 40, 1, F_GRASS); for (int i = 0; i < 9; i++) { b.prop(P_PLANT, 42 + i * 4, 5 + (i % 3)); b.prop(P_PLANT, 43 + i * 4, 15 - (i % 2)); } b.prop(P_FOUNTAIN, 58, 10); b.row(P_BENCH, 50, 10, 2, 16, 0, 90); b.prop(P_TABLE, 72, 9); b.light(46, 9, 8, 0xa0ffd0, .9f); b.light(58, 9, 9, 0xb0e0ff, 1); b.light(70, 9, 8, 0xa0ffd0, .9f); b.prop(P_PILLAR, 52, 6); b.prop(P_PILLAR, 64, 6); b.prop(P_PILLAR, 52, 14); b.prop(P_PILLAR, 64, 14);
    b.gap(78, 9, 6, 3, F_GRAVEL); b.room(84, 9, 4, 25, F_GRAVEL); b.lamp(86, 14, 0xffd8a0, 8); b.lamp(86, 26, 0xffd8a0, 8); b.prop(P_CAR, 48, 63.6f, 90); b.prop(P_CAR, 91, 62, 0, 7);
    b.start(48, 60);
    b.foe(CT_GUARD, 40, 53, 180, W_SMG, 0, {{40, 53}, {40, 43}, {56, 43}, {56, 53}}); b.foe(CT_GUARD, 60, 47, 180, W_RIFLE, 0, {{60, 47}, {33, 47}}); b.foe(CT_GUARD, 22, 42, 0, W_PUMP); b.foe(CT_GUARD, 88, 43, 180, W_SMG, 0, {{88, 43}, {70, 43}}); b.foe(CT_GUARD, 44, 36, 90, W_PISTOL45); b.foe(CT_GUARD, 52, 36, 90, W_PISTOL45);
    b.foe(CT_ELITE, 45, 25, 90, W_SMG2); b.foe(CT_GUARD, 51, 21, 90, W_PUMP); b.foe(CT_ELITE, 24, 25, 0, W_PISTOL45); b.foe(CT_GUARD, 33, 25, 0, W_SMG); b.foe(CT_GUARD, 62, 22, 90, W_SMG); b.foe(CT_GUARD, 73, 28, 180, W_RIFLE); b.foe(CT_HEAVY, 27, 13, 90, W_AUTOSG);
    b.boss(BOSS_ASHE, 70, 10, 180, W_SWORD, 15); b.foe(CT_ELITE, 60, 5, 180, W_SMG2, 15); b.foe(CT_ELITE, 60, 14.4f, 180, W_SWORD, 15); b.foe(CT_GUARD, 86, 20, -90, W_RIFLE, 16); b.foe(CT_TAC, 85, 31, -90, W_SMG, 16); b.foe(CT_TAC, 78, 58, 0, W_RIFLE, 16);
}
// 9 ---------------------------------------------------------------- The Tontine
void m9(LB& b) {
    b.begin(86, 64); b.theme(0x2e2624, 0xfff2ea, 0x6a4c40, .28f, WT_STONE, 9);
    b.room(34, 52, 18, 9, F_MARBLE); b.light(43, 56, 9, 0xffd090, 1); b.prop(P_STATUE, 36, 54); b.prop(P_STATUE, 50, 54); b.row(P_TURNSTILE, 40.6f, 52.6f, 4, 1.6f, 0, 90); b.wall(34, 51, 18, 1); b.gap(41, 51, 4, 1, F_MARBLE);
    b.room(28, 36, 30, 15, F_MARBLE); b.floor(40, 36, 6, 15, F_CARPET); for (float x : {33.f, 53.f}) for (float y : {39.f, 43.f, 47.f}) b.prop(P_PILLAR, x, y); b.prop(P_BAR, 36, 41, 90); b.prop(P_BAR, 50, 41, 90); b.light(36, 44, 9, 0xffc888, 1); b.light(50, 44, 9, 0xffc888, 1); b.neon("SURVIVORSHIP", 43, 36.4f, 0, 0xffb050, 2);
    b.room(14, 38, 13, 12, F_OFFICE); b.door(27, 43, 'v'); b.prop(P_TERMINAL, 15.6f, 44, -90, 1, "Vault control"); b.deskSet(20, 41); b.deskSet(20, 47); b.row(P_RACK, 25, 39.4f, 1, 0, 0); b.light(20, 44, 8, 0xc8e0ff, .9f); b.health(15, 49); b.prop(P_ALARM, 20, 38.3f);
    b.room(59, 38, 13, 12, F_CONCRETE); b.door(58, 43, 'v'); b.row(P_WEIGHTS, 62, 40, 2, 5, 0); b.row(P_FILECAB, 71, 42, 6, 0, 1, 90); b.light(65, 44, 8, 0xffe0c0, .9f); b.ammo(60, 49); b.ammo(61, 49); b.item(IT_WEAPON, 64, 47.6f, W_BATTLE); b.folio(0, 71, 49);
    // archive
    b.room(6, 14, 28, 21, F_PARQUET); b.door2(30, 35, 'h'); for (int i = 0; i < 5; i++) for (int j = 0; j < 4; j++) if (!(i == 2 && j == 1)) b.prop(P_SHELF, 9.6f + i * 5, 17.4f + j * 4.6f, 90); b.light(12, 19, 8, 0xffb060, .9f, 1); b.light(24, 19, 8, 0xffb060, .9f); b.light(12, 30, 8, 0xffb060, .9f); b.light(24, 30, 8, 0xffb060, .9f); b.folio(1, 7, 15); b.floorLamp(33, 15);
    // vault corridor
    b.room(35, 24, 16, 11, F_MARBLE); b.door2(42, 35, 'h', 3); b.door(34, 28, 'v'); b.prop(P_SAFE, 36, 33.6f); b.prop(P_SAFE, 50, 33.6f); b.prop(P_PILLAR, 39, 29); b.prop(P_PILLAR, 47, 29); b.light(43, 29, 9, 0xffd8a0, 1);
    b.room(52, 14, 28, 21, F_MARBLE); b.door(51, 28, 'v'); b.floor(60, 21, 6, 7, F_PIT); for (float x : {56.f, 70.f, 76.f}) for (float y : {18.f, 31.f}) b.prop(P_PILLAR, x, y); b.row(P_SAFE, 78.6f, 20, 5, 0, 2.4f); b.light(57, 24, 9, 0xa8c8ff, 1); b.light(72, 24, 9, 0xa8c8ff, 1); b.health(79, 33.6f); b.item(IT_WEAPON, 77, 15.4f, W_GRENADE);
    // boardroom
    b.room(34, 3, 18, 20, F_CARPET); b.door2(42, 23, 'h', 4); b.prop(P_TABLE, 41.8f, 11, 90); b.prop(P_TABLE, 44.2f, 11, 90); b.prop(P_TABLE, 41.8f, 13, 90); b.prop(P_TABLE, 44.2f, 13, 90); b.prop(P_TABLE, 43, 9.6f); b.prop(P_TABLE, 43, 14.6f); for (int i = 0; i < 12; i++) { float a = i * PI / 6; b.prop(P_CHAIR, 43 + std::cos(a) * 3.1f, 12 + std::sin(a) * 4, a * RAD2DEG + 180); } b.prop(P_LEDGER, 43, 12, 0, 5, "The Tontine register"); b.light(43, 12, 11, 0xffb868, 1.3f); b.prop(P_CLOCK, 43, 3.6f); b.row(P_STATUE, 36, 5, 3, 0, 7); b.row(P_STATUE, 50, 5, 3, 0, 7);
    b.door(52, 6, 'v'); b.room(53, 5, 12, 3, F_CONCRETE); b.light(58, 6, 6, 0x90ff90, .8f, 1);
    b.start(43, 58.6f);
    b.foe(CT_TAC, 38, 45, 90, W_SMG); b.foe(CT_TAC, 48, 45, 90, W_RIFLE); b.foe(CT_GUARD, 43, 39, 90, W_PISTOL45, 0, {{43, 39}, {43, 48}}); b.foe(CT_ELITE, 51, 38, 90, W_PISTOL45); b.foe(CT_TAC, 21, 43.6f, 0, W_SMG); b.foe(CT_GUARD, 17, 47, 0, W_REVOLVER); b.foe(CT_TAC, 65, 45, 180, W_PUMP); b.foe(CT_HEAVY, 63, 43, 180, W_AUTOSG);
    b.foe(CT_ELITE, 27, 25, 90, W_SWORD, 2); b.foe(CT_TAC, 12, 24, 0, W_RIFLE, 2); b.foe(CT_TAC, 17, 32, 0, W_SMG, 2); b.foe(CT_ELITE, 16.6f, 16, 45, W_SMG2, 2); b.foe(CT_TAC, 39, 26, 90, W_RIFLE, 3); b.foe(CT_TAC, 47, 26, 90, W_SMG, 3); b.foe(CT_ELITE, 56, 24, 180, W_MAGNUM, 3); b.foe(CT_TAC, 70, 20, 180, W_RIFLE, 3); b.foe(CT_HEAVY, 73, 28, 180, W_AUTOSG, 3); b.foe(CT_ELITE, 69, 30, 180, W_SMG2, 3);
    b.foe(CT_ELITE, 38, 5.4f, 60, W_SMG2, 15); b.foe(CT_ELITE, 48, 5.4f, 120, W_MAGNUM, 15); b.foe(CT_ELITE, 43, 6, 90, W_SWORD, 15); b.foe(CT_HEAVY, 43, 20.6f, -90, W_AUTOSG, 15);
    b.foe(CT_TAC, 40, 20.4f, -90, W_RIFLE, 16); b.foe(CT_TAC, 46, 20.4f, -90, W_RIFLE, 16); b.foe(CT_TAC, 43, 21.4f, -90, W_SMG, 16); b.foe(CT_ELITE, 45, 21.4f, -90, W_SMG2, 16);
}
// 10 --------------------------------------------------------------- The Registry
void m10(LB& b) {
    b.begin(84, 60); b.theme(0x4a5468, 0xf6faff, 0x9aa8c0, .75f, WT_CONCRETE, 10); b.L.snow = 1;
    b.room(3, 44, 40, 13, F_ASPHALT); b.lamp(8, 45.6f, 0xffd0a0, 9); b.lamp(24, 45.6f, 0xffd0a0, 9); b.lamp(39, 45.6f, 0xffd0a0, 9); b.prop(P_CAR, 6, 53, 0); b.prop(P_CAR, 14, 53, 180); b.prop(P_VAN, 28, 52.6f, 80); b.row(P_BENCH, 18, 46, 2, 4, 0); b.neon("REGISTRY FERRY", 22, 44.4f, 0, 0x60a8ff, 1, .4f); b.prop(P_BIN, 34, 45.4f);
    b.room(3, 22, 40, 21, F_CHECKER); b.door2(21, 43, 'h'); b.glass(8, 43, 8, 'h', F_CHECKER); b.glass(28, 43, 8, 'h', F_CHECKER); for (int r = 0; r < 3; r++) for (int i = 0; i < 4; i++) b.prop(P_BENCH, 9 + i * 7.6f, 28.4f + r * 4); for (float x : {13.f, 32.f}) for (float y : {26.f, 38.f}) b.prop(P_PILLAR, x, y); b.prop(P_VEND, 5, 22.6f); b.prop(P_VEND, 6.4f, 22.6f); b.row(P_TURNSTILE, 41, 29, 3, 0, 1.9f, 0); b.light(13, 32, 9, 0xe8f0ff, .9f, 1); b.light(31, 32, 9, 0xe8f0ff, .9f); b.prop(P_CLOCK, 22, 22.6f); b.neon("DEPARTURES", 30, 22.4f, 0, 0xffb040, 1); b.folio(0, 4, 41.6f);
    b.room(3, 10, 18, 11, F_OFFICE); b.door(12, 21, 'h'); b.deskSet(8, 14); b.deskSet(14, 14); b.row(P_FILECAB, 4, 10.6f, 8, .8f, 0); b.light(12, 15, 8, 0xc8e0ff, .9f); b.health(19.6f, 11.4f); b.ammo(4, 19.6f); b.prop(P_TERMINAL, 18, 18.8f, 180, 1, "Gangway control"); b.room(22, 10, 21, 11, F_CONCRETE); b.door(30, 21, 'h'); b.door(21, 15, 'v'); b.row(P_CRATE, 26, 12, 3, 3, 0); b.row(P_BARREL, 38, 12, 3, 1, .3f); b.light(32, 15, 8, 0xffd0a0, .9f, 1); b.folio(1, 41.6f, 19.6f); b.item(IT_WEAPON, 24, 19.6f, W_MAGNUM);
    // water and ferry
    b.room(44, 3, 38, 54, F_WATER); b.gap(43, 27, 1, 6, F_DOCK); b.floor(44, 27, 6, 6, F_DOCK); b.floor(50, 8, 26, 44, F_DOCK); b.floor(50, 8, 2, 2, F_WATER); b.floor(74, 8, 2, 2, F_WATER); b.floor(50, 50, 2, 2, F_WATER); b.floor(74, 50, 2, 2, F_WATER); b.floor(58, 24, 3, 12, F_WATER); b.floor(66, 24, 3, 12, F_WATER);
    b.row(P_BENCH, 54, 14, 3, 0, 3, 90); b.row(P_BENCH, 72, 14, 3, 0, 3, 90); b.prop(P_CRATE, 53, 40); b.prop(P_CRATE, 54.2f, 40.4f, 15); b.prop(P_CRATE, 72, 42); b.prop(P_BIGCRATE, 63.4f, 40.6f); b.prop(P_PILLAR, 55, 24); b.prop(P_PILLAR, 72, 24); b.prop(P_PILLAR, 55, 36); b.prop(P_PILLAR, 72, 36); b.prop(P_BARREL, 74, 46); b.prop(P_EXTING, 52, 33); b.lamp(52, 26, 0xffd8a0, 9); b.lamp(74.6f, 30, 0xffd8a0, 9); b.lamp(63.4f, 47, 0xffd8a0, 9); b.lamp(63.4f, 21, 0xffd8a0, 9);
    b.wall(57, 9, 13, 9); b.room(58, 10, 11, 7, F_WOOD); b.door2(62, 17, 'h', 5); b.prop(P_DESK, 63.5f, 12); b.floorLamp(59, 10.8f); b.floorLamp(68, 10.8f); b.light(63.5f, 13, 7, 0xffb868, 1.1f); b.prop(P_LEDGER, 61, 14.6f, 0, 8, "Sign the register"); b.prop(P_LAMP, 66.4f, 14.6f, 0, 9, "Burn the register"); b.prop(P_CLOCK, 58.6f, 15.6f, -90); b.light(66.4f, 14.6f, 4, 0xff7030, .8f);
    b.start(20, 55);
    b.foe(CT_TAC, 12, 48, 90, W_RIFLE); b.foe(CT_TAC, 32, 48, 90, W_SMG, 0, {{32, 48}, {16, 48}}); b.foe(CT_ELITE, 22, 40, 90, W_PISTOL45); b.foe(CT_TAC, 10, 31, 90, W_SMG); b.foe(CT_TAC, 34, 31, 90, W_RIFLE); b.foe(CT_HEAVY, 21, 26, 90, W_AUTOSG); b.foe(CT_ELITE, 37, 25, 90, W_MARKSMAN); b.foe(CT_TAC, 10, 17, 90, W_SMG); b.foe(CT_TAC, 27, 15, 180, W_PUMP); b.foe(CT_ELITE, 37, 17, 180, W_SMG2);
    b.foe(CT_ELITE, 53, 28, 180, W_SMG2, 14); b.foe(CT_TAC, 63, 38, 180, W_RIFLE, 14); b.foe(CT_TAC, 63, 22, 180, W_RIFLE, 14); b.foe(CT_HEAVY, 63.4f, 30, 180, W_AUTOSG, 14);
    b.boss(BOSS_PROXY, 63.4f, 30, 180, W_PISTOL45, 15);
}
// ------------------------------------------------------------------ safehouse, training, survival
void safehouse(LB& b) {
    b.begin(34, 26); b.theme(0x342a24, 0xfff4e4, 0x705038, .2f, WT_WOOD, 0);
    b.room(4, 4, 16, 12, F_WOOD); b.floor(9, 7, 7, 5, F_CARPET); b.room(21, 4, 9, 12, F_CONCRETE); b.door(20, 9, 'v'); b.room(4, 17, 12, 6, F_BATH); b.door(9, 16, 'h');
    b.prop(P_PIANO, 17.6f, 6); b.prop(P_ARMCHAIR, 8, 8, 0); b.prop(P_SOFA, 12, 5, 0); b.prop(P_ROUND, 12, 9); b.prop(P_CLOCK, 5, 4.6f); b.prop(P_CLOCK, 6.4f, 4.6f); b.row(P_SHELF, 6, 15.4f, 1, 0, 0, 180); b.prop(P_DESK, 16.6f, 14.6f, 180); b.floorLamp(5, 13); b.floorLamp(18.8f, 12); b.light(12, 9, 9, 0xffb868, 1); b.prop(P_BENCHWORK, 26, 4.8f); b.row(P_CRATE, 22, 14.6f, 2, 1.3f, 0); b.prop(P_WEIGHTS, 27.6f, 12, 90); b.light(25.6f, 9, 8, 0xe8f0ff, .9f); b.light(10, 20, 6, 0xd8f4ff, .9f); b.prop(P_BED, 13, 20.6f, 90); b.health(5, 21);
    for (int i = 0; i < 6; i++) b.item(IT_WEAPON, 22.4f + (i % 3) * 2.6f, 6.8f + (i / 3) * 1.6f, pick<WId>({W_PISTOL, W_REVOLVER, W_SMG, W_PUMP, W_RIFLE, W_SWORD}, i));
    b.start(12, 11.4f);
}
void training(LB& b) {
    b.begin(60, 44); b.theme(0x343a44, 0xf4f8ff, 0x606c80, .12f, WT_CONCRETE, 0);
    b.room(4, 4, 52, 36, F_CONCRETE); b.wall(22, 4, 1, 14); b.wall(38, 4, 1, 14); b.floor(5, 5, 16, 12, F_PARKING); b.floor(24, 26, 14, 12, F_CANVAS); b.floor(42, 26, 11, 10, F_CLUB);
    b.row(P_BAR, 9, 15.6f, 3, 3.1f, 0); for (int i = 0; i < 4; i++) b.foe(CT_DUMMY, 7.5f + i * 3.6f, 6.4f, 90, W_FISTS); b.neon("RANGE", 13, 4.4f, 0, 0xffb040, 1); b.neon("COVER", 30, 4.4f, 0, 0x60c0ff, 1); b.neon("BREAKAGE", 47, 4.4f, 0, 0xff5040, 1);
    b.prop(P_CRATE, 26, 13); b.prop(P_CRATE, 27.2f, 13); b.prop(P_TABLE, 31, 11); b.prop(P_CRATE, 35, 14); b.prop(P_PILLAR, 29, 8); b.prop(P_SOFA, 34, 8);
    b.row(P_ROUND, 42, 8, 3, 4.4f, 0); b.row(P_CHAIR, 42, 10, 5, 2, 0); b.row(P_BOTTLE, 42, 7.8f, 3, 4.4f, 0); b.prop(P_BARREL, 54, 6); b.prop(P_LAMP, 40, 6); b.prop(P_EXTING, 54, 14); b.prop(P_VEND, 41, 16.6f); b.glass(44, 18, 6, 'h', F_CONCRETE); b.wall(39, 18, 5, 1); b.wall(50, 18, 6, 1); b.gap(40, 18, 2, 1, F_CONCRETE);
    for (float x : {24.f, 38.f}) for (float y : {26.f, 38.f}) b.prop(P_POST, x, y); b.neon("SPARRING", 31, 39.6f, 180, 0xff5050, 1); b.floor(46, 29, 4, 4, F_PIT); b.neon("LONG DROP", 47.6f, 39.6f, 180, 0xb060ff, 1); b.row(P_WEIGHTS, 7, 38, 3, 4, 0);
    for (int i = 0; i < 4; i++) { b.light(11 + i * 13, 10, 10, 0xf0f4ff, .95f); b.light(11 + i * 13, 31, 11, 0xfff0dc, .95f); } b.light(30, 21, 9, 0xfff0dc, .8f);
    for (int i = 0; i < 12; i++) b.item(IT_WEAPON, 5.6f + (i % 6) * 1.8f, 24 + (i / 6) * 2, WId(W_PISTOL + i)); for (int i = 0; i < 8; i++) b.item(IT_WEAPON, 5.6f + (i % 6) * 1.8f, 28 + (i / 6) * 2, WId(W_KNIFE + i)); b.ammo(6, 33); b.ammo(7.4f, 33); b.health(9, 33);
    b.start(18, 21);
}
void survival(LB& b) {
    b.begin(64, 50); b.theme(0x2a2436, 0xfff0f0, 0x604468, .42f, WT_BRICK, 8, .7f);
    b.room(4, 4, 56, 42, F_ASPHALT); b.floor(22, 16, 20, 18, F_CHECKER); b.floor(4, 4, 56, 3, F_SIDEWALK); b.floor(4, 43, 56, 3, F_SIDEWALK);
    b.wall(20, 14, 6, 1); b.wall(38, 14, 6, 1); b.wall(20, 35, 6, 1); b.wall(38, 35, 6, 1); b.wall(20, 14, 1, 6); b.wall(43, 14, 1, 6); b.wall(20, 30, 1, 6); b.wall(43, 30, 1, 6); b.glass(26, 14, 4, 'h', F_CHECKER); b.glass(34, 35, 4, 'h', F_CHECKER);
    b.prop(P_FOUNTAIN, 32, 25); b.tableSet(26, 19); b.tableSet(38, 31); b.tableSet(38, 19); b.tableSet(26, 31); b.prop(P_CAR, 10, 14, 20); b.prop(P_CAR, 53, 36, 200); b.prop(P_VAN, 52, 12, 100); b.prop(P_BIGCRATE, 11, 34); b.prop(P_BIGCRATE, 32, 9); b.prop(P_BIGCRATE, 32, 40.6f); b.floor(7, 22, 4, 6, F_PIT); b.floor(53, 22, 4, 6, F_PIT);
    b.row(P_BARREL, 17, 9, 2, .8f, .3f); b.row(P_BARREL, 46, 41, 2, .8f, .3f); b.prop(P_BARREL, 47, 24); b.prop(P_BARREL, 16.6f, 27); b.row(P_CRATE, 15, 18, 2, 0, 1.3f); b.row(P_CRATE, 48, 30, 2, 0, 1.3f); b.prop(P_DUMP, 24, 44.6f); b.prop(P_DUMP, 40, 5.4f); b.prop(P_EXTING, 21.6f, 22); b.prop(P_EXTING, 42.4f, 28);
    b.neon("THE ROOKERY", 32, 4.4f, 0, 0xff4060, 2, .1f); b.neon("NO REFUNDS", 32, 45.6f, 180, 0x40c0ff, 1); for (float x : {8.f, 56.f}) for (float y : {8.f, 42.f}) b.lamp(x, y, 0xffb070, 11); b.light(32, 25, 11, 0xffd8a0, 1.2f); b.light(16, 25, 7, 0xff5040, .8f, 2); b.light(48, 25, 7, 0x5080ff, .8f, 2);
    for (V2 s : {V2{6, 6}, {58, 6}, {6, 44}, {58, 44}, {32, 5.6f}, {32, 44.4f}, {5.4f, 18}, {58.4f, 32}}) b.w.spawns.push_back(LB::T(s.x, s.y));
    b.item(IT_WEAPON, 30, 21, W_SMG); b.item(IT_WEAPON, 34, 29, W_PUMP); b.health(24, 25); b.ammo(40, 25);
    b.start(32, 29);
}

void outline(Level& L) {                       // merge wall tiles into rectangles (physics) and boundary runs (light)
    vector<uint8_t> done(L.w * L.h, 0); L.wallRects.clear(); L.segs.clear();
    auto s = [&](int x, int y) { return L.in(x, y) && L.solid[y * L.w + x]; };
    auto edge = [&](int x, int y) { for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (L.in(x + i, y + j) && !L.solid[(y + j) * L.w + x + i]) return true; return false; };
    for (int y = 0; y < L.h; y++) for (int x = 0; x < L.w; x++) if (s(x, y) && !done[y * L.w + x] && edge(x, y)) {
        int ww = 1; while (s(x + ww, y) && !done[y * L.w + x + ww]) ww++;
        int hh = 1; for (bool ok = true; ok;) { for (int i = 0; i < ww; i++) if (!s(x + i, y + hh) || done[(y + hh) * L.w + x + i]) ok = false; if (ok) hh++; }
        for (int j = 0; j < hh; j++) for (int i = 0; i < ww; i++) done[(y + j) * L.w + x + i] = 1;
        L.wallRects.push_back({x, y, ww, hh});
    }
    for (int y = 0; y <= L.h; y++) for (int x = 0; x < L.w; x++) if (L.isSolid(x, y) != L.isSolid(x, y - 1)) { int e = x; bool a = L.isSolid(x, y); while (e < L.w && L.isSolid(e, y) != L.isSolid(e, y - 1) && L.isSolid(e, y) == a) e++; L.segs.push_back({LB::T(x, y), LB::T(e, y)}); x = e - 1; }
    for (int x = 0; x <= L.w; x++) for (int y = 0; y < L.h; y++) if (L.isSolid(x, y) != L.isSolid(x - 1, y)) { int e = y; bool a = L.isSolid(x, y); while (e < L.h && L.isSolid(x, e) != L.isSolid(x - 1, e) && L.isSolid(x, e) == a) e++; L.segs.push_back({LB::T(x, y), LB::T(x, e)}); y = e - 1; }
}
}  // namespace

void levelBuild(int m, World& w) {
    LB b(w);
    static void (*const F[M_TOTAL])(LB&) = {m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, safehouse, training, survival};
    F[std::clamp(m, 0, M_TOTAL - 1)](b);
    outline(w.lvl);
}
