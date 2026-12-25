// 26 · mem：进程堆分配、清零与错误限制（内存示例之二）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/26_mem_heap_alloc.cpp -o build/26_mem_heap_alloc.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    auto block = winpp::mem::AllocHeap(256, HEAP_ZERO_MEMORY);
    if (!block) {
        std::printf("AllocHeap failed: %s\n", block.error().message().c_str());
        return 1;
    }

    auto ptr = winpp::mem::GetPointer(block.value());
    auto size = winpp::mem::GetSize(block.value());
    std::printf("heap size=%llu ptr=%p kind=%u\n",
                size ? (unsigned long long)size.value() : 0ull,
                ptr ? ptr.value() : nullptr,
                static_cast<unsigned>(block.value().kind));
    if (ptr) {
        unsigned char* p = static_cast<unsigned char*>(ptr.value());
        std::printf("zeroed bytes=%d\n", (p[0] == 0 && p[255] == 0) ? 1 : 0);
        p[0] = 42;
        auto wrong = winpp::mem::protect(block.value(), winpp::mem::Protection::read_only);
        std::printf("heap protect rejected=%d code=%lu\n",
                    wrong ? 0 : 1, wrong ? 0ul : wrong.error().code);
    }

    auto zero = winpp::mem::AllocHeap(0);
    std::printf("zero-size AllocHeap ok=%d code=%lu\n",
                zero ? 1 : 0, zero ? 0ul : zero.error().code);
    winpp::close(block.value());
    return 0;
}
