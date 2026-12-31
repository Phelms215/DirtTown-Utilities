#include "data.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace base {
const Value* Table::Find(const std::string& key) const {
    for (const auto& [k, v] : keys) if (k == key) return &v;
    return nullptr;
}
double Table::Number(const std::string& key, double otherwise) const {
    const Value* v = Find(key); const double* d = v ? std::get_if<double>(&v->v) : nullptr;
    return d ? *d : otherwise;
}
std::string Table::Text(const std::string& key, const std::string& otherwise) const {
    const Value* v = Find(key); const std::string* s = v ? std::get_if<std::string>(&v->v) : nullptr;
    return s ? *s : otherwise;
}
bool Table::Flag(const std::string& key, bool otherwise) const {
    const Value* v = Find(key); const bool* b = v ? std::get_if<bool>(&v->v) : nullptr;
    return b ? *b : otherwise;
}
template <class T> static std::vector<T> List(const Value* v) {
    std::vector<T> out;
    if (const Array* a = v ? std::get_if<Array>(&v->v) : nullptr) for (const Value& x : *a) if (const T* t = std::get_if<T>(&x.v)) out.push_back(*t);
    return out;
}
std::vector<double> Table::Numbers(const std::string& key) const { return List<double>(Find(key)); }
std::vector<std::string> Table::Texts(const std::string& key) const { return List<std::string>(Find(key)); }
void Table::Drop(const std::string& key) { std::erase_if(keys, [&](const auto& k) { return k.first == key; }); }
Table& Table::Set(const std::string& key, Value v) {
    for (auto& [k, old] : keys) if (k == key) { old = std::move(v); return *this; }
    keys.emplace_back(key, std::move(v));
    return *this;
}
const Table* Data::One(const std::string& name) const {
    for (const Section& s : sections) if (s.name == name) return &s.table;
    return nullptr;
}
std::vector<const Table*> Data::All(const std::string& name) const {
    std::vector<const Table*> out;
    for (const Section& s : sections) if (s.name == name) out.push_back(&s.table);
    return out;
}
Table& Data::Add(const std::string& name, bool listed) { sections.push_back({ name, listed, {} }); return sections.back().table; }

namespace {
struct Reader {
    const std::string& t; size_t i = 0; int line = 1; std::string why;
    bool Fail(const char* what) { if (why.empty()) why = "line " + std::to_string(line) + ": " + what; return false; }
    char At() const { return i < t.size() ? t[i] : '\0'; }
    void Blank() { while (At() == ' ' || At() == '\t' || At() == '\r') i++; }
    void Skip() {                                                  // blanks, comments and line ends
        for (;;) {
            Blank();
            if (At() == '#') while (i < t.size() && At() != '\n') i++;
            if (At() != '\n') return;
            i++; line++;
        }
    }
    bool End() {
        Blank();
        if (At() == '#') while (i < t.size() && At() != '\n') i++;
        return i >= t.size() || At() == '\n' || Fail("something after the value");
    }
    static bool Bare(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'; }
    bool Key(std::string* k) {
        k->clear();
        if (At() == '"') return Str(k);
        while (Bare(At())) *k += t[i++];
        return !k->empty() || Fail("a name was expected");
    }
    bool Str(std::string* s) {
        s->clear(); i++;
        while (At() != '"') {
            if (i >= t.size() || At() == '\n') return Fail("the text has no closing quote");
            if (At() == '\\') {
                i++;
                switch (At()) {
                    case 'n': *s += '\n'; break;
                    case 't': *s += '\t'; break;
                    case 'r': *s += '\r'; break;
                    case '"': *s += '"'; break;
                    case '\\': *s += '\\'; break;
                    default: return Fail("this \\ is not known");
                }
                i++;
            } else *s += t[i++];
        }
        i++;
        return true;
    }
    bool Val(Value* v, int depth = 0) {
        Blank();
        if (At() == '"') { std::string s; if (!Str(&s)) return false; *v = s; return true; }
        if (At() == '[') {
            if (depth > 4) return Fail("lists too deep");
            i++; Array a;
            for (;;) {
                Skip();
                if (At() == ']') { i++; *v = a; return true; }
                Value x; if (!Val(&x, depth + 1)) return false;
                a.push_back(x); Skip();
                if (At() == ',') i++; else if (At() != ']') return Fail("a , or ] was expected");
            }
        }
        if (At() == '{') {                                         // { a = 1, b = 2 } becomes the list "a", 1, "b", 2
            if (depth > 4) return Fail("lists too deep");
            i++; Array a;
            for (;;) {
                Blank();
                if (At() == '}') { i++; *v = a; return true; }
                std::string k; Value x;
                if (!Key(&k)) return false;
                Blank();
                if (At() != '=') return Fail("a = was expected");
                i++;
                if (!Val(&x, depth + 1)) return false;
                a.push_back(k); a.push_back(x); Blank();
                if (At() == ',') i++; else if (At() != '}') return Fail("a , or } was expected");
            }
        }
        std::string w; while (Bare(At()) || At() == '+') w += t[i++];
        if (w == "true" || w == "false") { *v = w == "true"; return true; }
        char* end = nullptr; const double d = std::strtod(w.c_str(), &end);
        if (w.empty() || *end || !std::isfinite(d)) return Fail("this is no value");
        *v = d; return true;
    }
    bool Run(Data* out) {
        Table* into = &out->top;
        for (Skip(); i < t.size(); Skip()) {
            if (At() == '[') {
                i++; const bool listed = At() == '['; if (listed) i++;
                std::string k; Blank(); if (!Key(&k)) return false; Blank();
                if (At() != ']') return Fail("a ] was expected");
                i++;
                if (listed && At() != ']') return Fail("a second ] was expected");
                if (listed) i++;
                if (!listed && out->One(k)) return Fail("this table is there twice");
                if (!End()) return false;
                into = &out->Add(k, listed);
                continue;
            }
            std::string k; Value v;
            if (!Key(&k)) return false;
            if (into->Find(k)) return Fail("this name is there twice");
            Blank();
            if (At() != '=') return Fail("a = was expected");
            i++;
            if (!Val(&v) || !End()) return false;
            into->Set(k, std::move(v));
        }
        return true;
    }
};
void Put(std::string& o, const Value& v) {
    if (const bool* b = std::get_if<bool>(&v.v)) o += *b ? "true" : "false";
    else if (const double* d = std::get_if<double>(&v.v)) {
        char n[40]; snprintf(n, sizeof n, "%.17g", std::isfinite(*d) ? *d : 0.0);
        char s[40]; snprintf(s, sizeof s, "%.10g", *d);
        o += std::strtod(s, nullptr) == *d ? s : n;               // short when that says the same
    } else if (const std::string* s = std::get_if<std::string>(&v.v)) {
        o += '"';
        for (char c : *s) switch (c) {
            case '\n': o += "\\n"; break;
            case '\t': o += "\\t"; break;
            case '\r': o += "\\r"; break;
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            default: o += c;
        }
        o += '"';
    } else {
        o += '['; bool first = true;
        for (const Value& x : std::get<Array>(v.v)) { if (!first) o += ", "; first = false; Put(o, x); }
        o += ']';
    }
}
void Put(std::string& o, const Table& t) {
    for (const auto& [k, v] : t.keys) {
        bool bare = !k.empty(); for (char c : k) bare = bare && Reader::Bare(c);
        if (bare) o += k; else Put(o, Value(k));
        o += " = "; Put(o, v); o += '\n';
    }
}
}
bool Parse(const std::string& text, Data* out, std::string* why) {
    *out = {};
    Reader r{ text, 0, 1, {} };
    if (r.Run(out)) return true;
    if (why) *why = r.why;
    return false;
}
std::string Write(const Data& d) {
    std::string o; Put(o, d.top);
    for (const Section& s : d.sections) { o += s.listed ? "\n[[" + s.name + "]]\n" : "\n[" + s.name + "]\n"; Put(o, s.table); }
    return o;
}
}
