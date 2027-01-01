#include "inside.h"
#include "water.h"
#include <cmath>
#include <cstdio>

// The game keeps two things: what the water is now, a float for each cell, and the changes that wait to be taken over, in a map from the cell to
// its new depth. Of that map there are two kinds, see Waits. SetDepth puts one there. It is not in the list of routines the mod cannot do without:
// when it does not fit, only the catch basins take no water. It has to show by its bytes or by what it reaches for, and by its doing, that it is
// the right one. The water pump of the mod Builder does the same with a copy of this: both read a depth right before they set it.
namespace game {
constexpr size_t CODE = 0x440;                                     // as long as the routine was in 0.1.0
constexpr uint64_t MOST = 131072;                                  // changes that can wait
struct Change { Change* next; uint32_t cell; float deep; };        // of a std::unordered_map
struct Fields {
    uint32_t w, h; float cell; int32_t ox, oz;
    const float* depths; uint64_t count, room, wait;
    Change** buckets; uint64_t many; Change* first;                // the one kind of map
    const uint32_t *keys, *table; uint32_t size; const float* given; uint64_t gives;      // the other: a list of cells, a list of their depths, and a table of places in them, counted from 1
};

struct Layout { const char* id; uint32_t depths; bool table; const char* begins; };      // depths: of the grid. begins: null: told by what it reaches for
static const Layout LAYOUTS[] = {
    { "8bc760ee0dcf", 0x1E0, false, nullptr },
    { "d92831bb5c11", 0x1C8, true, "4156555756534883ec600f117424400f117c24504889cb8b89e801000089d70f10f2488dabe001000081f9ffff0100" },
};
static const Layout* L = nullptr;
static bool looked = false, fits = false, proven = false, broken = false;
static struct { bool on; uint32_t cell; float asked; unsigned ticks; } trial;

void ForgetWater() { looked = fits = false; trial = {}; }

// ---- reading
static Fields Read(uintptr_t site) {
    const uintptr_t g = site + B->grid, d = g + L->depths;
    Fields f{ At<uint32_t>(g + 0x9C), At<uint32_t>(g + 0xA0), At<float>(g + 0xAC), At<int32_t>(g + 0xBC), At<int32_t>(g + 0xC0), At<const float*>(d), At<uint64_t>(d + 8), At<uint64_t>(d + 0x10) };
    const uintptr_t m = d + 0x18;
    if (L->table) { f.keys = At<const uint32_t*>(m); f.wait = At<uint32_t>(m + 8); f.table = At<const uint32_t*>(m + 0x10); f.size = At<uint32_t>(m + 0x18); f.given = At<const float*>(m + 0x20); f.gives = At<uint64_t>(m + 0x28); }
    else { f.buckets = At<Change**>(m); f.many = At<uint64_t>(m + 8); f.first = At<Change*>(m + 0x10); f.wait = At<uint64_t>(m + 0x18); }
    return f;
}
static const float* Waits(const Fields& f, uint32_t cell) {        // the depth this cell waits for, or null
    if (!f.wait) return nullptr;
    if (L->table) {
        if (!f.keys || !f.table || !f.size || !f.given) return nullptr;
        const uint64_t k = cell * 0x9E3779B97F4A7C15ull;
        uint32_t at = (uint32_t)(k >> 32 ^ k);
        for (uint32_t n = 0; n < f.size; n++, at++) {
            const uint32_t i = f.table[at & (f.size - 1)];
            if (!i || i > f.wait) return nullptr;
            if (f.keys[i - 1] == cell) return f.given + (i - 1);
        }
        return nullptr;
    }
    if (!f.many || !f.buckets) return nullptr;
    const uint64_t k = cell % f.many;
    const Change* c = f.buckets[k] ? f.buckets[k]->next : nullptr;
    for (uint64_t n = 0; c && n <= MOST && c->cell % f.many == k; c = c->next, n++) if (c->cell == cell) return &c->deep;
    return nullptr;
}
static bool ReadDeep(uintptr_t site, uint32_t cell, float* out, bool* waits, uint64_t* many) {
    __try {
        const Fields f = Read(site);
        if (cell >= (uint64_t)f.w * f.h || !f.depths || cell >= f.count) return false;
        const float* c = Waits(f, cell);
        *out = c ? *c : f.depths[cell]; *waits = c != nullptr; *many = f.wait;
        return std::isfinite(*out);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool Call(uintptr_t site, uint32_t cell, float meters) {
    __try { reinterpret_cast<void (*)(uintptr_t, uint32_t, float)>(ml->game + B->set_depth)(site + B->grid, cell, meters); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// ---- does it fit?
static bool Copy(uint8_t* to, const uint8_t* from, size_t n) { __try { memcpy(to, from, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static bool Module(uint32_t rva, size_t n) {                       // it lies in the code of the game
    __try {
        const auto* dos = (const IMAGE_DOS_HEADER*)ml->game;
        const auto* nt = (const IMAGE_NT_HEADERS*)(ml->game + dos->e_lfanew);
        return dos->e_magic == IMAGE_DOS_SIGNATURE && nt->Signature == IMAGE_NT_SIGNATURE && (uint64_t)rva + n <= nt->OptionalHeader.SizeOfImage;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static const char* Sane(uintptr_t site, Fields* f) {               // null: the numbers around the depths make sense
    __try {
        *f = Read(site);
        if (!f->w || !f->h || f->w > 16384 || f->h > 16384 || !(f->cell > .01f && f->cell < 100)) return "the grid has no size";
        const uint64_t cells = (uint64_t)f->w * f->h;
        if (!f->depths || (uintptr_t)f->depths % 4) return "there is no list of depths";
        if (f->count != cells || f->room < cells) return "the list of depths is not as long as the map has cells";
        if (f->wait > MOST + 1) return "the list of changes makes no sense";
        if (L->table ? f->gives != f->wait || (f->wait && (!f->keys || !f->table || !f->given || f->size <= f->wait || (f->size & (f->size - 1)))) : !f->buckets || !f->many || f->many > 1ull << 28 || !f->wait != !f->first) return "the list of changes makes no sense";
        for (uint64_t i = 0; i < cells; i += cells / 4096 + 1) if (const float d = f->depths[i]; !std::isfinite(d) || d < -.01f || d > 2000) return "a depth makes no sense";
        uint64_t n = 0;
        if (L->table) for (; n < f->wait && n < 64; n++) if (f->keys[n] >= cells || !std::isfinite(f->given[n])) return "a change that waits makes no sense";
        for (const Change* c = f->first; c && n < 64; c = c->next, n++) if (c->cell >= cells || !std::isfinite(c->deep)) return "a change that waits makes no sense";
        return nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return "it could not be read"; }
}
static bool No(const char* why) { ml->Log(mod, "catch basins take no water in this version of the game (%s): %s", B ? B->id : "?", why); return false; }
static bool Check(uintptr_t site) {
    if (!B || !B->set_depth) return No("the place of the water is not known");
    L = nullptr;
    for (const Layout& l : LAYOUTS) if (!strcmp(l.id, B->id)) L = &l;
    if (!L) return No("the place of the water is not known");
    static uint8_t code[CODE];
    std::string why;
    if (!Module(B->set_depth, CODE) || !Copy(code, ml->game + B->set_depth, CODE)) return No("there is no code where the depth is set");
    if (L->begins && !Matches(ml->game, { B->set_depth, L->begins })) return No("the routine that sets the depth does not begin as it should");
    if (!L->begins && !drain::SetsDepth(code, CODE, &why)) return No(("the routine is not the one that sets the depth, " + why).c_str());
    Fields f{};
    if (const char* bad = Sane(site, &f)) return No(bad);
    ml->Log(mod, "catch basins: the water is where it should be, %u x %u cells of %g m", f.w, f.h, f.cell);
    return true;
}
bool WaterFits(uintptr_t site) {
    if (!looked) { looked = true; fits = !broken && Check(site); }
    return fits && !broken;
}
bool WaterCells(uintptr_t site, drain::Grid* out) {                // four times a second for each basin: so all the depths are not gone through again
    if (!WaterFits(site)) return false;
    __try {
        const Fields f = Read(site);
        if (!f.w || !f.h || !(f.cell > .01f) || !f.depths || f.count != (uint64_t)f.w * f.h) return false;
        out->w = f.w; out->h = f.h; out->cell = f.cell; out->ox = f.ox; out->oz = f.oz;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool Deep(uintptr_t site, uint32_t cell, float* meters) { bool waits; uint64_t n; return fits && ReadDeep(site, cell, meters, &waits, &n); }

// ---- writing
static bool Broken(const char* what) { broken = true; ml->Log(mod, "catch basins take no water until the game is started again: %s", what); return false; }
bool SetDeep(uintptr_t site, uint32_t cell, float meters) {
    float was, now;
    bool waits;
    uint64_t n;
    if (!fits || broken || !(meters >= 0) || meters > 2000 || !ReadDeep(site, cell, &was, &waits, &n)) return false;
    if (!waits && n >= MOST - 1) return false;                     // the game would drop it
    if (!Call(site, cell, meters)) return Broken("the game's routine failed");
    if (!ReadDeep(site, cell, &now, &waits, &n)) return Broken("the depth could not be read any more after it was set");
    if (now != meters) { char s[160]; snprintf(s, sizeof s, "a cell was %g m deep, %g m was asked for, and it is %g m now", was, meters, now); return Broken(s); }
    return true;
}
Proof ProveWater(uintptr_t site, uint32_t cell) {
    if (broken || !fits) return BROKEN;
    if (proven) return PROVEN;
    float now;
    bool waits;
    uint64_t n;
    if (!trial.on) {
        constexpr float TINY = .001f;
        if (!ReadDeep(site, cell, &now, &waits, &n) || now < TINY * 2) return TRYING;
        const float asked = now - TINY;
        if (!SetDeep(site, cell, asked)) return broken ? BROKEN : TRYING;
        trial = { true, cell, asked, 0 };
        return TRYING;
    }
    trial.ticks++;
    if (!ReadDeep(site, trial.cell, &now, &waits, &n)) { Broken("the depth could not be read any more a moment after it was set"); return BROKEN; }
    if (waits) {
        if (trial.ticks < 600) return TRYING;
        ml->Log(mod, "catch basins take no water until the map is opened again: in ten seconds the game did not take over the first change");
        trial = {};
        return BROKEN;
    }
    if (trial.ticks < 3) return TRYING;
    if (now < -.001f || std::fabs(now - trial.asked) > .5f) {      // it flows, and a pump may stand there, so it is not just what was asked for
        char s[160];
        snprintf(s, sizeof s, "%g m was asked for, and after %u ticks the cell is %g m deep", trial.asked, trial.ticks, now);
        Broken(s);
        return BROKEN;
    }
    proven = true;
    ml->Log(mod, "catch basins: the first change went through, %g m was asked for, %g m is there after %u ticks", trial.asked, now, trial.ticks);
    return PROVEN;
}
}
