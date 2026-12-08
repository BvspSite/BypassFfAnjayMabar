#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <cstdint>

namespace tenzobypass {

struct HttpRequest {
    std::string method;
    std::string path;
    std::string version = "HTTP/1.1";
    std::vector<std::pair<std::string, std::string>> headers;
    std::vector<uint8_t> body;

    std::string get_header(const std::string& name) const {
        for (const auto& [k, v] : headers) {
            if (_stricmp(k.c_str(), name.c_str()) == 0) return v;
        }
        return "";
    }

    void set_header(const std::string& name, const std::string& val) {
        for (auto& [k, v] : headers) {
            if (_stricmp(k.c_str(), name.c_str()) == 0) {
                v = val;
                return;
            }
        }
        headers.emplace_back(name, val);
    }

    void remove_header(const std::string& name) {
        headers.erase(
            std::remove_if(headers.begin(), headers.end(), [&](const auto& pair) {
                return _stricmp(pair.first.c_str(), name.c_str()) == 0;
            }),
            headers.end()
        );
    }

    std::vector<uint8_t> serialize() const {
        std::ostringstream oss;
        oss << method << " " << path << " " << version << "\r\n";
        for (const auto& [k, v] : headers) {
            oss << k << ": " << v << "\r\n";
        }
        oss << "\r\n";
        std::string head = oss.str();

        std::vector<uint8_t> out(head.begin(), head.end());
        out.insert(out.end(), body.begin(), body.end());
        return out;
    }
};

struct HttpResponse {
    int status_code = 200;
    std::string status_text = "OK";
    std::string version = "HTTP/1.1";
    std::vector<std::pair<std::string, std::string>> headers;
    std::vector<uint8_t> body;

    std::string get_header(const std::string& name) const {
        for (const auto& [k, v] : headers) {
            if (_stricmp(k.c_str(), name.c_str()) == 0) return v;
        }
        return "";
    }

    void set_header(const std::string& name, const std::string& val) {
        for (auto& [k, v] : headers) {
            if (_stricmp(k.c_str(), name.c_str()) == 0) {
                v = val;
                return;
            }
        }
        headers.emplace_back(name, val);
    }

    void remove_header(const std::string& name) {
        headers.erase(
            std::remove_if(headers.begin(), headers.end(), [&](const auto& pair) {
                return _stricmp(pair.first.c_str(), name.c_str()) == 0;
            }),
            headers.end()
        );
    }

    std::vector<uint8_t> serialize() const {
        std::ostringstream oss;
        oss << version << " " << status_code << " " << status_text << "\r\n";
        for (const auto& [k, v] : headers) {
            oss << k << ": " << v << "\r\n";
        }
        oss << "\r\n";
        std::string head = oss.str();

        std::vector<uint8_t> out(head.begin(), head.end());
        out.insert(out.end(), body.begin(), body.end());
        return out;
    }

    static HttpResponse make(int code, const std::string& text, const std::vector<uint8_t>& b, const std::string& content_type = "text/plain") {
        HttpResponse resp;
        resp.status_code = code;
        resp.status_text = text;
        resp.headers.emplace_back("Content-Type", content_type);
        resp.headers.emplace_back("Content-Length", std::to_string(b.size()));
        resp.headers.emplace_back("Connection", "close");
        resp.body = b;
        return resp;
    }

    static HttpResponse make(int code, const std::string& text, const std::string& b, const std::string& content_type = "text/plain") {
        std::vector<uint8_t> bytes(b.begin(), b.end());
        return make(code, text, bytes, content_type);
    }
};

}

