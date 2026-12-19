// dinput8.dll proxy: forwards DirectInput8Create to the system DLL.

#include <windows.h>

using DirectInput8Create_t = HRESULT(WINAPI*)(HINSTANCE, DWORD, const GUID&, LPVOID*, LPUNKNOWN);

static DirectInput8Create_t RealDirectInput8Create()
{
  static DirectInput8Create_t real = nullptr;
  if (!real) {
    wchar_t path[MAX_PATH];
    GetSystemDirectoryW(path, MAX_PATH);
    lstrcatW(path, L"\\dinput8.dll");
    if (HMODULE mod = LoadLibraryW(path))
      real = reinterpret_cast<DirectInput8Create_t>(GetProcAddress(mod, "DirectInput8Create"));
  }
  return real;
}

extern "C" __declspec(dllexport) HRESULT WINAPI DirectInput8Create(
  HINSTANCE inst, DWORD version, const GUID& riid, LPVOID* out, LPUNKNOWN outer)
{
  auto real = RealDirectInput8Create();
  if (!real)
    return E_FAIL;
  return real(inst, version, riid, out, outer);
}
