// 唯一实现源：String（UTF-8，SSO）+ UTF-8 <-> UTF-16 转换
// header-only 模式由 string.hpp 尾部 include；库模式由 src/string.cpp include。
#include <winpp/core/string.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>
#include <cstring>
#include <new>
#include <string>

namespace winpp {

// ---------------------------------------------------------------
// 构造/析构/赋值
// ---------------------------------------------------------------
WINPP_INLINE String::String() noexcept {
    InitEmpty();
}

WINPP_INLINE String::String(const char* s) {
    InitEmpty();
    if (s != nullptr) Assign(s, std::strlen(s));
}

WINPP_INLINE String::String(const char* s, size_type n) {
    InitEmpty();
    Assign(s, n);
}

WINPP_INLINE String::String(StringView v) {
    InitEmpty();
    Assign(v.data(), v.size());
}

WINPP_INLINE String::String(const std::string& s) {
    InitEmpty();
    Assign(s.data(), s.size());
}

WINPP_INLINE String::String(const String& other) {
    InitEmpty();
    Assign(other.m_data, other.m_size);
}

WINPP_INLINE String::String(String&& other) noexcept {
    if (other.IsHeap()) {
        m_data = other.m_data;
        m_size = other.m_size;
        m_capacity = other.m_capacity;
        other.InitEmpty();
    } else {
        InitEmpty();
        if (other.m_size != 0) {
            std::memcpy(m_small, other.m_small, other.m_size + 1);
            m_size = other.m_size;
        }
        other.m_size = 0;
        other.m_small[0] = '\0';
    }
}

WINPP_INLINE String::~String() noexcept {
    if (IsHeap()) delete[] m_data;
}

WINPP_INLINE String& String::operator=(const String& other) {
    if (this != &other) Assign(other.m_data, other.m_size);
    return *this;
}

WINPP_INLINE String& String::operator=(String&& other) noexcept {
    if (this != &other) {
        if (other.IsHeap()) {
            if (IsHeap()) delete[] m_data;
            m_data = other.m_data;
            m_size = other.m_size;
            m_capacity = other.m_capacity;
            other.InitEmpty();
        } else {
            if (IsHeap()) delete[] m_data;
            m_data = m_small;
            m_capacity = kSsoCapacity;
            m_size = 0;
            m_small[0] = '\0';
            if (other.m_size != 0) {
                std::memcpy(m_small, other.m_small, other.m_size + 1);
                m_size = other.m_size;
            }
            other.m_size = 0;
            other.m_small[0] = '\0';
        }
    }
    return *this;
}

WINPP_INLINE String& String::operator=(const char* s) {
    if (s == nullptr) Assign(nullptr, 0);
    else Assign(s, std::strlen(s));
    return *this;
}

WINPP_INLINE String& String::operator=(StringView v) {
    Assign(v.data(), v.size());
    return *this;
}

WINPP_INLINE String& String::operator=(const std::string& s) {
    Assign(s.data(), s.size());
    return *this;
}

// ---------------------------------------------------------------
// 内部存储管理
// ---------------------------------------------------------------
WINPP_INLINE void String::InitEmpty() noexcept {
    m_data = m_small;
    m_size = 0;
    m_capacity = kSsoCapacity;
    m_small[0] = '\0';
}

WINPP_INLINE void String::Release() noexcept {
    if (IsHeap()) delete[] m_data;
    InitEmpty();
}

WINPP_INLINE void String::Ensure(size_type needed) {
    if (needed <= m_capacity) return;

    size_type newCap = m_capacity * 2;
    if (newCap < needed) newCap = needed;
    if (newCap < m_capacity) newCap = needed;  // 溢出保护

    char* nb = new char[newCap + 1];
    std::memcpy(nb, m_data, m_size + 1);  // 含结尾 '\0'
    if (IsHeap()) delete[] m_data;
    m_data = nb;
    m_capacity = newCap;
}

WINPP_INLINE void String::Assign(const char* s, size_type n) {
    if (s == nullptr) n = 0;

    // 处理源缓冲区位于自身范围内的自赋值/子串赋值
    size_type offset = 0;
    bool overlap = false;
    if (n != 0) {
        const std::uintptr_t src = reinterpret_cast<std::uintptr_t>(s);
        const std::uintptr_t beg = reinterpret_cast<std::uintptr_t>(m_data);
        if (src >= beg && src < beg + m_size) {
            overlap = true;
            offset = static_cast<size_type>(src - beg);
        }
    }

    if (n > m_capacity) {
        char* nb = new char[n + 1];
        if (n != 0) {
            if (overlap) std::memcpy(nb, m_data + offset, n);
            else std::memcpy(nb, s, n);
        }
        nb[n] = '\0';
        if (IsHeap()) delete[] m_data;
        m_data = nb;
        m_capacity = n;
    } else {
        if (n != 0) std::memmove(m_data, s, n);
        m_data[n] = '\0';
    }
    m_size = n;
}

// ---------------------------------------------------------------
// 访问与 UTF-8 感知
// ---------------------------------------------------------------
WINPP_INLINE String::size_type String::CodePointCount() const noexcept {
    size_type count = 0;
    for (size_type i = 0; i < m_size; ++i) {
        if ((static_cast<unsigned char>(m_data[i]) & 0xC0u) != 0x80u) ++count;
    }
    return count;
}

WINPP_INLINE bool String::IsValidUtf8() const noexcept {
    const unsigned char* p = reinterpret_cast<const unsigned char*>(m_data);
    size_type i = 0;
    while (i < m_size) {
        const unsigned char c = p[i];
        if (c < 0x80u) { ++i; continue; }

        size_type need = 0;
        unsigned int cp = 0;
        if ((c & 0xE0u) == 0xC0u) {
            need = 1;
            cp = c & 0x1Fu;
            if (cp < 2u) return false;  // overlong
        } else if ((c & 0xF0u) == 0xE0u) {
            need = 2;
            cp = c & 0x0Fu;
        } else if ((c & 0xF8u) == 0xF0u) {
            need = 3;
            cp = c & 0x07u;
            if (cp > 4u) return false;  // > U+10FFFF
        } else {
            return false;  // continuation byte or invalid lead
        }

        if (i + need >= m_size) return false;
        for (size_type j = 1; j <= need; ++j) {
            const unsigned char b = p[i + j];
            if ((b & 0xC0u) != 0x80u) return false;
            cp = (cp << 6) | (b & 0x3Fu);
        }
        if (need == 2 && cp < 0x800u) return false;
        if (need == 3 && cp < 0x10000u) return false;
        if (cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) return false;

        i += need + 1;
    }
    return true;
}

WINPP_INLINE std::string String::to_string() const {
    return std::string(m_data, m_size);
}

// ---------------------------------------------------------------
// 修改操作
// ---------------------------------------------------------------
WINPP_INLINE void String::clear() noexcept {
    m_size = 0;
    m_data[0] = '\0';
}

WINPP_INLINE void String::reserve(size_type cap) {
    if (cap <= m_capacity) return;
    char* nb = new char[cap + 1];
    std::memcpy(nb, m_data, m_size + 1);
    if (IsHeap()) delete[] m_data;
    m_data = nb;
    m_capacity = cap;
}

WINPP_INLINE void String::shrink_to_fit() {
    if (!IsHeap()) return;
    if (m_size <= kSsoCapacity) {
        const size_type n = m_size;
        std::memcpy(m_small, m_data, n + 1);
        delete[] m_data;
        m_data = m_small;
        m_capacity = kSsoCapacity;
        m_size = n;
    } else if (m_size < m_capacity) {
        char* nb = new char[m_size + 1];
        std::memcpy(nb, m_data, m_size + 1);
        delete[] m_data;
        m_data = nb;
        m_capacity = m_size;
    }
}

WINPP_INLINE void String::resize(size_type n, char ch) {
    if (n > m_size) {
        Ensure(n);
        for (size_type i = m_size; i < n; ++i) m_data[i] = ch;
    }
    m_size = n;
    m_data[n] = '\0';
}

WINPP_INLINE void String::append(const char* s, size_type n) {
    if (s == nullptr || n == 0) return;

    size_type offset = 0;
    bool overlap = false;
    const std::uintptr_t src = reinterpret_cast<std::uintptr_t>(s);
    const std::uintptr_t beg = reinterpret_cast<std::uintptr_t>(m_data);
    if (src >= beg && src < beg + m_size) {
        overlap = true;
        offset = static_cast<size_type>(src - beg);
    }

    Ensure(m_size + n);
    if (overlap) s = m_data + offset;
    std::memmove(m_data + m_size, s, n);
    m_size += n;
    m_data[m_size] = '\0';
}

WINPP_INLINE void String::append(StringView v) {
    append(v.data(), v.size());
}

WINPP_INLINE void String::append(const char* s) {
    if (s != nullptr) append(s, std::strlen(s));
}

WINPP_INLINE void String::append(char ch) {
    Ensure(m_size + 1);
    m_data[m_size] = ch;
    ++m_size;
    m_data[m_size] = '\0';
}

WINPP_INLINE void String::append(const std::string& s) {
    append(s.data(), s.size());
}

WINPP_INLINE String& String::operator+=(const String& o) {
    append(o.m_data, o.m_size);
    return *this;
}

WINPP_INLINE String& String::operator+=(StringView v) {
    append(v.data(), v.size());
    return *this;
}

WINPP_INLINE String& String::operator+=(const char* s) {
    append(s);
    return *this;
}

WINPP_INLINE String& String::operator+=(char ch) {
    append(ch);
    return *this;
}

WINPP_INLINE String& String::operator+=(const std::string& s) {
    append(s.data(), s.size());
    return *this;
}

// ---------------------------------------------------------------
// 查询
// ---------------------------------------------------------------
WINPP_INLINE String String::substr(size_type pos, size_type n) const {
    if (pos > m_size) pos = m_size;
    if (n > m_size - pos) n = m_size - pos;
    return String(m_data + pos, n);
}

WINPP_INLINE String::size_type String::find(StringView s, size_type pos) const noexcept {
    if (pos > m_size) return npos;
    if (s.empty()) return pos;
    if (s.size() > m_size - pos) return npos;

    const char first = s.data()[0];
    while (pos + s.size() <= m_size) {
        const void* hit = std::memchr(m_data + pos, static_cast<unsigned char>(first),
                                      m_size - pos - s.size() + 1);
        if (hit == nullptr) return npos;
        const size_type at = static_cast<size_type>(static_cast<const char*>(hit) - m_data);
        if (std::memcmp(hit, s.data(), s.size()) == 0) return at;
        pos = at + 1;
    }
    return npos;
}

WINPP_INLINE String::size_type String::find(char ch, size_type pos) const noexcept {
    if (pos >= m_size) return npos;
    const void* hit = std::memchr(m_data + pos, static_cast<unsigned char>(ch), m_size - pos);
    if (hit == nullptr) return npos;
    return static_cast<size_type>(static_cast<const char*>(hit) - m_data);
}

WINPP_INLINE int String::compare(StringView s) const noexcept {
    const size_type n = m_size < s.size() ? m_size : s.size();
    int cmp = 0;
    if (n != 0) cmp = std::memcmp(m_data, s.data(), n);
    if (cmp != 0) return cmp < 0 ? -1 : 1;
    if (m_size == s.size()) return 0;
    return m_size < s.size() ? -1 : 1;
}

WINPP_INLINE void String::swap(String& other) noexcept {
    if (this == &other) return;
    String tmp(std::move(*this));
    *this = std::move(other);
    other = std::move(tmp);
}

// ---------------------------------------------------------------
// UTF-8 <-> UTF-16
// ---------------------------------------------------------------
WINPP_INLINE String ToUtf8(WStringView w) {
    if (w.empty()) return String();

    const int n = ::WideCharToMultiByte(
        CP_UTF8, 0,
        w.data(), static_cast<int>(w.size()),
        nullptr, 0, nullptr, nullptr);
    if (n <= 0) return String();

    String out;
    out.resize(static_cast<std::size_t>(n));
    ::WideCharToMultiByte(
        CP_UTF8, 0,
        w.data(), static_cast<int>(w.size()),
        out.data(), n, nullptr, nullptr);
    return out;
}

WINPP_INLINE std::wstring ToWide(StringView u8) {
    if (u8.empty()) return std::wstring();

    const int n = ::MultiByteToWideChar(
        CP_UTF8, 0,
        u8.data(), static_cast<int>(u8.size()),
        nullptr, 0);
    if (n <= 0) return std::wstring();

    std::wstring out(static_cast<std::size_t>(n), L'\0');
    ::MultiByteToWideChar(
        CP_UTF8, 0,
        u8.data(), static_cast<int>(u8.size()),
        &out[0], n);
    return out;
}

}  // namespace winpp
