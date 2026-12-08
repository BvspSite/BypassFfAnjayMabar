#pragma once

#include <cstdint>
#include <atomic>
#include <string>

class Enforcer {
public:
    static Enforcer& Instance() {
        static Enforcer s_instance;
        return s_instance;
    }

    void Start();
    void Stop();
    bool IsRunning() const { return m_running.load(); }

    void SetModuleBase(uintptr_t base) { m_module_base = base; }
    uintptr_t GetModuleBase() const { return m_module_base; }

private:
    Enforcer() = default;
    ~Enforcer() { Stop(); }

    void WorkerLoop();
    uintptr_t ResolveModuleBase();

    std::atomic<bool> m_running = false;
    uintptr_t m_module_base = 0;
};

