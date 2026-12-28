// missions.hpp - campaign data: story, objectives, cutscene shots.
#pragma once
#include "core.hpp"

enum ObjType : uint8_t { O_REACH, O_KILLGROUP, O_USE, O_SURVIVE, O_DESTROY, O_CHOICE };
struct Line { int who; const char* text; };                       // who = LookId of the speaker, -1 = narration
struct Objective {
    ObjType type; const char* text; int tag = 0; float x = 0, y = 0; float time = 0;   // tag: enemy group or prop objTag; time: survive duration
    vector<Line> onStart, onDone; int spawn = 0; float limit = 0; int unlock = 0;   // spawn: enemy group activated at start; limit: countdown; unlock: door key opened
};
struct Shot { float x0, y0, x1, y1, zoom0, zoom1, dur; int who; const char* text; float wx = -1, wy = -1; int npc = -1; float nx = 0, ny = 0, nface = 0; };   // tile coordinates
struct MissionDef {
    const char* title; const char* place; const char* brief; int pay; float par;
    vector<Shot> intro; vector<Objective> obj; vector<Shot> outro; const char* folio[2];
};
extern const vector<MissionDef> MISSIONS;            // 10 campaign missions, then safehouse, training, survival
extern const vector<Shot> OPENING, ENDING_SIGN, ENDING_BURN;
