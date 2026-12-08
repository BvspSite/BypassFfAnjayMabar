#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>

namespace tenzobypass {

class Injector {
public:
    static bool EnableDebugPrivilege();
    static DWORD FindEmulatorProcess();
    static std::string ResolveDllPath();
    static bool IsDllInjected(DWORD pid, const std::wstring& dll_name = L"TenzoDLL.dll");
    static bool Inject(DWORD pid, const std::string& dll_path = "");
    static bool EnsureInjected();
};

}
