// 唯一实现源：内存管理
#include <winpp/mem/memory.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstddef>
#include <memory>
#include <utility>

namespace winpp {
namespace detail {

struct InternalMemoryHandle : InternalHandleBase {
    enum class Backend {
        virtual_memory,
        heap_block
    };

    void*        m_ptr;
    std::size_t  m_size;
    Backend      m_backend;

    InternalMemoryHandle(void* p, std::size_t size, Backend backend) noexcept
        : m_ptr(p), m_size(size), m_backend(backend) {}

    ~InternalMemoryHandle() {
        if (m_ptr == nullptr) return;
        if (m_backend == Backend::virtual_memory) {
            ::VirtualFree(m_ptr, 0, MEM_RELEASE);
        } else {
            ::HeapFree(::GetProcessHeap(), 0, m_ptr);
        }
    }

    bool IsAlive() const noexcept override { return m_ptr != nullptr; }
};

}  // namespace detail

namespace mem {

WINPP_INLINE result<handle> alloc(std::size_t size, Protection protection) {
    if (size == 0) return winpp::error(87u, "mem::alloc");
    void* p = ::VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE,
                             static_cast<DWORD>(protection));
    if (p == nullptr) return winpp::CaptureLastError("VirtualAlloc");
    return winpp::detail::makeHandle<winpp::detail::InternalMemoryHandle>(
        winpp::HandleKind::memory, p, size,
        winpp::detail::InternalMemoryHandle::Backend::virtual_memory);
}

WINPP_INLINE result<handle> AllocHeap(std::size_t size, unsigned long flags) {
    if (size == 0) return winpp::error(87u, "mem::AllocHeap");
    HANDLE heap = ::GetProcessHeap();
    if (heap == nullptr) return winpp::CaptureLastError("GetProcessHeap");
    void* p = ::HeapAlloc(heap, static_cast<DWORD>(flags), size);
    if (p == nullptr) return winpp::CaptureLastError("HeapAlloc");
    return winpp::detail::makeHandle<winpp::detail::InternalMemoryHandle>(
        winpp::HandleKind::memory, p, size,
        winpp::detail::InternalMemoryHandle::Backend::heap_block);
}

WINPP_INLINE result<void*> GetPointer(const handle& h) {
    std::shared_ptr<winpp::detail::InternalMemoryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalMemoryHandle>(
            h, winpp::HandleKind::memory);
    if (!p) return winpp::error(6u, "mem::GetPointer");
    return p->m_ptr;
}

WINPP_INLINE result<std::size_t> GetSize(const handle& h) {
    std::shared_ptr<winpp::detail::InternalMemoryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalMemoryHandle>(
            h, winpp::HandleKind::memory);
    if (!p) return winpp::error(6u, "mem::GetSize");
    return p->m_size;
}

WINPP_INLINE result<unsigned long> protect(const handle& h, Protection protection) {
    return protect(h, static_cast<unsigned long>(protection));
}

WINPP_INLINE result<unsigned long> protect(const handle& h, unsigned long protection) {
    std::shared_ptr<winpp::detail::InternalMemoryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalMemoryHandle>(
            h, winpp::HandleKind::memory);
    if (!p) return winpp::error(6u, "mem::protect");
    if (p->m_backend != winpp::detail::InternalMemoryHandle::Backend::virtual_memory) {
        return winpp::error(87u, "mem::protect");  // 堆块不支持页面保护修改
    }

    DWORD oldProtect = 0;
    if (!::VirtualProtect(p->m_ptr, p->m_size, static_cast<DWORD>(protection), &oldProtect)) {
        return winpp::CaptureLastError("VirtualProtect");
    }
    return static_cast<unsigned long>(oldProtect);
}

WINPP_INLINE result<MemoryInfo> query(const handle& h) {
    std::shared_ptr<winpp::detail::InternalMemoryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalMemoryHandle>(
            h, winpp::HandleKind::memory);
    if (!p) return winpp::error(6u, "mem::query");

    MEMORY_BASIC_INFORMATION mbi;
    ::ZeroMemory(&mbi, sizeof(mbi));
    const SIZE_T n = ::VirtualQuery(p->m_ptr, &mbi, sizeof(mbi));
    if (n == 0) return winpp::CaptureLastError("VirtualQuery");

    MemoryInfo info;
    info.base_address = mbi.BaseAddress;
    info.allocation_base = mbi.AllocationBase;
    info.allocation_protect = mbi.AllocationProtect;
    info.region_size = static_cast<std::size_t>(mbi.RegionSize);
    info.state = mbi.State;
    info.protect = mbi.Protect;
    info.type = mbi.Type;
    return info;
}

WINPP_INLINE result<void> lock(const handle& h) {
    std::shared_ptr<winpp::detail::InternalMemoryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalMemoryHandle>(
            h, winpp::HandleKind::memory);
    if (!p) return winpp::error(6u, "mem::lock");
    if (p->m_backend != winpp::detail::InternalMemoryHandle::Backend::virtual_memory) {
        return winpp::error(87u, "mem::lock");
    }
    if (!::VirtualLock(p->m_ptr, p->m_size)) return winpp::CaptureLastError("VirtualLock");
    return result<void>();
}

WINPP_INLINE result<void> unlock(const handle& h) {
    std::shared_ptr<winpp::detail::InternalMemoryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalMemoryHandle>(
            h, winpp::HandleKind::memory);
    if (!p) return winpp::error(6u, "mem::unlock");
    if (p->m_backend != winpp::detail::InternalMemoryHandle::Backend::virtual_memory) {
        return winpp::error(87u, "mem::unlock");
    }
    if (!::VirtualUnlock(p->m_ptr, p->m_size)) return winpp::CaptureLastError("VirtualUnlock");
    return result<void>();
}

WINPP_INLINE result<MemoryStatus> GetStatus() {
    MEMORYSTATUSEX st;
    ::ZeroMemory(&st, sizeof(st));
    st.dwLength = sizeof(st);
    if (!::GlobalMemoryStatusEx(&st)) return winpp::CaptureLastError("GlobalMemoryStatusEx");

    MemoryStatus out;
    out.memory_load = static_cast<unsigned long>(st.dwMemoryLoad);
    out.total_physical = st.ullTotalPhys;
    out.available_physical = st.ullAvailPhys;
    out.total_page_file = st.ullTotalPageFile;
    out.available_page_file = st.ullAvailPageFile;
    out.total_virtual = st.ullTotalVirtual;
    out.available_virtual = st.ullAvailVirtual;
    out.available_extended_virtual = st.ullAvailExtendedVirtual;
    return out;
}

WINPP_INLINE unsigned long PageSize() noexcept {
    SYSTEM_INFO si;
    ::GetSystemInfo(&si);
    return static_cast<unsigned long>(si.dwPageSize);
}

WINPP_INLINE unsigned long AllocationGranularity() noexcept {
    SYSTEM_INFO si;
    ::GetSystemInfo(&si);
    return static_cast<unsigned long>(si.dwAllocationGranularity);
}

}  // namespace mem
}  // namespace winpp
