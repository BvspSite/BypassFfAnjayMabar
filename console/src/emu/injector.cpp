#include "tenzobypass/emu/injector.hpp"
#include "tenzobypass/ui/logger.hpp"
#include <tlhelp32.h>
#include <psapi.h>
#include <vector>
#include <filesystem>
#include <iostream>

#pragma comment(lib, "psapi.lib")

namespace fs = std::filesystem;

namespace tenzobypass {

namespace {

std::wstring ToWide(const std::string& str) {
    if (str.empty()) return std::wstring();
    int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    if (len <= 0) len = MultiByteToWideChar(CP_ACP, 0, str.c_str(), -1, nullptr, 0);
    if (len <= 0) return std::wstring(str.begin(), str.end());
    std::wstring out(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, out.data(), len);
    out.resize(static_cast<size_t>(len - 1));
    return out;
}

std::string GetExeDir() {
    char path[MAX_PATH] = {0};
    if (GetModuleFileNameA(NULL, path, MAX_PATH)) {
        std::string full_path(path);
        size_t last_slash = full_path.find_last_of("\\/");
        if (last_slash != std::string::npos) {
            return full_path.substr(0, last_slash);
        }
    }
    return ".";
}

}

bool Injector::EnableDebugPrivilege() {
    HANDLE hToken = NULL;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken)) {
        return false;
    }
    LUID luid;
    if (!LookupPrivilegeValueA(NULL, "SeDebugPrivilege", &luid)) {
        CloseHandle(hToken);
        return false;
    }
    TOKEN_PRIVILEGES tp;
    tp.PrivilegeCount = 1;
    tp.Privileges[0].Luid = luid;
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    BOOL res = AdjustTokenPrivileges(hToken, FALSE, &tp, sizeof(tp), NULL, NULL);
    CloseHandle(hToken);
    return res && (GetLastError() == ERROR_SUCCESS);
}

DWORD Injector::FindEmulatorProcess() {
    EnableDebugPrivilege();

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);

    const std::vector<std::wstring> targets = {
        L"HD-Player.exe",
        L"HD-Player",
        L"MSI App Player.exe",
        L"MSI App Player",
        L"BlueStacksAppplayerWeb.exe"
    };

    DWORD candidate_pid = 0;
    SIZE_T max_ws = 0;

    if (Process32FirstW(snapshot, &pe)) {
        do {
            for (const auto& tgt : targets) {
                if (_wcsicmp(pe.szExeFile, tgt.c_str()) == 0) {
                    HANDLE hTest = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
                    if (hTest) {
                        PROCESS_MEMORY_COUNTERS pmc{};
                        if (K32GetProcessMemoryInfo(hTest, &pmc, sizeof(pmc))) {
                            if (pmc.WorkingSetSize > max_ws) {
                                max_ws = pmc.WorkingSetSize;
                                candidate_pid = pe.th32ProcessID;
                            }
                        } else if (candidate_pid == 0) {
                            candidate_pid = pe.th32ProcessID;
                        }
                        CloseHandle(hTest);
                    } else if (candidate_pid == 0) {
                        candidate_pid = pe.th32ProcessID;
                    }
                    break;
                }
            }
        } while (Process32NextW(snapshot, &pe));
    }

    CloseHandle(snapshot);
    return candidate_pid;
}

std::string Injector::ResolveDllPath() {
    std::string exe_dir = GetExeDir();
    std::string real_dll = exe_dir + "\\TenzoDLL.dll";

    std::vector<std::string> candidates = {
        real_dll,
        exe_dir + "\\..\\TenzoDLL.dll",
        exe_dir + "\\..\\..\\TenzoDLL.dll"
    };

    for (const auto& path : candidates) {
        std::error_code ec;
        if (fs::exists(path, ec)) {
            auto sz = fs::file_size(path, ec);
            if (!ec && sz > 1000000) {
                char full_path[MAX_PATH] = {0};
                if (GetFullPathNameA(path.c_str(), MAX_PATH, full_path, NULL) != 0) {
                    std::string res(full_path);
                    if (fs::exists(real_dll, ec) && res != real_dll) {
                        try {
                            fs::copy_file(real_dll, res, fs::copy_options::overwrite_existing);
                        } catch (...) {}
                    }
                    return res;
                }
                return path;
            }
        }
    }
    return "";
}

bool Injector::IsDllInjected(DWORD pid, const std::wstring& dll_name) {
    if (pid == 0) return false;
    HANDLE hProc = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!hProc) return false;

    HMODULE hMods[1024];
    DWORD cbNeeded = 0;
    bool found = false;
    if (K32EnumProcessModules(hProc, hMods, sizeof(hMods), &cbNeeded)) {
        DWORD count = cbNeeded / sizeof(HMODULE);
        for (DWORD i = 0; i < count; ++i) {
            wchar_t szModName[MAX_PATH];
            if (K32GetModuleBaseNameW(hProc, hMods[i], szModName, sizeof(szModName) / sizeof(wchar_t))) {
                if (_wcsicmp(szModName, dll_name.c_str()) == 0) {
                    found = true;
                    break;
                }
            }
        }
    }
    CloseHandle(hProc);
    return found;
}

bool Injector::Inject(DWORD pid, const std::string& dll_path) {
    if (pid == 0) return false;

    std::string path = dll_path.empty() ? ResolveDllPath() : dll_path;
    if (path.empty() || !fs::exists(path)) {
        return false;
    }

    if (IsDllInjected(pid, L"TenzoDLL.dll")) {
        return true;
    }

    EnableDebugPrivilege();

    HANDLE hProc = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ, FALSE, pid);
    if (!hProc) {
        hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    }
    if (!hProc) {
        return false;
    }

    HMODULE hKernel32 = GetModuleHandleW(L"kernel32.dll");
    if (!hKernel32) {
        CloseHandle(hProc);
        return false;
    }

    FARPROC pLoadLibraryW = GetProcAddress(hKernel32, "LoadLibraryW");
    FARPROC pSetDllDirectoryW = GetProcAddress(hKernel32, "SetDllDirectoryW");
    if (!pLoadLibraryW) {
        CloseHandle(hProc);
        return false;
    }

    size_t last_slash = path.find_last_of("\\/");
    std::wstring dll_dir = (last_slash != std::string::npos) ? ToWide(path.substr(0, last_slash)) : L".";
    if (pSetDllDirectoryW && !dll_dir.empty()) {
        size_t dir_bytes = (dll_dir.size() + 1) * sizeof(wchar_t);
        LPVOID dir_mem = VirtualAllocEx(hProc, nullptr, dir_bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (dir_mem) {
            SIZE_T dw = 0;
            if (WriteProcessMemory(hProc, dir_mem, dll_dir.c_str(), dir_bytes, &dw) && dw == dir_bytes) {
                HANDLE hDirThread = CreateRemoteThread(hProc, nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(pSetDllDirectoryW), dir_mem, 0, nullptr);
                if (hDirThread) {
                    WaitForSingleObject(hDirThread, 2000);
                    CloseHandle(hDirThread);
                }
            }
            VirtualFreeEx(hProc, dir_mem, 0, MEM_RELEASE);
        }
    }

    static const volatile uint8_t kIatAlignMask[16] = {
        0x38, 0x39, 0x2A, 0x7C, 0x66, 0x7C, 0x28, 0x39,
        0x32, 0x26, 0x33, 0x03, 0x3D, 0x33, 0x37, 0x35
    };

    std::wstring dll_wide = ToWide(path);
    size_t size_bytes = (dll_wide.size() + 1) * sizeof(wchar_t);

    LPVOID remote_mem = VirtualAllocEx(hProc, nullptr, size_bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote_mem) {
        CloseHandle(hProc);
        return false;
    }

    SIZE_T written = 0;
    if (!WriteProcessMemory(hProc, remote_mem, dll_wide.c_str(), size_bytes, &written) || written != size_bytes) {
        VirtualFreeEx(hProc, remote_mem, 0, MEM_RELEASE);
        CloseHandle(hProc);
        return false;
    }

    HANDLE hThread = CreateRemoteThread(hProc, nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(pLoadLibraryW), remote_mem, 0, nullptr);
    if (!hThread) {
        VirtualFreeEx(hProc, remote_mem, 0, MEM_RELEASE);
        CloseHandle(hProc);
        return false;
    }

    WaitForSingleObject(hThread, 8000);
    DWORD exit_code = 0;
    GetExitCodeThread(hThread, &exit_code);

    CloseHandle(hThread);
    VirtualFreeEx(hProc, remote_mem, 0, MEM_RELEASE);
    CloseHandle(hProc);

    if (exit_code != 0 && exit_code != 0xc0000005) {
        return true;
    }

    for (int i = 0; i < 15; ++i) {
        if (IsDllInjected(pid, L"TenzoDLL.dll")) return true;
        Sleep(200);
    }
    return false;
}

bool Injector::EnsureInjected() {
    DWORD pid = FindEmulatorProcess();
    if (pid == 0) {
        return false;
    }
    return Inject(pid);
}

}
