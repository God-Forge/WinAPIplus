// 唯一实现源：DLL / 模块加载
#include <winpp/sys/module.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <memory>
#include <string>
#include <utility>

namespace winpp {
namespace detail {

struct InternalModuleHandle : InternalHandleBase {
    HMODULE m_hModule;
    bool    m_owns;

    InternalModuleHandle(HMODULE h, bool owns) noexcept : m_hModule(h), m_owns(owns) {}

    ~InternalModuleHandle() {
        if (m_owns && m_hModule != nullptr) {
            ::FreeLibrary(m_hModule);
        }
    }

    bool IsAlive() const noexcept override { return m_hModule != nullptr; }
};

}  // namespace detail

namespace sys {

WINPP_INLINE result<handle> ModuleLoad(StringView path) {
    if (path.empty()) return winpp::error(87u, "sys::ModuleLoad");
    const winpp::WideString wpath(path);
    HMODULE h = ::LoadLibraryW(wpath.c_str());
    if (h == nullptr) return winpp::CaptureLastError("LoadLibraryW");
    return winpp::detail::makeHandle<winpp::detail::InternalModuleHandle>(
        winpp::HandleKind::module, h, true);
}

WINPP_INLINE result<handle> ModuleLoadEx(StringView path, unsigned long flags) {
    if (path.empty()) return winpp::error(87u, "sys::ModuleLoadEx");
    const winpp::WideString wpath(path);
    HMODULE h = ::LoadLibraryExW(wpath.c_str(), nullptr, static_cast<DWORD>(flags));
    if (h == nullptr) return winpp::CaptureLastError("LoadLibraryExW");
    return winpp::detail::makeHandle<winpp::detail::InternalModuleHandle>(
        winpp::HandleKind::module, h, true);
}

WINPP_INLINE result<handle> ModuleOpen(StringView name) {
    if (name.empty()) return winpp::error(87u, "sys::ModuleOpen");
    const winpp::WideString wname(name);
    HMODULE h = ::GetModuleHandleW(wname.c_str());
    if (h == nullptr) return winpp::CaptureLastError("GetModuleHandleW");
    return winpp::detail::makeHandle<winpp::detail::InternalModuleHandle>(
        winpp::HandleKind::module, h, false);
}

WINPP_INLINE result<handle> ModuleMain() {
    HMODULE h = ::GetModuleHandleW(nullptr);
    if (h == nullptr) return winpp::CaptureLastError("GetModuleHandleW");
    return winpp::detail::makeHandle<winpp::detail::InternalModuleHandle>(
        winpp::HandleKind::module, h, false);
}

WINPP_INLINE result<FARPROC> ModuleSymbol(const handle& module, StringView name) {
    std::shared_ptr<winpp::detail::InternalModuleHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalModuleHandle>(
            module, winpp::HandleKind::module);
    if (!p) return winpp::error(6u, "sys::ModuleSymbol");
    if (name.empty()) return winpp::error(87u, "sys::ModuleSymbol");

    const std::string symbol(name.data(), name.size());
    FARPROC addr = ::GetProcAddress(p->m_hModule, symbol.c_str());
    if (addr == nullptr) return winpp::CaptureLastError("GetProcAddress");
    return addr;
}

WINPP_INLINE result<String> ModulePath(const handle& module) {
    std::shared_ptr<winpp::detail::InternalModuleHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalModuleHandle>(
            module, winpp::HandleKind::module);
    if (!p) return winpp::error(6u, "sys::ModulePath");

    std::wstring buf(MAX_PATH, L'\0');
    for (;;) {
        const DWORD cap = static_cast<DWORD>(buf.size());
        const DWORD n = ::GetModuleFileNameW(p->m_hModule, &buf[0], cap);
        if (n == 0) return winpp::CaptureLastError("GetModuleFileNameW");
        if (n < cap) {
            buf.resize(static_cast<std::size_t>(n));
            return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
        }
        if (buf.size() >= 32768u) {
            return winpp::error(122u, "GetModuleFileNameW");  // ERROR_INSUFFICIENT_BUFFER
        }
        buf.resize(buf.size() * 2u);
    }
}

WINPP_INLINE result<HMODULE> ModuleGetNative(const handle& module) {
    std::shared_ptr<winpp::detail::InternalModuleHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalModuleHandle>(
            module, winpp::HandleKind::module);
    if (!p) return winpp::error(6u, "sys::ModuleGetNative");
    return p->m_hModule;
}

}  // namespace sys
}  // namespace winpp
