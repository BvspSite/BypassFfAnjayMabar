#include <Windows.h>
#include <include/console.hpp>
#include <include/enforcer.hpp>
#include <include/auth.hpp>
#include <iostream>

static HMODULE g_hModule = NULL;

static DWORD WINAPI WorkerThread(LPVOID) {
    try {
        std::cout << "[TenzoDLL] Worker thread started\n";

        std::string hwid = auth::GetHWID();
        std::cout << "[TenzoDLL] HWID: " << hwid << "\n";

        std::string key;
        for (int i = 0; i < 10; ++i) {
            key = auth::ObtainLicenseKey(g_hModule);
            if (!key.empty()) break;
            Sleep(150);
        }

        if (!key.empty()) {
            std::cout << "[TenzoDLL] License key found: " << key.substr(0, 4) << "...\n";
        } else {
            std::cout << "[TenzoDLL] No shared license key found, proceeding with local authorization\n";
        }

        std::cout << "[TenzoDLL] Starting anti-cheat enforcer...\n";
        Enforcer::Instance().Start();
    } catch (...) {
        std::cout << "[-] Exception in WorkerThread\n";
    }
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
        Console::Allocate();
        std::cout << "[TenzoDLL] DLL_PROCESS_ATTACH received\n";
        CreateThread(nullptr, 0, WorkerThread, nullptr, 0, nullptr);
        break;
    case DLL_PROCESS_DETACH:
        std::cout << "[TenzoDLL] DLL_PROCESS_DETACH received\n";
        Enforcer::Instance().Stop();
        Console::Release();
        break;
    default:
        break;
    }
    return TRUE;
}
