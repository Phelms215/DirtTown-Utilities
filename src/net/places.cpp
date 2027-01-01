#include "places.h"
#include <algorithm>
#include <cmath>

namespace places {
static bool Three(const base::Table& t, const char* key, double out[3]) {
    const auto v = t.Numbers(key);
    if (v.size() != 3 || !std::all_of(v.begin(), v.end(), [](double d) { return std::isfinite(d); })) return false;
    std::copy(v.begin(), v.end(), out);
    return true;
}
static bool Length(double v[3]) { const double l = std::hypot(v[0], v[1], v[2]); if (l < 1e-6) return false; for (int k = 0; k < 3; k++) v[k] /= l; return true; }
bool Read(const std::string& text, std::vector<Place>* out, std::string* why) {
    base::Data d;
    if (!base::Parse(text, &d, why)) return false;
    std::vector<Place> read;
    for (const base::Table* t : d.All("place")) {
        Place p;
        const auto no = [&](const std::string& s) { *why = (p.item.empty() ? "a [[place]]" : p.item) + ": " + s; return false; };
        p.item = t->Text("item"); p.title = t->Text("title", p.item);
        if (p.item.empty()) return no("it needs an item");
        const std::string is = t->Text("is", "building");
        p.building = is == "building"; p.cabinet = is == "cabinet";
        p.what = is == "handhole" ? HANDHOLE : is == "basin" ? BASIN : is == "station" ? STATION : PLAIN;
        if (!p.building && !p.cabinet && !p.what && is != "main" && is != "steel") return no("`is` can be building, cabinet, main, steel, handhole, basin or station");
        if (const auto h = t->Numbers("half"); h.size() == 2) { p.half[0] = h[0]; p.half[1] = h[1]; }
        p.high = t->Number("high");
        p.data = Three(*t, "data", p.box);
        if (p.data && !Three(*t, "hook", p.hook)) std::copy(p.box, p.box + 3, p.hook);
        if (t->Find("out") && (!Three(*t, "out", p.out) || !Length(p.out))) return no("`out` is a direction: three numbers");
        if ((p.cabinet || p.what == HANDHOLE) && !p.data) return no("a " + is + " needs `data`, where one opens it");
        const base::Value* list = t->Find("gives");
        const auto gives = [&](const char* id) { const base::Array* a = list ? std::get_if<base::Array>(&list->v) : nullptr; return a && std::any_of(a->begin(), a->end(), [&](const base::Value& v) { const std::string* s = std::get_if<std::string>(&v.v); return s && *s == id; }); };
        for (int k = 0; k < pipes::KINDS; k++) if (t->Find(pipes::SORTS[k].id)) {
            if (!Three(*t, pipes::SORTS[k].id, p.stub[k].at)) return no(std::string("`") + pipes::SORTS[k].id + "` is a place: three numbers");
            p.stub[k].there = true; p.stub[k].gives = is == "main" || gives(pipes::SORTS[k].id);
        }
        for (int k = 0; k < pipes::KINDS; k++) if (const std::string key = std::string(pipes::SORTS[k].id) + "_out"; t->Find(key.c_str())) {
            if (!Three(*t, key.c_str(), p.out_[k].at)) return no("`" + key + "` is a place: three numbers");
            if (p.what != STATION || !p.stub[k].there) return no("`" + key + "` is the other side of a station: it needs `" + pipes::SORTS[k].id + "` as well");
            p.out_[k].there = true;
        }
        if (t->Find("up") && (!Three(*t, "up", p.up) || !Length(p.up))) return no("`up` is a direction: three numbers");
        const auto legs = t->Numbers("legs");                      // nine numbers for each: from, to, out
        if (legs.size() % 9) return no("`legs` takes nine numbers for each leg");
        for (size_t i = 0; i < legs.size(); i += 9) {
            Leg l;
            for (size_t k = 0; k < 3; k++) { l.from[k] = legs[i + k]; l.to[k] = legs[i + 3 + k]; l.out[k] = legs[i + 6 + k]; }
            if (!Length(l.out)) return no("a leg needs a way to look out");
            p.legs.push_back(l);
        }
        const auto beams = t->Numbers("beams");                    // six for each: from, to
        if (beams.size() % 6) return no("`beams` takes six numbers for each beam");
        for (size_t i = 0; i < beams.size(); i += 6) {
            Leg l;
            for (size_t k = 0; k < 3; k++) { l.from[k] = beams[i + k]; l.to[k] = beams[i + 3 + k]; l.out[k] = p.up[k]; }
            l.beam = true;
            p.legs.push_back(l);
        }
        read.push_back(std::move(p));
    }
    for (Place& p : read) {
        std::erase_if(*out, [&](const Place& q) { return q.item == p.item; });
        out->push_back(std::move(p));
    }
    return true;
}
}
