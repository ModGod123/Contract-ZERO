// test_bot.hpp - an autopilot that plays the game through the same Input struct as a person, and the test suites built on it.
#pragma once
#include "game.hpp"
struct Autopilot {
    vector<V2> path; size_t pi = 0; float repath = 0, stuck = 0, useCd = 0, fireT = 0, act = 0; V2 lastP{}; int stuckEvents = 0; bool fancy = true; V2 aim{}; float shoulder = 0;
    Input think(World& w, float dt);
};
int runTests(const string& suite);       // returns number of failures
