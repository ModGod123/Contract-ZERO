// anim.hpp - 3D procedural skeleton in character space, plus the Box2D active ragdoll that takes over when balance is lost.
#pragma once
#include "art.hpp"
#include "physics.hpp"
#include "weapons.hpp"

// Target pose in local space: x forward, y right, z up (world px).
struct Pose {
    V3 pelvis{0, 0, 13}, chest{0, 0, 20}, head{1, 0, 25.5f};
    V3 hand[2]{{6, -4, 14}, {6, 4, 14}};      // 0 = left, 1 = right
    V3 foot[2]{{0, -2.6f, 0}, {0, 2.6f, 0}};
    float twist = 0;                          // shoulder yaw relative to facing
    float wang = 0;                           // weapon yaw relative to facing
};
Pose blendPose(const Pose& a, const Pose& b, float t);

// World-space joints handed to the renderer.
struct Skel {
    V3 pelvis, chest, head, sh[2], el[2], ha[2], hip[2], kn[2], ft[2];
    float yaw = 0, headYaw = 0, wyaw = 0;
};
Skel solveSkel(const Pose& p, V2 pos, float face, float baseZ, float build);
Skel mixSkel(const Skel& a, const Skel& b, float t);

enum RagGoal { RG_LIMP, RG_CURL, RG_BRACE, RG_CRAWL, RG_PUSHUP };
struct Ragdoll {
    enum { TORSO, HEAD, UARM0, UARM1, FARM0, FARM1, THIGH0, THIGH1, SHIN0, SHIN1, N };
    b2BodyId body[N]{}; b2JointId joint[N - 1]{};
    PhysTag tag{};
    float tone = 1;                           // muscle strength 0..1; dead bodies fade to 0
    float restT = 0, age = 0;
    RagGoal goal = RG_BRACE;
    float groundZ = 0;
    void create(b2WorldId w, const Skel& from, V2 vel, V2 fallDir, void* owner, float build);
    void destroy();
    void update(float dt);                    // muscles + floor friction
    void impulse(V2 at, V2 dv);               // hit the limb nearest to `at`
    Skel read() const;
    V2 pos() const { return bodyPos(body[TORSO]); }
    float speed() const { return len(bodyVel(body[TORSO])); }
    V2 ragSafeVel() const { return b2Body_IsValid(body[TORSO]) ? bodyVel(body[TORSO]) : V2{1, 0}; }
};

// Inverted-pendulum balance: `lean` is the chest offset from the feet. Muscles resist up to `strength`; past that you go down.
struct Balance {
    V2 lean{}, vel{};
    bool update(float dt, float strength, V2 accel);   // true when the character has lost balance
    void hit(V2 dv) { vel += dv; }
};

enum AttackKind : uint8_t { AK_JAB, AK_CROSS, AK_HOOK, AK_KICK, AK_ELBOW, AK_SLASH, AK_BACKSLASH, AK_STAB, AK_SWING, AK_OVERHEAD, AK_BUTT, AK_COUNT };
struct AttackDef { float dur, hitAt, reach, dmg, knock, lunge; };
extern const AttackDef ATTACKS[AK_COUNT];
void  poseAttack(Pose& p, AttackKind k, float u);
void  poseHold(Pose& p, WClass wc, WId w, float raise);          // raise 0 = low ready, 1 = aimed
void  poseReload(Pose& p, WClass wc, WId w, float u);
void  poseGait(Pose& p, float phase, float speed01, V2 localDir, float crouch);
void  poseTumble(Pose& p, float u, V2 localDir);
void  poseSlide(Pose& p, float u);
void  poseGetUp(Pose& p, float u);
