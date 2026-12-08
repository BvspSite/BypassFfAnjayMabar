#include "tenzobypass/auth/auth.hpp"
#include "tenzobypass/crypto/rsa_aes.hpp"
#include "tenzobypass/ui/logger.hpp"
#include "tenzobypass/config/config.hpp"
#include <winhttp.h>
#include <iostream>
#include <vector>
#include <sstream>

#pragma comment(lib, "winhttp.lib")

#define AUTH_HOST L"your-pages-project.pages.dev"
#define AUTH_LOGIN_PATH L"/api/v1/client/login"

namespace tenzobypass {

namespace {

const char* kSharedMemoryName = "Local\\TenzoBypassLicenseShared";

std::string Trim(const std::string& str) {
    size_t first = 0;
    while (first < str.size() && static_cast<unsigned char>(str[first]) <= ' ') ++first;
    size_t last = str.size();
    while (last > first && static_cast<unsigned char>(str[last - 1]) <= ' ') --last;
    return str.substr(first, last - first);
}

std::string ExtractJsonString(const std::string& json, const std::string& key) {
    std::string needle = "\"" + key + "\":\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return "";
    pos += needle.length();
    size_t end_quote = json.find('\"', pos);
    if (end_quote == std::string::npos) return "";
    return json.substr(pos, end_quote - pos);
}

std::string ExtractJsonRaw(const std::string& json, const std::string& key) {
    std::string needle = "\"" + key + "\":";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return "";
    pos += needle.length();
    while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\t')) ++pos;
    if (pos >= json.length()) return "";

    if (json[pos] == '\"') {
        size_t end_quote = json.find('\"', pos + 1);
        if (end_quote == std::string::npos) return "";
        return json.substr(pos + 1, end_quote - pos - 1);
    } else {
        size_t end_val = json.find_first_of(",}\r\n", pos);
        if (end_val == std::string::npos) end_val = json.length();
        std::string val = json.substr(pos, end_val - pos);
        return Trim(val);
    }
}

}

std::string AuthManager::GetHWID() {
    const REGSAM views[2] = { KEY_READ | KEY_WOW64_64KEY, KEY_READ | KEY_WOW64_32KEY };
    for (REGSAM view : views) {
        HKEY hKey = nullptr;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography", 0, view, &hKey) == ERROR_SUCCESS) {
            char guid[256] = {0};
            DWORD size = sizeof(guid);
            DWORD type = 0;
            LONG status = RegQueryValueExA(hKey, "MachineGuid", nullptr, &type, reinterpret_cast<LPBYTE>(guid), &size);
            RegCloseKey(hKey);
            if (status == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ)) {
                std::string res = Trim(std::string(guid, size > 0 ? size - 1 : 0));
                if (!res.empty()) {
                    return res;
                }
            }
        }
    }

    char computer_name[MAX_COMPUTERNAME_LENGTH + 1] = {0};
    DWORD computer_len = MAX_COMPUTERNAME_LENGTH + 1;
    GetComputerNameA(computer_name, &computer_len);

    DWORD volume_serial = 0;
    char windows_dir[MAX_PATH] = {0};
    if (GetWindowsDirectoryA(windows_dir, MAX_PATH) > 0) {
        char root[4] = { windows_dir[0], ':', '\\', '\0' };
        GetVolumeInformationA(root, nullptr, 0, &volume_serial, nullptr, nullptr, nullptr, 0);
    }

    uint32_t hash = 2166136261u;
    auto mix = [&hash](const char* text) {
        for (const char* p = text; p && *p; ++p) {
            hash ^= static_cast<unsigned char>(*p);
            hash *= 16777619u;
        }
    };
    mix(computer_name);
    mix(windows_dir);

    char result[40] = {0};
    wsprintfA(result, "%08X-%08X-%08X",
              static_cast<unsigned int>(volume_serial),
              static_cast<unsigned int>(hash),
              static_cast<unsigned int>(hash ^ 0x9E3779B9u));
    return std::string(result);
}

AuthResult AuthManager::Authenticate(const std::string& license_key) {
    AuthResult res{};
    res.license_key = Trim(license_key);
    res.hwid = GetHWID();

    if (res.license_key.empty()) {
        res.message = "License key cannot be empty.";
        return res;
    }

    HINTERNET hSession = WinHttpOpen(
        L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );

    if (!hSession) {
        res.message = "Failed to initialize HTTP client.";
        return res;
    }

    WinHttpSetTimeouts(hSession, 5000, 5000, 8000, 8000);

    HINTERNET hConnect = WinHttpConnect(hSession, AUTH_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        res.message = "Failed to connect to authentication server.";
        return res;
    }

    HINTERNET hRequest = WinHttpOpenRequest(
        hConnect,
        L"POST",
        AUTH_LOGIN_PATH,
        NULL,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        WINHTTP_FLAG_SECURE
    );

    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        res.message = "Failed to create authentication request.";
        return res;
    }

    std::string payload = "{\"licesne_key\":\"" + res.license_key + "\",\"hwid_val\":\"" + res.hwid + "\",\"cert_hash\":\"c8750f0d.0\",\"client_version\":\"1.132.15\"}";
    std::wstring headers = L"Content-Type: application/json\r\n";

    BOOL sent = WinHttpSendRequest(
        hRequest,
        headers.c_str(),
        static_cast<DWORD>(headers.length()),
        const_cast<char*>(payload.c_str()),
        static_cast<DWORD>(payload.length()),
        static_cast<DWORD>(payload.length()),
        0
    );

    if (!sent || !WinHttpReceiveResponse(hRequest, NULL)) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        res.message = "Network error communicating with authentication server.";
        return res;
    }

    DWORD statusCode = 0;
    DWORD size = sizeof(statusCode);
    WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &size, WINHTTP_NO_HEADER_INDEX);

    std::string resp_body;
    DWORD bytesAvailable = 0;
    while (WinHttpQueryDataAvailable(hRequest, &bytesAvailable) && bytesAvailable > 0) {
        std::vector<char> buf(bytesAvailable + 1);
        DWORD bytesRead = 0;
        if (WinHttpReadData(hRequest, buf.data(), bytesAvailable, &bytesRead) && bytesRead > 0) {
            resp_body.append(buf.data(), bytesRead);
        }
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    if (statusCode == 200) {
        std::string enc_payload = ExtractJsonString(resp_body, "encrypted_payload");
        std::string rsa_sig = ExtractJsonString(resp_body, "rsa_signature");

        if (!enc_payload.empty() && !rsa_sig.empty()) {
            if (!VerifyRsaSignature(kPinnedRsaPubKey, enc_payload, rsa_sig)) {
                res.success = false;
                res.message = "RSA signature verification failed. Untrusted server response.";
                return res;
            }

            std::string dec_payload = DecryptAesPayload(enc_payload, kAdminMasterSecret);
            if (dec_payload.empty()) {
                res.success = false;
                res.message = "Failed to decrypt authorized payload.";
                return res;
            }

            resp_body = dec_payload;
        }

        res.success = true;
        res.message = "Authentication successful.";

        std::string time_sec = ExtractJsonRaw(resp_body, "time_remianing_seconds");
        long long seconds = 0;
        if (!time_sec.empty()) {
            try {
                seconds = std::stoll(time_sec);
            } catch (...) {}
        }
        if (seconds < 0) seconds = 0;
        res.days_remaining = seconds / 86400;
        res.hours_remaining = (seconds % 86400) / 3600;

        res.custom_banner_url = ExtractJsonString(resp_body, "custom_banner_url");
        res.custom_banner_link = ExtractJsonString(resp_body, "custom_banner_link");

        UpdateSharedLicense(res.license_key, res.hwid, true);
        return res;
    }

    std::string detail = ExtractJsonString(resp_body, "detail");
    if (detail.empty()) {
        detail = ExtractJsonRaw(resp_body, "detail");
    }
    if (detail.empty()) {
        detail = "Authentication failed (HTTP " + std::to_string(statusCode) + ").";
    }

    res.success = false;
    res.message = detail;
    return res;
}

void AuthManager::UpdateSharedLicense(const std::string& license_key, const std::string& hwid, bool authenticated) {
    SECURITY_DESCRIPTOR sd;
    InitializeSecurityDescriptor(&sd, SECURITY_DESCRIPTOR_REVISION);
    SetSecurityDescriptorDacl(&sd, TRUE, NULL, FALSE);
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = &sd;
    sa.bInheritHandle = FALSE;

    const char* names[] = {
        "Local\\TenzoBypassLicenseShared",
        "Global\\TenzoBypassLicenseShared"
    };

    static std::vector<HANDLE> s_handles;

    for (const char* name : names) {
        HANDLE hMap = CreateFileMappingA(INVALID_HANDLE_VALUE, &sa, PAGE_READWRITE, 0, sizeof(LicenseSharedData), name);
        if (hMap) {
            auto* data = reinterpret_cast<LicenseSharedData*>(MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(LicenseSharedData)));
            if (data) {
                data->magic = 0x544E5A4C;
                data->authenticated = authenticated ? 1 : 0;
                data->timestamp = GetTickCount64();
                strncpy_s(data->license_key, sizeof(data->license_key), license_key.c_str(), _TRUNCATE);
                strncpy_s(data->hwid, sizeof(data->hwid), hwid.c_str(), _TRUNCATE);
                UnmapViewOfFile(data);
            }
            s_handles.push_back(hMap);
        }
    }
}

bool AuthManager::ReadSharedLicense(std::string& out_key, std::string& out_hwid, bool& out_authenticated) {
    const char* names[] = {
        "Local\\TenzoBypassLicenseShared",
        "Global\\TenzoBypassLicenseShared"
    };

    for (const char* name : names) {
        HANDLE hMap = OpenFileMappingA(FILE_MAP_READ, FALSE, name);
        if (hMap) {
            auto* data = reinterpret_cast<const LicenseSharedData*>(MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, sizeof(LicenseSharedData)));
            if (data) {
                if (data->magic == 0x544E5A4C) {
                    out_key = data->license_key;
                    out_hwid = data->hwid;
                    out_authenticated = (data->authenticated != 0);
                    UnmapViewOfFile(data);
                    CloseHandle(hMap);
                    return true;
                }
                UnmapViewOfFile(data);
            }
            CloseHandle(hMap);
        }
    }
    return false;
}

bool AuthManager::PromptAndLogin() {
    while (true) {
        std::cout << "\033[96m" << "Enter License Key: " << "\033[0m" << std::flush;

        std::string input;
        if (!std::getline(std::cin, input)) {
            return false;
        }

        input = Trim(input);
        if (input == "exit" || input == "quit" || input == "0") {
            return false;
        }

        if (input.empty()) {
            continue;
        }

        AuthResult result = Authenticate(input);

        if (result.success) {
            std::cout << "\033[92m" << "[+] License Verified. Remaining: " << result.days_remaining << "d " << result.hours_remaining << "h\033[0m\n";
            return true;
        } else {
            std::cout << "\033[91m" << "[-] " << result.message << "\033[0m\n";
        }
    }
}

}
