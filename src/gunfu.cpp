// gunfu.cpp - disarms, human shields and the contextual finisher choreographer.
// A finisher is a table of phases. Each phase names a pose for both fighters, a spacing, and an event on its last frame, so new
// choreography is data. Which one plays depends on weapon, surroundings, facing, victim condition, and what was used recently.
#include "world.hpp"
#include "audio.hpp"
#include "progression.hpp"

bool World::tryGrab(Char& c) {
    if (c.holding) { releaseHeld(c, true); return true; }
    if (!c.up() || c.atkT > 0) return false;
    Char* t = meleeTarget(c, 24, 1.2f); if (!t || t->ragOn) return false;
    const bool me = c.isPlayer(); float cost = 18; if (me && !cheats.infStamina && !cheats.unlTakedowns) { if (c.stam < cost) { text(c.p + V2{0, -14}, "WINDED", C_DIM); return false; } c.stam -= cost; }
    V2 d = norm(t->p - c.p); bool behind = dot(dirOf(t->face), d) > .35f; bool armed = t->g().w != W_FISTS && t->disarmed <= 0;
    c.face = angOf(d);
    if (armed && !behind && t->type != CT_DUMMY) {                         // disarm: twist the weapon out of the hand
        WId w = t->g().w; int mag = t->g().mag; t->reloadT = 0; t->atkT = 0;
        bool take = isSidearm(w) ? c.gun[0].w == W_FISTS || c.gun[0].mag + c.gun[0].reserve == 0 : isGun(w) ? c.gun[1].w == W_FISTS || c.gun[1].mag + c.gun[1].reserve == 0 : c.gun[2].w == W_FISTS;
        if (take && me && !weaponsLocked) { t->gun[t->cur] = Gun{}; t->cur = 2; giveWeapon(c, w, std::max(mag, 1), 0, false); } else dropWeapon(*t, perp(d) * 90.f);
        t->disarmed = t->boss ? 1.6f : 99; t->stagger = 1.1f; t->bal.hit(d * 40.f); c.atk = AK_ELBOW; c.atkDur = c.atkT = .26f; c.atkHit = true; audio.at(S_SNAP, c.p); audio.at(S_METAL, c.p, .6f); addShake(.2f); if (!cheats.noHitstop) hitstop = .05f; stats.disarms++; focus = std::min(focusMax, focus + 8); text(t->p + V2{0, -16}, "DISARMED", C_AMBER); return true;
    }
    bool can = t->type != CT_HEAVY && !t->boss && t->type != CT_DUMMY && (behind || t->stagger > 0 || t->disarmed > 0 || t->hp < t->maxHp * .5f || t->flash > 0 || (me && cheats.unlTakedowns));
    if (!can) { c.atk = AK_HOOK; c.atkDur = c.atkT = .3f; c.atkHit = true; t->bal.hit(d * 30.f); t->stagger = std::max(t->stagger, .35f); audio.at(S_PUNCH, c.p, .5f); return false; }
    c.holding = t; t->heldBy = &c; t->reloadT = t->atkT = 0; setState(*t, CS_HELD); t->stT = 0; if (isLong(c.g().w) && c.gun[0].w != W_FISTS) switchTo(c, 0); audio.at(S_GRUNT, t->p, .7f); return true;
}
void World::releaseHeld(Char& c, bool shove) {
    Char* t = c.holding; if (!t) return; c.holding = nullptr; t->heldBy = nullptr;
    if (!t->alive()) return;
    setState(*t, CS_STAND); t->stagger = .7f; V2 f = dirOf(c.face);
    if (shove) { knockdown(*t, f * 230.f, false); t->hurtT = 0; c.atk = AK_KICK; c.atkDur = c.atkT = .36f; c.atkHit = true; audio.at(S_KICK, c.p); addShake(.2f); }
}

// ------------------------------------------------------------------ choreography
enum PP { P0, PP_COLLAR, PP_HEADSHOT, PP_LOWSHOT, PP_CHIN, PP_BUTTUP, PP_BUTTHIT, PP_SNAPA, PP_SNAPB, PP_COCK, PP_THRUST, PP_CUT, PP_HIGH, PP_SMASH, PP_KICKOUT, PP_TOSSA, PP_TOSSB, PP_STOMPA, PP_STOMPB, PP_PULL, PP_SLAM, PP_ELBOWA, PP_ELBOWB, PP_DOWNAIM, PP_WIND, PP_FOLLOW };
enum VP { V0, VP_GUT, VP_KNEEL, VP_BACK, VP_HELD, VP_TOES, VP_FWD, VP_SIDE, VP_DOWN };
enum EV { E0, E_SHOT, E_HIT, E_STAB, E_SNAP, E_WALL, E_TABLE, E_GLASS, E_PIT, E_METAL, E_BOTTLE, E_KSHOT, E_KHIT, E_KSTAB, E_KSNAP, E_KBLAST, E_KTHROW, E_KWALL, E_KTABLE, E_KPIT, E_KMETAL };
struct FPhase { float dur; PP p; VP v; float d; bool faceAway; EV ev; };
enum Need { N_NONE, N_BEHIND, N_WALL, N_TABLE, N_GLASS, N_PIT, N_CAR, N_BOTTLE, N_DOWN };
struct FinDef { const char* name; int classes; Need need; int score; vector<FPhase> ph; };      // classes: bitmask of WClass
#define C(x) (1 << (x))
static const int GUNS1 = C(WC_PISTOL) | C(WC_REVOLVER) | C(WC_SMG), LONGS = C(WC_SHOTGUN) | C(WC_RIFLE), ANY = 0xffff, HANDS = C(WC_FISTS) | C(WC_THROW) | GUNS1;
static const vector<FinDef> FINS = {
    {"Double tap", GUNS1, N_NONE, 3, {{.15f, PP_COLLAR, V0, 12, false, E0}, {.12f, PP_LOWSHOT, VP_GUT, 11, false, E_SHOT}, {.2f, PP_HEADSHOT, VP_BACK, 13, false, E0}, {.08f, PP_HEADSHOT, VP_BACK, 13, false, E_KSHOT}, {.16f, PP_HEADSHOT, V0, 13, false, E0}}},
    {"Knee and crown", GUNS1, N_NONE, 3, {{.14f, PP_LOWSHOT, V0, 14, false, E_SHOT}, {.24f, PP_COLLAR, VP_KNEEL, 11, false, E0}, {.16f, PP_DOWNAIM, VP_KNEEL, 12, false, E_KSHOT}, {.18f, PP_DOWNAIM, V0, 12, false, E0}}},
    {"Under the chin", GUNS1 | LONGS, N_NONE, 2, {{.18f, PP_COLLAR, VP_HELD, 10, false, E0}, {.2f, PP_CHIN, VP_TOES, 9, false, E_KBLAST}, {.2f, PP_CHIN, V0, 10, false, E0}}},
    {"Summary judgment", LONGS, N_NONE, 3, {{.16f, PP_BUTTUP, V0, 14, false, E0}, {.12f, PP_BUTTHIT, VP_BACK, 12, false, E_HIT}, {.2f, PP_HEADSHOT, VP_GUT, 18, false, E_KBLAST}, {.2f, PP_HEADSHOT, V0, 18, false, E0}}},
    {"Quiet word", ANY, N_BEHIND, 6, {{.2f, PP_SNAPA, VP_HELD, 7, true, E0}, {.22f, PP_SNAPA, VP_HELD, 7, true, E0}, {.1f, PP_SNAPB, VP_SIDE, 7, true, E_KSNAP}, {.2f, PP_SNAPB, V0, 8, true, E0}}},
    {"Closed file", C(WC_BLADE), N_NONE, 3, {{.12f, PP_WIND, V0, 14, false, E0}, {.1f, PP_CUT, VP_SIDE, 13, false, E_STAB}, {.16f, PP_WIND, VP_GUT, 12, false, E0}, {.1f, PP_CUT, VP_BACK, 12, false, E_KSTAB}, {.2f, PP_FOLLOW, V0, 14, false, E0}}},
    {"In triplicate", C(WC_BLADE), N_NONE, 3, {{.12f, PP_COCK, VP_HELD, 12, false, E0}, {.08f, PP_THRUST, VP_GUT, 11, false, E_STAB}, {.1f, PP_COCK, VP_GUT, 11, false, E0}, {.08f, PP_THRUST, VP_GUT, 11, false, E_STAB}, {.12f, PP_COCK, VP_GUT, 11, false, E0}, {.08f, PP_THRUST, VP_TOES, 10, false, E_KSTAB}, {.2f, PP_FOLLOW, V0, 13, false, E0}}},
    {"Going, going", C(WC_BLUNT), N_NONE, 3, {{.24f, PP_WIND, V0, 17, false, E0}, {.1f, PP_FOLLOW, VP_SIDE, 16, false, E_KHIT}, {.24f, PP_FOLLOW, V0, 16, false, E0}}},
    {"Gone", C(WC_BLUNT), N_NONE, 3, {{.14f, PP_KICKOUT, V0, 15, false, E_HIT}, {.26f, PP_HIGH, VP_KNEEL, 15, false, E0}, {.1f, PP_SMASH, VP_FWD, 15, false, E_KHIT}, {.24f, PP_SMASH, V0, 15, false, E0}}},
    {"Over the hip", HANDS, N_NONE, 2, {{.16f, PP_COLLAR, VP_HELD, 9, false, E0}, {.2f, PP_TOSSA, VP_TOES, 6, false, E0}, {.16f, PP_TOSSB, VP_FWD, 12, false, E_KTHROW}, {.2f, PP_TOSSB, V0, 13, false, E0}}},
    {"Both elbows", HANDS, N_NONE, 2, {{.12f, PP_ELBOWA, V0, 11, false, E0}, {.09f, PP_ELBOWB, VP_SIDE, 10, false, E_HIT}, {.14f, PP_ELBOWA, VP_GUT, 10, false, E0}, {.09f, PP_ELBOWB, VP_BACK, 10, false, E_KHIT}, {.2f, PP_FOLLOW, V0, 12, false, E0}}},
    {"Load-bearing wall", ANY, N_WALL, 7, {{.16f, PP_COLLAR, VP_HELD, 9, true, E0}, {.13f, PP_SLAM, VP_FWD, 9, true, E_WALL}, {.18f, PP_PULL, VP_BACK, 9, true, E0}, {.12f, PP_SLAM, VP_FWD, 9, true, E_KWALL}, {.22f, PP_SLAM, V0, 10, true, E0}}},
    {"Table service", ANY, N_TABLE, 7, {{.18f, PP_PULL, VP_HELD, 9, true, E0}, {.14f, PP_SLAM, VP_DOWN, 9, true, E_KTABLE}, {.24f, PP_SLAM, V0, 10, true, E0}}},
    {"Air rights", ANY, N_GLASS, 8, {{.18f, PP_COLLAR, VP_HELD, 9, true, E0}, {.16f, PP_PULL, VP_BACK, 9, true, E0}, {.14f, PP_KICKOUT, VP_FWD, 14, true, E_GLASS}, {.2f, PP_KICKOUT, V0, 14, true, E0}}},
    {"Long drop", ANY, N_PIT, 9, {{.14f, PP_COLLAR, VP_HELD, 10, false, E0}, {.18f, PP_WIND, VP_BACK, 14, false, E0}, {.14f, PP_KICKOUT, VP_GUT, 16, false, E_KPIT}, {.24f, PP_KICKOUT, V0, 16, false, E0}}},
    {"Panel beating", ANY, N_CAR, 7, {{.16f, PP_COLLAR, VP_HELD, 9, true, E0}, {.13f, PP_SLAM, VP_DOWN, 9, true, E_METAL}, {.16f, PP_PULL, VP_BACK, 9, true, E0}, {.12f, PP_SLAM, VP_DOWN, 9, true, E_KMETAL}, {.24f, PP_SLAM, V0, 10, true, E0}}},
    {"House red", ANY, N_BOTTLE, 7, {{.2f, PP_HIGH, VP_HELD, 13, false, E0}, {.1f, PP_SMASH, VP_FWD, 12, false, E_BOTTLE}, {.18f, PP_COCK, VP_GUT, 11, false, E0}, {.1f, PP_THRUST, VP_BACK, 11, false, E_KSTAB}, {.2f, PP_FOLLOW, V0, 12, false, E0}}},
    {"Paid in full", GUNS1 | LONGS, N_DOWN, 5, {{.2f, PP_DOWNAIM, V0, 13, false, E0}, {.08f, PP_DOWNAIM, V0, 13, false, E_KSHOT}, {.2f, PP_DOWNAIM, V0, 13, false, E0}}},
    {"Final notice", ANY, N_DOWN, 4, {{.2f, PP_STOMPA, V0, 9, false, E0}, {.1f, PP_STOMPB, V0, 8, false, E_KHIT}, {.2f, PP_STOMPB, V0, 9, false, E0}}},
    {"Staple", C(WC_BLADE) | C(WC_BLUNT), N_DOWN, 5, {{.22f, PP_HIGH, V0, 12, false, E0}, {.1f, PP_SMASH, V0, 12, false, E_KSTAB}, {.22f, PP_SMASH, V0, 12, false, E0}}},
};
#undef C
int finisherCount() { return int(FINS.size()); }
const char* finisherName(int i) { return FINS[i].name; }

static Pose posePP(PP id, WClass wc, WId w) {
    Pose p; poseGait(p, 0, 0, {0, 0}, 0); poseHold(p, wc, w, 1); p.foot[0] = {3, -3, 0}; p.foot[1] = {-3, 3.4f, 0};
    auto chest = [&](float x, float z = 20, float hx = 0) { p.chest = {x, 0, z}; p.head = {x + 1.4f + hx, 0, z + 5.4f}; };
    switch (id) {
        case PP_COLLAR: p.hand[0] = {10, -1, 20}; p.twist = .3f; p.hand[1] = {4, 5, 17}; chest(1.6f); break;
        case PP_HEADSHOT: p.hand[1] = {12.6f, .6f, 24}; p.hand[0] = {11.6f, -1, 23.4f}; p.twist = .1f; break;
        case PP_LOWSHOT: p.hand[1] = {9, 2, 14}; p.hand[0] = {10, -3, 20}; chest(2); p.twist = -.1f; break;
        case PP_CHIN: p.hand[1] = {8, 1, 21}; p.hand[0] = {9, -3, 20}; p.wang = 0; chest(3.4f); break;
        case PP_BUTTUP: p.hand[1] = {1, 6, 21}; p.hand[0] = {4, 1, 21}; p.wang = 1.4f; p.twist = .7f; break;
        case PP_BUTTHIT: p.hand[1] = {11, 0, 22}; p.hand[0] = {8, -4, 21}; p.wang = 2.4f; p.twist = -.6f; chest(4); break;
        case PP_SNAPA: p.hand[0] = {7, 3, 25}; p.hand[1] = {6, -2.4f, 24}; chest(2); break;
        case PP_SNAPB: p.hand[0] = {5, 7, 25}; p.hand[1] = {7, -6, 23}; p.twist = -.8f; chest(1); break;
        case PP_COCK: p.hand[0] = {9, -2, 20}; p.hand[1] = {-3, 5, 17}; p.wang = 0; p.twist = .5f; chest(1); break;
        case PP_THRUST: p.hand[0] = {9, -3, 20}; p.hand[1] = {11, 1, 17}; p.wang = 0; p.twist = -.5f; chest(4); p.foot[0] = {7, -3, 0}; break;
        case PP_CUT: p.hand[1] = {8, -8, 21}; p.wang = -1.2f; p.twist = -.8f; chest(3); break;
        case PP_WIND: p.hand[1] = {-3, 8, 21}; p.hand[0] = {1, 5, 20}; p.wang = 2.2f; p.twist = 1; chest(-1); break;
        case PP_FOLLOW: p.hand[1] = {6, -8, 19}; p.hand[0] = {3, -7, 18}; p.wang = -1.7f; p.twist = -1; chest(2.4f); break;
        case PP_HIGH: p.hand[1] = {-1, 2, 31}; p.hand[0] = {-1, -2, 30}; p.wang = 0; chest(-1.6f, 20.6f); break;
        case PP_SMASH: p.hand[1] = {11, 1, 8}; p.hand[0] = {10, -1.4f, 9}; p.wang = 0; chest(6, 16, 2); p.foot[0] = {6, -3, 0}; break;
        case PP_KICKOUT: p.foot[1] = {17, 1, 14}; p.pelvis = {2, 0, 13}; chest(-4.4f, 19.4f, -1); p.hand[0] = {2, -6, 21}; p.twist = -.4f; break;
        case PP_TOSSA: p.hand[0] = {5, -5, 19}; p.hand[1] = {6, 4, 20}; p.twist = 1.3f; chest(3, 16); p.pelvis = {0, 0, 10}; break;
        case PP_TOSSB: p.hand[0] = {9, 5, 9}; p.hand[1] = {11, 2, 10}; p.twist = -1.2f; chest(6, 15, 2); break;
        case PP_STOMPA: p.foot[1] = {6, 2, 13}; chest(-1); p.hand[0].y = -7; p.hand[1].y = 7; break;
        case PP_STOMPB: p.foot[1] = {9, 1, 1}; chest(3, 18); p.pelvis = {2, 0, 12}; p.hand[0].y = -8; p.hand[1].y = 8; break;
        case PP_PULL: p.hand[0] = {5, -2, 21}; p.hand[1] = {5, 3, 20}; chest(-2.4f); break;
        case PP_SLAM: p.hand[0] = {12, -2, 18}; p.hand[1] = {12, 2, 18}; chest(5, 18.6f, 1); p.foot[0] = {7, -3, 0}; break;
        case PP_ELBOWA: p.hand[1] = {-1, 7, 22}; p.hand[0] = {8, -3, 20}; p.twist = .8f; break;
        case PP_ELBOWB: p.hand[1] = {5, -4, 23}; p.hand[0] = {6, -6, 19}; p.twist = -1; chest(4.4f); break;
        case PP_DOWNAIM: p.hand[1] = {10, .6f, 13}; p.hand[0] = {9, -1.4f, 13.4f}; chest(1.6f, 19.6f, 1); p.twist = 0; break;
        default: break;
    }
    return p;
}
static Pose poseVP(VP id) {
    Pose p; poseGait(p, 0, 0, {0, 0}, 0); p.hand[0] = {6, -5, 18}; p.hand[1] = {6, 5, 18};
    switch (id) {
        case VP_GUT: p.chest = {5.4f, 0, 16}; p.head = {10, 0, 19}; p.hand[0] = {5, -1, 13}; p.hand[1] = {5, 1.4f, 13}; p.pelvis = {-2, 0, 12}; break;
        case VP_KNEEL: p.pelvis = {0, 0, 7}; p.chest = {1.4f, 0, 14}; p.head = {3, 0, 19}; p.foot[0] = {-6, -3, 0}; p.foot[1] = {-6, 3, 0}; p.hand[0] = {5, -5, 9}; p.hand[1] = {5, 5, 9}; break;
        case VP_BACK: p.chest = {-3.4f, 0, 19}; p.head = {-7.4f, 0, 23}; p.hand[0] = {3, -9, 20}; p.hand[1] = {3, 9, 20}; p.foot[0] = {-5, -3, 0}; break;
        case VP_HELD: p.hand[0] = {6, -2, 21}; p.hand[1] = {6, 2, 21}; p.chest = {-1, 0, 20}; p.head = {-1.4f, 0, 25}; break;
        case VP_TOES: p.pelvis = {0, 0, 14.6f}; p.chest = {-1, 0, 21.6f}; p.head = {-3, 0, 27}; p.hand[0] = {4, -7, 17}; p.hand[1] = {4, 7, 17}; break;
        case VP_FWD: p.chest = {6, 0, 18}; p.head = {11, 0, 20.4f}; p.hand[0] = {9, -6, 18}; p.hand[1] = {9, 6, 18}; break;
        case VP_SIDE: p.chest = {0, 4, 19}; p.head = {0, 8, 23}; p.twist = .9f; p.hand[0] = {3, -3, 17}; p.hand[1] = {2, 11, 18}; break;
        case VP_DOWN: p.chest = {7, 0, 13}; p.head = {12, 0, 12.4f}; p.hand[0] = {10, -7, 11}; p.hand[1] = {10, 7, 11}; break;
        default: break;
    }
    return p;
}

bool World::tryFinisher(Char& c, bool force) {
    if (fin.id >= 0 || !c.up() || (!cheats.unlFinishers && !force && fin.cd > 0)) return false;
    Char* v = c.holding ? c.holding : meleeTarget(c, 30, 1.3f); if (!v || !v->alive() || v->isPlayer()) return false;
    V2 d = norm(v->pos() - c.p); bool behind = !v->ragOn && dot(dirOf(v->face), d) > .35f;
    bool weak = v->hp < v->maxHp * (v->boss ? .16f : v->type == CT_HEAVY ? .3f : .5f) || (!v->boss && v->type != CT_HEAVY && (v->stagger > 0 || v->ragOn || v->flash > 0 || v->heldBy || (behind && v->ai.aware < 1 && !v->ai.sees) || v->type == CT_DUMMY));
    if (!weak && !cheats.unlFinishers && !force) { text(v->pos() + V2{0, -16}, "NOT YET", C_DIM); return false; }
    if (v->ragOn && v->rag.speed() > 90) return false;
    // survey the surroundings
    V2 vp = v->pos(); V2 wallD{}, glassD{}, pitD{}; Prop *table = nullptr, *car = nullptr, *bottle = nullptr; float bt = 1e9f, bc = 1e9f; bool wall = false, gl = false, pit = false;
    if (!v->ragOn) {
        for (int i = 0; i < 12; i++) { V2 q = dirOf(i * PI / 6); RayHit h = physRay(phys, vp, vp + q * 26.f, CAT_WALL | CAT_GLASS); if (h.hit) { bool g = h.tag && h.tag->ptr; if (g && !gl) { gl = true; glassD = h.n * -1.f; } else if (!g && !wall) { wall = true; wallD = h.n * -1.f; } }
            Floor m = lvl.matAt(vp + q * 24.f); if ((m == F_PIT || m == F_WATER) && !pit && !lvl.isSolid(int((vp.x + q.x * 24) / TILE), int((vp.y + q.y * 24) / TILE)) && !physRay(phys, vp, vp + q * 24.f, CAT_WALL | CAT_GLASS | CAT_PROP).hit) { pit = true; pitD = q; } }
        for (auto& u : props) if (!u->dead) { Prop& p = *u; float L = dist(p.p, vp); int f = p.def().flags; float R = std::max(p.def().w, p.def().h) * .5f; if (p.type == P_BOTTLE && L < 34) bottle = &p; else if (f & PF_CAR && L < R + 14) { if (L < bc) { bc = L; car = &p; } } else if ((f & PF_LOW) && !(f & (PF_DYN | PF_EXPLODE)) && p.def().z >= 7 && p.def().z < 13 && L < R + 13 && L < bt) { bt = L; table = &p; } }
    }
    if (fin.envCd > 0 && !cheats.unlEnv) { wall = gl = pit = false; table = car = bottle = nullptr; }
    int cls = 1 << (c.disarmed > 0 ? WC_FISTS : c.wd().cls); bool ammo = !isGun(c.g().w) || c.g().mag > 0 || cheats.infMags; if (!ammo) cls = 1 << WC_FISTS;
    int best = -1; float bs = -1e9f;
    for (int i = 0; i < int(FINS.size()); i++) {
        const FinDef& f = FINS[i]; if (!(f.classes & cls)) continue; bool ok = false;
        switch (f.need) { case N_NONE: ok = !v->ragOn; break; case N_BEHIND: ok = !v->ragOn && (behind || v->heldBy); break; case N_WALL: ok = wall; break; case N_TABLE: ok = table; break; case N_GLASS: ok = gl; break; case N_PIT: ok = pit; break; case N_CAR: ok = car; break; case N_BOTTLE: ok = bottle; break; case N_DOWN: ok = v->ragOn; break; }
        if (!ok) continue; float s = f.score + rng.r(0, 3); for (size_t k = 0; k < fin.recent.size(); k++) if (fin.recent[k] == i) s -= 9.f - k * 1.5f; if (v->build > 1.25f && (f.need == N_GLASS || f.need == N_BEHIND || f.need == N_PIT)) s -= 20; if (s > bs) { bs = s; best = i; }
    }
    if (best < 0) return false;
    const FinDef& f = FINS[best]; fin.recent.insert(fin.recent.begin(), best); if (fin.recent.size() > 5) fin.recent.pop_back();
    if (c.holding) { c.holding = nullptr; v->heldBy = nullptr; }
    fin.id = best; fin.t = 0; fin.phase = 0; fin.v = v; fin.fired = false; fin.origin = vp; fin.ang = angOf(d); fin.prop = nullptr; bool away = f.ph[0].faceAway;
    if (f.need == N_WALL) fin.ang = angOf(wallD); if (f.need == N_GLASS) fin.ang = angOf(glassD); if (f.need == N_PIT) fin.ang = angOf(pitD); if (f.need == N_TABLE) { fin.prop = table; fin.ang = angOf(table->p - vp); } if (f.need == N_CAR) { fin.prop = car; fin.ang = angOf(car->p - vp); } if (f.need == N_BOTTLE) fin.prop = bottle;
    (void)away; if (f.need >= N_WALL && f.need <= N_BOTTLE) fin.envCd = 5; if (!cheats.infStamina && !cheats.unlFinishers) c.stam = std::max(0.f, c.stam - 12);
    setState(c, CS_SCRIPT); c.useScript = true; c.reloadT = c.atkT = 0; if (!v->ragOn) { setState(*v, CS_SCRIPT); v->useScript = true; v->reloadT = v->atkT = 0; }
    killcam = f.need >= N_WALL ? .3f : 0; killcamP = vp; stats.finishers++; return true;
}
void World::updateFinisher(float dt) {
    fin.cd = std::max(0.f, fin.cd - dt); fin.envCd = std::max(0.f, fin.envCd - dt); if (fin.id < 0) return;
    Char& c = *pl; Char* v = fin.v; const FinDef& f = FINS[fin.id];
    auto end = [&]() { fin.id = -1; fin.v = nullptr; fin.cd = .5f; c.useScript = false; if (c.st == CS_SCRIPT) setState(c, CS_STAND); if (v && v->alive() && v->st == CS_SCRIPT) { v->useScript = false; setState(*v, CS_STAND); v->stagger = .6f; } };
    if (!c.alive() || !v) { end(); return; }
    const FPhase& ph = f.ph[fin.phase]; fin.t += dt; float fa = fin.ang; V2 dir = dirOf(fa), base = v->ragOn ? v->pos() : fin.origin;
    if (f.need != N_GLASS && f.need != N_PIT && !v->ragOn && ph.faceAway) { RayHit h = physRay(phys, base, base + dir * 16.f, CAT_WALL | CAT_LOW | CAT_PROP); if (h.hit) base = h.p - dir * (f.need == N_WALL ? 8.f : 7.f); }
    // the player steps to the mark; the victim is held at the origin
    V2 want = base - dir * (ph.d + 3.5f); RayHit bl = physRay(phys, base, want, CAT_WALL); if (bl.hit) want = bl.p + bl.n * 5.6f;
    float k = damp(26, dt); V2 np = mix(c.p, want, k); c.v = (np - c.p) / std::max(dt, .001f); c.p = np; b2Body_SetTransform(c.body, toB(np), b2MakeRot(0)); c.v = {}; c.face = angMix(c.face, fa, k);
    WClass wc = c.wd().cls; if (f.need == N_BOTTLE) wc = WC_BLADE; c.scriptPose = posePP(ph.p, wc, f.need == N_BOTTLE ? W_KNIFE : c.g().w); c.aim = 1;
    if (v->st == CS_SCRIPT) { v->p = mix(v->p, base, k); b2Body_SetTransform(v->body, toB(v->p), b2MakeRot(0)); b2Body_SetLinearVelocity(v->body, {0, 0}); v->v = {}; v->face = angMix(v->face, ph.faceAway ? fa : fa + PI, k); v->scriptPose = poseVP(ph.v); }
    if (fin.t < ph.dur) return;
    // ---- event on the phase's last frame
    V2 hp = v->pos(); float big = std::max(v->maxHp, v->hp) * 3 + v->armor + 9999; Snd shot = Snd(int(S_SHOT0) + std::max(0, int(c.g().w) - 1));
    auto muzzle = [&]() { if (isGun(c.g().w)) { audio.at(c.ws().suppressed ? S_SUPP : shot, c.p, 1); if (!cheats.infMags && c.g().mag > 0) c.g().mag--; V2 m = c.muzzlePos(); light(m, 130, rgb(0xffc070), 1.9f, 20); particle(PK_FLASH, m, dir * 20.f, 18, 0, .06f, 10, rgb(0xffe0a0)); particle(PK_CASING, m, perp(dir) * 50.f, 18, 50, 3, 1, rgb(0xe0b050)); c.kickV = .9f; noise(c.p, c.ws().loud, 1, &c); } else audio.at(S_BLUNT, c.p); };
    auto slay = [&](V2 vel, DmgKind kd) { bool boss = v->boss; damage(*v, big * std::max(1.f, cheats.enemyHealth), norm(vel), kd, &c, 0); if (!v->alive() && v->ragOn) v->rag.impulse(v->pos(), vel); if (boss) killcam = 1.f; addShake(.4f); if (!cheats.noHitstop) hitstop = .06f; stats.score += 60; c.hp = std::min(c.maxHp, c.hp + 14); focus = std::min(focusMax, focus + 6); };        // finishing people is how you stay alive
    if (ph.ev != E0) { addShake(.18f); }
    switch (ph.ev) {
        case E_SHOT: muzzle(); blood(hp, dir, .6f); audio.at(S_FLESH, hp); break;
        case E_HIT: audio.at(S_PUNCH, hp); if (!cheats.noHitstop) hitstop = .03f; blood(hp, dir, .3f); break;
        case E_STAB: audio.at(S_STAB, hp); blood(hp, dir, .7f); break;
        case E_WALL: audio.at(S_BLUNT, hp); blood(hp + dir * 8.f, dir * -1.f, .5f); decal(DK_BLOOD, hp + dir * 7.f, 0, .35f); if (!cheats.noHitstop) hitstop = .04f; break;
        case E_METAL: case E_KMETAL: audio.at(S_METAL, hp, 1, .6f); if (fin.prop) fin.prop->shake = .3f; sparks(hp + dir * 8.f, dir * -1.f, 5); if (ph.ev == E_KMETAL) slay(dir * 50.f, DM_FINISH); break;
        case E_BOTTLE: audio.at(S_GLASS, hp); if (fin.prop && !fin.prop->dead) hitProp(*fin.prop, 99, hp, dir, &c); for (int i = 0; i < 14; i++) particle(PK_SHARD, hp, rng.dir() * rng.r(20, 100), 22, 40, 1.5f, 1, rgb(0x60b080)); blood(hp, dir, .4f); break;
        case E_GLASS: case E_KPIT: { audio.at(S_KICK, hp); v->useScript = false; if (ph.ev == E_GLASS) for (auto& g : glass) if (!g->broken && dist(mix(g->a, g->b, sat(dot(hp - g->a, g->b - g->a) / std::max(1.f, dot(g->b - g->a, g->b - g->a)))), hp) < 34) breakGlass(*g, hp + dir * 10.f, dir); setState(*v, CS_STAND); slay(dir * 330.f, DM_FINISH); if (v->ragOn) for (auto& b : v->rag.body) b2Body_SetLinearVelocity(b, toB(dir * 300.f)); break; }
        case E_KSHOT: muzzle(); blood(hp, dir, 1); audio.at(S_HEAD, hp); slay(dir * 90.f, DM_FINISH); break;
        case E_KBLAST: muzzle(); for (int i = 0; i < 2; i++) blood(hp, dir, 1); audio.at(S_HEAD, hp); slay(dir * 230.f, DM_FINISH); break;
        case E_KHIT: audio.at(S_BLUNT, hp); blood(hp, dir, .6f); slay(rot(dir, f.ph.size() == 3 ? -.7f : 0) * 220.f, DM_FINISH); break;
        case E_KSTAB: audio.at(S_STAB, hp); blood(hp, dir, 1); slay(dir * 60.f, DM_FINISH); break;
        case E_KSNAP: audio.at(S_SNAP, hp); slay(dir * 30.f, DM_FINISH); break;
        case E_KTHROW: audio.at(S_BODY, hp); slay(dir * 200.f, DM_FINISH); break;
        case E_KWALL: audio.at(S_SNAP, hp); audio.at(S_BLUNT, hp); blood(hp + dir * 8.f, dir * -1.f, 1); decal(DK_BLOOD, hp + dir * 8.f, 0, .6f); slay(dir * -20.f, DM_FINISH); break;
        case E_KTABLE: audio.at(S_WOOD, hp, 1, .7f); audio.at(S_BODY, hp); if (fin.prop && !fin.prop->dead) { if (fin.prop->def().flags & PF_BREAK) hitProp(*fin.prop, 999, hp, dir, &c); else fin.prop->shake = .3f; } blood(hp + dir * 6.f, dir, .5f); slay(dir * 90.f, DM_FINISH); break;
        default: break;
    }
    fin.t = 0; if (++fin.phase >= int(f.ph.size()) || (!v->alive() && ph.ev == E0)) end();
}
