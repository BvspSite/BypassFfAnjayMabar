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

namespace auth {

#pragma pack(push, 1)
struct LicenseSharedData {
    uint32_t magic;
    uint32_t authenticated;
    char license_key[128];
    char hwid[128];
    uint64_t timestamp;
};
#pragma pack(pop)

std::string GetHWID();
std::string ObtainLicenseKey(HMODULE hModule);
bool VerifyLicenseWithServer(const std::string& license_key, const std::string& hwid, std::string& out_message);

}
