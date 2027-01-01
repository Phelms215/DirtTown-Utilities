#include "kept.h"
#include "file.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <map>
#include <memory>
#include <system_error>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

namespace base {
namespace fs = std::filesystem;
static fs::path P(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
static std::string S(const fs::path& p) { const auto u = p.generic_u8string(); return std::string(u.begin(), u.end()); }
static bool Time(const std::string& f, fs::file_time_type* t) { std::error_code e; *t = fs::last_write_time(P(f), e); return !e; }

namespace {
// ---- the game's save is read so that the game can write it, move it or put another in its place meanwhile
namespace {
struct Reader {
#ifdef _WIN32
    HANDLE h;
    explicit Reader(const std::string& f) : h(CreateFileW(P(f).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr)) {}
    ~Reader() { if (Is()) CloseHandle(h); }
    bool Is() const { return h != INVALID_HANDLE_VALUE; }
    bool Get(char* to, size_t room, size_t* n) { DWORD got = 0; const bool ok = ::ReadFile(h, to, (DWORD)room, &got, nullptr) != 0; *n = got; return ok; }
#else
    FILE* h;
    explicit Reader(const std::string& f) : h(fopen(f.c_str(), "rb")) {}
    ~Reader() { if (h) fclose(h); }
    bool Is() const { return h != nullptr; }
    bool Get(char* to, size_t room, size_t* n) { *n = fread(to, 1, room, h); return !ferror(h); }
#endif
    Reader(const Reader&) = delete; Reader& operator=(const Reader&) = delete;
};
}
constexpr size_t BLOCK = 1 << 20;
namespace {
struct Sum {                                                       // FNV-1a, eight bytes at a time. Blocks are whole but for the last
    uint64_t h = 14695981039346656037ull, size = 0;
    void Add(const char* p, size_t n) { size += n; for (; n >= 8; p += 8, n -= 8) { uint64_t w; memcpy(&w, p, 8); h = (h ^ w) * 1099511628211ull; h ^= h >> 32; } for (; n; p++, n--) h = (h ^ (unsigned char)*p) * 1099511628211ull; }
    std::string Text() const { char b[24]; snprintf(b, sizeof b, "%016llx", (unsigned long long)(h ^ size)); return b; }
};
}
enum Went { FINE, CHANGED, FULL };                                  // CHANGED: it cannot be read, or it was written meanwhile. FULL: the copy did not write
}
static Went Through(const std::string& save, Sum* s, FILE* copy) {
    fs::file_time_type before, after; if (save.empty() || !Time(save, &before)) return CHANGED;
    Reader in(save); if (!in.Is()) return CHANGED;
    const auto b = std::make_unique<char[]>(BLOCK); size_t have = 0, n = 0;
    for (;;) {
        if (!in.Get(b.get() + have, BLOCK - have, &n)) return CHANGED;
        have += n; if (n && have < BLOCK) continue;
        if (have) { s->Add(b.get(), have); if (copy && fwrite(b.get(), 1, have, copy) != have) return FULL; } have = 0;
        if (!n) break;
    }
    return s->size > 0 && Time(save, &after) && before == after ? FINE : CHANGED;
}
std::string SumOf(const std::string& save) { Sum s; return Through(save, &s, nullptr) == FINE ? s.Text() : ""; }
static time_t Clock(fs::file_time_type t) {
#ifdef _WIN32
    return (time_t)(t.time_since_epoch().count() / 10000000 - 11644473600);
#else
    return std::chrono::system_clock::to_time_t(std::chrono::time_point_cast<std::chrono::system_clock::duration>(std::chrono::file_clock::to_sys(t)));
#endif
}
bool Settled(const std::string& save, int seconds) { fs::file_time_type t; return Time(save, &t) && time(nullptr) - Clock(t) >= seconds; }
static std::string When(time_t c) {
    std::tm m{}; char b[40] = "00000000-000000";
#ifdef _WIN32
    if (!localtime_s(&m, &c))
#else
    if (localtime_r(&c, &m))
#endif
        strftime(b, sizeof b, "%Y%m%d-%H%M%S", &m);
    return b;
}
static std::string Name(const std::string& save, const std::string& sum) { fs::file_time_type t{}; Time(save, &t); return When(Clock(t)) + "-" + sum; }
std::string Today() { return When(time(nullptr)).substr(0, 8); }
static std::string Slot(const std::string& save) { return S(P(save).stem()); }

// ---- what lies there. Its name says when it was saved, so the order is that of the names
namespace { struct Lies { std::string file, name; uint64_t size; }; }
static std::vector<Lies> In(const fs::path& dir) {
    std::vector<Lies> v; std::error_code e;
    for (const auto& f : fs::directory_iterator(dir, e)) { const std::string n = S(f.path().filename()), x = S(f.path().extension()); std::error_code no; if (n.size() > 32 && n[8] == '-' && n[15] == '-' && n.find_first_not_of("0123456789-") >= 16 && (x == ".toml" || x == ".save") && f.is_regular_file(no)) { const uint64_t z = f.file_size(no); v.push_back({ S(f.path()), n, no ? 0 : z }); } }
    std::sort(v.begin(), v.end(), [](const Lies& a, const Lies& b) { return a.name > b.name; }); return v;      // the newest first
}
static std::vector<fs::path> Slots(const std::string& folder) { std::vector<fs::path> v; std::error_code e; for (const auto& d : fs::directory_iterator(P(folder), e)) if (std::error_code no; d.is_directory(no)) v.push_back(d.path()); return v; }
static long Day(const std::string& name) { const int y = atoi(name.substr(0, 4).c_str()), m = atoi(name.substr(4, 2).c_str()), d = atoi(name.substr(6, 2).c_str()); std::tm t{}; t.tm_year = y - 1900; t.tm_mon = m - 1; t.tm_mday = d; t.tm_hour = 12; return (long)(mktime(&t) / 86400); }
void Thin(const std::string& folder, uint64_t most, int last, int days) {
    std::vector<Lies> all; uint64_t sum = 0; std::error_code e;
    for (const fs::path& slot : Slots(folder)) {
        const std::vector<Lies> v = In(slot); std::map<long, bool> had; const long now = v.empty() ? 0 : Day(v[0].name);
        for (size_t i = 0; i < v.size(); i++) {
            const long day = Day(v[i].name); const bool first = !had[day]; had[day] = true;
            if ((int)i < last || (first && now - day <= days)) { sum += v[i].size; if (i) all.push_back(v[i]); } else fs::remove(P(v[i].file), e);      // the newest of a slot always stays
        }
    }
    std::sort(all.begin(), all.end(), [](const Lies& a, const Lies& b) { return a.name < b.name; });
    for (const Lies& l : all) { if (sum <= most) break; if (fs::remove(P(l.file), e)) sum -= l.size; }
}
static bool Ends(const std::string& name, const std::string& tail) { return name.size() >= tail.size() && !name.compare(name.size() - tail.size(), std::string::npos, tail); }
bool KeptFor(const std::string& folder, const std::string& save, std::string* text) {
    const std::vector<fs::path> slots = Slots(folder + "/kept"); if (slots.empty()) return false;
    const std::string sum = SumOf(save); if (sum.empty()) return false;
    std::string best, from, own = Slot(save); bool ours = false;
    for (const fs::path& s : slots) { const bool mine = S(s.filename()) == own; for (const Lies& l : In(s)) if (Ends(l.name, "-" + sum + ".toml") && (best.empty() || (mine && !ours) || (mine == ours && l.name > S(P(best).filename())))) { best = l.file; ours = mine; } }
    return !best.empty() && LoadSafely(best, text, &from);
}
bool KeepFor(const std::string& folder, const std::string& save, const std::string& text, bool fresh, std::string* why, uint64_t most) {
    const std::string sum = SumOf(save); if (sum.empty()) return true;      // it was written once more meanwhile, and we are told of that
    const std::string dir = folder + "/kept/" + Slot(save);
    std::vector<std::string> old; for (const Lies& l : In(P(dir))) if (Ends(l.name, "-" + sum + ".toml")) old.push_back(l.file);
    if (!fresh && !old.empty()) return true;
    const std::string file = dir + "/" + Name(save, sum) + ".toml"; std::error_code e; if (!SaveSafely(file, text, why)) { fs::remove(P(file + ".new"), e); return false; }
    for (const std::string& o : old) if (P(o) != P(file)) Remove(o);
    for (const char* n : { ".1", ".2", ".3" }) fs::remove(P(file + n), e);
    Thin(folder + "/kept", most); return true;
}
bool CopyOf(const std::string& folder, const std::string& save, uint64_t most, std::string* why) {
    std::error_code e; const std::string dir = folder + "/" + Slot(save), fresh = dir + "/copy.new"; fs::create_directories(P(dir), e);
    e.clear(); const auto size = fs::file_size(P(save), e); if (e) return true; const auto room = fs::space(P(dir), e);
    if (!e && room.available < size + (1ull << 30)) { *why = "less than 1 GB would be left on the disk"; return false; }      // not worth a full disk
    const auto fail = [&](const char* w) { std::error_code no; fs::remove(P(fresh), no); *why = w; return false; };
    FILE* f = nullptr;
#ifdef _WIN32
    _wfopen_s(&f, P(fresh).c_str(), L"wb");
#else
    f = fopen(fresh.c_str(), "wb");
#endif
    if (!f) return fail("the copy could not be opened");
    fs::file_time_type t; Time(save, &t); Sum s; Went w = Through(save, &s, f); if (fclose(f) != 0 && w == FINE) w = FULL;
    if (w == CHANGED) { fs::remove(P(fresh), e); return true; }     // the game is writing it: we are told when it has
    if (w == FULL || SumOf(fresh) != s.Text()) return fail("the copy did not write");
    for (const Lies& l : In(P(dir))) if (Ends(l.name, "-" + s.Text() + ".save")) { fs::remove(P(fresh), e); return true; }
    e.clear(); fs::last_write_time(P(fresh), t, e); e.clear(); fs::rename(P(fresh), P(dir + "/" + Name(save, s.Text()) + ".save"), e);
    if (e) return fail("the copy could not be put in place");
    Thin(folder, most); return true;
}
}
