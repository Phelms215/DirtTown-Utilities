// What of ours one can plan, and when a planned pipe counts as laid
#include "../src/net/plans.h"
#include "check.h"
#include <cstring>
#include <set>
using namespace plans;
#define CHECK(x) Check(#x, x)
int main() {
    std::set<std::string> types, tabs, used; for (const Tab& t : Tabs()) CHECK(tabs.insert(t.path).second);
    for (const Sort& s : All()) {
        CHECK(types.insert(s.type).second); CHECK(!strncmp(s.type, "util.", 5) && strlen(s.type) < 48 && strlen(s.item) < 48);
        std::string p = s.tabs; for (size_t i = 0; i <= p.size();) { const size_t e = std::min(p.find(", ", i), p.size()); const std::string t = p.substr(i, e - i); used.insert(t); CHECK(tabs.count(t) || t.rfind("power/", 0) == 0); i = e + 2; }
        CHECK((s.how == LINE || s.how == SPAN) == s.look.empty()); CHECK((s.how == HANG) == (s.up > 0)); CHECK((s.each > 0) == s.look.empty());
        CHECK(!s.set || !strcmp(s.set, s.item)); CHECK(!strncmp(s.item, "later_", 6) == (strstr(s.about, "only on the plan") != nullptr));
        if (s.look.empty()) continue;
        PlanFace f[256]; const int n = looks::Faces(s.look, f, 256); CHECK(n > 4 && n < 200); float w, l, h; looks::Sizes(s.look, &w, &l, &h); CHECK(w > .05f && l > .05f && h > .05f && w < 4 && l < 5 && h < 4);
        for (int i = 0; i < n; i++) for (const PlanPoint& q : f[i].p) CHECK(std::fabs(q.x) <= w / 2 + 1e-6 && std::fabs(q.z) <= l / 2 + 1e-6 && q.y >= -1e-9 && q.y <= h + 1e-6);
        CHECK(looks::Faces(s.look, f, 3) == 3);
    }
    for (const Tab& t : Tabs()) if (strchr(t.path, '/')) CHECK(used.count(t.path));
    const std::vector<V> v = Span({ 0, 6, 0 }, { 50, 6, 0 }, 10); CHECK(v.size() == 11 && std::fabs(v[5].y - 5) < 1e-6 && v[0].y == 6 && v[10].x == 50);
    const std::vector<std::vector<V>> laid{ { { 0, 0, 0 }, { 3, 0, .4 } }, { { 3, 0, .4 }, { 6, 0, 0 } } };
    CHECK(Along({ 0, 0, 0 }, { 6, 2, 0 }, laid, 1.5)); CHECK(!Along({ 0, 0, 0 }, { 9, 0, 0 }, laid, 1.5)); CHECK(!Along({ 0, 0, 3 }, { 6, 0, 3 }, laid, 1.5)); CHECK(!Along({ 0, 0, 0 }, { 6, 0, 0 }, {}, 1.5)); CHECK(!Along({ 0, 0, 0 }, { 0, 0, 0 }, laid, 1.5));
    return Done();
}
