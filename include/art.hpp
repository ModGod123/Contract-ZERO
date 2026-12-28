// art.hpp - every sprite in the game is painted here at start-up into one atlas (albedo + normal/height/gloss).
#pragma once
#include "core.hpp"

struct Spr { float u0 = 0, v0 = 0, u1 = 0, v1 = 0, w = 0, h = 0; };   // w,h in world px

enum Floor : uint8_t { F_NONE, F_ASPHALT, F_SIDEWALK, F_WOOD, F_CHECKER, F_CARPET, F_CONCRETE, F_CLUB, F_GRASS, F_GRAVEL, F_OFFICE, F_BATH, F_GRATE, F_WATER, F_PIT,
    F_PARKING, F_CANVAS, F_MARBLE, F_PARQUET, F_DOCK, F_MAT_COUNT };
enum WallTex : uint8_t { WT_BRICK, WT_PAPER, WT_CONCRETE, WT_PANEL, WT_WOOD, WT_STONE, WT_COUNT };

enum PropType : uint8_t { P_TABLE, P_ROUND, P_CHAIR, P_STOOL, P_SOFA, P_DESK, P_TERMINAL, P_CRATE, P_BIGCRATE, P_BARREL, P_BOTTLE, P_LAMP, P_PLANT, P_SHELF, P_CAR, P_VAN,
    P_BAR, P_SPEAKER, P_DJ, P_BED, P_PIANO, P_POOL, P_STATUE, P_HEDGE, P_PILLAR, P_VEND, P_RACK, P_DUMP, P_BENCH, P_BIN, P_HYDRANT, P_EXTING, P_ALARM, P_BREAKER, P_ELEV, P_SAFE,
    P_WEIGHTS, P_POST, P_FOUNTAIN, P_FORK, P_PALLET, P_STREETLAMP, P_CLOCK, P_BENCHWORK, P_FILECAB, P_LEDGER, P_TURNSTILE, P_ARMCHAIR, P_COUNT };

enum PropFlag { PF_LOW = 1, PF_DYN = 2, PF_BREAK = 4, PF_EXPLODE = 8, PF_LIGHT = 16, PF_USE = 32, PF_ROUND = 64, PF_NOCOL = 128, PF_SMOKE = 256, PF_CAR = 512, PF_WOOD = 1024, PF_METAL = 2048 };
struct PropDef { const char* name; float w, h, z; int flags; float hp; Color side; };
extern const PropDef PROPS[P_COUNT];

// ---- character appearance ----
enum Hat : uint8_t { HAT_NONE, HAT_HELMET, HAT_CAP, HAT_HOOD, HAT_BUN, HAT_BALD, HAT_LONG, HAT_BRIM };
struct Look { const char* name; Color coat, shirt, pants, skin, hair; Hat hat; float build; bool coatTails, vest, glasses; };
enum LookId : uint8_t { LK_ZERO, LK_ZERO_GREY, LK_ZERO_WHITE, LK_ZERO_RED, LK_ZERO_WORK, LK_ZERO_FORMAL,       // player outfits
    LK_GUARD, LK_GUARD2, LK_THUG, LK_THUG2, LK_THUG3, LK_TAC, LK_ELITE, LK_ELITE2, LK_HEAVY, LK_CASS, LK_AUREL, LK_IVES, LK_HOLLOWAY, LK_ANVIL, LK_TELLER, LK_JUNO, LK_ASHE, LK_PROXY,
    LK_MARTA, LK_CIV1, LK_CIV2, LK_CIV3, LK_CIV4, LK_DUMMY, LK_COUNT };
extern const Look LOOKS[LK_COUNT];
enum Part { PT_HEAD, PT_TORSO, PT_BELLY, PT_UARM, PT_FARM, PT_HAND, PT_THIGH, PT_SHIN, PT_SHOE, PT_TAIL, PT_COUNT };

struct Art {
    Texture2D albedo{}, normal{}, font{};                  // shared layout
    Spr floor[F_MAT_COUNT], wall[WT_COUNT], prop[P_COUNT], propB[P_COUNT] /*second storey: car roofs*/, part[LK_COUNT][PT_COUNT], weapon[32], icon[32] /*side profile, for menus and HUD*/, glyph[96], portrait[LK_COUNT];
    Spr white, blood[6], hole, scorch, casing, shard[3], glow, smoke, puddle, folio, medkit, ammo, crosshair, doorTop, crack;
    void build(bool upload);                       // upload=false in headless runs: layout only
    void unload();
};
extern Art art;
