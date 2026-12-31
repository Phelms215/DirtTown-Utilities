// Data files: the part of TOML we use. Tables, [[lists of tables]], strings, numbers, true/false, arrays and { a = 1 }.
// Nothing in src/mix knows of the game or of Windows, so test/run.sh can try all of it alone.
#pragma once
#include <string>
#include <variant>
#include <vector>

namespace base {
struct Value;
using Array = std::vector<Value>;
struct Value {
    std::variant<bool, double, std::string, Array> v;
    Value() : v(false) {}
    Value(bool b) : v(b) {}
    Value(double d) : v(d) {}
    Value(int i) : v((double)i) {}
    Value(const char* s) : v(std::string(s)) {}
    Value(std::string s) : v(std::move(s)) {}
    Value(Array a) : v(std::move(a)) {}
    friend bool operator==(const Value& a, const Value& b) { return a.v == b.v; }
};
struct Table {
    std::vector<std::pair<std::string, Value>> keys;               // in the file's order
    const Value* Find(const std::string& key) const;
    double Number(const std::string& key, double otherwise = 0) const;
    std::string Text(const std::string& key, const std::string& otherwise = "") const;
    bool Flag(const std::string& key, bool otherwise = false) const;
    std::vector<double> Numbers(const std::string& key) const;
    std::vector<std::string> Texts(const std::string& key) const;
    Table& Set(const std::string& key, Value v);
    void Drop(const std::string& key);
};
struct Section { std::string name; bool listed; Table table; };    // [name] or [[name]]
struct Data {
    Table top;
    std::vector<Section> sections;
    const Table* One(const std::string& name) const;
    std::vector<const Table*> All(const std::string& name) const;
    Table& Add(const std::string& name, bool listed = true);
};
bool Parse(const std::string& text, Data* out, std::string* why);  // why: "line 12: ..."
std::string Write(const Data& d);
}
