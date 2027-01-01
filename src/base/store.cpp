#include "store.h"
#include "file.h"
#include "kept.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mutex>

namespace base {
namespace fs = std::filesystem;
static fs::path P(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
static bool There(const std::string& f) { std::error_code e; return fs::exists(P(f), e); }
static fs::file_time_type Time(const std::string& f) {
    std::error_code e;
    const auto t = fs::last_write_time(P(f), e);
    return e ? fs::file_time_type{} : t;
}
static std::string Stamp(const std::string& f) { return f.empty() ? "" : std::to_string((long long)Time(f).time_since_epoch().count()); }
static std::string Safe(std::string s) {
    for (char& c : s) if (strchr("\\/:*?\"<>|", c) || (unsigned char)c < 32) c = '_';
    return s;
}

// ---- the text. The sections of the state at the last save have "saved_" before their names
std::string Print(const Book& b) {
    Data d;
    d.top = b.top;
    d.top.Set("format", b.format).Set("stamp", b.stamp);
    d.sections = b.now.sections;
    for (Section s : b.saved.sections) { s.name = "saved_" + s.name; d.sections.push_back(std::move(s)); }
    return base::Write(d);
}
bool Read(const std::string& text, Book* out, std::string* why) {
    Data d;
    if (!Parse(text, &d, why)) return false;
    out->format = d.top.Number("format");
    if (!(out->format >= 1 && out->format < 1e6)) { *why = "it has no version"; return false; }
    out->top = d.top;                                              // from a newer version we take what we know, and leave the rest where it is
    out->stamp = d.top.Text("stamp"); out->now = {}; out->saved = {};
    for (Section& s : d.sections) {
        const bool old = s.name.rfind("saved_", 0) == 0;
        if (old) s.name = s.name.substr(6);
        (old ? out->saved : out->now).sections.push_back(std::move(s));
    }
    return true;
}

// ---- the files
static std::mutex lock;
static std::string trouble, note;
static void Say(const std::string& what) { const std::lock_guard<std::mutex> l(lock); trouble = what; }
static void Tell(const std::string& what) { const std::lock_guard<std::mutex> l(lock); note = what; }
std::string Store::Trouble() {
    const std::lock_guard<std::mutex> l(lock);
    std::string t;
    t.swap(trouble);
    return t;
}
std::string Store::Note() {
    const std::lock_guard<std::mutex> l(lock);
    std::string t;
    t.swap(note);
    return t;
}
std::string Store::NewFile() const { return home + "/sites/new-" + Safe(map) + ".toml"; }      // of a map that was not saved yet
std::string Store::File() const {
    if (save.empty()) return NewFile();
    const auto u = P(save).stem().u8string();
    return home + "/sites/" + std::string(u.begin(), u.end()) + ".toml";
}
void Store::Write() {
    if (!open || home.empty()) return;
    book.stamp = stamp;
    later([file = File(), left = left, of = what, failed = failed, all = std::make_shared<const Book>(book)] {
        std::string why;
        const bool ok = Keep(file, left, Print(*all), &why);
        if (!failed->exchange(!ok) && !ok) Say(of + " could not be saved: " + why);
    });
}
void Store::Older() {
    if (!due.book || home.empty()) return;
    later([home = home, of = what, d = due] {
        std::string why;
        if (Stamp(d.save) == d.stamp && !KeepFor(home, d.save, Print(*d.book), d.fresh, &why)) Tell(of + " of this save could not be put with the older ones: " + why);
    });
    due = {};
}
Data Store::Open(const std::string& h, const std::string& m, const std::string& s) {
    wait();
    home = h; map = m; save = s; stamp = Stamp(s); book = {}; left.clear(); *failed = false; open = true;
    if (home.empty()) return {};
    if (save.empty()) { SetBack(NewFile()); Write(); return {}; }  // a new game starts with nothing, and says so: else its first save would find what a deleted one of that name left

    // The first save of a new map may be the one the game makes while it closes. What we had then lies in the new game's file, and is
    // older than that save, but younger than anything an earlier game left under the same name
    const std::string new_one = NewFile(), file = Latest(File(), new_one, save);
    const bool first = file.rfind(new_one, 0) == 0;
    std::string text, from, why, bad;
    Book read;
    bool same = false;
    if (LoadSafely(file, &text, &from)) {
        if (Read(text, &read, &why)) { same = !first && read.stamp == stamp; book.now = same ? read.saved : read.now; book.format = read.format; book.top = read.top; }
        else bad = "the file of " + what + " could not be read: " + why;
    } else if (There(file)) bad = "the file of " + what + " is damaged, and so are its copies";
    if (!bad.empty()) { Say(bad); Aside(file); }
    if (first) left = file;
    if (!same && KeptFor(home, save, &text) && Read(text, &read, &why)) {      // not the save we knew last: an older one that was put back
        book.now = read.now; book.format = read.format; book.top = read.top;
        Tell("this is an older save, or one from elsewhere: " + what + " are as they were in it");
    }
    book.saved = book.now;
    Write();
    due = { save, stamp, std::make_shared<const Book>(Book{ stamp, book.now, {}, book.format, book.top }), false };
    return book.now;
}
void Store::Put(Data now) {
    if (!open) return;
    book.now = std::move(now);
    Write();
}
bool Store::Saved(const std::string& s) const { return open && !s.empty() && (s != save || Stamp(s) != stamp); }
void Store::Mark(const std::string& s, Data now) {
    if (!open) return;
    if (save.empty()) left = NewFile();
    if (due.save != s) Older();
    save = s; stamp = Stamp(s); book.now = std::move(now); book.saved = book.now;
    Write();
    due = { save, stamp, std::make_shared<const Book>(Book{ stamp, book.now, {}, book.format, book.top }), true };
}
void Store::Again() {
    if (*failed) Write();
    if (due.book && (quiet <= 0 || Settled(due.save, quiet))) Older();
}
void Store::Close() {
    Older();
    wait();
    if (*failed) { Write(); wait(); }
    open = false; book = {};
}
}
