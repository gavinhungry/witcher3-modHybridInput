// Hybrid Input native fix.
//
// CInputManager tracks the last input type (pad / keyboard / mouse) per
// event and resets every action value whenever it changes. With a gamepad
// and mouse used together, each frame's mouse events flip the type to PC
// and the following pad event flips it back, so the camera's mouse
// actions (GI_MouseDampX/Y) are zeroed before anything reads them.
//
// This hook stops configured keys (mouse movement by default) from
// switching the type away from gamepad.

#include <windows.h>
#include <cstdint>
#include <cstdlib>
#include <cwchar>

#include "MinHook.h"
#include "log.h"
#include "pattern.h"

namespace {

struct DynArray {
  void* data;
  uint32_t size;
  uint32_t capacity;
};

struct InputEvent {
  int32_t key;    // EInputKey
  int32_t action; // 1 = press, 2 = release, 3 = axis
  float value;
  int32_t unknown0;
  int32_t unknown1;
};
static_assert(sizeof(InputEvent) == 20, "InputEvent layout");

// Offsets (game 5.x, DX12)
constexpr size_t kInputManagerListenerOffset = 0x58; // CInputManager -> listener sub-object
constexpr size_t kInputManagerLastType = 0x15C;      // 0 pad, 1 keyboard, 2 mouse, 3 none

constexpr uint32_t kTypePad = 0;
constexpr uint32_t kTypeKeyboard = 1;

struct Config {
  bool enabled = true;
  bool forceXInput = true;
  bool keepPad[512] = {};
  // Only keep gamepad mode if a pad event arrived this recently (ms).
  // 0 = always keep.
  uint32_t keepWindowMs = 250;
};

Config g_cfg;

ULONGLONG g_lastPadEvent = 0;
uintptr_t g_base = 0;

using ProcessInput_t = bool (*)(void*, DynArray*);

ProcessInput_t oProcessInput = nullptr;

template <typename T>
T& Field(void* obj, size_t off)
{
  return *reinterpret_cast<T*>(static_cast<uint8_t*>(obj) + off);
}

bool IsPadKey(int32_t k)
{
  return (k >= 0x88 && k <= 0x9B) || (k >= 0xFF && k <= 0x10F);
}

bool HasPadKey(const DynArray* arr)
{
  auto ev = static_cast<const InputEvent*>(arr->data);
  for (uint32_t i = 0; i < arr->size; ++i)
    if (IsPadKey(ev[i].key))
      return true;
  return false;
}

bool OnlyKeepPadKeys(const DynArray* arr)
{
  if (arr->size == 0)
    return false;
  auto ev = static_cast<const InputEvent*>(arr->data);
  for (uint32_t i = 0; i < arr->size; ++i) {
    int32_t k = ev[i].key;
    if (k < 0 || k >= 512 || !g_cfg.keepPad[k])
      return false;
  }
  return true;
}

bool hkProcessInput(void* listener, DynArray* in)
{
  void* im = static_cast<uint8_t*>(listener) - kInputManagerListenerOffset;
  auto& type = Field<uint32_t>(im, kInputManagerLastType);

  ULONGLONG now = GetTickCount64();
  if (HasPadKey(in))
    g_lastPadEvent = now;

  // Let mouse-only input switch modes normally so the menu cursor works.
  bool padActive = g_cfg.keepWindowMs == 0 || now - g_lastPadEvent <= g_cfg.keepWindowMs;
  if (!padActive || type != kTypePad || !OnlyKeepPadKeys(in))
    return oProcessInput(listener, in);

  // ProcessInput normalises mouse and keyboard to type 1. Present that
  // type to avoid a device-change reset, then restore gamepad mode.
  type = kTypeKeyboard;
  bool r = oProcessInput(listener, in);
  type = kTypePad;
  return r;
}

int KeyFromName(const wchar_t* s)
{
  if (!_wcsicmp(s, L"MouseX"))
    return 0xE4;
  if (!_wcsicmp(s, L"MouseY"))
    return 0xE5;
  if (!_wcsicmp(s, L"MouseWheel") || !_wcsicmp(s, L"MouseZ"))
    return 0xE6;
  wchar_t* end = nullptr;
  long v = wcstol(s, &end, 0); // numeric EInputKey, e.g. 0xE4
  return (end && *end == 0 && v >= 0 && v < 512) ? static_cast<int>(v) : -1;
}

void LoadConfig(const wchar_t* path)
{
  g_cfg.enabled = GetPrivateProfileIntW(L"HybridInput", L"Enabled", 1, path) != 0;
  g_cfg.forceXInput = GetPrivateProfileIntW(L"HybridInput", L"ForceXInput", 1, path) != 0;
  g_cfg.keepWindowMs = GetPrivateProfileIntW(L"HybridInput", L"KeepGamepadWindowMs", 250, path);

  wchar_t keys[512];
  GetPrivateProfileStringW(L"HybridInput", L"KeepGamepadKeys", L"MouseX,MouseY,MouseWheel", keys, 512, path);
  wchar_t* ctx = nullptr;
  for (wchar_t* tok = wcstok(keys, L", \t", &ctx); tok; tok = wcstok(nullptr, L", \t", &ctx)) {
    int k = KeyFromName(tok);
    if (k >= 0)
      g_cfg.keepPad[k] = true;
    else
      Log("config: unknown key '%ls'", tok);
  }
}

void ForceXInput()
{
  // Match the GameInput pointer check through the XInput allocation.
  // The short branch at +19 must land at +76 (19 + 2 + 0x37).
  // Leave only the branch opcode and relative call addresses variable.
  constexpr char pattern[] =
      "48 83 BF B0 04 00 00 00 48 8D 4C 24 20 41 B8 10 00 00 00 "
      "? 37 BA 30 01 00 00 E8 ? ? ? ? 48 8B 5C 24 20 33 D2 "
      "4C 8B 44 24 28 48 8B CB E8 ? ? ? ? 48 85 DB 74 44 "
      "48 8B 97 B0 04 00 00 48 8B CB E8 ? ? ? ? 48 8B D8 EB 32 "
      "BA F0 00 00 00 E8 ? ? ? ?";
  int matches = 0;
  uintptr_t start = FindUniquePattern(pattern, &matches);
  if (!start) {
    Log("ForceXInput: %d backend matches, skipping", matches);
    return;
  }

  auto branch = reinterpret_cast<uint8_t*>(start + 19);
  if (*branch == 0xEB) {
    Log("ForceXInput: already patched");
    return;
  }
  if (*branch != 0x74) {
    Log("ForceXInput: unexpected branch opcode %02X, skipping", *branch);
    return;
  }

  DWORD oldProtect;
  if (!VirtualProtect(branch, 1, PAGE_EXECUTE_READWRITE, &oldProtect)) {
    Log("ForceXInput: cannot change page protection (error %lu)", GetLastError());
    return;
  }
  *branch = 0xEB; // JE -> JMP to the game's existing XInput fallback.
  DWORD unused;
  if (!VirtualProtect(branch, 1, oldProtect, &unused))
    Log("ForceXInput: cannot restore page protection (error %lu)", GetLastError());
  if (!FlushInstructionCache(GetCurrentProcess(), branch, 1))
    Log("ForceXInput: instruction cache flush failed (error %lu)", GetLastError());
  Log("ForceXInput: applied at rva %08llX", static_cast<unsigned long long>(start + 19 - g_base));
}

void Install()
{
  if (!g_cfg.enabled)
    return;

  g_base = ModuleBase();

  // Backend selection happens before the first input event.
  if (g_cfg.forceXInput)
    ForceXInput();

  int matches = 0;
  uintptr_t address = FindUniquePattern(
      "40 55 56 57 41 55 41 56 48 8D 6C 24 C9 48 81 EC 00 01 00 00", &matches);
  if (!address) {
    Log("InputManager::ProcessInput: %d matches, skipping camera hook", matches);
    return;
  }
  Log("InputManager::ProcessInput: found at rva %08llX",
      static_cast<unsigned long long>(address - g_base));

  MH_STATUS st = MH_Initialize();
  if (st != MH_OK) {
    Log("MH_Initialize failed: %s", MH_StatusToString(st));
    return;
  }
  auto target = reinterpret_cast<void*>(address);
  st = MH_CreateHook(target, reinterpret_cast<void*>(hkProcessInput), reinterpret_cast<void**>(&oProcessInput));
  if (st != MH_OK) {
    Log("MH_CreateHook failed: %s", MH_StatusToString(st));
    return;
  }
  st = MH_EnableHook(target);
  Log("InputManager::ProcessInput: MH_EnableHook: %s", MH_StatusToString(st));
}

void SiblingPath(HINSTANCE inst, const wchar_t* name, wchar_t* out)
{
  GetModuleFileNameW(inst, out, MAX_PATH);
  if (wchar_t* slash = wcsrchr(out, L'\\'))
    lstrcpyW(slash + 1, name);
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID)
{
  if (reason == DLL_PROCESS_ATTACH) {
    DisableThreadLibraryCalls(inst);

    wchar_t iniPath[MAX_PATH], logPath[MAX_PATH];
    SiblingPath(inst, L"hybridinput.ini", iniPath);
    SiblingPath(inst, L"hybridinput.log", logPath);

    // Read Log= before opening the log so it can be turned off entirely.
    if (GetPrivateProfileIntW(L"HybridInput", L"Log", 1, iniPath))
      LogOpen(logPath);
    Log("Hybrid Input native loaded, module base %p", reinterpret_cast<void*>(ModuleBase()));

    LoadConfig(iniPath);
    Log("config: Enabled=%d ForceXInput=%d KeepGamepadWindowMs=%u",
        g_cfg.enabled, g_cfg.forceXInput, g_cfg.keepWindowMs);

    Install();
  }
  return TRUE;
}
