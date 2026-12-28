// shaders.cpp - compiles the GLSL embedded by the Makefile and splices shadows.fs into lighting.fs.
#include "render.hpp"
#include "shaders_embedded.hpp"

static Shader mk(const char* vs, const string& fs, const char* name, bool& ok) { Shader s = LoadShaderFromMemory(vs, fs.c_str()); if (s.id == 0 || s.id == rlGetShaderIdDefault()) { TraceLog(LOG_ERROR, "SHADER %s failed", name); ok = false; } return s; }
bool loadShaders(Renderer& r) {
    auto trim = [](const char* s) { while (*s == '\n' || *s == '\r') s++; return s; };            // #version must be the first line
    bool ok = true; const char* vs = trim(SH_screen_vs); r.sG = mk(trim(SH_gbuffer_vs), trim(SH_gbuffer_fs), "gbuffer", ok); string l = trim(SH_lighting_fs); size_t k = l.find("//@SHADOWS"); if (k != string::npos) l.replace(k, 10, SH_shadows_fs);
    r.sL = mk(vs, l, "lighting", ok); r.sC = mk(vs, trim(SH_fog_fs), "fog", ok); r.sB = mk(vs, trim(SH_bloom_fs), "bloom", ok); r.sF = mk(vs, trim(SH_bullet_time_fs), "bullet_time", ok);
    // fixed texture units 5..10, out of reach of raylib's own batch (which uses 0..4)
    auto unit = [](Shader& s, const char* n, int u) { int loc = GetShaderLocation(s, n); if (loc >= 0) SetShaderValue(s, loc, &u, SHADER_UNIFORM_INT); };
    unit(r.sG, "albedoTex", 5); unit(r.sG, "normalTex", 6); for (Shader* s : {&r.sL, &r.sC}) { unit(*s, "gA", 5); unit(*s, "gN", 6); unit(*s, "gM", 7); } unit(r.sC, "lightTex", 8); unit(r.sC, "visTex", 9); unit(r.sC, "glowTex", 10); unit(r.sF, "bloomA", 5); unit(r.sF, "bloomB", 6);
    return ok;
}
