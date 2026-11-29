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

class WINPP_API Key {
public:
    Key() noexcept : m_hKey() {}
    explicit Key(HKEY h) noexcept : m_hKey(h) {}

    Key(Key&& other) noexcept;
    Key& operator=(Key&& other) noexcept;
    Key(const Key&) = delete;
    Key& operator=(const Key&) = delete;
    ~Key();

    bool IsValid() const noexcept { return m_hKey.IsValid(); }
    HKEY GetNative() const noexcept { return m_hKey.Get(); }

    // 打开已存在的键（RegOpenKeyExW）
    WINPP_NODISCARD static Result<Key> Open(HKEY root, StringView subkey,
                                            unsigned long access = KEY_READ);

    // 创建或打开键（RegCreateKeyExW）
    WINPP_NODISCARD static Result<Key> Create(HKEY root, StringView subkey,
                                              unsigned long access = KEY_WRITE);

    WINPP_NODISCARD Result<std::string>  GetString(StringView name) const;
    WINPP_NODISCARD Result<unsigned long> GetDword(StringView name) const;

    WINPP_NODISCARD Result<void> SetString(StringView name, StringView Value);
    WINPP_NODISCARD Result<void> SetDword(StringView name, unsigned long Value);

    WINPP_NODISCARD Result<void> RemoveValue(StringView name);
    WINPP_NODISCARD Result<void> RemoveSubkey(StringView subkey);
    WINPP_NODISCARD Result<void> RemoveTree(StringView subkey);

private:
    winpp::RegistryKey m_hKey;
};

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/registry.inl>
#endif
