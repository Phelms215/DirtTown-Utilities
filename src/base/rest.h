// What a file has that this session has no use for, and that must not be lost by that: what stands for a thing whose item pack is missing today, all that
// hangs on such a thing, and what a newer version of ours wrote. It is taken out before the mod sees it, and goes back into the file as it was each time.
#pragma once
#include "data.h"
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace base {
struct RowKind {
    const char* section;
    const char* id;                                                // the keys that tell one row from another, "": all it has
    const char* is;                                                // it says there is one of these, and others go by its number: "thing". "": it does not. "*": it has no number, but stands for a thing all the same. "thing:guest": one of those, and its numbers are counted apart
    const char* keys;                                              // all we know, with the id. "kind<3": a number under 3, "on=yes|no": one of these, "x.*": all that begin so. Another value is of a newer version
    const char* links;                                             // keys with such a number: "pole=thing ends/0=thing ends/2=thing", "ends=thing" for each in a list, "stops%2=thing" for each
                                                                   // second one. 0 is none. "ends=+joint": that one is kept along while this row waits, as the mod may clear away what nothing holds
};
class Rest {
public:
    // Is that one missing today, though it may be back? row: where it says that there is one. null: only its number is known, it is another mod's
    using Gone = std::function<bool(const std::string& is, uint32_t id, const Table* row)>;
    void Open(Data* d, const std::vector<RowKind>& kinds, const Gone& gone);      // kinds stays where it is
    void Hold(Section s) { held.push_back(std::move(s)); }         // one the mod could not read
    void Add(Data* d) const;                                       // into what is written
    bool Out(const std::string& is, uint32_t id) const { return out.count({ is, id }) != 0; }      // it is one of those that wait, or hangs on one
    // A number is never given twice, also not that of a thing that is gone: [[next]] in the file says where to go on. Open puts one into d for all there is
    uint32_t Next(const std::string& is) const;                    // a number nothing in the file has or had
    static void Count(Data* d, const std::string& is, uint32_t next);
    static uint32_t Counted(const Data& d, const std::string& is, uint32_t least = 1);
    const std::vector<std::string>& Waits() const { return waits; }      // the items of what is missing
    size_t Size() const { return rows.size() + held.size() + more.size(); }
private:
    struct More { Section known; Table keys; };
    const std::vector<RowKind>* kinds = nullptr;
    std::vector<Section> rows, held, along; std::vector<More> more; std::map<std::string, uint32_t> next, was; std::set<std::pair<std::string, uint32_t>> out; std::vector<std::string> waits;
};
}
