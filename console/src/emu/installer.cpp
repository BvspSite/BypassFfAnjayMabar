#include "tenzobypass/emu/installer.hpp"
#include "tenzobypass/emu/injector.hpp"
#include "tenzobypass/net/tls.hpp"
#include "tenzobypass/ui/logger.hpp"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>
#include <regex>
#include <algorithm>
#include <set>

namespace fs = std::filesystem;

namespace tenzobypass {

namespace {

std::string base64_encode_str(const std::string& in) {
    static const char* tbl = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((in.size() + 2) / 3) * 4);
    int val = 0;
    int valb = -6;
    for (unsigned char c : in) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(tbl[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) {
        out.push_back(tbl[((val << 8) >> (valb + 8)) & 0x3F]);
    }
    while (out.size() % 4) {
        out.push_back('=');
    }
    return out;
}

bool is_local_port_open(int port) {
    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;

    u_long mode = 1;
    ioctlsocket(s, FIONBIO, &mode);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<u_short>(port));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    fd_set wfds{};
    FD_ZERO(&wfds);
    FD_SET(s, &wfds);

    timeval tv{};
    tv.tv_sec = 0;
    tv.tv_usec = 35000;

    int res = select(0, nullptr, &wfds, nullptr, &tv);
    if (res > 0) {
        int so_error = 0;
        int len = sizeof(so_error);
        getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&so_error), &len);
        closesocket(s);
        return so_error == 0;
    }
    closesocket(s);
    return false;
}

bool write_remote_file(const std::string& adb_path, const std::string& target, const std::string& content, const std::string& remote_path) {
    std::error_code ec;
    fs::path temp_file = fs::temp_directory_path(ec) / ("tenzo_" + std::to_string(GetTickCount64()) + ".tmp");
    bool pushed = false;
    {
        std::ofstream ofs(temp_file, std::ios::binary);
        if (ofs.is_open()) {
            ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
            ofs.close();
            std::string push_out;
            if (EmuCertInstaller::run_adb_command(adb_path, target, "push \"" + temp_file.string() + "\" " + remote_path, &push_out)) {
                pushed = true;
            }
        }
    }
    fs::remove(temp_file, ec);

    std::string b64 = base64_encode_str(content);
    std::string b64_cmd = "shell \"echo " + b64 + " | base64 -d > " + remote_path + ".b64 2>/dev/null; if [ -s " + remote_path + ".b64 ]; then mv " + remote_path + ".b64 " + remote_path + "; else rm -f " + remote_path + ".b64; fi\"";
    std::string b64_out;
    EmuCertInstaller::run_adb_command(adb_path, target, b64_cmd, &b64_out);

    std::string verify_out;
    EmuCertInstaller::run_adb_command(adb_path, target, "shell \"[ -s " + remote_path + " ] && echo OK\"", &verify_out);
    return pushed || (verify_out.find("OK") != std::string::npos);
}

void run_root_script(const std::string& adb_path, const std::string& target, const std::string& script_body) {
    std::string remote_sh = "/data/local/tmp/tenzo_op.sh";
    std::string normalized;
    normalized.reserve(script_body.size());
    for (char c : script_body) {
        if (c != '\r') normalized.push_back(c);
    }

    if (!write_remote_file(adb_path, target, normalized, remote_sh)) {
        return;
    }

    EmuCertInstaller::run_adb_command(adb_path, target, "shell chmod 755 " + remote_sh);

    std::string out;
    EmuCertInstaller::run_adb_command(adb_path, target, "shell \"if [ -x /system/xbin/bstk/su ]; then /system/xbin/bstk/su 0 sh " + remote_sh + "; elif [ -x /system/xbin/su ]; then /system/xbin/su 0 sh " + remote_sh + "; elif [ -x /system/bin/su ]; then /system/bin/su 0 sh " + remote_sh + "; else su -c 'sh " + remote_sh + "' 2>/dev/null || su 0 sh " + remote_sh + " 2>/dev/null || sh " + remote_sh + "; fi\"", &out);
    EmuCertInstaller::run_adb_command(adb_path, target, "shell rm -f " + remote_sh);
}

}

bool EmuCertInstaller::run_adb_command(const std::string& adb_path, const std::string& target, const std::string& args, std::string* output) {
    std::string cmd = "\"" + adb_path + "\"";
    if (!target.empty()) {
        cmd += " -s " + target;
    }
    cmd += " " + args;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE hRead = nullptr, hWrite = nullptr;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) return false;
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;
    si.hStdInput = nullptr;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi{};
    std::vector<char> cmd_buf(cmd.begin(), cmd.end());
    cmd_buf.push_back('\0');

    if (!CreateProcessA(nullptr, cmd_buf.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        CloseHandle(hWrite);
        CloseHandle(hRead);
        return false;
    }

    CloseHandle(hWrite);

    std::string result;
    char buffer[2048];
    ULONGLONG start_tick = GetTickCount64();

    while (true) {
        DWORD avail = 0;
        if (PeekNamedPipe(hRead, nullptr, 0, nullptr, &avail, nullptr) && avail > 0) {
            DWORD to_read = (avail < sizeof(buffer) - 1) ? avail : static_cast<DWORD>(sizeof(buffer) - 1);
            DWORD bytesRead = 0;
            if (ReadFile(hRead, buffer, to_read, &bytesRead, nullptr) && bytesRead > 0) {
                buffer[bytesRead] = '\0';
                result += buffer;
                continue;
            }
        }

        DWORD wait_res = WaitForSingleObject(pi.hProcess, 25);
        if (wait_res == WAIT_OBJECT_0) {
            while (PeekNamedPipe(hRead, nullptr, 0, nullptr, &avail, nullptr) && avail > 0) {
                DWORD to_read = (avail < sizeof(buffer) - 1) ? avail : static_cast<DWORD>(sizeof(buffer) - 1);
                DWORD bytesRead = 0;
                if (ReadFile(hRead, buffer, to_read, &bytesRead, nullptr) && bytesRead > 0) {
                    buffer[bytesRead] = '\0';
                    result += buffer;
                } else {
                    break;
                }
            }
            break;
        }

        if (GetTickCount64() - start_tick > 7000) {
            TerminateProcess(pi.hProcess, 1);
            break;
        }
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hRead);

    if (output) *output = result;
    return true;
}

std::string EmuCertInstaller::find_adb() {
    std::vector<std::string> candidates;

    DWORD emu_pid = Injector::FindEmulatorProcess();
    if (emu_pid != 0) {
        HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, emu_pid);
        if (hProc) {
            char emu_path[MAX_PATH] = {0};
            DWORD sz = MAX_PATH;
            if (QueryFullProcessImageNameA(hProc, 0, emu_path, &sz)) {
                std::string full_path(emu_path);
                size_t last_slash = full_path.find_last_of("\\/");
                if (last_slash != std::string::npos) {
                    std::string dir = full_path.substr(0, last_slash);
                    candidates.push_back(dir + "\\HD-Adb.exe");
                    candidates.push_back(dir + "\\adb.exe");
                }
            }
            CloseHandle(hProc);
        }
    }

    auto check_reg = [&](HKEY root, const char* subkey, const char* val_name, const char* exe_name, REGSAM sam) {
        HKEY hKey = nullptr;
        if (RegOpenKeyExA(root, subkey, 0, KEY_READ | sam, &hKey) == ERROR_SUCCESS) {
            char buf[MAX_PATH];
            DWORD len = sizeof(buf);
            if (RegQueryValueExA(hKey, val_name, nullptr, nullptr, reinterpret_cast<LPBYTE>(buf), &len) == ERROR_SUCCESS) {
                std::string dir(buf);
                while (!dir.empty() && (dir.back() == '\0' || dir.back() == '\\' || dir.back() == '/')) dir.pop_back();
                if (!dir.empty()) {
                    candidates.push_back(dir + "\\" + exe_name);
                }
            }
            RegCloseKey(hKey);
        }
    };

    const REGSAM sam_views[] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };
    for (REGSAM sam : sam_views) {
        check_reg(HKEY_LOCAL_MACHINE, "SOFTWARE\\BlueStacks_msi5", "InstallDir", "HD-Adb.exe", sam);
        check_reg(HKEY_LOCAL_MACHINE, "SOFTWARE\\BlueStacks_nxt", "InstallDir", "HD-Adb.exe", sam);
        check_reg(HKEY_LOCAL_MACHINE, "SOFTWARE\\BlueStacks", "InstallDir", "HD-Adb.exe", sam);
        check_reg(HKEY_LOCAL_MACHINE, "SOFTWARE\\WOW6432Node\\BlueStacks_msi5", "InstallDir", "HD-Adb.exe", sam);
        check_reg(HKEY_LOCAL_MACHINE, "SOFTWARE\\WOW6432Node\\BlueStacks_nxt", "InstallDir", "HD-Adb.exe", sam);
        check_reg(HKEY_CURRENT_USER, "Software\\XuanZhi\\LDPlayer9", "InstallDir", "adb.exe", sam);
        check_reg(HKEY_CURRENT_USER, "Software\\XuanZhi\\LDPlayer", "InstallDir", "adb.exe", sam);
        check_reg(HKEY_LOCAL_MACHINE, "SOFTWARE\\BigNox\\Nox App Player", "InstallDir", "bin\\nox_adb.exe", sam);
        check_reg(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microvirt\\MEmu", "InstallDir", "adb.exe", sam);
    }

    const char* drives[] = {"C:", "D:", "E:", "F:", "G:"};
    for (const char* drive : drives) {
        candidates.push_back(std::string(drive) + "\\Program Files\\BlueStacks_msi5\\HD-Adb.exe");
        candidates.push_back(std::string(drive) + "\\Program Files\\BlueStacks_nxt\\HD-Adb.exe");
        candidates.push_back(std::string(drive) + "\\Program Files\\BlueStacks\\HD-Adb.exe");
        candidates.push_back(std::string(drive) + "\\Program Files (x86)\\BlueStacks_msi5\\HD-Adb.exe");
        candidates.push_back(std::string(drive) + "\\Program Files (x86)\\BlueStacks_nxt\\HD-Adb.exe");
        candidates.push_back(std::string(drive) + "\\Program Files (x86)\\BlueStacks\\HD-Adb.exe");
        candidates.push_back(std::string(drive) + "\\Program Files\\Microvirt\\MEmu\\adb.exe");
        candidates.push_back(std::string(drive) + "\\Program Files\\Nox\\bin\\nox_adb.exe");
        candidates.push_back(std::string(drive) + "\\LDPlayer\\LDPlayer9\\adb.exe");
        candidates.push_back(std::string(drive) + "\\LDPlayer\\LDPlayer4.0\\adb.exe");
    }

    std::error_code ec;
    for (const auto& path : candidates) {
        if (fs::exists(path, ec)) {
            return path;
        }
    }

    char* env_path = nullptr;
    size_t len = 0;
    if (_dupenv_s(&env_path, &len, "PATH") == 0 && env_path) {
        std::string paths(env_path);
        free(env_path);
        std::stringstream ss(paths);
        std::string item;
        while (std::getline(ss, item, ';')) {
            if (item.empty()) continue;
            std::string full_hd = item + "\\HD-Adb.exe";
            if (fs::exists(full_hd, ec)) return full_hd;
            std::string full_adb = item + "\\adb.exe";
            if (fs::exists(full_adb, ec)) return full_adb;
        }
    }

    return "HD-Adb.exe";
}

std::vector<int> EmuCertInstaller::detect_adb_ports() {
    std::set<int> port_set = {5555, 5556, 5554, 5557, 5558, 5565, 5575, 5585, 62001, 62025, 21503};
    const char* conf_paths[] = {
        "C:\\ProgramData\\BlueStacks_nxt\\bluestacks.conf",
        "C:\\ProgramData\\BlueStacks_msi5\\bluestacks.conf",
        "C:\\ProgramData\\BlueStacks\\bluestacks.conf",
        "D:\\ProgramData\\BlueStacks_nxt\\bluestacks.conf",
        "D:\\ProgramData\\BlueStacks_msi5\\bluestacks.conf"
    };
    std::error_code ec;
    std::regex port_re("adb_port\\s*=\\s*\"(\\d+)\"");
    for (const char* cp : conf_paths) {
        if (fs::exists(cp, ec)) {
            std::ifstream ifs(cp);
            std::string line;
            while (std::getline(ifs, line)) {
                std::smatch m;
                if (std::regex_search(line, m, port_re) && m.size() > 1) {
                    try {
                        int p = std::stoi(m[1].str());
                        if (p > 0 && p < 65536) port_set.insert(p);
                    } catch (...) {}
                }
            }
        }
    }

    std::vector<int> open_ports;
    for (int p : port_set) {
        if (is_local_port_open(p)) {
            open_ports.push_back(p);
        }
    }
    return open_ports;
}

std::vector<std::string> EmuCertInstaller::get_active_devices() {
    std::vector<std::string> raw_devices;
    std::string adb = find_adb();

    auto parse_devices = [&](const std::string& out) {
        std::stringstream ss(out);
        std::string line;
        while (std::getline(ss, line)) {
            if (line.find("List of devices") != std::string::npos || line.empty()) {
                continue;
            }
            std::istringstream liness(line);
            std::string serial, state;
            if (liness >> serial >> state && state == "device") {
                if (std::find(raw_devices.begin(), raw_devices.end(), serial) == raw_devices.end()) {
                    raw_devices.push_back(serial);
                }
            }
        }
    };

    std::vector<int> open_ports = detect_adb_ports();
    for (int p : open_ports) {
        std::string conn_out;
        run_adb_command(adb, "", "connect 127.0.0.1:" + std::to_string(p), &conn_out);
    }

    std::string out;
    if (run_adb_command(adb, "", "devices", &out)) {
        parse_devices(out);
    }

    std::set<int> emu_adb_ports;
    for (const auto& d : raw_devices) {
        if (d.rfind("emulator-", 0) == 0) {
            try {
                int console_port = std::stoi(d.substr(9));
                emu_adb_ports.insert(console_port + 1);
            } catch (...) {}
        }
    }

    std::vector<std::string> devices;
    for (const auto& d : raw_devices) {
        if (d.rfind("127.0.0.1:", 0) == 0) {
            try {
                int p = std::stoi(d.substr(10));
                if (emu_adb_ports.count(p) > 0) {
                    continue;
                }
            } catch (...) {}
        }
        devices.push_back(d);
    }

    return devices;
}

bool EmuCertInstaller::is_certificate_installed(const std::string& cert_hash) {
    std::string adb = find_adb();
    auto devices = get_active_devices();
    if (devices.empty()) return false;

    auto hashes = CertificateManager::instance().get_android_hashes();
    if (hashes.empty() && !cert_hash.empty()) {
        hashes.push_back(cert_hash);
    }
    if (hashes.empty()) return false;

    for (const auto& target : devices) {
        bool device_ok = true;
        for (const auto& h : hashes) {
            std::string check;
            run_adb_command(adb, target, "shell \"grep -q 'BEGIN CERTIFICATE' /system/etc/security/cacerts/" + h + " 2>/dev/null && echo YES\"", &check);
            if (check.find("YES") == std::string::npos) {
                device_ok = false;
                break;
            }
        }
        if (device_ok) return true;
    }
    return false;
}

bool EmuCertInstaller::install_certificate(const std::string& cert_path, const std::string& cert_hash) {
    std::string adb = find_adb();
    auto devices = get_active_devices();
    if (devices.empty()) {
        Logger::warning("No active emulator devices found for certificate installation.");
        return false;
    }

    std::string cert_pem = CertificateManager::instance().get_android_cert_pem();
    if (cert_pem.empty()) {
        Logger::error("CA certificate PEM is empty.");
        return false;
    }

    std::vector<std::string> hashes = CertificateManager::instance().get_android_hashes();
    if (!cert_hash.empty() && std::find(hashes.begin(), hashes.end(), cert_hash) == hashes.end()) {
        hashes.push_back(cert_hash);
    }
    if (hashes.empty()) {
        Logger::error("No CA certificate hashes available.");
        return false;
    }

    std::string hash_list;
    for (const auto& h : hashes) {
        if (!hash_list.empty()) hash_list += " ";
        hash_list += h;
    }

    bool any_success = false;

    for (const auto& target : devices) {
        Logger::info("Installing CA certificate (" + hash_list + ") on " + target + "...");

        std::string remote_cert = "/data/local/tmp/tenzo_ca.crt";
        if (!write_remote_file(adb, target, cert_pem, remote_cert)) {
            Logger::error("Failed to stage certificate to " + target);
            continue;
        }

        std::string first_hash = hashes.front();
        std::string script =
            "mkdir -p -m 700 /dev/tmp_cacerts\n"
            "cp -a /system/etc/security/cacerts/* /dev/tmp_cacerts/ 2>/dev/null\n"
            "for h in " + hash_list + "; do\n"
            "    cp " + remote_cert + " /dev/tmp_cacerts/$h\n"
            "done\n"
            "chmod 644 /dev/tmp_cacerts/*\n"
            "chown 0:0 /dev/tmp_cacerts/* 2>/dev/null\n"
            "chcon u:object_r:system_file:s0 /dev/tmp_cacerts/* 2>/dev/null\n"
            "mount -o rw,remount /system 2>/dev/null\n"
            "mount -o rw,remount / 2>/dev/null\n"
            "if ! cp " + remote_cert + " /system/etc/security/cacerts/" + first_hash + " 2>/dev/null; then\n"
            "    mount -t tmpfs tmpfs /system/etc/security/cacerts\n"
            "    cp -a /dev/tmp_cacerts/* /system/etc/security/cacerts/ 2>/dev/null\n"
            "else\n"
            "    for h in " + hash_list + "; do\n"
            "        cp " + remote_cert + " /system/etc/security/cacerts/$h\n"
            "    done\n"
            "fi\n"
            "chmod 644 /system/etc/security/cacerts/*\n"
            "chown 0:0 /system/etc/security/cacerts/* 2>/dev/null\n"
            "chcon u:object_r:system_file:s0 /system/etc/security/cacerts/* 2>/dev/null\n"
            "if [ -d /apex/com.android.conscrypt/cacerts ]; then\n"
            "    mkdir -p -m 700 /dev/tmp_apex_cacerts\n"
            "    cp -a /apex/com.android.conscrypt/cacerts/* /dev/tmp_apex_cacerts/ 2>/dev/null\n"
            "    for h in " + hash_list + "; do\n"
            "        cp " + remote_cert + " /dev/tmp_apex_cacerts/$h\n"
            "    done\n"
            "    chmod 644 /dev/tmp_apex_cacerts/*\n"
            "    chcon u:object_r:system_file:s0 /dev/tmp_apex_cacerts/* 2>/dev/null\n"
            "    mount -t tmpfs tmpfs /apex/com.android.conscrypt/cacerts 2>/dev/null\n"
            "    cp -a /dev/tmp_apex_cacerts/* /apex/com.android.conscrypt/cacerts/ 2>/dev/null\n"
            "    chmod 644 /apex/com.android.conscrypt/cacerts/*\n"
            "    chcon u:object_r:system_file:s0 /apex/com.android.conscrypt/cacerts/* 2>/dev/null\n"
            "    rm -rf /dev/tmp_apex_cacerts\n"
            "fi\n"
            "mkdir -p /data/misc/user/0/cacerts-added 2>/dev/null\n"
            "for h in " + hash_list + "; do\n"
            "    cp " + remote_cert + " /data/misc/user/0/cacerts-added/$h 2>/dev/null\n"
            "done\n"
            "chmod 644 /data/misc/user/0/cacerts-added/* 2>/dev/null\n"
            "rm -rf /dev/tmp_cacerts\n"
            "rm -f " + remote_cert + "\n";

        run_root_script(adb, target, script);

        bool all_installed = true;
        for (const auto& h : hashes) {
            std::string check;
            run_adb_command(adb, target, "shell \"grep -q 'BEGIN CERTIFICATE' /system/etc/security/cacerts/" + h + " 2>/dev/null && echo YES\"", &check);
            if (check.find("YES") == std::string::npos) {
                all_installed = false;
                break;
            }
        }
        if (all_installed) {
            Logger::success("CA certificate verified in /system/etc/security/cacerts on " + target);
            any_success = true;
        } else {
            Logger::error("CA certificate verification failed on " + target);
        }
    }

    return any_success;
}

bool EmuCertInstaller::ensure_certificate(const std::string& cert_path, const std::string& cert_hash) {
    if (is_certificate_installed(cert_hash)) {
        return true;
    }
    return install_certificate(cert_path, cert_hash);
}

int EmuCertInstaller::get_package_uid(const std::string& adb_path, const std::string& target, const std::string& package_name) {
    std::string out;
    if (run_adb_command(adb_path, target, "shell \"grep '^" + package_name + " ' /data/system/packages.list 2>/dev/null\"", &out)) {
        std::istringstream iss(out);
        std::string pkg;
        int uid = -1;
        if (iss >> pkg >> uid && uid > 0) {
            return uid;
        }
    }
    if (run_adb_command(adb_path, target, "shell dumpsys package " + package_name, &out)) {
        std::regex re("userId=(\\d+)");
        std::smatch m;
        if (std::regex_search(out, m, re) && m.size() > 1) {
            try {
                return std::stoi(m[1].str());
            } catch (...) {}
        }
    }
    return -1;
}

bool EmuCertInstaller::enable_app_proxy(const std::string& package_name, int port) {
    std::string adb = find_adb();
    auto devices = get_active_devices();
    if (devices.empty()) {
        Logger::warning("No active emulator devices found for proxy setup.");
        return false;
    }

    bool any_success = false;
    std::string port_str = std::to_string(port);

    for (const auto& target : devices) {
        run_adb_command(adb, target, "reverse tcp:" + port_str + " tcp:" + port_str);
        run_adb_command(adb, target, "reverse tcp:2098 tcp:2098");

        std::string proxy_val = "127.0.0.1:" + port_str;
        run_adb_command(adb, target, "shell settings put global http_proxy " + proxy_val);
        run_adb_command(adb, target, "shell settings put global global_http_proxy_host 127.0.0.1");
        run_adb_command(adb, target, "shell settings put global global_http_proxy_port " + port_str);

        std::string script =
            "for f in /proc/sys/net/ipv4/conf/*/route_localnet; do echo 1 > $f 2>/dev/null; done\n"
            "sysctl -w net.ipv4.conf.all.route_localnet=1 2>/dev/null\n"
            "sysctl -w net.ipv4.conf.eth0.route_localnet=1 2>/dev/null\n"
            "sysctl -w net.ipv4.conf.wlan0.route_localnet=1 2>/dev/null\n"
            "/system/bin/iptables -t nat -F OUTPUT 2>/dev/null || iptables -t nat -F OUTPUT 2>/dev/null\n"
            "APP_UID=$(grep '^" + package_name + " ' /data/system/packages.list 2>/dev/null | awk '{print $2}')\n"
            "if [ -n \"$APP_UID\" ]; then\n"
            "    /system/bin/iptables -t nat -A OUTPUT -p tcp -m owner --uid-owner $APP_UID --dport 80 -j DNAT --to-destination 127.0.0.1:" + port_str + " 2>/dev/null || /system/bin/iptables -t nat -A OUTPUT -p tcp -m owner --uid-owner $APP_UID --dport 80 -j REDIRECT --to-ports " + port_str + " 2>/dev/null\n"
            "    /system/bin/iptables -t nat -A OUTPUT -p tcp -m owner --uid-owner $APP_UID --dport 443 -j DNAT --to-destination 127.0.0.1:" + port_str + " 2>/dev/null || /system/bin/iptables -t nat -A OUTPUT -p tcp -m owner --uid-owner $APP_UID --dport 443 -j REDIRECT --to-ports " + port_str + " 2>/dev/null\n"
            "else\n"
            "    /system/bin/iptables -t nat -A OUTPUT -p tcp -m owner ! --uid-owner 0 --dport 80 -j DNAT --to-destination 127.0.0.1:" + port_str + " 2>/dev/null || /system/bin/iptables -t nat -A OUTPUT -p tcp -m owner ! --uid-owner 0 --dport 80 -j REDIRECT --to-ports " + port_str + " 2>/dev/null\n"
            "    /system/bin/iptables -t nat -A OUTPUT -p tcp -m owner ! --uid-owner 0 --dport 443 -j DNAT --to-destination 127.0.0.1:" + port_str + " 2>/dev/null || /system/bin/iptables -t nat -A OUTPUT -p tcp -m owner ! --uid-owner 0 --dport 443 -j REDIRECT --to-ports " + port_str + " 2>/dev/null\n"
            "fi\n";

        run_root_script(adb, target, script);
        Logger::success("Proxy routing enabled on " + target + " -> 127.0.0.1:" + port_str);
        any_success = true;
    }

    return any_success;
}

bool EmuCertInstaller::disable_app_proxy(const std::string& package_name) {
    std::string adb = find_adb();
    auto devices = get_active_devices();
    if (devices.empty()) return false;

    bool any_success = false;
    for (const auto& target : devices) {
        std::string script =
            "/system/bin/iptables -t nat -F OUTPUT 2>/dev/null || iptables -t nat -F OUTPUT 2>/dev/null\n";
        run_root_script(adb, target, script);

        run_adb_command(adb, target, "shell settings put global http_proxy :0");
        run_adb_command(adb, target, "shell settings delete global http_proxy");
        run_adb_command(adb, target, "shell settings delete global global_http_proxy_host");
        run_adb_command(adb, target, "shell settings delete global global_http_proxy_port");
        run_adb_command(adb, target, "reverse --remove tcp:2010");
        run_adb_command(adb, target, "reverse --remove tcp:2098");
        run_adb_command(adb, target, "reverse --remove-all");

        any_success = true;
    }

    return any_success;
}

bool EmuCertInstaller::launch_app(const std::string& package_name) {
    std::string adb = find_adb();
    auto devices = get_active_devices();
    if (devices.empty()) return false;

    bool any_success = false;
    for (const auto& target : devices) {
        std::string launch_out;
        run_adb_command(adb, target, "shell am force-stop " + package_name, &launch_out);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        run_adb_command(adb, target, "shell monkey -p " + package_name + " -c android.intent.category.LAUNCHER 1", &launch_out);
        run_adb_command(adb, target, "shell am start -n " + package_name + "/.FFMainActivity", &launch_out);
        run_adb_command(adb, target, "shell am start -n " + package_name + "/com.dts.freefireth.FFMainActivity", &launch_out);
        run_adb_command(adb, target, "shell am start -a android.intent.action.MAIN -c android.intent.category.LAUNCHER " + package_name, &launch_out);
        any_success = true;
    }
    return any_success;
}

bool EmuCertInstaller::connect_proxy(int port) {
    return enable_app_proxy("com.dts.freefireth", port);
}

bool EmuCertInstaller::disconnect_proxy() {
    return disable_app_proxy("com.dts.freefireth");
}

void EmuCertInstaller::start_auto_installer_thread(const std::string& cert_path, const std::string& cert_hash) {
    std::thread([cert_path, cert_hash]() {
        for (int i = 0; i < 30; ++i) {
            if (install_certificate(cert_path, cert_hash)) {
                break;
            }
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }).detach();
}

}
