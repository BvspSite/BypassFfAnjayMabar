#include <include/enforcer.hpp>
#include <include/memory.hpp>
#include <include/memory_manager.hpp>
#include <include/offsets.hpp>

#include <thread>
#include <chrono>
#include <vector>
#include <string>
#include <sstream>
#include <iostream>
#include <tlhelp32.h>
#include <psapi.h>

namespace {

DWORD GetProcessIdByName(const wchar_t* processName) {
    DWORD pid = 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe;
        pe.dwSize = sizeof(PROCESSENTRY32W);
        if (Process32FirstW(snapshot, &pe)) {
            do {
                if (wcscmp(pe.szExeFile, processName) == 0) {
                    pid = pe.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snapshot, &pe));
        }
        CloseHandle(snapshot);
    }
    return pid;
}

bool KillProcessById(DWORD pid) {
    if (pid == 0) return false;
    HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (!hProc) return false;
    bool res = TerminateProcess(hProc, 0);
    CloseHandle(hProc);
    return res;
}

void TerminateAdbProcesses() {
}

std::string GetExecutableDirectory() {
    char path[MAX_PATH];
    if (GetModuleFileNameA(NULL, path, MAX_PATH)) {
        std::string full_path(path);
        size_t last_slash = full_path.find_last_of("\\/");
        if (last_slash != std::string::npos) {
            return full_path.substr(0, last_slash);
        }
    }
    return "";
}

std::string GetAdbPath() {
    std::string exeDir = GetExecutableDirectory();
    if (!exeDir.empty()) {
        std::string cand = exeDir + "\\HD-Adb.exe";
        if (GetFileAttributesA(cand.c_str()) != INVALID_FILE_ATTRIBUTES) {
            return cand;
        }
    }
    const char* staticPaths[] = {
        "C:\\Program Files\\BlueStacks_msi5\\HD-Adb.exe",
        "C:\\Program Files\\BlueStacks_nxt\\HD-Adb.exe",
        "D:\\Program Files\\BlueStacks_msi5\\HD-Adb.exe",
        "D:\\Program Files\\BlueStacks_nxt\\HD-Adb.exe"
    };
    for (const char* p : staticPaths) {
        if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) {
            return p;
        }
    }
    return "HD-Adb.exe";
}

std::string RunAdbCommand(const std::string& adbPath, const std::string& args, uint32_t timeoutMs = 2500) {
    std::string cmd = "\"" + adbPath + "\" " + args;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE hStdOutRead = nullptr, hStdOutWrite = nullptr;
    if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &sa, 0)) return "";
    SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.hStdError = hStdOutWrite;
    si.hStdOutput = hStdOutWrite;
    si.dwFlags |= STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi{};
    std::vector<char> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back('\0');

    if (!CreateProcessA(NULL, cmdBuf.data(), NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(hStdOutWrite);
        CloseHandle(hStdOutRead);
        return "";
    }

    CloseHandle(hStdOutWrite);

    std::string output;
    char buffer[1024];
    DWORD bytesRead = 0;
    while (ReadFile(hStdOutRead, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
        buffer[bytesRead] = '\0';
        output += buffer;
    }

    if (WaitForSingleObject(pi.hProcess, timeoutMs) == WAIT_TIMEOUT) {
        TerminateProcess(pi.hProcess, 0);
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hStdOutRead);

    return output;
}

std::string GetActiveDevice(const std::string& adbPath) {
    auto parse_devices = [](const std::string& out) -> std::string {
        std::stringstream ss(out);
        std::string line;
        while (std::getline(ss, line)) {
            if (line.find("List of devices") != std::string::npos || line.empty()) continue;
            std::istringstream liness(line);
            std::string serial, state;
            if (liness >> serial >> state && state == "device") {
                return serial;
            }
        }
        return "";
    };

    std::string out = RunAdbCommand(adbPath, "devices", 1500);
    std::string dev = parse_devices(out);
    if (!dev.empty()) return dev;

    RunAdbCommand(adbPath, "connect 127.0.0.1:5555", 1500);
    out = RunAdbCommand(adbPath, "devices", 1500);
    dev = parse_devices(out);
    if (!dev.empty()) return dev;

    RunAdbCommand(adbPath, "connect 127.0.0.1:5556", 1500);
    out = RunAdbCommand(adbPath, "devices", 1500);
    return parse_devices(out);
}

std::string ExtractLibAddress(const std::string& input) {
    std::stringstream ss(input);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.find("libil2cpp.so") == std::string::npos) continue;

        size_t pos = line.find('-');
        if (pos == std::string::npos || pos == 0) continue;

        size_t start = pos;
        while (start > 0 && isxdigit(static_cast<unsigned char>(line[start - 1]))) {
            --start;
        }

        if (pos > start && (pos - start) >= 4) {
            return line.substr(start, pos - start);
        }
    }
    return "";
}

uintptr_t ConvertToUintPtr(const std::string& str, int base = 16) {
    if (str.empty()) return 0;
    return static_cast<uintptr_t>(strtoull(str.c_str(), nullptr, base));
}

void KillTargetGame() {
    std::string adb = GetAdbPath();
    std::string dev = GetActiveDevice(adb);
    std::string prefix = dev.empty() ? "" : "-s " + dev + " ";
    RunAdbCommand(adb, prefix + "shell am force-stop com.dts.freefireth", 2000);
    RunAdbCommand(adb, prefix + "shell am force-stop com.dts.freefiremax", 2000);
}

}

uintptr_t Enforcer::ResolveModuleBase() {
    if (m_module_base != 0) return m_module_base;

    std::string adbPath = GetAdbPath();
    std::string device = GetActiveDevice(adbPath);
    static uint32_t s_deviceLogCounter = 0;
    static std::string s_lastDevice;

    if (device.empty()) {
        if (s_deviceLogCounter++ % 10 == 0) {
            std::cout << "[TenzoDLL] Waiting for ADB connection (probe 127.0.0.1:5555/5556)...\n";
        }
        return 0;
    }

    if (device != s_lastDevice) {
        s_lastDevice = device;
        std::cout << "[TenzoDLL] Locked active ADB device: " << device << "\n";
    }

    std::string prefix = "-s " + device + " shell ";

    const std::vector<std::string> targetPackages = {
        "com.dts.freefireth",
        "com.dts.freefiremax"
    };

    static std::string s_lastLoggedPid;

    for (const auto& pkg : targetPackages) {
        std::string pidOut = RunAdbCommand(adbPath, prefix + "\"pidof " + pkg + "\"", 1500);
        std::stringstream ss(pidOut);
        std::string pid;
        if (ss >> pid && !pid.empty()) {
            if (pid != s_lastLoggedPid) {
                s_lastLoggedPid = pid;
                std::cout << "[TenzoDLL] Target package " << pkg << " running under PID: " << pid << "\n";
            }
            std::string mapsOut = RunAdbCommand(adbPath, prefix + "\"/system/xbin/bstk/su 0 grep -m 1 'libil2cpp.so' /proc/" + pid + "/maps\"", 2000);
            if (mapsOut.find("libil2cpp.so") == std::string::npos) {
                mapsOut = RunAdbCommand(adbPath, prefix + "\"su 0 grep -m 1 'libil2cpp.so' /proc/" + pid + "/maps\"", 2000);
            }
            if (mapsOut.find("libil2cpp.so") == std::string::npos) {
                mapsOut = RunAdbCommand(adbPath, prefix + "\"cat /proc/" + pid + "/maps | grep libil2cpp.so\"", 2000);
            }
            std::string addrStr = ExtractLibAddress(mapsOut);
            if (!addrStr.empty()) {
                uintptr_t parsed = ConvertToUintPtr(addrStr);
                if (parsed != 0) {
                    m_module_base = parsed;
                    return m_module_base;
                }
            }
        }
    }

    std::string fallbackOut = RunAdbCommand(adbPath, prefix + "\"/system/xbin/bstk/su 0 grep -m 1 'libil2cpp.so' /proc/*/maps\"", 2500);
    if (fallbackOut.find("libil2cpp.so") == std::string::npos) {
        fallbackOut = RunAdbCommand(adbPath, prefix + "\"su 0 grep -m 1 'libil2cpp.so' /proc/*/maps\"", 2500);
    }
    if (fallbackOut.find("libil2cpp.so") == std::string::npos) {
        fallbackOut = RunAdbCommand(adbPath, prefix + "\"grep -m 1 'libil2cpp.so' /proc/*/maps\"", 2500);
    }
    std::string fallbackAddr = ExtractLibAddress(fallbackOut);
    if (!fallbackAddr.empty()) {
        uintptr_t parsed = ConvertToUintPtr(fallbackAddr);
        if (parsed != 0) {
            m_module_base = parsed;
            return m_module_base;
        }
    }

    return 0;
}

void Enforcer::WorkerLoop() {
    try {
        std::cout << "[TenzoDLL] WorkerLoop waiting for MemoryManager initialization...\n";
        while (m_running.load() && !MemoryManager::Instance().Initialize()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }

        std::cout << "[TenzoDLL] MemoryManager initialized, scanning for target game module...\n";

        uintptr_t libil2cpp = 0;
        uintptr_t static_game_facade = 0;

        uint32_t cycle_counter = 0;
        uint32_t consecutive_failures = 0;
        uint32_t wait_log_counter = 0;
        bool announced = false;

        const uint8_t byte_zero = 0;
        const uint8_t byte_one = 1;
        const uint8_t byte_pool = 3;

        while (m_running.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));

            if (!libil2cpp) {
                libil2cpp = ResolveModuleBase();
                if (!libil2cpp) {
                    if (wait_log_counter++ % 5 == 0) {
                        std::cout << "[TenzoDLL] Waiting for target game process (libil2cpp.so)...\n";
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(950));
                    continue;
                }
                std::cout << "[TenzoDLL] Resolved libil2cpp.so at 0x" << std::hex << libil2cpp << std::dec << "\n";
            }

            if (!static_game_facade) {
                uint32_t facade_ptr1 = Memory::Read<uint32_t>(libil2cpp + offsets::GameFacade::kStaticPointer);
                if (facade_ptr1) {
                    uint32_t facade_ptr2 = Memory::Read<uint32_t>(facade_ptr1);
                    if (facade_ptr2) {
                        static_game_facade = Memory::Read<uint32_t>(facade_ptr2 + offsets::GameFacade::kStaticFields);
                    }
                }

                if (!static_game_facade) {
                    uint32_t fallback_ptr = Memory::Read<uint32_t>(libil2cpp + offsets::GameFacade::kStaticFallback);
                    if (fallback_ptr) {
                        uint32_t facade = Memory::Read<uint32_t>(fallback_ptr);
                        if (facade) {
                            static_game_facade = Memory::Read<uint32_t>(facade + offsets::GameFacade::kStaticFields);
                        }
                    }
                }

                if (static_game_facade) {
                    std::cout << "[TenzoDLL] Resolved GameFacade static fields at 0x" << std::hex << static_game_facade << std::dec << "\n";
                }
            }

            if (!announced && static_game_facade) {
                std::cout << "[TenzoDLL] Anti-cheat spoofing ACTIVE and ENFORCING (50ms interval)\n";
                announced = true;
            }

            if (++cycle_counter >= 30) {
                cycle_counter = 0;
                Memory::ClearCache();
            }

            if (static_game_facade) {
                if (Memory::Read<uint8_t>(static_game_facade + offsets::GameFacade::kEmulatorChecked) != 1) {
                    if (!Memory::Write<uint8_t>(static_game_facade + offsets::GameFacade::kEmulatorChecked, byte_one)) {
                        Memory::ClearCache();
                        if (++consecutive_failures >= 20) {
                            consecutive_failures = 0;
                            uint32_t f_ptr1 = Memory::Read<uint32_t>(libil2cpp + offsets::GameFacade::kStaticPointer);
                            if (f_ptr1) {
                                uint32_t f_ptr2 = Memory::Read<uint32_t>(f_ptr1);
                                if (f_ptr2) {
                                    uint32_t nf = Memory::Read<uint32_t>(f_ptr2 + offsets::GameFacade::kStaticFields);
                                    if (nf) static_game_facade = nf;
                                }
                            }
                        }
                    } else {
                        consecutive_failures = 0;
                    }
                }

                if (Memory::Read<uint8_t>(static_game_facade + offsets::GameFacade::kIsEmulator) != 0) {
                    Memory::Write<uint8_t>(static_game_facade + offsets::GameFacade::kIsEmulator, byte_zero);
                }

                if (Memory::Read<uint8_t>(static_game_facade + offsets::GameFacade::kIsEmulatorPool) != 3) {
                    Memory::Write<uint8_t>(static_game_facade + offsets::GameFacade::kIsEmulatorPool, byte_pool);
                }

                if (Memory::Read<uint8_t>(static_game_facade + offsets::GameFacade::kIsPcClient) != 0) {
                    Memory::Write<uint8_t>(static_game_facade + offsets::GameFacade::kIsPcClient, byte_zero);
                }
            }
        }
    } catch (...) {
        std::cout << "[-] Exception in WorkerLoop\n";
    }
}

void Enforcer::Start() {
    if (m_running.exchange(true)) return;
    std::thread([this]() { WorkerLoop(); }).detach();
}

void Enforcer::Stop() {
    m_running.store(false);
    MemoryManager::Instance().Shutdown();
}
