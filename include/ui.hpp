// ui.hpp - immediate-mode widgets drawn at 640x360, navigable by mouse and keyboard. Works headless so the test bot can drive it.
#pragma once
#include "art.hpp"

namespace ui {
extern bool headless;                      // skip drawing, keep logic
extern float clock;                        // real time for menu animation
void  text(float x, float y, const string& s, Color c, float scale = 1);                    // 6x9 cell monospace
float width(const string& s, float scale = 1);
void  textC(float cx, float y, const string& s, Color c, float scale = 1);
void  textR(float rx, float y, const string& s, Color c, float scale = 1);
void  shadow(float x, float y, const string& s, Color c, float scale = 1);                  // with 1px drop shadow, for text over the world
vector<string> wrap(const string& s, float w, float scale = 1);
float para(float x, float y, float w, const string& s, Color c, float lh = 10, int maxChars = 1 << 20);     // returns y after the last line
void  rect(float x, float y, float w, float h, Color c);
void  frame(float x, float y, float w, float h, Color c);
void  line(V2 a, V2 b, float t, Color c);
void  sprite(const Spr& s, float cx, float cy, float scale, float rot, Color tint = WHITE);
void  bar(float x, float y, float w, float h, float k, Color c, Color back = Color{0, 0, 0, 150});

void  begin(const Input& in, bool active = true);     // start of a screen's widgets
void  end();
void  resetFocus();
bool  button(Rectangle r, const string& label, bool enabled = true, const string& right = "", int align = 0);
bool  toggle(Rectangle r, const string& label, bool& v);
bool  slider(Rectangle r, const string& label, float& v, float lo, float hi, float step, const char* f = "%.0f%%", float mul = 100);
bool  cycle(Rectangle r, const string& label, int& v, const vector<string>& names);
bool  hot(Rectangle r, const string& label);          // invisible clickable region; draw it yourself. true when activated
bool  focused();                                      // was the last widget focused?
const string& focusLabel(); int widgetCount(); vector<string> labels();
void  focusOn(const string& label);
}
