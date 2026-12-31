// Economy SDK. This one header is all a code mod needs.
//
// Economy runs the player's company: money, shops, banks, machines, work. With this header your mod can
//   - ask what something costs, and pay or take money
//   - put its own goods in the shops, with a price and a description
//   - count something for contracts, and lay out the site of a contract on the map
//   - find out which machine is which, keep notes on it, and send its load along when it goes to another map
//   - have a website of its own in the company's browser
//
// Most of that needs no code: prices, shops, banks, work out for bids and contracts are data files. See docs/sdk.md.
//
// Economy is optional for your mod. Call EconomyBind() from your first tick, not from DllMain, so it does not matter which mod loads
// first. It returns null when Economy is not installed, or is off because it does not know the game's version. An older Economy than this
// header gives you what it has: look at economy->version.
//
// Call everything here from the game's main thread: your tick, or one of the callbacks below. Texts you hand over are copied.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define ECONOMY_API 3

// Something of yours that is sold, or used up and charged for.
typedef struct EconomyItem {
    const char* id;      // the game's name for it, or your own word for a material
    const char* title;   // what the player reads. Null: the game's title
    const char* about;   // one or two plain sentences: what it is and what it is for. Null: none
    const char* needs;   // what else it takes to use it: "A digger of 5 t or more". Null: nothing
    const char* sort;    // "machines": owned or hired. "goods": used up where it is put. "materials": never in a shop, your mod charges for it.
                         // "mix": the same, and cheaper on the home map with a plant, as concrete
    double price;        // dollars. Below 0: leave the price as it is
} EconomyItem;

// One [[piece]] of a contract's file: something that stands on the site before the player starts.
typedef struct EconomyPiece {
    int id;              // its number in the file
    const char* type;    // yours: "power.pole"
    double at[3];        // on the ground, unless the file gives a height
    float yaw;           // radians
    int damaged;
    int ends[2];         // the ids of the two pieces it joins, or 0
    const char* const* notes; int note_count;      // anything else in its table: key, text, key, text. note_count counts the pairs
} EconomyPiece;

// A machine that is about to leave for another map, or has just come.
typedef struct EconomyTruck {
    uintptr_t machine;
    uint32_t tag;
    double at[3];
    float yaw;
    float covers[4];     // along its own axes, from its place: least and most across, least and most along
} EconomyTruck;

// Something the company ordered, that your mod may bring by truck. Economy keeps the order and has the money for it; you only carry it.
enum { ECONOMY_GOODS, ECONOMY_LOOSE, ECONOMY_MACHINE };
typedef struct EconomyOrder {
    uint32_t id;
    const char *item, *title;                                     // item: the game's name for it, or for the material of a loose load
    int sort;
    double left;                                                  // m3 still to come of a loose load, else 1
    double kg;                                                    // of all that is left. 0: not known
    double at[2];                                                 // where it is wanted: the flag of a loose load, or where the player stood
} EconomyOrder;

// What your site draws with. Or use Dear ImGui 1.92.9 in the game's context: the page is the current window.
typedef struct EconomyPage {
    const char* path;    // what follows your address and a slash
    float width;
    int start;           // 1: on the start screen, no map is open
    void (*Head)(const char* text);
    void (*Text)(const char* text);
    void (*Row)(const char* left, const char* right);
    int (*Button)(const char* text, int strong);                  // 1 when it is clicked. Two with the same words: add "##1"
    void (*Beside)(void);                                         // the next button stands beside the last
    int (*Slide)(const char* id, const char* label, float* zero_to_one, const char* value);
    int (*Field)(const char* id, char* text, int n, const char* hint);
    void (*Go)(const char* address);
    void (*Say)(const char* text);                                // a line at the foot of the page for a while
} EconomyPage;
typedef struct EconomySite {
    const char *address, *title, *slogan;                         // "yourshop.dirt"
    const char *page, *panel, *ink, *muted, *accent, *on_accent, *head, *on_head;      // colours, "#rrggbb". Null: a plain look
    float round;                                                  // of the corners
    void (*draw)(uintptr_t site, const EconomyPage* page);
} EconomySite;

typedef struct EconomyApi {
    int version;

    // ---- the company
    int (*Founded)(void);                                         // 1: a company is being played on this map. Everything about money needs that
    const char* (*Map)(void);                                     // "flower_hill"; "" while none is open
    int (*AtHome)(void);                                          // 1: this is the company's home map
    double (*Money)(void);                                        // dollars
    // Above 0 comes in, below 0 goes out. Each id counts once, for good, whatever save is loaded. 0: not enough money, or done before
    int (*Pay)(const char* id, double dollars, const char* why);
    // Pays for some of a material, or of a thing, at today's price. 0: not enough money, or it has no price
    int (*Charge)(const char* item, double amount, const char* why);

    // ---- goods
    int (*Item)(const EconomyItem* item);                         // add one, or replace what you said before. 0: the log says why
    double (*Price)(const char* item);                            // dollars, now and here. Below 0: it has none
    void (*Title)(const char* item, char* out, int n);            // the same word back when it has no title

    // ---- work
    void (*Counts)(const char* metric);                           // from your first tick: you count this. Work with it is offered only when somebody does
    void (*Measure)(const char* metric, double have);             // how much there is on this map now. Say it again whenever it changes, and after a map opens
    // The pieces of contracts whose type starts with this. Put them on the map and return 1, or 0 with a reason. Once for each save
    int (*Lays)(const char* type, int (*lay)(uintptr_t site, const char* contract, const EconomyPiece* pieces, int count, char* why, int n));

    // ---- machines. Each one that has a price has a tag, which stays with it through saves and to other maps
    uint32_t (*Tag)(uintptr_t machine);                           // 0: it has no price, or the map was only just opened
    int (*Note)(uint32_t tag, const char* key, char* out, int n); // your own text on it. 0: there is none
    void (*SetNote)(uint32_t tag, const char* key, const char* text);      // "" takes it away
    void (*Paid)(uintptr_t machine);                              // you made it out of something already paid for: do not charge for it
    // Be asked when a machine leaves for another map or for the depot: take what is yours off it and write down what you need to put it back. Return how
    // long that text is, 0 for nothing. It comes back in put() on the other map, or right here when the machine could not leave
    int (*Hauls)(const char* mod, int (*take)(uintptr_t site, const EconomyTruck* truck, char* out, int room), void (*put)(uintptr_t site, const EconomyTruck* truck, const char* text));

    // ---- the browser
    int (*Site)(const EconomySite* site);                         // add one, or replace the one with the same address
    int (*IsOpen)(void);                                          // 1 while the company's window is open: leave the keys alone
    void (*Go)(const char* address);                              // opens the window there, when a map is open

    // ---- since version 2: check economy->version before you use these
    // Deliveries. Each new order on the open map is offered to you: goods, loose loads, and machines from a shop or the depot. Return 1 to bring it, 0 to let
    // it come as always. After a map is opened, what is left of a loose load is offered again; anything else that had not come is back at the depot, or not paid
    int (*Carries)(const char* mod, int (*take)(uintptr_t site, const EconomyOrder* order));
    // Puts goods or a machine down at this place, or beside it when something stands there. exact: right there, turned like that, whatever stands there. It is
    // paid for now. The machine it became, or 0 with the reason: then nothing has changed, and you still have the order
    uintptr_t (*Deliver)(uint32_t order, double x, double z, float yaw, int exact, char* why, int n);
    double (*Tipped)(uint32_t order, double m3);                  // so much of a loose load has come out of your bed. Returns what is still to come
    void (*GiveBack)(uint32_t order);                             // you do not bring it after all: the rest comes as always
    const char* (*Company)(void);                                 // a short name of the company being played, the same for good: keep your own files apart by it. "" for none

    // ---- since version 3
    // Shows a message, and keeps it on the company's Notifications page. from: your mod's name. 0: no company is being played, so it was only shown
    int (*Notify)(const char* from, const char* text);
} EconomyApi;

typedef const EconomyApi* (*EconomyGetFn)(int version);
#ifdef __cplusplus
}
#endif
#ifdef _WIN32
#include <windows.h>
static inline const EconomyApi* EconomyBind(void) {
    HMODULE h = GetModuleHandleA("economy.dll");
    EconomyGetFn get = h ? (EconomyGetFn)(void*)GetProcAddress(h, "EconomyGet") : 0;
    const EconomyApi* api = 0;
    for (int v = ECONOMY_API; get && !api && v > 0; v--) api = get(v);
    return api;
}
#endif
