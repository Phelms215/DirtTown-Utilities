// What a map has of ours, kept beside the player's saves: one file for each save of the game. The file knows two states, the latest
// one and the one at the time of the game's own save. So a player who quits without saving finds things as that save has them.
// What went with older saves is kept as well: who goes back to one finds things as they were in it.
// A state is just data: each part of the mod writes and reads its own sections.
#pragma once
#include "data.h"
#include <atomic>
#include <functional>
#include <memory>
#include <string>

namespace base {
struct Book { std::string stamp; Data now, saved; double format = 1; Table top; };      // stamp: which writing of the game's save `saved` goes with. format, top: as a newer version of ours wrote them, which stays so
std::string Print(const Book& b);
bool Read(const std::string& text, Book* out, std::string* why);

class Store {
public:
    using Job = std::function<void()>;
    explicit Store(std::string what) : what(std::move(what)) {}    // "the lines": for what it says when something goes wrong
    std::function<void(Job)> later = [](Job job) { job(); };       // the game gives these to another thread, one after the other
    std::function<void()> wait = [] {};                            // until all of them are done
    // A map was opened. home: where our files are. save: the game's save it came from, "" for a new game. What was there then
    Data Open(const std::string& home, const std::string& map, const std::string& save);
    void Put(Data now);                                            // the latest. Written every time
    bool Saved(const std::string& save) const;                     // has the game saved since, or into another slot? Then Mark it
    void Mark(const std::string& save, Data now);
    void Again();                                                  // every few seconds: what could not be written is tried once more
    void Close();
    std::string Trouble();                                         // what went wrong since it was last asked, for the log. "": nothing
    std::string Note();                                            // what else the log should say: it may be from another thread, and is no trouble
    int quiet = 2;                                                 // seconds the game's save has to lie still before we read it
private:
    std::string NewFile() const, File() const;
    void Write();
    void Older();                                                  // what goes with the game's save is put beside the others that are kept, see kept.h
    struct Due { std::string save, stamp; std::shared_ptr<const Book> book; bool fresh = false; } due;
    std::string what, home, map, save, stamp, left;                // left: the new game's file, until the save has its own
    std::shared_ptr<std::atomic<bool>> failed = std::make_shared<std::atomic<bool>>(false);      // the last writing. Set where it is written
    Book book;
    bool open = false;
};
}
