// 唯一实现源：注册表
#include <winpp/sys/registry.hpp>
#include <winpp/core/check.hpp>
#include <winpp/core/string.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <string>
#include <utility>

namespace winpp {
namespace sys {

WINPP_INLINE key::key(key&& other) noexcept : m_hKey(std::move(other.m_hKey)) {}

WINPP_INLINE key& key::operator=(key&& other) noexcept {
    if (this != &other) m_hKey = std::move(other.m_hKey);
    return *this;
}

WINPP_INLINE key::~key() {}

WINPP_INLINE result<key> key::open(HKEY root, StringView subkey, unsigned long access) {
    const winpp::WideString wsub(subkey);
    HKEY h = nullptr;
    const LONG rc = ::RegOpenKeyExW(root, wsub.c_str(), 0, static_cast<DWORD>(access), &h);
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegOpenKeyExW");
    }
    return key(h);
}

WINPP_INLINE result<key> key::create(HKEY root, StringView subkey, unsigned long access) {
    const winpp::WideString wsub(subkey);
    HKEY h = nullptr;
    DWORD disposition = 0;
    const LONG rc = ::RegCreateKeyExW(root, wsub.c_str(), 0, nullptr,
                                      REG_OPTION_NON_VOLATILE,
                                      static_cast<DWORD>(access), nullptr,
                                      &h, &disposition);
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegCreateKeyExW");
    }
    return key(h);
}

WINPP_INLINE result<std::string> key::GetString(StringView name) const {
    if (!m_hKey.IsValid()) return winpp::error(6u, "key::GetString");

    const winpp::WideString wname(name);
    DWORD type = 0;
    DWORD GetSize = 0;
    LONG rc = ::RegQueryValueExW(m_hKey.get(), wname.c_str(), nullptr, &type, nullptr, &GetSize);
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegQueryValueExW");
    }
    if (type != REG_SZ && type != REG_EXPAND_SZ) {
        return winpp::error(0u, "值类型不是字符串");
    }

    std::wstring buf(static_cast<std::size_t>(GetSize) / sizeof(wchar_t) + 1, L'\0');
    DWORD real_size = static_cast<DWORD>(buf.size() * sizeof(wchar_t));
    rc = ::RegQueryValueExW(m_hKey.get(), wname.c_str(), nullptr, &type,
                            reinterpret_cast<LPBYTE>(&buf[0]), &real_size);
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegQueryValueExW");
    }
    buf.resize(static_cast<std::size_t>(real_size) / sizeof(wchar_t));
    while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

WINPP_INLINE result<unsigned long> key::GetDword(StringView name) const {
    if (!m_hKey.IsValid()) return winpp::error(6u, "key::GetDword");

    const winpp::WideString wname(name);
    DWORD type = 0;
    DWORD value = 0;
    DWORD GetSize = sizeof(value);
    const LONG rc = ::RegQueryValueExW(m_hKey.get(), wname.c_str(), nullptr, &type,
                                       reinterpret_cast<LPBYTE>(&value), &GetSize);
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegQueryValueExW");
    }
    if (type != REG_DWORD) return winpp::error(0u, "值类型不是 DWORD");
    return static_cast<unsigned long>(value);
}

WINPP_INLINE result<void> key::SetString(StringView name, StringView value) {
    if (!m_hKey.IsValid()) return winpp::error(6u, "key::SetString");

    const winpp::WideString wname(name);
    const winpp::WideString wvalue(value);
    const DWORD GetSize = static_cast<DWORD>((wvalue.str().size() + 1) * sizeof(wchar_t));
    const LONG rc = ::RegSetValueExW(m_hKey.get(), wname.c_str(), 0, REG_SZ,
                                     reinterpret_cast<const BYTE*>(wvalue.c_str()), GetSize);
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegSetValueExW");
    }
    return result<void>();
}

WINPP_INLINE result<void> key::SetDword(StringView name, unsigned long value) {
    if (!m_hKey.IsValid()) return winpp::error(6u, "key::SetDword");

    const winpp::WideString wname(name);
    const DWORD v = static_cast<DWORD>(value);
    const LONG rc = ::RegSetValueExW(m_hKey.get(), wname.c_str(), 0, REG_DWORD,
                                     reinterpret_cast<const BYTE*>(&v), sizeof(v));
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegSetValueExW");
    }
    return result<void>();
}

WINPP_INLINE result<void> key::RemoveValue(StringView name) {
    if (!m_hKey.IsValid()) return winpp::error(6u, "key::RemoveValue");
    const winpp::WideString wname(name);
    const LONG rc = ::RegDeleteValueW(m_hKey.get(), wname.c_str());
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegDeleteValueW");
    }
    return result<void>();
}

WINPP_INLINE result<void> key::RemoveSubkey(StringView subkey) {
    if (!m_hKey.IsValid()) return winpp::error(6u, "key::RemoveSubkey");
    const winpp::WideString wsub(subkey);
    const LONG rc = ::RegDeleteKeyW(m_hKey.get(), wsub.c_str());
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegDeleteKeyW");
    }
    return result<void>();
}

WINPP_INLINE result<void> key::RemoveTree(StringView subkey) {
    if (!m_hKey.IsValid()) return winpp::error(6u, "key::RemoveTree");
    const winpp::WideString wsub(subkey);
    const LONG rc = ::RegDeleteTreeW(m_hKey.get(), wsub.c_str());
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegDeleteTreeW");
    }
    return result<void>();
}

}  // namespace sys
}  // namespace winpp
