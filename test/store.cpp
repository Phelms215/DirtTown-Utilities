// The file beside the player's saves
#include "../src/base/file.h"
#include "../src/base/store.h"
#include "check.h"
#include <chrono>
#include <filesystem>
#include <fstream>
using namespace base;
namespace fs = std::filesystem;
static const fs::path ROOT = fs::temp_directory_path() / "utilities_store_test";
static int minute = 0;
static void Saved(const std::string& f) {                          // the game writes its save, each later than the one before
    std::ofstream(f) << "game " << ++minute;                       // no two saves are the same
    fs::last_write_time(f, fs::file_time_type::clock::now() + std::chrono::minutes(minute));
}
static Data With(double m) { Data d; d.Add("reel").Set("m", m).Set("at", Array{ 1.5, 2, 3 }); return d; }
static double Has(const Data& d) { const auto v = d.All("reel"); return v.empty() ? -1 : v[0]->Number("m"); }

int main() {
    fs::remove_all(ROOT);
    fs::create_directories(ROOT / "saves");
    const std::string home = (ROOT / "power").string(), a = (ROOT / "saves/valley.save").string(), b = (ROOT / "saves/valley 2.save").string();
    {   // saved, played on, left: that save comes back as it was. And one the game wrote while it closed has the latest
        Store t("lines"); t.Open(home, "valley.toml", ""); t.Put(With(1)); Saved(a);
        Check("tSaveda", t.Saved(a)); t.Mark(a, With(1)); Check("tSaveda", !t.Saved(a));
        t.Put(With(2)); t.Close(); Check("tTroubleempty", t.Trouble().empty());
        Store u("lines"); Check("HasuOpenhome valleytoml a  1", Has(u.Open(home, "valley.toml", a)) == 1);
        u.Put(With(3)); Saved(a); u.Close();
        Store v("lines"); Check("HasvOpenhome valleytoml a  3", Has(v.Open(home, "valley.toml", a)) == 3);
    }
    {   // the text
        Book k; k.now = With(3); k.saved = With(1); k.stamp = "12"; k.now.Add("job").Set("text", "job 1 \"x\"\n2\n");
        Book r; std::string why;
        Check("ReadPrintk r why  Printr  Printk  rstamp", Read(Print(k), &r, &why) && Print(r) == Print(k) && r.stamp == "12" && Has(r.saved) == 1 && r.saved.sections.size() == 1 && r.now.All("job")[0]->Text("text") == "job 1 \"x\"\n2\n");
        Check("Readformat  2n r why  Readwet r why", !Read("a = 2\n", &r, &why) && !Read("[[wet", &r, &why));
    }
    {   // another slot keeps its own, and a new game starts with nothing
        Store s("lines");
        s.Open(home, "valley.toml", a);
        s.Put(With(2)); Saved(a); s.Mark(a, With(2));
        s.Put(With(5)); Saved(b);
        Check("sSavedb", s.Saved(b));
        s.Mark(b, With(5));
        s.Close();
        Store t("lines");
        Check("HastOpenhome valleytoml a  2  HastOpenho", Has(t.Open(home, "valley.toml", a)) == 2 && Has(t.Open(home, "valley.toml", b)) == 5 && Has(t.Open(home, "valley.toml", "")) == -1);
    }
    {   // damaged: the copy before it, then none, and it says so
        const std::string f = home + "/sites/valley.toml";
        Store s("lines");
        s.Open(home, "valley.toml", a);
        s.Put(With(4)); s.Put(With(6)); s.Close();
        Saved(a);
        std::ofstream(f, std::ios::trunc) << "half a fi";
        Store t("lines");
        Check("HastOpenhome valleytoml a  4  tTroubleem", Has(t.Open(home, "valley.toml", a)) == 4 && t.Trouble().empty());
        t.Close();
        for (const char* tail : { "", ".1", ".2", ".3" }) std::ofstream(f + tail, std::ios::trunc) << "rubbish";
        Store u("lines");
        Check("HasuOpenhome valleytoml a  1  uTroubleem", Has(u.Open(home, "valley.toml", a)) == 4 && !u.Trouble().empty() && u.Trouble().empty() && fs::exists(f + ".broken"));
    }
    {   // no folder to write in
        std::ofstream(ROOT / "file") << "x";
        Store s("lines");
        s.Open((ROOT / "file").string(), "valley.toml", a);
        s.Put(With(1));
        Check("sTroubleempty", !s.Trouble().empty());
        Store t("lines");
        Check("HastOpen valleytoml a  1", Has(t.Open("", "valley.toml", a)) == -1);
        t.Put(With(1));
        Check("tTroubleempty", t.Trouble().empty());
    }
    {   // the disk refuses the first save of a new map: nothing is lost, and no other game gets it
        const std::string f = home + "/sites/valley.toml", fresh = home + "/sites/new-valley.toml.toml"; const fs::path wall = f + ".new";
        fs::remove_all(home); Store s("lines"); s.Open(home, "valley.toml", ""); s.Put(With(3)); fs::create_directories(wall); std::ofstream(a) << "game " << ++minute; s.Mark(a, With(3)); s.Close();
        Check("!fs::exists(f)", !fs::exists(f));
        { Store n("lines"); Check("Has(n.Open(home, valley.toml, )) == -1", Has(n.Open(home, "valley.toml", "")) == -1); n.Put(With(9)); n.Close(); }      // another game on that map, never saved
        { Store o("lines"); Saved(b); fs::last_write_time(b, fs::last_write_time(fresh) - std::chrono::hours(1)); Check("Has(o.Open(home, valley.toml, b)) == -1", Has(o.Open(home, "valley.toml", b)) == -1); o.Close(); }
        { Store t("lines"); Check("Has(t.Open(home, valley.toml, a)) == 3", Has(t.Open(home, "valley.toml", a)) == 3); t.Close(); }      // the disk still refuses
        fs::remove(wall); { Store u("lines"); Check("Has(u.Open(home, valley.toml, a)) == 3", Has(u.Open(home, "valley.toml", a)) == 3); u.Close(); }
        Check("fs::exists(f)", fs::exists(f)); { Store v("lines"); Check("Has(v.Open(home, valley.toml, a)) == 3", Has(v.Open(home, "valley.toml", a)) == 3); }
    }
    {   // the same when the game saved while it closed, so that the next start has to move it
        const std::string f = home + "/sites/valley.toml", fresh = home + "/sites/new-valley.toml.toml"; const fs::path wall = f + ".new";
        fs::remove_all(home); Store s("lines"); s.Open(home, "valley.toml", ""); s.Put(With(4)); s.Close(); fs::last_write_time(fresh, fs::file_time_type::clock::now() - std::chrono::minutes(9)); std::ofstream(a) << "game " << ++minute; fs::last_write_time(a, fs::file_time_type::clock::now() - std::chrono::minutes(5));
        fs::create_directories(wall); { Store t("lines"); Check("Has(t.Open(home, valley.toml, a)) == 4", Has(t.Open(home, "valley.toml", a)) == 4); } Check("!fs::exists(f)", !fs::exists(f));
        { Store n("lines"); n.Open(home, "valley.toml", ""); n.Close(); } fs::remove(wall);
        Store u("lines"); Check("Has(u.Open(home, valley.toml, a)) == 4", Has(u.Open(home, "valley.toml", a)) == 4); u.Close(); Check("fs::exists(f)", fs::exists(f));
    }
    {   // what cannot be read stays, with its copies, to be looked at
        const std::string f = home + "/sites/valley.toml"; fs::remove_all(home); Store s("lines"); s.Open(home, "valley.toml", a); s.Put(With(1)); s.Put(With(2)); s.Close(); std::string why;
        SaveSafely(f, "a = 2\n", &why); Store t("lines"); Check("Has(t.Open(home, valley.toml, a)) == -1", Has(t.Open(home, "valley.toml", a)) == -1); t.Close(); std::string text, from;
        Check("LoadSafely(f + .broken, &text, &from) && text == format = 2n && fs::exists(f + .broken.1)", LoadSafely(f + ".broken", &text, &from) && text == "a = 2\n" && fs::exists(f + ".broken.1"));
    }
    {   // it tries again although nothing changes, says it once, and what the game's save has stays apart from what came after
        const std::string f = home + "/sites/valley.toml"; const fs::path wall = f + ".new"; fs::remove_all(home); Saved(a); Store s("lines"); s.Open(home, "valley.toml", a); s.Put(With(2));
        fs::create_directories(wall); Saved(a); s.Mark(a, With(2)); s.Put(With(5)); Check("!s.Trouble().empty()", !s.Trouble().empty()); s.Again(); s.Again(); Check("s.Trouble().empty()", s.Trouble().empty());
        fs::remove(wall); s.Again(); s.Close(); Check("!fs::exists(f + .spare)", !fs::exists(f + ".spare"));
        Store t("lines"); Check("Has(t.Open(home, valley.toml, a)) == 2", Has(t.Open(home, "valley.toml", a)) == 2); t.Put(With(5)); fs::create_directories(wall); Saved(b); t.Mark(b, With(5)); t.Close(); fs::remove(wall);      // and into another slot
        Store u("lines"); Check("Has(u.Open(home, valley.toml, a)) == 2", Has(u.Open(home, "valley.toml", a)) == 2); u.Close(); Store v("lines"); Check("Has(v.Open(home, valley.toml, b)) == 5", Has(v.Open(home, "valley.toml", b)) == 5);
    }
    fs::remove_all(ROOT);
    return Done();
}
