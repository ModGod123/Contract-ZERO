// save_system.cpp - plain-text key=value profile with a checksum, atomic replace and a rolling backup.
#include "progression.hpp"
#include "cheats.hpp"
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
namespace fs = std::filesystem;

string saveDirOverride;
string saveDir() {
    static string d; if (!saveDirOverride.empty()) { std::error_code e; fs::create_directories(saveDirOverride, e); return saveDirOverride; }
    if (!d.empty()) return d;
    vector<string> c{string(GetApplicationDirectory()) + "saves"}; if (const char* a = getenv("APPDATA")) c.push_back(string(a) + "/ContractZero"); if (const char* h = getenv("HOME")) c.push_back(string(h) + "/.contractzero"); c.push_back("saves");
    for (auto& p : c) { std::error_code e; fs::create_directories(p, e); std::ofstream t(p + "/.probe"); if (t.good()) { t.close(); fs::remove(p + "/.probe", e); return d = p; } }      // first writable wins: beside the exe, else per-user
    return d = ".";
}
static uint32_t fnv(const string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h; }

#define SETTINGS_FIELDS(X) X(resolution) X(fullscreen) X(vsync) X(fpsLimit) X(quality) X(lighting) X(shadows) X(effects) X(shake) X(zoom) X(master) X(music) X(fx) X(subtitles) X(highContrast) X(reduceFlash) X(bigText) X(aimAssist) X(toggleCrouch) X(hitMarkers) X(colorblind)

string serializeProfile(const Profile& p) {
    std::ostringstream o; o << "version=1\nmarks=" << p.marks << "\nunlocked=" << p.unlocked << "\ndone=" << p.done << "\nfolios=" << p.folios << "\noutfit=" << p.outfit << "\ndiff=" << p.diff << "\nending=" << p.ending << "\nstarted=" << p.started << "\ncheatPersist=" << p.cheatPersist << "\n";
    auto arr = [&](const char* k, auto& a) { o << k << "="; for (auto& v : a) o << +v << " "; o << "\n"; };
    arr("best", p.best); arr("grade", p.grade); arr("owned", p.owned); arr("loadout", p.loadout); arr("outfits", p.outfits); arr("up", p.up); arr("hiScore", p.hiScore); arr("hiWave", p.hiWave); arr("bind", p.bind);
    o << "mods="; for (auto& m : p.mods) o << m.handling << " " << m.reload << " " << m.capacity << " " << m.attach << " " << m.skin << " "; o << "\n";
#define X(f) o << "set." #f "=" << p.set.f << "\n";
    SETTINGS_FIELDS(X)
#undef X
    o << "cheats=" << p.cheats << "\n"; for (int i = 0; i < 4; i++) o << "preset" << i << "=" << p.preset[i] << "\n";
    return o.str();
}
bool deserializeProfile(const string& s, Profile& out) {
    Profile p; std::map<string, string> kv; std::istringstream i(s); for (string l; std::getline(i, l);) { size_t e = l.find('='); if (e != string::npos) kv[l.substr(0, e)] = l.substr(e + 1); }
    if (kv["version"] != "1") return false;
    auto num = [&](const char* k, auto& v) { auto it = kv.find(k); if (it != kv.end()) { std::istringstream q(it->second); double d; if (q >> d && std::isfinite(d)) v = std::remove_reference_t<decltype(v)>(d); } };
    auto arr = [&](const char* k, auto& a) { std::istringstream q(kv[k]); for (auto& v : a) { double d; if (q >> d && std::isfinite(d)) v = std::remove_reference_t<decltype(v)>(d); } };
    num("marks", p.marks); num("unlocked", p.unlocked); num("done", p.done); num("folios", p.folios); num("outfit", p.outfit); num("diff", p.diff); num("ending", p.ending); num("started", p.started); num("cheatPersist", p.cheatPersist);
    arr("best", p.best); arr("grade", p.grade); arr("owned", p.owned); arr("loadout", p.loadout); arr("outfits", p.outfits); arr("up", p.up); arr("hiScore", p.hiScore); arr("hiWave", p.hiWave); arr("bind", p.bind);
    { std::istringstream q(kv["mods"]); for (auto& m : p.mods) q >> m.handling >> m.reload >> m.capacity >> m.attach >> m.skin; }
#define X(f) num("set." #f, p.set.f);
    SETTINGS_FIELDS(X)
#undef X
    p.cheats = kv["cheats"]; for (int k = 0; k < 4; k++) p.preset[k] = kv[fmt("preset%d", k)];
    // never trust the file: clamp everything that is used as an index or a count
    p.marks = std::clamp(p.marks, 0, 9999999); p.unlocked = std::clamp(p.unlocked, 1, 10); p.outfit = std::clamp(p.outfit, 0, 5); p.diff = std::clamp(p.diff, 0, 3); p.outfits[0] = true; if (!p.outfits[p.outfit]) p.outfit = 0;
    for (auto& u : p.up) u = std::clamp(u, 0, UP_MAX); for (auto& g : p.grade) g = std::clamp(g, 0, 4); for (auto& m : p.mods) { m.handling = std::clamp(m.handling, 0, 3); m.reload = std::clamp(m.reload, 0, 3); m.capacity = std::clamp(m.capacity, 0, 3); m.attach &= AT_ALL; m.skin = std::clamp(m.skin, 0, 3); }
    for (int w : {int(W_FISTS), int(W_PISTOL), int(W_KNIFE), int(W_TKNIFE)}) p.owned[w] = true;
    auto fits = [&](int s, int w) { if (w < 0 || w >= W_COUNT || !p.owned[w]) return false; WId i = WId(w); return s == 0 ? isSidearm(i) : s == 1 ? isLong(i) || w == W_FISTS : s == 2 ? isMelee(i) : isThrow(i); }; static const int DEF[4] = {W_PISTOL, W_FISTS, W_KNIFE, W_TKNIFE}; for (int k = 0; k < 4; k++) if (!fits(k, p.loadout[k])) p.loadout[k] = DEF[k];
    Settings& t = p.set; t.resolution = std::clamp(t.resolution, 0, 6); t.fpsLimit = std::clamp(t.fpsLimit, 0, 5); for (int* q : {&t.quality, &t.lighting, &t.shadows, &t.effects}) *q = std::clamp(*q, 0, 2); t.colorblind = std::clamp(t.colorblind, 0, 3); t.shake = clampf(t.shake, 0, 1.5f); t.zoom = clampf(t.zoom, .7f, 1.6f); for (float* q : {&t.master, &t.music, &t.fx}) *q = sat(*q);
    for (int k = 0; k < A_COUNT; k++) if (p.bind[k] <= 0 || p.bind[k] > 1006) p.bind[k] = ACT_DEFAULT[k];
    out = p; return true;
}
static bool readFile(const string& path, Profile& p) {
    std::ifstream f(path, std::ios::binary); if (!f) return false; std::stringstream b; b << f.rdbuf(); string s = b.str(); size_t k = s.rfind("checksum="); if (k == string::npos) return false;
    string body = s.substr(0, k); return strtoul(s.c_str() + k + 9, nullptr, 10) == fnv(body) && deserializeProfile(body, p);
}
bool saveProfile() {
    profile.cheats = profile.cheatPersist ? cheatsSerialize() : "";
    string dir = saveDir(), path = dir + "/profile.sav", tmp = path + ".tmp", body = serializeProfile(profile); std::error_code e;
    { std::ofstream f(tmp, std::ios::binary); if (!f) return false; f << body << "checksum=" << fnv(body) << "\n"; f.flush(); if (!f.good()) return false; }
    Profile chk; if (!readFile(tmp, chk)) return false;                          // verify before replacing anything
    if (Profile old; readFile(path, old)) fs::copy_file(path, path + ".bak", fs::copy_options::overwrite_existing, e);       // only a good file becomes the backup
    fs::rename(tmp, path, e); if (e) { fs::copy_file(tmp, path, fs::copy_options::overwrite_existing, e); std::error_code e2; fs::remove(tmp, e2); } return !e;
}
int loadProfile() {
    string path = saveDir() + "/profile.sav"; std::error_code e; bool exists = fs::exists(path, e); int r = 0; if (readFile(path, profile)) r = 1; else if (readFile(path + ".bak", profile)) r = 2; else if (exists) { fs::copy_file(path, path + ".corrupt", fs::copy_options::overwrite_existing, e); profile = Profile{}; r = 3; } else profile = Profile{};
    if (r == 1 || r == 2) if (profile.cheatPersist) cheatsDeserialize(profile.cheats);
    return r;
}
void resetProgress(bool keep) { Profile f; if (keep) { f.set = profile.set; for (int i = 0; i < A_COUNT; i++) f.bind[i] = profile.bind[i]; f.cheatPersist = profile.cheatPersist; f.cheats = profile.cheats; for (int i = 0; i < 4; i++) f.preset[i] = profile.preset[i]; } profile = f; saveProfile(); }
