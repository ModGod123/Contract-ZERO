// game.hpp - application state machine, camera and mission flow.
#pragma once
#include "world.hpp"
#include "progression.hpp"
#include "missions.hpp"

enum Screen : uint8_t { SC_MENU, SC_MISSIONS, SC_COLLECTION, SC_UPGRADES, SC_SETTINGS, SC_CREDITS, SC_TRAINSETUP, SC_SURVSETUP, SC_CUTSCENE, SC_PLAY, SC_PAUSE, SC_RESULTS, SC_DEAD, SC_CONFIRM };
struct Camera2 { V2 p{}, tgt{}; float zoom = 1.4f, zt = 1.4f, roll = 0; V2 toScreen(V2 w) const { return {(w.x - p.x) * zoom + VW / 2.f, (w.y - p.y) * zoom + VH / 2.f}; } V2 toWorld(V2 s) const { return {(s.x - VW / 2.f) / zoom + p.x, (s.y - VH / 2.f) / zoom + p.y}; } };

struct Cutscene { vector<Shot> shots; size_t i = 0; float t = 0; bool on = false; void (*done)() = nullptr; Char* npc = nullptr; bool boss = false; };

struct Checkpoint { bool valid = false; int mission = -1; size_t objI = 0; V2 pos{}; Gun guns[4], locked[4]; bool isLocked = false; int cur = 0; vector<int> dead; uint32_t folios = 0; Stats stats; int reinf = 2; };

struct Game {
    Checkpoint cp; size_t cpObj = 999; void saveCheckpoint(); void loadCheckpoint();
    Screen screen = SC_MENU, back = SC_MENU; bool quit = false; float fade = 1, fadeT = 0 /*target*/; float t = 0; Camera2 cam; Cutscene cs; int mission = 0; bool freeplay = false; int tab = 0; int selW = W_PISTOL; int selM = 0; float scroll = 0; int rebind = -1; bool mapOpen = false, mapPick = false; float mapK = 0;
    string confirmText; void (*confirmFn)() = nullptr; Screen confirmBack = SC_MENU; int resPay = 0, resGrade = 0; bool resSaved = false; string toast; float toastT = 0; float bossCardT = 0; string bossCard; int loadState = 0; bool menuWorld = false; int trainKind = 0, trainCount = 3; float hitMark = 0; int lastHits = 0; float lowHp = 0; bool displayDirty = false, switched = false; int newWave = 0, newScore = 0;
    void init(); void update(float dt, Input& in); void drawUI(const Input& in); void go(Screen s);
    void startMission(int m, bool free = false); void beginPlay(); void playCutscene(const vector<Shot>& s, void (*done)()); void updateCutscene(float dt, const Input& in); void updateCamera(float dt, const Input& in); void finishMission(); void confirm(const string& t, void (*fn)()); void menuScene(); void restart();
    void drawHUD(const Input& in); void drawMap(const Input& in); void drawDialogue(float dt);
    void note(const string& s) { toast = s; toastT = 3; }
};
extern Game game;
const char* gradeName(int g);
