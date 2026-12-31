// Stands in for SDL3.dll during the tests: one PlayStation controller, and VISE's own virtual one, which has to be skipped.
#include <windows.h>
#include <cstdint>
static int g_button = -1, g_left, g_locks; static uint32_t g_ids[2] = {7, 9};
#define OUT_ extern "C" __declspec(dllexport)
OUT_ void sdlPress(int button, int left) { g_button = button; g_left = left; }
OUT_ int sdlLocks() { return g_locks; }
OUT_ uint32_t* SDL_GetGamepads(int* n) { *n = 2; return g_ids; }
OUT_ void* SDL_GetGamepadFromID(uint32_t id) { return (void*)(uintptr_t)id; }
OUT_ bool SDL_GetGamepadButton(void* p, int b) { return p == (void*)9 ? b == 0 : b == g_button; }
OUT_ int16_t SDL_GetGamepadAxis(void* p, int a) { return p == (void*)7 && a == 4 ? int16_t(g_left) : 0; }
OUT_ const char* SDL_GetGamepadName(void* p) { return p == (void*)9 ? "VISE Virtual Controller" : "DualSense"; }
OUT_ void SDL_free(void*) {}
OUT_ void SDL_LockJoysticks() { ++g_locks; }
OUT_ void SDL_UnlockJoysticks() { --g_locks; }
