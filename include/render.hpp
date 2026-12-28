// render.hpp - deferred 2D renderer at 640x360: G-buffer batch, lights, fog, bloom, grade.
#pragma once
#include "game.hpp"
#include "rlgl.h"

struct Vtx { float x, y, u, v; uint8_t c[4]; float cs, sn, z, e, m0, m1; };
struct DrawExtra { float z = 0, emis = 0; bool top = false; };

struct Batch {                                     // all world sprites share one atlas, so the scene is a couple of draw calls
    vector<Vtx> v; unsigned vao = 0, vbo = 0; size_t cap = 0; Camera2 cam; float persp = 0;
    V2 proj(V2 p, float z) const { V2 s = cam.toScreen(p); return {VW / 2.f + (s.x - VW / 2.f) * (1 + z * persp), VH / 2.f + (s.y - VH / 2.f) * (1 + z * persp)}; }
    void quad(const V2 s[4], const Spr& t, const Color c[4], float ang, const float z[4], float emis, bool face, bool top, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1);
    void spr(const Spr& t, V2 p, float ang, Color c = WHITE, float scale = 1, DrawExtra e = {});                       // centred, rotated
    void stretch(const Spr& t, V3 a, V3 b, float w, Color c = WHITE, float over = 0, float emis = 0);                   // sprite x-axis laid from a to b
    void box(V2 c, float w, float h, float ang, float z0, float z1, Color side, const Spr* top, Color tint = WHITE);
    void flat(V2 a, V2 b, V2 c, V2 d, Color ca, Color cb, Color cc, Color cd, float z = 0, float emis = 0);
    void flush();
};
struct Renderer {
    Batch b; bool ok = false; RenderTexture2D gbuf{}, light{}, scene{}, vis{}, blA[2]{}, blB[2]{}, final{}; unsigned gN = 0, gM = 0; Shader sG{}, sL{}, sC{}, sB{}, sF{}; float time = 0; int lightsDrawn = 0, quads = 0; float cpuMs = 0; bool hideWorld = false;
    struct Drop { V2 p; float z; }; vector<Drop> drops; vector<V2> poly;
    bool init(); void shutdown(); void drawWorld(World& w, const Camera2& cam, float dt, bool sight); void compose(World& w, float dt, bool sight, float focus, float hurt, float dead); void present(Rectangle dst); void clear();
    void emit(World& w); void drawChar(World& w, Char& c, float a); void weather(World& w, float dt); int L(Shader& s, const char* n) { return GetShaderLocation(s, n); }
};
extern Renderer renderer;
Rectangle viewRect();
