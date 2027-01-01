// Lines & Power SDK. This one header is all a code mod needs.
//
// Lines & Power has poles, wires, transformers, generators and buildings that take power. With this header your mod can
//   - have buildings that take power: the player leads a service cable to them, just as to a house
//   - ask which power hookups the player has put on their own buildings, and whether those have power
//   - have sources that give it, on a cable like a generator or on the line like a grid supply
//   - ask what stands and hangs on the map, and what is live
//   - hang something of its own on the poles, such as fiber, and know where that spot is
//   - list the lamps that are on: where each shines from, which way, how far and how wide; and have lamps of its own in that list
//   - be told when the power comes and goes, when a pole stands or falls, and when a wire goes up or comes down
//
// Power is a plain yes or no: a building has it or it has not. There is no limit to what one source or transformer feeds.
//
// Lines & Power is optional for your mod. Call PowerBind() from your first tick, not from DllMain, so it does not matter which mod
// loads first. It returns null when Lines & Power is not installed, or is off because it does not know the game's version.
//
// Call everything here from the game's main thread: your tick, or the callback below. Texts you hand over are copied.
// Places are metres on the map: x, height, z. A yaw is in radians, and 0 looks along z.
// Lists: give an array and how many fit in it. You get back how many there are, which may be more. (null, 0) only counts them.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define POWER_API 3      // `version` in the table says which one the player has: ask it before you use what came later

// A building of yours that takes power. Its places are given from `at`, along its own axes: left, up, forward.
typedef struct PowerBuilding {
    const char* mod;     // your mod's name: "mymod". It keeps your keys apart from those of other mods
    const char* key;     // your own word for this one building: "pump_1"
    const char* title;   // what the player reads: "Pump house". Null: the key
    double at[3];        // the middle of its floor, on the map
    float yaw;           // which way its front looks
    double size[3];      // how wide, high and long it is. No cable is led through it. All 0: cables may go anywhere
    double cable[3];     // where the cable is tied to it. For one from a pole that is 3 m up or more. All 0: 3 m over `at`
    double hand[3];      // its meter: the player stands here to connect the cable, and to switch its main breaker. All 0: 1.3 m over `at`
    int off;             // 1: a new one comes with its main breaker off. After that it stays as it was left, over a save too
    int no_card;         // 1: no card at its meter. Your mod shows its own and calls Switch
} PowerBuilding;

// A source of yours: a plant, a turbine.
typedef struct PowerSource {
    const char *mod, *key, *title;
    double at[3];
    float yaw;
    double size[3];
    int line;            // 0: it gives power to service cables, like a generator. 1: it feeds the three wires of a line, like a grid supply
    double ends[3][3];   // line: where its three wires are tied, side by side and as high as those of a pole if you can. Else its plugs, a cable goes to each
    int end_count;       // line: 3. Else 1 to 3
    double hand[3];      // its breaker: the player switches it here. All 0: 1.3 m over `at`
    int on;              // 1: a new one comes switched on. Nothing can be tied to a source that is on, so the player switches it off first then
    int no_card;
} PowerSource;

// How one of these does. State also answers for our own houses, workshops, power hookups, road lights, generators and supplies, by the ids that cables and wires name.
typedef struct PowerState {
    int has;             // building: 1, it has power. Source: 1, it gives power
    int live;            // there is power on its cable or its wires, whatever its own breaker does
    int on;              // its breaker
    int connected;       // a cable or a wire is tied to it
    int waits;           // 1: it is known from the save, and its mod has not added it again yet
    double at[3]; float yaw;
    char title[64];
    char why[96];        // has is 0: what is missing, in a sentence for the player
} PowerState;

typedef struct PowerPole {
    uint32_t id;
    double at[3];        // its foot, down in its hole
    double up[3], front[3];      // toward its top; where its crossarm looks. Length 1
    int firm;            // it stands and holds. 0: it lies, hangs on a crane, leans or falls
    int ready;           // firm, with its three insulators: wire may hang on it
    int live;            // there is power on its wires
    double low, high;    // others may hang something between these, in metres from its foot. Clamp needs more room than that: ask Room
    uint32_t transformer;        // that hangs on it, or 0
    int wires;           // how many lines are tied to it
} PowerPole;

// The three wires from one pole to the next.
typedef struct PowerWire {
    uint32_t id;
    uint32_t ends[2];    // the poles or sources. Of a high-voltage wire: steel towers and pieces of a substation, that are in no list here
    double a[3], b[3];   // where its middle wire is tied, or where it lies when it has come down
    double metres;
    int up;              // 0: it is down, at one end or at both
    int live;            // never while it is down
} PowerWire;

typedef struct PowerTransformer {
    uint32_t id, pole;
    double at[3];
    int joined;          // its lead is on a wire of the line
    int shut;            // its fuse is shut
    int live;            // it gives power
} PowerTransformer;

// A service cable that is connected at both ends.
typedef struct PowerCable {
    uint32_t id;
    uint32_t from, to;   // a transformer, generator or source; a building or a road light. From road light to road light it is either way round
    double metres;
    int live;
} PowerCable;

// Something of yours on one of our poles.
typedef struct PowerClamp {
    const char *mod, *key;       // as with a building
    uint32_t pole;
    double up;           // its middle, in metres from the pole's foot, along the pole
    double tall;         // how much of the pole it takes, 0.02 to 3 m
    double turn;         // which side of the pole, in radians. 0: where the crossarm looks. A quarter turn: to the left of that
} PowerClamp;
typedef struct PowerSpot {
    uint32_t pole;
    double at[3];        // on the pole's surface
    double out[3], up[3];        // away from the pole; along it to its top. Length 1
    int firm;            // its pole stands. 0: it is loose, and what hangs between poles should come down
} PowerSpot;

enum {
    POWER_ON = 1,        // one of your buildings has power now. A building you have just added counts as dark
    POWER_OFF = 2,       // it has none any more
    POWER_CLAMP_GONE = 3,        // the pole your clamp was on is not on this map any more, so the clamp is gone too
    // these go to everybody
    POWER_POLE_FIRM = 10,
    POWER_POLE_LOOSE = 11,       // it was dug free, drawn out or knocked over. It may still be falling
    POWER_POLE_GONE = 12,        // taken off the map
    POWER_WIRE_UP = 20,
    POWER_WIRE_DOWN = 21         // it came off, was cut or was wound up
};
typedef struct PowerNews {
    int what;            // one of these. There may be more in a newer version: leave alone what you do not know
    uint32_t id;         // of the building, source, clamp, pole or wire
    const char* key;     // of your building, source or clamp, else "". Yours to read until you return
    uint32_t ends[2];    // of a wire
} PowerNews;

// ---- since version 2
// Where a building the player builds gets its power: a meter on its outside wall, or for a factory its own transformer and switchgear beside it. Each goes with a breaker box
// inside, which belongs to whoever draws that: look for a hookup of its sort near it
enum { POWER_HOUSE = 0, POWER_SHOP = 1, POWER_WAREHOUSE = 2, POWER_FACTORY = 3 };      // 200, 400, 1200 and 3000 A
typedef struct PowerHookup {
    uint32_t id;         // the same number over a save
    uint32_t plan;       // Planner's piece it is, or 0
    int sort;            // POWER_HOUSE ...
    double at[3];        // its foot. A factory's: the middle of all of it, on the ground
    float yaw;           // it looks out from the wall
    int set;             // 1: it is up and fastened
    int has;             // 1: it gives power to the building now, its main breaker included
    char title[64];
    char why[96];        // when it gives none: what is missing, for the player to read
} PowerHookup;

// ---- since version 3
// One lamp that is on. The game has no night yet, so these light nothing up so far: they are for whoever wants to do so, and for later.
// A light with several lamps, such as the light trailer, is in the list once for each
typedef struct PowerLamp {
    uint32_t id;         // of the light. Yours: a number of your own, the same each time
    char kind[24];       // "light_trailer", "road_light", "flood_light", "wall_lantern", "post_lamp", "path_light", or what another mod calls its own
    double at[3];        // it shines from here
    float to[3];         // that way. Length 1
    float reach;         // so many meters
    float wide;          // the opening angle of its light, in degrees from one side to the other
} PowerLamp;

typedef struct PowerApi {
    int version;

    // ---- the map
    // Another number each time a map or a save is opened, 0 while none is open or in multiplayer. When it changes, add everything of yours again
    unsigned (*Opened)(void);
    int (*Settled)(void);        // 1 about five seconds after that, when all poles and wires are as they were saved. News about them comes only from then on
    unsigned (*Changes)(void);   // goes up when a pole, wire, transformer, cable, building or source comes, goes, is switched, or goes live or dark
    const char* (*Why)(void);    // why the last call that returned 0 did so, in a sentence. "" when the last one went well

    // ---- buildings and sources
    // Adds one, or replaces the one with the same mod and key: move it, rename it. Its cables stay on it as long as they reach. Its id, or 0: Why says why not
    uint32_t (*Building)(uintptr_t site, const PowerBuilding* building);
    uint32_t (*Source)(uintptr_t site, const PowerSource* source);
    uint32_t (*Id)(const char* mod, const char* key);             // of a building, source or clamp, also of one that waits after loading. 0: there is none
    int (*Switch)(uint32_t id, int on);                           // its breaker. Nobody else touches it but the player
    int (*State)(uint32_t id, PowerState* out);                   // 0: there is no such thing. A new one shows its power after half a second
    int (*Remove)(uint32_t id);                                   // a building, source or clamp, for good. A cable that was tied to it lies there, wound up

    // ---- the network
    int (*Poles)(PowerPole* out, int most);
    int (*Wires)(PowerWire* out, int most);
    int (*Transformers)(PowerTransformer* out, int most);         // those that are bolted to a pole
    int (*Cables)(PowerCable* out, int most);
    int (*Pole)(uint32_t id, PowerPole* out);                     // one of them. 0: there is none
    int (*Wire)(uint32_t id, PowerWire* out);
    int (*Transformer)(uint32_t id, PowerTransformer* out);
    int (*Cable)(uint32_t id, PowerCable* out);
    int (*Nearest)(double x, double z, double within, PowerPole* out);      // the pole whose foot is nearest. 0: none within that many metres

    // ---- on the poles
    int (*Room)(uint32_t pole, double up, double tall, uint32_t besides);   // 1: that is free. besides: a clamp of yours that does not count, or 0
    uint32_t (*Clamp)(uintptr_t site, const PowerClamp* clamp);   // takes that place, or moves the clamp with the same mod and key. Its id, or 0: Why says why not
    int (*Spot)(uint32_t clamp, PowerSpot* out);                  // where it is right now. Ask whenever you draw it: a pole that is loose moves

    // ---- being told
    // One callback for each mod, null for none. It is called at the end of our tick, when nothing of ours is half done: you may call anything here from it
    int (*Tell)(const char* mod, void (*told)(uintptr_t site, const PowerNews* news));

    // ---- since version 2, Lines & Power 0.2.0
    int (*Hookups)(PowerHookup* out, int most);                   // those that stand on the map, also one that is not whole yet. Returns how many

    // ---- since version 3, Lines & Power 0.3.0
    int (*Lamps)(PowerLamp* out, int most);                       // every lamp that is on now, also those other mods have handed in. Returns how many
    // All lamps of your mod that are on now, in place of those you handed in before. 0 of them: none is on. Call it when one goes on or off or moves,
    // and again when Opened() has changed: a map begins without any. 1: taken. 0: none was, and Why says why
    int (*Shine)(uintptr_t site, const char* mod, const PowerLamp* lamps, int count);
} PowerApi;

typedef const PowerApi* (*PowerGetFn)(int version);
#ifdef __cplusplus
}
#endif
#ifdef _WIN32
#include <windows.h>
static inline const PowerApi* PowerBind(void) {
    HMODULE h = GetModuleHandleA("lines_power.dll");
    PowerGetFn get = h ? (PowerGetFn)(void*)GetProcAddress(h, "PowerGet") : 0;
    return get ? get(1) : 0;                                      // an older one answers as well
}
#endif
