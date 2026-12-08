#include <include/memory.hpp>
#include <algorithm>

static const volatile uint8_t kVmmPageTag[16] = {
    0xC3, 0xC2, 0xD1, 0x87, 0x9D, 0x87, 0xD3, 0xC2,
    0xC9, 0xDD, 0xC8, 0xF8, 0xC6, 0xC8, 0xCC, 0xCE
};

static bool SafeCastInvocation(Memory::PGMPhysGCPtr2GCPhysFunc func, void* cpu, uintptr_t address, uintptr_t* outPhys) {
    __try {
        return func(cpu, address, outPhys) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

int __cdecl Memory::HookedPGMPhysRead(void* pVM, uintptr_t GCPhys, void* pvBuf, size_t cbRead) {
    if (!s_vm_ptr && pVM) {
        s_vm_ptr = pVM;
    }
    return s_og_phys_read(pVM, GCPhys, pvBuf, cbRead);
}

void Memory::Initialize(void* pVM) {
    s_pvm_addr = pVM;
    if (s_og_cpu && pVM) {
        s_cpu_addr = s_og_cpu(pVM, 0);
    }
    ClearCache();
}

void Memory::ClearCache() {
    std::unique_lock<std::shared_mutex> lock(s_cache_mutex);
    s_page_cache.clear();
}

bool Memory::ReadPhys(uintptr_t phys, void* buf, size_t size) {
    if (!s_pvm_addr || !s_og_phys_read || !buf || size == 0) return false;
    __try {
        return s_og_phys_read(s_pvm_addr, phys, buf, size) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool Memory::WritePhys(uintptr_t phys, const void* buf, size_t size) {
    if (!s_pvm_addr || !s_og_write || !buf || size == 0) return false;
    __try {
        return s_og_write(s_pvm_addr, phys, buf, size) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool Memory::Convert(uintptr_t address, uintptr_t& phys) {
    phys = 0;
    if (address <= kMinValidAddress || !s_pvm_addr || !s_og_cast) return false;

    {
        std::shared_lock<std::shared_mutex> lock(s_cache_mutex);
        auto it = s_page_cache.find(address);
        if (it != s_page_cache.end() && it->second != 0) {
            phys = it->second;
            return true;
        }
    }

    for (uint32_t i = 0; i < kMaxCpu; ++i) {
        void* cpu = s_og_cpu ? s_og_cpu(s_pvm_addr, static_cast<int>(i)) : s_cpu_addr;
        if (!cpu) continue;

        uintptr_t tempPhys = 0;
        if (SafeCastInvocation(s_og_cast, cpu, address, &tempPhys) && tempPhys != 0) {
            phys = tempPhys;
            {
                std::unique_lock<std::shared_mutex> lock(s_cache_mutex);
                s_page_cache[address] = tempPhys;
            }
            return true;
        }
    }

    return false;
}

bool Memory::ReadBuffer(uintptr_t address, void* buffer, size_t size) {
    if (!buffer || size == 0) return false;

    auto* out = static_cast<uint8_t*>(buffer);
    size_t copied = 0;

    while (copied < size) {
        const uintptr_t current = address + copied;
        const size_t chunk = (std::min)(size - copied, static_cast<size_t>(0x1000 - (current & 0xFFF)));

        uintptr_t phys = 0;
        if (!Convert(current, phys)) return false;
        if (!ReadPhys(phys, out + copied, chunk)) return false;

        copied += chunk;
    }

    return true;
}

bool Memory::WriteBuffer(uintptr_t address, const void* buffer, size_t size) {
    if (!buffer || size == 0) return false;

    const auto* in = static_cast<const uint8_t*>(buffer);
    size_t written = 0;

    while (written < size) {
        const uintptr_t current = address + written;
        const size_t chunk = (std::min)(size - written, static_cast<size_t>(0x1000 - (current & 0xFFF)));

        uintptr_t phys = 0;
        if (!Convert(current, phys)) return false;
        if (!WritePhys(phys, in + written, chunk)) return false;

        written += chunk;
    }

    return true;
}

std::string Memory::ReadString(uintptr_t address, size_t max_len) {
    if (address < kMinValidAddress || max_len == 0) return "";

    std::vector<char> buf(max_len + 1, '\0');
    if (!ReadBuffer(address, buf.data(), max_len)) return "";

    return std::string(buf.data());
}

std::string Memory::ReadIl2cppString(uintptr_t address, size_t max_chars) {
    if (address < kMinValidAddress || max_chars == 0) return "";

    const int32_t len = Read<int32_t>(address + 0x8);
    if (len <= 0 || static_cast<size_t>(len) > max_chars) return "";

    std::vector<uint16_t> wchars(len);
    if (!ReadBuffer(address + 0xC, wchars.data(), len * sizeof(uint16_t))) return "";

    std::string result;
    result.reserve(len);
    for (uint16_t c : wchars) {
        if (c < 128) {
            result.push_back(static_cast<char>(c));
        } else {
            result.push_back('?');
        }
    }

    return result;
}
