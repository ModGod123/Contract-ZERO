// physics.hpp - thin layer over Box2D 3.1: unit conversion, collision categories, shape tags.
#pragma once
#include "box2d/box2d.h"
#include "core.hpp"

enum : uint64_t { CAT_WALL = 1, CAT_PROP = 2, CAT_LOW = 4, CAT_CHAR = 8, CAT_LIMB = 16, CAT_GLASS = 32, CAT_DOOR = 64, CAT_LEDGE = 128, CAT_ITEM = 256 };
constexpr uint64_t SOLID = CAT_WALL | CAT_PROP | CAT_LOW | CAT_GLASS | CAT_DOOR;

enum TagKind { TAG_WALL, TAG_PROP, TAG_DOOR, TAG_CHAR, TAG_LIMB, TAG_ITEM };
struct PhysTag { TagKind kind; void* ptr; };

inline b2Vec2 toB(V2 p) { return {p.x / TILE, p.y / TILE}; }
inline V2 toW(b2Vec2 p) { return {p.x * TILE, p.y * TILE}; }
inline V2 bodyPos(b2BodyId b) { return toW(b2Body_GetPosition(b)); }
inline float bodyAng(b2BodyId b) { return b2Rot_GetAngle(b2Body_GetRotation(b)); }
inline V2 bodyVel(b2BodyId b) { return toW(b2Body_GetLinearVelocity(b)); }
inline void push(b2BodyId b, V2 dv, V2 at) {           // velocity-change style impulse, dv in px/s
    float m = b2Body_GetMass(b); b2Body_ApplyLinearImpulse(b, {dv.x / TILE * m, dv.y / TILE * m}, toB(at), true);
}
b2WorldId physCreate();
b2BodyId  physBox(b2WorldId w, V2 c, V2 half, float ang, bool dynamic, float density, uint64_t cat, uint64_t mask, PhysTag* tag, bool hitEvents = false);
b2BodyId  physCircle(b2WorldId w, V2 c, float r, bool fixedRot, float density, uint64_t cat, uint64_t mask, PhysTag* tag);
// Coulomb-style floor friction: the planar world has no gravity, so weight*mu is applied as constant deceleration.
void      physFriction(b2BodyId b, float decel, float angDecel, float dt);
struct RayHit { bool hit = false; V2 p{}, n{}; float frac = 1; PhysTag* tag = nullptr; b2BodyId body{}; };
RayHit    physRay(b2WorldId w, V2 a, V2 b, uint64_t mask);
