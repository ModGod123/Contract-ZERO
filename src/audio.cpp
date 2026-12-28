// audio.cpp - everything audible is synthesised here. Effects are rendered once at start-up from oscillators, noise and filters;
// music and ambience are generated sample by sample in the audio callback so they can follow gameplay intensity.
#include "audio.hpp"
#include <atomic>
#include <cstring>

Audio audio;
static constexpr int SR = 44100;
static vector<Sound> bank[S_COUNT]; static AudioStream stream{};

// ------------------------------------------------------------------ effect synthesis
namespace {
struct Buf {
    vector<float> s; Rng r; explicit Buf(float sec, uint32_t seed = 1) : s(size_t(sec * SR), 0.f) { r.s = seed * 7477 + 11; }
    template <class F> Buf& add(F f) { for (size_t i = 0; i < s.size(); i++) s[i] += f(i / float(SR)); return *this; }
    // filtered noise burst: lp/hp cutoffs in Hz, exponential decay
    Buf& noise(float amp, float lp, float hp, float dec, float at = 0, float atk = .0005f) { float y = 0, y2 = 0, h = 0, a = 1 - std::exp(-2 * PI * lp / SR), b = 1 - std::exp(-2 * PI * hp / SR); for (size_t i = size_t(at * SR); i < s.size(); i++) { float t = i / float(SR) - at, n = r.f() * 2 - 1; y += a * (n - y); y2 += a * (y - y2); h += b * (y2 - h); s[i] += (y2 - h) * amp * std::exp(-t / dec) * sat(t / atk); } return *this; }
    // swept sine: f0 -> f1
    Buf& tone(float amp, float f0, float f1, float sweep, float dec, float at = 0, float atk = .001f) { float ph = 0; for (size_t i = size_t(at * SR); i < s.size(); i++) { float t = i / float(SR) - at, f = f1 + (f0 - f1) * std::exp(-t / sweep); ph += f / SR; s[i] += std::sin(ph * 2 * PI) * amp * std::exp(-t / dec) * sat(t / atk); } return *this; }
    Buf& ring(float amp, std::initializer_list<float> fs, float dec, float at = 0) { int k = 0; for (float f : fs) { tone(amp / (1 + k * .4f), f, f, 1, dec / (1 + k * .3f), at); k++; } return *this; }
    Buf& drive(float g) { for (auto& v : s) v = std::tanh(v * g); return *this; }
    Buf& echo(float d, float fb, float lp = 2400) { size_t n = size_t(d * SR); float y = 0, a = 1 - std::exp(-2 * PI * lp / SR); for (size_t i = n; i < s.size(); i++) { y += a * (s[i - n] - y); s[i] += y * fb; } return *this; }
    Buf& fade(float t = .01f) { size_t n = std::min(s.size(), size_t(t * SR)); for (size_t i = 0; i < n; i++) s[s.size() - 1 - i] *= i / float(n); return *this; }
    void to(Snd id, float vol = 1) { fade(); float mx = .001f; for (float v : s) mx = std::max(mx, std::fabs(v)); vector<short> q(s.size()); for (size_t i = 0; i < s.size(); i++) q[i] = short(clampf(s[i] / mx * vol, -1, 1) * 32000); Wave w{unsigned(s.size()), SR, 16, 1, q.data()}; bank[id].push_back(LoadSoundFromWave(w)); }
};
// crack + body + thump + mechanical tail; the balance is what tells the guns apart
void gun(int id, float crackLp, float bodyF, float thump, float tail, float vol, float mech) {
    Buf b(.34f + tail, uint32_t(id + 3)); b.noise(1.2f, crackLp, 700, .012f).noise(.9f, bodyF * 7, 90, .045f + tail * .1f).tone(thump, bodyF * 2.4f, bodyF * .55f, .022f, .07f).noise(.28f, 1700, 160, tail * .45f, .01f).drive(2.6f); if (mech > 0) b.noise(mech, 7000, 2200, .008f, .055f).ring(mech * .25f, {2900, 4300}, .018f, .058f); b.echo(.071f, .22f).echo(.113f, .16f, 1500); b.to(Snd(id), vol);
}
void synthAll() {
    gun(0, 9000, 170, .8f, .22f, .72f, .35f); gun(1, 7000, 120, 1.1f, .28f, .82f, .4f); gun(2, 8500, 150, 1, .3f, .84f, 0); gun(3, 7800, 78, 1.6f, .5f, 1, 0); gun(4, 9500, 210, .6f, .16f, .62f, .3f); gun(5, 10500, 240, .55f, .15f, .6f, .28f); gun(6, 5200, 72, 1.5f, .45f, 1, 0); gun(7, 4800, 62, 1.7f, .5f, 1, 0); gun(8, 5600, 84, 1.3f, .32f, .92f, .4f); gun(9, 9800, 130, 1, .3f, .84f, .3f); gun(10, 8600, 98, 1.3f, .4f, .95f, .35f); gun(11, 9000, 66, 1.6f, .7f, 1, .2f);
    Buf(.16f, 2).noise(1, 1900, 260, .028f).tone(.5f, 240, 90, .02f, .03f).noise(.35f, 7000, 2500, .006f, .045f).to(S_SUPP, .5f);
    Buf(.08f, 3).ring(.8f, {3100, 5200}, .008f).noise(.5f, 8000, 3000, .004f).to(S_DRY, .5f);
    Buf(.18f, 4).noise(1, 5200, 1100, .012f).ring(.4f, {1750, 2900}, .02f).noise(.6f, 2600, 500, .03f, .05f).to(S_MAGOUT, .55f); Buf(.2f, 5).noise(.6f, 3000, 600, .016f).noise(1, 5600, 900, .012f, .06f).ring(.6f, {1200, 2300}, .02f, .06f).tone(.6f, 180, 90, .02f, .03f, .06f).to(S_MAGIN, .65f); Buf(.24f, 6).noise(.9f, 6500, 1500, .016f).ring(.35f, {2400, 3700}, .02f).noise(1, 7000, 1500, .012f, .1f).ring(.5f, {1900, 3300}, .025f, .1f).to(S_RACK, .6f); Buf(.16f, 7).noise(1, 4200, 700, .016f).ring(.5f, {1500, 2600}, .018f, .012f).noise(.6f, 6000, 1800, .008f, .06f).to(S_SHELL, .55f); Buf(.3f, 8).noise(.7f, 6000, 1800, .01f).ring(.35f, {3300, 4700, 6100}, .05f).noise(.7f, 6000, 1800, .01f, .09f).noise(.5f, 6000, 2000, .008f, .16f).to(S_CYL, .5f);
    for (int k = 0; k < 3; k++) { Buf b(.2f, 20 + k); b.add([&, y = 0.f](float t) mutable { float n = b.r.f() * 2 - 1, u = t / .2f, c = 500 + 2600 * std::sin(u * PI); y += (1 - std::exp(-2 * PI * c / SR)) * (n - y); return y * std::sin(u * PI) * std::sin(u * PI); }); b.to(S_SWISH, .4f); }
    for (int k = 0; k < 3; k++) { Buf(.18f, 30 + k).tone(1.2f, 190 - k * 20, 62, .025f, .05f).noise(.9f, 1700 + k * 300, 200, .02f).drive(2).to(S_PUNCH, .85f); Buf(.26f, 34 + k).tone(1.5f, 150, 46, .03f, .08f).noise(.8f, 1100, 100, .035f).drive(2.2f).to(S_KICK, .95f); Buf(.24f, 38 + k).noise(1, 9000, 2600, .03f).ring(.12f, {4100, 5900}, .06f).noise(.8f, 1500, 250, .04f, .03f).to(S_SLASH, .7f); Buf(.22f, 42 + k).noise(.7f, 6000, 1800, .012f).noise(1, 900, 120, .05f, .012f).tone(.6f, 130, 60, .02f, .05f, .012f).to(S_STAB, .75f); Buf(.26f, 46 + k).tone(1.3f, 240, 70, .02f, .07f).noise(.9f, 2400, 200, .02f).ring(.22f, {620, 1130}, .06f).drive(1.8f).to(S_BLUNT, .9f); Buf(.34f, 50 + k).tone(1.3f, 110, 40, .04f, .1f).noise(.7f, 700, 60, .06f).noise(.4f, 900, 100, .05f, .09f).to(S_BODY, .8f); }
    for (int k = 0; k < 4; k++) { Buf(.1f, 60 + k).noise(1, 2300 + k * 260, 260, .014f).tone(.6f, 130, 70, .01f, .02f).to(S_STEPH, .5f); Buf(.1f, 64 + k).noise(1, 800 + k * 90, 90, .024f).to(S_STEPS, .4f); Buf(.16f, 68 + k).noise(.8f, 2100, 260, .02f).noise(.6f, 6200, 1700, .035f, .012f, .01f).to(S_STEPW, .45f); Buf(.2f, 72 + k).noise(.6f, 3000, 500, .014f).ring(.35f, {410.f + k * 37, 933, 1510}, .06f).to(S_STEPM, .4f); }
    for (int k = 0; k < 3; k++) { Buf b(.95f, 80 + k); b.noise(1, 12000, 2600, .06f); for (int i = 0; i < 26; i++) { float at = b.r.f() * b.r.f() * .55f, f = 2300 + b.r.f() * 6200; b.ring(.25f * (1 - at), {f, f * 1.53f}, .03f + b.r.f() * .08f, at); } b.to(S_GLASS, .85f); Buf c(.5f, 90 + k); c.noise(1, 3200, 200, .035f).tone(.8f, 200, 85, .03f, .05f); for (int i = 0; i < 7; i++) c.noise(.5f, 2600, 300, .012f, .03f + c.r.f() * .25f); c.to(S_WOOD, .8f); Buf(.5f, 96 + k).noise(.7f, 6000, 900, .012f).ring(.6f, {720.f + k * 90, 1330, 2170, 3490}, .13f).to(S_METAL, .6f); Buf d(.5f, 100 + k); d.tone(.8f, 4200 - k * 500, 1300, .16f, .13f).noise(.3f, 9000, 3000, .02f).to(S_RICO, .45f); Buf(.16f, 104 + k).noise(1, 1500, 150, .025f).tone(.7f, 170, 70, .02f, .03f).to(S_FLESH, .65f); Buf(.24f, 108 + k).noise(1, 3600, 200, .02f).noise(.8f, 1100, 100, .06f, .015f).ring(.2f, {1900}, .02f).to(S_HEAD, .85f); }
    for (int k = 0; k < 2; k++) Buf(1.9f, 120 + k).tone(1.7f, 95, 27, .09f, .34f).noise(1.5f, 2600, 30, .14f).noise(.9f, 640, 25, .5f).drive(2.4f).echo(.13f, .3f, 900).echo(.21f, .2f, 700).to(S_EXPLODE, 1);
    Buf(1.7f, 125).noise(1.4f, 9000, 400, .05f).tone(.55f, 3150, 3100, 1, .6f, .03f).tone(.9f, 160, 50, .03f, .1f).drive(1.6f).to(S_FLASH, .8f); Buf(.4f, 126).add([](float t) { return std::sin(t * 2 * PI * (190 + 60 * std::sin(t * 31))) * .3f * std::exp(-t * 7); }).noise(.4f, 1300, 200, .08f).to(S_DOOR, .3f); Buf(.55f, 127).tone(1.5f, 130, 48, .03f, .1f).noise(1.1f, 2600, 120, .05f).noise(.6f, 1800, 300, .05f, .08f).drive(2).to(S_DOORKICK, 1);
    Buf(.62f, 128).add([](float t) { float f = std::fmod(t, .31f) < .155f ? 830.f : 620.f; return (std::fmod(t * f, 1.f) < .5f ? .5f : -.5f) + .3f * std::sin(t * f * 2 * PI); }).to(S_ALARM, .4f); Buf(.22f, 129).noise(.7f, 3000, 900, .05f).add([](float t) { return t > .05f && t < .12f ? .3f * std::sin(t * 2 * PI * 1450) : 0; }).noise(.5f, 3400, 900, .02f, .16f).to(S_RADIO, .35f);
    Buf(.2f, 130).noise(.7f, 5000, 900, .02f).ring(.5f, {880, 1320}, .05f, .03f).to(S_PICKUP, .5f); Buf(.8f, 131).noise(.6f, 5200, 900, .1f, 0, .03f).ring(.4f, {440, 660, 990}, .3f, .1f).to(S_FOLIO, .55f); Buf(.6f, 132).ring(.6f, {523, 784}, .16f).ring(.6f, {659, 1046}, .24f, .12f).to(S_HEAL, .5f);
    Buf(.9f, 133).tone(1, 420, 55, .22f, .4f).noise(.35f, 900, 60, .3f, 0, .05f).to(S_FOCUSIN, .8f); Buf(.5f, 134).add([](float t) { return std::sin(2 * PI * (60 * t + 420 * t * t)) * std::sin(PI * t / .5f) * .8f; }).to(S_FOCUSOUT, .55f); Buf(.05f, 135).ring(.8f, {1250}, .01f).noise(.2f, 6000, 2000, .003f).to(S_UIMOVE, .3f); Buf(.16f, 136).tone(.9f, 210, 120, .02f, .03f).noise(.7f, 2600, 400, .016f).to(S_UIOK, .55f); Buf(.14f, 137).tone(.9f, 150, 90, .02f, .03f).noise(.4f, 1400, 200, .014f).to(S_UIBACK, .5f);
    { Buf b(.38f, 138); float h = 0; int n = 0; b.add([&](float t) { if (n-- <= 0) { h = b.r.f() * 2 - 1; n = 4 + b.r.i(70); } return h * .6f * (1 - t / .38f) * (std::fmod(t, .09f) < .06f ? 1 : .15f); }); b.to(S_GLITCH, .45f); }
    Buf(.34f, 139).noise(1, 900, 100, .1f, 0, .04f).noise(.6f, 1500, 200, .04f, .2f).to(S_ROLL, .5f);
    auto vox = [](float f0, float f1, float dur, float F1, float F2, uint32_t seed) { Buf b(dur, seed); float ph = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0; auto reso = [](float x, float& y1, float& y2, float f, float q) { float w = 2 * PI * f / SR, r = 1 - w / q; float y = x + 2 * r * std::cos(w) * y1 - r * r * y2; y2 = y1; y1 = y; return y; }; b.add([&](float t) { float u = t / dur, f = mix(f0, f1, u); ph += f / SR; float x = (std::fmod(ph, 1.f) * 2 - 1) * .1f + (b.r.f() - .5f) * .05f; float e = std::sin(PI * std::pow(sat(u), .5f)); return (reso(x, a1, a2, F1, 5) * .05f + reso(x, b1, b2, F2, 7) * .04f) * e; }); return b; };       // two-formant throat
    vox(150, 95, .24f, 620, 1150, 140).to(S_GRUNT, .6f); vox(175, 90, .3f, 560, 980, 141).to(S_GRUNT, .6f); vox(130, 80, .36f, 700, 1200, 142).to(S_GRUNT, .6f); vox(170, 210, .26f, 600, 1700, 143).to(S_SHOUT, .6f); vox(200, 150, .34f, 480, 1900, 144).to(S_SHOUT, .6f); vox(155, 195, .22f, 720, 1250, 145).to(S_SHOUT, .6f); for (int k = 0; k < 6; k++) vox(pick<float>({180, 200, 165, 210, 190, 172}, k), pick<float>({165, 220, 150, 185, 205, 178}, k), .075f, pick<float>({420, 620, 340, 700, 520, 300}, k), pick<float>({1500, 1100, 2100, 1250, 1800, 900}, k), 150 + k).to(S_BABBLE, .35f);
    for (int k = 0; k < 3; k++) Buf(.2f, 160 + k).ring(.8f, {3900.f + k * 420, 5800, 7400}, .05f).to(S_CASING, .3f); Buf(.2f, 164).noise(.8f, 2100, 300, .06f, 0, .02f).to(S_THROW, .4f); Buf(1.f, 165).noise(1, 1300, 90, .4f, 0, .1f).to(S_FIRE, .6f); Buf(.5f, 166).tone(1.5f, 115, 48, .025f, .09f).noise(.8f, 1900, 140, .025f).noise(.3f, 5000, 1500, .05f, .1f).drive(2).to(S_STAMP, .85f); Buf(3.4f, 167).noise(1.6f, 300, 18, 1.1f, 0, .06f).noise(1, 700, 30, .4f, .25f, .1f).echo(.31f, .4f, 300).drive(1.5f).to(S_THUNDER, .8f); Buf(.8f, 168).noise(1, 2300, 180, .16f, 0, .01f).noise(.6f, 5000, 1200, .2f, .06f, .05f).to(S_SPLASH, .7f); Buf(.42f, 169).tone(1.2f, 70, 44, .03f, .06f).tone(1, 62, 42, .03f, .06f, .18f).to(S_HEART, .8f); Buf(1.6f, 170).add([](float t) { return .25f * std::sin(2 * PI * (70 + 30 * sat(t)) * t) * sat(t * 4) * sat((1.6f - t) * 4); }).ring(.5f, {880, 1108}, .35f, 1.15f).to(S_LIFT, .5f); Buf(.16f, 171).noise(1, 4200, 700, .008f).noise(1, 3000, 400, .008f, .024f).tone(.6f, 300, 120, .01f, .02f).to(S_SNAP, .8f);
    Buf(2.4f, 172).ring(.9f, {110, 164.8f, 220, 329.6f}, .9f).tone(1.2f, 82, 41, .08f, .5f).noise(.3f, 1200, 100, .3f).echo(.19f, .35f).to(S_STING, .85f);
}

// ------------------------------------------------------------------ music
struct Track { float bpm, root; int scale[7]; int chords[4]; uint16_t kick, snare, hat, bass; int arp[8]; float swing, dirt; };
const Track TR[11] = {
    {72, 55.0f, {0, 2, 3, 5, 7, 8, 10}, {0, 5, 3, 4}, 0x0101, 0x1000, 0x4444, 0x0111, {0, 2, 4, 6, 4, 2, 1, 3}, .06f, .2f},      // menu: slow, aeolian
    {96, 49.0f, {0, 1, 3, 5, 7, 8, 10}, {0, 0, 1, 5}, 0x0909, 0x1010, 0x5555, 0x2D2D, {0, 4, 7, 4, 1, 4, 7, 8}, 0, .5f},          // Kessler St: phrygian drive
    {124, 43.65f, {0, 3, 5, 6, 7, 10, 12}, {0, 0, 3, 2}, 0x1111, 0x1010, 0x4444, 0xDDDD, {0, 2, 0, 4, 0, 5, 2, 6}, 0, .6f},        // club: four on the floor
    {88, 58.27f, {0, 2, 3, 6, 7, 8, 11}, {0, 3, 4, 0}, 0x0401, 0x1010, 0x5151, 0x1249, {0, 2, 4, 3, 6, 4, 2, 1}, .12f, .15f},      // hotel: swung, hungarian minor
    {104, 41.2f, {0, 2, 3, 5, 7, 9, 10}, {0, 0, 6, 3}, 0x2121, 0x1010, 0xAAAA, 0x8A8A, {0, 0, 4, 0, 3, 0, 6, 4}, 0, .8f},          // docks: industrial
    {140, 46.25f, {0, 1, 4, 5, 7, 8, 10}, {0, 1, 0, 6}, 0x0505, 0x1010, 0x5555, 0x5B5B, {0, 1, 2, 1, 4, 2, 1, 0}, 0, .9f},         // ring: phrygian dominant
    {112, 51.9f, {0, 2, 4, 6, 7, 9, 11}, {0, 1, 0, 4}, 0x1101, 0x1010, 0xFFFF, 0x2222, {0, 4, 1, 5, 2, 6, 3, 7}, 0, .3f},          // office: cold lydian clockwork
    {118, 38.9f, {0, 1, 3, 4, 6, 8, 10}, {0, 0, 0, 3}, 0x0441, 0x1000, 0x1111, 0x9393, {0, 3, 0, 5, 0, 3, 6, 1}, 0, .7f},          // garage: locrian dread
    {92, 55.0f, {0, 2, 3, 5, 7, 8, 11}, {0, 5, 3, 4}, 0x0101, 0x1010, 0x4949, 0x1111, {0, 2, 4, 7, 6, 4, 2, 1}, .08f, .35f},       // estate: harmonic minor
    {108, 36.7f, {0, 2, 3, 5, 7, 8, 11}, {0, 3, 5, 4}, 0x0911, 0x1010, 0x5555, 0x6D6D, {0, 4, 2, 7, 4, 6, 2, 9}, 0, .6f},         // tontine
    {84, 32.7f, {0, 2, 3, 5, 7, 9, 10}, {0, 3, 6, 4}, 0x0181, 0x1010, 0x4444, 0x1919, {0, 4, 7, 9, 7, 4, 2, 4}, 0, .45f}};         // finale: dorian, wide
struct Shared { std::atomic<int> track{0}; std::atomic<float> inten{0}, vol{0}, slow{0}, rain{0}, crowd{0}, traffic{0}, wind{0}, amb{0}; std::atomic<bool> boss{false}, sting{false}; } sh;

struct Synth {
    Rng r; double t = 0; int step = -1, bar = 0; float phase = 0; float lv[5]{}; int cur = 0; float trackFade = 1; float kE = 0, kP = 0, sE = 0, hE = 0, bE = 0, bP = 0, bF = 55, bL = 0, aE = 0, aP = 0, aF = 220, lE = 0, lP = 0, lF = 220, pP[6]{}, pF[3]{110, 130, 165}, pL = 0, pL2 = 0, sL = 0, hH = 0; vector<float> dl = vector<float>(SR * 2, 0.f); size_t di = 0; float outL = 0, outR = 0, rn1 = 0, rn2 = 0, cr = 0, tr = 0, wn = 0, stE = 0, stP[3]{};
    float note(const Track& T, int deg, int oct) { int o = deg >= 0 ? deg / 7 : (deg - 6) / 7, d = deg - o * 7; return T.root * std::pow(2.f, (T.scale[d] + 12 * (o + oct)) / 12.f); }
    void frame(float& L, float& R) {
        const Track& T = TR[cur]; float in = sh.inten, slow = sh.slow; bool boss = sh.boss; if (sh.track != cur) { trackFade -= 1.f / (SR * .8f); if (trackFade <= 0) { cur = sh.track; step = -1; phase = 0; bar = 0; trackFade = 0; } } else trackFade = std::min(1.f, trackFade + 1.f / (SR * 1.2f));
        float bpm = T.bpm * (1 + .06f * (in > .8f)) * (1 - .45f * slow); float tgt[5] = {1, sat(in * 5 - .3f), sat(in * 5 - 1.4f), sat(in * 5 - 2.3f), boss ? 1.f : sat(in * 5 - 3.6f)}; for (int i = 0; i < 5; i++) lv[i] += (tgt[i] - lv[i]) * .00003f;
        phase += bpm / 60 * 4 / SR; int s16 = int(phase); float sw = (s16 & 1) ? T.swing : 0;
        if (s16 != step && phase - s16 >= sw) {
            step = s16; int q = step & 15; if (q == 0) bar++; int ch = T.chords[(bar / 2) & 3]; if (boss) ch += (bar & 2) ? 1 : 0; for (int i = 0; i < 3; i++) pF[i] = note(T, ch + i * 2, 2);
            if (T.kick >> q & 1 || (boss && q % 4 == 0)) { kE = 1; kP = 0; } if (T.snare >> q & 1 || (in > .9f && q == 14 && r.chance(.5f))) sE = 1; if (T.hat >> q & 1 || in > .85f) hE = r.r(.5f, 1); if (T.bass >> q & 1) { bE = 1; bF = note(T, ch + (q == 11 ? 4 : q == 14 ? 6 : 0), 0); }
            aE = 1; aF = note(T, ch + T.arp[q & 7], 3); if ((q == 0 || q == 6 || (q == 10 && (bar & 1))) && lv[4] > .05f) { lE = 1; lF = note(T, ch + pick<int>({0, 2, 4, 1, 6, 4}, r.i(6)), 3); }
        }
        // drums
        kE *= .99988f; kP += (42 + 130 * std::pow(kE, 14.f)) / SR; float k = std::sin(kP * 2 * PI) * std::pow(kE, 3.f) * lv[2]; sE *= .9997f; float nz = r.f() * 2 - 1; sL += .35f * (nz - sL); float sn = (sL * .8f + std::sin(phase * 700) * .12f) * std::pow(sE, 5.f) * lv[2]; hE *= .9990f; hH += .6f * (nz - hH); float ht = (nz - hH) * hE * hE * lv[1] * .5f;
        // bass: driven saw through a moving low-pass
        bE *= .99991f; bP += bF / SR; if (bP > 1) bP -= 1; float saw = bP * 2 - 1, cut = .02f + .10f * bE * bE * (.4f + in); bL += cut * (saw - bL); float bs = std::tanh(bL * (1.5f + T.dirt * 4 * (boss ? 1.6f : 1))) * std::pow(bE, 1.3f) * lv[1];
        // arp + delay
        aE *= .99968f; aP += aF / SR; if (aP > 1) aP -= 1; float ar = (aP < .5f ? 1.f : -1.f) * aE * aE * .62f * lv[3]; lE *= .99995f; lP += lF * (1 + .004f * std::sin(float(t) * 33)) / SR; if (lP > 1) lP -= 1; float ld = (std::fabs(lP * 2 - 1) * 2 - 1 + .4f * (lP < .3f)) * lE * lE * .6f * lv[4];
        size_t dn = size_t(SR * 60 / bpm * .75f); float de = dl[(di + dl.size() - std::min(dn, dl.size() - 1)) % dl.size()]; dl[di] = ar * .8f + ld * .7f + de * .42f; di = (di + 1) % dl.size();
        // pad: six detuned saws
        float pd = 0; for (int i = 0; i < 6; i++) { pP[i] += pF[i % 3] * (i < 3 ? 1.003f : .997f) / SR; if (pP[i] > 1) pP[i] -= 1; pd += pP[i] * 2 - 1; } float pc = .05f + .03f * std::sin(float(t) * .21f) + .07f * in; pL += pc * (pd - pL); pL2 += pc * (pL - pL2); float pump = 1 - .55f * std::pow(kE, 4.f) * lv[2]; float pa = pL2 * .26f * pump;
        if (sh.sting.exchange(false)) { stE = 1; } stE *= .99997f; float st = 0; if (stE > .01f) for (int i = 0; i < 3; i++) { stP[i] += pF[i] * 2 / SR; st += std::sin(stP[i] * 2 * PI) * stE * .1f; }
        float dry = k * .85f + sn * .8f + ht * .8f + bs * .4f; float ml = dry + ar * .3f + ld * .5f + de * .42f + pa * (.7f + .3f * std::sin(float(t) * .5f)) + st, mr = dry + ar * .5f + ld * .5f + de * .3f + pa * (.7f - .3f * std::sin(float(t) * .5f)) + st; float mv = sh.vol * trackFade * .5f;
        // ambience
        float n2 = r.f() * 2 - 1; rn1 += .35f * (nz - rn1); rn2 += .35f * (n2 - rn2); float rn = sh.rain * .11f, cr0 = .06f * (nz - cr); cr += cr0; float crowd = cr * sh.crowd * (.8f + .5f * std::sin(float(t) * 1.7f) * std::sin(float(t) * 2.9f)) * .5f; tr += .004f * (n2 - tr); float tf = tr * sh.traffic * 3.2f * (.5f + .5f * std::sin(float(t) * .17f) * std::sin(float(t) * .071f)); wn += (.01f + .008f * std::sin(float(t) * .31f)) * (nz - wn); float w = wn * sh.wind * 1.6f; float av = sh.amb;
        L = ml * mv + (rn1 * rn + crowd + tf + w) * av; R = mr * mv + (rn2 * rn + crowd * .9f + tf * .8f + w * 1.1f) * av;
        float lp = mix(1.f, .055f, slow); outL += lp * (L - outL); outR += lp * (R - outR); L = std::tanh(outL * 1.1f); R = std::tanh(outR * 1.1f); t += 1.0 / SR; if (phase > 4096) { phase -= 4096; step = int(phase); }
    }
};
Synth synth;
void callback(void* buf, unsigned n) { float* o = (float*)buf; for (unsigned i = 0; i < n; i++) synth.frame(o[i * 2], o[i * 2 + 1]); }
}  // namespace

void Audio::init() {
    InitAudioDevice(); if (!IsAudioDeviceReady()) { TraceLog(LOG_WARNING, "AUDIO: no device, running silent"); return; }
    synthAll(); for (auto& b : bank) { size_t n = b.size(); for (size_t i = 0; i < n; i++) for (int k = 0; k < (n > 2 ? 2 : 4); k++) b.push_back(LoadSoundAlias(b[i])); }                    // aliases allow overlapping playback
    SetAudioStreamBufferSizeDefault(2048); stream = LoadAudioStream(SR, 32, 2); SetAudioStreamCallback(stream, callback); PlayAudioStream(stream); ready = true;
}
void Audio::shutdown() { if (!ready) return; ready = false; StopAudioStream(stream); UnloadAudioStream(stream); CloseAudioDevice(); }
void Audio::update(float dt) {
    if (!ready) return; SetMasterVolume(master); sh.track = std::clamp(wantTrack, 0, 10); sh.inten = intensity; sh.vol = music; sh.slow = slow; sh.boss = boss; sh.rain = rain; sh.crowd = crowd; sh.traffic = traffic; sh.wind = wind; sh.amb = fx; if (sting) { sh.sting = true; sting = false; }
}
void Audio::play(Snd s, float v, float p, float pan) {
    if (!ready || v * fx < .01f || bank[s].empty()) return; auto& b = bank[s]; int n = int(b.size()), k = rng.i(n); for (int i = 0; i < n && IsSoundPlaying(b[size_t(k)]); i++) k = (k + 1) % n;
    Sound& q = b[size_t(k)]; SetSoundVolume(q, clampf(v * fx, 0, 1)); SetSoundPitch(q, clampf(p * mix(1.f, .55f, slow), .25f, 3)); SetSoundPan(q, clampf(1 - pan, 0, 1)); PlaySound(q);
}
void Audio::at(Snd s, V2 p, float v, float pi) { float d = dist(p, ear); if (d > 620) return; float k = 1 - d / 620; play(s, v * k * k, pi, .5f + clampf((p.x - ear.x) / 640, -.4f, .4f)); }
bool renderMusic(int track, float in, bool boss, float sec, const char* path) {
    sh.track = track; sh.inten = in; sh.boss = boss; sh.vol = .7f; sh.amb = .85f; auto y = std::make_unique<Synth>(); y->cur = track; vector<float> v(size_t(sec * SR) * 2); for (size_t i = 0; i < v.size() / 2; i++) y->frame(v[i * 2], v[i * 2 + 1]);
    Wave w{unsigned(v.size() / 2), SR, 32, 2, v.data()}; Wave c = WaveCopy(w); WaveFormat(&c, SR, 16, 2); bool ok = ExportWave(c, path); UnloadWave(c); return ok;
}
