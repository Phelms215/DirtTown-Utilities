#include "rest.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <utility>

namespace base {
static std::vector<std::string> Split(const std::string& s, char at) { std::vector<std::string> v; std::string w; for (char c : s + at) if (c == at) { if (!w.empty()) v.push_back(w); w.clear(); } else w += c; return v; }
static std::string Key(const std::string& k) { return k.substr(0, k.find_first_of("<=/%")); }
static uint32_t Number(const Value* v) { const double* d = v ? std::get_if<double>(&v->v) : nullptr; return d && *d >= 1 && *d < 4e9 ? (uint32_t)*d : 0; }
static bool Same(const Value& a, const Value& b) {
    if (a.v.index() != b.v.index()) return false;
    if (const Array* x = std::get_if<Array>(&a.v)) { const Array& y = std::get<Array>(b.v); if (x->size() != y.size()) return false; for (size_t i = 0; i < y.size(); i++) if (!Same((*x)[i], y[i])) return false; return true; }
    if (const double* x = std::get_if<double>(&a.v)) return *x == std::get<double>(b.v);
    if (const bool* x = std::get_if<bool>(&a.v)) return *x == std::get<bool>(b.v);
    if (const std::string* x = std::get_if<std::string>(&a.v)) return *x == std::get<std::string>(b.v);
    return false;
}
static bool Same(const Value* a, const Value* b) { return a && b ? Same(*a, *b) : a == b; }
static const RowKind* Of(const std::vector<RowKind>& kinds, const std::string& section) { for (const RowKind& k : kinds) if (section == k.section) return &k; return nullptr; }
static bool Strange(const RowKind& k, const Table& t) {                // it has a value that only a newer version knows
    for (const std::string& s : Split(k.keys, ' ')) {
        const size_t i = s.find_first_of("<="); if (i == std::string::npos) continue;
        const Value* v = t.Find(Key(s)); if (!v) continue; const std::string may = s.substr(i + 1);
        if (s[i] == '<') { const double* d = std::get_if<double>(&v->v); if (d && *d >= atof(may.c_str())) return true; continue; }
        const std::string* w = std::get_if<std::string>(&v->v); const std::vector<std::string> all = Split(may, '|'); if (w && std::find(all.begin(), all.end(), *w) == all.end()) return true;
    }
    return false;
}
namespace { struct Link { std::string is; uint32_t id; bool along; }; }
static std::vector<Link> Links(const RowKind& k, const Table& t) {
    std::vector<Link> all;
    for (const std::string& s : Split(k.links, ' ')) {
        const size_t e = s.find('='), c = s.find_first_of("/%"); const Value* v = t.Find(Key(s)); if (!v || e == std::string::npos) continue;
        const bool along = s[e + 1] == '+', one = c < e && s[c] == '/', each = c < e && s[c] == '%'; const size_t n = c < e ? (size_t)atoi(s.c_str() + c + 1) : 0; const std::string is = s.substr(e + 1 + along);
        if (const Array* a = std::get_if<Array>(&v->v)) { for (size_t i = 0; i < a->size(); i++) if (one ? i == n : !each || i % n == 0) if (const uint32_t id = Number(&(*a)[i])) all.push_back({ is, id, along }); }
        else if (const uint32_t id = Number(v)) all.push_back({ is, id, along });
    }
    return all;
}
static std::string Is(const RowKind& k) { return std::string(k.is).substr(0, std::string(k.is).find(':')); }
static std::string Counts(const RowKind& k) { const std::string s = k.is; return s.substr(s.find(':') + 1); }
static uint32_t IdOf(const RowKind& k, const Table& t) { return *k.is && *k.is != '*' ? Number(t.Find(Key(k.id))) : 0; }

void Rest::Open(Data* d, const std::vector<RowKind>& all, const Gone& gone) {
    kinds = &all; rows.clear(); held.clear(); along.clear(); more.clear(); next.clear(); was.clear(); out.clear(); waits.clear(); std::vector<Section> in = std::move(d->sections); d->sections.clear();
    const auto high = [&](const std::string& is, uint32_t n) { uint32_t& h = next[is]; h = std::max(h, n + 1); };
    std::set<std::pair<std::string, uint32_t>> here, asked; std::vector<const RowKind*> of; std::vector<char> off(in.size(), 0);
    for (size_t i = 0; i < in.size(); i++) {
        const Section& s = in[i]; const RowKind* k = Of(all, s.name); of.push_back(k);
        if (s.name == "next") { off[i] = 2; if (const uint32_t n = Number(s.table.Find("number"))) { high(s.table.Text("of"), n - 1); was[s.table.Text("of")] = 1; } continue; }
        if (!k) { off[i] = 1; continue; }
        const uint32_t n = IdOf(*k, s.table); if (n) { high(Counts(*k), n); here.insert({ Is(*k), n }); }
        if (Strange(*k, s.table)) { off[i] = 1; if (n) out.insert({ Is(*k), n }); }
        else if ((n || *k->is == '*') && gone && gone(Is(*k), n, &s.table)) { off[i] = 1; if (n) out.insert({ Is(*k), n }); waits.push_back(s.table.Text("item", *k->is == '*' ? k->is + 1 : "")); }
    }
    for (bool again = true; again;) {                              // what hangs on it, and what hangs on that
        again = false;
        for (size_t i = 0; i < in.size(); i++) if (of[i] && !off[i]) {
            const uint32_t n = IdOf(*of[i], in[i].table); bool with = n && out.count({ Is(*of[i]), n });
            for (const Link& l : Links(*of[i], in[i].table)) { const std::pair<std::string, uint32_t> p{ l.is, l.id }; if (gone && !here.count(p) && asked.insert(p).second && gone(l.is, l.id, nullptr)) out.insert(p); with = with || out.count(p); }
            if (with) { off[i] = 1; again = true; if (n) out.insert({ Is(*of[i]), n }); }
        }
    }
    std::set<std::pair<std::string, uint32_t>> need; for (size_t i = 0; i < in.size(); i++) if (of[i] && off[i] == 1) for (const Link& l : Links(*of[i], in[i].table)) if (l.along) need.insert({ l.is, l.id });
    for (size_t i = 0; i < in.size(); i++) if (of[i] && !off[i]) if (const uint32_t n = IdOf(*of[i], in[i].table); n && need.count({ Is(*of[i]), n })) along.push_back(in[i]);
    for (size_t i = 0; i < in.size(); i++) {
        if (off[i] == 2) continue;
        if (off[i]) { rows.push_back(std::move(in[i])); continue; }
        std::set<std::string> known; std::vector<std::string> any; for (const std::string& s : Split(of[i]->keys, ' ')) if (s.back() == '*') any.push_back(s.substr(0, s.size() - 1)); else known.insert(Key(s));
        More m{ { in[i].name, in[i].listed, {} }, {} }; for (const auto& [key, v] : in[i].table.keys) (known.count(key) || std::any_of(any.begin(), any.end(), [&, k = key](const std::string& a) { return k.rfind(a, 0) == 0; }) ? m.known.table : m.keys).Set(key, v);
        if (!m.keys.keys.empty()) { if (*of[i]->id) { Table id; for (const std::string& s : Split(of[i]->id, ' ')) if (const Value* v = m.known.table.Find(s)) id.Set(s, *v); m.known.table = std::move(id); } more.push_back(std::move(m)); }
        d->sections.push_back(std::move(in[i]));
    }
    for (const auto& [is, n] : next) { if (was.count(is)) was[is] = n; Count(d, is, n); }
}
void Rest::Add(Data* d) const {
    for (const auto& [is, n] : was) if (!Counted(*d, is, 0)) Count(d, is, n);
    const size_t own = d->sections.size();
    for (const std::vector<Section>* v : { &rows, &along }) for (const Section& r : *v) {
        const RowKind* k = Of(*kinds, r.name); bool again = false;     // the player made another of it since: that one counts
        if (k && *k->id) for (size_t i = 0; i < own && !again; i++) if (d->sections[i].name == r.name) { again = true; for (const std::string& s : Split(k->id, ' ')) again = again && Same(d->sections[i].table.Find(s), r.table.Find(s)); }
        if (!again) d->sections.push_back(r);
    }
    d->sections.insert(d->sections.end(), held.begin(), held.end());
    std::vector<char> used(own, 0);
    for (const More& m : more) for (size_t i = 0; i < own; i++) {
        Section& s = d->sections[i]; if (s.name != m.known.name || used[i]) continue;
        bool same = true; if (m.known.listed) for (const auto& [key, v] : m.known.table.keys) same = same && Same(s.table.Find(key), &v);
        if (!same) continue;
        used[i] = 1; for (const auto& [key, v] : m.keys.keys) if (!s.table.Find(key)) s.table.Set(key, v);
        break;
    }
}
uint32_t Rest::Next(const std::string& is) const { const auto i = next.find(is); return i == next.end() ? 1 : i->second; }
void Rest::Count(Data* d, const std::string& is, uint32_t n) { d->Add("next").Set("of", is).Set("number", (double)n); }
uint32_t Rest::Counted(const Data& d, const std::string& is, uint32_t least) { for (const Table* t : d.All("next")) if (t->Text("of") == is) least = std::max(least, Number(t->Find("number"))); return least; }
}
