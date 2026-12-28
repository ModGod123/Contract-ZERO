// world_draw.cpp - turns World state into sprites: floors, walls with parallax height, props, layered characters, particles, weather.
#include "render.hpp"
#include <array>

static Color ca(Color c, float a) { c.a = uint8_t(c.a * sat(a)); return c; }

void Renderer::drawChar(World& w, Char& c, float a) {
    if (a <= .03f) return; const Look& L = LOOKS[c.look]; const Spr* P = art.part[c.look]; const Skel& k = c.sk; float bd = c.build; Color t = ca(WHITE, a);
    if (c.hurtT < .07f && c.alive()) t = ca(Color{255, 150, 140, 255}, a); if (c.burn > 0) t = blend(t, ca(rgb(0x5a4038), a), .4f); float glow = c.hurtT < .05f ? .35f : c.isPlayer() ? .16f : .05f;
    // soft contact shadow
    b.spr(art.glow, xy(k.pelvis) + (xy(k.chest) - xy(k.pelvis)) * .4f, 0, ca(BLACK, .62f * a), .82f * bd, {0});
    if (L.coatTails && c.tailInit) for (int i = 0; i < 2; i++) for (int j = 2; j > 0; j--) b.stretch(P[PT_TAIL], at(c.tail[i][j - 1], mix(k.pelvis.z, 3.f, j * .33f)), at(c.tail[i][j], mix(k.pelvis.z, 2.f, j * .45f)), 5.2f - j * .5f, t, 1);
    for (int i = 0; i < 2; i++) { V2 fd = dirOf(c.ragOn || c.settled ? angOf(xy(k.ft[i]) - xy(k.kn[i])) : k.yaw); b.stretch(P[PT_SHOE], at(xy(k.ft[i]) - fd * 1.6f, k.ft[i].z + .5f), at(xy(k.ft[i]) + fd * 3.4f, k.ft[i].z + .5f), 3, t); b.stretch(P[PT_SHIN], k.kn[i], k.ft[i], 3.5f * bd, t, .8f); b.stretch(P[PT_THIGH], k.hip[i], k.kn[i], 4.4f * bd, t, 1.4f, glow); }
    auto arm = [&](int i) { b.stretch(P[PT_FARM], k.el[i], k.ha[i], 3.3f * bd, t, .9f, glow); b.stretch(P[PT_UARM], k.sh[i], k.el[i], 3.9f * bd, t, 1.5f, glow); };
    auto hand = [&](int i) { b.spr(P[PT_HAND], xy(k.ha[i]), k.yaw, t, 1, {k.ha[i].z}); };
    WId wp = c.g().w; bool lying = c.ragOn || c.settled;
    auto weapon = [&]() {
        if (wp == W_FISTS || lying || (c.useScript && isThrow(wp)) || (c.throwT > 0 && c.throwT < .2f)) return; Color wt = t; if (int s = c.mods[c.cur].skin) { Color q = SKIN_TINT[s]; wt = {uint8_t(t.r * q.r / 255), uint8_t(t.g * q.g / 255), uint8_t(t.b * q.b / 255), t.a}; }
        V2 g = xy(k.ha[1]), d = dirOf(k.wyaw); float l = art.weapon[wp].w; float back = isLong(wp) ? .28f : isGun(wp) ? .12f : .1f; b.spr(art.weapon[wp], g + d * (l * (.5f - back)), k.wyaw, wt, 1, {k.ha[1].z + 1});
        if (isGun(wp) && (c.mods[c.cur].attach & AT_SUPPRESSOR)) b.spr(art.white, g + d * (l * (1 - back) + 2.5f), k.wyaw, ca(rgb(0x18181c), a), 1.2f, {k.ha[1].z + 1});
        if (c.muzzle > 0 && !cheats.noWeaponFx && !(c.mods[c.cur].attach & AT_SUPPRESSOR)) { V2 m = g + d * (l * (1 - back) + 5); b.spr(art.glow, m, k.wyaw, ca(rgb(0xffe8b0), a), .55f, {k.ha[1].z, 3}); b.spr(art.glow, m + d * 5.f, k.wyaw, ca(rgb(0xffb050), a), .3f, {k.ha[1].z, 3}); }
    };
    bool low0 = k.ha[0].z < 14.5f, low1 = k.ha[1].z < 14.5f;
    if (low0 || lying) { hand(0); arm(0); } if (low1 || lying) { hand(1); weapon(); arm(1); }
    float ty = lying ? angOf(xy(k.chest) - xy(k.pelvis)) : k.yaw;
    b.stretch(P[PT_BELLY], k.pelvis, k.chest, 9.2f * bd, t, 2.4f, glow);
    b.spr(P[PT_TORSO], xy(k.chest), ty, t, 1, {k.chest.z, glow});
    if (!low1 && !lying) { arm(1); weapon(); hand(1); } if (!low0 && !lying) { arm(0); hand(0); }
    b.spr(P[PT_HEAD], xy(k.head) + dirOf(k.headYaw) * .3f, k.headYaw, t, 1, {k.head.z, glow});
    if (c.flash > .3f && c.alive()) for (int i = 0; i < 3; i++) { float q = w.time * 5 + i * 2.1f; b.spr(art.white, xy(k.head) + dirOf(q) * 7.f, q, ca(rgb(0xffe890), a), .4f, {k.head.z + 3, 2}); }
    // sights
    bool laser = (isGun(wp) && (c.mods[c.cur].attach & AT_LASER) && c.aim > .7f) || (c.hostile() && (wp == W_MARKSMAN || wp == W_MAGNUM) && c.ai.burstT > 0 && c.ai.sees); if (laser && c.up() && !lying) { V2 m = c.muzzlePos(), d = dirOf(c.face); RayHit h = physRay(w.phys, m, m + d * 520.f, CAT_WALL | CAT_PROP | CAT_DOOR); float al = c.isPlayer() ? .4f : .85f; b.stretch(art.white, at(m, 18), at(h.p, 18), .55f, ca(Color{255, 40, 40, 255}, al * a), 0, 2.2f); b.spr(art.glow, h.p, 0, ca(rgb(0xff3030), a), .14f, {18, 3}); }
}

void Renderer::emit(World& w) {
    Level& L = w.lvl; V2 lo = b.cam.toWorld({-24, -24}), hi = b.cam.toWorld({VW + 24.f, VH + 24.f}); int x0 = std::max(0, int(lo.x / TILE)), y0 = std::max(0, int(lo.y / TILE)), x1 = std::min(L.w - 1, int(hi.x / TILE)), y1 = std::min(L.h - 1, int(hi.y / TILE));
    auto vis_ = [&](V2 p, float m) { return p.x > lo.x - m && p.x < hi.x + m && p.y > lo.y - m && p.y < hi.y + m; };
    float t = w.time;
    // ---- floors
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        int i = y * L.w + x; if (L.solid[i]) continue; Floor f = Floor(L.mat[i]); if (!f) continue; float X = x * TILE, Y = y * TILE; V2 s[4] = {b.proj({X, Y}, 0), b.proj({X + TILE, Y}, 0), b.proj({X + TILE, Y + TILE}, 0), b.proj({X, Y + TILE}, 0)};
        Color c = L.elev[i] ? Color{255, 255, 255, 255} : Color{232, 232, 236, 255}; float em = 0; const bool big = f == F_ASPHALT || f == F_GRASS; const float us = big ? .125f : .25f; float u = big ? (x & 7) * us : (x & 3) * us, v = big ? (y & 7) * us : (y & 3) * us; float du = 0, dv = 0; if (f == F_WATER) { du = .02f * std::sin(t * 1.1f + x * .8f + y * .5f); dv = .02f * std::cos(t * .9f + y * .7f); }
        if (f == F_CLUB) { float beat = std::pow(1 - std::fmod(t * 2.1f, 1.f), 2.f); int step = int(t * 2.1f); uint32_t hs = uint32_t((x / 2) * 73856093 ^ (y / 2) * 19349663 ^ (step / 2) * 83492791); hs ^= hs >> 13; hs *= 2654435761u; hs >>= 16; float h = pick<float>({312, 268, 190, 330}, int(hs & 3)); bool on = (hs >> 4) % 10 < 3; bool pow_ = !w.lights.empty() && [&] { for (auto& l : w.lights) if (l.circuit == 1 && l.flicker == 4) return l.on; return true; }(); if (on && pow_) { c = ColorFromHSV(h, .8f, .62f); em = .3f + 1.1f * beat; Color cc[4] = {c, c, c, c}; float z[4]{}; V2 q[4]; for (int k = 0; k < 4; k++) q[k] = mix(s[k], mix(s[0], s[2], .5f), .07f); b.quad(s, art.floor[f], std::array<Color, 4>{WHITE, WHITE, WHITE, WHITE}.data(), 0, z, 0, false, false, u, v, u + .25f, v + .25f); b.quad(q, art.white, cc, 0, z, em * .5f, false, false, .4f, .4f, .6f, .6f); continue; } }
        Color cc[4] = {c, c, c, c}; float z[4]{}; b.quad(s, art.floor[f], cc, 0, z, em, false, false, u + du + (f == F_WATER ? .02f : 0), v + dv + (f == F_WATER ? .02f : 0), u + us + du - (f == F_WATER ? .02f : 0), v + us + dv - (f == F_WATER ? .02f : 0));
    }
    // ---- contact shade along walls, ledge lips, pit rims
    const Color dk{0, 0, 0, 150}, no{0, 0, 0, 0};
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { int i = y * L.w + x; if (L.solid[i] || !L.mat[i]) continue; float X = x * TILE, Y = y * TILE, D = 9;
        if (L.isSolid(x, y - 1)) b.flat({X, Y}, {X + 16, Y}, {X + 16, Y + D}, {X, Y + D}, dk, dk, no, no); if (L.isSolid(x, y + 1)) b.flat({X, Y + 16 - D}, {X + 16, Y + 16 - D}, {X + 16, Y + 16}, {X, Y + 16}, no, no, dk, dk);
        if (L.isSolid(x - 1, y)) b.flat({X, Y}, {X + D, Y}, {X + D, Y + 16}, {X, Y + 16}, dk, no, no, dk); if (L.isSolid(x + 1, y)) b.flat({X + 16 - D, Y}, {X + 16, Y}, {X + 16, Y + 16}, {X + 16 - D, Y + 16}, no, dk, dk, no);
        auto lower = [&](int nx, int ny) { return L.in(nx, ny) && !L.isSolid(nx, ny) && ((L.elev[i] && !L.elev[ny * L.w + nx] && !L.stair[i] && !L.stair[ny * L.w + nx]) || ((L.mat[ny * L.w + nx] == F_PIT || L.mat[ny * L.w + nx] == F_WATER) && L.mat[i] != F_PIT && L.mat[i] != F_WATER)); }; const Color lip = rgb(0xa89060), sh{0, 0, 0, 190};
        if (lower(x + 1, y)) { b.flat({X + 14.4f, Y}, {X + 16, Y}, {X + 16, Y + 16}, {X + 14.4f, Y + 16}, lip, lip, lip, lip, 2); b.flat({X + 16, Y}, {X + 24, Y}, {X + 24, Y + 16}, {X + 16, Y + 16}, sh, no, no, sh); } if (lower(x - 1, y)) { b.flat({X, Y}, {X + 1.6f, Y}, {X + 1.6f, Y + 16}, {X, Y + 16}, lip, lip, lip, lip, 2); b.flat({X - 8, Y}, {X, Y}, {X, Y + 16}, {X - 8, Y + 16}, no, sh, sh, no); }
        if (lower(x, y + 1)) { b.flat({X, Y + 14.4f}, {X + 16, Y + 14.4f}, {X + 16, Y + 16}, {X, Y + 16}, lip, lip, lip, lip, 2); b.flat({X, Y + 16}, {X + 16, Y + 16}, {X + 16, Y + 26}, {X, Y + 26}, sh, sh, no, no); } if (lower(x, y - 1)) { b.flat({X, Y}, {X + 16, Y}, {X + 16, Y + 1.6f}, {X, Y + 1.6f}, lip, lip, lip, lip, 2); b.flat({X, Y - 8}, {X + 16, Y - 8}, {X + 16, Y}, {X, Y}, no, no, sh, sh); }
        if (L.stair[i]) for (int k = 0; k < 4; k++) b.flat({X, Y + k * 4.f}, {X + 16, Y + k * 4.f}, {X + 16, Y + k * 4.f + 1.4f}, {X, Y + k * 4.f + 1.4f}, sh, sh, no, no);
        if ((L.mat[i] == F_PARKING) && y % 9 >= 1 && y % 9 <= 3 && x % 3 == 0) b.flat({X, Y}, {X + 1.4f, Y}, {X + 1.4f, Y + 16}, {X, Y + 16}, ca(rgb(0xc8c4b0), .5f), ca(rgb(0xc8c4b0), .5f), ca(rgb(0xc8c4b0), .5f), ca(rgb(0xc8c4b0), .5f));
        if (w.cfg.mission == 0 && y == 22 && x % 4 < 2) b.flat({X, Y - 1}, {X + 16, Y - 1}, {X + 16, Y + 1}, {X, Y + 1}, ca(rgb(0xb8a868), .4f), ca(rgb(0xb8a868), .4f), ca(rgb(0xb8a868), .4f), ca(rgb(0xb8a868), .4f));
    }
    // ---- decals
    for (auto& d : w.decals) { if (!vis_(d.p, 30)) continue; switch (d.kind) {
        case DK_BLOOD: b.spr(art.blood[size_t(std::fabs(d.p.x * 3 + d.p.y)) % 6], d.p, d.rot, WHITE, d.size); break; case DK_POOL: b.spr(art.blood[size_t(std::fabs(d.p.x)) % 6], d.p, d.rot, Color{210, 200, 200, 240}, d.size * (.25f + .75f * smooth(d.grow))); break;
        case DK_HOLE: b.spr(art.hole, d.p, 0, WHITE, .8f, {17}); break; case DK_SCORCH: b.spr(art.scorch, d.p, d.rot, WHITE, d.size); break; case DK_CASING: b.spr(art.casing, d.p, d.rot, d.c, .7f, {.4f}); break; case DK_SHARD: b.spr(art.shard[size_t(std::fabs(d.p.x * 7)) % 3], d.p, d.rot, d.c, .7f * d.size, {.4f}); break; default: break; } }
    // ---- glow of neon on the ground, objects lying about
    for (auto& i : w.items) { if (!vis_(i.p, 20)) continue; float pulse = .5f + .5f * std::sin(t * 4 + i.p.x); b.spr(art.glow, i.p, 0, ca(BLACK, .4f), .35f, {0}); if (i.kind == IT_WEAPON) b.spr(art.weapon[i.w], i.p, i.rot, WHITE, 1, {i.z + 1, i.hot ? .2f : .06f * pulse}); else if (i.kind == IT_HEALTH) b.spr(art.medkit, i.p, 0, WHITE, .8f, {2, .15f + .15f * pulse}); else if (i.kind == IT_AMMO) b.spr(art.ammo, i.p, .2f, WHITE, .85f, {2, .1f + .1f * pulse}); else if (i.kind == IT_FOLIO) { b.spr(art.glow, i.p, 0, ca(rgb(0xe8c070), .5f), .5f + .1f * pulse, {0, .5f}); b.spr(art.folio, i.p, std::sin(t) * .1f, WHITE, .8f, {3, .3f + .3f * pulse}); } if (i.fuse > 0 && std::fmod(i.fuse, .24f) < .12f) b.spr(art.glow, i.p, 0, rgb(0xff4030), .25f, {i.z + 2, 3}); }
    // ---- corpses and downed, then low furniture, then the standing
    bool sightOn = w.playerInput && !cheats.freeCam && w.pl->alive(); float dt = GetFrameTime();
    for (auto& u : w.chars) { Char& c = *u; if (c.vis < 0) continue; bool see = !sightOn || c.isPlayer() || !c.alive() || dist(c.pos(), w.pl->p) < 26 || (w.los(w.pl->hitPos(), c.hitPos()) && !w.inSmoke(w.pl->p, c.p)); c.vis = toward(c.vis, see ? 1.f : 0.f, std::max(dt, .004f) * (see ? 9 : 4)); }
    for (auto& u : w.chars) if ((u->ragOn || u->settled) && u->vis >= 0 && vis_(u->pos(), 40)) drawChar(w, *u, u->alive() ? std::max(u->vis, .001f) : 1);
    auto prop = [&](Prop& p) {
        const PropDef& d = p.def(); V2 q = p.p; if (p.shake > 0) q += rng.dir() * p.shake * 6.f; if (!vis_(q, 50)) return; float z = d.z * .95f, a = p.ang; float em = 0;
        if (d.flags & PF_ROUND || p.type == P_PLANT || p.type == P_BOTTLE || p.type == P_CHAIR) { float bz = p.type == P_BOTTLE ? 10 : 0; b.spr(art.glow, q, 0, ca(BLACK, .55f), std::max(d.w, d.h) * .045f, {bz}); if (p.type == P_LAMP || p.type == P_STREETLAMP) { b.stretch(art.white, at(q, 0), at(q, z), 1.8f, rgb(0x3a3630)); em = p.type == P_LAMP ? 1.6f : 2.2f; } else if (p.type != P_BOTTLE) for (int k = 0; k < 3; k++) b.spr(art.prop[p.type], q, a, shade(WHITE, .45f), .92f, {bz + z * k / 3.f}); b.spr(art.prop[p.type], q, a, WHITE, 1, {bz + z, em}); return; }
        if (!p.hasBody || true) b.flat(q + rot({-d.w * .56f, -d.h * .56f}, a), q + rot({d.w * .56f, -d.h * .56f}, a), q + rot({d.w * .56f, d.h * .56f}, a), q + rot({-d.w * .56f, d.h * .56f}, a), ca(BLACK, .4f), ca(BLACK, .4f), ca(BLACK, .4f), ca(BLACK, .4f));
        b.box(q, d.w, d.h, a, 0, z, d.side, &art.prop[p.type]);
        if (p.type == P_CAR) { b.box(q + rot({0, 1.5f}, a), 21, 27, a, z, 15, rgb(0x141c26), &art.propB[P_CAR]); if (p.fuse < 0 && std::fmod(-p.fuse, .7f) < .35f) for (float x : {-9.f, 9.f}) for (float y : {-25.f, 25.f}) b.spr(art.glow, q + rot({x, y}, a), 0, rgb(y < 0 ? 0xffd080 : 0xff4030), .7f, {6, 3}); }
        if (p.type == P_TERMINAL || p.type == P_DESK) b.spr(art.glow, q + rot({4.5f, -1}, a), a, rgb(p.type == P_TERMINAL ? (p.objTag < 0 ? 0xff5040 : 0x60ffc0) : 0x5080d0), .4f, {z, .5f + .1f * std::sin(t * 7)}); if (p.type == P_RACK) for (int k = 0; k < 3; k++) if (std::sin(t * (5 + k * 3) + q.x + k) > 0) b.spr(art.white, q + rot({4, -6 + k * 5.f}, a), a, rgb(k == 1 ? 0xffa040 : 0x40ff90), .3f, {z + .5f, 3});
        if (p.type == P_VEND) b.spr(art.glow, q + rot({0, 8}, a), a, rgb(0xa0e0ff), .6f, {10, 1}); if (p.type == P_ALARM && !p.used) b.spr(art.glow, q, 0, rgb(0xff4030), .2f, {z + 1, 1.5f + std::sin(t * 3)}); if (p.type == P_LEDGER) b.spr(art.glow, q, 0, ca(rgb(0xffb050), .3f), .6f, {z + 1, .5f});
        if (p.type == P_FOUNTAIN) for (int k = 0; k < 6; k++) { float ph = std::fmod(t * .9f + k / 6.f, 1.f); b.spr(art.glow, q + dirOf(k * 1.05f + t * .3f) * (ph * 13), 0, ca(rgb(0xb0dcec), .4f * (1 - ph)), .25f, {8 + 14 * ph * (1 - ph) * 4, .15f}); }
    };
    for (auto& p : w.props) if (!p->dead && p->def().z < 13 && p->type != P_BOTTLE) prop(*p); for (auto& p : w.props) if (!p->dead && p->type == P_BOTTLE) prop(*p);
    for (auto& u : w.chars) if (!u->ragOn && !u->settled && !u->isPlayer() && vis_(u->p, 40)) drawChar(w, *u, u->vis); if (!w.pl->ragOn && !w.pl->settled && !hideWorld) drawChar(w, *w.pl, 1);
    for (auto& p : w.props) if (!p->dead && p->def().z >= 13) prop(*p);
    // ---- doors and glass
    for (auto& d : w.doors) if (!d->dead) { V2 c = d->center(); if (!vis_(c, 30)) continue; b.box(c, d->len, 3, d->ang(), 0, WALLH * .82f, rgb(d->locked ? 0x4a2420 : 0x5a3a24), &art.doorTop); if (d->locked) b.spr(art.glow, c, 0, rgb(0xff3020), .16f, {24, 2}); }
    for (auto& g : w.glass) { V2 m = mix(g->a, g->b, .5f); if (!vis_(m, 40)) continue; V2 d = g->b - g->a; float a = angOf(d); if (g->broken) { b.box(g->a + d * .03f, 2, 3, a, 0, 14, rgb(0x5a6068), nullptr); b.box(g->b - d * .03f, 2, 3, a, 0, 14, rgb(0x5a6068), nullptr); } else { b.box(m, len(d), 2, a, 0, 22, Color{120, 170, 190, 80}, nullptr); b.flat(b.cam.p * 0 + g->a - norm(perp(d)), g->b - norm(perp(d)), g->b + norm(perp(d)), g->a + norm(perp(d)), rgb(0x9ab8c4), rgb(0x9ab8c4), rgb(0x9ab8c4), rgb(0x9ab8c4), 22, .12f); } }
    // ---- walls: textured faces that lean away from the camera, then dark caps with a lit edge
    V2 cp = b.cam.p; const Spr& wt = art.wall[L.wt]; Color W4[4] = {WHITE, WHITE, WHITE, WHITE};
    for (auto& s : L.segs) {
        bool hz = s.a.y == s.b.y; if (hz ? (s.a.y < lo.y - 20 || s.a.y > hi.y + 20 || s.b.x < lo.x || s.a.x > hi.x) : (s.a.x < lo.x - 20 || s.a.x > hi.x + 20 || s.b.y < lo.y || s.a.y > hi.y)) continue;
        int tx = int(s.a.x / TILE), ty = int(s.a.y / TILE); bool solidPos = L.isSolid(tx, ty); V2 n = hz ? V2{0, solidPos ? -1.f : 1.f} : V2{solidPos ? -1.f : 1.f, 0}; if (dot(cp - s.a, n) <= 0) continue;
        int N = int(len(s.b - s.a) / TILE + .5f); V2 st = norm(s.b - s.a) * TILE; for (int i = 0; i < N; i++) { V2 p = s.a + st * float(i), q = p + st; if (!vis_(p, 24)) continue; int ox = int((p.x + st.x * .5f + n.x * 4) / TILE), oy = int((p.y + st.y * .5f + n.y * 4) / TILE); if (!L.in(ox, oy) || !L.mat[oy * L.w + ox] || L.mat[oy * L.w + ox] == F_PIT) continue; V2 k[4] = {b.proj(p, WALLH), b.proj(q, WALLH), b.proj(q, 0), b.proj(p, 0)}; float z[4] = {27, 27, 0, 0}; b.quad(k, wt, W4, angOf(n), z, 0, true, false); }
    }
    static const Color CAP[WT_COUNT] = {rgb(0x2a2024), rgb(0x2a1c1e), rgb(0x2a2b2c), rgb(0x2c3036), rgb(0x241a14), rgb(0x2c2a28)}; Color cap = CAP[L.wt], edge = shade(cap, 2.3f);
    for (int y = y0 - 1; y <= y1 + 1; y++) for (int x = x0 - 1; x <= x1 + 1; x++) if (L.isSolid(x, y)) { float X = x * TILE, Y = y * TILE; V2 s[4] = {b.proj({X, Y}, WALLH), b.proj({X + 16, Y}, WALLH), b.proj({X + 16, Y + 16}, WALLH), b.proj({X, Y + 16}, WALLH)}; bool near = false; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) near |= !L.isSolid(x + i, y + j); Color c = near ? cap : shade(cap, .55f); Color cc[4] = {c, c, c, c}; float z[4] = {28, 28, 28, 28}; b.quad(s, art.white, cc, 0, z, 0, false, true, .4f, .4f, .6f, .6f); }
    for (auto& s : L.segs) { if (std::max(s.a.x, s.b.x) < lo.x - 20 || s.a.x > hi.x + 20 || std::max(s.a.y, s.b.y) < lo.y - 20 || s.a.y > hi.y + 20) continue; bool hz = s.a.y == s.b.y; bool sp = L.isSolid(int(s.a.x / TILE), int(s.a.y / TILE)); V2 in = (hz ? V2{0, 1} : V2{1, 0}) * (sp ? 1.6f : -1.6f); V2 k[4] = {b.proj(s.a, WALLH), b.proj(s.b, WALLH), b.proj(s.b + in, WALLH), b.proj(s.a + in, WALLH)}; Color cc[4] = {edge, edge, edge, edge}; float z[4] = {27, 27, 27, 27}; b.quad(k, art.white, cc, 0, z, .05f, false, true, .4f, .4f, .6f, .6f); }
    // ---- neon signs stand off the walls
    for (auto& n : w.neons) { if (!n.on || !vis_(n.p, 90)) continue; float fl = n.flick > 0 && std::sin(t * 31 + n.p.x) + std::sin(t * 7.3f) > 1.9f - n.flick * 2 ? .15f : 1; V2 d = dirOf(n.ang); float adv = 6 * n.size, wd = adv * n.text.size(); for (size_t i = 0; i < n.text.size(); i++) if (n.text[i] > 32) { V2 p = n.p + d * (adv * (i + .5f) - wd / 2); b.spr(art.glyph[n.text[i] - 32], p, n.ang, ca(n.c, .35f), 2 * n.size, {20, 1.2f * fl}); b.spr(art.glyph[n.text[i] - 32], p, n.ang, blend(n.c, WHITE, .45f), 2 * n.size, {23, 1.6f * fl}); } b.spr(art.glow, n.p, n.ang, ca(n.c, .22f * fl), wd / 26, {0, .5f}); }
    // ---- projectiles and particles
    if (!cheats.noWeaponFx) for (auto& u : w.bullets) { V2 d = norm(u.v); float l = std::min(u.dist, mix(26.f, 44.f, w.focusK)); Color c = u.team ? rgb(0xff9060) : u.incendiary ? rgb(0xff7020) : u.explosive ? rgb(0xffe040) : rgb(0xffe8b0); b.stretch(art.glow, at(u.p - d * l, 18), at(u.p + d * 2.f, 18), 2.6f, ca(c, .8f), 0, 2.4f); b.stretch(art.white, at(u.p - d * (l * .35f), 18), at(u.p, 18), .8f, WHITE, 0, 3); if (w.focusK > .3f) b.spr(art.glow, u.p - d * 6.f, 0, ca(rgb(0x90b0ff), .2f * w.focusK), .5f, {18, .6f}); }
    for (auto& p : w.parts) { if (p.life <= 0 || !vis_(p.p, 30)) continue; float u = p.life / p.max; switch (p.kind) {
        case PK_SPARK: { V2 d = p.v * .022f; b.stretch(art.white, at(p.p - d, p.z), at(p.p, p.z), p.size * .8f, ca(p.c, u * 1.5f), 0, 3); break; } case PK_BLOOD: { V2 d = p.v * .02f; b.stretch(art.white, at(p.p - d, p.z), at(p.p, p.z), p.size, p.c); break; }
        case PK_DUST: b.spr(art.smoke, p.p, p.rot, ca(p.c, u * .8f), p.size / 24, {p.z}); break; case PK_SMOKE: b.spr(art.smoke, p.p, p.rot + u, ca(p.c, u * .85f), p.size / 20, {std::max(p.z, 24.f)}); break;
        case PK_FIRE: b.spr(art.smoke, p.p, p.rot, ca(blend(rgb(0x8a2010), rgb(0xffd070), u), u), p.size * (1.2f - u * .4f) / 22, {std::max(p.z, 4.f), 1.7f * u}); break; case PK_FLASH: b.spr(art.glow, p.p, 0, p.c, p.size / 11, {p.z, 3.2f}); break;
        case PK_CASING: b.spr(art.casing, p.p, p.rot, p.c, .7f, {p.z}); break; case PK_MAG: b.spr(art.white, p.p, p.rot, p.c, .7f, {p.z}); break; case PK_SHARD: b.spr(art.shard[size_t(std::fabs(p.vr * 10)) % 3], p.p, p.rot, p.c, .8f * p.size, {p.z, .12f}); break;
        case PK_CHIP: b.spr(art.white, p.p, p.rot, ca(p.c, u * 2), p.size * .28f, {p.z}); break; default: b.spr(art.white, p.p, p.rot, ca(p.c, u * 2), p.size * .4f, {p.z}); break; } }
    // objective beacon on the floor
    if (w.playerInput && !w.complete) { V2 o = w.objectivePos(); if (o.x > 0 && w.objI < w.def->obj.size() && w.def->obj[w.objI].type != O_KILLGROUP && vis_(o, 30)) { float q = std::fmod(t * .8f, 1.f); for (int i = 0; i < 24; i++) { float a = i * PI / 12; float r = 13 + q * 7; b.stretch(art.white, at(o + dirOf(a) * r, 1), at(o + dirOf(a + .16f) * r, 1), .9f, ca(C_AMBER, 1 - q), 0, 1.4f); } } }
}

// rain and snow fall towards the ground in perspective, so they converge on the camera axis
void Renderer::weather(World& w, float dt) {
    float amt = std::max(w.lvl.rain, w.lvl.snow); if (amt <= 0 || profile.set.effects == 0) return; bool snow = w.lvl.snow > 0; size_t n = size_t(amt * (profile.set.effects == 2 ? 420 : 200)); if (drops.size() != n) { drops.resize(n); for (auto& d : drops) d = {b.cam.toWorld({rng.r(-60, VW + 60.f), rng.r(-60, VH + 60.f)}), rng.r(0, 130)}; }
    float sc = w.tscale; V2 wind = snow ? V2{16 + 8 * std::sin(time * .4f), 5} : V2{24, 10};
    for (auto& d : drops) {
        float sp = snow ? 34.f : 420.f; d.z -= sp * dt * std::max(sc, .05f); d.p += wind * dt * sc; if (snow) d.p.x += std::sin(time * 1.3f + d.p.y * .1f) * 6 * dt; Floor f = w.lvl.matAt(d.p); bool out = f == F_ASPHALT || f == F_SIDEWALK || f == F_DOCK || f == F_WATER || f == F_GRASS || f == F_GRAVEL;
        V2 s = b.proj(d.p, d.z); if (d.z <= 0 || s.x < -80 || s.x > VW + 80 || s.y < -80 || s.y > VH + 80) { if (d.z <= 0 && out && !snow) { V2 g = b.cam.toScreen(d.p); DrawEllipseLines(int(g.x), int(g.y), 2.2f, 1.4f, Color{150, 175, 210, 70}); DrawPixel(int(g.x), int(g.y) - 1, Color{190, 210, 235, 110}); } d = {b.cam.toWorld({rng.r(-60, VW + 60.f), rng.r(-60, VH + 60.f)}), rng.r(90, 140)}; continue; }
        if (!out) continue; if (snow) { float r = 1 + d.z * .008f; DrawRectangleRec({s.x, s.y, r, r}, Color{225, 232, 245, uint8_t(150 - d.z * .5f)}); } else { V2 e = b.proj(d.p + wind * -.02f, d.z + 13); DrawLineV(s, e, Color{150, 172, 208, uint8_t(46 + (130 - d.z) * .35f)}); }
    }
}
