#pragma once

#include <include/memory.hpp>

class MemoryManager {
public:
    static MemoryManager& Instance() {
        static MemoryManager s_instance;
        return s_instance;
    }

    bool Initialize();
    void Shutdown();
    bool IsInitialized() const { return m_initialized; }

private:
    MemoryManager() = default;
    ~MemoryManager() { Shutdown(); }

    bool m_initialized = false;
};

