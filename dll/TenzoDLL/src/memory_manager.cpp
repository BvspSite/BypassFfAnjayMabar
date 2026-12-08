#include <include/memory_manager.hpp>
#include <minhook/include/MinHook.h>
#include <iostream>

using VMR3GetVMFunc = void*(__cdecl*)(void*);

static void* FindVmByMemoryScan(HMODULE vmm) {
    auto vmr3_get_vm = reinterpret_cast<VMR3GetVMFunc>(GetProcAddress(vmm, "VMR3GetVM"));
    if (!vmr3_get_vm) return nullptr;

    SYSTEM_INFO si;
    GetSystemInfo(&si);

    MEMORY_BASIC_INFORMATION mbi;
    uint8_t* addr = static_cast<uint8_t*>(si.lpMinimumApplicationAddress);
    uint8_t* max_addr = static_cast<uint8_t*>(si.lpMaximumApplicationAddress);

    while (addr < max_addr) {
        if (VirtualQuery(addr, &mbi, sizeof(mbi)) == 0) break;
        if (mbi.State == MEM_COMMIT && (mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) && !(mbi.Protect & PAGE_GUARD)) {
            uint8_t* page = static_cast<uint8_t*>(mbi.BaseAddress);
            uint8_t* end = page + mbi.RegionSize;
            while (page + sizeof(uint32_t) <= end) {
                __try {
                    if (*reinterpret_cast<const uint32_t*>(page) == 0x19700823) {
                        void* pvm = vmr3_get_vm(page);
                        if (pvm) {
                            return pvm;
                        }
                    }
                } __except (EXCEPTION_EXECUTE_HANDLER) {}
                page += 4096;
            }
        }
        addr = static_cast<uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
    }
    return nullptr;
}

bool MemoryManager::Initialize() {
    if (m_initialized) return true;

    std::cout << "[TenzoDLL] MemoryManager: Locating BstkVMM.dll...\n";

    HMODULE vmm = GetModuleHandleA("BstkVMM.dll");
    if (!vmm) {
        vmm = LoadLibraryA("BstkVMM.dll");
        if (!vmm) {
            std::cout << "[-] BstkVMM.dll not found in process\n";
            return false;
        }
    }

    std::cout << "[TenzoDLL] BstkVMM.dll at 0x" << std::hex << (uintptr_t)vmm << std::dec << "\n";

    auto read_func = reinterpret_cast<Memory::PGMPhysReadFunc>(GetProcAddress(vmm, "PGMPhysRead"));
    if (!read_func) {
        std::cout << "[-] PGMPhysRead export not found\n";
        return false;
    }

    void* discovered_pvm = FindVmByMemoryScan(vmm);
    if (discovered_pvm) {
        std::cout << "[TenzoDLL] VM pointer discovered via UVM scan: 0x" << std::hex << (uintptr_t)discovered_pvm << std::dec << "\n";
        Memory::s_vm_ptr = discovered_pvm;
        Memory::s_og_phys_read = read_func;
    } else {
        std::cout << "[TenzoDLL] UVM scan pending, hooking PGMPhysRead...\n";
        MH_STATUS status = MH_Initialize();
        if (status == MH_OK || status == MH_ERROR_ALREADY_INITIALIZED) {
            MH_STATUS create_status = MH_CreateHook(reinterpret_cast<LPVOID>(read_func),
                                                    reinterpret_cast<LPVOID>(Memory::HookedPGMPhysRead),
                                                    reinterpret_cast<LPVOID*>(&Memory::s_og_phys_read));
            if (create_status == MH_OK || create_status == MH_ERROR_ALREADY_CREATED) {
                MH_EnableHook(reinterpret_cast<LPVOID>(read_func));

                constexpr uint32_t kSleepInterval = 10;
                uint32_t elapsed = 0;

                while (!Memory::s_vm_ptr && elapsed < 3000) {
                    Sleep(kSleepInterval);
                    elapsed += kSleepInterval;
                }

                MH_DisableHook(reinterpret_cast<LPVOID>(read_func));
                MH_RemoveHook(reinterpret_cast<LPVOID>(read_func));
            }
        }

        if (!Memory::s_vm_ptr) {
            Memory::s_vm_ptr = FindVmByMemoryScan(vmm);
        }

        if (Memory::s_vm_ptr) {
            Memory::s_og_phys_read = read_func;
        }
    }

    if (!Memory::s_vm_ptr) {
        std::cout << "[-] Failed to obtain VM pointer\n";
        return false;
    }

    std::cout << "[TenzoDLL] VM pointer locked: 0x" << std::hex << (uintptr_t)Memory::s_vm_ptr << std::dec << "\n";

    Memory::s_og_cpu = reinterpret_cast<Memory::VMMGetCpuByIdFunc>(GetProcAddress(vmm, "VMMGetCpuById"));
    if (!Memory::s_og_cpu) {
        std::cout << "[-] VMMGetCpuById missing\n";
        Shutdown();
        return false;
    }

    Memory::s_og_cast = reinterpret_cast<Memory::PGMPhysGCPtr2GCPhysFunc>(GetProcAddress(vmm, "PGMPhysGCPtr2GCPhys"));
    if (!Memory::s_og_cast) {
        std::cout << "[-] PGMPhysGCPtr2GCPhys missing\n";
        Shutdown();
        return false;
    }

    Memory::s_og_write = reinterpret_cast<Memory::PGMPhysSimpleWriteGCPhysFunc>(GetProcAddress(vmm, "PGMPhysSimpleWriteGCPhys"));
    if (!Memory::s_og_write) {
        std::cout << "[-] PGMPhysSimpleWriteGCPhys missing\n";
        Shutdown();
        return false;
    }

    Memory::Initialize(Memory::s_vm_ptr);
    m_initialized = true;
    std::cout << "[TenzoDLL] Hypervisor memory bridge online\n";
    return true;
}

void MemoryManager::Shutdown() {
    if (!m_initialized) return;

    HMODULE vmm = GetModuleHandleA("BstkVMM.dll");
    if (vmm) {
        auto read_func = reinterpret_cast<Memory::PGMPhysReadFunc>(GetProcAddress(vmm, "PGMPhysRead"));
        if (read_func) {
            MH_DisableHook(reinterpret_cast<LPVOID>(read_func));
        }
    }

    MH_Uninitialize();

    Memory::s_vm_ptr = nullptr;
    Memory::s_pvm_addr = nullptr;
    Memory::s_cpu_addr = nullptr;
    Memory::s_og_phys_read = nullptr;
    Memory::s_og_cpu = nullptr;
    Memory::s_og_cast = nullptr;
    Memory::s_og_write = nullptr;

    Memory::ClearCache();
    m_initialized = false;
    std::cout << "[TenzoDLL] MemoryManager unhooked and shut down\n";
}
