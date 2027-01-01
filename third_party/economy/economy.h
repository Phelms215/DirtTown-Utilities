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
#define ECONOMY_API 5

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
    // since version 5: an inbox
    // A line of it, with a badge of the sender's letters. small: the first words of the mail. fresh: not read yet. 1 when it is clicked
    int (*Mail)(const char* id, const char* from, const char* subject, const char* small, const char* when, int fresh);
    void (*Letter)(const char* from, const char* address, const char* to, const char* subject, const char* when);      // the top of a mail that is open
} EconomyPage;
typedef struct EconomySite {
    const char *address, *title, *slogan;                         // "yourshop.dirt"
    const char *page, *panel, *ink, *muted, *accent, *on_accent, *head, *on_head;      // colours, "#rrggbb". Null: a plain look
    float round;                                                  // of the corners
    void (*draw)(uintptr_t site, const EconomyPage* page);
} EconomySite;

// Something of yours that is sold at the edge of the map, as crops are. Pick what fits it:
//   - a material you added to the map, loose in a bed: give its name as the id, and nothing else. Economy weighs it there, in t
//   - pieces with 24 corners, as bales: give their half sizes. Those that lie on the truck and what it pulls are counted
//   - anything else, which only you can count: give has and take
typedef struct EconomyGood {
    const char* id;                                               // the material's name in the game, or a word of your own, as "mymod:hay". Keep it: demand is saved by it
    const char* name;                                             // what the player reads, in lower case: "hay". Null: made from the id
    const char *one, *many;                                       // of what: "bale", "bales". Null: t
    double price;                                                 // dollars for one. Below 0: what the game gives for the material
    float half[3];                                                // m, x y z, as the piece was made. 0: no pieces
    double (*has)(uintptr_t site, const EconomyTruck* truck);     // how much of it is on this machine. Asked twice a second while the card is up, and for each machine and trailer
    double (*take)(uintptr_t site, const EconomyTruck* truck, double amount);      // it is sold: take it off. Returns how much that really was
} EconomyGood;

// A client who wants many loads of one good. The player finds it on BidBoard, signs it, and is paid for each load
typedef struct EconomyWant {
    const char* id;                                               // never used again for another one: "mymod:hay:12"
    const char *client, *good, *text;                             // text: what they say, a sentence or two
    double amount, each;                                          // how many t or things, and dollars for one
    double hours, late_per_hour;                                  // hours of work until it has to be there, 0: no limit, and what each hour after that costs
    double reputation, needs_reputation;
    double open_hours;                                            // how long the offer stands. 0: until it is signed
} EconomyWant;

typedef struct EconomyDelivery {
    const char *good, *contract, *client;                         // contract, client: "" when it was simply sold
    double amount, dollars;
    int done;                                                     // 1: with this the client has all it ordered
} EconomyDelivery;

// How one of the company's contracts stands
enum {
    ECONOMY_NO_CONTRACT,                                          // there is none of that name, or it is off the list
    ECONOMY_OFFERED,                                              // it can be signed
    ECONOMY_TENDER,                                               // out for bids
    ECONOMY_SIGNED,                                               // under way. With percent at 100 it can be handed over
    ECONOMY_DONE,                                                 // handed over and paid
    ECONOMY_GIVEN_UP,                                             // the only way a signed one fails: being late costs money, but ends nothing
    ECONOMY_LOST                                                  // somebody else won the bids
};
typedef struct EconomyContract {
    const char *id, *name, *client;
    const char* map;                                              // as Map() says it. "" for a client who takes loads from any map
    int state;
    double percent;                                               // 0 to 100: each goal counts the same. As it was last counted, when its map is not open
    double worked, hours;                                         // hours spent on it, and those it may take, 0: no limit
} EconomyContract;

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

    // ---- since version 4: loads sold at the edge of the map
    int (*Good)(const EconomyGood* good);                         // from your first tick. Replaces what you said of it before. 0: the log says why
    double (*Demand)(const char* good);                           // 1: its plain price. Economy lets it drift from 0.8 to 1.25, and lowers it as the player sells. Below 0: nobody knows this good, or no company is being played
    int (*SetDemand)(const char* good, double demand);            // it stays there, 0.1 to 5, until you set it again. What is sold still lowers it for some hours. 0: back to drifting
    double (*SalePrice)(const char* good);                        // dollars for one at the edge of the map now, ten percent taken off. Below 0: as with Demand
    int (*Want)(const EconomyWant* want);                         // a client's offer. 0: it is known already, its good is not, or a number makes no sense
    int (*OnDelivery)(const char* mod, void (*heard)(uintptr_t site, const EconomyDelivery* d));      // after each sale, once for each good and client in the load. The texts are only good during the call. heard null: no more

    // ---- since version 5: land
    // What all that is yours on the open map is worth, in dollars: for a start, what the materials in it cost today. When the map belongs to the company this
    // raises what it gets for the land. Say it again when it changes, and after a map opens. 0 when nothing of yours stands there, below 0 while you cannot
    // tell yet: what was known stays then. includes: those of your metrics this sum has in it already, with spaces between them, so that they do not count
    // twice. Null for none. Returns 0 when Economy is not ready for this map yet: say it again a second later
    int (*Worth)(uintptr_t site, const char* mod, double dollars, const char* includes);

    // Contracts. Returns the state, ECONOMY_NO_CONTRACT when no company is being played. out may be null. Its texts are good until you call this again. Works
    // on the start screen as well, for the company one is in
    int (*Contract)(const char* id, EconomyContract* out);
    // You hear of each contract whose state or whole percent changes while a map is open, within a second. before: the state it had. One that is off the list
    // comes with the state ECONOMY_NO_CONTRACT. What changed on the start screen is not told: ask Contract after a map opens. The texts are only good
    // during the call. heard null: no more
    int (*OnContract)(const char* mod, void (*heard)(uintptr_t site, const EconomyContract* now, int before));
    const char* (*CompanyName)(void);                             // as the player wrote it. "" for none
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
