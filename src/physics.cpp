#include "physics.hpp"

static PhysTag wallTag{TAG_WALL, nullptr};

b2WorldId physCreate() {
    b2WorldDef d = b2DefaultWorldDef();
    d.gravity = {0, 0};                       // top-down plane; vertical gravity is integrated per entity on z
    d.restitutionThreshold = 0.5f;
    d.hitEventThreshold = 3.0f;
    return b2CreateWorld(&d);
}
static b2ShapeDef shapeDef(float density, uint64_t cat, uint64_t mask, PhysTag* tag, bool hits) {
    b2ShapeDef s = b2DefaultShapeDef();
    s.density = density; s.filter.categoryBits = cat; s.filter.maskBits = mask;
    s.userData = tag ? tag : &wallTag; s.enableHitEvents = hits;
    s.material.friction = 0.35f; s.material.restitution = 0.15f;
    return s;
}
b2BodyId physBox(b2WorldId w, V2 c, V2 half, float ang, bool dyn, float density, uint64_t cat, uint64_t mask, PhysTag* tag, bool hits) {
    b2BodyDef d = b2DefaultBodyDef();
    d.type = dyn ? b2_dynamicBody : b2_staticBody; d.position = toB(c); d.rotation = b2MakeRot(ang); d.linearDamping = 1.2f; d.angularDamping = 2.f;
    b2BodyId b = b2CreateBody(w, &d);
    b2ShapeDef s = shapeDef(density, cat, mask, tag, hits);
    b2Polygon p = b2MakeBox(std::max(half.x, .6f) / TILE, std::max(half.y, .6f) / TILE);
    b2CreatePolygonShape(b, &s, &p);
    return b;
}
b2BodyId physCircle(b2WorldId w, V2 c, float r, bool fixedRot, float density, uint64_t cat, uint64_t mask, PhysTag* tag) {
    b2BodyDef d = b2DefaultBodyDef();
    d.type = b2_dynamicBody; d.position = toB(c); d.fixedRotation = fixedRot; d.enableSleep = !fixedRot; d.linearDamping = fixedRot ? 0 : 1.5f; d.angularDamping = 2;
    b2BodyId b = b2CreateBody(w, &d);
    b2ShapeDef s = shapeDef(density, cat, mask, tag, false);
    s.material.friction = fixedRot ? 0.f : .4f; s.material.restitution = fixedRot ? 0.f : .35f;
    b2Circle k{{0, 0}, r / TILE};
    b2CreateCircleShape(b, &s, &k);
    return b;
}
void physFriction(b2BodyId b, float decel, float angDecel, float dt) {
    if (!b2Body_IsAwake(b)) return;
    V2 v = bodyVel(b); float s = len(v);
    b2Body_SetLinearVelocity(b, toB(s > decel * dt ? v * ((s - decel * dt) / s) : V2{0, 0}));
    b2Body_SetAngularVelocity(b, toward(b2Body_GetAngularVelocity(b), 0, angDecel * dt));
}
RayHit physRay(b2WorldId w, V2 a, V2 b, uint64_t mask) {
    RayHit r; r.p = b;
    if (len(b - a) < .01f) return r;
    b2QueryFilter f = b2DefaultQueryFilter(); f.maskBits = mask;
    b2RayResult q = b2World_CastRayClosest(w, toB(a), toB(b - a), f);
    if (q.hit) { r.hit = true; r.p = toW(q.point); r.n = {q.normal.x, q.normal.y}; r.frac = q.fraction; r.tag = (PhysTag*)b2Shape_GetUserData(q.shapeId); r.body = b2Shape_GetBody(q.shapeId); }
    return r;
}
