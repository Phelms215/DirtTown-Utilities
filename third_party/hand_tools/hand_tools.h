// Hand Tools SDK. This one header is all a code mod needs.
//
// With it your mod can
//   - bring a hand tool of its own: a model, how it is held, and what it does while it is in the player's hands
//   - pour something somewhere, and be asked first when something is poured where you have a place for it
//   - see what lies in each wheelbarrow, change it, and add or take away a wheelbarrow
//   - say where a wheelbarrow cannot go
//
// Hand Tools is optional for your mod. Call HandToolsBind() from your first tick, not from DllMain, so it does not matter which mod
// loads first. It returns null when Hand Tools is not installed, or is off because it does not know the game's version.
//
// Call everything here from the game's main thread: your tick, or one of the callbacks below. Texts you hand over are copied.
// Materials go by the game's own names: "dirt", "gravel", "wet_concrete".
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAND_TOOLS_API 2      // `version` in the table says which one the player has: ask it before you use what came later

// Left, up, forward and place: the game's own layout. at[3] is at[2] again
typedef struct HandPose { float x[4], y[4], z[4], pad[4]; double at[4]; } HandPose;
typedef struct HandHalf { float x, y, z; } HandHalf;      // half of a size in metres: left, up, forward

// How a tool is held, in the tool's own frame. The first of each pair is the left hand.
typedef struct HandGrip {
    float turn[4];       // how the tool is turned in the arms: a quaternion x, y, z, w
    float hand[2][4];    // where each hand holds it
    float palm[2][4];    // which way each palm looks
} HandGrip;

// What your tool is told each tick while the player holds it.
typedef struct HandHeld {
    uintptr_t site;
    HandPose at;         // where the tool is
    double me[3];        // where the player is, at chest height
    float look;          // how far down the player looks, in radians. Below 0 is down
    int work_pressed;    // the player's keys for hand tools, so that every tool works with the same ones
    int work_held;
    int smooth_held;
    HandGrip* grip;      // starts as your tool's own. Change it to move the tool
} HandHeld;

typedef struct HandTool {
    const char* id;      // your own, such as "mymod.broom"
    const char* word;    // four letters for the game's prompt: "Pick up the tool"
    const char* item;    // the game item the player orders at the station, or null. One that is delivered turns into the tool where it comes to rest
    const char* model;   // the whole path of a .mesh file, its middle where the tool's middle is. Null when you draw it yourself
    HandHalf half;       // its size to the game, which tells your tool from every other. No two may have the same. See docs/sdk.md for what works
    float kg;
    HandGrip grip;
    void (*held)(HandHeld* hand);                                 // each tick while it is held
    void (*let_go)(uintptr_t site);                               // it was put down, or null
    void (*draw)(uintptr_t site, const HandPose* at, int held);   // each picture, for each one on the map: use Draw(). Null: the model is drawn
} HandTool;

typedef struct HandLoad {
    char material[24];   // "" when it is empty
    double m3;
    double age;          // seconds since it was mixed, for wet concrete
    int set;             // 1: the concrete has set hard in there
} HandLoad;

typedef struct HandBarrow {
    uint32_t id;         // while this map is open
    double at[3];
    float yaw;           // radians: which way its wheel points
    int held;            // 1: the player is pushing it
    HandLoad load;
} HandBarrow;

// A place a wheelbarrow is about to be rolled to: a rectangle on the ground, and from how high to how high it reaches.
typedef struct HandSpot { double x, z; float yaw, half_w, half_l; double low, high; } HandSpot;
enum {
    HAND_NO_SAY = 0,     // nothing of yours is there
    HAND_BLOCKED = 1,    // it cannot go there
    HAND_OPEN = 2        // it can, even where the game says a machine stands: under a chute, say
};

typedef struct HandToolsApi {
    int version;

    // ---- tools
    int (*AddTool)(const HandTool* tool);                         // once, from your first tick. 0: refused, and the log says why
    int (*TakeUp)(uintptr_t site, const char* tool);              // a new one, straight into the player's empty hands. 0: they are not free
    const char* (*Held)(void);                                    // the id of the tool in the player's hands. "" for none
    // The card at the bottom, each tick you want it. work and smooth: what those keys do now, or null
    void (*Card)(const char* title, const char* state, const char* work, const char* smooth, const char* hint);
    int (*LoadModel)(uintptr_t site, const char* path);           // for this map. -1: it did not load
    void (*Draw)(uintptr_t site, int model, const HandPose* at);  // only from a tool's draw

    // ---- stuff that is poured
    // Something comes down here: out of a chute, off a shovel. Wheelbarrows and mods that have a place for it take it. Returns how
    // much was taken; the rest is yours to put on the ground
    double (*Spill)(uintptr_t site, const char* material, double x, double z, double m3);
    // Be asked whenever something comes down. Return how much you take. You are asked about your own Spill too: return 0 then
    int (*Takes)(double (*take)(uintptr_t site, const char* material, double x, double z, double m3));

    // ---- wheelbarrows
    double (*BarrowHolds)(void);                                  // m3
    int (*Barrows)(HandBarrow* out, int most);                    // returns how many there are
    int (*Barrow)(uint32_t id, HandBarrow* out);                  // 0: there is none
    // In place of what is in it. 0: no such barrow, too much, or a material this map does not have
    int (*SetLoad)(uint32_t id, const HandLoad* load);
    uint32_t (*AddBarrow)(uintptr_t site, const double at[3], float yaw, const HandLoad* load);      // its id, or 0. load may be null
    int (*RemoveBarrow)(uintptr_t site, uint32_t id);             // 0 while it is being pushed
    int (*Way)(int (*way)(uintptr_t site, const HandSpot* spot)); // be asked whether a wheelbarrow can go somewhere. Return one of the HAND_ values

    // ---- version 2 (Hand Tools 0.1.2). Only when version >= 2
    // Call it each tick while a window of yours has the keyboard: what the player types there then works no tool
    void (*Rest)(void);
} HandToolsApi;

typedef const HandToolsApi* (*HandToolsGetFn)(int version);
#ifdef __cplusplus
}
#endif
#ifdef _WIN32
#include <windows.h>
static inline const HandToolsApi* HandToolsBind(void) {
    HMODULE h = GetModuleHandleA("dirttown_hand_tools.dll");      // up to 0.1.3 it was hand_tools.dll, a name another mod has too
    HandToolsGetFn get;
    if (!h) h = GetModuleHandleA("hand_tools.dll");
    get = h ? (HandToolsGetFn)(void*)GetProcAddress(h, "HandToolsGet") : 0;
    return get ? get(1) : 0;             // an older one does as well: it lacks only what came later
}
#endif
