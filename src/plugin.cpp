// Utilities: data cable from box to box and the lines in it, pipes in the ground, and who has data, water, sewer and gas from all of it
#include "api.h"
#include "cables.h"
#include "company.h"
#include "drains.h"
#include "ends.h"
#include "game/build.h"
#include "host.h"
#include "hung.h"
#include "keep.h"
#include "lines.h"
#include "offmap.h"
#include "off.h"
#include "plan.h"
#include "splice.h"
#include "tags.h"
#include "van.h"
#include "work.h"
#include <windows.h>
#include <string>

using namespace host;
constexpr unsigned SETTLED = 75;                                   // ticks after which everything on a map lies where it lies
static bool on = false, joined = false;

static void OpenMap(uintptr_t s, const std::string& map, const std::string& save) {
    site = s; ticks = 0;
    keep::Open(map, save);
    plan::Open();
    drains::Open();
    company::Open();
}
static void CloseMap() {
    keep::Close();
    splice::Close();
    site = 0;
}
static void Tick(uintptr_t s) {
    static uintptr_t was = 0;
    static std::string file;
    static unsigned n = 0;
    if (!on) return;
    if (!joined) {
        joined = true;
        if (!Join()) { ml->Log(MOD, "off: it needs the mod Hand Tools"); ml->Toast("Utilities is off: it needs the mod Hand Tools"); on = false; api::Offer(false); return; }
        goods::Join();
        ends::Join();
        keep::Join();
        company::Join();
        ml->Log(MOD, "Lines & Power is %s, Economy and Planner are not needed", power ? "there" : "not there: no poles and no houses");
    }
    if (ml->Session(nullptr)) {                                    // the players' maps would drift apart
        static bool said = false;
        if (!said) { ml->Log(MOD, "it does nothing in multiplayer"); ml->Toast("Utilities does nothing in multiplayer"); }
        said = true; site = 0; was = 0;
        keep::Close();
        splice::Close();
        return;
    }
    if (std::string f, save, title; s != was || n++ % 30 == 0) {
        if (!game::SiteFiles(s, &f, &save, &title)) f.clear();
        if (s != was || f != file) {
            CloseMap();
            was = s; file = f;
            if (!f.empty()) OpenMap(s, f, save);
        }
    }
    if (!site) return;
    ticks++;
    Look();
    tags::Tick();
    ends::Tick();
    hung::Tick();
    if (ticks < SETTLED) return;
    van::Tick();
    cables::Tick();
    lines::Tick();
    drains::Tick();
    offmap::Tick();
    goods::Tick();
    splice::Tick();
    work::Tick();
    keep::Tick(s);
    plan::Tick();
    company::Tick();
    api::Tick();                                                   // last: it calls other mods, and they may change anything
}
static void Draw(uintptr_t s) {
    if (!on || !site || s != site || ticks < SETTLED) return;
    ends::Draw();
    hung::Draw();
    cables::Draw();
    lines::Draw();
    offmap::Draw();
}
static void Frame(uintptr_t s) { if (on && site && s == site) splice::Frame(s); }

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(h);
    const MLApi* api = MLBind();
    if (!api) return TRUE;
    if (api->version < 5) { api->Log(MOD, "off: it needs Dirt Town Mod Loader 4.0 or newer"); return TRUE; }
    wchar_t at[MAX_PATH] = L"";
    GetModuleFileNameW(h, at, MAX_PATH);
    if (wchar_t* cut = wcsrchr(at, L'\\')) cut[1] = 0;
    char u[MAX_PATH * 3] = "";
    WideCharToMultiByte(CP_UTF8, 0, at, -1, u, sizeof u, nullptr, nullptr);
    folder = u;
    for (char& c : folder) if (c == '\\') c = '/';
    ml = api;
    if (!game::Init(api, MOD, Draw)) { off::Say(api, MOD, "Utilities", FindBuild(api->game_id)); return TRUE; }
    if (!machine::Init(api, MOD)) { ml->Log(MOD, "off: the van cannot be reached in this version of the game"); off::Say(api, MOD, "Utilities", false); return TRUE; }
    if (!ml->Subscribe(MOD, ML_TICK, (void*)&Tick) || !ml->Subscribe(MOD, ML_FRAME, (void*)&Frame)) { ml->Log(MOD, "off: the loader does not call it"); return TRUE; }
    on = true;
    api::Offer(true);
    ml->Log(MOD, "ready");
    return TRUE;
}
