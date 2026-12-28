// main.cpp - entry point: window, main loop, command line.
//   ContractZero                      play
//   ContractZero --bot <suite>        headless tests: all quick menus save weapons gunfu ai cheats campaign campaign1 balance survival
//   ContractZero --demo <mission> <frames> <every> <dir> [god]   let the autopilot play in a window and write PNG frames
//   ContractZero --still <mission> <tx> <ty> <zoom> <file>       render one view of a map
//   ContractZero --music <track> <intensity> <boss> <file.wav>   render 24 s of the live synth
//   ContractZero --screen <n> <file>                             render one menu screen
#include "audio.hpp"
#include "game.hpp"
#include "render.hpp"
#include "test_bot.hpp"
#include "ui.hpp"
#include <chrono>
#include <cstring>

extern float simMs; void diagFrame(float dt);
static const int RES[7][2] = {{1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}, {960, 540}, {640, 360}}; static const int FPS[6] = {30, 60, 120, 144, 240, 0};

static void applyDisplay() {
    const Settings& s = profile.set; int mon = GetCurrentMonitor(); if (s.fullscreen != IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) ToggleBorderlessWindowed();
    if (!s.fullscreen) { int w = std::min(RES[s.resolution][0], GetMonitorWidth(mon)), h = std::min(RES[s.resolution][1], GetMonitorHeight(mon)); SetWindowSize(w, h); V2 m = GetMonitorPosition(mon); SetWindowPosition(int(m.x) + (GetMonitorWidth(mon) - w) / 2, std::max(int(m.y) + (GetMonitorHeight(mon) - h) / 2, int(m.y) + 24)); }
    if (s.vsync) SetWindowState(FLAG_VSYNC_HINT); else ClearWindowState(FLAG_VSYNC_HINT); SetTargetFPS(FPS[s.fpsLimit]);
}
static void renderFrame(const Input& in, float dt) {
    auto t0 = std::chrono::steady_clock::now(); bool play = game.screen == SC_PLAY || game.screen == SC_PAUSE || game.screen == SC_DEAD; bool sight = play && !game.menuWorld && !cheats.freeCam && world.pl->alive(); if (cheatMenu.open || game.screen == SC_PAUSE || game.mapPick) dt = 0;
    Camera2 cam = game.cam; if (play || game.screen == SC_CUTSCENE) cam.p += (world.shakeV * (profile.set.shake * cheats.shake) + world.camKick * (.6f * profile.set.shake * cheats.shake)) / cam.zoom; cam.p = {std::round(cam.p.x * cam.zoom) / cam.zoom, std::round(cam.p.y * cam.zoom) / cam.zoom};          // snap to whole pixels: no shimmer
    renderer.drawWorld(world, cam, dt, sight); renderer.compose(world, dt, sight, game.screen == SC_PLAY || game.screen == SC_PAUSE ? smooth(world.focusK) : 0, play ? game.lowHp * .8f + sat(.35f - world.pl->hurtT) * 1.2f : 0, game.screen == SC_DEAD || (play && !world.pl->alive()) ? sat(world.endT) : 0);
    SetTextureFilter(art.albedo, TEXTURE_FILTER_POINT); BeginTextureMode(renderer.final); game.drawUI(in); EndTextureMode(); SetTextureFilter(art.albedo, TEXTURE_FILTER_BILINEAR); /* UI art stays crisp */ renderer.cpuMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    BeginDrawing(); ClearBackground(BLACK); renderer.present(viewRect()); EndDrawing();
}
static void shot(const char* f) { Image i = LoadImageFromTexture(renderer.final.texture); ImageFlipVertical(&i); ImageFormat(&i, PIXELFORMAT_UNCOMPRESSED_R8G8B8); ImageResizeNN(&i, VW * 2, VH * 2); ExportImage(i, f); UnloadImage(i); }

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : ""; if (mode == "--music" && argc > 5) return renderMusic(atoi(argv[2]), float(atof(argv[3])), atoi(argv[4]), 24, argv[5]) ? 0 : 1; if (mode == "--bot") return runTests(argc > 2 ? argv[2] : "all") ? 1 : 0;
    bool dev = mode == "--demo" || mode == "--still" || mode == "--screen"; if (dev) saveDirOverride = "build/demo-saves"; int lr = loadProfile(); (void)lr;
    SetTraceLogLevel(dev ? LOG_WARNING : LOG_INFO); SetConfigFlags(FLAG_WINDOW_RESIZABLE | (profile.set.vsync && !dev ? FLAG_VSYNC_HINT : 0)); InitWindow(dev ? 640 : 1280, dev ? 360 : 720, "CONTRACT: ZERO"); if (!IsWindowReady()) return 2; SetExitKey(KEY_NULL); SetWindowMinSize(640, 360); HideCursor();
    art.build(true); if (!renderer.init()) { TraceLog(LOG_ERROR, "Renderer could not start. OpenGL 3.3 is required."); CloseWindow(); return 3; }
    if (!dev) { audio.init(); applyDisplay(); } game.init();
    if (mode == "--still" && argc > 6) { int m = atoi(argv[2]); game.startMission(m); game.cs.on = false; game.beginPlay(); world.radio.clear(); if (argc > 7) { cheats.freeCam = true; } else world.teleport(*world.pl, {float(atof(argv[3])) * TILE, float(atof(argv[4])) * TILE}); game.cam.zoom = float(atof(argv[5])); game.fade = 0; for (int i = 0; i < 40; i++) { game.cam.p = {float(atof(argv[3])) * TILE, float(atof(argv[4])) * TILE}; cheats.aiOff = true; world.playerInput = true; world.aimAt = world.pl->p + V2{60, 20}; world.update(1 / 60.f, {}); renderFrame({}, 1 / 60.f); } shot(argv[6]); CloseWindow(); return 0; }
    if (mode == "--screen" && argc > 3) { game.fade = 0; profile.unlocked = 6; profile.marks = 5400; profile.done = 31; int n = atoi(argv[2]); if (n >= 100) { game.startMission(0); game.cs.on = false; game.beginPlay(); cheatMenu.toggle(); if (n < 200) cheatMenu.locked = false, cheatMenu.tab = n - 100; } else if (n) game.go(Screen(n)); Input in; for (int i = 0; i < 80; i++) { in = {}; in.mouse = {600, 340}; game.update(1 / 60.f, in); game.fade = 0; renderFrame(in, 1 / 60.f); } shot(argv[3]); CloseWindow(); return 0; }
    if (mode == "--demo" && argc > 5) { int m = atoi(argv[2]), n = atoi(argv[3]), ev = atoi(argv[4]); profile.owned[W_SMG] = profile.owned[W_RIFLE] = true; profile.loadout[1] = m % 2 ? W_RIFLE : W_SMG; game.startMission(m); if (argc <= 7) { game.cs.on = false; game.beginPlay(); } cheats.god = argc > 6; Autopilot bot; float slow = 0; for (int i = 0; i < n; i++) { Input in; if (game.screen == SC_PLAY) { in = bot.think(world, 1 / 60.f); in.mouse = game.cam.toScreen(world.aimAt); in.mouse = {clampf(in.mouse.x, 0, VW), clampf(in.mouse.y, 0, VH)}; } else if (game.screen == SC_DEAD) game.loadCheckpoint(); float dt = 1 / 60.f; auto a = std::chrono::steady_clock::now(); Input u = in; game.update(dt, u); simMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - a).count(); if (i % ev == 0) { renderFrame(in, dt * ev); slow = std::max(slow, renderer.cpuMs); shot(fmt("%s/f%05d.png", argv[5], i / ev)); } } printf("worst frame cpu %.1f ms\n", slow); CloseWindow(); return 0; }
    Input in; float idleT = 0;
    while (!WindowShouldClose() && !game.quit) {
        float dt = clampf(GetFrameTime(), 1 / 1000.f, 1 / 15.f); diagFrame(GetFrameTime()); pollInput(in, profile.bind, viewRect());
        if (!IsWindowFocused() && !dev) { idleT += dt; if (game.screen == SC_PLAY && idleT > .3f && !cheatMenu.open) game.go(SC_PAUSE); } else idleT = 0;               // alt-tab pauses
        Input ui_ = in; auto a = std::chrono::steady_clock::now(); bool wasOpen = cheatMenu.open; game.update(dt, in); simMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - a).count(); audio.update(dt); if (wasOpen || cheatMenu.open) { V2 m = in.mouse; ui_ = {}; ui_.mouse = m; }
        if (IsKeyPressed(KEY_F11) || (IsKeyDown(KEY_LEFT_ALT) && IsKeyPressed(KEY_ENTER))) { profile.set.fullscreen = !profile.set.fullscreen; game.displayDirty = true; ui_.ok = false; } if (game.displayDirty) { game.displayDirty = false; applyDisplay(); }
        renderFrame(ui_, dt);
    }
    saveProfile(); audio.shutdown(); renderer.shutdown(); art.unload(); CloseWindow(); return 0;
}
