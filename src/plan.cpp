#include "plan.h"
#include "cables.h"
#include "host.h"
#include "hung.h"
#include "lines.h"
#include "net/plans.h"
#include "tags.h"
#include <cmath>
#include <cstring>
#include <map>

using namespace host;
namespace plan {
constexpr double AT = .06;                                         // m thick a planned pipe is drawn
static std::vector<PlanPiece> Pieces(const char* type) {
    std::vector<PlanPiece> v((size_t)std::max(0, planner->Pieces(type, nullptr, 0)));
    v.resize((size_t)std::clamp(planner->Pieces(type, v.data(), (int)v.size()), 0, (int)v.size()));
    return v;
}
static int No(char* why, int n, const char* what) { if (why && n > 0) snprintf(why, (size_t)n, "%s", what); return 0; }

// ---- what Planner asks
static int OnPole(PlanPiece* p, char* why, int n) {
    const plans::Sort* s = plans::Of(p->type);
    PlanPiece on{}; double best = 4;
    for (const PlanPiece& o : Pieces("power.pole")) if (const double d = std::hypot(o.at[0] - p->at[0], o.at[2] - p->at[2]); d < best) { best = d; on = o; }
    if (!on.id) return No(why, n, "It hangs on a wood pole. Click on one");
    for (const PlanPiece& o : Pieces(p->type)) if (o.id != p->id && std::hypot(o.at[0] - on.at[0], o.at[2] - on.at[2]) < .3) return No(why, n, "That pole has one already");
    p->at[0] = on.at[0]; p->at[1] = on.at[1] + s->up; p->at[2] = on.at[2]; p->yaw = on.yaw;
    return 1;
}
static bool Holds(const PlanPiece& p, rope::V* at) {               // may a cable be tied there, and where
    static const struct { const char* type; double up; } ON[] = { { "power.pole", 6.3 }, { "power.tower", 7 }, { "power.house", 3 }, { "power.workshop", 3.5 }, { "util.bracket", .1 }, { "util.service_loop", .4 }, { "util.pole_cabinet", .1 }, { "util.traffic_cabinet", .1 }, { "util.offmap_", 1.2 }, { "util.handhole", .05 } };
    for (const auto& o : ON) if (!strncmp(p.type, o.type, strlen(o.type))) { *at = { p.at[0], p.at[1] + o.up, p.at[2] }; return true; }
    return false;
}
static int Join(const char*, const PlanPiece* from, const PlanPiece* to, char* why, int n) {
    rope::V a, b;
    if (!Holds(*to, &b)) return No(why, n, "It goes from pole to pole, or to a traffic box or a building");
    if (!from) return 1;
    if (!Holds(*from, &a)) return No(why, n, "It cannot begin there");
    const double d = std::hypot(a.x - b.x, a.z - b.z);
    return d < .5 ? No(why, n, "That is the same place") : d > plans::SPAN_MOST ? No(why, n, "That is more than 80 m. It wants a pole between") : 1;
}
static int Path(const PlanPiece* p, int strand, PlanPoint* out, int most) {
    PlanPiece a, b; rope::V u, v;
    if (strand || !planner->Piece(p->ends[0], &a) || !planner->Piece(p->ends[1], &b) || !Holds(a, &u) || !Holds(b, &v)) return 0;
    const std::vector<rope::V> w = plans::Span(u, v, 12);
    const int n = std::min(most, (int)w.size());
    for (int i = 0; i < n; i++) out[i] = { w[(size_t)i].x, w[(size_t)i].y, w[(size_t)i].z };
    return n;
}
static double Meters(const PlanPiece* p) {
    PlanPiece a, b;
    return p->ends[0] && planner->Piece(p->ends[0], &a) && planner->Piece(p->ends[1], &b) ? std::hypot(a.at[0] - b.at[0], a.at[1] - b.at[1], a.at[2] - b.at[2]) : 0;
}
static int Needs(const PlanPiece* p, PlanNeed* out, int most) {
    const plans::Sort* s = plans::Of(p->type);
    if (!s || most < 1) return 0;
    out[0] = {}; snprintf(out[0].item, sizeof out[0].item, "%s", s->item);
    out[0].amount = s->each > 0 ? Meters(p) / s->each : 1;
    return 1;
}
static int Faces(const PlanPiece* p, PlanFace* out, int most) { const plans::Sort* s = plans::Of(p->type); return s ? looks::Faces(s->look, out, most) : 0; }
static void Check() {
    std::vector<PlanPiece> poles = Pieces("power.pole");
    for (const PlanPiece& p : Pieces("util.")) if (const plans::Sort* s = plans::Of(p.type); s && s->how == plans::HANG && p.state == PLAN_PLANNED) {
        bool on = false; for (const PlanPiece& o : poles) on |= std::hypot(o.at[0] - p.at[0], o.at[2] - p.at[2]) < .6;
        if (!on) planner->Warn(p.id, "The pole it hung on is gone");
    }
}
static void Tell() {
    const PlanSection sections[] = { { "util_data", "Data", 0x8A5CC8, Check }, { "util_water", "Water & sewer", 0x3A78C8, nullptr }, { "util_gas", "Gas", 0xD0A020, nullptr } };
    for (const PlanSection& s : sections) planner->Section(&s);
    for (const plans::Tab& t : plans::Tabs()) planner->Tab(t.path, t.title, t.order);
    for (const plans::Sort& s : plans::All()) {
        PlanKind k = {};
        k.type = s.type; k.title = s.title; k.about = s.about; k.section = s.section; k.flags = PLAN_FREE; k.needs = Needs;
        if (s.how == plans::LINE || s.how == plans::SPAN) { k.shape = PLAN_LINE; k.w = (float)AT; if (s.how == plans::SPAN) { k.join = Join; k.path = Path; } }
        else { looks::Sizes(s.look, &k.w, &k.l, &k.h); k.step = 10; if (s.how == plans::HANG) k.place = OnPole; }
        if (s.how == plans::HANG && !power) continue;              // there are no poles
        if (!planner->Tell(&k)) { ml->Log(MOD, "Planner did not take %s: its own lines in this log say why", s.type); continue; }
        if (!s.look.empty()) { PlanForm f = {}; f.size = sizeof f; f.type = s.type; f.faces = Faces; planner->Form(&f); }
        planner->Under(s.type, s.tabs);
        if (s.how == plans::LINE && planner->version >= 6) planner->Trench(s.type, pipes::COVER + .3);      // the pipe, and a little to spare
    }
}

// ---- what stands and lies on the map
static std::map<uint32_t, rope::V> stood;                          // where each was the last time we looked
static unsigned seen = 0, pipes_ = 0, wires_ = 0, hung_ = 0;
static bool restless = false;                                      // something was still on its way when we looked last: so now it may have come to rest
static void Follow() {
    bool moved = seen != planner->Changes() || pipes_ != lines::Changes() || wires_ != cables::Changes() || hung_ != hung::Changes() || restless;
    restless = false;
    std::vector<std::pair<const char*, rope::V>> set;
    for (const tags::Thing& t : tags::All()) for (const plans::Sort& s : plans::All()) if (s.set && t.item == s.set) {
        const rope::V now{ t.at[0], t.at[1], t.at[2] }; const auto was = stood.find(t.id);
        const bool rests = was != stood.end() && std::hypot(was->second.x - now.x, was->second.y - now.y, was->second.z - now.z) < .05 && std::fabs(now.y - High(now.x, now.z)) < 1.5;
        if (!rests) moved = restless = true; else set.push_back({ s.type, now });
        stood[t.id] = now;
    }
    if (!moved) return;
    for (const auto& [type, at] : set) planner->Built(type, at.x, at.z, 1.5);
    for (const lines::Fitted& f : lines::In()) planner->Built(f.plan, f.at.x, f.at.z, 1.5);
    static const char* const HUNG[hung::KINDS] = { "util.bracket", "util.service_loop", "util.pole_cabinet", "util.street_light" };
    for (const hung::Thing& t : hung::All()) if (t.here && t.firm) planner->Built(HUNG[t.kind], t.at.at[0], t.at.at[2], 1.2);
    std::vector<std::vector<rope::V>> pipe[pipes::KINDS], wire;
    const pipes::Book& book = lines::Book();
    for (const pipes::Pipe& p : book.pipes) if (const pipes::Joint *a = book.Of(p.end[0]), *b = book.Of(p.end[1]); a && b) pipe[p.kind].push_back({ a->at, b->at });
    for (const cables::Cable& c : cables::All()) if (c.up) for (const cables::Stretch& s : c.stretches) wire.push_back(s.shape);
    for (const PlanPiece& p : Pieces("util.")) if (const plans::Sort* s = plans::Of(p.type); s && p.state == PLAN_PLANNED && p.ends[0]) {
        const auto& laid = !strcmp(p.type, "util.water_pipe") ? pipe[pipes::WATER] : !strcmp(p.type, "util.sewer_pipe") ? pipe[pipes::SEWER] : !strcmp(p.type, "util.gas_pipe") ? pipe[pipes::GAS] : wire;
        PlanPiece a, b;
        if (planner->Piece(p.ends[0], &a) && planner->Piece(p.ends[1], &b) && plans::Along({ a.at[0], a.at[1], a.at[2] }, { b.at[0], b.at[1], b.at[2] }, laid, 1.5)) planner->SetState(p.id, PLAN_BUILT);
    }
    seen = planner->Changes(); pipes_ = lines::Changes(); wires_ = cables::Changes(); hung_ = hung::Changes();
}
void Open() { stood.clear(); seen = 0; restless = false; }
bool Wanted(const char* type, double x, double z, double within, double out[2]) {
    if (!planner || planner->version < 4 || !*planner->Map()) return false;
    bool any = false;
    for (const PlanPiece& p : Pieces(type)) if (const double d = std::hypot(p.at[0] - x, p.at[2] - z); p.state == PLAN_PLANNED && d < within) { within = d; out[0] = p.at[0]; out[1] = p.at[2]; any = true; }
    return any;
}
void Tick() {
    static bool told = false, shared = false;
    if (!planner || planner->version < 4) return;
    if (!told) { told = true; Tell(); }
    // Lines & Power has told its own by then. A pole and a tower carry data as well
    if (!shared && ticks > 400) { shared = true; for (const char* t : { "power.pole", "power.tower" }) { PlanKind k[256]; const int n = std::min(planner->Kinds(k, 256), 256); for (int i = 0; i < n; i++) if (!strcmp(k[i].type, t)) planner->Under(t, "power/supports, data/supports"); } }
    if (ticks < 400 || ticks % 60 != 37 || !*planner->Map() || planner->Building() || planner->IsOpen()) return;
    Follow();
}
}
