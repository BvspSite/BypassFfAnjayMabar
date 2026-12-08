#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <iostream>
#include <fstream>
#include <string>
#include <mutex>
#include <windows.h>

namespace tenzobypass {

class Logger {
public:
    static void init() {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD dwMode = 0;
        GetConsoleMode(hOut, &dwMode);
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, dwMode);
    }

    static void success(const std::string& msg) {
        log("[+] " + msg, "\033[92m[+]\033[0m " + msg);
    }

    static void error(const std::string& msg) {
        log("[!] " + msg, "\033[91m[!]\033[0m " + msg);
    }

    static void warning(const std::string& msg) {
        log("[-] " + msg, "\033[93m[-]\033[0m " + msg);
    }

    static void info(const std::string& msg) {
        log("[*] " + msg, "\033[96m[*]\033[0m " + msg);
    }

    static void proxy(const std::string& msg) {
        log("[PROXY] " + msg, "\033[93m[PROXY]\033[0m " + msg);
    }

private:
    static std::string get_log_file_path() {
        char buf[MAX_PATH] = {0};
        GetModuleFileNameA(NULL, buf, MAX_PATH);
        std::string p(buf);
        size_t slash = p.find_last_of("\\/");
        if (slash != std::string::npos) {
            return p.substr(0, slash) + "\\tenzobypass_log.txt";
        }
        return "tenzobypass_log.txt";
    }

    static void log(const std::string& raw, const std::string& formatted) {
        static std::mutex mtx;
        std::lock_guard<std::mutex> lock(mtx);
        static std::string path = get_log_file_path();
        std::ofstream ofs(path, std::ios::app);
        if (ofs.is_open()) {
            ofs << raw << "\n";
            ofs.flush();
        }
        std::cout << formatted << std::endl;
    }
};

}
