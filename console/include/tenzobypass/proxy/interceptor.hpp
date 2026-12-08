#pragma once
#include <string>
#include <vector>
#include <atomic>
#include <thread>
#include <winsock2.h>
#include "tenzobypass/net/tls.hpp"
#include "tenzobypass/proxy/http_framing.hpp"

namespace tenzobypass {

class ProxyInterceptor {
public:
    ProxyInterceptor();
    ~ProxyInterceptor();

    bool start(const std::string& host, int port, const std::vector<int>& extra_ports = {});
    void stop();
    bool is_running() const { return running_; }

    static inline std::atomic<bool> splash_seen{false};
    static inline std::atomic<bool> login_seen{false};

private:
    void listen_loop(SOCKET server_sock, int port);
    void handle_client(SOCKET client_sock);
    void process_tunnel(SOCKET client_sock, const std::string& target_host, int target_port);
    void passthrough_raw(SOCKET client_sock, SOCKET upstream_sock);

    std::vector<uint8_t> handle_request(const std::string& host, HttpRequest& req, void* conn_state);
    void handle_response(const HttpRequest& req, HttpResponse& resp, void* conn_state);

    SOCKET connect_upstream(const std::string& host, int port);

    std::atomic<bool> running_{false};
    std::vector<SOCKET> listen_sockets_;
    std::vector<std::thread> listener_threads_;
};

}
