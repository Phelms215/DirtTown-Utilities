#include "inside.h"
#include <cmath>

namespace game {
size_t Machines(uintptr_t site) {
    if (!B) return 0;
    const uint64_t n = At<uint64_t>(site + B->machines + 8);
    return n < 100000 ? (size_t)n : 0;
}
uintptr_t Machine(uintptr_t site, size_t i) { return i < Machines(site) ? At<uintptr_t>(At<uintptr_t>(site + B->machines) + i * 8) : 0; }
bool Name(uintptr_t machine, char* out, int n) { return machine && ml->MachineName(machine, out, n) && *out; }
bool Where(uintptr_t machine, double xyz[3]) {
    if (!B || !machine) return false;
    alignas(32) double c[4] = {};                                  // the getter writes four
    __try { (*(void* (***)(double*, uintptr_t))machine)[B->pos_slot](c, machine); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    memcpy(xyz, c, 3 * sizeof(double));
    return std::isfinite(c[0]) && std::isfinite(c[1]) && std::isfinite(c[2]);
}
bool Yaw(uintptr_t site, size_t i, float* yaw) {                   // from the pose the game keeps for drawing: its forward direction
    if (!B || i >= At<uint64_t>(site + B->poses + 8)) return false;
    float f[3];
    __try { memcpy(f, (void*)(At<uintptr_t>(site + B->poses) + i * POSE + 0x40), sizeof f); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    if (!(std::fabs(std::hypot(f[0], f[1], f[2]) - 1) < .01f)) return false;
    *yaw = std::atan2(f[0], f[2]);
    return true;
}

struct Covers { float e[4]; uint64_t pad; uintptr_t from, to, end; };
static bool FootprintBody(uintptr_t site, size_t i, float e[4]) {
    Covers f{};
    const bool ok = Fn<bool (*)(uintptr_t, uint64_t, uint64_t, void*)>(B->foot)(site, i, 0, &f);
    if (f.from) Fn<void (*)(uintptr_t, uint64_t)>(B->free_sized)(f.from, f.end - f.from);
    memcpy(e, f.e, sizeof f.e);
    return ok;
}
bool Footprint(uintptr_t site, size_t i, float e[4]) {
    if (!B || !Machine(site, i)) return false;
    __try { return FootprintBody(site, i, e); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// The game takes a recovery fee for a machine that was moved. Ours to send away costs nothing: the fee is 0 while our own call runs.
static void SendFree(uintptr_t site, size_t i, Text* why) {
    float& fee = At<float>(site + B->recovery);
    const float was = fee;
    if (!(was >= 0 && was < 1e6f)) { ml->Log(mod, "the recovery fee is not where it was expected: nothing is sent back"); return; }
    __try { fee = 0; Fn<int (*)(uintptr_t, int, void*)>(B->send_back)(site, (int)i, why); } __finally { fee = was; }
}
bool SendBack(uintptr_t site, size_t i) {
    const uintptr_t m = Machine(site, i);
    if (!B || !m) return false;
    Text why{ nullptr, 0, {} };
    why.p = why.buf;
    __try {
        SendFree(site, i, &why);
        if (why.p != why.buf) Fn<void (*)(uintptr_t, uint64_t)>(B->free_sized)((uintptr_t)why.p, *(uint64_t*)why.buf + 1);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return Machine(site, i) != m;
}
bool Make(uintptr_t site, const char* item, const double at[3], double yaw, uintptr_t* machine) {
    if (!B || !std::isfinite(at[0] + at[1] + at[2] + yaw)) return false;
    const Text t = Str(item);
    __try {
        const int i = Fn<int (*)(uintptr_t, const Text*)>(B->make)(site, &t);
        *machine = i >= 0 ? Machine(site, (size_t)i) : 0;
        if (!*machine) return false;
        // it must be the player's, or the game will neither send it back nor list it
        Fn<void (*)(uintptr_t, uint64_t, int)>(B->give)(site, (uint64_t)i, At<int>(site + B->player));
        alignas(32) const double p[4] = { at[0], at[1], at[2], at[2] };
        Fn<void (*)(uintptr_t, uint64_t, const double*, float, void*)>(B->place_at)(site, (uint64_t)i, p, (float)yaw, nullptr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { ml->Log(mod, "making %s failed", item); return false; }
}
}
