// Just enough of Windows for the mod's own code to run in test/world/play.cpp, in a made-up world
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include "../../third_party/economy/economy.h"
#include "../../third_party/hand_tools/hand_tools.h"
#include "../../third_party/lines_power/power.h"
#include "../../third_party/modloader/modloader.h"
#include "../../third_party/planner/planner.h"
#define WINAPI
#define TRUE 1
#define MAX_PATH 260
#define DLL_PROCESS_ATTACH 1
#define CP_UTF8 65001
#define __declspec(x)
using BOOL = int; using DWORD = unsigned; using LPVOID = void*; using HINSTANCE = void*;
inline void DisableThreadLibraryCalls(HINSTANCE) {}
extern std::wstring fake_dll, fake_roaming;
inline DWORD GetModuleFileNameW(HINSTANCE, wchar_t* out, DWORD n) { wcsncpy(out, fake_dll.c_str(), n); return 1; }
inline DWORD GetEnvironmentVariableW(const wchar_t*, wchar_t* out, DWORD n) { wcsncpy(out, fake_roaming.c_str(), n); return 1; }
inline DWORD GetEnvironmentVariableA(const char*, char*, DWORD) { return 0; }
inline BOOL SetEnvironmentVariableA(const char*, const char*) { return 1; }
inline int WideCharToMultiByte(int, int, const wchar_t* in, int, char* out, int n, void*, void*) { wcstombs(out, in, (size_t)n); return 1; }
const MLApi* MLBind();
const HandToolsApi* HandToolsBind();
const PowerApi* PowerBind();
const PlannerApi* PlannerBind();
inline const EconomyApi* EconomyBind() { return nullptr; }
