#include "machine.h"
#include "machine_build.h"
#include "../../third_party/modloader/modloader.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <windows.h>

namespace machine {
static const MLApi* ml = nullptr;
static const char* mod = "";
static const MachineBuild* B = nullptr;                            // null while we are off

struct List { uintptr_t p; uint64_t n, room; };                    // the game's own
struct Word { uint64_t n; const char* p; };                        // its std::string_view
struct Face { uintptr_t table, m; void* world; const void* input; float dt; int pad[3]; };      // what the game hands to a script

template <class F> static F Fn(uint32_t rva) { return reinterpret_cast<F>(ml->game + rva); }
template <class F> static F Method(const Slot& s) { return Fn<F>(s.fn.rva); }
static Face FaceOf(uintptr_t m) { return { (uintptr_t)ml->game + B->face, m, nullptr, nullptr, 0, {} }; }

// ---- which one
static bool ReadGet(uintptr_t site, size_t i, uintptr_t* m, size_t* n) {
    __try {
        const List& l = At<List>(site + B->machines);
        *n = l.n < 100000 ? (size_t)l.n : 0;
        *m = i < *n ? At<uintptr_t>(l.p + i * 8) : 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
size_t Count(uintptr_t site) {
    uintptr_t m = 0; size_t n = 0;
    return B && site && ReadGet(site, 0, &m, &n) ? n : 0;
}
uintptr_t Get(uintptr_t site, size_t i) {
    uintptr_t m = 0; size_t n = 0;
    return B && site && ReadGet(site, i, &m, &n) ? m : 0;
}
bool Is(uintptr_t m, const char* item) {
    char name[128] = "";
    const size_t k = strlen(item);
    if (!B || !m || !k || !ml->MachineName(m, name, sizeof name)) return false;
    auto word = [](char c) { return c == '_' || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
    for (const char* at = name; (at = strstr(at, item)) != nullptr; at++) {
        if (at > name && word(at[-1]) && !(at - name == 10 && !strncmp(name, "delivered_", 10))) continue;      // the loader's spawner puts that before it
        const char* end = at + k;
        if (*end == '_' && end[1]) for (end++; *end >= '0' && *end <= '9';) end++;
        if (!*end) return true;
    }
    return false;
}
uintptr_t Find(uintptr_t site, const char* item, int nth) {
    for (size_t i = 0, n = Count(site); i < n; i++)
        if (const uintptr_t m = Get(site, i); m && Is(m, item) && nth-- == 0) return m;
    return 0;
}
uintptr_t Driven(uintptr_t site) {
    char name[128] = "";
    const uintptr_t m = B && site ? ml->Controlled(site) : 0;
    return m && ml->MachineName(m, name, sizeof name) && strncmp(name, "walker", 6) ? m : 0;
}

// ---- the names in the item's file
constexpr uint64_t MOST = 4096;
constexpr size_t PUMPED = 0x94, BY_HAND = 0xE8, HAS_RAM = 0xF0;      // of a joint's row
constexpr size_t PRESS = 0x41, VALUE = 0xC8, TOGGLE = 0xCC, CHANNEL = 0xD0;      // of a lever's
struct Rows { uint32_t list; size_t size, name; };
static Rows RowsOf(Kind k) {                                       // a [[ram]] is kept in the row of its joint
    switch (k) {
    case BODY:  return { B->spec_bodies, 0x1D0, 0 };
    case JOINT: return { B->spec_joints, 0x100, 0 };
    case LEVER: return { B->spec_levers, B->lever_size, 0 };
    default:    return { B->spec_joints, 0x100, 0x70 };
    }
}
static uintptr_t Row(uintptr_t m, Kind k, int i) {                 // these three fault on a bad machine: call them guarded
    const Rows r = RowsOf(k);
    const uintptr_t s = At<uintptr_t>(m + B->spec);
    const uint64_t n = At<uint64_t>(s + r.list + 8);
    return i >= 0 && n < MOST && (uint64_t)i < n ? At<uintptr_t>(s + r.list) + (size_t)i * r.size : 0;
}
static bool Counts(uintptr_t row, Kind k) { return k != RAM || At<uint8_t>(row + HAS_RAM); }
static int Index(uintptr_t m, Kind k, const char* name) {
    const size_t len = strlen(name), at = RowsOf(k).name;
    for (int i = 0;; i++) {
        const uintptr_t row = Row(m, k, i);
        if (!row) return -1;
        if (Counts(row, k) && At<uint64_t>(row + at + 8) == len && !memcmp(At<const char*>(row + at), name, len)) return i;
    }
}
static bool ReadName(uintptr_t m, Kind k, int i, char* out, int n) {
    __try {
        for (int j = 0;; j++) {
            const uintptr_t row = Row(m, k, j);
            if (!row) return false;
            if (!Counts(row, k) || i-- > 0) continue;
            const uintptr_t at = row + RowsOf(k).name;
            const uint64_t len = std::min<uint64_t>(At<uint64_t>(at + 8), (uint64_t)n - 1);
            memcpy(out, At<const char*>(at), (size_t)len);
            out[len] = 0;
            return true;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { *out = 0; return false; }
}
bool NameOf(uintptr_t m, Kind k, int i, char* out, int n) {
    if (n > 0) *out = 0;
    return B && m && i >= 0 && n > 1 && ReadName(m, k, i, out, n);
}
bool Has(uintptr_t m, Kind k, const char* name) {
    if (!B || !m) return false;
    __try { return Index(m, k, name) >= 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// ---- reading
bool Joint(uintptr_t m, const char* name, double* out) {
    *out = 0;
    if (!B || !m) return false;
    __try {
        const int i = Index(m, JOINT, name);
        if (i < 0) return false;
        const Face f = FaceOf(m);
        const double v = Method<double (*)(const Face*, int)>(B->joint)(&f, i);
        if (!std::isfinite(v)) return false;
        *out = v;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool Body(uintptr_t m, const char* name, Part* out) {
    *out = {};
    if (!B || !m) return false;
    __try {
        const int i = Index(m, BODY, name);
        if (i < 0 || (uint64_t)i >= At<uint64_t>(m + B->parts + 8)) return false;
        const uintptr_t p = At<uintptr_t>(m + B->parts) + (size_t)i * 0x100;
        memcpy(out->left, (void*)(p + 0x20), sizeof out->left);
        memcpy(out->up, (void*)(p + 0x30), sizeof out->up);
        memcpy(out->forward, (void*)(p + 0x40), sizeof out->forward);
        memcpy(out->at, (void*)(p + 0x60), sizeof out->at);
        return std::isfinite(out->at[0] + out->at[1] + out->at[2]) && std::fabs(std::hypot(out->up[0], out->up[1], out->up[2]) - 1) < .01f;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void Place(const Part& p, const double v[3], double out[3]) {
    for (int k = 0; k < 3; k++) out[k] = p.at[k] + p.left[k] * v[0] + p.up[k] * v[1] + p.forward[k] * v[2];
}
bool Lever(uintptr_t m, const char* name, double* out) {
    *out = 0;
    if (!B || !m) return false;
    __try {
        const Face f = FaceOf(m);
        const Word w{ strlen(name), name };
        double v = 0; bool press = false;
        if (!Method<bool (*)(const Face*, const Word*, double*, bool*)>(B->lever)(&f, &w, &v, &press) || !std::isfinite(v)) return false;
        *out = v;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool Occupied(uintptr_t m) {
    if (!B || !m) return false;
    __try {
        const Face f = FaceOf(m);
        return Method<bool (*)(const Face*)>(B->occupied)(&f);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// ---- what waits for the machine's own step. That may run on another thread than ours
constexpr int WATCHED = 64, RAMS = 32, KEEP = 2;                   // KEEP: steps an ask is good for, so that one tick may come late
constexpr ULONGLONG STALE = 250;                                   // ms: older than this it is from before a pause, or from a machine that is gone
struct Ask { int ram, left; float ask, rate; ULONGLONG at; };
struct Watch {
    uintptr_t m, spec;
    ULONGLONG heard;
    int steps, rams;
    double speed;
    const void* input;                                             // of the step it is taking. null: not seen yet
    uint32_t down, pressed;                                        // a bit for each lever
    Ask ram[RAMS];
};
static Watch watch[WATCHED];
static std::atomic<int> watched{ 0 };
static SRWLOCK lock = SRWLOCK_INIT;
struct Locked { Locked() { AcquireSRWLockExclusive(&lock); } ~Locked() { ReleaseSRWLockExclusive(&lock); } };

static bool SpecOf(uintptr_t m, uintptr_t* s) {
    __try { *s = At<uintptr_t>(m + B->spec); return *s != 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static Watch* Look(uintptr_t m) {                                  // under the lock
    uintptr_t s;
    if (!SpecOf(m, &s)) return nullptr;
    const ULONGLONG now = GetTickCount64();
    const int n = watched.load();
    Watch* to = nullptr;
    for (int i = 0; i < n; i++) {
        Watch& w = watch[i];
        if (w.m == m && w.spec == s) { w.heard = now; return &w; }
        if (w.m == m) { to = &w; break; }                          // another machine stands at that address now
        if (now - w.heard > 2000) to = &w;
    }
    if (!to) {
        if (n == WATCHED) return nullptr;
        to = &watch[n];
        watched = n + 1;
    }
    *to = {};
    to->m = m; to->spec = s; to->heard = now;
    return to;
}
static bool FindIndex(uintptr_t m, Kind k, const char* name, int* i, uintptr_t* row) {
    __try {
        *i = Index(m, k, name);
        *row = Row(m, k, *i);
        return *row != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool Byte(uintptr_t at, bool otherwise) { __try { return At<uint8_t>(at) != 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return otherwise; } }

bool Pressed(uintptr_t m, const char* name) {
    int i; uintptr_t row;
    if (!B || !m || !FindIndex(m, LEVER, name, &i, &row) || i > 31 || !Byte(row + PRESS, false)) return false;
    const Locked l;
    Watch* w = Look(m);
    if (!w || !(w->pressed >> i & 1)) return false;
    w->pressed &= ~(1u << i);
    return true;
}
double Speed(uintptr_t m) {
    if (!B || !m) return 0;
    const Locked l;
    const Watch* w = Look(m);
    return w ? w->speed : 0;
}
int Steps(uintptr_t m) {
    if (!B || !m) return 0;
    const Locked l;
    const Watch* w = Look(m);
    return w ? w->steps : 0;
}
bool Ram(uintptr_t m, const char* name, float ask, float rate) {
    int i; uintptr_t row;
    if (!B || !m || !std::isfinite(ask) || !std::isfinite(rate) || !FindIndex(m, RAM, name, &i, &row)) return false;
    if (!(Byte(row + PUMPED, false) || Byte(row + BY_HAND, false)) || Byte(m + B->copy, true)) return false;
    const Locked l;
    Watch* w = Look(m);
    if (!w) return false;
    int k = 0;
    while (k < w->rams && w->ram[k].ram != i) k++;
    if (k == RAMS) return false;
    if (k == w->rams) w->rams++;
    w->ram[k] = { i, KEEP, std::clamp(ask, -1.f, 1.f), rate < 0 ? -1.f : std::min(rate, 1.f), GetTickCount64() };
    return true;
}

// ---- in the machine's step, after its script and before the game reads the lists
static void Drive(uintptr_t m, const Ask& a) {
    const uint64_t n = At<uint64_t>(m + B->joints);
    if (n >= MOST || (uint64_t)a.ram >= n) return;
    List &ask = At<List>(m + B->ask), &rate = At<List>(m + B->rate), &asked = At<List>(m + B->asked);
    const List& loose = At<List>(m + B->loose);
    if (asked.n != n) {                                            // no script ran, and the game left the lists empty. It fills them like this for one
        const auto floats = Fn<void (*)(List*, uint64_t, float)>(B->fill_floats.rva);
        floats(&ask, n, 0);
        floats(&rate, n, -1);
        Fn<void (*)(List*, uint64_t)>(B->fill_bytes.rva)(&asked, n);
    }
    if (ask.n != n || rate.n != n || asked.n != n) return;
    At<float>(ask.p + (size_t)a.ram * 4) = a.ask;
    At<float>(rate.p + (size_t)a.ram * 4) = a.rate;
    At<uint8_t>(asked.p + (size_t)a.ram) = 1;
    if ((uint64_t)a.ram < loose.n) At<uint8_t>(loose.p + (size_t)a.ram) = 0;
}
static void Read(Watch& w, void* world, float dt, const void* input) {      // what is known only while it takes its step
    const uintptr_t m = w.m;
    w.steps++;
    Face f = FaceOf(m);
    f.world = world; f.input = input; f.dt = dt;
    const double v = Method<double (*)(const Face*)>(B->speed)(&f);
    w.speed = std::isfinite(v) ? v : 0;
    for (int i = 0; input && i < 32; i++) {
        const uintptr_t row = Row(m, LEVER, i);
        if (!row) break;
        if (!At<uint8_t>(row + PRESS)) continue;
        const uint32_t bit = 1u << i;
        const bool down = Method<float (*)(const Face*, int)>(B->pressed)(&f, i) >= .5f;
        if (down && !(w.down & bit)) w.pressed |= bit;
        w.down = down ? w.down | bit : w.down & ~bit;
    }
}
static void After(Watch& w, void* world, float dt, const void* input, bool lists) {
    const uintptr_t m = w.m;
    Read(w, world, dt, input);
    if (At<uint8_t>(m + B->copy)) { w.rams = 0; return; }
    const ULONGLONG now = GetTickCount64();
    for (int k = 0; k < w.rams;) {
        Ask& a = w.ram[k];
        const bool fresh = now - a.at <= STALE;
        if (fresh && lists) Drive(m, a);
        if (!fresh || --a.left <= 0) a = w.ram[--w.rams];
        else k++;
    }
}
static Watch* Known(uintptr_t m) {                                 // under the lock and guarded
    const uintptr_t s = At<uintptr_t>(m + B->spec);
    for (int i = 0, n = watched.load(); i < n; i++) if (watch[i].m == m && watch[i].spec == s) return &watch[i];
    return nullptr;
}
static bool Guarded(uintptr_t m, void* world, float dt, const void* input) {
    __try {
        if (Watch* w = Known(m)) After(*w, world, dt, input, true);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static void (*orig_step)(uintptr_t, void*, float, const void*);
static std::atomic<bool> broken{ false };
static void Broke() {
    if (!broken.exchange(true)) ml->Log(mod, "driving a machine failed. Its rams are left to its script until the game is started again");
}
static void Step(uintptr_t m, void* world, float dt, const void* input) {
    orig_step(m, world, dt, input);
    if (!watched.load() || broken.load()) return;
    bool fine;
    { const Locked l; fine = Guarded(m, world, dt, input); }
    if (!fine) Broke();
}

// ---- the same where the game has no call for the script: what we ask goes straight to the ram, and the lists stay as they are
static bool GuardedRam(uintptr_t m, uint64_t joint, const void* input, uint32_t* asked, float* ask, float* rate) {
    __try {
        Watch* w = Known(m);
        if (!w) return true;
        w->input = input;
        if (At<uint8_t>(m + B->copy)) return true;
        const ULONGLONG now = GetTickCount64();
        for (int k = 0; k < w->rams; k++) {
            const Ask& a = w->ram[k];
            if ((uint64_t)a.ram == joint && now - a.at <= STALE) { *asked = 1; *ask = a.ask; *rate = a.rate; }
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool GuardedEnd(uintptr_t m, void* world, float dt) {
    __try {
        if (Watch* w = Known(m)) {
            const void* input = w->input;
            w->input = nullptr;                                    // it is gone when the step is over
            After(*w, world, dt, input, false);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static float (*orig_ram)(uintptr_t, uint64_t, uint32_t, float, float, const void*, float, float*, float*);
static void (*orig_end)(uintptr_t, void*, float);
static std::atomic<bool> both{ false };                            // one of the two alone changes nothing
static float RamStep(uintptr_t m, uint64_t joint, uint32_t asked, float ask, float rate, const void* input, float dt, float* a, float* b) {
    if (both.load() && watched.load() && !broken.load()) {
        bool fine;
        { const Locked l; fine = GuardedRam(m, joint, input, &asked, &ask, &rate); }
        if (!fine) Broke();
    }
    return orig_ram(m, joint, asked, ask, rate, input, dt, a, b);
}
static void EndStep(uintptr_t m, void* world, float dt) {
    orig_end(m, world, dt);
    if (!both.load() || !watched.load() || broken.load()) return;
    bool fine;
    { const Locked l; fine = GuardedEnd(m, world, dt); }
    if (!fine) Broke();
}

static bool Off(const char* why, const char* what) {
    ml->Log(mod, why, what);
    return false;
}
bool Init(const MLApi* api, const char* name) {
    if (B) return true;
    ml = api; mod = name;
    if (ml->version < 3) return Off("machines: off, %s", "it needs a newer mod loader");
    const MachineBuild* b = FindMachineBuild(ml->game_id);
    if (!b) return Off("machines: off, it does not know this version of the game (%s) yet", ml->game_id);

    const struct { const char* what; const Slot& s; } slots[] = {
        { "joint", b->joint }, { "press", b->pressed }, { "speed", b->speed }, { "occupied", b->occupied }, { "lever", b->lever } };
    for (const auto& a : slots)
        if (At<uintptr_t>((uintptr_t)ml->game + b->face + a.s.at) != (uintptr_t)ml->game + a.s.fn.rva || !Matches(ml->game, a.s.fn))
            return Off("machines: off, the game's %s method is not what was expected", a.what);
    const struct { const char* what; const Routine& r; } all[] = {
        { "machine step", b->step_fn }, { "fill bytes", b->fill_bytes }, { "fill numbers", b->fill_floats }, { "alloc", b->alloc }, { "free", b->release },
        { "ram", b->ram_fn }, { "end of the step", b->end_fn } };
    for (const auto& a : all) if (!Matches(ml->game, a.r)) return Off("machines: off, the game's %s routine is not what was expected", a.what);
    for (const Routine& r : b->seen) if (r.bytes && !Matches(ml->game, r)) return Off("machines: off, %s", "the game does not keep its machines the way it was expected");

    B = b;                                                         // before the hook: a step may come at once
    const bool hooked = b->step.site ? ml->HookCall(mod, b->step.site, b->step.target, (void*)&Step, (void**)&orig_step) != 0
        : ml->HookCall(mod, b->ram.site, b->ram.target, (void*)&RamStep, (void**)&orig_ram) != 0 && ml->HookCall(mod, b->end.site, b->end.target, (void*)&EndStep, (void**)&orig_end) != 0;
    if (!hooked) {
        B = nullptr;
        return Off("machines: off, %s could not be hooked", "the machine's step");
    }
    both = !b->step.site;
    return true;
}
}
