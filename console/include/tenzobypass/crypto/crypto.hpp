#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <openssl/evp.h>
#include <openssl/aes.h>
#include "tenzobypass/config/config.hpp"

namespace tenzobypass {

inline std::vector<uint8_t> hex_to_bytes(const std::string& hex) {
    std::vector<uint8_t> bytes;
    bytes.reserve(hex.size() / 2);
    for (size_t i = 0; i + 1 < hex.size(); i += 2) {
        uint8_t b = static_cast<uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16));
        bytes.push_back(b);
    }
    return bytes;
}

inline std::string bytes_to_hex(const std::vector<uint8_t>& bytes) {
    std::ostringstream oss;
    for (uint8_t b : bytes) {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
    }
    return oss.str();
}

inline std::vector<uint8_t> aes_decrypt(const std::vector<uint8_t>& cipher_bytes) {
    if (cipher_bytes.empty()) return {};

    std::vector<uint8_t> padded_in = cipher_bytes;
    if (padded_in.size() % 16 != 0) {
        size_t pad_len = 16 - (padded_in.size() % 16);
        padded_in.insert(padded_in.end(), pad_len, static_cast<uint8_t>(pad_len));
    }

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};

    EVP_DecryptInit_ex(ctx, EVP_aes_128_cbc(), nullptr, Config::AES_KEY.data(), Config::AES_IV.data());
    EVP_CIPHER_CTX_set_padding(ctx, 1);

    std::vector<uint8_t> out(padded_in.size() + 16);
    int out_len1 = 0, out_len2 = 0;

    if (EVP_DecryptUpdate(ctx, out.data(), &out_len1, padded_in.data(), static_cast<int>(padded_in.size())) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }

    if (EVP_DecryptFinal_ex(ctx, out.data() + out_len1, &out_len2) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        ctx = EVP_CIPHER_CTX_new();
        EVP_DecryptInit_ex(ctx, EVP_aes_128_cbc(), nullptr, Config::AES_KEY.data(), Config::AES_IV.data());
        EVP_CIPHER_CTX_set_padding(ctx, 0);
        EVP_DecryptUpdate(ctx, out.data(), &out_len1, padded_in.data(), static_cast<int>(padded_in.size()));
        EVP_DecryptFinal_ex(ctx, out.data() + out_len1, &out_len2);
        EVP_CIPHER_CTX_free(ctx);
        out.resize(out_len1 + out_len2);
        return out;
    }

    EVP_CIPHER_CTX_free(ctx);
    out.resize(out_len1 + out_len2);
    return out;
}

inline std::vector<uint8_t> aes_decrypt(const std::string& hex_str) {
    return aes_decrypt(hex_to_bytes(hex_str));
}

inline std::vector<uint8_t> aes_encrypt(const std::vector<uint8_t>& plain_bytes) {
    if (plain_bytes.empty()) return {};

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};

    EVP_EncryptInit_ex(ctx, EVP_aes_128_cbc(), nullptr, Config::AES_KEY.data(), Config::AES_IV.data());
    EVP_CIPHER_CTX_set_padding(ctx, 1);

    std::vector<uint8_t> out(plain_bytes.size() + 32);
    int out_len1 = 0, out_len2 = 0;

    EVP_EncryptUpdate(ctx, out.data(), &out_len1, plain_bytes.data(), static_cast<int>(plain_bytes.size()));
    EVP_EncryptFinal_ex(ctx, out.data() + out_len1, &out_len2);

    EVP_CIPHER_CTX_free(ctx);
    out.resize(out_len1 + out_len2);
    return out;
}

inline std::string encrypt_api(const std::vector<uint8_t>& plain_bytes) {
    return bytes_to_hex(aes_encrypt(plain_bytes));
}

}

