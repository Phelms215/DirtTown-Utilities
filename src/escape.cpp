#include "escape.h"
#include <atomic>
#include <windows.h>

namespace escape {
static std::atomic<bool> hold{ false }, numbers{ false }, pressed{ false }; static std::atomic<int> number{ -1 }; static WNDPROC game = nullptr;
static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    static bool down = false;                                      // its release is ours as well, though the screen may be shut by then
    if (w == VK_ESCAPE && m == WM_KEYDOWN && hold) { if (!down) pressed = true; down = true; return 0; }
    if (w == VK_ESCAPE && m == WM_KEYUP && down) { down = false; return 0; }
    static bool digit[10] = {}; if (w >= '0' && w <= '9') {
        bool& d = digit[w - '0']; if (m == WM_KEYDOWN && numbers) { if (!d) number = (int)(w - '0'); d = true; return 0; }
        if (m == WM_KEYUP && d) { d = false; return 0; }
    }
    return CallWindowProcW(game, h, m, w, l);
}
static void Watch() {
    if (game) return; HWND h = nullptr;
    EnumWindows([](HWND w, LPARAM out) -> BOOL { DWORD id = 0; GetWindowThreadProcessId(w, &id); if (id != GetCurrentProcessId() || !IsWindowVisible(w) || GetWindow(w, GW_OWNER)) return TRUE; *(HWND*)out = w; return FALSE; }, (LPARAM)&h);
    if (h) game = (WNDPROC)SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)Proc);
}
void Hold(bool on, bool also) { Watch(); pressed = false; number = -1; numbers = on && also; hold = on; }
int Number() { return number.exchange(-1); }
bool Pressed() { return pressed.exchange(false); }
}
