// The game's screen for the made-up world: Dear ImGui with a font of this machine, a mouse, and a picture of what was drawn
#include "../../third_party/modloader/paper.h"
#include "world.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <vector>
namespace escape { void Press(); }
static ImFont* font = nullptr;
static ImGuiContext* c = nullptr;
constexpr int W = 1280, H = 960;
static void Screen() {
    if (c) return;
    c = ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(W, H); io.DeltaTime = 1 / 60.f; io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    for (const char* f : { "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/mnt/c/Windows/Fonts/arialbd.ttf" }) if (!font && std::filesystem::exists(f)) font = io.Fonts->AddFontFromFileTTF(f, 16);
    if (!font) font = io.Fonts->AddFontDefault();
    ImGui::GetStyle().Colors[ImGuiCol_Text] = ImVec4(.16f, .14f, .09f, 1);
    ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = ImVec4(0, 0, 0, 0);
}
int GetImGui(MLImGui* g) {
    *g = {};
    g->context = c; g->scale = 1; g->alloc = [](size_t n, void*) { return malloc(n); }; g->free = [](void* p, void*) { free(p); };
    g->font_bold = g->font_regular = g->font_black = g->font_mono = g->font_mono_bold = font;
    return 1;
}
namespace world {
void Escape() { escape::Press(); }
static void Shot() { Screen(); ImGui::NewFrame(); frames = true; Run(1 / 60.); frames = false; ImGui::Render(); 
    for (ImTextureData* t : ImGui::GetPlatformIO().Textures) if (t->Status != ImTextureStatus_OK) { if (t->Status == ImTextureStatus_WantDestroy) t->SetStatus(ImTextureStatus_Destroyed); else { t->SetTexID((ImTextureID)(intptr_t)t); t->SetStatus(ImTextureStatus_OK); } } }
void Mouse(float x, float y, int button) {
    Screen();
    ImGui::GetIO().AddMousePosEvent(x, y); Shot(); Shot();
    if (button < 0) return;
    ImGui::GetIO().AddMouseButtonEvent(button, true); Shot(); ImGui::GetIO().AddMouseButtonEvent(button, false); Shot(); Shot();
}
bool Picture(const char* file) {
    Shot(); Shot();
    std::vector<float> px((size_t)W * H * 3, .45f);
    const ImDrawData* d = ImGui::GetDrawData();
    for (const ImDrawList* l : d->CmdLists) for (const ImDrawCmd& m : l->CmdBuffer) {
        const auto* t = (const ImTextureData*)(intptr_t)m.GetTexID();
        for (unsigned i = 0; i + 2 < m.ElemCount; i += 3) {
            const ImDrawVert* v[3];
            for (unsigned k = 0; k < 3; k++) v[k] = &l->VtxBuffer[(int)(l->IdxBuffer[(int)(m.IdxOffset + i + k)] + m.VtxOffset)];
            const auto cross = [](ImVec2 a, ImVec2 b, float x, float y) { return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x); };
            const float area = cross(v[0]->pos, v[1]->pos, v[2]->pos.x, v[2]->pos.y);
            if (std::fabs(area) < 1e-6f) continue;
            const int x0 = std::max((int)m.ClipRect.x, (int)std::floor(std::min({ v[0]->pos.x, v[1]->pos.x, v[2]->pos.x }))), x1 = std::min({ W - 1, (int)m.ClipRect.z - 1, (int)std::ceil(std::max({ v[0]->pos.x, v[1]->pos.x, v[2]->pos.x })) });
            const int y0 = std::max((int)m.ClipRect.y, (int)std::floor(std::min({ v[0]->pos.y, v[1]->pos.y, v[2]->pos.y }))), y1 = std::min({ H - 1, (int)m.ClipRect.w - 1, (int)std::ceil(std::max({ v[0]->pos.y, v[1]->pos.y, v[2]->pos.y })) });
            for (int y = std::max(0, y0); y <= y1; y++) for (int x = std::max(0, x0); x <= x1; x++) {
                float w[3];
                for (int k = 0; k < 3; k++) w[k] = cross(v[(k + 1) % 3]->pos, v[(k + 2) % 3]->pos, (float)x + .5f, (float)y + .5f) / area;
                if (w[0] < 0 || w[1] < 0 || w[2] < 0) continue;
                float col[4] = {}, u = 0, s = 0;
                for (int k = 0; k < 3; k++) { for (int q = 0; q < 4; q++) col[q] += w[k] * (float)(v[k]->col >> (8 * q) & 255) / 255; u += w[k] * v[k]->uv.x; s += w[k] * v[k]->uv.y; }
                if (t && t->Pixels) { const unsigned char* p = t->Pixels + ((size_t)std::clamp((int)(s * (float)t->Height), 0, t->Height - 1) * (size_t)t->Width + (size_t)std::clamp((int)(u * (float)t->Width), 0, t->Width - 1)) * (size_t)t->BytesPerPixel; col[3] *= (float)p[t->BytesPerPixel - 1] / 255; }
                float* o = &px[((size_t)y * W + (size_t)x) * 3];
                for (int q = 0; q < 3; q++) o[q] = o[q] * (1 - col[3]) + col[q] * col[3];
            }
        }
    }
    FILE* f = fopen(file, "wb");
    if (!f) return false;
    fprintf(f, "P6 %d %d 255\n", W, H);
    for (const float p : px) fputc((int)(std::clamp(p, 0.f, 1.f) * 255), f);
    fclose(f);
    return true;
}
}
