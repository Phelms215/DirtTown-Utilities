#include "../src/net/rope.h"
#include "check.h"
using namespace rope;
#define STR_(x) #x
#define STR(x) STR_(x)
#define CHECK(...) Check(__FILE__ ":" STR(__LINE__) " " #__VA_ARGS__, (__VA_ARGS__))
#define CHECK_QUIET(...) do { if (!(__VA_ARGS__)) CHECK(__VA_ARGS__); } while (0)
static double Zero(double, double) { return 0; }
static double Most(const Line& l) { double m = 0; for (size_t i = 1; i < l.n.size(); i++) m = std::max(m, std::hypot(l.n[i].x - l.n[i - 1].x, l.n[i].z - l.n[i - 1].z)); return m; }
int main() {
    Line l; l.most = 400; l.Start(7, { 0, 1.2, 0 });
    for (int i = 0; i <= 1200; i++) CHECK_QUIET(l.Carry(i * .1, 3 * std::sin(i * .01)));      // 120 m, a little to and fro
    CHECK(l.Len() > 122 && l.Len() < 132); CHECK(Most(l) <= 1.0001);
    auto s = l.Shape(Zero); CHECK(std::fabs(s[60].y - LIES) < 1e-9); CHECK(std::fabs(s[0].y - 1.2) < 1e-9); CHECK(s[1].y < 1.2 && s[1].y > .2);      // on the ground, up to its knot
    // the middle is taken up 12 m to a pole at 40
    const int g = l.Near({ 40, 1, 3 * std::sin(4.) }, 2, s); CHECK(g > 38 && g < 46); CHECK(l.Grab(g, { 40, 1, 0 }));
    for (int i = 0; i <= 110; i++) { l.Of(HAND, 0)->at = { 40, 1 + i * .1, 0 }; CHECK_QUIET(l.Settle()); } CHECK(Most(l) <= 1.6);
    CHECK(l.Hang(2, { 40, 12, 0 })); CHECK(!l.Of(HAND, 0)); s = l.Shape(Zero); const int r = l.Of(ROLLER, 2)->s; CHECK(std::fabs(s[(size_t)r].y - 12) < 1e-9); CHECK(s[(size_t)r + 1].y < 12 && s[(size_t)r + 30].y < .1);
    CHECK(r >= std::hypot(40, 10.8)); 
    // the next at 80, the last at 118: then it hangs free between them once there is little to spare
    for (double x : { 80., 118. }) { s = l.Shape(Zero); const int k = l.Near({ x, 1, 0 }, 4, s); CHECK(k > 0 && l.Grab(k, { x, 1, 0 })); for (int i = 0; i <= 110; i++) { l.Of(HAND, 0)->at.y = 1 + i * .1; CHECK_QUIET(l.Settle()); } CHECK(l.Hang((uint32_t)x, { x, 12, 0 })); }
    CHECK(l.holds.size() == 4); for (size_t i = 1; i < l.holds.size(); i++) CHECK_QUIET(l.holds[i].s - l.holds[i - 1].s >= Far(l.holds[i].at, l.holds[i - 1].at));
    CHECK(!l.Grab(l.Len() + 5, { 0, 0, 0 }));
    // the end is walked to the winch, and pulled at until it is tight: then it does not move
    CHECK(l.Grab(l.Len(), l.End())); l.Of(HAND, 0)->at = { 135, 1, 0 }; CHECK(l.Settle()); l.Release(); l.reel = false;
    { Line t = l; CHECK(t.Grab(t.Len(), t.End())); t.Of(HAND, 0)->at = { 300, 1, 0 }; const int n = t.Of(HAND, 0)->s; CHECK(!t.Settle()); CHECK(t.Of(HAND, 0)->s == n); }
    { Line t; CHECK(t.Load(l.Save())); CHECK(t.Len() == l.Len() && t.holds.size() == l.holds.size() && std::fabs(t.n[50].x - l.n[50].x) < .01); CHECK(!t.Load("1 2")); CHECK(!t.Load("")); }
    // reel on the ground pays out when the line is lifted beside it
    { Line t; t.most = 100; t.Start(1, { 0, 1, 0 }); for (int i = 0; i < 300; i++) t.Carry(i * .1, 0); const int had = t.Len(); CHECK(t.Grab(had - 3, { 29, 1, 0 })); for (int i = 0; i < 110; i++) { t.Of(HAND, 0)->at.y = 1 + i * .1; CHECK_QUIET(t.Settle()); } CHECK(t.Len() > had && t.Len() <= 100); }
    { Line t; t.most = 20; t.Start(1, { 0, 1, 0 }); bool ok = true; for (int i = 0; i < 300; i++) ok = t.Carry(i * .1, 0); CHECK(!ok); CHECK(t.Len() == 20); }
    // laid in a zigzag and hung up in the middle: what is in the air near its roller runs straight, and it is drawn without corners
    { Line z; z.most = 200; z.Start(1, { 0, 1, 0 }); for (int i = 0; i < 600; i++) z.Carry(i * .1, 1.5 * std::sin(i * .15)); auto a = z.Shape(Zero); const int m = z.Near({ 30, 1, 0 }, 4, a); CHECK(m > 0 && z.Grab(m, { 30, 1, 0 }));
      for (int i = 0; i < 110; i++) { z.Of(HAND, 0)->at.y = 1 + i * .1; z.Settle(); } a = z.Shape(Zero); const size_t top = (size_t)z.Of(HAND, 0)->s; double worst = 1;
      const auto Bend = [](const V& p, const V& q, const V& r) { return ((q.x - p.x) * (r.x - q.x) + (q.y - p.y) * (r.y - q.y) + (q.z - p.z) * (r.z - q.z)) / std::max(1e-9, Far(p, q) * Far(q, r)); };
      for (size_t i = top + 1; i < top + 6; i++) { worst = std::min(worst, Bend(a[i - 1], a[i], a[i + 1])); worst = std::min(worst, Bend(a[2 * top - i + 1], a[2 * top - i], a[2 * top - i - 1])); }
      CHECK(worst > .97 && std::fabs(a[top].y - 11.9) < .2);
      const auto f = Smooth(a, [](const V&) { return true; }); size_t at = 0; for (const V& p : a) { while (at < f.size() && Far(f[at], p) > 1e-9) at++; CHECK_QUIET(at < f.size()); }
      double before = 1, after = 1; for (size_t i = 1; i + 1 < a.size(); i++) if (i != top) before = std::min(before, Bend(a[i - 1], a[i], a[i + 1])); for (size_t i = 1; i + 1 < f.size(); i++) if (Far(f[i], a[top]) > 1.5) after = std::min(after, Bend(f[i - 1], f[i], f[i + 1]));
      CHECK(after > before); CHECK(Smooth({}, [](const V&) { return true; }).empty()); }
    // drawing it through: slack first, then the coupling comes, slowly past the rollers
    Through w; w.Begin({ { 0, 12, 0 }, { 40, 12, 0 }, { 80, 12, 0 }, { 118, 12, 0 }, { 135, 6, 0 } }, { 60, 48, 40, 24 });
    CHECK(w.Slack() > 25); int k = 0; double t = 0; while (w.Slack() > 1e-6 && t < 200) { k = w.Draw(.8 / 60, 1 / 60.); t += 1 / 60.; } CHECK(k == 1 || k == 2); CHECK(w.front < .1); CHECK(w.Sag(0) > 1.5 && w.Sag(0) < 2); const double low = w.Pull(.8);
    while (!w.There() && t < 400) { k = w.Draw(.8 / 60, 1 / 60.); CHECK_QUIET(k == 2); t += 1 / 60.; } CHECK(w.There()); CHECK(std::fabs(w.front - w.To(3)) < .06); CHECK(w.Pull(.8) > low + .5); CHECK(w.Draw(1, 1) == 0);
    CHECK(std::fabs(w.Point(w.To(1)).y - 12) < 1e-6 && w.Point(w.To(1) / 2).y < 11);
    // too fast: it jumps out at the first roller, and stays there until someone sets it right
    w.Begin(w.at, { 41, 41, 39, 24 }); for (int i = 0; i < 6000 && k != 3; i++) k = w.Draw(2. / 60, 1 / 60.); CHECK(k == 3 && w.stuck == 1 && w.front < w.To(1)); CHECK(w.Draw(.01, .02) == 0); CHECK(w.Pull(0) > 12); w.stuck = -1; CHECK(w.Draw(.01, .02) == 2);
    // a wire tied up on one pole that fell with the other: its end lies where it reaches, and can be picked up and carried back up
    { const Ground flat = [](double, double) { return 0.; }; Line f; for (int i = 0; i <= 22; i++) f.n.push_back({ 0, i * 20.9 / 22 }); f.most = 22; f.holds = { { 0, TIED, 15, { 0, 10.5, 0 } } };
      Line was = f; CHECK(!was.Grab(22, { 0, 1, 20.9 }));
      CHECK(f.Fall(flat)); CHECK(!f.Fall(flat)); CHECK(f.n.back().z > 18 && f.n.back().z < 20); CHECK(f.Shape(flat).back().y < .1);
      CHECK(f.Grab(22, f.Shape(flat).back())); CHECK(!f.Fall(flat)); f.Of(HAND, 0)->at = { 0, 10.5, 20.9 }; CHECK(f.Settle());
      f.Release(); CHECK(f.Fall(flat)); CHECK(f.Grab(22, f.Shape(flat).back()));       // let go of up there: it drops, and is there to be picked up again
      Line low; for (int i = 0; i <= 10; i++) low.n.push_back({ 0, i * .9 }); low.holds = { { 0, TIED, 1, { 0, 1, 0 } } }; CHECK(!low.Fall(flat)); }
    return Done();
}
