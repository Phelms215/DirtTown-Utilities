#include "company.h"
#include "base/teller.h"
#include "cables.h"
#include "host.h"
#include "hung.h"
#include "lines.h"
#include "net/worth.h"
#include <algorithm>

using namespace host;
namespace company {
constexpr unsigned CALM = 400, BACK = 1560;                        // ticks: until all machines have their numbers again, and until a pole that did not come back is given up, see hung.cpp
static const EconomyApi* economy = nullptr;
static Teller teller;
static worth::Goods standing;
static unsigned looks = 0;
static bool looked = false;
void Join() { economy = EconomyBind(); }
bool WindowOpen() { return economy && economy->IsOpen(); }
void Open() { teller.Open(); standing.clear(); looks = 0; looked = false; }

static void LookAround() {                                         // machines tell nobody when they come or go
    std::vector<worth::Seen> seen;
    for (size_t i = 0; i < machine::Count(site); i++) if (const uintptr_t m = machine::Get(site, i)) for (const std::string& item : worth::STANDS) if (machine::Is(m, item.c_str())) {
        if (machine::Part b; machine::Body(m, "thing", &b)) seen.push_back({ item, { b.at[0], b.at[1], b.at[2] }, b.up[1] >= .9f, High(b.at[0], b.at[2]) });
        break;
    }
    if (worth::Goods now = worth::Standing(seen); now != standing) { standing = std::move(now); looks++; }
}
static double Sum() {
    static const char* const HUNG[hung::KINDS] = { "util.bracket", "util.service_loop", "util.pole_cabinet", "util.street_light" };
    worth::Goods g = standing;
    worth::Pipes(lines::Book(), &g);
    double meters = 0;
    for (const cables::Cable& c : cables::All()) if (c.up) meters += c.Meters();
    worth::Cable(meters, &g);
    for (const hung::Thing& t : hung::All()) if (t.here && t.firm) worth::Hung(HUNG[t.kind], &g);
    return worth::Sum(g, [](const char* item) { return economy->Price(item); });
}
void Tick() {
    if (!economy || economy->version < 5) return;
    const auto& h = hung::All();
    const bool settled = ticks >= CALM && (ticks > BACK || std::all_of(h.begin(), h.end(), [](const hung::Thing& t) { return t.here; }));
    if (settled && (!looked || ticks % Teller::EVERY == 0)) { looked = true; LookAround(); }
    teller.Tick(economy, site, MOD, ticks, settled, cables::Changes() + lines::Changes() + hung::Changes() + looks, Sum);
}
}
