// WinAPI++ 注册表
//
// 薄封装 RegOpenKeyExW / RegQueryValueExW / RegSetValueExW 等。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>
#include <winpp/core/traits.hpp>

#include <string>

namespace winpp {
namespace sys {

class WINPP_API key {
public:
    key() noexcept : m_hKey() {}
    explicit key(HKEY h) noexcept : m_hKey(h) {}

    key(key&& other) noexcept;
    key& operator=(key&& other) noexcept;
    key(const key&) = delete;
    key& operator=(const key&) = delete;
    ~key();

    bool IsValid() const noexcept { return m_hKey.IsValid(); }
    HKEY GetNative() const noexcept { return m_hKey.get(); }

    // 打开已存在的键（RegOpenKeyExW）。返回统一句柄：Handle.kind == HandleKind::registry。
    WINPP_NODISCARD static result<handle> open(HKEY root, StringView subkey,
                                               unsigned long access = KEY_READ);

    // 创建或打开键（RegCreateKeyExW）。返回统一句柄。
    WINPP_NODISCARD static result<handle> create(HKEY root, StringView subkey,
                                                 unsigned long access = KEY_WRITE);

    WINPP_NODISCARD result<std::string>  GetString(StringView name) const;
    WINPP_NODISCARD result<unsigned long> GetDword(StringView name) const;

    WINPP_NODISCARD result<void> SetString(StringView name, StringView value);
    WINPP_NODISCARD result<void> SetDword(StringView name, unsigned long value);

    WINPP_NODISCARD result<void> RemoveValue(StringView name);
    WINPP_NODISCARD result<void> RemoveSubkey(StringView subkey);
    WINPP_NODISCARD result<void> RemoveTree(StringView subkey);

private:
    winpp::RegistryKey m_hKey;
};

// ---- 注册表句柄操作（自由函数；第一参数为 HandleKind::registry 的 handle）----
WINPP_NODISCARD WINPP_API result<std::string> GetString(const handle& h, StringView name);
WINPP_NODISCARD WINPP_API result<unsigned long> GetDword(const handle& h, StringView name);
WINPP_NODISCARD WINPP_API result<void> SetString(const handle& h, StringView name, StringView value);
WINPP_NODISCARD WINPP_API result<void> SetDword(const handle& h, StringView name, unsigned long value);
WINPP_NODISCARD WINPP_API result<void> RemoveValue(const handle& h, StringView name);
WINPP_NODISCARD WINPP_API result<void> RemoveSubkey(const handle& h, StringView subkey);
WINPP_NODISCARD WINPP_API result<void> RemoveTree(const handle& h, StringView subkey);
WINPP_NODISCARD WINPP_API result<HKEY> GetKeyNative(const handle& h);

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/registry.inl>
#endif
