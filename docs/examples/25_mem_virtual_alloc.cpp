// 25 · mem：VirtualAlloc 区域、保护切换与查询（内存示例之一）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/25_mem_virtual_alloc.cpp -o build/25_mem_virtual_alloc.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    auto block = winpp::mem::alloc(4096);
    if (!block) {
        std::printf("alloc failed: %s\n", block.error().message().c_str());
        return 1;
    }

    auto ptr = winpp::mem::GetPointer(block.value());
    auto size = winpp::mem::GetSize(block.value());
    unsigned char* p = ptr ? static_cast<unsigned char*>(ptr.value()) : nullptr;
    std::printf("size=%llu ptr=%p\n",
                size ? (unsigned long long)size.value() : 0ull,
                static_cast<void*>(p));
    if (p) {
        for (int i = 0; i < 8; ++i) p[i] = static_cast<unsigned char>(i + 1);
        auto oldProtect = winpp::mem::protect(block.value(), winpp::mem::Protection::read_only);
        std::printf("protect old=0x%lx\n", oldProtect ? oldProtect.value() : 0ul);
        auto info = winpp::mem::query(block.value());
        if (info) {
            std::printf("query base=%p region=%llu state=0x%lx protect=0x%lx\n",
                        info.value().base_address,
                        (unsigned long long)info.value().region_size,
                        info.value().state, info.value().protect);
        }
        auto restored = winpp::mem::protect(block.value(), winpp::mem::Protection::read_write);
        std::printf("restore old=0x%lx firstByte=%u\n",
                    restored ? restored.value() : 0ul, (unsigned)p[0]);
    }

    auto status = winpp::mem::GetStatus();
    if (status) {
        std::printf("memoryLoad=%lu totalPhysical=%llu available=%llu page=%lu gran=%lu\n",
                    status.value().memory_load,
                    status.value().total_physical,
                    status.value().available_physical,
                    winpp::mem::PageSize(),
                    winpp::mem::AllocationGranularity());
    }
    winpp::close(block.value());
    return 0;
}
