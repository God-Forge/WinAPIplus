// WinAPI++ 注册表
//
// 薄封装 RegOpenKeyExW / RegQueryValueExW / RegSetValueExW 等。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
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

    // 打开已存在的键（RegOpenKeyExW）
    WINPP_NODISCARD static result<key> open(HKEY root, StringView subkey,
                                            unsigned long access = KEY_READ);

    // 创建或打开键（RegCreateKeyExW）
    WINPP_NODISCARD static result<key> create(HKEY root, StringView subkey,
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

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/registry.inl>
#endif
