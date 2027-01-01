// Files that survive a crash: written beside the old one, checked, then moved over it. The last good ones are kept.
#pragma once
#include <string>
namespace base {
bool ReadFile(const std::string& path, std::string* out);
bool SaveSafely(const std::string& path, const std::string& text, std::string* why);
// The newest that is whole: path, then path.1, path.2, path.3. *from says which one it was.
bool LoadSafely(const std::string& path, std::string* text, std::string* from);
// Where a save's file cannot be written, its text goes into a spare one beside it: under that save's name, so that no other game takes it or clears it.
// left: the file of a map that was not saved yet, whose place this one takes, or "". It goes only when its text is safe. false: own is not written, try again
bool Keep(const std::string& own, const std::string& left, const std::string& text, std::string* why);
// Which file goes with a save: its own, the spare one, or the one of the new game, when its first save was made while the game closed. That may be one of
// those set back: another new game was begun on the map since
std::string Latest(const std::string& own, const std::string& fresh, const std::string& save);
void SetBack(const std::string& path);                             // makes room for the next new game. Five of them stay
void Remove(const std::string& path);                              // with its copies
void Aside(const std::string& path);                               // it cannot be read: it is kept as path.broken, with its copies
}
