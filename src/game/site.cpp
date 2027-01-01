#include "inside.h"
#include <cmath>

namespace game {
const MLApi* ml = nullptr;
const char* mod = "";
const GameBuild* B = nullptr;
static void* orig_frame;
static void (*draw_cb)(uintptr_t);

static void Ours(uintptr_t site) {
    __try {
        if (draw_cb) draw_cb(site);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        draw_cb = nullptr;
        ml->Log(mod, "drawing failed. What this mod draws is off until the game is started again");
    }
}

static void Frame(uintptr_t site) { ((void (*)(uintptr_t))orig_frame)(site); Ours(site); }
static void* FrameGives(void* to, uintptr_t site) { void* r = ((void* (*)(void*, uintptr_t))orig_frame)(to, site); Ours(site); return r; }

static bool Off(const char* why, const char* what) {
    ml->Log(mod, why, what);
    B = nullptr;
    return false;
}

bool Init(const MLApi* api, const char* name, void (*on_draw)(uintptr_t)) {
    ml = api; mod = name; draw_cb = on_draw;
    const GameBuild* b = FindBuild(ml->game_id);
    if (!b) return Off("off: it does not know this version of the game (%s) yet", ml->game_id);

    const struct { const char* what; const Routine& r; } all[] = {
        { "load model", b->load_model }, { "alloc", b->alloc }, { "release", b->release }, { "free", b->free_sized },
        { "frame", b->frame_fn }, { "ground", b->ground }, { "ground cell", b->cell }, { "set ground cell", b->set_cell },
        { "rock make", b->rock_make }, { "rock remove", b->rock_remove }, { "rock drop", b->rock_drop }, { "body place", b->body_at }, { "body speed", b->body_speed },
        { "lift choice", b->lift_choose }, { "lift", b->lift }, { "prompt", b->prompt_fn }, { "stuck", b->stuck_fn }, { "footprint", b->foot }, { "send back", b->send_back }, { "placing", b->place_at }, { "making", b->make }, { "giving", b->give } };
    for (const auto& a : all) if (!Matches(ml->game, a.r)) return Off("off: the game's %s routine is not what was expected", a.what);

    if (!ml->HookCall(mod, b->frame.site, b->frame.target, b->frame_gives ? (void*)&FrameGives : (void*)&Frame, &orig_frame))
        return Off("off: %s could not be hooked", "the drawing call");
    B = b;
    if (!HookPrompt()) ml->Log(mod, "the game's own prompt goes on calling the tools rocks");
    if (!HookStuck()) ml->Log(mod, "what settled into loose ground can't be picked up");
    return true;
}

static bool Read(uintptr_t at, char* out, size_t n) {
    const Text& t = At<Text>(at);
    *out = 0;
    if (!t.p || !t.n || t.n >= n) return false;
    memcpy(out, t.p, (size_t)t.n); out[t.n] = 0;
    return true;
}
static bool ReadName(uintptr_t at, char* out, size_t n) {
    if (!B->plain_names) return Read(at, out, n);
    const char* p = At<const char*>(at);
    const size_t k = p ? strnlen(p, n) : n;
    *out = 0;
    if (!k || k >= n) return false;
    memcpy(out, p, k); out[k] = 0;
    return true;
}
static bool ReadFiles(uintptr_t site, char* file, char* save, char* title, size_t n) {
    __try {
        Read(site + B->site_name, title, n);
        ReadName(site + B->site_save, save, n);
        return ReadName(site + B->site_file, file, n) && !strstr(file, "/data/ui/");
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SiteFiles(uintptr_t site, std::string* file, std::string* save, std::string* title) {
    char f[1024] = "", s[1024] = "", t[1024] = "";
    if (!B || !site || !ReadFiles(site, f, s, t, sizeof f)) return false;
    *file = f; *save = s; *title = t;
    return true;
}

bool Look(uintptr_t site, float* heading, float* yaw, float* pitch) {
    if (!B) return false;
    __try {
        const uintptr_t w = ml->Controlled(site);
        char name[64] = "";
        if (!w || !ml->MachineName(w, name, sizeof name) || strncmp(name, "walker", 6)) return false;
        *heading = At<float>(w + B->heading); *yaw = At<float>(w + B->look_yaw); *pitch = At<float>(w + B->look_pitch);
        return std::isfinite(*heading + *yaw + *pitch);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}
