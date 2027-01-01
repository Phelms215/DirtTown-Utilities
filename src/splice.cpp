#include "splice.h"
#include "cables.h"
#include "ends.h"
#include "escape.h"
#include "host.h"
#include "hung.h"
#include "van.h"
#include "work.h"
#include "../third_party/modloader/paper.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

using namespace host;
using splices::COLORS;
using splices::LINES;
using splices::TOWN;
namespace splice {
static uint32_t open = 0;                                          // the box's number
static bool fresh = false;
struct Pick { bool on = false; uint32_t cable = 0; int line = -1; };      // line -1: the whole cable
static Pick pick;
static uint32_t sure = 0;                                          // the cable whose "take it out" was clicked once
static std::string says;

bool IsOpen() { return open != 0; }
uint32_t Which() { return open; }
static void Show(uint32_t id) {
    if ((open != 0) != (id != 0)) { escape::Hold(id != 0); ml->FreeMouse(MOD, id != 0); }
    open = id; fresh = id != 0; pick = {}; sure = 0; says.clear();
}
void Close() { if (open) Show(0); }
bool Box(uint32_t id, const std::string& title, bool pressed) {
    const ends::End* e = ends::Of(id);
    if (!e) return false;
    const int n = cables::On(id);
    const std::string state = (e->sort == splices::FED ? "The town's data comes up in it. " : "") + (n == 0 ? std::string("No cable of yours ends in it yet") : n == 1 ? "One cable ends in it" : Says("%d cables end in it", n));
    const bool van = van::Close(e->at, VAN);
    Card(title.c_str(), state, van ? "Open it" : nullptr, work::ClimbWord(), van ? nullptr : "Park the splicing van within 25 m, then it can be opened");
    if (van && pressed) { cables::Joined(); Show(id); }
    return true;
}
bool Empty(bool pressed) {
    for (const ends::End& e : ends::All()) if ((e.sort == splices::FED || e.what == places::HANDHOLE) && Far(e.hand) < 2.8 && Off(e.hand) < .6) return Box(e.id, e.title, pressed);
    return false;
}
void Tick() {
    if (!open) return;
    if (hands->version >= 2) hands->Rest();                        // what is typed or clicked in the window works no tool
    const ends::End* e = ends::Of(open);
    if (!foot || !e || std::min(Far(e->hand), Far(e->at)) > 4.5) Close();
}

// ---- the sheet
static ImU32 Ink(uint32_t rgb, float a = 1) { return IM_COL32(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255, (int)(a * 255)); }
static std::string Name(uint32_t cable) { return cable == TOWN ? "The town's line" : Says("Cable %u", cable); }
static void Click(uint32_t cable, int line) {
    splices::Book& net = cables::Net();
    sure = 0; says.clear();
    if (!pick.on || (pick.line < 0) != (line < 0)) { pick = { true, cable, line }; return; }
    if (pick.cable == cable && pick.line == line) { pick = {}; return; }
    if (line < 0) {
        const int n = net.Match(open, pick.cable, cable);
        says = n == LINES ? "All six are joined, color to color" : n ? Says("%d lines joined. The others were in use already", n) : "Nothing was free to join between those two";
    } else if (!net.Join(open, pick.cable, pick.line, cable, line, &says)) { pick = { true, cable, line }; return; }
    pick = {};
    cables::Joined();
}
static bool Sheet(const ends::End& e) {
    splices::Book& net = cables::Net();
    const std::vector<uint32_t> in = net.In(open);
    const float k = paper::S();
    paper::Sheet();
    bool close = paper::Title(e.title.c_str(), "Close it");
    paper::Note(in.size() < 2 ? "At least two cables have to end in here before there is something to join. Lead a data cable into it from a reel."
        : "Click a line, then the one it goes on to. Click two cable names to join them color to color. Right-click takes a line apart. A line with a ring round it carries data.");
    ImGui::Dummy(ImVec2(0, 4 * k));

    constexpr float ROW = 23, HEAD = 48, GAP = 14;
    const float wide = ImGui::GetContentRegionAvail().x, block = HEAD + ROW * LINES + GAP, all_high = (float)((in.size() + 1) / 2) * block * k;
    const float room = std::min(all_high + 4 * k, ImGui::GetIO().DisplaySize.y * .62f);
    ImGui::BeginChild("##lines", ImVec2(wide, std::max(60 * k, room)), 0, ImGuiWindowFlags_NoBackground);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const float full = ImGui::GetContentRegionAvail().x, side = std::floor(full * .34f);
    const auto dot = [&](size_t i, int line) { return ImVec2(o.x + (i & 1 ? full - side : side), o.y + ((float)(i / 2) * block + HEAD + ROW * ((float)line + .5f)) * k); };
    std::map<uint32_t, size_t> at;
    for (size_t i = 0; i < in.size(); i++) at[in[i]] = i;
    // what is joined, drawn first so that the dots lie over it
    const auto curve = [&](ImVec2 a, bool a_right, ImVec2 b, bool b_right, ImU32 from, ImU32 to, float thick) {
        const float out = a_right == b_right ? 90 * k : std::fabs(a.x - b.x) * .5f;
        const ImVec2 c(a.x + (a_right ? -out : out), a.y), d(b.x + (b_right ? -out : out), b.y);
        ImVec2 was = a;
        constexpr int N = 28;
        for (int s = 1; s <= N; s++) {
            const float t = (float)s / N, u = 1 - t;
            const ImVec2 p(u * u * u * a.x + 3 * u * u * t * c.x + 3 * u * t * t * d.x + t * t * t * b.x, u * u * u * a.y + 3 * u * u * t * c.y + 3 * u * t * t * d.y + t * t * t * b.y);
            dl->AddLine(was, p, paper::Col(paper::kInk, .55f), thick + 2 * k);
            was = p;
        }
        was = a;
        for (int s = 1; s <= N; s++) {
            const float t = (float)s / N, u = 1 - t;
            const ImVec2 p(u * u * u * a.x + 3 * u * u * t * c.x + 3 * u * t * t * d.x + t * t * t * b.x, u * u * u * a.y + 3 * u * u * t * c.y + 3 * u * t * t * d.y + t * t * t * b.y);
            dl->AddLine(was, p, s <= N / 2 ? from : to, thick);
            was = p;
        }
    };
    for (const splices::Joined& j : net.joined) if (j.box == open && at.count(j.cable[0]) && at.count(j.cable[1])) {
        const size_t a = at[j.cable[0]], b = at[j.cable[1]];
        curve(dot(a, j.line[0]), a & 1, dot(b, j.line[1]), b & 1, Ink(COLORS[j.line[0]].rgb), Ink(COLORS[j.line[1]].rgb), 4 * k);
    }
    uint32_t wind = 0;
    for (size_t i = 0; i < in.size(); i++) {
        const uint32_t id = in[i];
        const bool right = i & 1;
        const float x = right ? o.x + full - side : o.x, y = o.y + (float)(i / 2) * block * k;
        ImGui::PushID((int)id);
        const bool chosen = pick.on && pick.line < 0 && pick.cable == id;
        ImGui::SetCursorScreenPos(ImVec2(x + (right ? 8 * k : 0), y));
        if (paper::Button(Name(id).c_str(), ImVec2(side - 8 * k - (id == TOWN ? 0 : 84 * k), 0), chosen, paper::kCaps, std::floor(24 * k))) Click(id, -1);
        if (id != TOWN) {
            ImGui::SameLine(0, 4 * k);
            if (paper::Button(sure == id ? "Sure?##out" : "Take out##out", ImVec2(80 * k, 0), sure == id, paper::kCaps * .8f, std::floor(24 * k))) { if (sure == id) wind = id; else sure = id; }
        }
        ImGui::SetCursorScreenPos(ImVec2(x + (right ? 8 * k : 0), y + 26 * k));
        paper::Dim(id == TOWN ? "comes up here, always live" : cables::Reaches(id, open).c_str());
        for (int l = 0; l < LINES; l++) {
            const ImVec2 c = dot(i, l);
            const float r = 7 * k, y0 = c.y - ROW * k / 2;
            const bool lit = net.Lit(open, id, l), mine = pick.on && pick.cable == id && pick.line == l;
            ImGui::PushID(l);
            ImGui::SetCursorScreenPos(ImVec2(right ? c.x - r * 1.6f : x, y0));
            if (ImGui::InvisibleButton("##line", ImVec2(side + r * 1.6f, ROW * k))) Click(id, l);
            const bool over = ImGui::IsItemHovered();
            if (over && ImGui::IsMouseClicked(ImGuiMouseButton_Right) && net.Part(open, id, l)) { cables::Joined(); says = "Taken apart"; pick = {}; }
            ImGui::PopID();
            const float x0 = right ? c.x : x + 4 * k, x1 = right ? x + side - 4 * k : c.x;
            if (over || mine) dl->AddRectFilled(ImVec2(x0, y0 + 1 * k), ImVec2(x1, y0 + (ROW - 1) * k), paper::Col(paper::kInk, mine ? .2f : .09f));
            dl->AddLine(ImVec2(x0, c.y), ImVec2(x1, c.y), paper::Col(paper::kInk, .55f), 6 * k);
            dl->AddLine(ImVec2(x0, c.y), ImVec2(x1, c.y), Ink(COLORS[l].rgb), 4 * k);
            {
                const paper::Font f(paper::fLabel, paper::kSmall);
                const ImVec2 t = ImGui::CalcTextSize(COLORS[l].name);
                const ImVec2 p(right ? x1 - t.x - 6 * k : x0 + 6 * k, std::floor(c.y - t.y / 2));
                dl->AddRectFilled(ImVec2(p.x - 3 * k, p.y), ImVec2(p.x + t.x + 3 * k, p.y + t.y), paper::kPaper);
                dl->AddText(p, paper::kInk, COLORS[l].name);
            }
            if (lit) dl->AddCircle(c, r + 4 * k, IM_COL32(36, 140, 60, 255), 0, 2.4f * k);
            dl->AddCircleFilled(c, r + 1.5f * k, paper::kInk);
            dl->AddCircleFilled(c, r, Ink(COLORS[l].rgb));
            if (mine) dl->AddCircle(c, r + 7 * k, paper::kRed, 0, 2.4f * k);
        }
        ImGui::PopID();
    }
    if (pick.on && pick.line >= 0 && at.count(pick.cable) && ImGui::IsWindowHovered()) {      // the loose end follows the mouse
        const size_t a = at[pick.cable];
        const ImVec2 m = ImGui::GetIO().MousePos;
        curve(dot(a, pick.line), a & 1, m, !(a & 1), Ink(COLORS[pick.line].rgb), Ink(COLORS[pick.line].rgb), 4 * k);
    }
    ImGui::SetCursorScreenPos(o);
    ImGui::Dummy(ImVec2(full, std::max(1.f, all_high)));
    ImGui::EndChild();

    if (!says.empty()) paper::Dim(says.c_str(), paper::kInk);
    else paper::Dim(pick.on ? pick.line < 0 ? "Now the name of the cable it goes on to" : (std::string(COLORS[pick.line].name) + " of " + Name(pick.cable) + ": now click the line it goes on to").c_str() : " ");
    if (hung::Of(open) && cables::On(open) == 0) {
        ImGui::Dummy(ImVec2(0, 4 * k));
        if (paper::Button("Take the box down", ImVec2(0, 0), false)) { const uint32_t id = open; Close(); hung::Remove(id); return false; }
    }
    if (wind) { sure = 0; pick = {}; cables::Wind(wind); says = "The cable is out, and wound up on its reel"; }
    ImGui::Dummy(ImVec2(0, 4 * k));
    return close;
}
void Frame(uintptr_t s) {
    MLImGui g;
    if (!open || !site || s != site || !ml->ImGui(&g)) return;
    const ends::End* e = ends::Of(open);
    if (!e) { Close(); return; }
    const ends::End box = *e;                                      // what one does in there may take it away
    paper::Begin(g);
    ImGui::SetNextFrameWantCaptureKeyboard(true);                  // or a letter works the game as well
    const float k = paper::S();
    const ImVec2 all = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(std::min(820 * k, all.x - 40 * k), 0), ImGuiCond_Always);
    if (fresh) { ImGui::SetNextWindowPos(ImVec2(all.x * .5f, all.y * .12f), ImGuiCond_Always, ImVec2(.5f, 0)); ImGui::SetNextWindowFocus(); fresh = false; }
    bool close = false;
    if (ImGui::Begin("##utilities_splice", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        close = Sheet(box);
        paper::KeepOnScreen();
    }
    ImGui::End();
    if (escape::Pressed()) { if (pick.on) pick = {}; else close = true; }
    if (close) Close();
}
}
