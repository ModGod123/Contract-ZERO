// audio.hpp - runtime-synthesised effects, ambience and adaptive music. All calls are no-ops in headless runs.
#pragma once
#include "core.hpp"
enum Snd : uint8_t { S_SHOT0 /* + weapon id - 1, 12 guns */, S_SUPP = 12, S_DRY, S_MAGOUT, S_MAGIN, S_RACK, S_SHELL, S_CYL, S_SWISH, S_PUNCH, S_KICK, S_SLASH, S_STAB, S_BLUNT, S_BODY, S_STEPH, S_STEPS, S_STEPW, S_STEPM,
    S_GLASS, S_WOOD, S_METAL, S_RICO, S_FLESH, S_HEAD, S_EXPLODE, S_FLASH, S_DOOR, S_DOORKICK, S_ALARM, S_RADIO, S_PICKUP, S_FOLIO, S_HEAL, S_FOCUSIN, S_FOCUSOUT, S_UIMOVE, S_UIOK, S_UIBACK, S_GLITCH, S_ROLL,
    S_GRUNT, S_SHOUT, S_CASING, S_THROW, S_FIRE, S_STAMP, S_THUNDER, S_SPLASH, S_HEART, S_LIFT, S_BABBLE, S_SNAP, S_STING, S_COUNT };
struct Audio {
    float master = .8f, music = .7f, fx = .85f; V2 ear{}; float slow = 0;     // slow: 0..1 focus filter
    int track = -1, wantTrack = 0; float intensity = 0; bool boss = false; float rain = 0, crowd = 0, traffic = 0, wind = 0; bool sting = false;
    bool ready = false;
    void init(); void shutdown(); void update(float dt);
    void play(Snd s, float vol = 1, float pitch = 1, float pan = .5f);
    void at(Snd s, V2 p, float vol = 1, float pitch = 1);          // positional
};
extern Audio audio;
bool renderMusic(int track, float intensity, bool boss, float seconds, const char* path);      // offline render of the live synth, for checking levels
