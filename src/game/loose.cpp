#include "inside.h"
#include <cmath>
#include <vector>

// Rocks are 0x480 bytes each, side by side: +0 its body, +0x10 its half size, +0x28 its weight, +0x2C its material, +0x80 how many corners
namespace game {
struct Points { const float* p; uint64_t n, room; };
constexpr uint64_t CORNERS = 24;                                   // of ours. A real rock has another number

size_t Rocks(uintptr_t site) { return B ? (size_t)At<uint64_t>(site + B->rocks + 8) : 0; }
static uintptr_t Rock(uintptr_t site, size_t i) { return i < Rocks(site) ? At<uintptr_t>(site + B->rocks) + i * ROCK : 0; }
static bool Ours(uintptr_t r, const Half& h) {
    if (!r || At<int>(r) == -1 || At<uint64_t>(r + 0x80) != CORNERS) return false;
    const float* e = &At<float>(r + 0x10);
    return std::fabs(e[0] - h.x) < 5e-4f && std::fabs(e[1] - h.y) < 5e-4f && std::fabs(e[2] - h.z) < 5e-4f;
}
bool IsPiece(uintptr_t site, size_t i, const Half& h) { return Ours(Rock(site, i), h); }
void Pieces(uintptr_t site, std::vector<size_t>* out) {
    out->clear();
    const size_t n = Rocks(site);
    const uintptr_t first = Rock(site, 0);
    for (size_t i = 0; i < n; i++) if (const uintptr_t r = first + i * ROCK; At<uint64_t>(r + 0x80) == CORNERS && At<int>(r) != -1) out->push_back(i);
}
bool RockHalf(uintptr_t site, size_t i, Half* out) {
    const uintptr_t r = Rock(site, i);
    if (!r || At<int>(r) == -1) return false;
    memcpy(out, &At<float>(r + 0x10), sizeof *out);
    return std::isfinite(out->x + out->y + out->z);
}
bool RockAt(uintptr_t site, size_t i, Pose* out) {
    const uintptr_t r = Rock(site, i);
    if (!r || At<int>(r) == -1) return false;
    alignas(32) Pose p{};
    __try {
        Fn<void (*)(Pose*, uintptr_t, uint32_t)>(B->body_at)(&p, site + B->physics, At<uint32_t>(r));
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    *out = p;
    return std::isfinite(p.at[0]) && std::isfinite(p.at[1]) && std::isfinite(p.at[2]);
}
bool RockGo(uintptr_t site, size_t i, const float speed[3]) {
    const uintptr_t r = Rock(site, i);
    if (!r || At<int>(r) == -1 || !std::isfinite(speed[0] + speed[1] + speed[2])) return false;
    alignas(16) const float v[4] = { speed[0], speed[1], speed[2], speed[2] };
    __try {
        Fn<void (*)(uintptr_t, uint32_t, const float*)>(B->body_speed)(site + B->physics, At<uint32_t>(r), v);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return true;
}
static uintptr_t Arms(uintptr_t site) { return B->arms ? At<uintptr_t>(site + B->arms) : site; }
int Carried(uintptr_t site) {
    if (!B || !Arms(site)) return -1;
    const int body = At<int>(Arms(site) + B->carried);
    if (body == -1) return -1;
    for (size_t i = 0; i < Rocks(site); i++) if (At<int>(Rock(site, i)) == body) return (int)i;
    return -1;
}
Grip& HeldBy(uintptr_t site) { return At<Grip>(Arms(site) + B->grip); }
// The game has a list of the carried piece's corners for the arms alone, and keeps the palms off the box they make. It makes a new one
// each time something is lifted.
void HandsOnIt(uintptr_t site) {
    if (!B || !site || !Arms(site)) return;
    const uintptr_t list = Arms(site) + B->grip + sizeof(Grip);
    float* c = At<float*>(list);
    const uint64_t n = At<uint64_t>(list + 8);
    if (!c || n > 256) return;
    for (uint64_t i = 0; i < n; i++, c += 4) for (int k = 0; k < 2; k++) c[k] = std::fmin(std::fmax(c[k], -.01f), .01f);
}
void HoldOn(uintptr_t site, bool on) {
    constexpr float FAR_OFF = 1.5;
    static float was = 0;
    if (!B || !site || !Arms(site)) return;
    float& hold = At<float>(site + B->hold);
    if (uint8_t& squat = At<uint8_t>(Arms(site) + B->squat); on && squat == 1) squat = 0;
    if (on && hold > .01f && hold < FAR_OFF) { was = hold; hold = FAR_OFF; }
    else if (!on && was > 0 && hold == FAR_OFF) hold = was;
}

// ---- making one
// What it is made of only sets how it slides and sounds. Its weight is made up for below
static int Stone(uintptr_t site) {
    const uintptr_t list = At<uintptr_t>(site + B->materials);
    const uint64_t n = At<uint64_t>(site + B->materials + 8);
    for (size_t i = 0; i < Rocks(site); i++) if (const int m = At<int>(Rock(site, i) + 0x2C); m >= 0 && (uint64_t)m < n) return m;
    int best = -1; float most = 0;
    for (uint64_t i = 0; i < n; i++) if (const float d = At<float>(list + i * MATERIAL + 0xBC); d > most) { most = d; best = (int)i; }
    return best;
}
static uint32_t FirstNumber() {                                    // the game wants a number it has not seen this session: each mod has its own range
    uint32_t h = 2166136261u;
    for (const char* c = mod; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u;
    return 0x70000000u + ((h & 0x7FF) << 16);
}
// On its own, because what can fail inside the game may not share a function with C++ objects
static bool MakeRock(uintptr_t site, uint32_t number, const double* at, const float* turn, const float* half, int stone, const Points* pts) {
    using Make = void (*)(uintptr_t, uint32_t, const double*, const float*, const float*, int, int, const Points*, float);
    __try {
        Fn<Make>(B->rock_make)(site, number, at, turn, half, stone, 0, pts, 0);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// The game reaches for a rock's corners from 60 cm away, so a long piece needs some all along it. Each ring is a hair wider
// towards the middle, or the hull would drop the ones in between. The game keeps 1/127 of the size.
static const float ALONG[6] = { -1, -.6f, -.2f, .2f, .6f, 1 }, WIDE[6] = { 124, 126, 127, 127, 126, 124 };
bool AddPiece(uintptr_t site, const Half& h, float kg, const double at[3], float yaw) {
    static const float box[4][2] = { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
    return AddBar(site, h, box, kg, at, yaw);
}
bool AddBar(uintptr_t site, const Half& h, const float cross[4][2], float kg, const double at[3], float yaw) {
    if (!B) return false;
    static uint32_t number = FirstNumber();
    const size_t before = Rocks(site);
    const int stone = Stone(site);
    if (stone < 0) return false;

    alignas(16) float corners[CORNERS][4] = {};
    for (int i = 0; i < (int)CORNERS; i++) {
        float* c = corners[i]; const int ring = i / 4;
        c[0] = cross[i % 4][0] * h.x * WIDE[ring] / 127;
        c[1] = cross[i % 4][1] * h.y * WIDE[ring] / 127;
        c[2] = c[3] = h.z * ALONG[ring];
    }
    const Points pts{ &corners[0][0], CORNERS, CORNERS };
    alignas(32) const double p[4] = { at[0], at[1], at[2], at[2] };
    alignas(16) const float q[4] = { 0, std::sin(yaw / 2), 0, std::cos(yaw / 2) }, half[4] = { h.x, h.y, h.z, h.z };

    // The routine always makes stone. The density is ours for the length of the call, and the rock's own factor keeps the weight
    // right when a save is loaded
    float& density = At<float>(site + B->density);
    const float stone_kg = 8 * h.x * h.y * h.z * At<float>(At<uintptr_t>(site + B->materials) + stone * MATERIAL + 0xBC) * density;
    if (!(stone_kg > 0)) return false;
    const float was = density, factor = kg / stone_kg;
    density = was * factor;
    const bool made = MakeRock(site, number++, p, q, half, stone, &pts);
    density = was;
    if (!made) { ml->Log(mod, "making a loose piece failed"); return false; }
    if (Rocks(site) != before + 1) return false;
    At<float>(Rock(site, before) + 0xB0) = factor;
    return true;
}
bool RemoveRock(uintptr_t site, size_t i) {
    if (!Rock(site, i)) return false;
    const size_t before = Rocks(site);
    __try {
        if (Carried(site) == (int)i) Fn<void (*)(uintptr_t, const char*)>(B->rock_drop)(site, "it is put away");
        Fn<void (*)(uintptr_t, uint64_t)>(B->rock_remove)(site, i);
    } __except (EXCEPTION_EXECUTE_HANDLER) { ml->Log(mod, "removing a loose piece failed"); return false; }
    return Rocks(site) + 1 == before;
}

// ---- lifting
static void Lift(uintptr_t site) {                                 // as the player's own key does
    __try { Fn<void (*)(uintptr_t)>(B->lift)(site); } __except (EXCEPTION_EXECUTE_HANDLER) { ml->Log(mod, "lifting failed"); }
}
// The game takes what is nearest to the chest and passes over what is too heavy. For this one call everything else is.
bool LiftThis(uintptr_t site, size_t i) {
    if (!B || !Rock(site, i) || Carried(site) >= 0) return false;
    const size_t n = Rocks(site);
    const uintptr_t first = Rock(site, 0);
    static std::vector<float> kg; kg.resize(n);
    for (size_t k = 0; k < n; k++) {
        float& w = At<float>(first + k * ROCK + 0x28);
        kg[k] = w;
        if (k != i) w = 1e30f;
    }
    Lift(site);
    if (Rocks(site) == n && Rock(site, 0) == first) for (size_t k = 0; k < n; k++) At<float>(first + k * ROCK + 0x28) = kg[k];
    else ml->Log(mod, "the loose pieces moved while one was lifted");
    return Carried(site) == (int)i;
}

// ---- a thin piece that settled a little into gravel is held by thousands of newtons in the game's count, and it lifts nothing that is held
// by more than 1000. A piece of ours comes out as long as some of it shows. One that is covered must be dug out
static bool (*orig_stuck)(uintptr_t, uintptr_t, const Pose*, float*);
static bool Shows(uintptr_t site, const Half& h, const Pose& p) {
    for (int i = 0; i < 27; i++) {                                 // corners, middles of the edges and of the sides
        const float a = (float)(i % 3 - 1) * h.x * .9f, b = (float)(i / 3 % 3 - 1) * h.y, c = (float)(i / 9 - 1) * h.z * .9f;
        const double x = p.at[0] + p.x[0] * a + p.y[0] * b + p.z[0] * c, y = p.at[1] + p.x[1] * a + p.y[1] * b + p.z[1] * c, z = p.at[2] + p.x[2] * a + p.y[2] * b + p.z[2] * c;
        if (y > Ground(site, x, z) + .01) return true;
    }
    return false;
}
static bool Stuck(uintptr_t site, uintptr_t rock, const Pose* at, float* newtons) {
    if (!orig_stuck(site, rock, at, newtons)) return false;
    __try {
        if (At<uint64_t>(rock + 0x80) != CORNERS) return true;
        Half h;
        memcpy(&h, &At<float>(rock + 0x10), sizeof h);
        return !Shows(site, h, *at);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return true; }
}
bool HookStuck() { return ml->HookCall(mod, B->stuck.site, B->stuck.target, (void*)&Stuck, (void**)&orig_stuck) != 0; }

// ---- the game's prompt: "pick up the rock"
struct Called { Half half; char word[5]; };
static std::vector<Called> called;
static Text* (*orig_prompt)(Text*, uintptr_t, const Text*);
void CallPiece(const Half& h, const char* four) {
    if (strlen(four) != 4) return;
    called.push_back({ h, {} });
    memcpy(called.back().word, four, 5);
}
static void Reword(Text* t, uintptr_t site) {
    __try {
        if (!t->n || called.empty()) return;
        const int in_arms = Carried(site);
        const char* why;
        const auto choose = Fn<uintptr_t (*)(uintptr_t, void*, const char**)>(B->lift_choose);
        const uintptr_t r = in_arms >= 0 ? Rock(site, (size_t)in_arms) : choose(site, nullptr, &why);
        for (const Called& c : called) if (Ours(r, c.half)) {
            if (char* at = (char*)strstr(t->p, "the rock")) memcpy(at + 4, c.word, 4);
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static Text* Prompt(Text* out, uintptr_t site, const Text* key) {
    Text* t = orig_prompt(out, site, key);
    Reword(out, site);
    return t;
}
bool HookPrompt() { return ml->HookCall(mod, B->prompt.site, B->prompt.target, (void*)&Prompt, (void**)&orig_prompt) != 0; }
}
