#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#include <iostream>
#include <string>
#include <vector>
#include <csignal>
#include <thread>
#include <chrono>
#include <openssl/applink.c>
#include "tenzobypass/config/config.hpp"
#include "tenzobypass/ui/logger.hpp"
#include "tenzobypass/proxy/interceptor.hpp"
#include "tenzobypass/emu/installer.hpp"
#include "tenzobypass/emu/injector.hpp"
#include "tenzobypass/auth/auth.hpp"

using namespace tenzobypass;

static std::atomic<bool> g_shutdown{false};
static ProxyInterceptor* g_proxy = nullptr;

static BOOL WINAPI console_ctrl_handler(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_CLOSE_EVENT) {
        g_shutdown = true;
        if (g_proxy) g_proxy->stop();
        EmuCertInstaller::disable_app_proxy("com.dts.freefireth");
        return TRUE;
    }
    return FALSE;
}

static bool IsRunAsAdmin() {
    BOOL isAdmin = FALSE;
    PSID adminGroup = NULL;
    SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;
    if (AllocateAndInitializeSid(&ntAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &adminGroup)) {
        CheckTokenMembership(NULL, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }
    return isAdmin == TRUE;
}

static void ElevateToAdmin() {
    char szPath[MAX_PATH];
    if (GetModuleFileNameA(NULL, szPath, ARRAYSIZE(szPath))) {
        SHELLEXECUTEINFOA sei = { sizeof(sei) };
        sei.lpVerb = "runas";
        sei.lpFile = szPath;
        sei.hwnd = NULL;
        sei.nShow = SW_NORMAL;
        if (ShellExecuteExA(&sei)) {
            ExitProcess(0);
        }
    }
}

int main(int argc, char* argv[]) {
    if (!IsRunAsAdmin()) {
        ElevateToAdmin();
        return 0;
    }

    SetConsoleCtrlHandler(console_ctrl_handler, TRUE);
    Logger::init();

    if (!AuthManager::PromptAndLogin()) {
        return 1;
    }

    CertificateManager::instance().initialize();

    std::string cert_hash = CertificateManager::instance().get_android_cert_hash();
    if (!EmuCertInstaller::is_certificate_installed(cert_hash)) {
        EmuCertInstaller::install_certificate("", cert_hash);
    } else {
        Logger::success("CA certificate already installed on emulator.");
    }

    ProxyInterceptor interceptor;
    g_proxy = &interceptor;

    if (!interceptor.start(Config::LISTEN_HOST, Config::LISTEN_PORT, Config::EXTRA_PROXY_PORTS)) {
        Logger::error("Failed to start local proxy listener on port " + std::to_string(Config::LISTEN_PORT));
    }

    EmuCertInstaller::enable_app_proxy("com.dts.freefireth", Config::LISTEN_PORT);

    Logger::info("launching game...");
    EmuCertInstaller::launch_app("com.dts.freefireth");

    Logger::info("waitting for lobby");

    bool login_registered = false;
    auto login_time = std::chrono::steady_clock::now();

    while (!g_shutdown) {
        if (ProxyInterceptor::login_seen.load()) {
            if (!login_registered) {
                login_registered = true;
                login_time = std::chrono::steady_clock::now();
            } else {
                auto login_elapsed = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - login_time).count();
                if (ProxyInterceptor::splash_seen.load() && login_elapsed >= 2) {
                    break;
                }
                if (login_elapsed >= 5) {
                    break;
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    EmuCertInstaller::disable_app_proxy("com.dts.freefireth");

    DWORD emu_pid = 0;
    for (int i = 0; i < 40 && emu_pid == 0 && !g_shutdown; ++i) {
        emu_pid = Injector::FindEmulatorProcess();
        if (emu_pid == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
        }
    }

    if (emu_pid != 0) {
        if (Injector::Inject(emu_pid)) {
            Logger::success("anticheat activated");
        } else {
            Logger::error("Bypass error.");
        }
    } else {
        Logger::error("Bypass error.");
    }

    while (!g_shutdown) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    EmuCertInstaller::disable_app_proxy("com.dts.freefireth");
    interceptor.stop();
    return 0;
}
