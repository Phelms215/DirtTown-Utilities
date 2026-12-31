#include "inside.h"
#include <cmath>

// A cell is 32 bytes: a base height, the materials of its layers as bytes at +0xC, their thicknesses at +0x10. Five bits of the byte
// are the material, the game masks them so; the other three are a state of its own.
namespace game {
struct Grid { uint32_t w, h; float cell; int32_t ox, oz; };
static bool ReadGrid(uintptr_t site, Grid* g) {
    const uintptr_t at = site + B->grid;
    *g = { At<uint32_t>(at + 0x9C), At<uint32_t>(at + 0xA0), At<float>(at + 0xAC), At<int32_t>(at + 0xBC), At<int32_t>(at + 0xC0) };
    return g->w && g->h && g->w <= 16384 && g->h <= 16384 && g->cell > .01f && g->cell < 100;
}
static bool Number(const Grid& g, double x, double z, uint32_t* n) {      // of the cell that is there
    const double ix = std::floor(x / g.cell) - g.ox, iz = std::floor(z / g.cell) - g.oz;
    if (!(ix >= 0 && iz >= 0 && ix < g.w && iz < g.h)) return false;
    *n = (uint32_t)iz * g.w + (uint32_t)ix;
    return true;
}
static bool ReadCell(uintptr_t site, double x, double z, uint32_t* n, uint8_t raw[32]) {
    Grid g;
    if (!ReadGrid(site, &g) || !Number(g, x, z, n)) return false;
    const uint8_t* p = Fn<const uint8_t* (*)(uintptr_t, uint32_t)>(B->cell)(site + B->grid, *n);
    if (!p) return false;
    memcpy(raw, p, 32);
    return true;
}

float CellSize(uintptr_t site) {
    if (!B) return 0;
    __try { Grid g; return ReadGrid(site, &g) ? g.cell : 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
float Ground(uintptr_t site, double x, double z) {                 // the game answers beyond the edge too, but nothing stands there: it falls
    if (!B) return NAN;
    __try {
        Grid g; uint32_t n;
        if (!ReadGrid(site, &g) || !Number(g, x, z, &n)) return NAN;
        return Fn<float (*)(uintptr_t, float, float)>(B->ground)(site, (float)x, (float)z);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return NAN; }
}
bool Cell(uintptr_t site, double x, double z, Layer out[4], float* base) {
    if (!B) return false;
    uint32_t n; alignas(16) uint8_t raw[32];
    __try { if (!ReadCell(site, x, z, &n, raw)) return false; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    if (base) memcpy(base, raw, 4);
    for (int i = 0; i < 4; i++) {
        out[i].material = raw[0xC + i] & 31; out[i].extra = raw[0xC + i] >> 5;
        memcpy(&out[i].thick, raw + 0x10 + 4 * i, 4);
    }
    return true;
}
bool SetCell(uintptr_t site, double x, double z, const Layer in[4]) {
    if (!B) return false;
    uint32_t n; alignas(16) uint8_t raw[32];
    __try {
        if (!ReadCell(site, x, z, &n, raw)) return false;
        const uint64_t many = At<uint64_t>(site + B->materials + 8);
        for (int i = 0; i < 4; i++) {
            if (!(in[i].thick >= 0) || !std::isfinite(in[i].thick) || in[i].material < 0 || in[i].material > 31) return false;
            if (in[i].thick > 0 && (uint64_t)in[i].material >= many) return false;
            raw[0xC + i] = (uint8_t)(in[i].material | (in[i].extra & 7) << 5);
            memcpy(raw + 0x10 + 4 * i, &in[i].thick, 4);
        }
        Fn<void (*)(uintptr_t, uint32_t, const void*)>(B->set_cell)(site + B->grid, n, raw);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
size_t Cells(uintptr_t site) {
    if (!B) return 0;
    __try { Grid g; return ReadGrid(site, &g) ? (size_t)g.w * g.h : 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
size_t Topped(uintptr_t site, size_t from, size_t many, int material) {
    if (!B) return 0;
    size_t found = 0;
    __try {
        Grid g;
        if (!ReadGrid(site, &g)) return 0;
        const auto cell = Fn<const uint8_t* (*)(uintptr_t, uint32_t)>(B->cell);
        const size_t end = from + many < (size_t)g.w * g.h ? from + many : (size_t)g.w * g.h;
        for (size_t n = from; n < end; n++) {
            const uint8_t* p = cell(site + B->grid, (uint32_t)n);
            if (!p) continue;
            for (int i = 3; i >= 0; i--) {
                float thick; memcpy(&thick, p + 0x10 + 4 * i, 4);
                if (thick > .01f) { found += (p[0xC + i] & 31) == material; break; }
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return found;
}
int Material(uintptr_t site, const char* name) {
    if (!B) return -1;
    __try {
        const uintptr_t list = At<uintptr_t>(site + B->materials);
        const uint64_t n = At<uint64_t>(site + B->materials + 8);
        for (uint64_t i = 0; i < n && i < 256; i++) {
            const Text& t = At<Text>(list + i * MATERIAL);
            if (t.n == strlen(name) && !memcmp(t.p, name, t.n)) return (int)i;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return -1;
}
}
