// Utilities SDK. This one header is all a code mod needs.
//
// Utilities brings data, water, sewer and gas to buildings. With this header your mod can
//   - have buildings that take any of the four: the player leads the cable and lays the pipe to them, just as to a house
//   - ask what a building has, and what is missing when it has not
//   - be told when that changes
//
// All of it is a plain yes or no: a building has water or it has not. There are no amounts and no limits.
//
// A building that is a game item needs no code: a <yourmod>.places.toml file in your mod's folder says where its hookups are. See docs/sdk.md.
//
// Utilities is optional for your mod. Call UtilitiesBind() from your first tick, not from DllMain, so it does not matter which mod
// loads first. It returns null when Utilities is not installed, or is off because it does not know the game's version.
//
// Call everything here from the game's main thread: your tick, or the callback below. Texts you hand over are copied.
// Places are meters on the map: x, height, z. A yaw is in radians, and 0 looks along z.
// Lists: give an array and how many fit in it. You get back how many there are, which may be more. (null, 0) only counts them.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define UTILITIES_API 2      // 2: Show

enum { UTIL_DATA = 0, UTIL_WATER = 1, UTIL_SEWER = 2, UTIL_GAS = 3, UTIL_KINDS = 4 };

// A building of yours. Its places are given from `at`, along its own axes: left, up, forward. A place that is all 0 is left out: it does not take that
typedef struct UtilBuilding {
    const char* mod;     // your mod's name: "mymod". It keeps your keys apart from those of other mods
    const char* key;     // your own word for this one building: "shop_1"
    const char* title;   // what the player reads: "Shop". Null: the key
    double at[3];        // the middle of its floor, on the map
    float yaw;           // which way its front looks
    double size[3];      // how wide, high and long it is. No cable is led through it. All 0: cables may go anywhere
    double data[3];      // its data box, on an outside wall about 1.4 m up. The player stands there
    double cable[3];     // where the cable is tied to the building over that, 2.5 m up or more. All 0: at the box
    double pipe[3][3];   // where water, sewer and gas pipe is joined to it: about 0.6 m under the ground and 1 m out from the wall
} UtilBuilding;

typedef struct UtilState {
    int has;             // 1: it has it
    int connected;       // a cable or a pipe is on it
    char title[64];
    char why[96];        // has is 0: what is missing, in a sentence for the player
} UtilState;

typedef struct UtilPlace {
    uint32_t id;
    char title[64];
    double at[3];
    int takes[4];        // by UTIL_DATA and so on: 1, it can have that
} UtilPlace;

enum { UTIL_ON = 1, UTIL_OFF = 2 };      // there may be more in a newer version: leave alone what you do not know
typedef struct UtilNews {
    int what;            // one of these
    int kind;            // UTIL_DATA, ...
    uint32_t id;         // of the building
    const char* key;     // of yours, else "". Yours to read until you return
} UtilNews;

typedef struct UtilitiesApi {
    int version;
    // Another number each time a map or a save is opened, 0 while none is open or in multiplayer. When it changes, add everything of yours again
    unsigned (*Opened)(void);
    unsigned (*Changes)(void);   // goes up when a building comes or goes, and when one gets or loses something
    const char* (*Why)(void);    // why the last call that returned 0 did so, in a sentence. "" when the last one went well

    // Adds one, or replaces the one with the same mod and key: call it again whenever your building has grown. Its id, or 0.
    // What is connected stays on when its places are others now. The cable is let out or taken in, as long as its 150 m reach. A pipe stays on when
    // that place moved by up to 12 m: its end comes along when it reaches, else it stays where it lies. A place that is left out now lets go of what was on it
    uint32_t (*Building)(uintptr_t site, const UtilBuilding* building);
    uint32_t (*Id)(const char* mod, const char* key);             // also of one that waits after loading. 0: there is none
    int (*Remove)(uint32_t id);                                   // for good. Only what came through Building
    int (*Buildings)(UtilPlace* out, int most);                   // all there are, also the houses of Lines & Power
    int (*State)(uint32_t id, int kind, UtilState* out);          // 0: there is no such building, or it does not take that

    // One callback for each mod, null for none. It is called at the end of our tick, for every building: you may call anything here from it.
    // A building you have just added counts as having nothing
    int (*Tell)(const char* mod, void (*told)(uintptr_t site, const UtilNews* news));

    // since version 2
    // 1: Utilities draws the data box on the wall, the hook over it, and the stubs that stand out of the ground where pipe is joined, as on its own
    // buildings. 0: it draws none of them. Only for what came through Building. It stays so when the building is added again, until the map is closed.
    // Without this call nothing is drawn. (To a mod that was built with version 1 of this header all of it is drawn, as it always was.)
    int (*Show)(uint32_t id, int on);
} UtilitiesApi;

typedef const UtilitiesApi* (*UtilitiesGetFn)(int version);
#ifdef __cplusplus
}
#endif
#ifdef _WIN32
#include <windows.h>
static inline const UtilitiesApi* UtilitiesBind(void) {
    HMODULE h = GetModuleHandleA("dirttown_utilities.dll");
    UtilitiesGetFn get = h ? (UtilitiesGetFn)(void*)GetProcAddress(h, "UtilitiesGet") : 0;
    return get ? get(UTILITIES_API) : 0;
}
#endif
