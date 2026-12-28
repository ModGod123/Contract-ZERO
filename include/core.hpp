// core.hpp - shared math, RNG, input abstraction. No game state lives here.
#pragma once
#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

using V2 = Vector2;
using V3 = Vector3;
using std::string;
using std::vector;

constexpr int   VW = 640, VH = 360;   // internal resolution
constexpr float TILE = 16.f;          // world px per tile; also px per Box2D metre
constexpr float WALLH = 28.f;         // wall height in world px (z)

inline float len(V2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }
inline float dist(V2 a, V2 b) { return len(a - b); }
inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline float cross(V2 a, V2 b) { return a.x * b.y - a.y * b.x; }
inline V2 norm(V2 v) { float l = len(v); return l > 1e-5f ? V2{v.x / l, v.y / l} : V2{0, 0}; }
inline V2 dirOf(float a) { return {std::cos(a), std::sin(a)}; }
inline float angOf(V2 v) { return std::atan2(v.y, v.x); }
inline V2 perp(V2 v) { return {-v.y, v.x}; }
inline V2 rot(V2 v, float a) { float c = std::cos(a), s = std::sin(a); return {v.x * c - v.y * s, v.x * s + v.y * c}; }
inline V2 mix(V2 a, V2 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; }
inline V3 mix(V3 a, V3 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t}; }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
inline float sat(float v) { return clampf(v, 0, 1); }
inline float smooth(float t) { t = sat(t); return t * t * (3 - 2 * t); }
inline float wrapPi(float a) { return std::remainder(a, 2 * PI); }
inline float angDiff(float to, float from) { return wrapPi(to - from); }
inline float angMix(float a, float b, float t) { return a + angDiff(b, a) * t; }
inline float damp(float rate, float dt) { return 1 - std::exp(-rate * dt); }   // frame-rate independent smoothing factor
inline float toward(float v, float to, float step) { return v < to ? std::min(v + step, to) : std::max(v - step, to); }
inline V2 xy(V3 v) { return {v.x, v.y}; }
inline V3 at(V2 v, float z) { return {v.x, v.y, z}; }

struct Rng {
    uint32_t s = 0x9E3779B9u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() >> 8) * (1.f / 16777216.f); }              // [0,1)
    float r(float a, float b) { return a + (b - a) * f(); }
    int   i(int n) { return n > 0 ? int(next() % uint32_t(n)) : 0; }
    bool  chance(float p) { return f() < p; }
    V2    dir() { return dirOf(r(-PI, PI)); }
};
extern Rng rng;
template <class T> T pick(std::initializer_list<T> l, int i) { return l.begin()[i]; }

const char* fmt(const char* f, ...) __attribute__((format(printf, 1, 2)));

inline Color rgb(uint32_t h, int a = 255) { return {uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h), uint8_t(a)}; }
inline Color shade(Color c, float k) {
    auto f = [&](int v) { return uint8_t(clampf(v * k, 0, 255)); };
    return {f(c.r), f(c.g), f(c.b), c.a};
}
inline Color blend(Color a, Color b, float t) {
    auto f = [&](int u, int v) { return uint8_t(u + (v - u) * sat(t)); };
    return {f(a.r, b.r), f(a.g, b.g), f(a.b, b.b), f(a.a, b.a)};
}
inline Color alpha(Color c, float a) { c.a = uint8_t(255 * sat(a)); return c; }

// ---- palette used by every screen ----
constexpr Color C_INK{10, 10, 14, 255}, C_PANEL{20, 19, 24, 255}, C_LINE{58, 52, 58, 255}, C_BONE{222, 212, 196, 255},
    C_DIM{128, 118, 114, 255}, C_RED{214, 48, 44, 255}, C_AMBER{232, 158, 58, 255}, C_BLUE{86, 130, 196, 255}, C_GREEN{120, 176, 110, 255};

// ---- input ----
enum Act { A_UP, A_DOWN, A_LEFT, A_RIGHT, A_SPRINT, A_ROLL, A_CROUCH, A_LEANL, A_LEANR, A_FIRE, A_AIM, A_RELOAD, A_MELEE,
    A_GRAB, A_FINISH, A_USE, A_THROW, A_FOCUS, A_SLOT1, A_SLOT2, A_SLOT3, A_SLOT4, A_MAP, A_CHEAT, A_COUNT };
extern const char* ACT_NAME[A_COUNT];
extern const int   ACT_DEFAULT[A_COUNT];      // KEY_* or 1000+MOUSE_BUTTON_*

struct Input {
    bool down[A_COUNT]{}, hit[A_COUNT]{};
    V2 mouse{VW / 2.f, VH / 2.f};             // in internal pixels
    float wheel = 0;
    bool click = false, hold = false;         // left mouse for UI
    bool up = false, dn = false, left = false, right = false, ok = false, back = false, tab = false, pgup = false, pgdn = false, bksp = false, skip = false;
    bool cheatKey = false;                    // `/~
    int  rawKey = 0;                          // last key/mouse code, for rebinding
    string typed;
};
void pollInput(Input& in, const int* bind, Rectangle view);
const char* codeName(int code);
