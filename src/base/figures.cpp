#include "figures.h"
#include "data.h"

namespace base {
const Point& Figures::At(const std::string& what, const std::string& name) const {
    static const Point none;
    const auto i = points.find(what + "." + name);
    return i == points.end() ? none : i->second;
}
double Figures::Number(const std::string& what, const std::string& name, double otherwise) const {
    const auto i = numbers.find(what + "." + name);
    return i == numbers.end() ? otherwise : i->second;
}
static bool Three(const Value& v, double out[3]) {
    const Array* a = std::get_if<Array>(&v.v);
    if (!a || a->size() != 3) return false;
    for (size_t i = 0; i < 3; i++) if (const double* n = std::get_if<double>(&(*a)[i].v)) out[i] = *n; else return false;
    return true;
}
bool ReadFigures(const std::string& text, Figures* out, std::string* why) {
    Data d;
    if (!Parse(text, &d, why)) return false;
    for (const Section& s : d.sections) for (const auto& [key, v] : s.table.keys) {
        const std::string name = s.name + "." + key;
        Point p;
        p.there = true;
        if (const double* n = std::get_if<double>(&v.v)) out->numbers[name] = *n;
        const Array* a = std::get_if<Array>(&v.v);
        if (!a || a->empty()) continue;
        std::vector<double> plain;
        for (const Value& x : *a) if (const double* n = std::get_if<double>(&x.v)) plain.push_back(*n);
        if (plain.size() == a->size()) out->lists[name] = plain;
        const std::string* first = std::get_if<std::string>(&(*a)[0].v);
        if (Three(v, p.at)) out->points[name] = p;                 // a point of the model itself
        else if (first && *first == "body" && a->size() == 4 && Three((*a)[3], p.at)) {
            if (const std::string* b = std::get_if<std::string>(&(*a)[1].v)) { p.body = *b; out->points[name] = p; }
        } else {
            std::vector<Point> all;
            for (const Value& x : *a) if (Three(x, p.at)) all.push_back(p);
            if (all.size() == a->size()) out->rows[name] = all;
        }
    }
    return true;
}
}
