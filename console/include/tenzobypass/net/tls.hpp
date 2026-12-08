#pragma once
#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>

namespace tenzobypass {

struct CertPair {
    X509* cert = nullptr;
    EVP_PKEY* pkey = nullptr;
};

class CertificateManager {
public:
    static CertificateManager& instance();

    bool initialize(const std::string& certs_dir = "");
    SSL_CTX* get_server_context(const std::string& hostname);
    SSL_CTX* get_client_context();
    std::string get_android_cert_path() const { return android_cert_path_; }
    std::string get_android_cert_hash() const { return android_cert_hash_; }
    std::vector<std::string> get_android_hashes() const { return android_hashes_; }
    std::string get_android_cert_pem() const { return android_cert_pem_; }

private:
    CertificateManager() = default;
    ~CertificateManager();

    bool load_or_generate_ca();
    void export_android_cert();
    CertPair generate_host_cert(const std::string& hostname);

    EVP_PKEY* ca_key_ = nullptr;
    X509* ca_cert_ = nullptr;
    SSL_CTX* client_ctx_ = nullptr;
    std::string android_cert_path_;
    std::string android_cert_hash_;
    std::vector<std::string> android_hashes_;
    std::string android_cert_pem_;

    std::mutex mtx_;
    std::unordered_map<std::string, SSL_CTX*> server_contexts_;
};

class TlsConnection {
public:
    TlsConnection(SOCKET sock, SSL_CTX* ctx, bool is_server);
    ~TlsConnection();

    bool handshake();
    std::string get_last_error() const;
    int read(void* buf, int num);
    int write(const void* buf, int num);
    bool read_all(std::vector<uint8_t>& out, size_t expected_len);
    std::string read_http_header();
    void close();

    SSL* raw_ssl() { return ssl_; }

private:
    SOCKET sock_ = INVALID_SOCKET;
    SSL* ssl_ = nullptr;
    bool is_server_ = false;
};

}
