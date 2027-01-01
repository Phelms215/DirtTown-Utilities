#include "keep.h"
#include "api.h"
#include "base/rest.h"
#include "base/store.h"
#include "base/writer.h"
#include "cables.h"
#include "ends.h"
#include "game/known.h"
#include "game/machine.h"
#include "host.h"
#include "hung.h"
#include "lines.h"
#include "offmap.h"
#include "tags.h"
#include "van.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <windows.h>

using namespace host;
using base::Array;
using base::Data;
using base::Table;
namespace keep {
namespace fs = std::filesystem;
static base::Store store("the utilities");

// ---- files are written on a thread of their own: they must not hold up the game
static base::Writer& writer = *new base::Writer;

// ---- where our files are: <the player's folder>/dirttown_utilities
static fs::path P(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
static std::string S(const fs::path& p) { const auto u = p.generic_u8string(); return std::string(u.begin(), u.end()); }
static std::string Profile() {                                     // while no save names it: the one played in last
    std::error_code e;
    wchar_t roaming[MAX_PATH] = L"";
    GetEnvironmentVariableW(L"APPDATA", roaming, MAX_PATH);
    std::string best;
    fs::file_time_type last{};
    if (!*roaming) return best;
    for (const auto& d : fs::directory_iterator(fs::path(roaming) / "Dirt Town", e)) {
        const std::string n = S(d.path().filename());
        if (!d.is_directory(e) || n.empty() || n.find_first_not_of("0123456789") != std::string::npos) continue;
        const auto t = fs::last_write_time(d.path(), e);
        if (best.empty() || t > last) { last = t; best = S(d.path() / MOD); }
    }
    return best;
}

// ---- what is kept
static Array Three(const double p[3]) { return { p[0], p[1], p[2] }; }
static uint32_t Id(const Table& t, const char* key = "id") { const double n = t.Number(key); return n >= 1 && n < 4e9 ? (uint32_t)n : 0; }
static std::string Way(const std::vector<rope::V>& v) { std::string t; char s[64]; for (const rope::V& p : v) { snprintf(s, sizeof s, "%.2f %.2f %.2f ", p.x, p.y, p.z); t += s; } return t; }
static std::vector<rope::V> Way(const std::string& t) {
    std::vector<rope::V> v;
    const char* p = t.c_str();
    for (;;) {
        double n[3];
        for (double& d : n) { char* e; d = strtod(p, &e); if (e == p || !std::isfinite(d)) return v; p = e; }
        v.push_back({ n[0], n[1], n[2] });
    }
}
// All there is in the file. A row that waits for its item pack or for Lines & Power, or that a newer version of ours wrote, stays there as it is: see base/rest.h
static const std::vector<base::RowKind> ROWS = {
    { "thing", "id", "thing", "id item at", "" }, { "guest", "id", "thing:guest", "id mod key title", "" }, { "hung", "id", "thing:hung", "id kind<4 pole tower leg up turn", "pole=pole tower=thing" },
    { "cable", "id", "cable", "id stops meters up tail", "stops%2=thing" }, { "lies", "cable stretch", "", "cable stretch way", "cable=cable" }, { "joined", "box cables lines", "", "box cables lines", "box=thing cables=cable" },
    { "joint", "id", "joint:line", "id kind<3 at on gives side", "on=thing" }, { "pipe", "id", "pipe:line", "id kind<3 ends", "ends=+joint" }, { "valve", "id", "valve:line", "id pipe along top shut", "pipe=+pipe" }, { "meter", "id", "meter:line", "id on kind<3", "on=thing" },
    { "off", "id", "", "id", "id=thing" } };
static_assert(hung::KINDS == 4 && pipes::KINDS == 3);              // as above
static base::Rest rest;
static Data Now() {
    Data d;
    for (const tags::Saved& t : tags::Keep()) d.Add("thing").Set("id", (double)t.id).Set("item", t.item).Set("at", Three(t.at));
    for (const ends::Guest& g : ends::Guests()) d.Add("guest").Set("id", (double)g.end.id).Set("mod", g.mod).Set("key", g.key).Set("title", g.end.title);
    for (const hung::Thing& t : hung::All()) d.Add("hung").Set("id", (double)t.id).Set("kind", (int)t.kind).Set("pole", (double)t.pole).Set("tower", (double)t.tower).Set("leg", t.leg).Set("up", t.up).Set("turn", t.turn);
    for (const cables::Cable& c : cables::All()) {
        Array stops, meters;
        for (const cables::Stop& s : c.stops) { stops.push_back((double)s.id); stops.push_back(s.slot); }
        for (const cables::Stretch& s : c.stretches) meters.push_back(s.meters);
        Table& t = d.Add("cable").Set("id", (double)c.id).Set("stops", stops).Set("meters", meters).Set("up", c.up);
        if (!c.up) { rope::Line l = c.tail; l.Release(); t.Set("tail", l.Save()); }
        for (size_t i = 0; i < c.stretches.size(); i++) if (!c.stretches[i].lies.empty()) d.Add("lies").Set("cable", (double)c.id).Set("stretch", (int)i).Set("way", Way(c.stretches[i].lies));
    }
    for (const splices::Joined& j : cables::Net().joined) d.Add("joined").Set("box", (double)j.box).Set("cables", Array{ (double)j.cable[0], (double)j.cable[1] }).Set("lines", Array{ j.line[0], j.line[1] });
    for (const pipes::Joint& j : lines::Book().joints) { Table& t = d.Add("joint").Set("id", (double)j.id).Set("kind", (int)j.kind).Set("at", Array{ j.at.x, j.at.y, j.at.z }); if (j.on) t.Set("on", (double)j.on).Set("gives", j.gives); if (j.side) t.Set("side", j.side); }
    for (const pipes::Pipe& p : lines::Book().pipes) d.Add("pipe").Set("id", (double)p.id).Set("kind", (int)p.kind).Set("ends", Array{ (double)p.end[0], (double)p.end[1] });
    for (const pipes::Valve& v : lines::Book().valves) d.Add("valve").Set("id", (double)v.id).Set("pipe", (double)v.pipe).Set("along", v.along).Set("top", v.top).Set("shut", v.shut);
    for (const pipes::Meter& m : lines::Book().meters) d.Add("meter").Set("id", (double)m.id).Set("on", (double)m.on).Set("kind", (int)m.kind);
    for (const uint32_t id : offmap::Off()) d.Add("off").Set("id", (double)id);
    base::Rest::Count(&d, "thing", tags::Next()); base::Rest::Count(&d, "guest", ends::Next()); base::Rest::Count(&d, "hung", hung::Next()); base::Rest::Count(&d, "cable", cables::Next()); base::Rest::Count(&d, "line", lines::Book().next);
    rest.Add(&d);
    return d;
}
static void Take(Data d) {
    size_t hangs = 0;
    const bool poles = power && game::Known(ml, "lp_pole");
    for (const Table* t : d.All("hung")) hangs += !poles && Id(*t, "pole");
    rest.Open(&d, ROWS, [&](const std::string& is, uint32_t, const Table* t) {
        if (is == "pole") return !poles;
        const std::string i = t ? t->Text("item") : "";
        return !i.empty() && !game::Known(ml, i.c_str()) && !machine::Find(site, i.c_str(), 0);
    });
    if (const size_t n = rest.Waits().size()) {                    // said at each opening: as long as it is so, the line stands there without them
        ml->Log(MOD, "%d things of this save wait: the game does not have them today (%s), as their item pack is missing. They are kept, with all that is joined to them, until it is back", (int)n, rest.Waits()[0].c_str());
        ml->Toast("Some of your cables and pipes are not there: an item pack is missing. They are kept for you");
    }
    if (hangs) { ml->Log(MOD, "%d things that hang on poles wait, with their cables: Lines & Power is not there", (int)hangs); if (rest.Waits().empty()) ml->Toast("Your cables on poles are not there, as Lines & Power is missing. They are kept for you"); }
    std::vector<tags::Saved> things;
    for (const Table* t : d.All("thing")) if (const auto at = t->Numbers("at"); at.size() == 3 && Id(*t)) things.push_back({ t->Text("item"), Id(*t), { at[0], at[1], at[2] } });
    tags::Open(things, base::Rest::Counted(d, "thing"));
    std::vector<ends::Guest> guests;
    for (const Table* t : d.All("guest")) if (Id(*t) >= ends::GUESTS && !t->Text("key").empty()) { ends::Guest g; g.mod = t->Text("mod"); g.key = t->Text("key"); g.end.id = Id(*t); g.end.title = t->Text("title"); guests.push_back(g); }
    ends::OpenGuests(std::move(guests), base::Rest::Counted(d, "guest"));
    ends::Open();
    std::vector<hung::Thing> on;
    for (const Table* t : d.All("hung")) {
        hung::Thing h;
        const double kind = t->Number("kind", -1);
        h.id = Id(*t); h.pole = Id(*t, "pole"); h.tower = Id(*t, "tower"); h.leg = (int)std::clamp(t->Number("leg"), 0., 63.); h.up = t->Number("up"); h.turn = t->Number("turn");
        if (h.id < hung::FIRST || !(kind >= 0 && kind < (int)hung::KINDS) || !h.pole == !h.tower) continue;
        h.kind = (hung::Kind)(int)kind;
        on.push_back(h);
    }
    hung::Open(std::move(on), base::Rest::Counted(d, "hung"));
    std::vector<cables::Cable> cable;
    for (const Table* t : d.All("cable")) {
        cables::Cable c;
        const auto stops = t->Numbers("stops"), meters = t->Numbers("meters");
        c.id = Id(*t); c.up = t->Flag("up");
        if (!c.id || stops.size() < 2 || stops.size() % 2 || meters.size() + 1 != stops.size() / 2 || (c.up && meters.empty())) { rest.Hold({ "cable", true, *t }); continue; }
        bool good = true;
        for (size_t i = 0; i < stops.size(); i += 2) { good &= stops[i] >= 1 && stops[i] < 4e9; c.stops.push_back({ good ? (uint32_t)stops[i] : 0, (int)std::clamp(stops[i + 1], 0., 63.) }); }
        for (const double m : meters) { good &= m > 0 && m < 1000; c.stretches.push_back({ m, {}, {} }); }
        if (!good || (!c.up && !c.tail.Load(t->Text("tail")))) { rest.Hold({ "cable", true, *t }); continue; }
        cable.push_back(std::move(c));
    }
    for (const Table* t : d.All("lies")) for (cables::Cable& c : cable) if (c.id == Id(*t, "cable")) if (const double i = t->Number("stretch", -1); i >= 0 && i < (double)c.stretches.size()) {
        std::vector<rope::V> v = Way(t->Text("way"));
        if (v.size() > 1) c.stretches[(size_t)i].lies = std::move(v);
    }
    std::vector<splices::Joined> joined;
    for (const Table* t : d.All("joined")) if (const auto c = t->Numbers("cables"), l = t->Numbers("lines"); Id(*t, "box") && c.size() == 2 && l.size() == 2) {
        splices::Joined j;
        bool good = true;
        j.box = Id(*t, "box");
        for (size_t i = 0; i < 2; i++) { good &= c[i] >= 0 && c[i] < 4e9 && l[i] >= 0 && l[i] < splices::LINES; if (good) { j.cable[i] = (uint32_t)c[i]; j.line[i] = (int)l[i]; } }
        if (good) joined.push_back(j);
    }
    cables::Open(std::move(cable), std::move(joined), base::Rest::Counted(d, "cable"));
    pipes::Book book;
    book.next = base::Rest::Counted(d, "line");
    for (const Table* t : d.All("joint")) if (const auto at = t->Numbers("at"); at.size() == 3 && Id(*t)) if (const double k = t->Number("kind", -1); k >= 0 && k < (int)pipes::KINDS) book.joints.push_back({ Id(*t), (pipes::Kind)(int)k, { at[0], at[1], at[2] }, Id(*t, "on"), t->Flag("gives"), t->Number("side") == 1 ? 1 : 0 });
    for (const Table* t : d.All("pipe")) if (const auto e = t->Numbers("ends"); e.size() == 2 && Id(*t) && e[0] >= 1 && e[1] >= 1 && e[0] < 4e9 && e[1] < 4e9) if (const double k = t->Number("kind", -1); k >= 0 && k < (int)pipes::KINDS) book.pipes.push_back({ Id(*t), { (uint32_t)e[0], (uint32_t)e[1] }, (pipes::Kind)(int)k });
    for (const Table* t : d.All("valve")) if (Id(*t) && Id(*t, "pipe") && std::isfinite(t->Number("along")) && std::isfinite(t->Number("top"))) book.valves.push_back({ Id(*t), Id(*t, "pipe"), t->Number("along"), t->Number("top"), t->Flag("shut") });
    for (const Table* t : d.All("meter")) if (Id(*t) && Id(*t, "on")) if (const double k = t->Number("kind", -1); k >= 0 && k < (int)pipes::KINDS) book.meters.push_back({ Id(*t), Id(*t, "on"), (pipes::Kind)(int)k });
    lines::Open(std::move(book));
    std::set<uint32_t> off;
    for (const Table* t : d.All("off")) if (Id(*t)) off.insert(Id(*t));
    offmap::Open(std::move(off));
    goods::Open();
    van::Open();
    api::Open();
    work::Open();
}

void Join() {
    store.later = [](base::Store::Job job) { writer.Add(std::move(job)); };
    store.wait = [] { writer.Wait(); };
}
static bool open = false;
static std::string was;                                            // as it was written last
void Open(const std::string& map, const std::string& save) {
    const std::string home = save.empty() ? Profile() : S(P(save).parent_path().parent_path() / MOD);
    if (home.empty()) ml->Log(MOD, "the player's folder was not found: cables and pipes are not saved");
    Take(store.Open(home, map, save));
    open = true; was.clear();
}
static void Put() {
    Data d = Now();
    if (std::string text = base::Write(d); text != was) { was = std::move(text); store.Put(std::move(d)); }
}
void Tick(uintptr_t s) {
    if (!open) return;
    if (ticks % 120 == 0) Put();
    std::string f, save, title;
    if (ticks % 15 == 0 && game::SiteFiles(s, &f, &save, &title) && store.Saved(save)) store.Mark(save, Now());
    if (ticks % 60 == 30) store.Again();
    if (const std::string note = store.Note(); !note.empty()) ml->Log(MOD, "%s", note.c_str());
    if (const std::string trouble = store.Trouble(); !trouble.empty()) {
        ml->Log(MOD, "%s", trouble.c_str());
        ml->Toast("The cables and pipes could not be saved");
    }
}
void Close() {
    if (open) Put();
    open = false;
    store.Close();
}
}
