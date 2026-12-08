#pragma once

#include <Windows.h>
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <unordered_map>
#include <shared_mutex>
#include <type_traits>

class Memory {
public:
    using PGMPhysReadFunc = int(__cdecl*)(void*, uintptr_t, void*, size_t);
    using VMMGetCpuByIdFunc = void*(__cdecl*)(void*, int);
    using PGMPhysGCPtr2GCPhysFunc = int(__cdecl*)(void*, uintptr_t, uintptr_t*);
    using PGMPhysSimpleWriteGCPhysFunc = int(__cdecl*)(void*, uintptr_t, const void*, size_t);

    inline static void* s_vm_ptr = nullptr;
    inline static void* s_pvm_addr = nullptr;
    inline static void* s_cpu_addr = nullptr;

    inline static PGMPhysReadFunc s_og_phys_read = nullptr;
    inline static VMMGetCpuByIdFunc s_og_cpu = nullptr;
    inline static PGMPhysGCPtr2GCPhysFunc s_og_cast = nullptr;
    inline static PGMPhysSimpleWriteGCPhysFunc s_og_write = nullptr;

    inline static std::unordered_map<uintptr_t, uintptr_t> s_page_cache;
    inline static std::shared_mutex s_cache_mutex;

    static constexpr uint32_t kMaxCpu = 4U;
    static constexpr uintptr_t kMinValidAddress = 0x1000;

    static int __cdecl HookedPGMPhysRead(void* pVM, uintptr_t GCPhys, void* pvBuf, size_t cbRead);
    static void Initialize(void* pVM);
    static void ClearCache();

    static bool Convert(uintptr_t address, uintptr_t& phys);
    static bool ReadPhys(uintptr_t phys, void* buf, size_t size);
    static bool WritePhys(uintptr_t phys, const void* buf, size_t size);

    template<typename T>
    static T Read(uintptr_t address) {
        static_assert(std::is_trivially_copyable_v<T>);
        T result{};
        Read(address, result);
        return result;
    }

    template<typename T>
    static bool Read(uintptr_t address, T& out) {
        static_assert(std::is_trivially_copyable_v<T>);
        uintptr_t phys = 0;
        if (!Convert(address, phys)) return false;
        return ReadPhys(phys, &out, sizeof(T));
    }

    template<typename T>
    static bool Write(uintptr_t address, const T& value) {
        static_assert(std::is_trivially_copyable_v<T>);
        uintptr_t phys = 0;
        if (!Convert(address, phys)) return false;
        return WritePhys(phys, &value, sizeof(T));
    }

    static bool ReadBuffer(uintptr_t address, void* buffer, size_t size);
    static bool WriteBuffer(uintptr_t address, const void* buffer, size_t size);

    static std::string ReadString(uintptr_t address, size_t max_len = 128);
    static std::string ReadIl2cppString(uintptr_t address, size_t max_chars = 128);
};
