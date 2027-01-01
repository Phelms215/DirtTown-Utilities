#include "inside.h"
#include <cmath>

namespace game {
static int LoadBody(uintptr_t site, const char* path) {
    const Text t = Str(path);
    return Fn<int (*)(uintptr_t, const Text*)>(B->load_model)(site, &t);
}
int LoadModel(uintptr_t site, const char* path) {
    if (!B) return -1;
    __try { return LoadBody(site, path); } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}

// One entry of the picture's list of things to draw, as the game fills it for its own rock drill
#pragma pack(push, 1)
struct Item {
    Pose at;
    float tint[3]; int32_t three; uint64_t z0; uint16_t model, range; uint8_t material, z1[3];
    uint8_t z2[26]; uint8_t ff, z3[5];
    float up[2]; uint8_t own, z4[3]; float one; uint8_t z5[0x30];
    float axis[8]; uint8_t z6[0x20];
};
#pragma pack(pop)
static_assert(sizeof(Item) == 0x120 && offsetof(Item, model) == 0x78 && offsetof(Item, ff) == 0x9A);
static_assert(offsetof(Item, up) == 0xA0 && offsetof(Item, axis) == 0xE0);
struct Range { int32_t part; uint8_t material, rest[0x27]; };
static_assert(sizeof(Range) == 0x2C);

static uintptr_t ModelAt(uintptr_t site, int i) {                  // they sit two to a block in a std::deque
    const uintptr_t d = site + B->models;
    const int64_t n = int64_t(At<uintptr_t>(d) - At<uintptr_t>(d + 8)) / B->model_size + i;
    return At<uintptr_t>(At<uintptr_t>(d + 0x18) + (n >> 1) * 8) + (n & 1) * B->model_size;
}
static void Append(uintptr_t site, const Item& it) {
    uintptr_t& list = At<uintptr_t>(site + B->items);
    uint64_t &count = At<uint64_t>(site + B->items + 8), &room = At<uint64_t>(site + B->items + 16);
    if (count == room) {
        const uint64_t more = room ? room * 2 : 64;
        const uintptr_t to = Fn<uintptr_t (*)(size_t, size_t)>(B->alloc)(more * sizeof(Item), 32);
        if (!to) return;
        if (count) memcpy((void*)to, (void*)list, count * sizeof(Item));
        Fn<void (*)(uintptr_t, size_t)>(B->release)(list, 32);
        list = to; room = more;
    }
    memcpy((void*)(list + count * sizeof(Item)), &it, sizeof it);
    count++;
}
static Item Entry(int model, uint64_t range, uint8_t material, const Pose& at) {      // one of the model's ranges
    Item it{};
    it.at = at;
    it.tint[0] = it.tint[1] = it.tint[2] = it.one = it.up[1] = it.axis[2] = 1;
    it.three = 3; it.ff = 0xFF; it.own = 1;
    it.model = (uint16_t)model; it.range = (uint16_t)range; it.material = material;
    return it;
}
void Draw(uintptr_t site, int model, const Pose& at) {
    if (!B || model < 0) return;
    const uintptr_t m = ModelAt(site, model), ranges = At<uintptr_t>(m + 0x18);
    const uint64_t n = At<uint64_t>(m + 0x20);
    for (uint64_t i = 0; i < n && i < 64; i++) Append(site, Entry(model, i, At<Range>(ranges + i * sizeof(Range)).material, at));
}
void Wear(uintptr_t site, size_t rock, int model) {
    if (!B || model < 0 || rock >= Rocks(site)) return;
    const uint64_t k = At<uint64_t>(site + B->rock_items) + rock;
    if (k >= At<uint64_t>(site + B->items + 8)) return;
    Item& it = At<Item>(At<uintptr_t>(site + B->items) + k * sizeof(Item));
    // the entry must be this rock's. The game smooths it, so it may trail by a tick
    Pose p;
    if (!RockAt(site, rock, &p)) return;
    if (std::fabs(it.at.at[0] - p.at[0]) + std::fabs(it.at.at[1] - p.at[1]) + std::fabs(it.at.at[2] - p.at[2]) > 3) return;
    const uintptr_t m = ModelAt(site, model);
    if (At<uint64_t>(m + 0x20) < 1) return;
    const Pose keep = it.at;
    it = Entry(model, 0, At<Range>(At<uintptr_t>(m + 0x18)).material, keep);
}
}
