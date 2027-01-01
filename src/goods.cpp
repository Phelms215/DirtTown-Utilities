#include "goods.h"
#include "game/hold.h"
#include "van.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <utility>
#include <vector>

using namespace host;
namespace goods {
static_assert(sizeof(HandPose) == sizeof(Pose));
constexpr float Q = .7071068f;
enum Way { AHEAD, ACROSS, FLAT };                                  // held with its long side ahead; across the body; a reel, by its rims
struct Sort {
    const char *id, *title, *word, *model;
    HandHalf half;                                                 // to the game each is a box of this size, and no two are alike. It takes none under 10 cm or 13.5 liters
    float kg;
    Way way;
    float lies[3];                                                 // where the model's own origin is in that box
    int turn;                                                      // quarter turns of the model about its left side in there
};
// The models' origins: what hangs on a pole has it at the pole, its front away from it. A reel's and a pipe's are in their middle
static const Sort SORTS[KINDS] = {
    { "utilities.bracket", "Data bracket", "item", "util_pole_bracket_piece.mesh", { .1213f, .0913f, .3113f }, 6, AHEAD, { 0, .035f, 0 }, 0 },
    { "utilities.loop", "Service loop with splice box", "loop", "util_pole_loop_piece.mesh", { .8213f, .2513f, .2113f }, 16, ACROSS, { 0, .054f, 0 }, 0 },
    { "utilities.pole_box", "Pole box", "box ", "util_pole_box_piece.mesh", { .3013f, .4513f, .2713f }, 20, ACROSS, { .05f, -.05f, -.118f }, 0 },
    { "utilities.light", "Street light", "lamp", "util_street_light_piece.mesh", { .1213f, .1513f, .9513f }, 13, AHEAD, { 0, -.18f, -.90f }, 0 },
    { "utilities.reel", "Data cable, 150 m", "reel", "util_data_reel_piece.mesh", { .2613f, .2613f, .1713f }, 14, FLAT, { 0, 0, 0 }, 0 },
    { "utilities.reel_out", "Data cable", "reel", "util_data_reel_piece.mesh", { .2613f, .2613f, .1793f }, 12, FLAT, { 0, 0, 0 }, 0 },
    { "utilities.water", "Water pipe, 3 m", "pipe", "util_water_pipe_piece.mesh", { .0713f, .0713f, .9013f }, 9, ACROSS, { 0, 0, 0 }, 0 },
    { "utilities.sewer", "Sewer pipe, 3 m", "pipe", "util_sewer_pipe_piece.mesh", { .1013f, .1013f, .9213f }, 11, ACROSS, { 0, 0, 0 }, 0 },
    { "utilities.gas", "Gas pipe, 3 m", "pipe", "util_gas_pipe_piece.mesh", { .0513f, .0513f, .9117f }, 6, ACROSS, { 0, 0, 0 }, 0 },
    { "utilities.water_valve", "Water shutoff valve", "part", "util_water_valve_piece.mesh", { .1213f, .1713f, .3753f }, 16, AHEAD, { 0, 0, -.265f }, 1 },
    { "utilities.gas_valve", "Gas shutoff valve", "part", "util_gas_valve_piece.mesh", { .1113f, .1713f, .3753f }, 13, AHEAD, { 0, 0, -.265f }, 1 },
    { "utilities.water_meter", "Water meter", "part", "util_water_meter_piece.mesh", { .2353f, .2813f, .0853f }, 11, ACROSS, { -.19f, -.2753f, 0 }, 0 },
    { "utilities.gas_meter", "Gas meter", "part", "util_gas_meter_piece.mesh", { .2353f, .3613f, .0853f }, 15, ACROSS, { -.19f, -.3553f, 0 }, 0 },
};
const char* Title(Kind k) { return SORTS[k].title; }
const char* Id(Kind k) { return SORTS[k].id; }
static HandGrip Grip(Kind k) {                                     // the left hand first
    const Sort& s = SORTS[k];
    const float x = s.half.x - .02f, z = s.half.z;
    if (s.way == FLAT) return { { 0, Q, 0, Q }, { { 0, 0, .25f, 0 }, { 0, 0, -.25f, 0 } }, { { 0, 1, 0, 0 }, { 0, 1, 0, 0 } } };
    if (s.way == ACROSS && z > .5f) return { { 0, Q, 0, Q }, { { 0, 0, .28f, 0 }, { 0, 0, -.28f, 0 } }, { { 0, 1, 0, 0 }, { 0, 1, 0, 0 } } };      // a pipe
    if (s.way == ACROSS) return { { 0, 0, 0, 1 }, { { std::min(x, .24f), -s.half.y * .6f, 0, 0 }, { -std::min(x, .24f), -s.half.y * .6f, 0, 0 } }, { { 0, 1, 0, 0 }, { 0, 1, 0, 0 } } };
    return { { 0, 0, 0, 1 }, { { x, 0, -z * .7f, 0 }, { -x, 0, -z * .7f, 0 } }, { { -1, 0, 0, 0 }, { 1, 0, 0, 0 } } };
}

// ---- drawn
static int models[KINDS];
static void DrawIt(Kind k, const HandPose* at) {
    Pose p;
    memcpy(&p, at, sizeof p);
    const float* l = SORTS[k].lies;
    for (int i = 0; i < 3; i++) p.at[i] += p.x[i] * l[0] + p.y[i] * l[1] + p.z[i] * l[2];
    for (int t = 0; t < SORTS[k].turn; t++) for (int i = 0; i < 3; i++) { const float y = p.y[i]; p.y[i] = p.z[i]; p.z[i] = -y; }
    p.at[3] = p.at[2];
    game::Draw(site, models[k], p);
}

// ---- telling Hand Tools of them
static int now_held = -1;
static unsigned held_at = 0;
bool Held(Kind* k) {
    if (now_held < 0 || ticks - held_at > 2) return false;
    *k = (Kind)now_held;
    return true;
}
template <int I> static void HeldOne(HandHeld* h) {
    if (h->site != site || !ticks) return;
    now_held = I; held_at = ticks;
    work::Held((Kind)I, h);
}
template <int I> static void DrawOne(uintptr_t s, const HandPose* at, int) { if (s == site && ticks) DrawIt((Kind)I, at); }
static void LetGo(uintptr_t) { now_held = -1; work::LetGo(); }
template <int... I> static void Tell(std::integer_sequence<int, I...>) {
    static void (*const held[])(HandHeld*) = { HeldOne<I>... };
    static void (*const draw[])(uintptr_t, const HandPose*, int) = { DrawOne<I>... };
    for (int i = 0; i < KINDS; i++) {
        HandTool t{};
        t.id = SORTS[i].id; t.word = SORTS[i].word; t.half = SORTS[i].half; t.kg = SORTS[i].kg; t.grip = Grip((Kind)i);
        t.held = held[i]; t.draw = draw[i]; t.let_go = LetGo;
        if (!hands->AddTool(&t)) ml->Log(MOD, "Hand Tools did not take %s", t.id);
    }
}
void Join() { Tell(std::make_integer_sequence<int, KINDS>{}); }

// ---- in and out of the hands
static struct { bool on = false; Kind k = BRACKET; int tries = 0; } swap;
static unsigned ours = 0;                                          // when this mod last put something in or out of the hands
bool TakeUp(Kind k) { return hands->TakeUp(site, SORTS[k].id) != 0; }
void Give(Kind k) {
    if (carried < 0 && TakeUp(k)) return;
    const double low[3] = { me[0] + ahead[0] * .6, me[1] - .9, me[2] + ahead[1] * .6 };
    Put(k, low, yaw);
}
void UseUp() { ours = ticks; if (const int c = game::Carried(site); c >= 0) game::RemoveRock(site, (size_t)c); now_held = -1; }
void Swap(Kind k) { UseUp(); swap = { true, k, 0 }; if (TakeUp(k)) swap.on = false; }
bool Swapping() { return swap.on; }
bool Go(const double feet[3]) {
    Kind k;
    const bool has = Held(&k);
    if (!game::SetPlayer(site, feet, (float)std::atan2(ahead[0], ahead[1]))) return false;
    if (has) { UseUp(); swap = { true, k, 0 }; }                   // the game takes it out of the hands: a tick later they have it again
    return true;
}

struct Waiting { Kind k; double at[3]; float yaw; int tries; };
static std::vector<Waiting> waiting;
static bool Try(Waiting& w) {
    const HandHalf h = SORTS[w.k].half;
    const double at[3] = { w.at[0], w.at[1] + h.y + .01 + .05 * w.tries, w.at[2] };
    if (game::AddPiece(site, { h.x, h.y, h.z }, SORTS[w.k].kg, at, w.yaw)) return true;
    w.tries = std::min(w.tries + 1, 40);
    return false;
}
bool Put(Kind k, const double at[3], double yaw_) {
    Waiting w{ k, { at[0], at[1], at[2] }, (float)yaw_, 0 };
    if (Try(w)) return true;
    waiting.push_back(w);
    return false;
}
static int KindOf(size_t rock) {
    for (int i = 0; i < KINDS; i++) { const HandHalf h = SORTS[i].half; if (game::IsPiece(site, rock, { h.x, h.y, h.z })) return i; }
    return -1;
}
// A map has ten thousand loose rocks and a handful of these. So the rocks are gone through once a tick, for all who ask, and again when there
// are more or fewer of them. Whoever uses one looks at it with KindOf first
static const std::vector<size_t>& Pieces() {
    static std::vector<size_t> v;
    static uintptr_t of = 0;
    static unsigned at = 0;
    static size_t n = 0;
    if (of == site && at == ticks && n == game::Rocks(site)) return v;
    of = site; at = ticks; n = game::Rocks(site);
    game::Pieces(site, &v);
    return v;
}
std::vector<Lying> All(Kind k) {
    std::vector<Lying> v;
    const std::vector<size_t>& pieces = Pieces();
    for (size_t at = pieces.size(); at-- > 0;) {
        const size_t i = pieces[at];
        Pose p;
        if ((int)i == carried || KindOf(i) != k || !game::RockAt(site, i, &p)) continue;
        v.push_back({ i, { p.at[0], p.at[1], p.at[2] }, (float)std::atan2(p.z[0], p.z[2]) });
    }
    return v;
}
void Take(size_t rock) { game::RemoveRock(site, rock); }
// A bucket that moves briskly carries its rider along, but what they hold drags behind, goes through its floor, and the game takes it
// for lost. It is put back into their hands. Who drops it themselves has it right before them
static void KeepAboard() {
    static int had = -1;
    static unsigned at = 0;
    if (carried >= 0) { had = now_held; at = ticks; return; }
    if (had < 0) return;
    const Kind k = (Kind)had;
    had = -1;
    if (ticks - at > 3 || ticks - ours <= 4 || swap.on || !van::InBucket()) return;
    double within = 4;
    size_t rock = 0;
    for (const Lying& l : All(k)) if (const double d = std::hypot(l.at[0] - me[0], l.at[1] - me[1], l.at[2] - me[2]); d < within) { within = d; rock = l.rock; }
    if (within >= 4 || within < .95) return;
    game::RemoveRock(site, rock);
    swap = { true, k, 0 };
}

// ---- what is delivered: a crate or a bundle that lies still is set down as what is in it
struct Crate { const char* item; Kind kind; int n; };
static const Crate CRATES[] = {
    { "util_pole_bracket", BRACKET, 1 }, { "util_service_loop", LOOP, 1 }, { "util_pole_cabinet", POLE_BOX, 1 }, { "util_street_light", LIGHT, 1 }, { "util_data_reel", REEL, 4 },
    { "util_water_pipe", WATER, 1 }, { "util_sewer_pipe", SEWER, 1 }, { "util_gas_pipe", GAS, 1 },
    { "util_water_valve", WATER_VALVE, 1 }, { "util_gas_valve", GAS_VALVE, 1 }, { "util_water_meter", WATER_METER, 1 }, { "util_gas_meter", GAS_METER, 1 },
};
static void Unpack() {
    static uintptr_t was = 0;
    static double p0[3];
    static int still = 0;
    for (size_t i = 0; i < game::Machines(site); i++) {
        const uintptr_t m = game::Machine(site, i);
        const Crate* crate = CRATES;
        double at[3];
        while (crate != std::end(CRATES) && !machine::Is(m, crate->item)) crate++;
        if (crate == std::end(CRATES) || !game::Where(m, at)) continue;
        const double moved = std::fabs(at[0] - p0[0]) + std::fabs(at[1] - p0[1]) + std::fabs(at[2] - p0[2]);
        if (m != was || !(moved <= .02)) { was = m; memcpy(p0, at, sizeof p0); still = 0; return; }
        if (++still < 4) return;
        was = 0;
        float turn = 0;
        game::Yaw(site, i, &turn);
        if (!game::SendBack(site, i)) return;
        const HandHalf h = SORTS[crate->kind].half;
        const double wide = 2 * (h.x + .03);
        for (int k = 0; k < crate->n; k++) {                       // side by side, and not on the ground under a truck's bed when it lies on one
            const double off = (k - (crate->n - 1) / 2.) * wide, x = at[0] + std::cos(turn) * off, z = at[2] - std::sin(turn) * off, g = game::Ground(site, x, z);
            const double to[3] = { x, std::isfinite(g) && at[1] - g < .9 ? g : at[1] - .1, z };
            Put(crate->kind, to, turn);
        }
        return;
    }
    was = 0;
}
void Open() {
    now_held = -1; swap = {}; waiting.clear();
    for (int k = 0; k < KINDS; k++) models[k] = Model(SORTS[k].model);
}
void Tick() {
    KeepAboard();
    if (swap.on && (TakeUp(swap.k) || ++swap.tries > 40)) {
        if (swap.tries > 40) { const double at[3] = { me[0], me[1] - .6, me[2] }; Put(swap.k, at, yaw); }
        swap.on = false;
    }
    if (ticks % 15) return;
    Unpack();
    std::erase_if(waiting, Try);
}
}
