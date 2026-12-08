#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <vector>

namespace tenzobypass {

class EmuCertInstaller {
public:
    static bool is_certificate_installed(const std::string& cert_hash);
    static bool install_certificate(const std::string& cert_path, const std::string& cert_hash);
    static bool ensure_certificate(const std::string& cert_path, const std::string& cert_hash);
    static int get_package_uid(const std::string& adb_path, const std::string& target, const std::string& package_name);
    static bool enable_app_proxy(const std::string& package_name, int port = 2010);
    static bool disable_app_proxy(const std::string& package_name);
    static bool launch_app(const std::string& package_name);
    static bool connect_proxy(int port = 2010);
    static bool disconnect_proxy();
    static std::vector<std::string> get_active_devices();
    static std::string find_adb();
    static std::vector<int> detect_adb_ports();
    static bool run_adb_command(const std::string& adb_path, const std::string& target, const std::string& args, std::string* output = nullptr);
    static void start_auto_installer_thread(const std::string& cert_path, const std::string& cert_hash);
};

}
