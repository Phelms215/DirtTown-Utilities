// What goes with older saves of the game: <folder>/kept/<slot>/<when it was saved>-<sum of the game's save>.toml. Who puts an older save back, by hand or
// through Steam, finds our things as they were in it. The last ten are kept, then one a day for thirty days, and no more than `most` bytes in all.
#pragma once
#include <cstdint>
#include <string>
namespace base {
constexpr uint64_t KEPT_MOST = 200ull << 20;
std::string SumOf(const std::string& save);                        // of a file of the game, which may write it meanwhile. "": it cannot be read, or it was just changed
bool Settled(const std::string& save, int seconds);                // it was written that long ago
// folder: ours. fresh: the game has just written that save. Else what there is for it already stays. ext: with its dot
bool KeepFor(const std::string& folder, const std::string& save, const std::string& text, bool fresh, std::string* why, uint64_t most = KEPT_MOST);
bool KeptFor(const std::string& folder, const std::string& save, std::string* text);      // in whichever slot it lies now
bool CopyOf(const std::string& folder, const std::string& save, uint64_t most, std::string* why);      // the save itself, as <folder>/<slot>/<when>-<sum>.save
std::string Today();                                               // "20261231"
void Thin(const std::string& folder, uint64_t most, int last = 10, int days = 30);      // folder: with a folder for each slot
}
