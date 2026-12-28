// animation.cpp - procedural poses (weapon holds, gait, reloads, strikes, rolls) and two-bone IK.
#include "anim.hpp"

Pose blendPose(const Pose& a, const Pose& b, float t) {
    Pose r; r.pelvis = mix(a.pelvis, b.pelvis, t); r.chest = mix(a.chest, b.chest, t); r.head = mix(a.head, b.head, t);
    for (int i = 0; i < 2; i++) { r.hand[i] = mix(a.hand[i], b.hand[i], t); r.foot[i] = mix(a.foot[i], b.foot[i], t); }
    r.twist = mix(a.twist, b.twist, t); r.wang = mix(a.wang, b.wang, t);
    return r;
}
static V3 sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static V3 add(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static V3 mul(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
static float l3(V3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

// two-bone IK; `bend` is the preferred joint direction. Clamps the end point to reach.
static V3 ik(V3 a, V3& b, float l1, float l2, V3 bend) {
    V3 d = sub(b, a); float L = l3(d), mx = (l1 + l2) * .995f;
    if (L < .01f) { d = {1, 0, 0}; L = .01f; }
    V3 u = mul(d, 1 / L);
    if (L > mx) { b = add(a, mul(u, mx)); L = mx; }
    float x = clampf((L * L + l1 * l1 - l2 * l2) / (2 * L), -l1, l1), h = std::sqrt(std::max(0.f, l1 * l1 - x * x));
    float k = bend.x * u.x + bend.y * u.y + bend.z * u.z; V3 p = sub(bend, mul(u, k)); float pl = l3(p);
    if (pl < .01f) { p = {0, 0, 1}; pl = 1; }
    return add(add(a, mul(u, x)), mul(p, h / pl));
}
Skel solveSkel(const Pose& p, V2 pos, float face, float bz, float build) {
    float sw = 5.1f * build, c = std::cos(p.twist), s = std::sin(p.twist);
    Skel k; V3 sh[2], el[2], ha[2], hip[2], kn[2], ft[2];
    for (int i = 0; i < 2; i++) {
        float sd = i ? 1.f : -1.f;
        sh[i] = {p.chest.x - s * sw * sd, p.chest.y + c * sw * sd, p.chest.z + .6f};
        hip[i] = {p.pelvis.x, p.pelvis.y + 2.3f * build * sd, p.pelvis.z};
        ha[i] = p.hand[i]; ft[i] = p.foot[i];
        el[i] = ik(sh[i], ha[i], 6.6f, 6.6f, {-.35f, sd * 1.f, -.8f});
        kn[i] = ik(hip[i], ft[i], 7.4f, 7.4f, {1, sd * .25f, .1f});
    }
    float cf = std::cos(face), sf = std::sin(face);
    auto w = [&](V3 v) { return V3{pos.x + v.x * cf - v.y * sf, pos.y + v.x * sf + v.y * cf, bz + std::max(v.z, 0.f)}; };
    k.pelvis = w(p.pelvis); k.chest = w(p.chest); k.head = w(p.head);
    for (int i = 0; i < 2; i++) { k.sh[i] = w(sh[i]); k.el[i] = w(el[i]); k.ha[i] = w(ha[i]); k.hip[i] = w(hip[i]); k.kn[i] = w(kn[i]); k.ft[i] = w(ft[i]); }
    k.yaw = face + p.twist; k.headYaw = face + p.twist * .25f; k.wyaw = face + p.wang;
    return k;
}
Skel mixSkel(const Skel& a, const Skel& b, float t) {
    Skel r; r.pelvis = mix(a.pelvis, b.pelvis, t); r.chest = mix(a.chest, b.chest, t); r.head = mix(a.head, b.head, t);
    for (int i = 0; i < 2; i++) { r.sh[i] = mix(a.sh[i], b.sh[i], t); r.el[i] = mix(a.el[i], b.el[i], t); r.ha[i] = mix(a.ha[i], b.ha[i], t); r.hip[i] = mix(a.hip[i], b.hip[i], t); r.kn[i] = mix(a.kn[i], b.kn[i], t); r.ft[i] = mix(a.ft[i], b.ft[i], t); }
    r.yaw = angMix(a.yaw, b.yaw, t); r.headYaw = angMix(a.headYaw, b.headYaw, t); r.wyaw = angMix(a.wyaw, b.wyaw, t);
    return r;
}

// ------------------------------------------------------------------ poses
void poseHold(Pose& p, WClass wc, WId w, float a) {
    auto set = [&](V3 lo0, V3 lo1, V3 hi0, V3 hi1, float wl) { p.hand[0] = mix(lo0, hi0, a); p.hand[1] = mix(lo1, hi1, a); p.wang = mix(wl, 0.f, a); };
    switch (wc) {
        case WC_PISTOL: set({6, -2, 13.5f}, {7, 1, 13.5f}, {11.4f, -.9f, 20}, {12.2f, .8f, 20.4f}, -.45f); p.twist = mix(.1f, .14f, a); break;
        case WC_REVOLVER: set({1, -7, 12}, {6, 5.6f, 12}, {-1.5f, -6.6f, 13}, {13, 2.4f, 20.6f}, .25f); p.twist = mix(0.f, -.62f, a); break;
        case WC_SMG: set({9, -1.6f, 14}, {4.6f, 3.4f, 13}, {11.5f, -.4f, 19.6f}, {6.6f, 2.6f, 19.4f}, -.6f); p.twist = mix(.25f, .3f, a); break;
        case WC_SHOTGUN: set({10, -3, 13}, {3.4f, 4, 13}, {13, -.6f, 19}, {5.4f, 3.6f, 19}, -.62f); p.twist = mix(.35f, .42f, a); break;
        case WC_RIFLE: set({9.4f, -3.4f, 13}, {3, 4, 14}, {13, -.8f, 20}, {5, 3.4f, 19.6f}, -.66f); p.twist = mix(.35f, .4f, a); break;
        case WC_BLADE: if (w == W_SWORD) set({4, 1.6f, 13}, {5.6f, 4.6f, 13}, {6.4f, 2.6f, 17}, {8, 4.4f, 18}, .9f); else set({7, -4.4f, 17}, {4.6f, 5.4f, 14}, {8.6f, -4, 19}, {7, 5.4f, 17}, .3f); p.wang = mix(w == W_SWORD ? 1.1f : .3f, w == W_SWORD ? .8f : -.35f, a); p.twist = mix(.05f, .28f, a); break;
        case WC_BLUNT: set({4, 2.6f, 14}, {3, 6, 15}, {3.6f, 3.6f, 19}, {1.4f, 7, 21}, 1.9f); p.wang = 1.9f; p.twist = mix(.1f, .4f, a); break;
        default: set({7, -4, 15}, {5, 4.6f, 14}, {9.4f, -3.6f, 21}, {6.4f, 4, 20}, 0); p.twist = mix(.12f, .35f, a); break;
    }
}
void poseGait(Pose& p, float ph, float sp, V2 dir, float crouch) {
    float amp = 2 + 6.4f * sp, lift = 1.4f + 3.4f * sp;
    for (int i = 0; i < 2; i++) {
        float a = ph + (i ? PI : 0), s = std::sin(a), c = std::cos(a), sd = i ? 1.f : -1.f;
        p.foot[i] = {dir.x * s * amp * sat(sp * 4), sd * 2.7f + dir.y * s * amp * sat(sp * 4), std::max(0.f, c) * lift * sat(sp * 4)};
    }
    float bob = std::fabs(std::cos(ph)) * 1.3f * sp;
    float drop = crouch * 6.5f;
    p.pelvis = {-crouch * 1.5f, 0, 13 - drop + bob}; p.chest = {crouch * 2.4f, 0, 20 - drop * 1.25f + bob}; p.head = {1 + crouch * 4, 0, 25.6f - drop * 1.35f + bob};
    p.pelvis.y += std::sin(ph) * .7f * sp; p.chest.x += dir.x * sp * 2.2f; p.chest.y += dir.y * sp * 1.8f; p.head.x += dir.x * sp * 2.8f; p.head.y += dir.y * sp * 2;
    p.twist = std::sin(ph) * .16f * sp;
}
void poseTumble(Pose& p, float u, V2 d) {                      // a real somersault about the travel axis
    float th = u * 2 * PI, up = 7.5f + std::sin(u * PI) * 3.f;
    auto r = [&](float f, float z) { float c = std::cos(th), s = std::sin(th), x = f * c + z * s, zz = -f * s + z * c; return V3{d.x * x, d.y * x, up + zz}; };
    p.pelvis = r(-1.5f, -4.4f); p.chest = r(0, 3.4f); p.head = r(3.4f, 5.4f);
    V2 q = perp(d);
    for (int i = 0; i < 2; i++) { float sd = i ? 1.f : -1.f; V3 f = r(4.4f, -3.6f), h = r(5.6f, -1); f.x += q.x * sd * 2.4f; f.y += q.y * sd * 2.4f; h.x += q.x * sd * 3; h.y += q.y * sd * 3; p.foot[i] = f; p.hand[i] = h; }
    p.twist = 0;
}
void poseSlide(Pose& p, float u) {
    float k = sat(u * 6) * sat((1 - u) * 5);
    p.pelvis = mix(p.pelvis, {0, 0, 3.4f}, k); p.chest = mix(p.chest, {-6, 1, 8.5f}, k); p.head = mix(p.head, {-7.4f, 1, 13.4f}, k);
    p.foot[0] = mix(p.foot[0], {13, -1.6f, 1.6f}, k); p.foot[1] = mix(p.foot[1], {5, 3.4f, 1}, k);
}
void poseGetUp(Pose& p, float u) {
    float k = smooth(u), pu = std::sin(sat(u * 1.2f) * PI);
    p.pelvis.z = mix(3.f, p.pelvis.z, k); p.chest = mix(V3{6, 0, 5}, p.chest, k); p.head = mix(V3{10, 0, 7}, p.head, k);
    for (int i = 0; i < 2; i++) { float sd = i ? 1.f : -1.f; p.hand[i] = mix(V3{8, sd * 5, 0}, p.hand[i], smooth(u * 1.4f - .4f)); p.foot[i] = mix(V3{-8 + 7 * pu * i, sd * 3, 0}, p.foot[i], k); }
}
void poseReload(Pose& p, WClass wc, WId w, float u) {
    auto key = [&](float a, float b) { return smooth((u - a) / (b - a)); };
    V3 belt{0, -4.4f, 12}, gun = p.hand[1];
    if (w == W_PUMP) {                                          // one shell per cycle: belt -> port
        float c = std::sin(u * PI); p.hand[1] = {5, 3, 16}; p.wang = -.5f; p.hand[0] = mix(belt, V3{8.5f, 1.4f, 15}, c); p.head.x += .6f; return;
    }
    if (wc == WC_REVOLVER) {                                    // tip out, dump, thumb rounds, snap shut
        p.hand[1] = mix(gun, V3{7, 1.4f, 17.5f}, key(0, .12f) - key(.9f, 1)); p.wang = -.9f * (key(.05f, .15f) - key(.85f, .95f)) + 1.7f * (key(.14f, .2f) - key(.24f, .3f));
        float t = std::fabs(std::sin(u * PI * 5)); p.hand[0] = u > .28f && u < .84f ? mix(belt, V3{8, 0, 17}, t) : V3{6.6f, -.4f, 16.5f}; p.twist = -.1f; return;
    }
    if (w == W_DOUBLE) { p.wang = .55f * (key(0, .15f) - key(.8f, .95f)); p.hand[0] = u < .2f ? p.hand[0] : u < .8f ? mix(belt, V3{8, 1, 17}, std::fabs(std::sin((u - .2f) / .6f * PI * 2))) : V3{12, 0, 18}; return; }
    // box magazine: drop, fetch, seat, rack
    p.hand[1] = mix(gun, V3{gun.x - 3.4f, gun.y, gun.z - 2.4f}, key(0, .15f) - key(.85f, 1)); p.wang = -.5f * (key(0, .15f) - key(.7f, .85f));
    V3 well{p.hand[1].x + (wc == WC_PISTOL ? .6f : 4.4f), p.hand[1].y - .6f, p.hand[1].z - 2.4f};
    if (u < .3f) p.hand[0] = mix(p.hand[0], belt, key(.08f, .28f)); else if (u < .62f) p.hand[0] = mix(belt, well, key(.36f, .58f)); else p.hand[0] = mix(well, V3{p.hand[1].x + 3 - 4 * key(.76f, .84f), p.hand[1].y - .5f, p.hand[1].z + 1}, key(.64f, .74f));
}

const AttackDef ATTACKS[AK_COUNT] = {   // dur hitAt reach dmg knock lunge
    {.24f, .4f, 18, .9f, .7f, 60}, {.28f, .42f, 20, 1.1f, 1.f, 90}, {.32f, .45f, 18, 1.35f, 1.5f, 70}, {.44f, .42f, 25, 1.5f, 3.2f, 110}, {.3f, .42f, 15, 1.6f, 1.3f, 90},
    {.27f, .4f, 21, 1, .9f, 90}, {.27f, .4f, 21, 1, .9f, 90}, {.32f, .45f, 23, 1.5f, 1, 130}, {.46f, .46f, 27, 1, 1, 90}, {.62f, .55f, 27, 1.5f, 1.4f, 80}, {.34f, .42f, 19, 1.9f, 2.6f, 90}};

void poseAttack(Pose& p, AttackKind k, float u) {
    float w = smooth(u / .32f), s = smooth((u - .28f) / .2f), r = smooth((u - .62f) / .38f), out = s * (1 - r), wind = w * (1 - s);
    auto lunge = [&](float f) { p.chest.x += f * out; p.head.x += f * out * .8f; p.pelvis.x += f * .4f * out; };
    switch (k) {
        case AK_JAB: p.hand[0] = mix(p.hand[0], V3{14.5f, -1, 21}, out); p.twist = .5f * out; lunge(2.4f); break;
        case AK_CROSS: p.hand[1] = mix(mix(p.hand[1], V3{1, 6, 19}, wind), V3{15.5f, 0, 21}, out); p.twist = .3f * wind - .8f * out; lunge(3.4f); p.foot[0].x += 4 * out; break;
        case AK_HOOK: { float a = mix(-1.9f, .7f, s); if (u < .7f) p.hand[0] = mix(p.hand[0], V3{std::cos(a) * 11, std::sin(a) * 11, 21}, std::max(wind, 1 - r)); p.twist = -.6f * wind + .95f * out; lunge(1.6f); break; }
        case AK_KICK: p.foot[1] = mix(mix(p.foot[1], V3{3, 3, 9}, wind), V3{19, .6f, 13}, out); p.chest.x -= 4.4f * out; p.head.x -= 4.6f * out; p.pelvis.x += 1.8f * out; p.twist = -.4f * out; p.hand[0].x -= 4 * out; break;
        case AK_ELBOW: { float a = mix(1.8f, -.5f, s); p.hand[1] = mix(p.hand[1], V3{std::cos(a) * 7, std::sin(a) * 7, 22}, 1 - r); p.twist = .7f * wind - 1.3f * out; lunge(4.4f); break; }
        case AK_SLASH: case AK_BACKSLASH: { float d = k == AK_SLASH ? 1.f : -1.f, a = mix(1.7f, -1.3f, s) * d, e = std::max(wind, 1 - r) * sat(u * 6); p.hand[1] = mix(p.hand[1], V3{std::cos(a) * 11.4f + 1, std::sin(a) * 11.4f, 19}, e); p.wang = mix(p.wang, a * 1.15f, e); p.twist = d * (.6f * wind - .7f * out); lunge(2.4f); break; }
        case AK_STAB: p.hand[1] = mix(mix(p.hand[1], V3{-2, 5, 17}, wind), V3{15.6f, 1, 19}, out); p.wang = mix(p.wang, 0, sat(wind + out)); p.twist = .4f * wind - .7f * out; lunge(4.6f); break;
        case AK_SWING: case AK_BUTT: { float a = mix(2.3f, -1.5f, s), e = std::max(wind, 1 - r) * sat(u * 6), R = k == AK_BUTT ? 8.f : 10.f; p.hand[1] = mix(p.hand[1], V3{std::cos(a) * R + 1, std::sin(a) * R, 19}, e); p.hand[0] = mix(p.hand[0], V3{std::cos(a) * (R - 2) + 2.6f, std::sin(a) * (R - 2) - 1, 18}, e); p.wang = mix(p.wang, a * (k == AK_BUTT ? .5f : 1.1f), e); p.twist = .9f * wind - 1.1f * out; lunge(2.6f); break; }
        case AK_OVERHEAD: { p.hand[1] = mix(mix(p.hand[1], V3{-3, 2, 29}, wind), V3{13, 0, 11}, out); p.hand[0] = mix(mix(p.hand[0], V3{-2, -1, 28}, wind), V3{11.4f, -1, 12}, out); p.wang = mix(p.wang, 0, sat(wind + out)); p.twist = 0; p.chest.x += -1.6f * wind + 5 * out; p.head.x += -1.6f * wind + 6 * out; p.chest.z -= 2.6f * out; p.head.z -= 3.4f * out; break; }
        default: break;
    }
}
