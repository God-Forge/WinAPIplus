// WinAPI++ 内存管理（虚拟内存区域 / 进程堆块 / 内存状态查询）
//
// 分配结果是统一 winpp::handle（HandleKind::memory），RAII 自动释放：
//   - alloc() 使用 VirtualAlloc(MEM_COMMIT|MEM_RESERVE)，释放时 VirtualFree(MEM_RELEASE)
//   - AllocHeap() 使用进程默认堆 HeapAlloc，释放时 HeapFree(GetProcessHeap(), ...)
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstddef>

namespace winpp {
namespace mem {

enum class Protection : unsigned long {
    no_access = PAGE_NOACCESS,
    read_only = PAGE_READONLY,
    read_write = PAGE_READWRITE,
    write_copy = PAGE_WRITECOPY,
    execute = PAGE_EXECUTE,
    execute_read = PAGE_EXECUTE_READ,
    execute_read_write = PAGE_EXECUTE_READWRITE,
    execute_write_copy = PAGE_EXECUTE_WRITECOPY
};

struct MemoryInfo {
    void*          base_address = nullptr;
    void*          allocation_base = nullptr;
    unsigned long  allocation_protect = 0;
    std::size_t    region_size = 0;
    unsigned long  state = 0;    // MEM_COMMIT / MEM_RESERVE / MEM_FREE
    unsigned long  protect = 0;
    unsigned long  type = 0;     // MEM_IMAGE / MEM_MAPPED / MEM_PRIVATE
};

struct MemoryStatus {
    unsigned long      memory_load = 0;
    unsigned long long total_physical = 0;
    unsigned long long available_physical = 0;
    unsigned long long total_page_file = 0;
    unsigned long long available_page_file = 0;
    unsigned long long total_virtual = 0;
    unsigned long long available_virtual = 0;
    unsigned long long available_extended_virtual = 0;
};

// 虚拟内存分配（sizeof 不能为 0；返回 HandleKind::memory 句柄）。
WINPP_NODISCARD WINPP_API result<handle> alloc(
    std::size_t size, Protection protection = Protection::read_write);

// 进程默认堆分配（flags 可传 HEAP_ZERO_MEMORY 等；不能为 0 字节）。
WINPP_NODISCARD WINPP_API result<handle> AllocHeap(std::size_t size,
                                                   unsigned long flags = 0);

// 取分配基地址 / 请求大小。
WINPP_NODISCARD WINPP_API result<void*> GetPointer(const handle& h);
WINPP_NODISCARD WINPP_API result<std::size_t> GetSize(const handle& h);

// 修改页面保护（仅虚拟内存分配）；返回旧保护值（可能含 PAGE_GUARD 等标志）。
WINPP_NODISCARD WINPP_API result<unsigned long> protect(const handle& h,
                                                        Protection protection);
WINPP_NODISCARD WINPP_API result<unsigned long> protect(const handle& h,
                                                        unsigned long protection);

// 查询地址所在虚拟内存区域信息（虚拟内存与堆块均可查询）。
WINPP_NODISCARD WINPP_API result<MemoryInfo> query(const handle& h);

// 锁定/解锁物理内存页（仅虚拟内存分配，VirtualLock / VirtualUnlock）。
WINPP_NODISCARD WINPP_API result<void> lock(const handle& h);
WINPP_NODISCARD WINPP_API result<void> unlock(const handle& h);

// 全局内存状态（GlobalMemoryStatusEx）。
WINPP_NODISCARD WINPP_API result<MemoryStatus> GetStatus();

// 系统页大小 / 分配粒度（GetSystemInfo）。
WINPP_NODISCARD WINPP_API unsigned long PageSize() noexcept;
WINPP_NODISCARD WINPP_API unsigned long AllocationGranularity() noexcept;

}  // namespace mem
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/memory.inl>
#endif
