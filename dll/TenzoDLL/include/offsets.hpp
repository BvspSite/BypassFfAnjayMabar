#pragma once

#include <cstdint>

namespace offsets {

struct GameFacade {
    static constexpr uintptr_t kStaticPointer = 0xA342EFC;
    static constexpr uintptr_t kStaticFallback = 0xA986E9C;
    static constexpr uintptr_t kStaticFields = 0x5C;

    static constexpr uintptr_t kIsPcClient = 0x2C;      // IsPCClient
    static constexpr uintptr_t kIsEmulatorPool = 0x116; // IsEmulatorPool
    static constexpr uintptr_t kEmulatorChecked = 0x277;// m_EmulatorChecked
    static constexpr uintptr_t kIsEmulator = 0x278;     // m_IsEmulator
};

}
