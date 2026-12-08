#include "tenzobypass/net/tls.hpp"
#include "tenzobypass/ui/logger.hpp"
#include <iostream>

namespace tenzobypass {

namespace {

const char* kEmbeddedCaCert =
"-----BEGIN CERTIFICATE-----\n"
"MIIDNTCCAh2gAwIBAgIUZtkDWWBcU0Zg+8KcCguB8keOiHwwDQYJKoZIhvcNAQEL\n"
"BQAwKDESMBAGA1UEAwwJbWl0bXByb3h5MRIwEAYDVQQKDAltaXRtcHJveHkwHhcN\n"
"MjUxMDEwMTAwOTAzWhcNMzUxMDEwMTAwOTAzWjAoMRIwEAYDVQQDDAltaXRtcHJv\n"
"eHkxEjAQBgNVBAoMCW1pdG1wcm94eTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCC\n"
"AQoCggEBAOxqdL28e/AD7Gt/c9yji+oM85C5KcGugePyrBQRr8DPTGT6hdok6v+O\n"
"HHQCD9r7G5JzgBHdEnC465Qaimm+60WSH5CmXu9QdeQhHosrjK1ORCqosirD7Dpj\n"
"7ZotgkMdytZQndv44Ed5cEX/pQAvHMlrgmIFq+mlx/x3MyMfAi5NRRksCa26nojX\n"
"ribTo0Nqm05Nzb/JaGn3JTXOjuO+TjfYHybMV247lvp9YpxuCEPXBopLEvnb1uzd\n"
"MM6Rpr6AU/9eQtLOIn+4r+qOTRLS6paS3CS4mc9vUxkpCtd4h6q7LLTpbTIDkQna\n"
"v2X4JN2HtqFfHHbWQQF6u/xQs55QoxsCAwEAAaNXMFUwDwYDVR0TAQH/BAUwAwEB\n"
"/zATBgNVHSUEDDAKBggrBgEFBQcDATAOBgNVHQ8BAf8EBAMCAQYwHQYDVR0OBBYE\n"
"FDjCNvviZWcdF1QmwzSEjSpNI+KtMA0GCSqGSIb3DQEBCwUAA4IBAQDmRuinVB0C\n"
"CPBu9ku7rpXXz/FHFLTSlxtr5LxfYuH8SKlMzoxjJNhmVGxq+ulgrOsmHQL80j3v\n"
"nBs/WLGl3Uop9bAVlp5K2/tp3i4n7ZGCMLX1qjnATny/N+r1MZKIBXfAyCc7SFwD\nkIrCi2m8bmxyaEvut6zha+2bGzCntS9ljTHVo0UagVIgl2oAnG1iCogQGaOZJwv1\n"
"5Tetk3GaWvyzBXrYebday4MVx4LtZ1L3co2nZ+RTUr7yXT4JWigj909/k39NtKLQ\n"
"kclNj3kbJUxcGo5a0CU3APG53DEjA70zRLf0go5BXCVEBY8WDEyaQmUFMdin9P1H\n"
"Y0E90RnKytJh\n"
"-----END CERTIFICATE-----\n";

const char* kEmbeddedCaKey =
"-----BEGIN RSA PRIVATE KEY-----\n"
"MIIEpAIBAAKCAQEA7Gp0vbx78APsa39z3KOL6gzzkLkpwa6B4/KsFBGvwM9MZPqF\n"
"2iTq/44cdAIP2vsbknOAEd0ScLjrlBqKab7rRZIfkKZe71B15CEeiyuMrU5EKqiy\n"
"KsPsOmPtmi2CQx3K1lCd2/jgR3lwRf+lAC8cyWuCYgWr6aXH/HczIx8CLk1FGSwJ\n"
"rbqeiNeuJtOjQ2qbTk3Nv8loafclNc6O475ON9gfJsxXbjuW+n1inG4IQ9cGiksS\n"
"+dvW7N0wzpGmvoBT/15C0s4if7iv6o5NEtLqlpLcJLiZz29TGSkK13iHqrsstOlt\n"
"MgORCdq/Zfgk3Ye2oV8cdtZBAXq7/FCznlCjGwIDAQABAoIBAA+C1Tb6TgK2LIWf\n"
"CUSBdyAQ381v1fAEWYxRndL77WqP5JoUH8JrZ/8CssDfvmzmdcLQO30F4qcCUvPW\n"
"y/Gv2jLTKVQDE7ki2nabFQHE2917ru2XlNzzxCTOl/EPfvuVUaYUXaRoOfAmj7m1\n"
"Ufzm774Sr4LBOYFtDufJuvwDwE+2QihFJcJsW6PlbqVYPZCit00r0nBIylv8uzTK\n"
"93p2hHeqKIWegDV5zIKiffq/CIgqc8l5kZeY4VdXMroP7LA1qOEzLlhAiBfSkdqN\n"
"SX7FbcegtZ9OoLqmCS9lPdWJqgNSCunm0TUw8/MEdAX2EWHTLWc0P3IIj1CsD8Q9\n"
"/826muUCgYEA/98POhn8qBpGaERhEkpc53GxBvx/SM8p6mzA+OEQaZxEsCkPQ/Q6\n"
"AROJSGjSHe2MYFJawTbEAPwGupj8f761Y40D0xRLZ5IBhi9PGGe/32QvASPx3Em7\n"
"TMwPG/H9C1113/U68FQmxigj/R7jcn1Pi8ZCDpbAItvx/ZSarNNRRVcCgYEA7Ijk\n"
"UXaU6G9531M/XBnuXCkH7Ul5BTF+rbr7aTaBs2EkgTFqXothc4DoGUtai/0Q7khe\n"
"o0dJg2OkmGhokFyzG+/iQg2prT5je6ClLiKy9SUVig0in7emKY+rEjmbyA3M/a/K\n"
"kB3TW3/SGpikMNRNr7rqK7dsFCFsaup3+eO7Ed0CgYEA/Jd+l7P5yRWPNfVzArRo\n"
"fI6u3R+8o+rnDSZpZggAxNFguar/B+18qX1YxCO+cY8FSj1inGTtH6+tEN5gPdfN\n"
"h0Y5ZVIeklL/sDDZ21TohKaJBI4wgHBFN64mqEa+sE6GRB36HjBkyq/rv0CT9n0g\n"
"XvLMWUyWxpLslJH0E/LUwycCgYB7ls9NbVtC07RnJvUtJ3Nu/hVhO4mbWBArsE5a\n"
"3BsK4hAT3QEKI2Oo2UrspH3MNU9aYb/pKn9TwoWnCK7R902ypDWhc8gbeES8vORx\n"
"5bmB8318o35a27dbcfDd1fH6ppNcXjTF9n+QCIp8URNBXDy3PD/M1csH/arLdnV3\n"
"wTDmlQKBgQCWtM0e4ZjSFy7C2DZIq7jOqCcL/UWPOCuvOZKLn7Vijpofr4KRg1Na\n"
"8QlASGIi0IDZJItJPHn5ZSvLgexFmOeSMmrsyD0+Q/D8huw9UMvN3K1uCnVfV2hO\n"
"poR6Dj+tV+IrfW3m9obybs8SWrJJJ4dq6qRZeuNmKWa8Bb6QHoOwLQ==\n"
"-----END RSA PRIVATE KEY-----\n";

}

CertificateManager& CertificateManager::instance() {
    static CertificateManager inst;
    return inst;
}

CertificateManager::~CertificateManager() {
    for (auto& [_, ctx] : server_contexts_) {
        if (ctx) SSL_CTX_free(ctx);
    }
    if (client_ctx_) SSL_CTX_free(client_ctx_);
    if (ca_cert_) X509_free(ca_cert_);
    if (ca_key_) EVP_PKEY_free(ca_key_);
}

bool CertificateManager::initialize(const std::string& certs_dir) {
    std::lock_guard<std::mutex> lock(mtx_);
    SSL_library_init();
    OpenSSL_add_all_algorithms();
    SSL_load_error_strings();

    client_ctx_ = SSL_CTX_new(TLS_client_method());
    if (!client_ctx_) return false;
    SSL_CTX_set_verify(client_ctx_, SSL_VERIFY_NONE, nullptr);

    return load_or_generate_ca();
}

bool CertificateManager::load_or_generate_ca() {
    BIO* bio_cert = BIO_new_mem_buf(kEmbeddedCaCert, -1);
    if (bio_cert) {
        ca_cert_ = PEM_read_bio_X509(bio_cert, nullptr, nullptr, nullptr);
        BIO_free(bio_cert);
    }

    BIO* bio_key = BIO_new_mem_buf(kEmbeddedCaKey, -1);
    if (bio_key) {
        ca_key_ = PEM_read_bio_PrivateKey(bio_key, nullptr, nullptr, nullptr);
        BIO_free(bio_key);
    }

    if (ca_cert_ && ca_key_) {
        export_android_cert();
        return true;
    }

    EVP_PKEY_CTX* pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, nullptr);
    if (!pctx) return false;
    if (EVP_PKEY_keygen_init(pctx) <= 0 || EVP_PKEY_CTX_set_rsa_keygen_bits(pctx, 2048) <= 0) {
        EVP_PKEY_CTX_free(pctx);
        return false;
    }
    if (EVP_PKEY_keygen(pctx, &ca_key_) <= 0) {
        EVP_PKEY_CTX_free(pctx);
        return false;
    }
    EVP_PKEY_CTX_free(pctx);

    ca_cert_ = X509_new();
    if (!ca_cert_) return false;

    X509_set_version(ca_cert_, 2);
    ASN1_INTEGER_set(X509_get_serialNumber(ca_cert_), 1);
    X509_gmtime_adj(X509_get_notBefore(ca_cert_), 0);
    X509_gmtime_adj(X509_get_notAfter(ca_cert_), 315360000L);

    X509_set_pubkey(ca_cert_, ca_key_);

    X509_NAME* name = X509_NAME_new();
    X509_NAME_add_entry_by_txt(name, "C", MBSTRING_ASC, (const unsigned char*)"US", -1, -1, 0);
    X509_NAME_add_entry_by_txt(name, "O", MBSTRING_ASC, (const unsigned char*)"mitmproxy", -1, -1, 0);
    X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC, (const unsigned char*)"mitmproxy", -1, -1, 0);
    X509_set_subject_name(ca_cert_, name);
    X509_set_issuer_name(ca_cert_, name);
    X509_NAME_free(name);

    X509V3_CTX ctx;
    X509V3_set_ctx_nodb(&ctx);
    X509V3_set_ctx(&ctx, ca_cert_, ca_cert_, nullptr, nullptr, 0);

    X509_EXTENSION* ext_bc = X509V3_EXT_conf_nid(nullptr, &ctx, NID_basic_constraints, "critical,CA:TRUE");
    if (ext_bc) {
        X509_add_ext(ca_cert_, ext_bc, -1);
        X509_EXTENSION_free(ext_bc);
    }

    X509_EXTENSION* ext_ku = X509V3_EXT_conf_nid(nullptr, &ctx, NID_key_usage, "critical,keyCertSign,cRLSign");
    if (ext_ku) {
        X509_add_ext(ca_cert_, ext_ku, -1);
        X509_EXTENSION_free(ext_ku);
    }

    if (!X509_sign(ca_cert_, ca_key_, EVP_sha256())) return false;

    export_android_cert();
    return true;
}

void CertificateManager::export_android_cert() {
    if (!ca_cert_) return;

    unsigned long hash_old = X509_subject_name_hash_old(ca_cert_);
    unsigned long hash_new = X509_subject_name_hash(ca_cert_);

    char buf_old[32], buf_new[32];
    snprintf(buf_old, sizeof(buf_old), "%08lx.0", hash_old);
    snprintf(buf_new, sizeof(buf_new), "%08lx.0", hash_new);

    android_cert_hash_ = buf_old;
    android_hashes_ = {buf_old, buf_new};

    BIO* bio = BIO_new(BIO_s_mem());
    if (bio) {
        PEM_write_bio_X509(bio, ca_cert_);
        char* pem_data = nullptr;
        long pem_len = BIO_get_mem_data(bio, &pem_data);
        if (pem_data && pem_len > 0) {
            android_cert_pem_ = std::string(pem_data, pem_len);
        }
        BIO_free(bio);
    }
}

CertPair CertificateManager::generate_host_cert(const std::string& hostname) {
    EVP_PKEY* pkey = nullptr;
    EVP_PKEY_CTX* pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, nullptr);
    if (!pctx) return {nullptr, nullptr};
    if (EVP_PKEY_keygen_init(pctx) <= 0 || EVP_PKEY_CTX_set_rsa_keygen_bits(pctx, 2048) <= 0 ||
        EVP_PKEY_keygen(pctx, &pkey) <= 0) {
        EVP_PKEY_CTX_free(pctx);
        return {nullptr, nullptr};
    }
    EVP_PKEY_CTX_free(pctx);

    X509* cert = X509_new();
    if (!cert) {
        EVP_PKEY_free(pkey);
        return {nullptr, nullptr};
    }

    X509_set_version(cert, 2);
    static std::atomic<long> serial{1000};
    ASN1_INTEGER_set(X509_get_serialNumber(cert), serial.fetch_add(1));
    X509_gmtime_adj(X509_get_notBefore(cert), -86400L);
    X509_gmtime_adj(X509_get_notAfter(cert), 31536000L);

    X509_set_pubkey(cert, pkey);

    X509_NAME* subj = X509_NAME_new();
    X509_NAME_add_entry_by_txt(subj, "CN", MBSTRING_ASC, (const unsigned char*)hostname.c_str(), -1, -1, 0);
    X509_NAME_add_entry_by_txt(subj, "O", MBSTRING_ASC, (const unsigned char*)"mitmproxy", -1, -1, 0);
    X509_set_subject_name(cert, subj);
    X509_set_issuer_name(cert, X509_get_subject_name(ca_cert_));
    X509_NAME_free(subj);

    X509V3_CTX ctx;
    X509V3_set_ctx_nodb(&ctx);
    X509V3_set_ctx(&ctx, ca_cert_, cert, nullptr, nullptr, 0);

    X509_EXTENSION* ext_bc = X509V3_EXT_conf_nid(nullptr, &ctx, NID_basic_constraints, (char*)"CA:FALSE");
    if (ext_bc) {
        X509_add_ext(cert, ext_bc, -1);
        X509_EXTENSION_free(ext_bc);
    }

    X509_EXTENSION* ext_ku = X509V3_EXT_conf_nid(nullptr, &ctx, NID_key_usage, (char*)"digitalSignature,keyEncipherment");
    if (ext_ku) {
        X509_add_ext(cert, ext_ku, -1);
        X509_EXTENSION_free(ext_ku);
    }

    X509_EXTENSION* ext_eku = X509V3_EXT_conf_nid(nullptr, &ctx, NID_ext_key_usage, (char*)"serverAuth");
    if (ext_eku) {
        X509_add_ext(cert, ext_eku, -1);
        X509_EXTENSION_free(ext_eku);
    }

    std::string alt_name = "DNS:" + hostname;
    X509_EXTENSION* ext_san = X509V3_EXT_conf_nid(nullptr, &ctx, NID_subject_alt_name, (char*)alt_name.c_str());
    if (ext_san) {
        X509_add_ext(cert, ext_san, -1);
        X509_EXTENSION_free(ext_san);
    }

    if (!X509_sign(cert, ca_key_, EVP_sha256())) {
        X509_free(cert);
        EVP_PKEY_free(pkey);
        return {nullptr, nullptr};
    }

    return {cert, pkey};
}

SSL_CTX* CertificateManager::get_server_context(const std::string& hostname) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto it = server_contexts_.find(hostname);
    if (it != server_contexts_.end()) {
        return it->second;
    }

    SSL_CTX* ctx = SSL_CTX_new(TLS_server_method());
    if (!ctx) return nullptr;

    SSL_CTX_set_options(ctx, SSL_OP_ALL | SSL_OP_NO_SSLv2 | SSL_OP_NO_SSLv3);

    auto [cert, pkey] = generate_host_cert(hostname);
    if (!cert || !pkey) {
        SSL_CTX_free(ctx);
        return nullptr;
    }

    SSL_CTX_use_certificate(ctx, cert);
    SSL_CTX_use_PrivateKey(ctx, pkey);
    SSL_CTX_add_extra_chain_cert(ctx, ca_cert_);
    X509_up_ref(ca_cert_);

    X509_free(cert);
    EVP_PKEY_free(pkey);

    server_contexts_[hostname] = ctx;
    return ctx;
}

SSL_CTX* CertificateManager::get_client_context() {
    return client_ctx_;
}

TlsConnection::TlsConnection(SOCKET sock, SSL_CTX* ctx, bool is_server)
    : sock_(sock), is_server_(is_server) {
    ssl_ = SSL_new(ctx);
    if (ssl_) {
        SSL_set_fd(ssl_, static_cast<int>(sock_));
    }
}

TlsConnection::~TlsConnection() {
    close();
}

bool TlsConnection::handshake() {
    if (!ssl_) return false;
    int ret = is_server_ ? SSL_accept(ssl_) : SSL_connect(ssl_);
    return (ret == 1);
}

std::string TlsConnection::get_last_error() const {
    if (!ssl_) return "SSL pointer is null";
    unsigned long err = ERR_get_error();
    if (err == 0) return "Connection reset or closed during handshake";
    char buf[256];
    ERR_error_string_n(err, buf, sizeof(buf));
    return std::string(buf);
}

int TlsConnection::read(void* buf, int num) {
    if (!ssl_) return -1;
    return SSL_read(ssl_, buf, num);
}

int TlsConnection::write(const void* buf, int num) {
    if (!ssl_) return -1;
    return SSL_write(ssl_, buf, num);
}

bool TlsConnection::read_all(std::vector<uint8_t>& out, size_t expected_len) {
    out.resize(expected_len);
    size_t total = 0;
    while (total < expected_len) {
        int n = read(out.data() + total, static_cast<int>(expected_len - total));
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

std::string TlsConnection::read_http_header() {
    std::string header;
    char c = 0;
    while (read(&c, 1) == 1) {
        header.push_back(c);
        if (header.size() >= 4 &&
            header.substr(header.size() - 4) == "\r\n\r\n") {
            break;
        }
    }
    return header;
}

void TlsConnection::close() {
    if (ssl_) {
        SSL_shutdown(ssl_);
        SSL_free(ssl_);
        ssl_ = nullptr;
    }
}

}
