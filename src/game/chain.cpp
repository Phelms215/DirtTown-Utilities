#include "chain.h"
#include "inside.h"
#include <cmath>
#include <cstddef>
#include <cstring>

namespace game {
struct ChainBuild {
    const char* id;
    uint32_t owner, list, player;                                  // of the site: where it points to what has its chains (0: it has them itself), the list of them, the number of its own player
    uint32_t size, number, end, body, at, rope;                    // of a chain: from one end to the other; of an end: the body it is on, where it is when it is on none; its rope
    uint32_t physics, ropes; bool far_ropes; uint32_t list_of_ropes, rope_size, pulls;      // from the site to its ropes, far: with one pointer more on the way; of a rope: how hard its two ends pull, N
    Routine off, place;                                            // does what an order for a chain says; where an end that is on a body is
    Routine seen[11];
};
static const ChainBuild kBuilds[] = {
    { "8bc760ee0dcf", 0, 0x10F70, 0x15C14, 0x420, 0xD0, 0x60, 0x30, 0x40, 0xCC, 0x4A68, 0xA0, false, 0xB8, 0x5E0, 0x358,
      { 0xE42050, "4157415641554154555756534881ecc8030000c5" }, { 0xE147E0, "5756534881ec90000000488d5c243f4c89c7458b" },
      { { 0xE43B61, "4c69a3780f010020040000488bb3700f0100" },      // the list and how long one of it is
        { 0xE43BAB, "448bbed0000000" },
        { 0xE43C02, "8b83145c01004531c04889d9c64424300489542434488d542430c7442438" },      // the order to put one away
        { 0xE4291D, "c4c17d106540" }, { 0xE4292E, "c4c17d108da00000" },      // its two ends
        { 0xE42DE8, "c68424c401000001488d9424c0010000e9" }, { 0xE42E00, "c5fa1047580fb64f1889ac24c0010000" },      // orders 4 and 7: away with it, and on at both ends
        { 0xE42F51, "4183bd90000000ff" },                          // the second one's body
        { 0xE25D79, "488b96700f01004963f9488d8e404a00004869ff200400004801d7" }, { 0x4B3C80, "488b4128488b80a0" },      // its rope
        { 0x13F3110, "4863c24869c0e0050000480381b8000000480558030000c3" } } },            // how hard that pulls
    { "d92831bb5c11", 0xDF60, 0, 0x11B14, 0x420, 0xD0, 0x60, 0x30, 0x40, 0xCC, 0x2C88, 0xA0, true, 0xB8, 0x5E0, 0x358,
      { 0xD35230, "4157415641554154555756534881ece8030000c5" }, { 0xD05BB0, "5756534881ec90000000488d5c243f4c89c7458b" },
      { { 0xD373F9, "488b8660df00004c69600820040000488b18" },
        { 0xD3743B, "448bbbd0000000" },
        { 0xD37492, "8b86141b01004531c04889f1c6442440044883c70489542444488d542440" },
        { 0xD361D7, "c5fd105740" }, { 0xD361E6, "c5fd108fa0000000" },
        { 0xD35B18, "c68424d401000001" }, { 0xD35D78, "498b571c498b47284489b424d0010000c4c17a104758410fb64f18" },
        { 0xD3633D, "83bf90000000ff" },
        { 0xD148D4, "4d8b45004963f2c5f857c0488d8f602c00004869f620040000" }, { 0x4EB510, "488b4128488b80a0000000c3" },
        { 0x12D1610, "488b094863c24869c0e0050000480381b8000000480558030000c3" } } },
};
static const ChainBuild* Build() {
    static const ChainBuild* b = nullptr;
    static bool looked = false;
    if (looked || !B) return b;
    looked = true;
    for (const ChainBuild& k : kBuilds) {
        const uint8_t* g = (const uint8_t*)ml->game;
        bool fits = !strcmp(k.id, B->id) && Matches(g, k.off) && Matches(g, k.place);
        for (const Routine& r : k.seen) fits = fits && Matches(g, r);
        if (fits) b = &k;
    }
    if (!b) ml->Log(mod, "the hook cannot be opened from the cab in this version of the game");
    return b;
}
bool ChainAt(uintptr_t site, const double at[3], double within, Chain* c) {
    const ChainBuild* b = Build();
    if (!b) return false;
    __try {
        const uintptr_t has = b->owner ? At<uintptr_t>(site + b->owner) : site;
        if (!has) return false;
        const uintptr_t list = At<uintptr_t>(has + b->list);
        const uint64_t n = At<uint64_t>(has + b->list + 8);
        if (!list || n > 1000) return false;
        bool found = false;
        for (uint64_t i = 0; i < n; i++) {
            const uintptr_t one = list + i * b->size;
            alignas(32) double p[2][4] = {};
            for (int e = 0; e < 2; e++) {
                const uintptr_t end = one + (uintptr_t)e * b->end;
                if (At<uint8_t>(end) == 2 && At<uint32_t>(end + b->body) != 0xFFFFFFFF) Fn<double* (*)(double*, uintptr_t, uintptr_t)>(b->place)(p[e], site, end);
                else memcpy(p[e], (void*)(end + b->at), 24);
            }
            for (int e = 0; e < 2; e++) {
                const double d = std::sqrt((p[e][0] - at[0]) * (p[e][0] - at[0]) + (p[e][1] - at[1]) * (p[e][1] - at[1]) + (p[e][2] - at[2]) * (p[e][2] - at[2]));
                if (!(d < within)) continue;
                within = d; found = true;
                c->id = At<uint32_t>(one + b->number);
                const int32_t rope = At<int32_t>(one + b->rope);
                uintptr_t known = At<uintptr_t>(At<uintptr_t>(site + b->physics) + b->ropes);
                if (b->far_ropes) known = At<uintptr_t>(known);
                const uintptr_t ropes = At<uintptr_t>(known + b->list_of_ropes);
                c->pull = rope >= 0 && ropes ? At<float>(ropes + (uintptr_t)rope * b->rope_size + b->pulls + (uintptr_t)e * 4) : 0;
                memcpy(c->other, p[1 - e], 24);
            }
        }
        return found;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
struct Order {                                                     // as the game fills it in itself, 0x68 bytes
    uint8_t what = 4; uint32_t chain = 0, zero = 0, player = 0;
    uint8_t end = 0, pad[7] = {};
    struct Hook { uint32_t kind = 0; int32_t machine = -1, eye = -1; uint32_t gap = 0; uint64_t a = 0; uint32_t b = 0, c = 0; } hook[2];
    float length = 0; uint8_t flag = 0; uint32_t last = 0, more = 0;
};
static_assert(sizeof(Order) == 0x68 && offsetof(Order, chain) == 4 && offsetof(Order, player) == 0xC && offsetof(Order, hook) == 0x18 && offsetof(Order, length) == 0x58);
bool ChainOn(uintptr_t site, size_t from, int eye, size_t to, int other, double length) {
    const ChainBuild* b = Build();
    if (!b || from == (size_t)-1 || to == (size_t)-1 || from == to || eye < 0 || other < 0) return false;
    __try {
        Order o;
        o.what = 7; o.player = At<uint32_t>(site + b->player); o.length = (float)length;
        o.hook[0].kind = o.hook[1].kind = 1;                       // eyes, both
        o.hook[0].machine = (int32_t)from; o.hook[0].eye = eye;
        o.hook[1].machine = (int32_t)to; o.hook[1].eye = other;
        return Fn<char (*)(uintptr_t, Order*, void*)>(b->off)(site, &o, nullptr) != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool ChainOff(uintptr_t site, uint32_t id) {
    const ChainBuild* b = Build();
    if (!b) return false;
    __try {
        Order o;
        o.chain = id; o.player = At<uint32_t>(site + b->player);
        return Fn<char (*)(uintptr_t, Order*, void*)>(b->off)(site, &o, nullptr) != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}
