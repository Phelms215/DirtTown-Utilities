#include "boom.h"
#include <algorithm>
#include <cmath>

namespace boom {
constexpr double RAD = 3.14159265358979 / 180, REACHED = .58, LOWEST = .66;      // m a leg goes out for the driver, and on the low side of a slope. The rest is for when a foot sinks
constexpr double HEAD = .15;                                       // m that stay free round the rider's head and shoulders

double Guard::Rise(double lower, double lead, double reach) const { return arms[0] * std::sin(lower * RAD) + (arms[1] + reach) * std::sin(lead * RAD); }
double Guard::Bad(double s, double l, double u, double r) const {
    const double lead = u - l, turned = std::fabs(s);
    const double over = std::max(0., lead - lead_max);
    if (turned >= beside[0] && turned <= beside[1]) return over + std::max(0., lead_min_beside - lead);
    const double least = r > .02 || l > low_max + .4 ? rise_min[2] : turned > .5 ? rise_min[1] : rise_min[0];
    return over + 30 * std::max(0., least - Rise(l, lead, r));
}
static double Toward(double at, double to, double rate) { return std::clamp((to - at) * 1.6 / std::max(rate, .01), -1., 1.); }
static double Near(double ask, double at, double least, double most, double over) {      // slower near an end, and not beyond it
    if (ask > 0) return ask * std::clamp((most - at) / over + (at < most ? .06 : 0), 0., 1.);
    if (ask < 0) return ask * std::clamp((at - least) / over + (at > least ? .06 : 0), 0., 1.);
    return 0;
}
double Boom::Ease(double& has, double wants, double dt) {
    const bool more = wants != 0 && has * wants >= 0 && std::fabs(wants) > std::fabs(has);
    const double step = (more ? 1 : 2.2) * dt;
    has += std::clamp(wants - has, -step, step);
    if (wants == 0 && std::fabs(has) < .01) has = 0;
    return has;
}
void Boom::Say(Ask& a, const char* what) { if (quiet > 0) return; a.says = what; quiet = 2.5; }
bool Boom::Stowed(const Read& n) const { return std::fabs(n.slew) < 1.5 && std::fabs(n.lower) < 1.2 && n.upper < 1.5 && n.reach < .08; }

// A boom that comes up against something stops. It backs off a little and does not go that way again until the lever has been let go
double Boom::Blocked(Drive& d, double at, double eased, double wants, double rate, double most, double dt, bool* hits) {
    const double went = d.known ? at - d.at : 0;
    d.at = at; d.known = true;
    d.short_of += d.asked * rate * dt - went;
    d.short_of -= d.short_of * std::min(1., dt / .5);
    if (wants == 0 || wants * d.shut < 0) d.shut = 0;
    if (d.asked == 0) d.short_of = 0;
    else if (std::fabs(d.short_of) > most && d.short_of * d.asked > 0 && d.backs <= 0) { d.shut = d.hit = d.asked > 0 ? 1 : -1; d.short_of = 0; d.backs = .5; *hits = true; }
    double gives = eased;
    if (d.backs > 0) { d.backs -= dt; d.short_of = 0; gives = -d.hit * .25; }
    else if (d.shut && gives * d.shut > 0) gives = 0;
    return d.asked = gives;
}

Ask Boom::Step(const Read& n, const Wish& w, double dt) {
    Ask a;
    quiet -= dt;
    if (fresh) { fresh = false; for (int i = 0; i < LEGS; i++) { was[i] = n.leg[i]; stands[i] = n.leg[i] > .12; } }      // the map was opened with the legs out
    const bool stowed = Stowed(n), rolls = std::fabs(n.speed) > .3;

    // ---- the legs. Each goes down until it bears. From then on a corner that is high waits for the low ones, so that the van comes up level
    double legs = std::clamp(w.legs, -1., 1.);
    if (legs != 0 && rolls) { legs = 0; Say(a, "Stop the van first"); }
    if (legs < 0 && !stowed) { legs = 0; Say(a, "Stow the boom before you lift the legs"); }
    bears = 0;
    for (int i = 0; i < LEGS; i++) {
        const double went = std::fabs(n.leg[i] - was[i]) / std::max(dt, 1e-4);
        was[i] = n.leg[i];
        if (n.leg[i] < .1) stands[i] = false;
        else if (legs > 0 && went < .04) { if (++still_leg[i] > 20) stands[i] = true; }
        else still_leg[i] = 0;
        bears += stands[i];
        const bool touches = n.gap[i] < .03;
        a.legs[i] = legs * (legs > 0 && touches ? std::clamp(1 - 90 * n.high[i], 0., 1.) : 1);
        if (legs > 0 && n.leg[i] > (touches && n.high[i] < -.01 ? LOWEST : REACHED)) { stands[i] = true; a.legs[i] = 0; }
    }
    if (legs != 0 || bears < LEGS || rolls) set = false;           // a foot sinks into soft ground: its leg goes after it with what it has left
    else if (!set) { set = true; for (int i = 0; i < LEGS; i++) stand[i] = n.corner[i]; }
    else for (int i = 0; i < LEGS; i++) if (const double low = stand[i] - n.corner[i]; low > .004) a.legs[i] = std::min(low * 8, .15);
    const bool steady = bears == LEGS && !rolls;

    // ---- what is wanted
    double s = w.slew, l = w.lower, u = w.upper, o = w.reach;
    const bool touched = s != 0 || l != 0 || u != 0 || o != 0;
    if (w.fine) { slow = !slow; Say(a, slow ? "Slow and careful" : "Normal speed"); }
    if (w.stow) {
        quiet = 0;
        if (stowing) { stowing = false; Say(a, "Stopped"); }
        else if (stowed) Say(a, "It is all stowed");
        else if (rolls) Say(a, "Stop the van first");
        else { stowing = true; Say(a, "Stowing the boom"); }
    }
    if (touched && stowing) stowing = false;
    if (stowing) {                                                 // leaning on something it would creep for ever
        const double now[4] = { n.slew, n.lower, n.upper, n.reach * 20 };
        double moved = 0;
        for (int i = 0; i < 4; i++) moved = std::max(moved, std::fabs(now[i] - stood[i]));
        waits += dt;
        if (moved > .5) { waits = 0; std::copy(now, now + 4, stood); }
        if (waits > 5) { stowing = false; quiet = 0; Say(a, "Something is in the way: the boom does not get home. Lift it or turn it first"); }
    } else { waits = 0; stood[0] = 1e9; }
    if (stowing) {                                                 // short, up clear of the van, round to the front, then down
        s = l = u = o = 0;
        const double lead = n.upper - n.lower;
        constexpr double LIFT = 18, LEAD = 14;                     // what it turns home at
        const bool clear = std::fabs(n.lower - LIFT) < 2 && std::fabs(lead - LEAD) < 2;
        if (n.reach > .02 && guard.Bad(n.slew, n.lower, n.upper, 0) <= 0 && guard.Bad(n.slew, n.lower, n.upper, n.reach) <= 0) o = Toward(n.reach, 0, rates.reach);
        else if (std::fabs(n.slew) > .4) {
            if (clear) s = Toward(n.slew, 0, rates.slew);
            else if (lead < LEAD - 2 && n.lower > LIFT + 2) { u = Toward(lead, LEAD, rates.upper); if (u > .9) l = 0; }      // first the bucket comes up
            else { l = Toward(n.lower, LIFT, rates.lower); u = Toward(n.upper, n.lower + LEAD, rates.upper); }
        } else if (n.lower > .8 || n.upper > 1.2) { u = Toward(n.upper, n.lower, rates.upper); l = lead < 4 ? Toward(n.lower, 0, rates.lower) : 0; }
        else { stowing = false; quiet = 0; Say(a, "All stowed. The legs can come up"); }
    } else if (slow) { s *= .25; l *= .25; u *= .25; o *= .25; }

    // ---- what is not allowed, whoever asks
    if (touched || stowing) {
        if (rolls) { s = l = u = o = 0; Say(a, "Stop the van first"); }
        else if (!steady && !stowing) { s = l = u = o = 0; Say(a, "Set the legs down first"); }
        else if (n.off > 9 && o > 0) { o = 0; Say(a, "The van leans: the boom must not get longer. Stow it and set the van on its legs again"); }
    }
    {   // where all of it would be by the time it has stopped. What takes the boom nearer to the van than it may be does not go: as few of them as will do
        const double bad = guard.Bad(n.slew, n.lower, n.upper, n.reach);
        const auto soon = [](double ask, double eased, double rate) {
            const double coast = rate * eased * std::fabs(eased) / 4.4;
            return ask == 0 ? coast : std::copysign(rate * (.1 * std::fabs(ask) + .3 * std::max(std::fabs(eased), std::fabs(ask) * .3)), ask);
        };
        const auto worse = [&](double S, double L, double U, double O) {      // on the way there as well
            const double before = std::max(bad, .15);
            for (const double k : { .35, .7, 1. }) for (int now = 0; now < 4; now++) {      // one of them may be late: so also with the turn, or the length, as it is
                const double turned = now & 1 ? n.slew : n.slew + soon(S, slew, rates.slew) * k, out = now & 2 ? n.reach : std::max(0., n.reach + soon(O, reach, rates.reach) * k);
                if (guard.Bad(turned, std::max(0., n.lower + soon(L, lower, rates.lower) * k), std::max(0., n.upper + soon(U, upper, rates.upper) * k), out) > before + 1e-9) return true;
            }
            return false;
        };
        if ((s != 0 || l != 0 || u != 0 || o != 0) && worse(s, l, u, o)) {
            static constexpr int TRIES[] = { 1, 2, 8, 4, 3, 9, 5, 10, 6, 12, 11, 7, 13, 14, 15 };      // which to leave out: 1 longer, 2 turning, 4 upper, 8 lower
            for (const int t : TRIES) {
                const double S = t & 2 ? 0 : s, L = t & 8 ? 0 : l, U = t & 4 ? 0 : u, O = t & 1 ? 0 : o;
                if (t != 15 && worse(S, L, U, O)) continue;
                const bool top = u > 0 && U == 0 && n.upper - n.lower > guard.lead_max - 12;
                if (!stowing && (S != s || L != l || U != u || O != o)) Say(a, top ? "The upper boom is up as far as it goes" : S != s || O != o ? "Lift the boom clear of the van first" : "The van is in the way. Lift the boom first");
                s = S; l = L; u = U; o = O;
                break;
            }
        }
    }

    // ---- nobody is squeezed: what brings the rider nearer to something stops short of it, and the way back stays free
    {
        double* const asks[4] = { &s, &l, &u, &o };
        double* const goes[4] = { &slew, &lower, &upper, &reach };
        if (n.room > HEAD + .1) for (int& k : no) k = 0;
        else if (n.room < HEAD && n.room < had_room - 5e-4) {
            for (int i = 0; i < 4; i++) if (*goes[i] != 0) { no[i] = *goes[i] > 0 ? 1 : -1; *goes[i] = 0; }
            quiet = 0; stowing = false;
        }
        had_room = n.room;
        for (int i = 0; i < 4; i++) if (no[i] && *asks[i] * no[i] > 0) { *asks[i] = 0; Say(a, "You would bump into something: the boom stops"); }
    }

    // ---- eased, slower near the ends
    s = Near(s, n.slew, -174, 174, 14); l = Near(l, n.lower, 0, 84, 5); u = Near(u, n.upper, 0, 168, 8); o = Near(o, n.reach, 0, rates.out, .4);
    Ease(slew, s, dt); Ease(lower, l, dt); Ease(upper, u, dt); Ease(reach, o, dt);
    bool side = false, high = false;
    a.slew = Blocked(turns, n.slew, slew, s, rates.slew, rates.slew * .22, dt, &side);
    a.lower = Blocked(lifts, n.lower, lower, l, rates.lower, rates.lower * .3, dt, &high);
    a.upper = Blocked(opens, n.upper, upper, u, rates.upper, rates.upper * .3, dt, &high);
    a.reach = Blocked(longer, n.reach, reach, o, rates.reach, rates.reach * .3, dt, &high);
    if (a.slew != slew) slew = 0;
    if (a.lower != lower) lower = 0;
    if (a.upper != upper) upper = 0;
    if (a.reach != reach) reach = 0;
    if (side || high) { quiet = 0; stowing = false; }
    const auto held = [](const Drive& d, double wants) { return d.shut * wants > 0; };
    if (side || held(turns, s)) Say(a, "The boom is up against something");
    else if (high || held(lifts, l) || held(opens, u) || held(longer, o)) Say(a, "The boom does not get any further: something is in the way");
    a.level = std::clamp(-n.nod * .12, -1., 1.);
    return a;
}
}
