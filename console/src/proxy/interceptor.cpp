#include "tenzobypass/proxy/interceptor.hpp"
#include "tenzobypass/crypto/crypto.hpp"
#include "tenzobypass/proto/proto.hpp"
#include "tenzobypass/ui/logger.hpp"
#include <iostream>
#include <sstream>
#include <regex>

namespace tenzobypass {

static const std::string hardcoded_major_hex = "da576b1f83436e662c369f7fb92a273207f16f52cd596711a845d20ac9b21c63231c3780da39d66a620901e7eef0705b8bc5a008d197f4e67c77c9c510dc1c3cd1aabdaf37bde4fad8df68947799437d06021a8a43fdffef10975b373e1d853644f36f2e7657c5ffd30f6103b1937e2308dac2afa0267ec9c916e1b26f08e67c18a3ac4cf71f4fe9ccc9716daec6faf58c718807909e03a9dfae4ead7591b3c80148aef2d619ceb94fe3607cf6e24754484c26765060faf08529082cd17e38dbd41acb46cedd2bc0aa3c7654c5b466364b76a3495fc6c66fd80d8f4dc90bdefb55f6f36e60e16ead6e1f130c77e1e593e4395a9483954020b9771fe519fd795c9fe3bff8eae28bc84b4ea7abbf47b673d9c480aedcb8a108dc9767fda71086c02ab2e1e91d81b702ae416d97ffb3fbedf0d059dd3c14ed4147bf4a2bfbea7b9e119523e2544ede6a7e98590e3868c2e35fa4363914e55b5ca9a1251da6f741a8046e39c9217fd2feb2e4c17186b9e7f55520a5aba27d006f590c1d0eecf8f6e9a4c4b8dc0e78d80789f5efba61714f4939d17e3a91f80edee57e0db6d8ac8e737851038df103891f94bb54e45f500f9a005945f47061f87e7ed0e1d1f812085c581329e6fda542ea9f86373133b775a7e93af9839ec31d8bbe72995359f1fb7d354f92de9b0227691e90ccd4678e1e9416e46fd587cddc58efb2f239bb86f6ac3c50e3cb79b3a4960f481b3386f512f93c7c032772c15ffb3ec9948b9d5aa8a62dccc4c4d9a73f5fee9be86db1fb163b00b0f9a005a60f44830d8f915e730b982bb253cd3b75efc267471184d9f9db91c2cdb8567879fa471d7123638eb524e3778cc6beed2b3c13a1206f39b7e7754cc295f632b0dca19d1047ec93aa2ee3f1d654fe898a2b6eea3cd5e7587f7351b22ba915faa0dcdf021de35c81733d2253b3534b5576fde050385bfa8300f1404a21cd69c07eb289ecdfb1d94088c6eac512283606f364030c786080082e24bf2f0ea6d0b5a0166986eb805d232452c5fabf03c7098edd08bca9d67877d903999936adcd1c428e984287a40f597dcc2c444bdcb15878f508567741779d1fac5bb3f7f19cc19b1c8e6f94e5aa36b72827456c6882edc76cdf08e9f4b0cfdc8cd06bb564f3c3e0e3c0dca7bfbec9d96965c8763a8d4df745d8584b9362a6af0e6e8ac6cc72296c33bade021ca940c13dcb3549526142dd0a1feb0ad8eb861c6142d76fa1470c8f2f3170bda47d7f1b84152056d2604c6c62fa8953ac274fac937a70c9bcc19ea7bd218b8c2f597f179c686a52ba45636d8db0f6c8327ee73214b824325dc5fa6a44aad054bb196f1ee4aeb15e9382d3ac911eb6eaa7618fb971cab60367640f747944083d3b80885fbc0e1629b7753fd95bc7a2fa672d3018278ecd7e1e17bb53da5a22b18ccd632705d48cbece865ba9289e49781469342b3bea9af6f37473d35d0f7cd3a5548b7980c73b59f406afcdb3361de16bc8dbf0bc505525922f9cbefbf3c6448396d32933bd822a1262f08b412cd89e9a7b37794ea9a5abb34711ffc5a5cb9e526b09cf22d7287f7b4a336428bb1c7270ba46e8f6ee08fedf8273282b2498e96039b7937ac611df4d56f9ba639651bb711b57e6bb80293c4cac80f8e041f88223d79dcdc647e7326fd51de5141522db488b30615bb7781cdb75b8682baa974419748a248e67b7";
static const std::string hardcoded_login_hex = "da576b1f83436e662c369f7fb92a273207f16f52cd596711a845d20ac9b21c63231c3780da39d66a620901e7eef0705b8bc5a008d197f4e67c77c9c510dc1c3cd1aabdaf37bde4fad8df68947799437d06021a8a43fdffef10975b373e1d853644f36f2e7657c5ffd30f6103b1937e2308dac2afa0267ec9c916e1b26f08e67c18a3ac4cf71f4fe9ccc9716daec6faf58c718807909e03a9dfae4ead7591b3c80148aef2d619ceb94fe3607cf6e24754484c26765060faf08529082cd17e38dbd41acb46cedd2bc0aa3c7654c5b466364b76a3495fc6c66fd80d8f4dc90bdefb55f6f36e60e16ead6e1f130c77e1e593e4395a9483954020b9771fe519fd795c9fe3bff8eae28bc84b4ea7abbf47b673d9c480aedcb8a108dc9767fda71086c02ab2e1e91d81b702ae416d97ffb3fbedf0d059dd3c14ed4147bf4a2bfbea7b9e119523e2544ede6a7e98590e3868c2e35fa4363914e55b5ca9a1251da6f741a8046e39c9217fd2feb2e4c17186b9e7f55520a5aba27d006f590c1d0eecf8f6e9a4c4b8dc0e78d80789f5efba61714f4939d17e3a91f80edee57e0db6d8ac8e737851038df103891f94bb54e45f500f9a005945f47061f87e7ed0e1d1f812085c581329e6fda542ea9f86373133b775a7e93af9839ec31d8bbe72995359f1fb7d354f92de9b0227691e90ccd4678e1e9416e46fd587cddc58efb2f239bb86f6ac3c50e3cb79b3a4960f481b3386f512f93c7c032772c15ffb3ec9948b9d5aa8a62dccc4c4d9a73f5fee9be86db1fb163b00b0f9a005a60f44830d8f915e730b982bb253cd3b75efc267471184d9f9db91c2cdb8567879fa471d7123638eb524e3778cc6beed2b3c13a1206f39b7e7754cc295f632b0dca19d1047ec93aa2ee3f1d654fe898a2b6eea3cd5e7587f7351b22ba915faa0dcdf021de35c81733d2253b3534b5576fde050385bfa8300f1404a21cd69c07eb289ecdfb1d94088c6eac512283606f364030c786080082e24bf2f0ea6d0b5a0166986eb805d232452c5fabf03c7098edd08bca9d67877d903999936adcd1c428e984287a40f597dcc2c444bdcb15878f508567741779d1fac5bb3f7f19cc19b1c8e6f94e5aa36b72827456c6882edc76cdf08e9f4b0cfdc8cd06bd1df87ed1cc4621b5ca6c9e51dd6fdb0d4ff8f4daab2bfb10cb3331b02fea0d7f8f13aa1afe763ce2ad4612927a9a6c2e85b7dff09639988ca3262a3d01f15372cef756b02f2188a5c477585cfad64fa88e86720ab5899cdd2d9347953ce93f20c016c43b966b1f4446cec14bbce111365f5f0ceeb44633e11b67076510cc20ba467f6ee6c2a017b647b54fcb8d247987226a9802084bb5ddb7fb4e168230bcbc4e26fca5dde6290c0c7bbf52e2acce47f58e0a8e2f40bb6f7ae1ad9edf6515294a222d82707104b0b4f95085b8d312b8596139dbe6bed0a8101907cd3815ea0393502b39a8abf5d8fb65cf5538d2656183b2a2173d7aefd2204d26d2729a76b036f737d09a10bbc7e751a932205dd620a98fef96657bcfda17e5f96d24904d815515482c7c2e1f12e26a36ad41616d7597367997f8ba8187b3dd102e7e20eb8fee6b06d1bdca13b6c1c5aeb6b0da32d1ba320d0a69771bb7240a80ecd357a9ee8c58d4143d1e0d8517a9a313bc75824436c9f0782226f0a4a29233e67d8560ddbcefc6dd17c130b28e017d6d94d6a49";

struct InterceptSession {
    std::string uid;
    std::string access_token;
    std::string open_id;
    std::string client_version;
    std::string release_version;
    std::string server_region;
    std::string main_active_platform;
};

static std::string extract_tls_sni(const uint8_t* data, size_t len) {
    if (len < 5 || data[0] != 0x16) return "";
    size_t pos = 5;
    if (pos >= len || data[pos] != 0x01) return "";
    pos += 4;
    pos += 34;
    if (pos >= len) return "";
    uint8_t session_id_len = data[pos++];
    pos += session_id_len;
    if (pos + 2 > len) return "";
    uint16_t cipher_len = (data[pos] << 8) | data[pos + 1];
    pos += 2 + cipher_len;
    if (pos >= len) return "";
    uint8_t comp_len = data[pos++];
    pos += comp_len;
    if (pos + 2 > len) return "";
    uint16_t ext_total_len = (data[pos] << 8) | data[pos + 1];
    pos += 2;
    size_t ext_end = pos + ext_total_len;
    if (ext_end > len) ext_end = len;

    while (pos + 4 <= ext_end) {
        uint16_t ext_type = (data[pos] << 8) | data[pos + 1];
        uint16_t ext_len = (data[pos + 2] << 8) | data[pos + 3];
        pos += 4;
        if (ext_type == 0x0000) {
            if (pos + 2 > ext_end) return "";
            pos += 2;
            if (pos >= ext_end) return "";
            uint8_t name_type = data[pos++];
            if (name_type == 0 && pos + 2 <= ext_end) {
                uint16_t name_len = (data[pos] << 8) | data[pos + 1];
                pos += 2;
                if (pos + name_len <= ext_end) {
                    return std::string(reinterpret_cast<const char*>(&data[pos]), name_len);
                }
            }
            return "";
        }
        pos += ext_len;
    }
    return "";
}

static bool is_target_host(const std::string& host) {
    if (host.empty()) return false;

    if (host.find("appsflyer") != std::string::npos) return false;
    if (host.find("googleapis.com") != std::string::npos) return false;
    if (host.find("google.com") != std::string::npos) return false;
    if (host.find("facebook.com") != std::string::npos) return false;
    if (host.find("vk.ru") != std::string::npos || host.find("vk.com") != std::string::npos) return false;
    if (host.find("gvt1.com") != std::string::npos) return false;
    if (host.find("dl.castle") != std::string::npos) return false;
    if (host.find("dl-bs.") != std::string::npos) return false;
    if (host.find("dl.cdn.") != std::string::npos) return false;
    if (host.rfind("dl.", 0) == 0 || host.find(".dl.") != std::string::npos || host.find("dl-") != std::string::npos) return false;

    if (host.find("ppmainecoonghj.com") != std::string::npos) return true;
    if (host.find("loginbp") != std::string::npos) return true;
    if (host.find("clientbp") != std::string::npos) return true;
    if (host.find("ggblueshark.com") != std::string::npos) return true;
    if (host.find("ffmmsdk") != std::string::npos) return true;
    if (host.find("freefiremobile.com") != std::string::npos) return true;
    if (host.find("garena.com") != std::string::npos) return true;
    if (host.find("ff.garena.com") != std::string::npos) return true;
    if (host.find("freefire.com") != std::string::npos) return true;
    if (host.find("100067") != std::string::npos) return true;
    if (host.find("garenanow.com") != std::string::npos) return true;
    if (host.find("beetalkmobile.com") != std::string::npos) return true;
    if (host.find("freefireind.in") != std::string::npos) return true;
    if (host.find("akamaihd.net") != std::string::npos) return true;
    if (host.find("top4top.io") != std::string::npos) return true;
    if (host.find("ibb.co") != std::string::npos) return true;
    if (host.find("ggpolarbear.com") != std::string::npos) return true;
    if (host.find("ggwhitehawk.com") != std::string::npos) return true;
    if (host.find("wildflamestudio.com") != std::string::npos) return true;
    if (host.find("dts.freefireth") != std::string::npos) return true;
    if (host.find("httpbin.org") != std::string::npos) return true;
    if (host.find("127.0.0.1") != std::string::npos || host.find("localhost") != std::string::npos) return true;
    return false;
}

static std::vector<uint8_t> generate_splash_proto() {
    ProtoMessage inner_banner1;
    inner_banner1.set_bytes(1, CrEaTe_VarianT(10, 75));
    inner_banner1.set_string(2, "default");
    inner_banner1.set_varint(3, 1121);
    inner_banner1.set_string(4, "WELCOME BANNER");
    inner_banner1.set_varint(5, 230152512);
    inner_banner1.set_varint(6, 1747965600);
    inner_banner1.set_varint(7, 1937324519);
    inner_banner1.set_string(10, "https://discord.gg/uuPZS2mY6x");
    inner_banner1.set_varint(17, 1);
    inner_banner1.set_varint(27, 1);
    inner_banner1.set_string(28, "OB52");

    ProtoMessage inner_banner2;
    inner_banner2.set_bytes(1, CrEaTe_VarianT(10, 75));
    inner_banner2.set_string(2, "default");
    inner_banner2.set_varint(3, 2301522512ULL);
    inner_banner2.set_string(4, "BYPASS BANNER");
    inner_banner2.set_varint(5, 2312052512ULL);
    inner_banner2.set_varint(6, 1747965600);
    inner_banner2.set_varint(7, 1937324519);
    inner_banner2.set_string(8, "https://i.ibb.co/Q7bt3qFz/3039d76b-1abc-4c92-b9f5-8ffe1846ed60.jpg");
    inner_banner2.set_string(10, "https://discord.gg/uuPZS2mY6x");
    inner_banner2.set_varint(17, 1);
    inner_banner2.set_string(28, "OB52");

    ProtoMessage sub_msg;
    sub_msg.set_bytes(1, inner_banner1.serialize());
    ProtoField f2;
    f2.field_num = 1;
    f2.wire_type = 2;
    f2.bytes_val = inner_banner2.serialize();
    sub_msg.fields.push_back(f2);

    ProtoMessage root;
    root.set_bytes(2, sub_msg.serialize());
    return root.serialize();
}

static bool parse_http_header_block(const std::string& raw_header, HttpRequest& req) {
    std::istringstream stream(raw_header);
    std::string line;
    if (!std::getline(stream, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();

    std::istringstream line_stream(line);
    line_stream >> req.method >> req.path >> req.version;

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) break;
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string k = line.substr(0, colon);
            std::string v = line.substr(colon + 1);
            while (!v.empty() && v.front() == ' ') v.erase(v.begin());
            req.headers.emplace_back(k, v);
        }
    }
    return true;
}

static bool parse_http_response_block(const std::string& raw_header, HttpResponse& resp) {
    std::istringstream stream(raw_header);
    std::string line;
    if (!std::getline(stream, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();

    std::istringstream line_stream(line);
    line_stream >> resp.version >> resp.status_code;
    std::getline(line_stream, resp.status_text);
    if (!resp.status_text.empty() && resp.status_text.front() == ' ') resp.status_text.erase(resp.status_text.begin());

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) break;
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string k = line.substr(0, colon);
            std::string v = line.substr(colon + 1);
            while (!v.empty() && v.front() == ' ') v.erase(v.begin());
            resp.headers.emplace_back(k, v);
        }
    }
    return true;
}

static bool read_body_payload(TlsConnection& conn, HttpRequest& req) {
    std::string cl_str = req.get_header("Content-Length");
    std::string te_str = req.get_header("Transfer-Encoding");
    if (!cl_str.empty()) {
        size_t len = std::stoul(cl_str);
        if (len == 0) {
            req.body.clear();
            return true;
        }
        return conn.read_all(req.body, len);
    }
    if (te_str.find("chunked") != std::string::npos) {
        req.body.clear();
        while (true) {
            std::string line;
            char c = 0;
            while (conn.read(&c, 1) == 1) {
                line.push_back(c);
                if (line.size() >= 2 && line.substr(line.size() - 2) == "\r\n") break;
            }
            if (line.empty()) return false;
            size_t chunk_len = std::stoul(line, nullptr, 16);
            if (chunk_len == 0) {
                char dummy[2];
                conn.read(dummy, 2);
                break;
            }
            std::vector<uint8_t> chunk(chunk_len);
            if (!conn.read_all(chunk, chunk_len)) return false;
            req.body.insert(req.body.end(), chunk.begin(), chunk.end());
            char crlf[2];
            conn.read(crlf, 2);
        }
        req.remove_header("Transfer-Encoding");
        req.set_header("Content-Length", std::to_string(req.body.size()));
        return true;
    }
    return true;
}

static bool read_body_payload(TlsConnection& conn, HttpResponse& resp) {
    if (resp.status_code == 204 || resp.status_code == 304 || (resp.status_code >= 100 && resp.status_code < 200)) {
        resp.body.clear();
        return true;
    }

    std::string cl_str = resp.get_header("Content-Length");
    std::string te_str = resp.get_header("Transfer-Encoding");
    if (!cl_str.empty()) {
        size_t len = std::stoul(cl_str);
        if (len == 0) {
            resp.body.clear();
            return true;
        }
        return conn.read_all(resp.body, len);
    }
    if (te_str.find("chunked") != std::string::npos) {
        resp.body.clear();
        while (true) {
            std::string line;
            char c = 0;
            while (conn.read(&c, 1) == 1) {
                line.push_back(c);
                if (line.size() >= 2 && line.substr(line.size() - 2) == "\r\n") break;
            }
            if (line.empty()) return false;
            size_t chunk_len = std::stoul(line, nullptr, 16);
            if (chunk_len == 0) {
                char dummy[2];
                conn.read(dummy, 2);
                break;
            }
            std::vector<uint8_t> chunk(chunk_len);
            if (!conn.read_all(chunk, chunk_len)) return false;
            resp.body.insert(resp.body.end(), chunk.begin(), chunk.end());
            char crlf[2];
            conn.read(crlf, 2);
        }
        resp.remove_header("Transfer-Encoding");
        resp.set_header("Content-Length", std::to_string(resp.body.size()));
        return true;
    }
    std::string conn_header = resp.get_header("Connection");
    if (conn_header.find("close") != std::string::npos) {
        resp.body.clear();
        char buf[4096];
        int n = 0;
        while ((n = conn.read(buf, sizeof(buf))) > 0) {
            resp.body.insert(resp.body.end(), buf, buf + n);
        }
        resp.set_header("Content-Length", std::to_string(resp.body.size()));
        return true;
    }
    return true;
}

ProxyInterceptor::ProxyInterceptor() {
    CertificateManager::instance().initialize();
}

ProxyInterceptor::~ProxyInterceptor() {
    stop();
}

bool ProxyInterceptor::start(const std::string& host, int port, const std::vector<int>& extra_ports) {
    if (running_) return true;
    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);
    running_ = true;

    std::vector<int> all_ports = {port};
    for (int p : extra_ports) {
        if (p != port) all_ports.push_back(p);
    }

    for (int p : all_ports) {
        SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s == INVALID_SOCKET) {
            stop();
            return false;
        }

        int opt = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(static_cast<u_short>(p));
        addr.sin_addr.s_addr = inet_addr(host.c_str());

        if (bind(s, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            closesocket(s);
            stop();
            return false;
        }

        if (listen(s, SOMAXCONN) == SOCKET_ERROR) {
            closesocket(s);
            stop();
            return false;
        }

        listen_sockets_.push_back(s);
        listener_threads_.emplace_back(&ProxyInterceptor::listen_loop, this, s, p);
    }

    return true;
}

void ProxyInterceptor::stop() {
    running_ = false;
    for (SOCKET s : listen_sockets_) {
        closesocket(s);
    }
    listen_sockets_.clear();
    for (auto& t : listener_threads_) {
        if (t.joinable()) t.join();
    }
    listener_threads_.clear();
}

void ProxyInterceptor::listen_loop(SOCKET server_sock, int port) {
    while (running_) {
        sockaddr_in client_addr{};
        int client_len = sizeof(client_addr);
        SOCKET client = accept(server_sock, (sockaddr*)&client_addr, &client_len);
        if (client == INVALID_SOCKET) {
            if (!running_) break;
            continue;
        }
        std::thread(&ProxyInterceptor::handle_client, this, client).detach();
    }
}

void ProxyInterceptor::passthrough_raw(SOCKET client_sock, SOCKET upstream_sock) {
    auto forward_stream = [](SOCKET from, SOCKET to) {
        char buf[8192];
        int r = 0;
        while ((r = recv(from, buf, sizeof(buf), 0)) > 0) {
            if (send(to, buf, r, 0) <= 0) break;
        }
        shutdown(from, SD_BOTH);
        shutdown(to, SD_BOTH);
    };

    std::thread t1(forward_stream, client_sock, upstream_sock);
    std::thread t2(forward_stream, upstream_sock, client_sock);
    if (t1.joinable()) t1.join();
    if (t2.joinable()) t2.join();
    closesocket(client_sock);
    closesocket(upstream_sock);
}

void ProxyInterceptor::handle_client(SOCKET client_sock) {
    char peek_buf[2048];
    int peek_bytes = recv(client_sock, peek_buf, sizeof(peek_buf), MSG_PEEK);
    if (peek_bytes <= 0) {
        closesocket(client_sock);
        return;
    }

    if (static_cast<uint8_t>(peek_buf[0]) == 0x16) {
        if (peek_bytes >= 5) {
            size_t rec_len = 5 + ((static_cast<uint8_t>(peek_buf[3]) << 8) | static_cast<uint8_t>(peek_buf[4]));
            if (rec_len > sizeof(peek_buf)) rec_len = sizeof(peek_buf);
            for (int tries = 0; tries < 15 && static_cast<size_t>(peek_bytes) < rec_len; ++tries) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                int n = recv(client_sock, peek_buf, sizeof(peek_buf), MSG_PEEK);
                if (n > peek_bytes) peek_bytes = n;
            }
        }
        std::string host = extract_tls_sni(reinterpret_cast<const uint8_t*>(peek_buf), peek_bytes);
        if (host.empty()) {
            closesocket(client_sock);
            return;
        }
        process_tunnel(client_sock, host, 443);
        return;
    }

    if (static_cast<uint8_t>(peek_buf[0]) < 32 || static_cast<uint8_t>(peek_buf[0]) > 126) {
        closesocket(client_sock);
        return;
    }

    std::string header_str;
    char c = 0;
    while (recv(client_sock, &c, 1, 0) == 1) {
        header_str.push_back(c);
        if (header_str.size() >= 4 && header_str.substr(header_str.size() - 4) == "\r\n\r\n") break;
    }

    if (header_str.empty()) {
        closesocket(client_sock);
        return;
    }

    HttpRequest initial_req;
    if (!parse_http_header_block(header_str, initial_req)) {
        closesocket(client_sock);
        return;
    }

    if (initial_req.method == "CONNECT") {
        std::string target = initial_req.path;
        size_t colon = target.find(':');
        std::string host = (colon != std::string::npos) ? target.substr(0, colon) : target;
        int port = (colon != std::string::npos) ? std::stoi(target.substr(colon + 1)) : 443;

        std::string resp = "HTTP/1.1 200 Connection Established\r\n\r\n";
        send(client_sock, resp.data(), static_cast<int>(resp.size()), 0);

        process_tunnel(client_sock, host, port);
    } else {
        std::string host = initial_req.get_header("Host");
        if (host.empty()) {
            closesocket(client_sock);
            return;
        }
        size_t colon = host.find(':');
        int port = 80;
        if (colon != std::string::npos) {
            port = std::stoi(host.substr(colon + 1));
            host = host.substr(0, colon);
        }

        std::string cl_str = initial_req.get_header("Content-Length");
        size_t content_len = cl_str.empty() ? 0 : std::stoul(cl_str);
        if (content_len > 0) {
            initial_req.body.resize(content_len);
            recv(client_sock, reinterpret_cast<char*>(initial_req.body.data()), static_cast<int>(content_len), 0);
        }

        if (initial_req.path.rfind("http://", 0) == 0 || initial_req.path.rfind("https://", 0) == 0) {
            size_t slash = initial_req.path.find('/', 8);
            if (slash != std::string::npos) {
                initial_req.path = initial_req.path.substr(slash);
            } else {
                initial_req.path = "/";
            }
        }

        InterceptSession session;
        std::vector<uint8_t> direct_reply = handle_request(host, initial_req, &session);
        if (!direct_reply.empty()) {
            send(client_sock, reinterpret_cast<const char*>(direct_reply.data()), static_cast<int>(direct_reply.size()), 0);
            closesocket(client_sock);
            return;
        }

        SOCKET upstream = connect_upstream(host, port);
        if (upstream == INVALID_SOCKET) {
            closesocket(client_sock);
            return;
        }

        initial_req.set_header("Accept-Encoding", "identity");
        auto forwarded = initial_req.serialize();
        send(upstream, reinterpret_cast<const char*>(forwarded.data()), static_cast<int>(forwarded.size()), 0);

        std::string resp_header;
        while (recv(upstream, &c, 1, 0) == 1) {
            resp_header.push_back(c);
            if (resp_header.size() >= 4 && resp_header.substr(resp_header.size() - 4) == "\r\n\r\n") break;
        }

        HttpResponse resp;
        if (parse_http_response_block(resp_header, resp)) {
            std::string resp_cl = resp.get_header("Content-Length");
            size_t rlen = resp_cl.empty() ? 0 : std::stoul(resp_cl);
            if (rlen > 0) {
                resp.body.resize(rlen);
                recv(upstream, reinterpret_cast<char*>(resp.body.data()), static_cast<int>(rlen), 0);
            }
            handle_response(initial_req, resp, &session);
            auto fresp = resp.serialize();
            send(client_sock, reinterpret_cast<const char*>(fresp.data()), static_cast<int>(fresp.size()), 0);
        }

        closesocket(upstream);
        closesocket(client_sock);
    }
}

SOCKET ProxyInterceptor::connect_upstream(const std::string& host, int port) {
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    std::string port_str = std::to_string(port);
    if (getaddrinfo(host.c_str(), port_str.c_str(), &hints, &res) != 0 || !res) return INVALID_SOCKET;

    SOCKET s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == INVALID_SOCKET) {
        freeaddrinfo(res);
        return INVALID_SOCKET;
    }

    if (connect(s, res->ai_addr, static_cast<int>(res->ai_addrlen)) != 0) {
        closesocket(s);
        freeaddrinfo(res);
        return INVALID_SOCKET;
    }

    freeaddrinfo(res);
    return s;
}

void ProxyInterceptor::process_tunnel(SOCKET client_sock, const std::string& target_host, int target_port) {
    if (!is_target_host(target_host)) {
        SOCKET upstream_sock = connect_upstream(target_host, target_port);
        if (upstream_sock == INVALID_SOCKET) {
            closesocket(client_sock);
            return;
        }
        passthrough_raw(client_sock, upstream_sock);
        return;
    }

    SSL_CTX* server_ctx = CertificateManager::instance().get_server_context(target_host);
    if (!server_ctx) {
        closesocket(client_sock);
        return;
    }

    TlsConnection client_tls(client_sock, server_ctx, true);
    if (!client_tls.handshake()) {
        Logger::error("TLS client handshake failed for " + target_host + ": " + client_tls.get_last_error());
        closesocket(client_sock);
        return;
    }

    SOCKET upstream_sock = connect_upstream(target_host, target_port);
    if (upstream_sock == INVALID_SOCKET) {
        client_tls.close();
        closesocket(client_sock);
        return;
    }

    SSL_CTX* client_ctx = CertificateManager::instance().get_client_context();
    TlsConnection upstream_tls(upstream_sock, client_ctx, false);
    SSL_set_tlsext_host_name(upstream_tls.raw_ssl(), target_host.c_str());

    if (!upstream_tls.handshake()) {
        Logger::error("TLS upstream handshake failed for " + target_host);
        upstream_tls.close();
        closesocket(upstream_sock);
        client_tls.close();
        closesocket(client_sock);
        return;
    }

    InterceptSession session;

    while (running_) {
        std::string req_header = client_tls.read_http_header();
        if (req_header.empty()) break;

        HttpRequest req;
        if (!parse_http_header_block(req_header, req)) {
            break;
        }

        if (req.path.rfind("http://", 0) == 0 || req.path.rfind("https://", 0) == 0) {
            size_t slash = req.path.find('/', 8);
            if (slash != std::string::npos) {
                req.path = req.path.substr(slash);
            } else {
                req.path = "/";
            }
        }

        if (!read_body_payload(client_tls, req)) {
            break;
        }

        std::vector<uint8_t> direct_reply = handle_request(target_host, req, &session);
        if (!direct_reply.empty()) {
            client_tls.write(direct_reply.data(), static_cast<int>(direct_reply.size()));
            continue;
        }

        req.set_header("Accept-Encoding", "identity");
        if (req.get_header("Host").empty()) {
            req.set_header("Host", target_host);
        }
        auto forwarded_req = req.serialize();
        if (upstream_tls.write(forwarded_req.data(), static_cast<int>(forwarded_req.size())) <= 0) {
            break;
        }

        std::string resp_header = upstream_tls.read_http_header();
        if (resp_header.empty()) {
            break;
        }

        HttpResponse resp;
        if (!parse_http_response_block(resp_header, resp)) {
            break;
        }

        if (!read_body_payload(upstream_tls, resp)) {
            break;
        }

        handle_response(req, resp, &session);

        auto forwarded_resp = resp.serialize();
        if (client_tls.write(forwarded_resp.data(), static_cast<int>(forwarded_resp.size())) <= 0) {
            break;
        }
    }

    upstream_tls.close();
    closesocket(upstream_sock);
    client_tls.close();
    closesocket(client_sock);
}

std::vector<uint8_t> ProxyInterceptor::handle_request(const std::string& host, HttpRequest& req, void* conn_state) {
    auto* session = static_cast<InterceptSession*>(conn_state);

    if (req.path.find("/LoginGetSplash") != std::string::npos) {
        Logger::proxy("Intercepted LoginGetSplash on " + host);
        HttpResponse resp;
        resp.status_code = 200;
        resp.status_text = "OK";
        resp.body = generate_splash_proto();
        resp.set_header("Content-Type", "application/octet-stream");
        resp.set_header("Content-Length", std::to_string(resp.body.size()));
        resp.remove_header("Transfer-Encoding");
        resp.remove_header("Content-Encoding");
        splash_seen.store(true);
        return resp.serialize();
    }

    if (req.method == "POST" && req.path.find("/MajorLogin") != std::string::npos) {
        std::vector<uint8_t> decrypted = aes_decrypt(req.body);
        if (!decrypted.empty()) {
            ProtoMessage proto;
            if (proto.parse(decrypted.data(), decrypted.size())) {
                auto is_digits = [](const std::string& s) {
                    if (s.size() <= 5) return false;
                    for (char c : s) {
                        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
                    }
                    return true;
                };

                std::string uid = proto.get_string(1);
                if (!is_digits(uid)) uid = proto.get_string(2);
                if (!is_digits(uid)) uid = proto.get_string(3);
                if (!is_digits(uid)) {
                    uint64_t v1 = proto.get_varint(1);
                    if (v1 > 100000) uid = std::to_string(v1);
                    else {
                        uint64_t v2 = proto.get_varint(2);
                        if (v2 > 100000) uid = std::to_string(v2);
                    }
                }

                std::string timestamp = proto.get_string(3);
                std::string client_version = proto.get_string(7);
                if (client_version.empty()) client_version = "1.132.15";
                std::string access_token = proto.get_string(29);
                std::string open_id = proto.get_string(22);
                std::string server_region = proto.get_string(26);
                if (server_region.empty()) server_region = proto.get_string(2);

                std::string platform_str = proto.get_string(99);
                if (platform_str.empty()) platform_str = proto.get_string(100);
                if (platform_str.empty()) {
                    uint64_t p = proto.get_varint(99);
                    if (p == 0) p = proto.get_varint(100);
                    if (p > 0) platform_str = std::to_string(p);
                }

                session->uid = uid;
                session->access_token = access_token;
                session->open_id = open_id;
                session->client_version = client_version;
                session->server_region = server_region;
                session->main_active_platform = platform_str;

                std::vector<uint8_t> template_bytes = aes_decrypt(hardcoded_major_hex);
                ProtoMessage patched;
                if (patched.parse(template_bytes.data(), template_bytes.size())) {
                    if (!client_version.empty()) patched.set_string(7, client_version);
                    if (!timestamp.empty()) patched.set_string(3, timestamp);
                    if (!access_token.empty()) patched.set_string(29, access_token);
                    if (!open_id.empty()) patched.set_string(22, open_id);
                    if (!platform_str.empty()) {
                        patched.set_string(99, platform_str);
                        patched.set_string(100, platform_str);
                    }
                    std::vector<uint8_t> new_payload = patched.serialize();
                    req.body = aes_encrypt(new_payload);
                    req.set_header("Content-Length", std::to_string(req.body.size()));
                    req.remove_header("Transfer-Encoding");
                    Logger::success("Patched MajorLogin for UID: " + uid);
                    login_seen.store(true);
                }
            }
        }
    } else if (req.method == "POST" && req.path.find("/GetLoginData") != std::string::npos) {
        std::vector<uint8_t> decrypted = aes_decrypt(req.body);
        if (!decrypted.empty()) {
            ProtoMessage proto;
            if (proto.parse(decrypted.data(), decrypted.size())) {
                auto is_digits = [](const std::string& s) {
                    if (s.size() <= 5) return false;
                    for (char c : s) {
                        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
                    }
                    return true;
                };

                std::string uid = proto.get_string(1);
                if (!is_digits(uid)) uid = proto.get_string(2);
                if (!is_digits(uid)) uid = proto.get_string(3);

                std::string timestamp = proto.get_string(3);
                std::string client_version = proto.get_string(7);
                if (client_version.empty()) client_version = "1.132.15";
                std::string access_token = proto.get_string(29);
                std::string open_id = proto.get_string(22);

                session->uid = uid;
                session->access_token = access_token;
                session->open_id = open_id;
                session->client_version = client_version;

                std::vector<uint8_t> template_bytes = aes_decrypt(hardcoded_login_hex);
                ProtoMessage patched;
                if (patched.parse(template_bytes.data(), template_bytes.size())) {
                    if (!client_version.empty()) patched.set_string(7, client_version);
                    if (!timestamp.empty()) patched.set_string(3, timestamp);
                    if (!access_token.empty()) patched.set_string(29, access_token);
                    if (!open_id.empty()) patched.set_string(22, open_id);
                    patched.set_string(99, "0");
                    patched.set_string(100, "0");

                    std::vector<uint8_t> new_payload = patched.serialize();
                    req.body = aes_encrypt(new_payload);
                    req.set_header("Content-Length", std::to_string(req.body.size()));
                    req.remove_header("Transfer-Encoding");
                    Logger::success("Patched GetLoginData for UID: " + uid);
                    login_seen.store(true);
                }
            }
        }
    }

    return {};
}

void ProxyInterceptor::handle_response(const HttpRequest& req, HttpResponse& resp, void* conn_state) {
    if (req.path.find("/GetPlayerHippoRankingInfo") != std::string::npos) {
        resp.status_code = 404;
        resp.status_text = "Not Found";
        std::string body_text = "[00FF00]UID Bypass - WHITELISTED\n\n[FFFFFF]Thanks For Using Our Bypass.\n\n[FFFFFF]Enjoy Your Mobile Lobby. ";
        resp.body.assign(body_text.begin(), body_text.end());
        resp.set_header("Content-Type", "text/plain");
        resp.set_header("Content-Length", std::to_string(resp.body.size()));
        resp.remove_header("Transfer-Encoding");
        resp.remove_header("Content-Encoding");
    } else if (req.path.find("/LoginGetSplash") != std::string::npos) {
        resp.status_code = 200;
        resp.status_text = "OK";
        resp.body = generate_splash_proto();
        resp.set_header("Content-Type", "application/octet-stream");
        resp.set_header("Content-Length", std::to_string(resp.body.size()));
        resp.remove_header("Transfer-Encoding");
        resp.remove_header("Content-Encoding");
        splash_seen.store(true);
    } else if (req.path.find("live/ver.php") != std::string::npos && Config::Updating) {
        resp.status_code = 200;
        resp.status_text = "OK";
        std::string maint = "{\"code\":2,\"is_server_open\":false,\"billboard_msg\":\"[FF0000]UID Bypass [FFD700]is currently undergoing scheduled maintenance. [00FF00]Please try again shortly.\"}";
        resp.body.assign(maint.begin(), maint.end());
        resp.set_header("Content-Type", "application/json");
        resp.set_header("Content-Length", std::to_string(resp.body.size()));
        resp.remove_header("Transfer-Encoding");
        resp.remove_header("Content-Encoding");
    }
}

}
