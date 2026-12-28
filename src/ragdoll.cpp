// ragdoll.cpp - ten-body Box2D ragdoll driven by joint motors (PD "muscles"), and the standing balance controller.
#include "anim.hpp"

bool Balance::update(float dt, float strength, V2 accel) {
    const float G = 34, K = 150, D = 17, TMAX = 300;           // gravity/height, stiffness, damping, muscle limit (px/s^2)
    int n = std::max(1, int(std::ceil(dt / .008f))); float h = dt / n;
    for (int i = 0; i < n; i++) {
        V2 m = lean * -K - vel * D; float ml = len(m), cap = TMAX * strength;
        if (ml > cap) m = m * (cap / ml);
        vel += (lean * G + m - accel) * h; lean += vel * h;
    }
    return len(lean) > 9.5f;
}

struct Bone { float len, r, dens; };
static const Bone BONE[Ragdoll::N] = {{8.4f, 3.3f, 1.4f}, {0, 3.4f, 1.f}, {6.4f, 1.7f, .8f}, {6.4f, 1.7f, .8f}, {6.4f, 1.5f, .8f}, {6.4f, 1.5f, .8f}, {7.4f, 2.f, 1.f}, {7.4f, 2.f, 1.f}, {7.4f, 1.7f, .9f}, {7.4f, 1.7f, .9f}};

void Ragdoll::create(b2WorldId w, const Skel& from, V2 vel, V2 fall, void* owner, float build) {
    tag = {TAG_LIMB, owner}; tone = 1; restT = age = 0; goal = RG_BRACE;
    if (len(fall) < .1f) fall = dirOf(from.yaw + PI);
    fall = norm(fall); V2 side = perp(fall);
    bool back = dot(fall, dirOf(from.yaw)) < 0;                // falling on the back keeps left/right mirrored correctly
    float sgn = back ? -1.f : 1.f;
    V2 feet = xy(from.pelvis);
    // clamp every joint so nothing spawns inside geometry; the joints then pull the body into shape
    auto safe = [&](V2 p) { RayHit h = physRay(w, feet, p, CAT_WALL | CAT_PROP | CAT_DOOR); return h.hit ? h.p + h.n * 2.6f : p; };
    V2 pel = safe(feet + fall * 2.f), chest = safe(pel + fall * BONE[TORSO].len), head = safe(chest + fall * 5.4f);
    V2 J[2][6];
    for (int i = 0; i < 2; i++) {
        float sd = (i ? 1.f : -1.f) * sgn;
        J[i][0] = safe(chest + side * (sd * 4.6f)); J[i][1] = safe(J[i][0] + norm(side * sd + fall * .5f) * BONE[UARM0].len); J[i][2] = safe(J[i][1] + norm(fall + side * (sd * .5f)) * BONE[FARM0].len);
        J[i][3] = safe(pel + side * (sd * 2.2f)); J[i][4] = safe(J[i][3] + norm(fall * -1.f + side * (sd * .45f)) * BONE[THIGH0].len); J[i][5] = safe(J[i][4] + norm(fall * -1.f + side * (sd * -.1f)) * BONE[SHIN0].len);
    }
    auto mk = [&](int id, V2 a, V2 b) {
        V2 d = b - a; if (len(d) < .5f) d = fall; float ang = angOf(d); V2 c = a + dirOf(ang) * (BONE[id].len * .5f);
        b2BodyDef bd = b2DefaultBodyDef(); bd.type = b2_dynamicBody; bd.position = toB(c); bd.rotation = b2MakeRot(ang); bd.linearDamping = 1.1f; bd.angularDamping = 3;
        bd.linearVelocity = toB(vel); bd.sleepThreshold = .12f;
        body[id] = b2CreateBody(w, &bd);
        b2ShapeDef s = b2DefaultShapeDef(); s.density = BONE[id].dens; s.filter.categoryBits = CAT_LIMB; s.filter.maskBits = CAT_WALL | CAT_PROP | CAT_LOW | CAT_DOOR | CAT_GLASS | CAT_LIMB; s.filter.groupIndex = 0;
        static int grp = 0; if (id == TORSO) grp--; s.filter.groupIndex = grp;    // own limbs never collide with each other
        s.userData = &tag; s.enableHitEvents = id == TORSO || id == HEAD; s.material.friction = .5f; s.material.restitution = .08f;
        float hl = BONE[id].len * .5f / TILE, r = BONE[id].r * (id == TORSO ? build : 1) / TILE;
        if (id == HEAD) { b2Circle k{{0, 0}, r}; b2CreateCircleShape(body[id], &s, &k); } else { b2Capsule k{{-hl, 0}, {hl, 0}, r}; b2CreateCapsuleShape(body[id], &s, &k); }
    };
    mk(TORSO, pel, chest); mk(HEAD, head, head + fall);
    for (int i = 0; i < 2; i++) { mk(UARM0 + i, J[i][0], J[i][1]); mk(FARM0 + i, J[i][1], J[i][2]); mk(THIGH0 + i, J[i][3], J[i][4]); mk(SHIN0 + i, J[i][4], J[i][5]); }
    b2Body_SetLinearVelocity(body[HEAD], toB(vel + fall * 46.f));                 // the top of the body leads the fall
    auto jt = [&](int id, int par, V2 la, V2 lb, float lo, float hi) {
        b2RevoluteJointDef d = b2DefaultRevoluteJointDef(); d.bodyIdA = body[par]; d.bodyIdB = body[id]; d.localAnchorA = toB(la); d.localAnchorB = toB(lb);
        d.enableLimit = true; d.lowerAngle = lo; d.upperAngle = hi; d.enableMotor = true; d.maxMotorTorque = 0; d.drawSize = .1f;
        joint[id - 1] = b2CreateRevoluteJoint(w, &d);
    };
    float ht = BONE[TORSO].len * .5f;
    jt(HEAD, TORSO, {ht + 5.f, 0}, {0, 0}, -.9f, .9f);
    for (int i = 0; i < 2; i++) {
        float sd = (i ? 1.f : -1.f) * sgn, ha = BONE[UARM0].len * .5f, hl = BONE[THIGH0].len * .5f;
        jt(UARM0 + i, TORSO, {ht - .6f, sd * 4.6f}, {-ha, 0}, sd > 0 ? -.8f : -2.9f, sd > 0 ? 2.9f : .8f);
        jt(FARM0 + i, UARM0 + i, {ha, 0}, {-ha, 0}, sd > 0 ? -2.3f : -.1f, sd > 0 ? .1f : 2.3f);
        jt(THIGH0 + i, TORSO, {-ht, sd * 2.2f}, {-hl, 0}, sd > 0 ? 1.7f : -3.1f, sd > 0 ? 3.1f : -1.7f);      // thighs point back along -x
        jt(SHIN0 + i, THIGH0 + i, {hl, 0}, {-hl, 0}, sd > 0 ? -.2f : -2.2f, sd > 0 ? 2.2f : .2f);
    }
}
void Ragdoll::destroy() { for (auto& b : body) if (b2Body_IsValid(b)) b2DestroyBody(b); }

void Ragdoll::update(float dt) {
    if (dt <= 0) return;
    age += dt;
    // target joint angles for the right-hand side; mirrored for the left. order: shoulder, elbow, hip, knee
    static const float GOAL[5][4] = {{1.2f, -.4f, 2.8f, .1f}, {.9f, -2.1f, 1.8f, 1.9f}, {.6f, -1.3f, 2.5f, .7f}, {.35f, -.8f, 2.6f, .6f}, {1.f, -1.7f, 2.3f, 1.3f}};
    const float* g = GOAL[goal]; float wob = goal == RG_CRAWL ? std::sin(age * 7) : 0;
    auto drive = [&](int id, float target, float torque) {
        b2JointId j = joint[id - 1]; float a = b2RevoluteJoint_GetAngle(j);
        b2RevoluteJoint_SetMotorSpeed(j, clampf((target - a) * 11, -14, 14)); b2RevoluteJoint_SetMaxMotorTorque(j, torque * tone * tone + .0006f);
    };
    drive(HEAD, 0, .02f);
    for (int i = 0; i < 2; i++) {
        float s = b2RevoluteJoint_GetUpperLimit(joint[UARM0 + i - 1]) > 1.5f ? 1.f : -1.f, wb = wob * (i ? 1 : -1);
        drive(UARM0 + i, s * (g[0] + wb * .5f), .035f); drive(FARM0 + i, s * (g[1] + wb * .4f), .025f);
        drive(THIGH0 + i, s * (g[2] - wb * .3f), .05f); drive(SHIN0 + i, s * (g[3] + wb * .4f), .035f);
    }
    for (int i = 0; i < N; i++) physFriction(body[i], i == TORSO ? 150 : 95, 9, dt);
    restT = speed() < 9 ? restT + dt : 0;
}
void Ragdoll::impulse(V2 at, V2 dv) {
    int best = 0; float bd = 1e9f;
    for (int i = 0; i < N; i++) { float d = dist(bodyPos(body[i]), at); if (d < bd) { bd = d; best = i; } }
    push(body[best], dv, at);
    if (best != TORSO) push(body[TORSO], dv * .45f, pos());
}
Skel Ragdoll::read() const {
    Skel k; auto end = [&](int i, float s) { return toW(b2Body_GetWorldPoint(body[i], toB({BONE[i].len * .5f * s, 0}))); };
    float z = groundZ;
    k.pelvis = at(end(TORSO, -1), z + 3); k.chest = at(end(TORSO, 1), z + 3.6f); k.head = at(bodyPos(body[HEAD]), z + 3.4f);
    for (int i = 0; i < 2; i++) {
        k.sh[i] = at(end(UARM0 + i, -1), z + 3.4f); k.el[i] = at(end(UARM0 + i, 1), z + 2.4f); k.ha[i] = at(end(FARM0 + i, 1), z + 1.6f);
        k.hip[i] = at(end(THIGH0 + i, -1), z + 2.8f); k.kn[i] = at(end(THIGH0 + i, 1), z + 2.4f); k.ft[i] = at(end(SHIN0 + i, 1), z + 1.4f);
    }
    k.yaw = bodyAng(body[TORSO]); k.headYaw = bodyAng(body[HEAD]); k.wyaw = k.yaw;
    return k;
}
