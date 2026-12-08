#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace tenzobypass {

struct Config {
    static inline const std::vector<uint8_t> AES_KEY = {89,103,38,116,99,37,68,69,117,104,54,37,90,99,94,56};
    static inline const std::vector<uint8_t> AES_IV  = {54,111,121,90,68,114,50,50,69,51,121,99,104,106,77,37};

    static inline const std::string LISTEN_HOST = "0.0.0.0";
    static inline const int LISTEN_PORT = 2010;
    static inline const std::vector<int> EXTRA_PROXY_PORTS = {2098};

    static inline bool Updating = false;
    static inline bool FreeBypass = true;
    static inline bool IsDebug = false;

    static inline const std::string CERTS_DIR = "certs";
    static inline const std::string CA_CERT_FILE = "certs/mitmproxy-ca-cert.pem";
    static inline const std::string CA_KEY_FILE = "certs/mitmproxy-ca.pem";
    static inline const std::string SESSION_FILE = "session.json";
    static inline const std::string WHITELIST_FILE = "whitelist_data.json";

    static inline const std::string DISCORD_WEBHOOK_URL = "";
};

}

