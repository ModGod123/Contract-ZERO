// core.cpp - RNG, string formatting and keyboard/mouse polling (raylib -> Input)
#include "core.hpp"
#include <cstdarg>

Rng rng;
const char* fmt(const char* f, ...) {
    static char buf[16][512]; static int k = 0;
    char* b = buf[k = (k + 1) & 15];
    va_list a; va_start(a, f); vsnprintf(b, 512, f, a); va_end(a);
    return b;
}
const char* ACT_NAME[A_COUNT] = {"Move up", "Move down", "Move left", "Move right", "Sprint", "Roll / vault", "Crouch / cover / slide", "Lean left", "Lean right",
    "Fire", "Steady aim", "Reload", "Melee", "Grab / disarm", "Finisher", "Interact", "Throw", "Focus", "Sidearm", "Primary", "Melee weapon", "Throwable", "Tactical map", "Override fallback"};
const int ACT_DEFAULT[A_COUNT] = {KEY_W, KEY_S, KEY_A, KEY_D, KEY_LEFT_SHIFT, KEY_SPACE, KEY_LEFT_CONTROL, KEY_Z, KEY_X, 1000, 1001, KEY_R, KEY_F, KEY_G, KEY_V,
    KEY_E, KEY_T, KEY_Q, KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_TAB, KEY_F10};

static bool codeDown(int c) { return c >= 1000 ? IsMouseButtonDown(c - 1000) : IsKeyDown(c); }
static bool codeHit(int c) { return c >= 1000 ? IsMouseButtonPressed(c - 1000) : IsKeyPressed(c); }

void pollInput(Input& in, const int* bind, Rectangle view) {
    in = Input{};
    for (int i = 0; i < A_COUNT; i++) { in.down[i] = codeDown(bind[i]); in.hit[i] = codeHit(bind[i]); }
    V2 m = GetMousePosition();
    in.mouse = {clampf((m.x - view.x) * VW / view.width, 0, VW - 1), clampf((m.y - view.y) * VH / view.height, 0, VH - 1)};
    in.wheel = GetMouseWheelMove();
    in.click = IsMouseButtonPressed(0); in.hold = IsMouseButtonDown(0);
    auto rep = [](int k) { return IsKeyPressed(k) || IsKeyPressedRepeat(k); };
    in.up = rep(KEY_UP); in.dn = rep(KEY_DOWN); in.left = rep(KEY_LEFT); in.right = rep(KEY_RIGHT);
    in.ok = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER); in.back = IsKeyPressed(KEY_ESCAPE); in.tab = IsKeyPressed(KEY_TAB);
    in.pgup = rep(KEY_PAGE_UP); in.pgdn = rep(KEY_PAGE_DOWN); in.bksp = rep(KEY_BACKSPACE); in.skip = in.ok || IsKeyPressed(KEY_SPACE);
    in.cheatKey = IsKeyPressed(KEY_GRAVE) || in.hit[A_CHEAT];
    // The physical key left of "1" prints different glyphs per layout, so accept those characters too.
    for (int c; (c = GetCharPressed());) {
        if (c == '`' || c == '~' || c == 0xA7 || c == 0xB2 || c == 0xAC || c == 0x451) in.cheatKey = true;
        else if (c >= 32 && c < 127) in.typed += char(c);
    }
    for (int k; (k = GetKeyPressed());) in.rawKey = k;
    for (int b = 0; b < 5; b++) if (IsMouseButtonPressed(b)) in.rawKey = 1000 + b;
}
const char* codeName(int c) {
    if (c >= 1000) { static const char* n[] = {"LMB", "RMB", "MMB", "MB4", "MB5"}; return n[std::min(c - 1000, 4)]; }
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) return fmt("%c", c);
    if (c >= KEY_F1 && c <= KEY_F12) return fmt("F%d", c - KEY_F1 + 1);
    switch (c) {
        case KEY_SPACE: return "SPACE"; case KEY_LEFT_SHIFT: return "LSHIFT"; case KEY_LEFT_CONTROL: return "LCTRL"; case KEY_LEFT_ALT: return "LALT";
        case KEY_RIGHT_SHIFT: return "RSHIFT"; case KEY_RIGHT_CONTROL: return "RCTRL"; case KEY_RIGHT_ALT: return "RALT"; case KEY_TAB: return "TAB"; case KEY_ENTER: return "ENTER";
        case KEY_UP: return "UP"; case KEY_DOWN: return "DOWN"; case KEY_LEFT: return "LEFT"; case KEY_RIGHT: return "RIGHT"; case KEY_CAPS_LOCK: return "CAPS";
        case KEY_COMMA: return ","; case KEY_PERIOD: return "."; case KEY_SLASH: return "/"; case KEY_SEMICOLON: return ";"; case KEY_MINUS: return "-"; case KEY_EQUAL: return "=";
        case KEY_GRAVE: return "`"; case KEY_BACKSLASH: return "\\"; case KEY_INSERT: return "INS"; case KEY_DELETE: return "DEL"; case KEY_HOME: return "HOME"; case KEY_END: return "END";
    }
    return fmt("KEY%d", c);
}
