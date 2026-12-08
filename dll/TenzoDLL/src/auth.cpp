#include <include/auth.hpp>
#include <include/rsa_aes.hpp>
#include <winhttp.h>
#include <vector>
#include <iostream>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "advapi32.lib")

#define AUTH_HOST L"your-pages-project.pages.dev"
#define AUTH_LOGIN_PATH L"/api/v1/client/login"

namespace auth {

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

std::string GetHWID() {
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
                if (!res.empty()) return res;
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

std::string ObtainLicenseKey(HMODULE hModule) {
    const char* names[] = {
        "Local\\TenzoBypassLicenseShared",
        "Global\\TenzoBypassLicenseShared"
    };

    for (const char* name : names) {
        HANDLE hMap = OpenFileMappingA(FILE_MAP_READ, FALSE, name);
        if (hMap) {
            auto* data = reinterpret_cast<const LicenseSharedData*>(MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, sizeof(LicenseSharedData)));
            if (data) {
                if (data->magic == 0x544E5A4C && data->license_key[0] != '\0') {
                    std::string key = Trim(std::string(data->license_key));
                    UnmapViewOfFile(data);
                    CloseHandle(hMap);
                    if (!key.empty()) return key;
                } else {
                    UnmapViewOfFile(data);
                }
            }
            CloseHandle(hMap);
        }
    }

    return "";
}

bool VerifyLicenseWithServer(const std::string& license_key, const std::string& hwid, std::string& out_message) {
    std::string key = Trim(license_key);
    if (key.empty()) {
        out_message = "Empty license key.";
        return false;
    }

    HINTERNET hSession = WinHttpOpen(
        L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );

    if (!hSession) {
        out_message = "Failed to initialize WinHTTP.";
        return false;
    }

    WinHttpSetTimeouts(hSession, 5000, 5000, 8000, 8000);

    HINTERNET hConnect = WinHttpConnect(hSession, AUTH_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        out_message = "Failed to connect to authentication authority.";
        return false;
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
        out_message = "Failed to open request.";
        return false;
    }

    std::string payload = "{\"licesne_key\":\"" + key + "\",\"hwid_val\":\"" + hwid + "\",\"cert_hash\":\"c8750f0d.0\",\"client_version\":\"1.132.15\"}";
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
        out_message = "Failed to receive response from authentication authority.";
        return false;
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
        std::string enc = ExtractJsonString(resp_body, "enc");
        std::string sig = ExtractJsonString(resp_body, "sig");

        if (!enc.empty() && !sig.empty()) {
            if (!tenzobypass::VerifyRsaSignature(tenzobypass::kPinnedRsaPubKey, enc, sig)) {
                out_message = "Security check failed: RSA signature verification rejected.";
                return false;
            }
            std::string decrypted = tenzobypass::DecryptAesPayload(enc, tenzobypass::kAdminMasterSecret);
            if (decrypted.empty()) {
                out_message = "Security check failed: AES payload decryption rejected.";
                return false;
            }
        }
        out_message = "License authenticated.";
        return true;
    }

    std::string detail = ExtractJsonString(resp_body, "detail");
    if (detail.empty()) {
        detail = ExtractJsonRaw(resp_body, "detail");
    }
    if (detail.empty()) {
        detail = "Server rejected authentication (HTTP " + std::to_string(statusCode) + ").";
    }

    out_message = detail;
    return false;
}

}
