#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <string>
#include <vector>
#include <cstdint>

namespace tenzobypass {

inline const std::string kPinnedRsaPubKey =
"-----BEGIN PUBLIC KEY-----\n"
"MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAj9B40DVDzdbi1weRamsU\n"
"3cTlYcoogIkSDBZokAw53RKTYQpeZl0jlchf7f6oId9ynhA4XC9Adk3YPgUD33H2\n"
"9vUuLdYwjcQJWhQAlkhxARuvRRSPfKkS/KGnnfxq/v/5WwYQtRp6BDAw5SRCbKUN\n"
"iEwwgVLlgRE2Fvu36/TMCyjvpZ2fWdeL/oFYB7YuPJVG3bBOQBL8uMNRnNDdmcSJ\n"
"NV4ZK7OHoN+epZG7ThlpP7gqW5mmPLzwuY55G3OQjpsBIOrRmE6FhFcs/VYB/WpF\n"
"+fOghnkMI/YFntgn0O0/u6H4npKLrveeKzTgTdljDka141rHjOp7g6frcwL8UkBB\n"
"HwIDAQAB\n"
"-----END PUBLIC KEY-----\n";

inline const std::string kAdminMasterSecret = "8072d82bac763a364f6afc68115a2867";

std::vector<uint8_t> HexToBytes(const std::string& hex);
std::string BytesToHex(const uint8_t* data, size_t len);
bool VerifyRsaSignature(const std::string& pubkey_pem, const std::string& data, const std::string& signature_hex);
std::string DecryptAesPayload(const std::string& encrypted_hex, const std::string& key_str);

}
