// What of ours a map keeps over a save. The machines and what lies about on it are the game's own things and it saves them: here goes what
// only we know about them, by their numbers
#pragma once
#include "base/data.h"
#include <cstdint>

namespace keep {
void Join();                                                       // once
void Open(const std::string& map, const std::string& save);        // everything of ours starts with what was there then
void Tick(uintptr_t s);                                            // writes when something changed, and notices when the game saves
void Close();
}
