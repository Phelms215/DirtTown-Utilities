#include "file.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <system_error>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace base {
namespace fs = std::filesystem;
static fs::path P(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
static FILE* Open(const std::string& p, bool write) {
#ifdef _WIN32
    FILE* f = nullptr; _wfopen_s(&f, P(p).c_str(), write ? L"wb" : L"rb"); return f;
#else
    return fopen(p.c_str(), write ? "wb" : "rb");
#endif
}
static std::string Sum(const std::string& t) {                    // FNV-1a
    uint64_t h = 14695981039346656037ull;
    for (unsigned char c : t) h = (h ^ c) * 1099511628211ull;
    char b[24]; snprintf(b, sizeof b, "%016llx", (unsigned long long)h);
    return b;
}
static const std::string MARK = "\n# whole ";
bool ReadFile(const std::string& path, std::string* out) {
    FILE* f = Open(path, false);
    if (!f) return false;
    out->clear(); char b[65536]; size_t n;
    while ((n = fread(b, 1, sizeof b, f)) > 0) out->append(b, n);
    const bool ok = !ferror(f); fclose(f);
    return ok;
}
static bool Whole(const std::string& path, std::string* text) {
    std::string t;
    if (!ReadFile(path, &t)) return false;
    const size_t m = t.rfind(MARK);
    if (m == std::string::npos || t.compare(m + MARK.size(), std::string::npos, Sum(t.substr(0, m)) + "\n")) return false;
    *text = t.substr(0, m);
    return true;
}
bool SaveSafely(const std::string& path, const std::string& text, std::string* why) {
    std::error_code e; std::string back;
    auto fail = [&](const char* w) { if (why) *why = std::string(w) + (e ? ": " + e.message() : ""); return false; };
    if (P(path).has_parent_path()) fs::create_directories(P(path).parent_path(), e);
    const std::string fresh = path + ".new", all = text + MARK + Sum(text) + "\n";
    FILE* f = Open(fresh, true);
    if (!f) return fail("the file could not be opened");
    bool ok = fwrite(all.data(), 1, all.size(), f) == all.size() && fflush(f) == 0;
#ifdef _WIN32
    ok = ok && _commit(_fileno(f)) == 0;
#else
    ok = ok && fsync(fileno(f)) == 0;
#endif
    ok = fclose(f) == 0 && ok;
    if (!ok || !Whole(fresh, &back) || back != text) return fail("the file did not write");
    if (Whole(path, &back)) {                                     // a broken one is not worth keeping
        fs::rename(P(path + ".2"), P(path + ".3"), e); fs::rename(P(path + ".1"), P(path + ".2"), e);
        fs::copy_file(P(path), P(path + ".1"), fs::copy_options::overwrite_existing, e);   // a copy: path itself is never missing
    }
    e.clear(); fs::rename(P(fresh), P(path), e);
    return e ? fail("the file could not be put in place") : true;
}
bool LoadSafely(const std::string& path, std::string* text, std::string* from) {
    for (const char* tail : { "", ".1", ".2", ".3" }) if (Whole(path + tail, text)) { if (from) *from = path + tail; return true; }
    return false;
}
static const char* const TAILS[] = { "", ".1", ".2", ".3" };
static void Move(const std::string& from, const std::string& to) {      // with its copies
    std::error_code e; if (!fs::exists(P(from), e)) return;
    for (const char* t : TAILS) { fs::remove(P(to + t), e); fs::rename(P(from + t), P(to + t), e); }
}
void Remove(const std::string& path) { std::error_code e; for (const char* t : TAILS) fs::remove(P(path + t), e); }
void Aside(const std::string& path) { Move(path, path + ".broken"); }
bool Keep(const std::string& own, const std::string& left, const std::string& text, std::string* why) {
    const std::string spare = own + ".spare"; std::string no;
    if (SaveSafely(own, text, why)) { Remove(spare); if (!left.empty()) Remove(left); return true; }
    if (left.empty()) SaveSafely(spare, text, &no); else if (SaveSafely(spare, text, &no)) Remove(left); else Move(left, spare);
    return false;
}
static const char* const BEFORE[] = { "", ".before1", ".before2", ".before3", ".before4", ".before5" };
void SetBack(const std::string& path) {
    Remove(path + BEFORE[5]); for (size_t i = 5; i; i--) Move(path + BEFORE[i - 1], path + BEFORE[i]);
}
std::string Latest(const std::string& own, const std::string& fresh, const std::string& save) {
    const auto time = [](const std::string& f, fs::file_time_type* t) { std::error_code e; *t = fs::last_write_time(P(f), e); return !e; };
    fs::file_time_type best{}, t{}, saved{}; std::string is = own; bool any = time(own, &best);
    if (const std::string s = own + ".spare"; time(s, &t) && (!any || t >= best)) { best = t; is = s; any = true; }
    if (time(save, &saved)) for (const char* b : BEFORE) if (time(fresh + b, &t) && t <= saved) { if (!any || (is == own ? t >= best : t > best)) is = fresh + b; break; }      // the youngest that is older than the save
    return is;
}
}
