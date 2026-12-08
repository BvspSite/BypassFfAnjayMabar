#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <cstdint>

namespace tenzobypass {

struct AuthResult {
    bool success = false;
    std::string message;
    std::string license_key;
    std::string hwid;
    long long days_remaining = 0;
    long long hours_remaining = 0;
    std::string custom_banner_url;
    std::string custom_banner_link;
};

#pragma pack(push, 1)
struct LicenseSharedData {
    uint32_t magic;
    uint32_t authenticated;
    char license_key[128];
    char hwid[128];
    uint64_t timestamp;
};
#pragma pack(pop)

class AuthManager {
public:
    static std::string GetHWID();
    static AuthResult Authenticate(const std::string& license_key);
    static bool PromptAndLogin();
    static void UpdateSharedLicense(const std::string& license_key, const std::string& hwid, bool authenticated);
    static bool ReadSharedLicense(std::string& out_key, std::string& out_hwid, bool& out_authenticated);
};

}
