// renderer.cpp - render targets, sprite batch and the lighting / fog / bloom / grade passes.
#include "render.hpp"

Renderer renderer; bool loadShaders(Renderer& r);

static RenderTexture2D target(int w, int h, int fmt_, int filter) {
    RenderTexture2D t{}; t.id = rlLoadFramebuffer(); rlEnableFramebuffer(t.id); t.texture.id = rlLoadTexture(nullptr, w, h, fmt_, 1); t.texture.width = w; t.texture.height = h; t.texture.format = fmt_; t.texture.mipmaps = 1; rlFramebufferAttach(t.id, t.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0); SetTextureFilter(t.texture, filter); SetTextureWrap(t.texture, TEXTURE_WRAP_CLAMP); rlDisableFramebuffer(); return t;
}
bool Renderer::init() {
    const int L8 = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, F16 = PIXELFORMAT_UNCOMPRESSED_R16G16B16A16;
    gbuf = target(VW, VH, L8, TEXTURE_FILTER_POINT); gN = rlLoadTexture(nullptr, VW, VH, L8, 1); gM = rlLoadTexture(nullptr, VW, VH, L8, 1);
    rlEnableFramebuffer(gbuf.id); rlFramebufferAttach(gbuf.id, gN, RL_ATTACHMENT_COLOR_CHANNEL1, RL_ATTACHMENT_TEXTURE2D, 0); rlFramebufferAttach(gbuf.id, gM, RL_ATTACHMENT_COLOR_CHANNEL2, RL_ATTACHMENT_TEXTURE2D, 0); rlActiveDrawBuffers(3); bool fb = rlFramebufferComplete(gbuf.id); rlDisableFramebuffer();
    light = target(VW, VH, F16, TEXTURE_FILTER_POINT); scene = target(VW, VH, F16, TEXTURE_FILTER_BILINEAR); vis = target(VW / 2, VH / 2, L8, TEXTURE_FILTER_BILINEAR); final = target(VW, VH, L8, TEXTURE_FILTER_POINT);
    for (int i = 0; i < 2; i++) { blA[i] = target(VW / 2, VH / 2, F16, TEXTURE_FILTER_BILINEAR); blB[i] = target(VW / 8, VH / 8, F16, TEXTURE_FILTER_BILINEAR); }
    ok = loadShaders(*this) && fb;
    b.cap = 60000; b.vao = rlLoadVertexArray(); rlEnableVertexArray(b.vao); b.vbo = rlLoadVertexBuffer(nullptr, int(b.cap * sizeof(Vtx)), true); int st = sizeof(Vtx);
    rlSetVertexAttribute(0, 2, RL_FLOAT, false, st, 0); rlSetVertexAttribute(1, 2, RL_FLOAT, false, st, 8); rlSetVertexAttribute(2, 4, RL_UNSIGNED_BYTE, true, st, 16); rlSetVertexAttribute(3, 4, RL_FLOAT, false, st, 20); rlSetVertexAttribute(4, 2, RL_FLOAT, false, st, 36); for (int i = 0; i < 5; i++) rlEnableVertexAttribute(i); rlDisableVertexArray();
    clear(); return ok;
}
void Renderer::shutdown() { for (auto* t : {&gbuf, &light, &scene, &vis, &final, &blA[0], &blA[1], &blB[0], &blB[1]}) UnloadRenderTexture(*t); rlUnloadTexture(gN); rlUnloadTexture(gM); rlUnloadVertexBuffer(b.vbo); rlUnloadVertexArray(b.vao); for (auto* s : {&sG, &sL, &sC, &sB, &sF}) UnloadShader(*s); }
void Renderer::clear() { BeginTextureMode(final); ClearBackground(C_INK); EndTextureMode(); }

// ------------------------------------------------------------------ batch
void Batch::quad(const V2 s[4], const Spr& t, const Color c[4], float ang, const float z[4], float emis, bool face, bool top, float u0, float v0, float u1, float v1) {
    float minx = std::min({s[0].x, s[1].x, s[2].x, s[3].x}), maxx = std::max({s[0].x, s[1].x, s[2].x, s[3].x}), miny = std::min({s[0].y, s[1].y, s[2].y, s[3].y}), maxy = std::max({s[0].y, s[1].y, s[2].y, s[3].y}); if (maxx < 0 || minx > VW || maxy < 0 || miny > VH) return;
    float U0 = mix(t.u0, t.u1, u0), U1 = mix(t.u0, t.u1, u1), V0 = mix(t.v0, t.v1, v0), V1 = mix(t.v0, t.v1, v1), cs = std::cos(ang), sn = std::sin(ang); float us[4] = {U0, U1, U1, U0}, vs[4] = {V0, V0, V1, V1}; static const int I[6] = {0, 1, 2, 0, 2, 3};
    for (int k : I) v.push_back({s[k].x, s[k].y, us[k], vs[k], {c[k].r, c[k].g, c[k].b, c[k].a}, cs, sn, z[k] / 32.f, emis, face ? 1.f : 0.f, top ? 1.f : 0.f});
}
void Batch::spr(const Spr& t, V2 p, float ang, Color c, float k, DrawExtra e) {
    V2 x = dirOf(ang) * (t.w * k * .5f), y = perp(dirOf(ang)) * (t.h * k * .5f); V2 s[4] = {proj(p - x - y, e.z), proj(p + x - y, e.z), proj(p + x + y, e.z), proj(p - x + y, e.z)}; Color cc[4] = {c, c, c, c}; float z[4] = {e.z, e.z, e.z, e.z}; quad(s, t, cc, ang, z, e.emis, false, e.top);
}
void Batch::stretch(const Spr& t, V3 a, V3 b_, float w, Color c, float over, float emis) {
    V2 A = proj(xy(a), a.z), B = proj(xy(b_), b_.z); V2 d = B - A; float L = len(d), sc = cam.zoom; V2 u = L > .01f ? d / L : V2{1, 0}, n = perp(u); A -= u * (over * sc); B += u * (over * sc); float mn = w * sc * .5f; if (dist(A, B) < mn * 1.6f) { V2 m = mix(A, B, .5f); A = m - u * (mn * .8f); B = m + u * (mn * .8f); }
    V2 s[4] = {A - n * mn, B - n * mn, B + n * mn, A + n * mn}; Color cc[4] = {c, c, c, c}; float z[4] = {a.z, b_.z, b_.z, a.z}; quad(s, t, cc, angOf(u), z, emis, false, false);
}
void Batch::flat(V2 p0, V2 p1, V2 p2, V2 p3, Color a, Color b_, Color c, Color d, float z, float e) { V2 s[4] = {proj(p0, z), proj(p1, z), proj(p2, z), proj(p3, z)}; Color cc[4] = {a, b_, c, d}; float zz[4] = {z, z, z, z}; quad(s, art.white, cc, 0, zz, e, false, false, .4f, .4f, .6f, .6f); }
void Batch::box(V2 c, float w, float h, float ang, float z0, float z1, Color side, const Spr* top, Color tint) {
    V2 x = dirOf(ang) * (w * .5f), y = perp(dirOf(ang)) * (h * .5f); V2 k[4] = {c - x - y, c + x - y, c + x + y, c - x + y};
    for (int i = 0; i < 4; i++) { V2 a = k[i], b_ = k[(i + 1) & 3]; V2 n = norm(perp(b_ - a)) * -1.f; if (dot(n, cam.p - mix(a, b_, .5f)) <= 0) continue; V2 s[4] = {proj(a, z1), proj(b_, z1), proj(b_, z0), proj(a, z0)}; Color dk = shade(side, .55f); dk.a = side.a; Color cc[4] = {side, side, dk, dk}; float z[4] = {z1, z1, z0, z0}; quad(s, art.white, cc, angOf(n), z, 0, true, false, .4f, .4f, .6f, .6f); }
    if (top) spr(*top, c, ang, tint, w / top->w, {z1});
}
void Batch::flush() {
    if (v.empty()) return; size_t n = std::min(v.size(), cap - cap % 6); rlUpdateVertexBuffer(vbo, v.data(), int(n * sizeof(Vtx)), 0); rlEnableVertexArray(vao); rlDrawVertexArray(0, int(n)); rlDisableVertexArray(); v.clear();
}

// ------------------------------------------------------------------ passes
static void bind(int unit, unsigned tex) { rlActiveTextureSlot(unit); rlEnableTexture(tex); rlActiveTextureSlot(0); }
static void full(Texture2D t, float w, float h) { DrawTexturePro(t, {0, 0, float(t.width), -float(t.height)}, {0, 0, w, h}, {0, 0}, 0, WHITE); }
static V3 c3(Color c, float k = 1) { return {c.r / 255.f * k, c.g / 255.f * k, c.b / 255.f * k}; }

void Renderer::drawWorld(World& w, const Camera2& cam, float dt, bool sight) {
    time += dt; const Settings& S = profile.set; b.cam = cam; b.persp = .0014f * (cheats.fov > 0 ? 2 - 1 / cheats.fov : 1); b.persp = clampf(b.persp, .0004f, .0026f); b.v.clear(); emit(w); quads = int(b.v.size() / 6);
    V2 res{VW, VH};
    // 1. geometry
    BeginTextureMode(gbuf); rlActiveDrawBuffers(3); ClearBackground(Color{0, 0, 0, 0}); rlDrawRenderBatchActive(); rlSetBlendMode(BLEND_ALPHA); rlDisableBackfaceCulling(); rlDisableDepthTest(); bind(5, art.albedo.id); bind(6, art.normal.id); SetShaderValue(sG, L(sG, "res"), &res, SHADER_UNIFORM_VEC2); rlEnableShader(sG.id); rlEnableColorBlend(); b.flush(); rlDisableShader(); EndTextureMode();
    // 2. sight polygon
    if (sight) { visibility(w, w.pl->hitPos(), 560, 13, poly); BeginTextureMode(vis); ClearBackground(BLACK); rlSetTexture(0); V2 o = cam.toScreen(w.pl->hitPos()) * .5f; rlBegin(RL_TRIANGLES); rlColor4ub(255, 255, 255, 255); for (size_t i = 0; i < poly.size(); i++) { V2 p = cam.toScreen(poly[i]) * .5f, q = cam.toScreen(poly[(i + 1) % poly.size()]) * .5f; rlVertex2f(o.x, o.y); rlVertex2f(q.x, q.y); rlVertex2f(p.x, p.y); } rlEnd(); EndTextureMode(); }
    // 3. lights
    lightsDrawn = 0; BeginTextureMode(light); ClearBackground(Color{0, 0, 0, 0}); BeginBlendMode(BLEND_ADDITIVE); rlDrawRenderBatchActive(); rlSetBlendFactors(1, 1, 0x8006); rlSetBlendMode(BLEND_CUSTOM); bind(5, gbuf.texture.id); bind(6, gN); bind(7, gM); BeginShaderMode(sL);
    int steps = S.shadows == 0 ? 0 : S.shadows == 1 ? 6 : 12; float specK = S.lighting == 0 ? .35f : 1.1f; int lp = L(sL, "lpos"), lc = L(sL, "lcol"), lr = L(sL, "lrad"), lz = L(sL, "lz"), lk = L(sL, "cone"), ls = L(sL, "shadowSteps"); SetShaderValue(sL, L(sL, "res"), &res, SHADER_UNIFORM_VEC2); SetShaderValue(sL, L(sL, "zoom"), &cam.zoom, SHADER_UNIFORM_FLOAT); SetShaderValue(sL, L(sL, "persp"), &b.persp, SHADER_UNIFORM_FLOAT); SetShaderValue(sL, L(sL, "specK"), &specK, SHADER_UNIFORM_FLOAT);
    int maxL = S.lighting == 0 ? 10 : S.lighting == 1 ? 20 : 48;
    auto one = [&](Light& l, float in, bool dyn) {
        V2 s = cam.toScreen(l.p); float R = l.r * cam.zoom; if (in < .02f || s.x + R < 0 || s.x - R > VW || s.y + R < 0 || s.y - R > VH || lightsDrawn >= maxL) return;
        if (dyn || l.polyVer != w.occVer) { visibility(w, l.p, l.r, 13, l.poly); l.polyVer = w.occVer; } if (l.poly.size() < 3) return; lightsDrawn++;
        rlDrawRenderBatchActive(); V3 c = c3(l.c, in * 1.25f); float cn[4] = {std::cos(l.ang), std::sin(l.ang), l.cone > 0 && l.cone < 3.1f ? std::cos(l.cone) : -2.f, l.cone > 0 && l.cone < 3.1f ? std::cos(l.cone * .6f) : -1.f}; int st = dyn ? steps / 2 : steps;
        SetShaderValue(sL, lp, &s, SHADER_UNIFORM_VEC2); SetShaderValue(sL, lc, &c, SHADER_UNIFORM_VEC3); SetShaderValue(sL, lr, &l.r, SHADER_UNIFORM_FLOAT); SetShaderValue(sL, lz, &l.z, SHADER_UNIFORM_FLOAT); SetShaderValue(sL, lk, cn, SHADER_UNIFORM_VEC4); SetShaderValue(sL, ls, &st, SHADER_UNIFORM_INT);
        rlSetTexture(0); rlBegin(RL_TRIANGLES); rlColor4ub(255, 255, 255, 255); size_t n = l.poly.size(); for (size_t i = 0; i < n; i++) { V2 p = cam.toScreen(l.poly[i]), q = cam.toScreen(l.poly[(i + 1) % n]); rlVertex2f(s.x, s.y); rlVertex2f(q.x, q.y); rlVertex2f(p.x, p.y); } rlEnd();
    };
    if (!cheats.noWeaponFx) for (auto& l : w.flashes) one(l, l.intensity, true);
    for (auto& f : w.fires) { Light l; l.p = f.p; l.r = 90; l.c = rgb(0xff8030); l.z = 12; if (dist(f.p, cam.p) < 400) one(l, sat(f.life) * (.8f + .3f * std::sin(time * 17 + f.p.x)), true); }
    for (auto& l : w.lights) one(l, l.intensity * l.cur, false);
    if (w.pl && w.pl->alive() && !hideWorld) { Light l; l.p = w.pl->p; l.r = 96; l.c = rgb(0xa8b8e0); l.z = 30; one(l, .3f, true); if (dot({w.lvl.ambient.r / 255.f, w.lvl.ambient.g / 255.f}, {1, 1}) < .19f && w.playerInput) { l.r = 230; l.c = rgb(0xfff0d8); l.ang = w.pl->face; l.cone = .5f; l.p = w.pl->p + dirOf(w.pl->face) * 5.f; one(l, 1.35f, true); } }
    if (dot({w.lvl.ambient.r / 255.f, w.lvl.ambient.g / 255.f}, {1, 1}) < .19f) for (auto& c : w.chars) if (c->hostile() && c->up() && dist(c->p, cam.p) < 330) { Light l; l.p = c->p + dirOf(c->face) * 6.f; l.r = 150; l.c = rgb(0xd8e8ff); l.ang = c->face; l.cone = .42f; one(l, .9f, true); }        // guards carry torches in the dark
    EndShaderMode(); EndBlendMode(); EndTextureMode();
}
void Renderer::compose(World& w, float dt, bool sight, float focus, float hurt, float dead) {
    const Settings& S = profile.set; V2 res{VW, VH};
    BeginTextureMode(scene); bind(5, gbuf.texture.id); bind(6, gN); bind(7, gM); bind(8, light.texture.id); bind(9, vis.texture.id); bind(10, blB[0].texture.id); BeginShaderMode(sC); V3 amb = c3(w.lvl.ambient, 1.05f), fc = c3(w.lvl.fogCol); float fa = S.effects == 0 ? 0 : w.lvl.fog, uv_ = sight ? 1 : 0, fl = 0; if (w.lvl.thunder && std::fmod(w.time, 17.f) < .22f && !S.reduceFlash && w.time > 3) fl = .10f * (std::fmod(w.time * 9, 1.f) < .5f);
    SetShaderValue(sC, L(sC, "res"), &res, SHADER_UNIFORM_VEC2); SetShaderValue(sC, L(sC, "ambient"), &amb, SHADER_UNIFORM_VEC3); SetShaderValue(sC, L(sC, "fogCol"), &fc, SHADER_UNIFORM_VEC3); SetShaderValue(sC, L(sC, "fogAmt"), &fa, SHADER_UNIFORM_FLOAT); SetShaderValue(sC, L(sC, "cam"), &b.cam.p, SHADER_UNIFORM_VEC2); SetShaderValue(sC, L(sC, "zoom"), &b.cam.zoom, SHADER_UNIFORM_FLOAT); SetShaderValue(sC, L(sC, "time"), &time, SHADER_UNIFORM_FLOAT); SetShaderValue(sC, L(sC, "useVis"), &uv_, SHADER_UNIFORM_FLOAT); SetShaderValue(sC, L(sC, "flash"), &fl, SHADER_UNIFORM_FLOAT);
    DrawRectangle(0, 0, VW, VH, WHITE); EndShaderMode(); weather(w, dt); EndTextureMode();
    // bloom: tight and wide
    float m0 = 0, m1 = 1; int md = L(sB, "mode"), dr = L(sB, "dir"), tx = L(sB, "texel"); auto pass = [&](RenderTexture2D& to, Texture2D from, float m, V2 dir) { BeginTextureMode(to); BeginShaderMode(sB); V2 t{1.f / from.width, 1.f / from.height}; SetShaderValue(sB, md, &m, SHADER_UNIFORM_FLOAT); SetShaderValue(sB, dr, &dir, SHADER_UNIFORM_VEC2); SetShaderValue(sB, tx, &t, SHADER_UNIFORM_VEC2); full(from, float(to.texture.width), float(to.texture.height)); EndShaderMode(); EndTextureMode(); };
    pass(blA[0], scene.texture, m0, {}); pass(blA[1], blA[0].texture, m1, {2.f / VW, 0}); pass(blA[0], blA[1].texture, m1, {0, 2.f / VH}); pass(blB[1], blA[0].texture, m1, {8.f / VW, 0}); pass(blB[0], blB[1].texture, m1, {0, 8.f / VH});
    BeginTextureMode(final); bind(5, blA[0].texture.id); bind(6, blB[0].texture.id); BeginShaderMode(sF); V3 g = c3(w.lvl.grade); float bk = S.effects == 0 ? .35f : S.effects == 1 ? .7f : .95f, gr = S.effects == 2 ? .035f : 0, fs = w.flashScreen * (S.reduceFlash ? .3f : 1), ct = S.highContrast ? 1.22f : 1.f;
    auto F = [&](const char* n, float v) { SetShaderValue(sF, L(sF, n), &v, SHADER_UNIFORM_FLOAT); }; SetShaderValue(sF, L(sF, "grade"), &g, SHADER_UNIFORM_VEC3); SetShaderValue(sF, L(sF, "res"), &res, SHADER_UNIFORM_VEC2); SetShaderValue(sF, L(sF, "cb"), &S.colorblind, SHADER_UNIFORM_INT); F("focus", focus); F("hurt", hurt); F("time", time); F("bloomK", bk); F("flash", sat(fs)); F("grain", gr); F("dead", dead); F("contrast", ct); full(scene.texture, VW, VH); EndShaderMode(); EndTextureMode();
}
void Renderer::present(Rectangle d) { rlDrawRenderBatchActive(); rlDisableColorBlend(); DrawTexturePro(final.texture, {0, 0, VW, -float(VH)}, d, {0, 0}, 0, WHITE); rlDrawRenderBatchActive(); rlEnableColorBlend(); }
Rectangle viewRect() { float W = float(GetScreenWidth()), H = float(GetScreenHeight()), k = std::min(W / VW, H / VH); if (k >= 1 && std::fabs(k - std::round(k)) < .02f) k = std::round(k); return {std::floor((W - VW * k) / 2), std::floor((H - VH * k) / 2), VW * k, VH * k}; }
