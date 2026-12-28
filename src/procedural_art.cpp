// procedural_art.cpp - paints all sprites from maths. A Canvas holds colour + height + gloss; normals are
// derived from the height field so every sprite reacts to the dynamic lights without hand-made normal maps.
#include "art.hpp"
#include "weapons.hpp"

Art art;
static constexpr int AS = 2048;     // atlas size
static constexpr int TX = 2;        // texels per world px

const PropDef PROPS[P_COUNT] = {
    {"Table", 26, 16, 10, PF_LOW | PF_BREAK | PF_WOOD, 70, rgb(0x4a3022)}, {"Table", 18, 18, 10, PF_LOW | PF_BREAK | PF_ROUND | PF_WOOD, 50, rgb(0x4a3022)},
    {"Chair", 9, 9, 9, PF_LOW | PF_DYN | PF_BREAK | PF_WOOD, 20, rgb(0x3c2a22)}, {"Stool", 7, 7, 9, PF_LOW | PF_DYN | PF_BREAK | PF_ROUND, 18, rgb(0x2c2c34)},
    {"Sofa", 30, 13, 9, PF_LOW | PF_BREAK, 90, rgb(0x4c1c26)}, {"Desk", 28, 14, 10, PF_LOW | PF_BREAK | PF_WOOD, 80, rgb(0x3e2c26)},
    {"Terminal", 28, 14, 10, PF_LOW | PF_USE | PF_LIGHT, 0, rgb(0x2a2c36)}, {"Crate", 16, 16, 14, PF_LOW | PF_BREAK | PF_DYN | PF_WOOD, 60, rgb(0x5c4226)},
    {"Container", 34, 24, 25, PF_METAL, 0, rgb(0x33424c)}, {"Fuel drum", 10, 10, 13, PF_LOW | PF_EXPLODE | PF_ROUND | PF_DYN | PF_METAL, 24, rgb(0x7a2a20)},
    {"Bottle", 3, 3, 6, PF_DYN | PF_BREAK | PF_NOCOL, 1, rgb(0x2a5a3a)}, {"Lamp", 9, 9, 22, PF_LIGHT | PF_BREAK | PF_DYN | PF_ROUND, 8, rgb(0x7a6040)},
    {"Plant", 12, 12, 16, PF_BREAK | PF_DYN | PF_ROUND, 16, rgb(0x5a3a2a)}, {"Shelf", 32, 9, 25, PF_BREAK | PF_WOOD, 110, rgb(0x3a2a20)},
    {"Car", 27, 52, 9, PF_LOW | PF_CAR | PF_METAL, 260, rgb(0x20242e)}, {"Van", 29, 58, 20, PF_CAR | PF_METAL, 340, rgb(0x2c2c30)},
    {"Bar", 48, 12, 11, PF_LOW | PF_WOOD, 0, rgb(0x3a2018)}, {"Speaker", 16, 13, 25, PF_BREAK, 90, rgb(0x141418)}, {"Mixing desk", 36, 16, 12, PF_LOW | PF_LIGHT, 0, rgb(0x16161e)},
    {"Bed", 28, 34, 8, PF_LOW, 0, rgb(0x4a3a34)}, {"Piano", 28, 30, 12, PF_LOW | PF_WOOD, 0, rgb(0x101014)}, {"Pool table", 40, 22, 10, PF_LOW | PF_WOOD, 0, rgb(0x3a2014)},
    {"Statue", 14, 14, 27, 0, 0, rgb(0x8a8478)}, {"Hedge", 16, 16, 17, 0, 0, rgb(0x1a3020)}, {"Pillar", 14, 14, 28, 0, 0, rgb(0x6a665e)},
    {"Vending machine", 16, 12, 25, PF_LIGHT | PF_BREAK | PF_METAL, 80, rgb(0x5a1c22)}, {"Server rack", 14, 20, 26, PF_LIGHT | PF_BREAK | PF_METAL, 90, rgb(0x14161c)},
    {"Dumpster", 28, 16, 15, PF_LOW | PF_METAL, 0, rgb(0x1e3a30)}, {"Bench", 24, 8, 7, PF_LOW | PF_BREAK | PF_WOOD, 40, rgb(0x3a2c22)}, {"Bin", 8, 8, 11, PF_LOW | PF_DYN | PF_ROUND | PF_METAL, 0, rgb(0x33363c)},
    {"Hydrant", 7, 7, 10, PF_LOW | PF_ROUND | PF_METAL, 0, rgb(0x8a2a20)}, {"Extinguisher", 5, 5, 11, PF_SMOKE | PF_EXPLODE | PF_DYN | PF_ROUND | PF_METAL, 6, rgb(0xa02820)},
    {"Alarm panel", 10, 5, 16, PF_USE | PF_LIGHT | PF_BREAK | PF_METAL, 12, rgb(0x50545c)}, {"Breaker box", 10, 5, 18, PF_USE | PF_BREAK | PF_METAL, 30, rgb(0x5c5a4c)},
    {"Elevator", 32, 6, 28, PF_USE | PF_LIGHT | PF_METAL, 0, rgb(0x6c6458)}, {"Safe", 14, 14, 15, PF_LOW | PF_METAL | PF_USE, 0, rgb(0x3a3e44)},
    {"Weight bench", 24, 10, 8, PF_LOW | PF_METAL, 0, rgb(0x2a2a30)}, {"Ring post", 5, 5, 17, PF_METAL | PF_ROUND, 0, rgb(0x8a2020)}, {"Fountain", 44, 44, 7, PF_LOW | PF_ROUND, 0, rgb(0x7a766c)},
    {"Forklift", 20, 34, 18, PF_METAL, 0, rgb(0xa87820)}, {"Pallet", 18, 18, 5, PF_LOW | PF_BREAK | PF_WOOD, 30, rgb(0x5a4630)}, {"Street lamp", 6, 6, 28, PF_LIGHT | PF_ROUND | PF_METAL, 0, rgb(0x26282e)},
    {"Longcase clock", 13, 9, 27, PF_BREAK | PF_WOOD, 40, rgb(0x3a2216)}, {"Workbench", 32, 13, 10, PF_LOW | PF_WOOD, 0, rgb(0x46321e)}, {"File cabinet", 10, 12, 17, PF_METAL | PF_LOW, 0, rgb(0x4a5250)},
    {"Ledger", 12, 9, 8, PF_LOW | PF_USE | PF_BREAK | PF_LIGHT, 40, rgb(0x5a1a1a)}, {"Turnstile", 14, 5, 11, PF_LOW | PF_METAL, 0, rgb(0x70757c)}, {"Armchair", 14, 13, 9, PF_LOW | PF_BREAK, 50, rgb(0x2e3a34)},
};

#define SK1 rgb(0xd8a888)
#define SK2 rgb(0x9a6a4a)
#define SK3 rgb(0x6a4430)
#define SK4 rgb(0xe6c4ac)
const Look LOOKS[LK_COUNT] = {
    {"The Charcoal", rgb(0x23242c), rgb(0xd8d4cc), rgb(0x1a1a20), SK1, rgb(0x16120f), HAT_NONE, 1, true, false, false},
    {"Undertaker Grey", rgb(0x5a5c64), rgb(0x20222a), rgb(0x3c3e46), SK1, rgb(0x16120f), HAT_NONE, 1, true, false, false},
    {"Unsigned White", rgb(0xcfc8ba), rgb(0x2a2024), rgb(0xa8a196), SK1, rgb(0x16120f), HAT_NONE, 1, true, false, false},
    {"Red Clause", rgb(0x6e1c22), rgb(0x141014), rgb(0x1c1416), SK1, rgb(0x16120f), HAT_NONE, 1, true, false, false},
    {"Clockmaker", rgb(0x5a4630), rgb(0x8a9288), rgb(0x2c3440), SK1, rgb(0x16120f), HAT_NONE, 1, false, true, false},
    {"Closing Night", rgb(0x121218), rgb(0xf0ece2), rgb(0x0e0e12), SK1, rgb(0x16120f), HAT_BRIM, 1, true, false, false},
    {"Guard", rgb(0x2c3a56), rgb(0x9aa6b8), rgb(0x1c2230), SK1, rgb(0x4a3424), HAT_CAP, 1.02f, false, false, false},
    {"Guard", rgb(0x384048), rgb(0xb0b0a8), rgb(0x20242a), SK3, rgb(0x141010), HAT_NONE, 1.05f, false, true, false},
    {"Thug", rgb(0x5c3a26), rgb(0x3a3a3a), rgb(0x2a3448), SK2, rgb(0x1c1410), HAT_BALD, 1.06f, false, false, false},
    {"Thug", rgb(0x3c4630), rgb(0x8a7a5a), rgb(0x30302c), SK4, rgb(0x8a5a2a), HAT_HOOD, 1, false, false, false},
    {"Thug", rgb(0x6a2a3a), rgb(0x1c1c20), rgb(0x24242c), SK1, rgb(0x0e0c0c), HAT_NONE, .98f, false, false, true},
    {"Tactical", rgb(0x22282c), rgb(0x343c3e), rgb(0x1a1e20), SK1, rgb(0x101010), HAT_HELMET, 1.1f, false, true, false},
    {"Elite", rgb(0x161418), rgb(0x8a1c22), rgb(0x121014), SK4, rgb(0xb8b0a4), HAT_NONE, 1, true, false, true},
    {"Elite", rgb(0x2a1c30), rgb(0xc8a45a), rgb(0x18121c), SK2, rgb(0x0c0a0c), HAT_BUN, .95f, true, false, false},
    {"Heavy", rgb(0x3c3832), rgb(0x5a5246), rgb(0x282622), SK1, rgb(0x2a1c14), HAT_HELMET, 1.38f, false, true, false},
    {"Cass Vantry", rgb(0xb02a6a), rgb(0x1a1a28), rgb(0x20182c), SK2, rgb(0x38d0c8), HAT_LONG, 1, true, false, true},
    {"Aurel Lind", rgb(0xb8b2a2), rgb(0x6a1c24), rgb(0x8c8678), SK4, rgb(0xd8c08a), HAT_NONE, 1, true, false, false},
    {"Ives Lind", rgb(0x2c2a34), rgb(0xb8b2a2), rgb(0x1e1c24), SK4, rgb(0xd8c08a), HAT_NONE, 1, true, false, false},
    {"Bram Holloway", rgb(0x6a4a22), rgb(0x8a2a1c), rgb(0x2e2a28), SK1, rgb(0x9a5024), HAT_CAP, 1.34f, false, true, false},
    {"Mother Anvil", rgb(0x8a7a6a), rgb(0x3a2a2a), rgb(0x242024), SK2, rgb(0xb8b8b8), HAT_BUN, 1.36f, false, false, false},
    {"The Teller", rgb(0x3e4c5c), rgb(0xd8d8d8), rgb(0x2a343e), SK4, rgb(0x5a5a5a), HAT_BALD, 1.02f, false, true, true},
    {"Juno Falk", rgb(0xc88a20), rgb(0x18181c), rgb(0x20242c), SK3, rgb(0x100c0c), HAT_HOOD, .96f, false, false, false},
    {"Corrigan Ashe", rgb(0x1c4a44), rgb(0xd8c89a), rgb(0x12302c), SK4, rgb(0x8a2a1c), HAT_LONG, .96f, true, false, false},
    {"The Proxy", rgb(0xd8d4cc), rgb(0x16161a), rgb(0xb8b4ac), SK1, rgb(0x16120f), HAT_NONE, 1, true, false, true},
    {"Marta Quill", rgb(0x4a3a52), rgb(0xc8b89a), rgb(0x2c2430), SK4, rgb(0xd0ccc4), HAT_BUN, .92f, true, false, true},
    {"Patron", rgb(0x2a6a7a), rgb(0xd0d0d0), rgb(0x2a2a3a), SK2, rgb(0x201410), HAT_LONG, .92f, false, false, false},
    {"Patron", rgb(0xa86a3a), rgb(0x303030), rgb(0x3a3a48), SK1, rgb(0x5a3a1a), HAT_NONE, .96f, false, false, false},
    {"Patron", rgb(0x7a3a8a), rgb(0xe0c0d0), rgb(0x1c1c28), SK3, rgb(0x0c0808), HAT_BUN, .9f, false, false, false},
    {"Staff", rgb(0xb0aca0), rgb(0x202020), rgb(0x18181c), SK4, rgb(0x30241c), HAT_NONE, .95f, false, true, false},
    {"Target", rgb(0xb89a6a), rgb(0xb89a6a), rgb(0xa88a5a), rgb(0xc8aa7a), rgb(0xb89a6a), HAT_BALD, 1, false, false, false},
};

// ------------------------------------------------------------------ canvas
namespace {
struct Canvas {
    int w, h; vector<Color> c; vector<float> z, g; Rng r{0x1234567u};
    Canvas(float ww, float hh, uint32_t seed = 7) : w(std::max(2, int(std::ceil(ww * TX)))), h(std::max(2, int(std::ceil(hh * TX)))), c(w * h, Color{0, 0, 0, 0}), z(w * h, 0), g(w * h, .12f) { r.s = seed * 2654435761u + 1; }
    float W() const { return w / float(TX); }
    float H() const { return h / float(TX); }
    void px(int x, int y, Color k, float hh, float gl = -1) {
        if (x < 0 || y < 0 || x >= w || y >= h || !k.a) return;
        int i = y * w + x; c[i] = c[i].a && k.a < 255 ? Color{blend(c[i], k, k.a / 255.f).r, blend(c[i], k, k.a / 255.f).g, blend(c[i], k, k.a / 255.f).b, std::max(c[i].a, k.a)} : k; z[i] = hh; if (gl >= 0) g[i] = gl;
    }
    // rounded rectangle in world px with a bevelled edge
    void rect(float x, float y, float ww, float hh, Color k, float z0, float bevel = .7f, float rad = 0, float gl = -1) {
        for (int j = int(y * TX); j < int((y + hh) * TX + .5f); j++) for (int i = int(x * TX); i < int((x + ww) * TX + .5f); i++) {
            float px_ = (i + .5f) / TX, py = (j + .5f) / TX, dx = std::min(px_ - x, x + ww - px_), dy = std::min(py - y, y + hh - py), d = std::min(dx, dy);
            if (rad > 0 && dx < rad && dy < rad) { d = rad - std::hypot(rad - dx, rad - dy); if (d < 0) continue; }
            px(i, j, k, z0 - (bevel > 0 && d < bevel ? (bevel - d) : 0), gl);
        }
    }
    void oval(float cx, float cy, float rx, float ry, Color k, float z0, float dome = 1.5f, float gl = -1) {
        for (int j = int((cy - ry) * TX); j <= int((cy + ry) * TX); j++) for (int i = int((cx - rx) * TX); i <= int((cx + rx) * TX); i++) {
            float dx = ((i + .5f) / TX - cx) / rx, dy = ((j + .5f) / TX - cy) / ry, d = dx * dx + dy * dy;
            if (d < 1) px(i, j, k, z0 + dome * std::sqrt(1 - d), gl);
        }
    }
    void circ(float cx, float cy, float rr, Color k, float z0, float dome = 1.5f, float gl = -1) { oval(cx, cy, rr, rr, k, z0, dome, gl); }
    void line(V2 a, V2 b, float t, Color k, float z0, float gl = -1) {
        V2 d = b - a; float L = std::max(len(d), .01f);
        for (int j = int((std::min(a.y, b.y) - t) * TX); j <= int((std::max(a.y, b.y) + t) * TX); j++) for (int i = int((std::min(a.x, b.x) - t) * TX); i <= int((std::max(a.x, b.x) + t) * TX); i++) {
            V2 p{(i + .5f) / TX, (j + .5f) / TX}; float u = clampf(dot(p - a, d) / (L * L), 0, 1), e = len(p - (a + d * u));
            if (e < t * .5f) px(i, j, k, z0 + .5f * (1 - e / (t * .5f)), gl);
        }
    }
    void grain(float amt, bool vertical = false) {          // directional streaks (wood, cloth)
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int q = j * w + i; if (!c[q].a) continue; uint32_t s = uint32_t(vertical ? i * 73 + (j / 9) * 19 : j * 73 + (i / 9) * 19) * 2654435761u; float n = ((s >> 24) / 255.f - .5f); c[q] = shade(c[q], 1 + n * amt); z[q] += n * amt * .6f; }
    }
    void noise(float amt, float hz = .3f) { for (int q = 0; q < w * h; q++) if (c[q].a) { float n = r.f() - .5f; c[q] = shade(c[q], 1 + n * amt); z[q] += n * hz; } }
    void ink(float k = .45f) {                              // darken silhouette edge: reads as pixel-art outline
        vector<Color> o = c;
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (c[j * w + i].a) {
            auto e = [&](int x, int y) { return x < 0 || y < 0 || x >= w || y >= h || c[y * w + x].a < 90; };
            if (e(i - 1, j) || e(i + 1, j) || e(i, j - 1) || e(i, j + 1)) o[j * w + i] = shade(c[j * w + i], k);
        }
        c = o;
    }
};
float hash2(int x, int y, int s) { uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(s) * 1274126177u; h = (h ^ (h >> 15)) * 2246822519u; h = (h ^ (h >> 13)) * 3266489917u; return ((h ^ (h >> 16)) & 0xffff) / 65535.f; }
float vnoise(float x, float y, int per, int s) {            // tileable value noise
    int xi = int(std::floor(x)), yi = int(std::floor(y)); float fx = smooth(x - xi), fy = smooth(y - yi);
    auto m = [&](int v) { return ((v % per) + per) % per; };
    return mix(mix(hash2(m(xi), m(yi), s), hash2(m(xi + 1), m(yi), s), fx), mix(hash2(m(xi), m(yi + 1), s), hash2(m(xi + 1), m(yi + 1), s), fx), fy);
}
float fbm(float x, float y, int per, int s) { return vnoise(x, y, per, s) * .55f + vnoise(x * 2, y * 2, per * 2, s + 1) * .3f + vnoise(x * 4, y * 4, per * 4, s + 2) * .15f; }

vector<Color> A, N; int cx = 2, cy = 2, rowH = 0;
Spr blit(const Canvas& s, bool wrap = false) {
    const int pad = 2;
    if (cx + s.w + pad * 2 > AS) { cx = 2; cy += rowH + pad * 2; rowH = 0; }
    int X = cx + pad, Y = cy + pad; cx += s.w + pad * 2; rowH = std::max(rowH, s.h);
    if (Y + s.h + pad > AS) { TraceLog(LOG_ERROR, "ART: atlas overflow"); Y = 4; }
    auto Z = [&](int x, int y) { if (wrap) { x = (x + s.w) % s.w; y = (y + s.h) % s.h; } else { x = std::clamp(x, 0, s.w - 1); y = std::clamp(y, 0, s.h - 1); } return s.c[y * s.w + x].a ? s.z[y * s.w + x] : 0; };
    if (!A.empty()) for (int j = -pad; j < s.h + pad; j++) for (int i = -pad; i < s.w + pad; i++) {
        int sx = wrap ? (i + s.w) % s.w : std::clamp(i, 0, s.w - 1), sy = wrap ? (j + s.h) % s.h : std::clamp(j, 0, s.h - 1);
        bool out = !wrap && (i < 0 || j < 0 || i >= s.w || j >= s.h);
        Color c = s.c[sy * s.w + sx]; if (out) c.a = 0;
        if (!c.a && !out) for (auto [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) { int u = sx + dx, v = sy + dy; if (u >= 0 && v >= 0 && u < s.w && v < s.h && s.c[v * s.w + u].a) { c = s.c[v * s.w + u]; c.a = 0; } }  // bleed colour, not alpha
        float nx = (Z(sx - 1, sy) - Z(sx + 1, sy)) * .9f, ny = (Z(sx, sy - 1) - Z(sx, sy + 1)) * .9f, l = std::sqrt(nx * nx + ny * ny + 1);
        size_t d = size_t(Y + j) * AS + X + i;
        A[d] = c; N[d] = {uint8_t(127.5f + 127.5f * nx / l), uint8_t(127.5f + 127.5f * ny / l), uint8_t(clampf(s.z[sy * s.w + sx] * 6, 0, 255)), uint8_t(sat(s.g[sy * s.w + sx]) * 255)};
    }
    float k = 1.f / AS;
    return {X * k, Y * k, (X + s.w) * k, (Y + s.h) * k, s.w / float(TX), s.h / float(TX)};
}

// ------------------------------------------------------------------ floors (64 world px, tileable)
Spr paintFloor(Floor f) {
    const float SZ = f == F_ASPHALT || f == F_GRASS ? 128.f : 64.f; const int K = int(SZ / 64); Canvas s(SZ, SZ, f + 11);
    for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) {
        float x = i / 2.f, y = j / 2.f, n = fbm(i / 16.f, j / 16.f, 8 * K, f * 7), n2 = hash2(i, j, f); Color c{90, 90, 90, 255}; float z = 1, g = .1f;
        auto seam = [&](float v, float per, float w) { float m = std::fmod(v, per); return m < w; };
        switch (f) {
            case F_ASPHALT: case F_PARKING: { c = rgb(f == F_ASPHALT ? 0x2b2d36 : 0x3a3b40); c = shade(c, .72f + n * .45f + (n2 - .5f) * .22f); float p = fbm(i / 32.f, j / 32.f, 4 * K, 91), wet = f == F_ASPHALT ? smooth((p - .4f) * 5) : smooth((p - .6f) * 5) * .6f; g = mix(f == F_ASPHALT ? .3f : .12f, .95f, wet); z = 1 + n2 * .5f * (1 - wet); c = shade(c, 1 - .3f * wet); break; }
            case F_SIDEWALK: { c = shade(rgb(0x565660), .8f + n * .35f + (n2 - .5f) * .1f); g = .35f + n * .3f; if (seam(x, 32, 1) || seam(y, 32, 1)) { c = shade(c, .5f); z = 0; } else if (seam(x + .9f, 32, 1)) z = 1.4f; break; }
            case F_WOOD: case F_DOCK: { int row = int(y / 5.334f); float off = hash2(row, 3, f) * 64, bx = std::fmod(x + off, 64.f); int pl = int(bx / 32); float t = hash2(row, pl, 5 + f), gr = hash2(i / 7 + pl * 40, j, 9); c = blend(rgb(f == F_WOOD ? 0x5a3a26 : 0x4a463e), rgb(f == F_WOOD ? 0x7a5234 : 0x6a6458), t); c = shade(c, .8f + gr * .28f); g = f == F_WOOD ? .32f : .4f; if (std::fmod(y, 5.334f) < .6f || std::fmod(bx, 32.f) < .6f) { c = shade(c, .45f); z = 0; } break; }
            case F_PARQUET: { int bxx = int(x / 8), by = int(y / 8); bool v = (bxx + by) & 1; float u = v ? std::fmod(x, 8.f) : std::fmod(y, 8.f); int st = int(u / 2.67f); c = shade(blend(rgb(0x6a4226), rgb(0x8a5c36), hash2(bxx * 4 + st, by, 6)), .8f + hash2(v ? i : i / 5, v ? j / 5 : j, 4) * .25f); g = .5f; if (std::fmod(u, 2.67f) < .5f || std::fmod(v ? y : x, 8.f) < .5f) { c = shade(c, .5f); z = .3f; } break; }
            case F_CHECKER: { bool k = (int(x / 16) + int(y / 16)) & 1; float vein = std::fabs(std::sin((x + y) * .2f + n * 9)); c = k ? rgb(0x1e1c22) : rgb(0xa8a096); c = shade(c, .82f + n * .3f); if (vein < .07f) c = blend(c, k ? rgb(0x5a5450) : rgb(0x7a7470), .5f); g = .72f; if (seam(x, 16, .5f) || seam(y, 16, .5f)) { c = shade(c, .6f); z = .5f; } break; }
            case F_MARBLE: { float vein = std::fabs(std::sin((x - y * .6f) * .15f + n * 11)); c = shade(rgb(0x7c7874), .85f + n * .3f); if (vein < .08f) c = rgb(0xb09050); g = .78f; if (seam(x, 32, .5f) || seam(y, 32, .5f)) { c = shade(c, .55f); z = .5f; } break; }
            case F_CARPET: { float u = std::fabs(std::fmod(x, 16.f) - 8), v = std::fabs(std::fmod(y, 16.f) - 8); c = rgb(0x5a1820); if (std::fabs(u + v - 8) < .9f) c = rgb(0xa87838); else if (u + v < 2.2f) c = rgb(0xb89048); else if (std::fabs(u + v - 5) < .6f) c = rgb(0x38101a); c = shade(c, .82f + n2 * .3f); z = 1 + n2 * .7f; g = .03f; break; }
            case F_OFFICE: { bool k = (int(x / 16) + int(y / 16)) & 1; c = shade(rgb(k ? 0x3a4450 : 0x343c48), .85f + n2 * .28f); z = 1 + n2 * .5f; g = .03f; if (seam(x, 16, .5f) || seam(y, 16, .5f)) c = shade(c, .8f); break; }
            case F_CONCRETE: { c = shade(rgb(0x5a5852), .7f + n * .5f + (n2 - .5f) * .1f); g = .1f + sat((n - .55f) * 5) * .4f; float cr = std::fabs(fbm(i / 21.33f, j / 21.33f, 6, 55) - .5f); if (cr < .008f && n > .56f) { c = shade(c, .55f); z = .3f; } break; }
            case F_CLUB: { int a = int(x / 16), b = int(y / 16); c = shade(rgb(0x1a1826), .9f + hash2(a, b, 2) * .4f); g = .85f; if (std::fmod(x, 16.f) < .9f || std::fmod(y, 16.f) < .9f) { c = rgb(0x08080c); z = .3f; } break; }
            case F_GRASS: { float bl = hash2(i, j / 3, 8); c = shade(blend(rgb(0x1c3220), rgb(0x34502c), n), .7f + bl * .6f); z = 1 + bl * 1.4f; g = .15f; break; }
            case F_GRAVEL: { float pb = hash2(i / 2, j / 2, 4); c = shade(blend(rgb(0x6a645a), rgb(0x8a8272), pb), .65f + pb * .5f); z = pb * 1.6f; g = .12f; break; }
            case F_BATH: { c = shade(rgb(0x8aa0a0), .85f + hash2(int(x / 4), int(y / 4), 4) * .22f); g = .7f; if (seam(x, 4, .5f) || seam(y, 4, .5f)) { c = rgb(0x4a5656); z = .5f; } break; }
            case F_GRATE: { bool k = std::fmod(x, 4.f) < 1.1f || std::fmod(y, 8.f) < 1.1f; c = k ? shade(rgb(0x5c6066), .8f + n * .4f) : rgb(0x0a0b0e); z = k ? 1.5f : 0; g = k ? .5f : 0; break; }
            case F_WATER: { float w = std::sin(x * .3927f + n * 8) * .5f + std::sin(y * .589f + n * 6) * .5f; c = blend(rgb(0x0c1c28), rgb(0x1c3c4c), w * .5f + .5f); z = 1 + w * 1.2f; g = 1; break; }
            case F_PIT: c = shade(rgb(0x050507), .6f + n * .8f); g = 0; break;
            case F_CANVAS: { c = shade(rgb(0xb8ae98), .82f + n * .25f + n2 * .06f); g = .05f; z = 1 + ((i + j) & 1) * .25f; if (n > .72f) c = blend(c, rgb(0x6a2a20), .22f); break; }
            default: break;
        }
        int q = j * s.w + i; s.c[q] = c; s.z[q] = z; s.g[q] = g;
    }
    return blit(s, true);
}
Spr paintWall(WallTex t) {              // 16 x 28 face, u wraps
    Canvas s(16, WALLH, t + 40);
    for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) {
        float x = i / 2.f, y = j / 2.f, n = hash2(i, j, t + 60); Color c; float z = 1;
        if (t == WT_BRICK) { int r = int(y / 3.5f); float bx = std::fmod(x + (r & 1) * 4, 8.f); c = shade(blend(rgb(0x5a3028), rgb(0x74443a), hash2(r, int((x + (r & 1) * 4) / 8) % 2, 3)), .85f + n * .3f); if (std::fmod(y, 3.5f) < .6f || bx < .6f) { c = rgb(0x2a2220); z = 0; } }
        else if (t == WT_PAPER) { c = std::fmod(x, 4.f) < 2 ? rgb(0x5c2c30) : rgb(0x682f34); if (y > 19) c = rgb(0x4a3020); if (y > 18.5f && y < 19.6f) { c = rgb(0x9a7a48); z = 1.6f; } c = shade(c, .9f + n * .15f); }
        else if (t == WT_CONCRETE) { c = shade(rgb(0x64645e), .75f + fbm(i / 8.f, j / 8.f, 4, 3) * .4f + n * .1f); if (std::fmod(y, 14.f) < .5f) { c = shade(c, .6f); z = .4f; } }
        else if (t == WT_PANEL) { c = shade(rgb(0x8a929a), .92f + n * .08f); if (std::fmod(x, 8.f) < .5f || std::fmod(y, 14.f) < .5f) { c = rgb(0x3a4048); z = .2f; } }
        else if (t == WT_WOOD) { c = shade(rgb(0x4e3020), .8f + hash2(i, j / 8, 5) * .4f); if (std::fmod(x, 8.f) < .8f || y < 2 || y > 25) { c = shade(c, .6f); z = .3f; } }
        else { int r = int(y / 7); float bx = std::fmod(x + (r & 1) * 8, 16.f); c = shade(rgb(0x7c766a), .75f + hash2(r, int(bx / 16), 9) * .2f + n * .2f); if (std::fmod(y, 7.f) < .7f || bx < .7f) { c = rgb(0x3a3630); z = 0; } }
        c = shade(c, 1.f - .35f * (y / WALLH) * (y / WALLH)); if (y < 1.2f) { c = shade(c, 1.35f); z += .6f; }
        int q = j * s.w + i; s.c[q] = c; s.z[q] = z;
    }
    return blit(s, true);
}

// ------------------------------------------------------------------ props
Spr paintProp(PropType t) {
    const PropDef& d = PROPS[t]; Canvas s(d.w, d.h, t + 100); float w = d.w, h = d.h; Color k = d.side;
    auto top = [&](Color c, float b = 1, float rad = 1, float gl = .25f) { s.rect(0, 0, w, h, c, 4, b, rad, gl); };
    switch (t) {
        case P_TABLE: top(rgb(0x6e4a2e)); s.grain(.35f); s.rect(4, 3, 7, 5, rgb(0xc8bca4), 4.6f, .3f); s.circ(19, 9, 2.2f, rgb(0x9aa4a8), 4.6f, .6f, .8f); s.circ(19, 9, 1.4f, rgb(0x4a2a1a), 4.4f, 0); break;
        case P_ROUND: s.circ(9, 9, 9, rgb(0x6e4a2e), 4, .4f, .4f); s.grain(.3f); s.circ(9, 9, 6.6f, rgb(0x7e5636), 4.4f, .2f, .4f); s.circ(6, 7, 1.6f, rgb(0xb8d0d0), 5, 1, 1); s.circ(12, 11, 1.4f, rgb(0xc89a48), 5, 1, 1); break;
        case P_CHAIR: s.rect(1, 1, 8, 7, rgb(0x6a4630), 3, .8f, 1.5f); s.grain(.3f); s.rect(0, 0, 1.8f, 9, rgb(0x4a2e20), 5, .5f, .6f); break;
        case P_STOOL: s.circ(3.5f, 3.5f, 3.5f, rgb(0x8a8e96), 3, .5f, .8f); s.circ(3.5f, 3.5f, 2.6f, rgb(0x7a1e28), 4, 1.2f, .3f); break;
        case P_SOFA: s.rect(0, 0, w, h, shade(k, 1.0f), 4, 1.5f, 3); s.rect(2.6f, 3.4f, 12, 8.8f, shade(k, 1.45f), 3.4f, 1.6f, 2); s.rect(15.4f, 3.4f, 12, 8.8f, shade(k, 1.4f), 3.4f, 1.6f, 2); s.noise(.12f); break;
        case P_ARMCHAIR: s.rect(0, 0, w, h, shade(k, 1.1f), 4, 1.5f, 3); s.rect(3, 3.4f, 8.4f, 8.6f, shade(k, 1.6f), 3.2f, 1.6f, 2); s.noise(.12f); break;
        case P_DESK: case P_TERMINAL: top(t == P_DESK ? rgb(0x5a3e2e) : rgb(0x3a3e4a)); s.grain(.18f); s.rect(3, 7, 7, 5, rgb(0xcac2b0), 4.5f, .2f); s.rect(4, 8, 7, 5, rgb(0xd8d2c0), 4.8f, .2f);
            s.rect(13, 1.4f, 11, 2.4f, rgb(0x16181e), 6, .4f); s.rect(13.6f, 3.6f, 9.8f, 1, t == P_TERMINAL ? rgb(0x7affc8) : rgb(0x5a88c8), 6, 0); s.rect(14, 7, 9, 3.4f, rgb(0x20222a), 4.8f, .4f, .5f); break;
        case P_CRATE: top(rgb(0x7a5a34), .6f, .4f, .05f); s.grain(.35f); s.rect(0, 0, 16, 2, rgb(0x8c6a40), 5, .4f); s.rect(0, 14, 16, 2, rgb(0x8c6a40), 5, .4f); s.rect(0, 0, 2, 16, rgb(0x8c6a40), 5, .4f); s.rect(14, 0, 2, 16, rgb(0x8c6a40), 5, .4f); s.line({2, 2}, {14, 14}, 2, rgb(0x846238), 5); break;
        case P_BIGCRATE: top(rgb(0x3e5260), .6f, .5f, .3f); for (int i = 1; i < 11; i++) s.rect(i * 3.f, 1, 1.1f, h - 2, rgb(0x31414c), 3.4f, .4f); s.rect(10, 9, 14, 6, rgb(0xb0a890), 4.4f, .2f); s.rect(11.5f, 11, 11, 1.6f, rgb(0x8a2a24), 4.4f, 0); s.noise(.18f); break;
        case P_BARREL: s.circ(5, 5, 5, rgb(0x9a3226), 4, .4f, .5f); s.circ(5, 5, 4, rgb(0x7c281e), 3.4f, .3f, .5f); s.rect(2.4f, 4.2f, 5.2f, 1.6f, rgb(0xe0b040), 3.8f, 0); s.circ(7, 2.8f, .8f, rgb(0x2a2a2a), 4.2f, .4f); break;
        case P_BOTTLE: s.circ(1.5f, 1.5f, 1.5f, rgb(0x2f7a4a), 3, 1.5f, 1); s.circ(1.5f, 1.5f, .7f, rgb(0x9ad0a8), 5, .5f, 1); break;
        case P_LAMP: s.circ(4.5f, 4.5f, 4.5f, rgb(0xf0d0a0), 5, 2, .1f); s.circ(4.5f, 4.5f, 1.8f, rgb(0xfff4dc), 6, 1); break;
        case P_PLANT: s.circ(6, 6, 3.4f, rgb(0x6a4030), 2, .3f); for (int i = 0; i < 13; i++) { float a = i * 2.4f, r = 2 + (i % 4) * 1.1f; s.oval(6 + std::cos(a) * r, 6 + std::sin(a) * r, 1.9f, 1.3f, shade(rgb(0x3a6a40), .65f + .1f * (i % 5)), 3 + i * .15f, 1.2f, .3f); } break;
        case P_SHELF: top(rgb(0x4a3424), .6f, .3f); s.grain(.25f); for (int i = 0; i < 14; i++) s.rect(1.4f + i * 2.1f, 1.6f, 1.8f, 5.4f + s.r.f(), shade(rgb(pick<uint32_t>({0x7a2a2a, 0x2a4a6a, 0x9a8a5a, 0x3a5a3a, 0x5a3a5a}, s.r.i(5))), .8f + s.r.f() * .3f), 4.4f + s.r.f(), .3f); break;
        case P_CAR: s.rect(0, 0, w, h, rgb(0x2c3444), 3, 2.4f, 5, .9f); s.rect(3, 2, 21, 12, rgb(0x343e50), 4, 1.5f, 3, .95f); s.rect(3, 41, 21, 9, rgb(0x343e50), 4, 1.2f, 3, .95f); s.rect(2, .4f, 4, 1.6f, rgb(0xfff0c8), 3.2f, 0, .5f); s.rect(21, .4f, 4, 1.6f, rgb(0xfff0c8), 3.2f, 0, .5f); s.rect(2, 50, 5, 1.6f, rgb(0xd02020), 3.2f, 0, .5f); s.rect(20, 50, 5, 1.6f, rgb(0xd02020), 3.2f, 0, .5f); s.line({13.5f, 3}, {13.5f, 13}, .8f, rgb(0x283040), 3.8f); break;
        case P_VAN: s.rect(0, 0, w, h, rgb(0x5a5c60), 4, 2, 3, .6f); s.rect(3, 4, 23, 6, rgb(0x101820), 3, .6f, 2, 1); s.rect(3, 14, 23, 40, rgb(0x66686c), 4.6f, .8f, 1.5f, .6f); for (int i = 0; i < 6; i++) s.rect(5, 18 + i * 6.f, 19, .8f, rgb(0x505256), 4.2f, 0); s.rect(2, 0, 4, 1.4f, rgb(0xfff0c8), 4, 0); s.rect(23, 0, 4, 1.4f, rgb(0xfff0c8), 4, 0); break;
        case P_BAR: top(rgb(0x5c3424), 1.2f, 1, .8f); s.grain(.25f); s.rect(0, 9.4f, w, 2.6f, rgb(0xa87c3c), 4.6f, .8f, .4f, .9f); for (int i = 0; i < 6; i++) { s.circ(5 + i * 7.5f, 4.4f + (i % 2) * 1.6f, 1.4f, rgb(i % 3 ? 0xb8d4d8 : 0xd8a040), 5, 1.2f, 1); } break;
        case P_SPEAKER: top(rgb(0x1a1a20), .8f, .8f); s.circ(8, 7.4f, 4.6f, rgb(0x2c2c36), 3, -1.2f); s.circ(8, 7.4f, 2, rgb(0x4a4a58), 3.4f, 1); break;
        case P_DJ: top(rgb(0x20202a), 1, 1.5f); for (float x : {8.f, 28.f}) { s.circ(x, 8, 5.4f, rgb(0x0c0c10), 4.6f, .2f, .9f); s.circ(x, 8, 1.8f, rgb(0xd03a7a), 5, .2f); } for (int i = 0; i < 12; i++) s.rect(15.5f + (i % 4) * 1.5f, 3 + (i / 4) * 3.6f, 1, 2.4f, rgb(pick<uint32_t>({0x38e0d0, 0xe03a7a, 0xe0c040}, i % 3)), 5, .1f); break;
        case P_BED: top(rgb(0x5a4038), 1, 1.5f); s.rect(1.5f, 7, w - 3, h - 8.5f, rgb(0x7a2a36), 4.6f, 1.8f, 2); s.rect(1.5f, 11, w - 3, 3, rgb(0xd8d0c4), 4.8f, 1, 1); s.rect(3, 1.5f, 10, 7, rgb(0xe4ded2), 5, 1.8f, 2.2f); s.rect(15, 1.5f, 10, 7, rgb(0xe4ded2), 5, 1.8f, 2.2f); break;
        case P_PIANO: s.rect(0, 0, w, 9, rgb(0x16161a), 4, .8f, 1, .95f); s.oval(14, 12, 13.6f, 17.5f, rgb(0x16161a), 4, .8f, .95f); s.rect(2, 1.4f, 24, 4, rgb(0xece6da), 4.6f, .2f); for (int i = 0; i < 16; i++) if (i % 7 != 2 && i % 7 != 6) s.rect(3 + i * 1.46f, 1.4f, .8f, 2.4f, rgb(0x0c0c0e), 5, 0); break;
        case P_POOL: top(rgb(0x4a2818), 1.2f, 1.5f, .5f); s.rect(2.4f, 2.4f, w - 4.8f, h - 4.8f, rgb(0x1c5a44), 3.2f, .5f, .5f, .02f); for (float x : {2.6f, 20.f, 37.4f}) for (float y : {2.6f, 19.4f}) s.circ(x, y, 1.5f, rgb(0x08080a), 1, 0); for (int i = 0; i < 7; i++) s.circ(8 + s.r.f() * 24, 5 + s.r.f() * 12, 1.1f, rgb(pick<uint32_t>({0xe8e0d0, 0xd04030, 0xe0b030, 0x3050a0}, i % 4)), 4, 1, 1); break;
        case P_STATUE: s.rect(0, 0, 14, 14, rgb(0x6c665c), 2, 1, .5f); s.oval(7, 7, 5.6f, 3.6f, rgb(0xb0a898), 5, 3); s.circ(7.6f, 7, 2.5f, rgb(0xc4bcac), 8, 2); s.line({9, 4}, {13, 6}, 2, rgb(0xb0a898), 7); s.noise(.12f); break;
        case P_HEDGE: s.rect(0, 0, 16, 16, rgb(0x24402a), 3, .6f, 1, .1f); for (int i = 0; i < 90; i++) s.oval(s.r.f() * 16, s.r.f() * 16, 1.4f, 1, shade(rgb(0x2e5434), .6f + s.r.f() * .8f), 3 + s.r.f() * 1.6f, .8f, .25f); break;
        case P_PILLAR: s.rect(0, 0, 14, 14, rgb(0x7a756a), 4, 1, 1); s.rect(2, 2, 10, 10, rgb(0x8a857a), 5, .8f, 5); break;
        case P_VEND: top(rgb(0x8a2630), .7f, .5f, .5f); s.rect(1, 9.6f, 10, 2.4f, rgb(0xc8f0ff), 4, 0); break;
        case P_RACK: top(rgb(0x1e2028), .7f, .5f, .4f); for (int i = 0; i < 8; i++) { s.rect(2, 1.6f + i * 2.2f, 10, 1.4f, rgb(0x101216), 3.6f, 0); s.rect(10, 1.9f + i * 2.2f, 1, .8f, rgb(i % 3 ? 0x40ff90 : 0xff5040), 4.4f, 0); } break;
        case P_DUMP: top(rgb(0x2a5446), 1, 1, .5f); s.rect(1, 1, 12.6f, 14, rgb(0x264a3e), 4.8f, .8f); s.rect(14.4f, 1, 12.6f, 14, rgb(0x2c5a4a), 4.8f, .8f); s.noise(.25f); break;
        case P_BENCH: for (int i = 0; i < 3; i++) s.rect(0, .4f + i * 2.6f, w, 2, rgb(0x5a4430), 4, .5f, .3f); s.grain(.35f); s.rect(3, 0, 1.4f, h, rgb(0x2a2a2e), 3.4f, .3f); s.rect(19.6f, 0, 1.4f, h, rgb(0x2a2a2e), 3.4f, .3f); break;
        case P_BIN: s.circ(4, 4, 4, rgb(0x5a5e66), 4, .5f, .7f); s.circ(4, 4, 2.8f, rgb(0x101114), 2, -.6f); break;
        case P_HYDRANT: s.rect(0, 2.4f, 7, 2.2f, rgb(0x9a3024), 3, .6f, .6f); s.circ(3.5f, 3.5f, 2.8f, rgb(0xb83a2c), 4, 1.6f, .6f); break;
        case P_EXTING: s.circ(2.5f, 2.5f, 2.5f, rgb(0xc83028), 3, 1.6f, .9f); s.circ(2.5f, 2.5f, 1, rgb(0x1a1a1a), 5, .3f); break;
        case P_ALARM: top(rgb(0x707680), .6f, .5f, .6f); s.circ(3, 2.5f, 1.4f, rgb(0xff4030), 5, .8f); s.rect(6, 1.4f, 3, 2.2f, rgb(0xe8c040), 4.6f, 0); break;
        case P_BREAKER: top(rgb(0x7a7862), .6f, .4f, .4f); s.line({3, 1.2f}, {5, 3.8f}, 1, rgb(0xe0c020), 5); s.line({5, 1.2f}, {7, 3.8f}, 1, rgb(0xe0c020), 5); break;
        case P_ELEV: top(rgb(0x9a8a6a), .7f, .4f, .9f); s.rect(15.6f, 0, .8f, h, rgb(0x2a241c), 2, 0); s.rect(29, 2, 1.6f, 2, rgb(0xffd880), 5, 0); break;
        case P_SAFE: top(rgb(0x50565e), 1, 1, .6f); s.circ(7, 7, 3.6f, rgb(0x8a9098), 5, .8f, .9f); s.line({4.4f, 7}, {9.6f, 7}, .9f, rgb(0x30343a), 6); break;
        case P_WEIGHTS: s.rect(0, 3, w, 4, rgb(0x2a2a30), 4, .7f, 1); s.rect(8, 2, 15, 6, rgb(0x7a1c20), 4.6f, 1, 1); s.rect(5, 0, 1, 10, rgb(0xb0b4ba), 6, .3f); s.rect(4, 0, 3, 2, rgb(0x16161a), 6, .5f); s.rect(4, 8, 3, 2, rgb(0x16161a), 6, .5f); break;
        case P_POST: s.circ(2.5f, 2.5f, 2.5f, rgb(0xb02a28), 5, 1.4f, .5f); break;
        case P_FOUNTAIN: s.circ(22, 22, 22, rgb(0x8a8478), 4, .5f, .3f); s.circ(22, 22, 19, rgb(0x173848), 2, .3f, 1); for (int i = 1; i < 5; i++) for (int a = 0; a < 60; a++) s.circ(22 + std::cos(a * .1047f) * i * 4.2f, 22 + std::sin(a * .1047f) * i * 4.2f, .5f, rgb(0x3a6a7c), 2.6f, .4f, 1); s.circ(22, 22, 5, rgb(0x9a9488), 5, 2); s.circ(22, 22, 2, rgb(0xb8e0e8), 7, 1.5f, 1); s.noise(.1f); break;
        case P_FORK: s.rect(3, 0, 2, 13, rgb(0x5a5e66), 2, .4f); s.rect(15, 0, 2, 13, rgb(0x5a5e66), 2, .4f); s.rect(1, 12, 18, 21, rgb(0xd09a28), 4, 1.4f, 2, .5f); s.rect(4, 17, 12, 9, rgb(0x22252a), 5, .8f, 1); s.rect(3, 28, 14, 4, rgb(0x2a2a2a), 4.4f, .8f, 1); break;
        case P_PALLET: for (int i = 0; i < 5; i++) s.rect(0, i * 3.7f, 18, 2.8f, shade(rgb(0x8a6c46), .8f + .08f * (i % 3)), 4, .5f); s.grain(.35f); break;
        case P_STREETLAMP: s.circ(3, 3, 3, rgb(0x3a3e46), 5, 1, .7f); s.circ(3, 3, 1.6f, rgb(0xffe8b8), 6, .4f); break;
        case P_CLOCK: top(rgb(0x4e2e1c), .9f, 1, .6f); s.grain(.25f); s.rect(2, 6.2f, 9, 2.8f, rgb(0xe8dcb8), 4.6f, 0); s.rect(6.2f, 6.4f, .7f, 2, rgb(0x16120e), 5, 0); break;
        case P_BENCHWORK: top(rgb(0x6a4e30), .8f, .6f, .1f); s.grain(.35f); for (int i = 0; i < 6; i++) { float x = 3 + i * 5, y = 3 + (i * 7) % 7; s.circ(x, y, 1.9f, rgb(0xb8903a), 5, .4f, .8f); s.circ(x, y, .9f, rgb(0x5a4018), 4.6f, 0); } s.line({22, 10}, {30, 9}, .9f, rgb(0x9aa0a8), 5); break;
        case P_FILECAB: top(rgb(0x5e6866), .7f, .4f, .4f); s.rect(1.4f, 9.6f, 7, 1.6f, rgb(0x2a3030), 4.4f, 0); s.noise(.12f); break;
        case P_LEDGER: s.rect(0, 0, 12, 9, rgb(0x6a1c1e), 4, .7f, .7f, .3f); s.rect(1.6f, 1, 8.8f, 7, rgb(0xe0d4b4), 4.6f, .3f); s.rect(5.7f, 1, .6f, 7, rgb(0x8a7c60), 4.2f, 0); for (int i = 0; i < 4; i++) { s.rect(2.2f, 2.2f + i * 1.4f, 3, .5f, rgb(0x5a5040), 4.6f, 0); s.rect(6.8f, 2.2f + i * 1.4f, 3, .5f, rgb(0x5a5040), 4.6f, 0); } break;
        case P_TURNSTILE: top(rgb(0x8a9098), .8f, 1, .8f); s.line({7, 2.5f}, {13, 2.5f}, 1.2f, rgb(0xc0c4ca), 5); s.rect(2, 1.6f, 2, 1.6f, rgb(0xff5040), 5, 0); break;
        default: top(k); break;
    }
    s.ink(.5f);
    return blit(s);
}
Spr paintRoof(PropType t) {
    if (t != P_CAR) return {};
    Canvas s(21, 27, 5); s.rect(0, 0, 21, 27, rgb(0x0e1620), 3, 1.6f, 4, 1); s.rect(1.8f, 6, 17.4f, 15, rgb(0x303a4c), 4.4f, 1.2f, 2, .95f); s.ink(.5f); return blit(s);
}

// ------------------------------------------------------------------ people. +x is forward.
void paintLook(int id) {
    const Look& L = LOOKS[id]; float b = L.build; Spr* P = art.part[id]; Color dk = shade(L.coat, .72f), lt = shade(L.coat, 1.35f);
    { Canvas s(10, 10, id);                                                                     // head
      s.circ(4.8f, 5, 3.9f, L.hair, 4, 2.6f, .3f);
      if (L.hat != HAT_HELMET && L.hat != HAT_HOOD) { s.oval(6.9f, 5, 2.3f, 3, L.skin, 4.2f, 1.6f); s.oval(5.4f, 5, 2.7f, 3.6f, L.hat == HAT_BALD ? L.skin : L.hair, 5, 2.4f, .35f); s.oval(9.1f, 5, .7f, .7f, shade(L.skin, 1.1f), 5, .6f); s.circ(5.2f, 1.2f, .8f, L.skin, 3, .5f); s.circ(5.2f, 8.8f, .8f, L.skin, 3, .5f); }
      if (L.hat == HAT_NONE) { s.line({2.2f, 3.4f}, {6.8f, 3.9f}, .7f, shade(L.hair, 1.7f), 7.2f, .6f); s.line({2, 5.6f}, {6.4f, 5.8f}, .6f, shade(L.hair, 1.45f), 7.2f, .6f); }
      if (L.hat == HAT_CAP) { s.circ(4.8f, 5, 3.9f, dk, 5, 2.2f, .1f); s.oval(8, 5, 1.9f, 3, shade(dk, .7f), 4.6f, .5f); s.circ(4.8f, 5, .6f, lt, 7.4f, .3f); }
      if (L.hat == HAT_HELMET) { s.circ(4.9f, 5, 4.5f, rgb(id == LK_HEAVY ? 0x4a463c : 0x20262a), 5, 3, .45f); s.oval(8.2f, 5, 1.4f, 3, rgb(0x5ab0c0), 5.4f, .8f, 1); s.rect(2.4f, 4.4f, 3.4f, 1.2f, rgb(0x3a4246), 8, .3f); }
      if (L.hat == HAT_HOOD) { s.oval(4.2f, 5, 4.2f, 4.6f, L.coat, 5, 2.6f, .05f); s.oval(8, 5, 1.5f, 2.4f, shade(L.skin, .75f), 4, .5f); }
      if (L.hat == HAT_BUN) { s.circ(1.9f, 5, 1.9f, L.hair, 5, 2, .3f); s.line({3, 3}, {6, 4}, .6f, shade(L.hair, 1.4f), 7, .5f); }
      if (L.hat == HAT_LONG) { s.oval(2.9f, 5, 2.9f, 4.7f, shade(L.hair, .85f), 4.4f, 1.6f, .4f); s.line({1.2f, 3}, {5.5f, 3.4f}, .7f, shade(L.hair, 1.35f), 7, .6f); }
      if (L.hat == HAT_BRIM) { s.circ(5, 5, 4.9f, rgb(0x141418), 4.4f, .5f, .2f); s.oval(4.8f, 5, 3, 2.7f, rgb(0x1e1e24), 6, 2, .2f); s.oval(4.8f, 5, 1.8f, .8f, rgb(0x101014), 7, -.6f); }
      if (L.glasses) { s.rect(8, 2.7f, .9f, 1.9f, rgb(0x0a0a0c), 6, 0, 0, 1); s.rect(8, 5.4f, .9f, 1.9f, rgb(0x0a0a0c), 6, 0, 0, 1); }
      s.ink(.5f); P[PT_HEAD] = blit(s); }
    { float w = 8.6f * std::sqrt(b), h = 14.6f * b; Canvas s(w, h, id + 3);                      // shoulders
      s.oval(w / 2 - .2f, h / 2, w * .46f, h * .49f, L.coat, 3, 2.6f, .12f);
      s.oval(w * .5f, 2.4f, w * .33f, 2.4f, lt, 4, 1.4f, .12f); s.oval(w * .5f, h - 2.4f, w * .33f, 2.4f, lt, 4, 1.4f, .12f);
      s.oval(w * .76f, h / 2, w * .2f, h * .16f, L.shirt, 5, .6f);                               // collar / shirt front
      s.line({w * .5f, h * .36f}, {w * .92f, h * .43f}, .8f, dk, 5.6f); s.line({w * .5f, h * .64f}, {w * .92f, h * .57f}, .8f, dk, 5.6f);
      if (id <= LK_ZERO_FORMAL || L.hat == HAT_BALD) s.line({w * .7f, h / 2}, {w * .97f, h / 2}, .9f, rgb(0x5a1418), 6);
      if (L.vest) { s.rect(w * .2f, h * .22f, w * .6f, h * .56f, shade(rgb(0x3a3e3c), id == LK_HEAVY ? 1.3f : 1), 6, 1, 1.4f); for (int i = 0; i < 3; i++) s.rect(w * .62f, h * (.28f + i * .16f), w * .16f, h * .11f, rgb(0x23282a), 7, .4f); }
      s.noise(.1f, .15f); s.ink(.5f); P[PT_TORSO] = blit(s); }
    { Canvas s(12, 9.4f * b, id + 5); float h = s.H(); s.rect(0, 0, 12, h, L.coat, 3, 2.4f, 3, .1f); s.rect(4, h * .4f, 8, h * .2f, L.shirt, 4, .6f, 1); if (L.vest) s.rect(5, h * .1f, 7, h * .8f, rgb(0x343a3a), 4.6f, 1, 1.4f); s.rect(0, h * .08f, 1.6f, h * .84f, rgb(0x1a1412), 4.4f, .4f); s.noise(.1f, .15f); s.ink(.5f); P[PT_BELLY] = blit(s); }
    auto limb = [&](float l, float t, Color c, uint32_t sd) { Canvas s(l, t, sd); s.rect(0, 0, l, t, c, 2.6f, t * .42f, t * .45f, .1f); s.line({l * .3f, t * .3f}, {l * .7f, t * .36f}, .5f, shade(c, 1.25f), 3.4f); s.ink(.55f); return blit(s); };
    P[PT_UARM] = limb(8, 4 * b, L.coat, id + 7);
    { Canvas s(8, 3.4f * b, id + 9); float t = s.H(); s.rect(0, 0, 8, t, L.coat, 2.6f, t * .42f, t * .45f, .1f); s.rect(6.2f, .3f, 1.8f, t - .6f, L.shirt, 2.8f, .6f, .6f); s.ink(.55f); P[PT_FARM] = blit(s); }
    { Canvas s(3.2f, 3, id); s.oval(1.6f, 1.5f, 1.6f, 1.45f, id == LK_TAC || id == LK_HEAVY || id == LK_ELITE || id == LK_JUNO ? rgb(0x1a1a1c) : L.skin, 2, 1.2f); s.ink(.7f); P[PT_HAND] = blit(s); }
    P[PT_THIGH] = limb(9.4f, 4.6f * b, L.pants, id + 11); P[PT_SHIN] = limb(9, 3.8f * b, shade(L.pants, .92f), id + 13);
    { Canvas s(6, 3, id); s.rect(0, 0, 6, 3, rgb(0x120f0e), 2, 1, 1.4f, .7f); s.line({3.4f, .9f}, {5, 1}, .5f, rgb(0x4a4440), 3, .9f); P[PT_SHOE] = blit(s); }
    { Canvas s(9, 7, id + 15); s.rect(0, 0, 9, 7, dk, 2, 1, 1.4f, .1f); s.rect(0, 3.2f, 9, .7f, shade(dk, .6f), 1.4f, 0); s.ink(.6f); P[PT_TAIL] = blit(s); }
}
// noir bust, single key light from the left
void paintPortrait(int id) {
    const Look& L = LOOKS[id]; Canvas s(24, 24, id + 77); Rng r{uint32_t(id * 7919 + 13)};
    auto lit = [&](Color c, float x) { float k = 1.18f - sat((x - 8.5f) / 4.f) * .72f; return shade(c, k); };
    auto fill = [&](auto in, Color c) { for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) { float x = (i + .5f) / TX, y = (j + .5f) / TX; if (in(x, y)) { float d = ((i + j) & 1) * .5f; s.px(i, j, lit(c, x + d), 1); } } };
    auto ell = [](float x, float y, float cx, float cy, float rx, float ry) { x = (x - cx) / rx; y = (y - cy) / ry; return x * x + y * y < 1; };
    for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) s.px(i, j, blend(rgb(0x2a1a20), rgb(0x0e0d12), sat(i / 40.f + ((i ^ j) & 1) * .06f)), 0);
    float jaw = 4.1f + r.f() * .9f, bw = 9.5f * L.build;
    if (L.hat == HAT_LONG) fill([&](float x, float y) { return ell(x, y, 12, 11, 6.6f, 9.5f); }, shade(L.hair, .8f));
    if (L.hat == HAT_BUN) fill([&](float x, float y) { return ell(x, y, 12, 2.6f, 2.6f, 2.4f); }, L.hair);
    fill([&](float x, float y) { return ell(x, y, 12, 25, bw, 8.2f); }, L.coat);
    fill([&](float x, float y) { return y > 17 && std::fabs(x - 12) < (y - 16.4f) * .55f; }, L.shirt);
    fill([&](float x, float y) { return y > 13 && y < 18.6f && std::fabs(x - 12) < 2.2f; }, shade(L.skin, .7f));
    fill([&](float x, float y) { return ell(x, y, 12, 8.5f, 4.9f, 5) || ell(x, y, 12, 11, jaw, 5.4f); }, L.skin);
    if (L.hat != HAT_BALD && L.hat != HAT_HELMET && L.hat != HAT_HOOD) fill([&](float x, float y) { return ell(x, y, 12, 6.4f, 5.5f, 4.5f) && y < 6.6f - std::sin(x * .8f + id) * .7f; }, L.hair);
    if (L.hat == HAT_HELMET) { fill([&](float x, float y) { return ell(x, y, 12, 7, 6.2f, 6) && y < 8; }, rgb(0x2a3236)); fill([&](float x, float y) { return y > 7 && y < 10 && std::fabs(x - 12) < 5; }, rgb(0x5ab0c0)); }
    if (L.hat == HAT_HOOD) fill([&](float x, float y) { return ell(x, y, 12, 9.5f, 7, 8.4f) && !ell(x, y, 12, 10.5f, 4.4f, 5.8f); }, L.coat);
    if (L.hat == HAT_CAP) { fill([&](float x, float y) { return ell(x, y, 12, 6, 5.6f, 4.4f) && y < 6; }, shade(L.coat, .8f)); fill([&](float x, float y) { return y > 5.4f && y < 6.8f && std::fabs(x - 11) < 6; }, shade(L.coat, .5f)); }
    if (L.hat == HAT_BRIM) { fill([&](float x, float y) { return ell(x, y, 12, 4.4f, 4.9f, 3.8f) && y < 5; }, rgb(0x2a2a32)); fill([&](float x, float y) { return ell(x, y, 12, 5.4f, 8.5f, 1.3f); }, rgb(0x1c1c22)); }
    fill([&](float x, float y) { return ell(x, y, 7.1f, 10.4f, .9f, 1.6f) || ell(x, y, 16.9f, 10.4f, .9f, 1.6f); }, shade(L.skin, .8f));
    if (L.hat == HAT_BUN || L.hat == HAT_LONG) fill([&](float x, float y) { return ell(x, y, 12, 6.8f, 5.9f, 5.6f) && !ell(x, y, 12.6f, 10.8f, 4.5f, 5.4f); }, shade(L.hair, .92f));
    if (L.glasses) { for (float x : {9.7f, 14.3f}) { s.rect(x - 1.8f, 8.8f, 3.6f, 2.6f, rgb(0x17161a), 1, 0, .8f); s.rect(x - 1.2f, 9.4f, 2.4f, 1.4f, rgb(id == LK_MARTA ? 0x9ab0b8 : 0x3a4450), 1, 0, .4f); if (id == LK_MARTA) s.rect(x - .3f, 9.7f, .9f, .9f, rgb(0x1a1210), 1, 0); } s.rect(11.4f, 9.3f, 1.2f, .5f, rgb(0x17161a), 1, 0); } else if (L.hat != HAT_HELMET) for (float x : {9.9f, 14.1f}) { s.rect(x - 1, 9.6f, 2, .5f, rgb(0x120c0a), 1, 0); s.rect(x - .5f, 9.9f, 1, .8f, rgb(0x1a1210), 1, 0); s.rect(x - 1.4f, 8.2f, 2.8f, .6f, shade(L.hair, .7f), 1, 0); }
    s.rect(11.7f, 10, .6f, 2.4f, shade(L.skin, .62f), 1, 0); s.rect(10.2f, 13.6f, 3.6f, .6f, blend(shade(L.skin, .5f), rgb(0x7a2a2a), .4f), 1, 0); s.rect(10.8f, 14.8f, 2.4f, .5f, shade(L.skin, .72f), 1, 0); if (id == LK_MARTA || id == LK_ANVIL) for (float x : {9.3f, 14.1f}) s.rect(x - .4f, 12.4f, .5f, 1.9f, shade(L.skin, .7f), 1, 0);
    if (id == LK_DUMMY) return;
    art.portrait[id] = blit(s);
}
Spr paintWeapon(int w) {
    Color st = rgb(0x565c68), hi = rgb(0xa2acb8), wd = rgb(0x6a4226), bk = rgb(0x1a1b20); Canvas s(w == W_KNIFE || w == W_TKNIFE ? 9 : w <= W_MAGNUM ? 9.5f : w >= W_GRENADE && w != W_HAMMER ? 5 : w == W_PIPE ? 17 : w == W_SWORD ? 21 : w == W_HAMMER ? 18 : 23, w == W_HAMMER ? 8 : 5, w + 300);
    float H = s.H() / 2;
    auto bar = [&](float x, float L, float t, Color c, float z = 3, float gl = .7f) { s.rect(x, H - t / 2, L, t, c, z, .5f, .3f, gl); };
    switch (w) {
        case W_PISTOL: bar(0, 8, 2.1f, st); bar(.6f, 6.8f, .7f, hi, 4); break;
        case W_PISTOL45: bar(0, 9, 2.6f, rgb(0x8a8c90)); bar(.6f, 7.8f, .8f, rgb(0xc8ccd0), 4); bar(0, 2, 2.2f, wd, 3.4f); break;
        case W_REVOLVER: bar(3, 6.2f, 1.3f, hi); bar(1.6f, 3, 2.9f, st, 4); bar(0, 1.8f, 1.6f, wd); break;
        case W_MAGNUM: bar(3, 6.5f, 1.9f, rgb(0xb8a070)); bar(1.6f, 3.2f, 3.3f, rgb(0x8a7440), 4); bar(0, 1.8f, 1.8f, rgb(0xe8e0d0)); break;
        case W_SMG: bar(0, 4, 1.4f, bk); bar(3.6f, 9, 2.7f, st, 4); bar(12, 4, 1.2f, hi); s.rect(7, H, 2, 2.4f, bk, 2.4f, .4f); break;
        case W_SMG2: bar(1, 12, 3.2f, rgb(0x2a3a3a), 4); bar(13, 3.4f, 1.4f, st); bar(3, 8, 1, rgb(0x5a8a80), 5); break;
        case W_PUMP: bar(0, 7, 2.6f, wd, 4, .3f); bar(6, 15.5f, 1.7f, st); bar(12, 5, 2.7f, shade(wd, .8f), 4, .3f); break;
        case W_DOUBLE: bar(0, 7, 2.8f, rgb(0x7a4a28), 4, .4f); s.rect(6.6f, H - 1.7f, 11, 1.6f, hi, 3, .5f); s.rect(6.6f, H + .1f, 11, 1.6f, hi, 3, .5f); break;
        case W_AUTOSG: bar(0, 6, 2.2f, bk); bar(5, 10, 3.4f, st, 4); bar(15, 6.4f, 1.8f, hi); s.circ(9.4f, H, 2.3f, bk, 4.4f, .7f); break;
        case W_RIFLE: bar(0, 6, 2, bk); bar(5.4f, 9.6f, 2.7f, st, 4); bar(15, 7, 1.2f, hi); bar(7, 5, .9f, rgb(0x9aa2aa), 5); s.rect(9, H, 2.2f, 2.4f, bk, 2.4f, .4f); break;
        case W_BATTLE: bar(0, 7, 2.5f, wd, 4, .3f); bar(6.6f, 9, 2.9f, st, 4); bar(15.4f, 7.2f, 1.4f, hi); bar(12, 4, 2.3f, wd, 4.4f, .3f); break;
        case W_MARKSMAN: bar(0, 7, 2.3f, bk); bar(6, 9, 2.4f, rgb(0x4a4a3a), 4); bar(14.6f, 8.4f, 1.1f, hi); bar(6.6f, 6, 1.7f, rgb(0x101216), 6, 1); break;
        case W_KNIFE: bar(0, 3.2f, 1.5f, bk); bar(3, 6, 1.4f, rgb(0xc8d0d8), 3, 1); break;
        case W_TKNIFE: bar(0, 2.8f, 1, rgb(0x6a1c20)); bar(2.6f, 5, 1.2f, rgb(0xc8d0d8), 3, 1); break;
        case W_PIPE: bar(0, 17, 1.8f, rgb(0x6a7078)); bar(14.6f, 2.4f, 2.6f, rgb(0x5a5450), 4); break;
        case W_SWORD: bar(0, 4.4f, 1.5f, rgb(0x5a1418), 3, .2f); bar(4.2f, .9f, 3.2f, rgb(0xb8903a), 4); bar(5, 16, 1.2f, rgb(0xd4dce4), 3, 1); break;
        case W_HAMMER: bar(0, 14, 1.6f, wd, 3, .2f); s.rect(12.6f, .3f, 4.6f, 7.4f, rgb(0x5c6066), 5, 1, .5f, .6f); break;
        case W_GRENADE: s.circ(2.5f, 2.5f, 2.1f, rgb(0x3e4e34), 3, 1.6f); s.rect(2, .1f, 1.2f, 1.6f, hi, 4, .2f); break;
        case W_FLASH: s.rect(.6f, 1, 3.8f, 3, rgb(0xb8bcc0), 3, .8f, .8f); s.rect(1.6f, 1, .7f, 3, rgb(0x3a6ac0), 4, 0); break;
        case W_BOTTLE: s.rect(0, 1, 3.4f, 3, rgb(0x2f7a4a), 3, 1, 1, 1); s.rect(3.2f, 1.9f, 1.7f, 1.2f, rgb(0x4a9a68), 3, .3f, 0, 1); break;
        default: break;
    }
    s.ink(.55f); return blit(s);
}

// side-on profiles for menus and the HUD, muzzle to the right, 44 x 18
Spr paintIcon(int w) {
    Canvas s(44, 18, w + 500); const Color K = rgb(0x4a505c), H = rgb(0x8c96a4), B = rgb(0x23252c), W = rgb(0x8a5630), D = rgb(0x5e3820), S = rgb(0xc8d2dc), G = rgb(0xb8903a);
    auto r = [&](float x, float y, float ww, float h, Color c, float rad = .6f) { s.rect(x, y, ww, h, c, 3, .6f, rad, .6f); };
    auto shine = [&](float x, float y, float ww) { s.rect(x, y, ww, .8f, WHITE, 3, 0); }; (void)shine;
    auto grip = [&](float x, float y, float len_, Color c) { for (float i = 0; i < len_; i += .5f) s.rect(x - i * .28f, y + i, 4, .6f, i < .6f ? shade(c, 1.2f) : c, 3, .4f); };
    auto guard = [&](float x, float y) { s.line({x, y}, {x + 1, y + 3}, .8f, B, 3); s.line({x + 1, y + 3}, {x + 5, y + 3}, .8f, B, 3); s.line({x + 5, y + 3}, {x + 5.4f, y}, .8f, B, 3); };
    switch (w) {
        case W_PISTOL: r(12, 4, 20, 4, K); r(12, 4, 20, 1.2f, H); grip(14, 8, 8, B); guard(18, 8); for (int i = 0; i < 4; i++) r(13 + i * 1.4f, 5.4f, .6f, 2, B, 0); r(31, 5, 1.6f, 1.6f, B); break;
        case W_PISTOL45: r(10, 3.6f, 24, 4.6f, rgb(0xb0b6be)); r(10, 3.6f, 24, 1.2f, rgb(0xe2e6ea)); r(16, 8, 14, 1.4f, K); grip(12, 8, 8.6f, W); guard(16.6f, 8.6f); r(8.6f, 3, 2, 2.6f, K); break;
        case W_REVOLVER: r(18, 4, 18, 2.6f, H); r(18, 6.4f, 12, 1.2f, K); r(13, 4, 7.4f, 5.6f, K, 1.6f); for (int i = 0; i < 3; i++) r(14 + i * 2, 5, .8f, 3.6f, B, 0); grip(11, 8, 7.6f, W); guard(15, 9); r(35, 3, 1, 1.4f, B); r(10.6f, 3, 2, 2, B); break;
        case W_MAGNUM: r(18, 3.4f, 23, 4, rgb(0xc8b078)); r(18, 7.2f, 20, 1.6f, rgb(0x8a7440)); r(12, 3.4f, 8, 7, rgb(0xa88c50), 2); for (int i = 0; i < 3; i++) r(13.2f + i * 2.2f, 4.8f, .9f, 4.4f, rgb(0x5a4a24), 0); grip(10, 9, 8, rgb(0xe8e0d0)); guard(14, 10); r(39.6f, 2.2f, 1.2f, 1.6f, B); break;
        case W_SMG: r(8, 5, 22, 5, K); r(8, 5, 22, 1.2f, H); r(30, 6.2f, 8, 2, H); r(1, 6, 7, 1.4f, B); r(1, 6, 1.4f, 6, B); grip(12, 10, 6.6f, B); r(20, 10, 3.6f, 8, B); guard(14.6f, 10); break;
        case W_SMG2: r(6, 4, 27, 6.6f, rgb(0x2e4444), 1.4f); r(8, 2.6f, 20, 1.8f, rgb(0x6a9a90)); r(33, 6, 6, 2.2f, K); r(1, 5, 5, 6, rgb(0x263838), 1); grip(20, 10, 7, rgb(0x263838)); r(9, 10, 5, 2.6f, B); break;
        case W_PUMP: r(17, 5, 26, 1.8f, H); r(17, 7.4f, 21, 1.6f, K); r(24, 6.8f, 9, 3.2f, W, 1); r(11, 5, 8, 4.4f, K); for (float i = 0; i < 11; i += .5f) s.rect(11 - i, 5.4f + i * .3f, .6f, 3.2f + i * .16f, i < 9.6f ? W : B, 3, .3f); guard(12.4f, 9.2f); break;
        case W_DOUBLE: r(16, 4.6f, 23, 2, H); r(16, 6.8f, 23, 1.8f, K); r(18, 8.4f, 9, 2, W, 1); r(11, 4.6f, 6, 4.8f, rgb(0xb09a68)); for (float i = 0; i < 10.4f; i += .5f) s.rect(11 - i, 5 + i * .36f, .6f, 3.6f + i * .14f, i < 9 ? W : D, 3, .3f); guard(12, 9.2f); break;
        case W_AUTOSG: r(10, 4.4f, 18, 5.4f, K); r(28, 5, 14, 2.2f, H); r(26, 7.4f, 10, 2.6f, B, 1); r(1, 5, 9, 3.6f, B, 1); grip(13, 9.8f, 6.6f, B); s.circ(21, 13, 4.2f, B, 3, 1); s.circ(21, 13, 1.4f, K, 4, .4f); break;
        case W_RIFLE: r(10, 4.8f, 15, 4.6f, K); r(10, 4.8f, 15, 1.1f, H); r(25, 5.2f, 10, 3.4f, B, .8f); r(35, 6, 8, 1.4f, H); r(40, 4, 1, 2.4f, B); r(1, 5, 9, 4.8f, B, 1); grip(13, 9.4f, 6.4f, B); for (float i = 0; i < 7; i += .5f) s.rect(19 + i * .28f, 9.4f + i, 3.4f, .6f, K, 3, .3f); r(13, 3, 9, 1.4f, B); break;
        case W_BATTLE: r(11, 5, 15, 4.6f, K); r(26, 5.4f, 11, 3.6f, W, 1); r(37, 6.2f, 7, 1.6f, H); r(41.4f, 4.2f, 1, 2.4f, B); for (float i = 0; i < 10; i += .5f) s.rect(11 - i, 5.2f + i * .22f, .6f, 4 + i * .14f, W, 3, .3f); grip(14, 9.4f, 6, W); r(20, 9.4f, 4.4f, 6, K); break;
        case W_MARKSMAN: r(11, 6.4f, 14, 3.8f, rgb(0x55553f)); r(25, 7, 19, 1.4f, H); r(24, 8, 9, 2, rgb(0x55553f), .8f); r(12, 2.4f, 13, 2.8f, B, 1.2f); r(24, 1.8f, 3, 4, B, .6f); r(14, 5, 1.4f, 1.6f, K); r(21, 5, 1.4f, 1.6f, K); for (float i = 0; i < 10; i += .5f) s.rect(11 - i, 6.6f + i * .14f, .6f, 3.6f + i * .22f, rgb(0x55553f), 3, .3f); grip(14, 10, 5.6f, B); r(19, 10, 3.6f, 3.4f, B); break;
        case W_KNIFE: r(9, 7.6f, 9, 3, B, 1); r(17.6f, 6.6f, 1.4f, 5, G); s.line({19, 8.4f}, {32, 8.4f}, 2.2f, S, 3); s.line({19, 9.6f}, {30, 9.4f}, 1.6f, H, 3); break;
        case W_TKNIFE: for (int i = 0; i < 3; i++) { float y = 4 + i * 4.4f, x = 10 + i * 3; r(x, y, 6, 1.8f, rgb(0x7a2024), .8f); s.line({x + 6, y + .9f}, {x + 19, y + .9f}, 1.8f, S, 3); } break;
        case W_PIPE: s.line({4, 14}, {38, 5}, 2.6f, rgb(0x7c848e), 3); s.line({5, 13}, {37, 4.6f}, .8f, S, 3.4f); s.line({36, 7}, {41, 4.6f}, 4.4f, rgb(0x6a5c50), 3); s.line({3, 14.4f}, {10, 12.4f}, 3, B, 3); break;
        case W_SWORD: s.line({2, 14.6f}, {12, 11.6f}, 2.4f, rgb(0x7a2024), 3); s.line({11, 9}, {13.6f, 14}, 1.8f, G, 3); s.line({13, 11.4f}, {42, 3}, 2, S, 3); s.line({13, 12}, {40, 4}, .8f, H, 3); break;
        case W_HAMMER: s.line({3, 15}, {33, 6.4f}, 2.2f, W, 3); s.line({30, 1.6f}, {35, 13}, 7, rgb(0x6c727c), 3); s.line({28.6f, 2.4f}, {33.4f, 13}, 1.4f, H, 3.4f); break;
        case W_GRENADE: s.circ(22, 11, 5.8f, rgb(0x4e6040), 3, 2); for (int i = -1; i <= 1; i++) { s.rect(17, 10.6f + i * 3, 10, .6f, rgb(0x2c3824), 3, 0); s.rect(21.6f + i * 3, 6, .6f, 10, rgb(0x2c3824), 3, 0); } r(20.4f, 2.6f, 3.4f, 3.4f, K); s.line({23, 3}, {28, 7}, 1, H, 3); s.circ(18.6f, 3.6f, 1.6f, G, 3, 0); s.circ(18.6f, 3.6f, .8f, B, 3, 0); break;
        case W_FLASH: r(18, 5, 8, 11.6f, rgb(0xc4c8cc), 1); r(18, 8, 8, 2, rgb(0x3a6ac0), 0); r(20, 2.4f, 4, 3, K); s.line({23, 3}, {28, 7}, 1, H, 3); break;
        case W_BOTTLE: r(10, 5, 16, 7, rgb(0x2f7a4a), 2); r(26, 6.6f, 9, 3.6f, rgb(0x3a8a58), 1); r(34, 6.2f, 2, 4.2f, rgb(0x7a2024)); r(13, 5.6f, 9, 5.8f, rgb(0xd8cca8), .4f); break;
        default: r(16, 5, 12, 8, rgb(0xc89878), 2.6f); for (int i = 0; i < 4; i++) r(17 + i * 2.7f, 3.6f, 2.2f, 4.4f, rgb(0xd8a888), 1); break;
    }
    s.ink(.4f); return blit(s);
}

// 5x7 column font, ASCII 32..126
const uint8_t FONT[95][5] = {
    {0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,8,0x64,0x62},{0x36,0x49,0x56,0x20,0x50},{0,0,7,0,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x2A,0x1C,0x7F,0x1C,0x2A},{8,8,0x3E,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2},
    {0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1E},{0,0x36,0x36,0,0},{0,0x56,0x36,0,0},{8,0x14,0x22,0x41,0},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},
    {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0xC,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7F,1,1},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43},{0,0x7F,0x41,0x41,0},{2,4,8,0x10,0x20},{0,0x41,0x41,0x7F,0},{4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},
    {0,1,2,4,0},{0x20,0x54,0x54,0x54,0x78},{0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7F},{0x38,0x54,0x54,0x54,0x18},{8,0x7E,9,1,2},{0x18,0xA4,0xA4,0x9C,0x78},{0x7F,8,4,4,0x78},{0,0x44,0x7D,0x40,0},{0x20,0x40,0x40,0x3D,0},{0x7F,0x10,0x28,0x44,0},{0,0x41,0x7F,0x40,0},{0x7C,4,0x18,4,0x78},{0x7C,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},
    {0xFC,0x18,0x24,0x24,0x18},{0x18,0x24,0x24,0x18,0xFC},{0x7C,8,4,4,8},{0x48,0x54,0x54,0x54,0x20},{4,0x3F,0x44,0x40,0x20},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},{0x4C,0x90,0x90,0x90,0x7C},{0x44,0x64,0x54,0x4C,0x44},{0,8,0x36,0x41,0},{0,0,0x7F,0,0},{0,0x41,0x36,8,0},{2,1,2,4,2}};
}  // namespace

void Art::build(bool upload) {
    cx = cy = 2; rowH = 0;
    if (upload) { A.assign(size_t(AS) * AS, Color{0, 0, 0, 0}); N.assign(size_t(AS) * AS, Color{127, 127, 0, 0}); } else { A.clear(); N.clear(); }
    for (int f = 1; f < F_MAT_COUNT; f++) floor[f] = paintFloor(Floor(f));
    for (int t = 0; t < WT_COUNT; t++) wall[t] = paintWall(WallTex(t));
    for (int t = 0; t < P_COUNT; t++) { prop[t] = paintProp(PropType(t)); propB[t] = paintRoof(PropType(t)); }
    for (int l = 0; l < LK_COUNT; l++) { paintLook(l); paintPortrait(l); }
    for (int w = 1; w < W_COUNT; w++) weapon[w] = paintWeapon(w), icon[w] = paintIcon(w); icon[0] = paintIcon(0);
    for (int g = 0; g < 95; g++) { Canvas s(3, 4, g); for (int i = 0; i < 5; i++) for (int j = 0; j < 8; j++) if (FONT[g][i] >> j & 1) s.px(i, j, WHITE, 1); glyph[g] = blit(s); }
    { Canvas s(4, 4); s.rect(0, 0, 4, 4, WHITE, 1, 0); white = blit(s, true); }
    for (int i = 0; i < 6; i++) { Canvas s(22, 22, i + 900); Color c = rgb(0x5a0c10); s.circ(11, 11, 3 + i * .6f, c, 1, .6f, .95f); for (int k = 0; k < 16 + i * 3; k++) { float a = s.r.f() * 6.28f, d = 3 + s.r.f() * s.r.f() * 8; V2 p{11 + std::cos(a) * d, 11 + std::sin(a) * d}; s.line({11, 11}, mix({11, 11}, p, .75f), .9f, c, 1, .9f); s.circ(p.x, p.y, .5f + s.r.f() * 1.2f, shade(c, .8f + s.r.f() * .4f), 1.2f, .5f, .95f); } blood[i] = blit(s); }
    { Canvas s(4, 4); s.circ(2, 2, 1.7f, rgb(0x6a645c), 1, .8f); s.circ(2, 2, .9f, rgb(0x08080a), 0, 0); hole = blit(s); }
    { Canvas s(44, 44, 5); for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) { float d = std::hypot(i - 44.f, j - 44.f) / 44 + (fbm(i / 11.f, j / 11.f, 8, 4) - .5f) * .7f; if (d < .95f) s.px(i, j, Color{8, 7, 7, uint8_t(sat((.95f - d) * 2) * 225)}, .5f, .05f); } scorch = blit(s); }
    { Canvas s(3, 1.5f); s.rect(0, 0, 3, 1.5f, rgb(0xd8a848), 2, .5f, .3f, 1); casing = blit(s); }
    for (int i = 0; i < 3; i++) { Canvas s(4, 4, i + 5); V2 a{.3f, .4f + i}, b{3.6f, 1.2f}, c{1.4f + i * .6f, 3.6f}; for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { V2 p{(x + .5f) / 2, (y + .5f) / 2}; float e1 = cross(b - a, p - a), e2 = cross(c - b, p - b), e3 = cross(a - c, p - c); if (e1 > 0 && e2 > 0 && e3 > 0) s.px(x, y, Color{180, 220, 230, 200}, 3 + e1 * .1f, 1); } shard[i] = blit(s); }
    { Canvas s(32, 32); for (int j = 0; j < 64; j++) for (int i = 0; i < 64; i++) { float d = std::hypot(i - 31.5f, j - 31.5f) / 32; if (d < 1) s.px(i, j, Color{255, 255, 255, uint8_t(255 * std::pow(1 - d, 2.f))}, 0); } glow = blit(s); }
    { Canvas s(32, 32, 9); for (int j = 0; j < 64; j++) for (int i = 0; i < 64; i++) { float d = std::hypot(i - 31.5f, j - 31.5f) / 32 + (fbm(i / 8.f, j / 8.f, 8, 14) - .5f) * .8f; if (d < 1) s.px(i, j, Color{255, 255, 255, uint8_t(230 * sat((1 - d) * 1.3f))}, 1); } smoke = blit(s); }
    { Canvas s(9, 11); s.rect(0, 0, 9, 11, rgb(0xd8c89c), 3, .5f, .5f); for (int i = 0; i < 5; i++) s.rect(1.5f, 2 + i * 1.6f, 6 - i % 3, .6f, rgb(0x5a4a38), 3, 0); s.circ(6.4f, 9, 1.3f, rgb(0xb02020), 4, .6f, .6f); s.ink(.6f); folio = blit(s); }
    { Canvas s(11, 9); s.rect(0, 0, 11, 9, rgb(0xd8d4cc), 4, 1, 1.5f); s.rect(4.5f, 1.8f, 2, 5.4f, rgb(0xc02a28), 4.6f, 0); s.rect(2.8f, 3.5f, 5.4f, 2, rgb(0xc02a28), 4.6f, 0); s.ink(.5f); medkit = blit(s); }
    { Canvas s(10, 7); s.rect(0, 0, 10, 7, rgb(0x4a5638), 4, .8f, .5f); for (int i = 0; i < 4; i++) s.rect(1.4f + i * 1.9f, 1.4f, 1.2f, 4, rgb(0xd8a848), 5, .3f, 0, .9f); s.ink(.5f); ammo = blit(s); }
    { Canvas s(16, 4); s.rect(0, 0, 16, 4, rgb(0x7a5234), 4, .8f, .4f, .4f); s.grain(.3f); s.circ(13.6f, 2, 1.1f, rgb(0xd0a850), 5, .8f, 1); s.ink(.55f); doorTop = blit(s); }
    if (upload) {
        Image a{A.data(), AS, AS, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8}, n{N.data(), AS, AS, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        albedo = LoadTextureFromImage(a); normal = LoadTextureFromImage(n);
        { Image f = GenImageColor(95 * 6, 8, BLANK); for (int g = 0; g < 95; g++) for (int i = 0; i < 5; i++) for (int j = 0; j < 8; j++) if (FONT[g][i] >> j & 1) ImageDrawPixel(&f, g * 6 + i, j, WHITE); font = LoadTextureFromImage(f); UnloadImage(f); }      // UI text: point-sampled
        SetTextureFilter(albedo, TEXTURE_FILTER_BILINEAR); SetTextureFilter(normal, TEXTURE_FILTER_BILINEAR);
        TraceLog(LOG_INFO, "ART: atlas filled to row %d of %d", cy + rowH, AS);
    }
    vector<Color>().swap(A); vector<Color>().swap(N);
}
void Art::unload() { UnloadTexture(albedo); UnloadTexture(normal); UnloadTexture(font); }
