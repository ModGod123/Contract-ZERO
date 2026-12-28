// ui.cpp - the widget toolkit declared in ui.hpp.
#include "ui.hpp"
#include "audio.hpp"

namespace ui {
bool headless = false; float clock = 0;
static Input in; static bool active = true; static string focus; static V2 lastMouse{}; static bool last = false;
struct W { Rectangle r; string l; }; static vector<W> cur, prev; static int seenFocus = 0;

float width(const string& s, float k) { return s.size() * 6 * k; }
void text(float x, float y, const string& s, Color c, float k) {
    if (headless || !c.a) return;
    x = std::floor(x); y = std::floor(y); const float AT = 2048;
    for (unsigned char ch : s) { if (ch > 32 && ch < 127) { const Spr& g = art.glyph[ch - 32]; DrawTexturePro(art.albedo, {g.u0 * AT, g.v0 * AT, 6, 8}, {x, y, 6 * k, 8 * k}, {0, 0}, 0, c); } x += 6 * k; }
}
void textC(float cx, float y, const string& s, Color c, float k) { text(cx - width(s, k) / 2, y, s, c, k); }
void textR(float rx, float y, const string& s, Color c, float k) { text(rx - width(s, k), y, s, c, k); }
void shadow(float x, float y, const string& s, Color c, float k) { text(x + k, y + k, s, {0, 0, 0, uint8_t(c.a * .75f)}, k); text(x, y, s, c, k); }
vector<string> wrap(const string& s, float w, float k) {
    vector<string> out; string ln, word; size_t mx = std::max<size_t>(4, size_t(w / (6 * k)));
    auto flush = [&]() { if (word.empty()) return; if (!ln.empty() && ln.size() + 1 + word.size() > mx) { out.push_back(ln); ln.clear(); } ln += (ln.empty() ? "" : " ") + word; word.clear(); };
    for (char c : s) { if (c == ' ') flush(); else if (c == '\n') { flush(); out.push_back(ln); ln.clear(); } else word += c; } flush(); if (!ln.empty()) out.push_back(ln); return out;
}
float para(float x, float y, float w, const string& s, Color c, float lh, int mc) { for (auto& l : wrap(s, w)) { if (mc <= 0) break; text(x, y, l.substr(0, size_t(mc)), c); mc -= int(l.size()) + 1; y += lh; } return y; }
void rect(float x, float y, float w, float h, Color c) { if (!headless) DrawRectangleRec({std::floor(x), std::floor(y), std::ceil(w), std::ceil(h)}, c); }
void frame(float x, float y, float w, float h, Color c) { rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y, 1, h, c); rect(x + w - 1, y, 1, h, c); }
void line(V2 a, V2 b, float t, Color c) { if (!headless) DrawLineEx(a, b, t, c); }
void sprite(const Spr& s, float cx, float cy, float k, float rot, Color t) { if (!headless && s.w > 0) DrawTexturePro(art.albedo, {s.u0 * 2048, s.v0 * 2048, (s.u1 - s.u0) * 2048, (s.v1 - s.v0) * 2048}, {cx, cy, s.w * k, s.h * k}, {s.w * k / 2, s.h * k / 2}, rot * RAD2DEG, t); }
void bar(float x, float y, float w, float h, float k, Color c, Color b) { rect(x, y, w, h, b); if (k > 0) rect(x, y, std::max(1.f, w * sat(k)), h, c); }

void begin(const Input& i, bool a) {
    in = a ? i : Input{}; if (!a) in.mouse = i.mouse; active = a; cur.clear();
    if (!active || prev.empty()) return;
    auto f = std::find_if(prev.begin(), prev.end(), [](auto& w) { return w.l == focus; }); if (f == prev.end()) { focus = prev[0].l; f = prev.begin(); }
    if (len(i.mouse - lastMouse) > .5f) for (auto& w : prev) if (CheckCollisionPointRec(i.mouse, w.r) && w.l != focus) { focus = w.l; audio.play(S_UIMOVE, .35f); }
    lastMouse = i.mouse;
    V2 d{float(i.right) - i.left, float(i.dn) - i.up}; if (d.x == 0 && d.y == 0) return;
    V2 c{f->r.x + f->r.width / 2, f->r.y + f->r.height / 2}; float best = 1e9f; const W* pick = nullptr;                // nearest widget in the pressed direction
    for (auto& w : prev) { if (w.l == focus) continue; V2 q = V2{w.r.x + w.r.width / 2, w.r.y + w.r.height / 2} - c; float along = dot(q, d), side = std::fabs(d.x != 0 ? q.y : q.x); if (along < 2) continue; if (d.x != 0 && side > 16) continue; float s = along + side * (d.x != 0 ? 3 : 1.6f); if (s < best) { best = s; pick = &w; } }
    if (!pick && d.y != 0) { float ex = d.y > 0 ? 1e9f : -1e9f; for (auto& w : prev) if (d.y > 0 ? w.r.y < ex : w.r.y > ex) { ex = w.r.y; pick = &w; } }                       // wrap around
    if (pick && pick->l != focus) { focus = pick->l; audio.play(S_UIMOVE, .4f); }
}
void end() { prev = cur; }
void resetFocus() { prev.clear(); cur.clear(); focus.clear(); }
void focusOn(const string& l) { focus = l; }
const string& focusLabel() { return focus; } int widgetCount() { return int(prev.size()); }
vector<string> labels() { vector<string> v; for (auto& w : prev) v.push_back(w.l); return v; }
bool focused() { return last; }

bool hot(Rectangle r, const string& l) {
    cur.push_back({r, l}); if (focus.empty() && active) focus = l; last = active && focus == l;
    bool go = last && (in.ok || (in.click && CheckCollisionPointRec(in.mouse, r))); if (go) { in.ok = in.click = false; audio.play(S_UIOK, .6f); } return go;
}
bool button(Rectangle r, const string& l, bool en, const string& right, int al) {
    bool go = hot(r, l); bool f = last; float y = r.y + r.height / 2 - 4; Color c = !en ? alpha(C_DIM, .55f) : f ? C_BONE : rgb(0xa89e94);
    if (f) { rect(r.x, r.y, r.width, r.height, Color{120, 22, 24, 110}); rect(r.x, r.y, 2, r.height, C_RED); }
    if (al == 1) textC(r.x + r.width / 2, y, l, c); else text(r.x + (f ? 9 : 6), y, l, c); if (!right.empty()) textR(r.x + r.width - 5, y, right, f ? C_AMBER : C_DIM);
    return go && en;
}
bool toggle(Rectangle r, const string& l, bool& v) {
    bool go = hot(r, l); bool f = last; if (f && (in.left || in.right)) { go = true; } if (go) v = !v; float y = r.y + r.height / 2 - 4;
    if (f) { rect(r.x, r.y, r.width, r.height, Color{120, 22, 24, 90}); rect(r.x, r.y, 2, r.height, C_RED); } text(r.x + 6, y, l, f ? C_BONE : rgb(0xa89e94)); float bx = r.x + r.width - 24; rect(bx, y, 18, 8, v ? rgb(0x7a1c1c) : rgb(0x26242a)); rect(bx + (v ? 10 : 0), y, 8, 8, v ? C_AMBER : C_DIM); return go;
}
bool slider(Rectangle r, const string& l, float& v, float lo, float hi, float st, const char* f, float mul) {
    hot(r, l); bool fo = last, ch = false; float y = r.y + r.height / 2 - 4, bw = 90, bx = r.x + r.width - bw - 44, o = v;
    if (fo) { if (in.left) v -= st; if (in.right) v += st; if (in.hold && in.mouse.x >= bx - 3 && in.mouse.x <= bx + bw + 3 && in.mouse.y >= r.y && in.mouse.y <= r.y + r.height) v = lo + std::round((in.mouse.x - bx) / bw * (hi - lo) / st) * st; v = clampf(v, lo, hi); ch = v != o; }
    if (fo) { rect(r.x, r.y, r.width, r.height, Color{120, 22, 24, 90}); rect(r.x, r.y, 2, r.height, C_RED); } text(r.x + 6, y, l, fo ? C_BONE : rgb(0xa89e94)); rect(bx, y + 3, bw, 2, C_LINE); rect(bx, y + 3, bw * (v - lo) / (hi - lo), 2, C_RED); rect(bx + bw * (v - lo) / (hi - lo) - 1, y, 3, 8, C_BONE);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#pragma GCC diagnostic ignored "-Wformat-security"
    textR(r.x + r.width - 5, y, fmt(f, v * mul), C_AMBER);
#pragma GCC diagnostic pop
    return ch;
}
bool cycle(Rectangle r, const string& l, int& v, const vector<string>& n) {
    bool go = hot(r, l); bool f = last; int o = v, N = int(n.size()); if (go) v = (v + 1) % N; if (f && in.right) v = (v + 1) % N; if (f && in.left) v = (v + N - 1) % N; float y = r.y + r.height / 2 - 4;
    if (f) { rect(r.x, r.y, r.width, r.height, Color{120, 22, 24, 90}); rect(r.x, r.y, 2, r.height, C_RED); } text(r.x + 6, y, l, f ? C_BONE : rgb(0xa89e94)); textR(r.x + r.width - 5, y, (f ? "< " : "") + n[size_t(std::clamp(v, 0, N - 1))] + (f ? " >" : ""), C_AMBER); return v != o;
}
}  // namespace ui
