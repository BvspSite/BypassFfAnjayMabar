#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <atomic>
#include <string>
#include <memory>
#include <thread>
#include "tenzobypass/proxy/interceptor.hpp"
#include "tenzobypass/emu/installer.hpp"

using namespace tenzobypass;

typedef void (*ConsoleLogCallback)(const char* message);

static std::atomic<bool> g_dll_running{false};
static std::unique_ptr<ProxyInterceptor> g_dll_interceptor;
static ConsoleLogCallback g_log_cb = nullptr;

static void forward_log(const std::string& msg) {
    if (g_log_cb) {
        g_log_cb(msg.c_str());
    }
}

extern "C" {

__declspec(dllexport) void SetConsoleLogger(ConsoleLogCallback cb) {
    g_log_cb = cb;
}

__declspec(dllexport) bool StartBypassEngine(const char* bind_ip, int port) {
    if (g_dll_running.load()) {
        return true;
    }

    forward_log("[HybridDLL] Initializing socket layer and certificates...");

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        forward_log("[HybridDLL] Error: WSAStartup failed.");
        return false;
    }

    std::string ip = (bind_ip && strlen(bind_ip) > 0) ? bind_ip : "127.0.0.1";
    int listen_port = (port > 0) ? port : 8080;

    g_dll_interceptor = std::make_unique<ProxyInterceptor>();
    if (!g_dll_interceptor->start(ip, listen_port)) {
        forward_log("[HybridDLL] Error: Failed to start proxy server.");
        WSACleanup();
        return false;
    }

    g_dll_running.store(true);
    forward_log("[HybridDLL] Engine started and intercepting active streams.");
    return true;
}

__declspec(dllexport) void StopBypassEngine() {
    if (!g_dll_running.load()) {
        return;
    }

    forward_log("[HybridDLL] Terminating engine and restoring proxy...");
    if (g_dll_interceptor) {
        g_dll_interceptor->stop();
        g_dll_interceptor.reset();
    }

    EmuCertInstaller::disable_app_proxy("com.dts.freefireth");
    WSACleanup();
    g_dll_running.store(false);
    forward_log("[HybridDLL] Engine stopped.");
}

__declspec(dllexport) bool IsBypassActive() {
    return g_dll_running.load();
}

}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        break;
    case DLL_PROCESS_DETACH:
        StopBypassEngine();
        break;
    }
    return TRUE;
}
