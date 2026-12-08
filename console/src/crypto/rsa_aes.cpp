#include "tenzobypass/crypto/rsa_aes.hpp"
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/bio.h>
#include <openssl/err.h>
#include <sstream>
#include <iomanip>

namespace tenzobypass {

std::vector<uint8_t> HexToBytes(const std::string& hex) {
    std::vector<uint8_t> bytes;
    for (size_t i = 0; i + 1 < hex.length(); i += 2) {
        std::string byte_str = hex.substr(i, 2);
        uint8_t b = static_cast<uint8_t>(strtol(byte_str.c_str(), nullptr, 16));
        bytes.push_back(b);
    }
    return bytes;
}

std::string BytesToHex(const uint8_t* data, size_t len) {
    std::ostringstream ss;
    for (size_t i = 0; i < len; ++i) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(data[i]);
    }
    return ss.str();
}

bool VerifyRsaSignature(const std::string& pubkey_pem, const std::string& data, const std::string& signature_hex) {
    BIO* bio = BIO_new_mem_buf(pubkey_pem.data(), static_cast<int>(pubkey_pem.size()));
    if (!bio) return false;

    EVP_PKEY* pkey = PEM_read_bio_PUBKEY(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);
    if (!pkey) return false;

    std::vector<uint8_t> sig_bytes = HexToBytes(signature_hex);

    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    bool verified = false;

    if (EVP_DigestVerifyInit(ctx, nullptr, EVP_sha256(), nullptr, pkey) == 1) {
        if (EVP_DigestVerifyUpdate(ctx, data.data(), data.size()) == 1) {
            if (EVP_DigestVerifyFinal(ctx, sig_bytes.data(), sig_bytes.size()) == 1) {
                verified = true;
            }
        }
    }

    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(pkey);
    return verified;
}

std::string DecryptAesPayload(const std::string& encrypted_hex, const std::string& key_str) {
    std::vector<uint8_t> combined = HexToBytes(encrypted_hex);
    if (combined.size() < 32) return "";

    std::vector<uint8_t> iv(combined.begin(), combined.begin() + 16);
    std::vector<uint8_t> ciphertext(combined.begin() + 16, combined.end());

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return "";

    std::vector<uint8_t> plaintext(ciphertext.size());
    int len = 0;
    int total_len = 0;

    const EVP_CIPHER* cipher = (key_str.size() == 16) ? EVP_aes_128_cbc() : EVP_aes_256_cbc();

    if (EVP_DecryptInit_ex(ctx, cipher, nullptr,
                           reinterpret_cast<const unsigned char*>(key_str.data()), iv.data()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }

    if (EVP_DecryptUpdate(ctx, plaintext.data(), &len, ciphertext.data(), static_cast<int>(ciphertext.size())) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    total_len = len;

    if (EVP_DecryptFinal_ex(ctx, plaintext.data() + len, &len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    total_len += len;

    EVP_CIPHER_CTX_free(ctx);
    return std::string(reinterpret_cast<char*>(plaintext.data()), total_len);
}

}
