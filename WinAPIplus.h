// ============================================================
// WinAPI++ 单文件版（完整功能，header-only）
//
// 由 scripts/gen_single_header.py 自动生成，请勿手工修改。
// 用法：在源文件中 #include "WinAPIplus.h" 即可，无需项目本体。
// 本文件已强制 header-only，请勿同时定义 WINPP_STATIC /
// WINPP_BUILD_SHARED / WINPP_USE_SHARED。
// ============================================================
#pragma once

#ifndef WINPP_HEADER_ONLY
#  define WINPP_HEADER_ONLY 1
#endif

// ============================================================
// 来源: include/winpp/winpp.hpp
// ============================================================
// WinAPI++ 总入口
//
// 用户只需 #include <winpp/winpp.hpp>。


// ============================================================
// 来源: include/winpp/compat/config.hpp
// ============================================================
// WinAPI++ 标准检测
//
// 支持矩阵（见 Plan0 §3.2）：
//   MSVC   : 仅 C++17
//   MinGW  : C++11 / C++17 / C++23
//
// 注意：MSVC 默认 __cplusplus 恒为 199711L（除非 /Zc:__cplusplus），
// 因此必须优先读取 _MSVC_LANG。

#if defined(_MSVC_LANG)
#  define WINPP_CPLUSPLUS _MSVC_LANG
#else
#  define WINPP_CPLUSPLUS __cplusplus
#endif

#if WINPP_CPLUSPLUS >= 202302L
#  define WINPP_CXX_STD 23
#elif WINPP_CPLUSPLUS >= 201703L
#  define WINPP_CXX_STD 17
#elif WINPP_CPLUSPLUS >= 201103L
#  define WINPP_CXX_STD 11
#elif defined(_MSC_VER) && _MSC_VER >= 1900
// 兜底：老 MSVC 没有 _MSVC_LANG。不在支持矩阵内，仅避免误报。
#  define WINPP_CXX_STD 14
#else
#  error "WinAPI++ 需要 C++11 或更高标准（MSVC 请使用 /std:c++17）"
#endif

// 特性开关：上层只读这些宏，不直接写标准版本判断。
#define WINPP_HAS_STRING_VIEW      (WINPP_CXX_STD >= 17)
#define WINPP_HAS_IF_CONSTEXPR     (WINPP_CXX_STD >= 17)
#define WINPP_HAS_STRUCTURED_BIND  (WINPP_CXX_STD >= 17)
#define WINPP_HAS_SPAN             (WINPP_CXX_STD >= 20)
#define WINPP_HAS_EXPECTED         (WINPP_CXX_STD >= 23)
#define WINPP_HAS_NODISCARD        (WINPP_CXX_STD >= 17)

// ============================================================
// 来源: include/winpp/compat/export.hpp
// ============================================================
// WinAPI++ 分发形态导出宏
//
// 三种形态（见 Plan0 §4）：
//   header-only : 定义 WINPP_HEADER_ONLY          -> WINPP_API 空, WINPP_INLINE = inline
//   静态库      : 不定义任何宏                     -> WINPP_API 空, WINPP_INLINE 空
//   动态库      : 库侧 WINPP_BUILD_SHARED          -> __declspec(dllexport)
//                 用户侧 WINPP_USE_SHARED          -> __declspec(dllimport)
//
// 实现文件统一写在 detail/*.inl 里，带 WINPP_INLINE：
//   header-only 时被公共头尾部 include，inline 保证多 TU 不重定义；
//   库模式时被 src/*.cpp include，产生唯一外部符号。

// 自动判定分发形态：
//   用户显式指定 WINPP_HEADER_ONLY / WINPP_STATIC / WINPP_BUILD_SHARED / WINPP_USE_SHARED 之一时按指定；
//   什么都没指定（例如在 IDE 里直接编译单个 .cpp），默认 header-only：
//   单文件编译无需链接预编译库，也避免不同标准下 StringView 的 ABI 差异。
#if !defined(WINPP_HEADER_ONLY) && !defined(WINPP_STATIC) && \
    !defined(WINPP_BUILD_SHARED) && !defined(WINPP_USE_SHARED)
#  define WINPP_HEADER_ONLY 1
#endif

#if defined(WINPP_HEADER_ONLY)
#  define WINPP_API
#  define WINPP_INLINE inline
#elif defined(WINPP_BUILD_SHARED)
#  define WINPP_API __declspec(dllexport)
#  define WINPP_INLINE
#elif defined(WINPP_USE_SHARED)
#  define WINPP_API __declspec(dllimport)
#  define WINPP_INLINE
#else
// 静态库（WINPP_STATIC）
#  define WINPP_API
#  define WINPP_INLINE
#endif

// ============================================================
// 来源: include/winpp/compat/shims.hpp
// ============================================================
// WinAPI++ 标准垫片（shims）
//
// 目标：公共 API 只写 winpp::StringView / winpp::span，
// 三个标准下签名逐字相同。C++17+ 直接别名到标准库，
// C++11/14 用自研只读视图顶上。


#include <cstddef>
#include <string>
#include <vector>

#if WINPP_HAS_STRING_VIEW
#  include <string_view>
#endif

#if WINPP_HAS_SPAN
#  include <span>
#endif

namespace winpp {

// ---------------------------------------------------------------
// WINPP_NODISCARD
// ---------------------------------------------------------------
#if WINPP_HAS_NODISCARD
#  define WINPP_NODISCARD [[nodiscard]]
#elif defined(__GNUC__) || defined(__clang__)
#  define WINPP_NODISCARD __attribute__((warn_unused_result))
#else
#  define WINPP_NODISCARD
#endif

// ---------------------------------------------------------------
// StringView / WStringView
// ---------------------------------------------------------------
#if WINPP_HAS_STRING_VIEW

using std::string_view;
using std::wstring_view;
typedef std::string_view StringView;
typedef std::wstring_view WStringView;

#else  // C++11/14：自研只读视图

template <class CharT>
class BasicStringView {
public:
    typedef CharT                value_type;
    typedef std::size_t          size_type;
    typedef const CharT*         const_iterator;

    static const size_type npos = static_cast<size_type>(-1);

    BasicStringView() noexcept : data_(0), size_(0) {}
    BasicStringView(const CharT* s) noexcept
        : data_(s), size_(s ? std::char_traits<CharT>::length(s) : 0) {}
    BasicStringView(const CharT* s, size_type n) noexcept : data_(s), size_(n) {}

    template <class traits, class Alloc>
    BasicStringView(const std::basic_string<CharT, traits, Alloc>& s) noexcept
        : data_(s.data()), size_(s.size()) {}

    const CharT* data() const noexcept { return data_; }
    size_type size() const noexcept { return size_; }
    size_type length() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    const_iterator begin() const noexcept { return data_; }
    const_iterator end() const noexcept { return data_ + size_; }
    const_iterator cbegin() const noexcept { return data_; }
    const_iterator cend() const noexcept { return data_ + size_; }

    const CharT& operator[](size_type i) const { return data_[i]; }
    const CharT& front() const { return data_[0]; }
    const CharT& back() const { return data_[size_ - 1]; }

    void remove_prefix(size_type n) noexcept { data_ += n; size_ -= n; }
    void remove_suffix(size_type n) noexcept { size_ -= n; }

    BasicStringView substr(size_type pos = 0, size_type n = npos) const noexcept {
        if (pos > size_) pos = size_;
        size_type rest = size_ - pos;
        if (n < rest) rest = n;
        return BasicStringView(data_ + pos, rest);
    }

    int compare(BasicStringView other) const noexcept {
        const size_type n = size_ < other.size_ ? size_ : other.size_;
        const int c = n ? std::char_traits<CharT>::compare(data_, other.data_, n) : 0;
        if (c != 0) return c;
        if (size_ < other.size_) return -1;
        if (size_ > other.size_) return 1;
        return 0;
    }

    size_type find(CharT ch, size_type pos = 0) const noexcept {
        for (size_type i = pos; i < size_; ++i) {
            if (data_[i] == ch) return i;
        }
        return npos;
    }

    std::basic_string<CharT> to_string() const {
        if (!data_) return std::basic_string<CharT>();
        return std::basic_string<CharT>(data_, size_);
    }

    friend bool operator==(BasicStringView a, BasicStringView b) noexcept {
        if (a.size_ != b.size_) return false;
        if (a.size_ == 0) return true;
        return std::char_traits<CharT>::compare(a.data_, b.data_, a.size_) == 0;
    }
    friend bool operator!=(BasicStringView a, BasicStringView b) noexcept { return !(a == b); }
    friend bool operator<(BasicStringView a, BasicStringView b) noexcept { return a.compare(b) < 0; }
    friend bool operator>(BasicStringView a, BasicStringView b) noexcept { return b < a; }
    friend bool operator<=(BasicStringView a, BasicStringView b) noexcept { return !(b < a); }
    friend bool operator>=(BasicStringView a, BasicStringView b) noexcept { return !(a < b); }

private:
    const CharT* data_;
    size_type    size_;
};

template <class CharT>
const typename BasicStringView<CharT>::size_type BasicStringView<CharT>::npos;

typedef BasicStringView<char>    StringView;
typedef BasicStringView<wchar_t> WStringView;

#endif  // WINPP_HAS_STRING_VIEW

// ---------------------------------------------------------------
// span
// ---------------------------------------------------------------
#if WINPP_HAS_SPAN

using std::span;

#else  // C++11/14/17：自研只读视图

template <class T>
class span {
public:
    typedef T           element_type;
    typedef std::size_t size_type;

    span() noexcept : data_(0), size_(0) {}
    span(T* data, size_type n) noexcept : data_(data), size_(n) {}

    template <std::size_t N>
    span(T (&arr)[N]) noexcept : data_(arr), size_(N) {}

    T* data() const noexcept { return data_; }
    size_type size() const noexcept { return size_; }
    size_type size_bytes() const noexcept { return size_ * sizeof(T); }
    bool empty() const noexcept { return size_ == 0; }

    T* begin() const noexcept { return data_; }
    T* end() const noexcept { return data_ + size_; }

    T& operator[](size_type i) const { return data_[i]; }

private:
    T*        data_;
    size_type size_;
};

#endif  // WINPP_HAS_SPAN

}  // namespace winpp


// ============================================================
// 来源: include/winpp/core/string.hpp
// ============================================================
// WinAPI++ 字符串：UTF-8 高性能字符串类 + UTF-8 <-> UTF-16 转换
//
// 约定：
//   - 公共 API 入参统一用 StringView（UTF-8，非拥有视图）；
//   - 公共 API 返回的文本统一用 winpp::String（UTF-8，拥有内存）；
//   - 内部与 Win32 交界处统一转 UTF-16 后调用 W 版 API。


#include <cstddef>
#include <string>

namespace winpp {

// 高性能 UTF-8 字符串：
//   - 内部始终以 UTF-8 字节存储，保证 c_str() 以 '\0' 结尾；
//   - 短字符串优化（SSO，内联 15 字节），短文本不分配堆内存；
//   - 拷贝按值复制、移动为 O(1) 指针窃取；append 采用 memmove 处理自引用；
//   - size()/length() 为 UTF-8 字节数（与 StringView 一致），
//     CodePointCount() 为 Unicode 码点数（UTF-8 感知）。
class WINPP_API String {
public:
    typedef char value_type;
    typedef std::size_t size_type;
    static const size_type npos = static_cast<size_type>(-1);

    String() noexcept;
    String(const char* s);
    String(const char* s, size_type n);
    String(StringView v);
    explicit String(const std::string& s);
    String(const String& other);
    String(String&& other) noexcept;
    ~String() noexcept;

    String& operator=(const String& other);
    String& operator=(String&& other) noexcept;
    String& operator=(const char* s);
    String& operator=(StringView v);
    String& operator=(const std::string& s);

    // 访问
    const char* c_str() const noexcept { return m_data; }
    const char* data() const noexcept { return m_data; }
    char* data() noexcept { return m_data; }
    size_type size() const noexcept { return m_size; }
    size_type length() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }
    size_type capacity() const noexcept { return m_capacity; }
    size_type CodePointCount() const noexcept;
    bool IsValidUtf8() const noexcept;
    std::string to_string() const;
    StringView view() const noexcept { return StringView(m_data, m_size); }
    operator StringView() const noexcept { return view(); }
    char& operator[](size_type i) noexcept { return m_data[i]; }
    const char& operator[](size_type i) const noexcept { return m_data[i]; }
    const char* begin() const noexcept { return m_data; }
    const char* end() const noexcept { return m_data + m_size; }

    // 修改
    void clear() noexcept;
    void reserve(size_type cap);
    void shrink_to_fit();
    void resize(size_type n, char ch = '\0');
    void append(const char* s, size_type n);
    void append(StringView v);
    void append(const char* s);
    void append(char ch);
    void append(const std::string& s);
    void push_back(char ch) { append(ch); }
    String& operator+=(const String& o);
    String& operator+=(StringView v);
    String& operator+=(const char* s);
    String& operator+=(char ch);
    String& operator+=(const std::string& s);

    // 查询/截取（位置与长度均按 UTF-8 字节计）
    String substr(size_type pos = 0, size_type n = npos) const;
    size_type find(StringView s, size_type pos = 0) const noexcept;
    size_type find(char ch, size_type pos = 0) const noexcept;
    int compare(StringView s) const noexcept;
    void swap(String& other) noexcept;

private:
    static const size_type kSsoCapacity = 15;
    char* m_data;
    size_type m_size;
    size_type m_capacity;
    char m_small[kSsoCapacity + 1];

    bool IsHeap() const noexcept { return m_data != m_small; }
    void InitEmpty() noexcept;
    void Release() noexcept;
    void Ensure(size_type needed);
    void Assign(const char* s, size_type n);
};

using string = String;

// 比较运算（同时支持 String / StringView / const char* / std::string）
inline bool operator==(const String& a, const String& b) noexcept { return a.compare(b.view()) == 0; }
inline bool operator!=(const String& a, const String& b) noexcept { return !(a == b); }
inline bool operator==(const String& a, StringView b) noexcept { return a.compare(b) == 0; }
inline bool operator!=(const String& a, StringView b) noexcept { return !(a == b); }
inline bool operator==(StringView a, const String& b) noexcept { return b.compare(a) == 0; }
inline bool operator!=(StringView a, const String& b) noexcept { return !(a == b); }
inline bool operator==(const String& a, const char* b) noexcept { return a.compare(StringView(b)) == 0; }
inline bool operator!=(const String& a, const char* b) noexcept { return !(a == b); }
inline bool operator==(const char* a, const String& b) noexcept { return b.compare(StringView(a)) == 0; }
inline bool operator!=(const char* a, const String& b) noexcept { return !(a == b); }
inline bool operator==(const String& a, const std::string& b) noexcept { return a.compare(StringView(b.data(), b.size())) == 0; }
inline bool operator!=(const String& a, const std::string& b) noexcept { return !(a == b); }
inline bool operator==(const std::string& a, const String& b) noexcept { return b.compare(StringView(a.data(), a.size())) == 0; }
inline bool operator!=(const std::string& a, const String& b) noexcept { return !(a == b); }

WINPP_NODISCARD WINPP_API String ToUtf8(WStringView w);
WINPP_NODISCARD WINPP_API std::wstring ToWide(StringView u8);

// 轻量适配器：把 UTF-8 临时转成 wchar_t*，调用点不必写 .c_str()。
// 注意：它持有转换结果，生命周期跟随自身；不要保存 c_str() 到对象销毁之后。
class WideString {
public:
    explicit WideString(StringView u8) : buf_(ToWide(u8)) {}

    const wchar_t* c_str() const noexcept { return buf_.c_str(); }
    operator const wchar_t*() const noexcept { return buf_.c_str(); }

    const std::wstring& str() const noexcept { return buf_; }

private:
    std::wstring buf_;
};

}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/string.inl
// ============================================================
// 唯一实现源：String（UTF-8，SSO）+ UTF-8 <-> UTF-16 转换
// header-only 模式由 string.hpp 尾部 include；库模式由 src/string.cpp include。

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
#endif

// ============================================================
// 来源: include/winpp/core/error.hpp
// ============================================================
// WinAPI++ 错误类型
//
// 设计要点（见 Plan0 §6.1）：
//   - message() 延迟格式化：正常路径零开销，只有真要打印时才调 FormatMessageW。
//   - 非 Win32 来源的错误使用自有 WinPPErrorCode + std::error_code（WinPPErrorCategory），
//     不用 code=0 伪装失败；error::message() 统一产出 UTF-8。
//   - error.context 拥有自己的内存，允许传入临时 StringView / std::string。


#include <string>
#include <system_error>

namespace winpp {

// WinAPI++ 自有业务错误码（非 Win32 来源）。
enum class WinPPErrorCode : int {
    noText = 1,               // 目标中没有可用文本（如剪贴板无文本）
    typeMismatch = 2,         // 值类型不符合预期（如注册表值类型不匹配）
    lastErrorUnavailable = 3, // API 失败但 GetLastError() 为 0
    shellFailure = 4,         // Shell / HRESULT 类失败（无对应 Win32 错误码）
    invalidTask = 5,          // 默认构造/无效 IoTask 上调用 Wait
    taskConsumed = 6          // IoTask 的结果已被 Wait 取走
};

// 自有错误类别（UTF-8 消息）。
WINPP_API const std::error_category& WinPPErrorCategory() noexcept;

// 把 Win32 错误码格式化成 UTF-8 消息。
WINPP_NODISCARD WINPP_API String FormatWin32Message(unsigned long code);

// 把 std::error_code 的消息统一转成 UTF-8（system_category 按 ACP 转码）。
WINPP_NODISCARD WINPP_API String FormatStdError(const std::error_code& ec);

struct error {
    unsigned long   code = 0;     // Win32 错误码（0 表示无 Win32 来源）
    std::error_code Sys;          // 可选的 std::error_code（含 WinPPErrorCategory）
    String          context;      // 出错位置，拥有 UTF-8 内存

    error() {}

    error(unsigned long c, StringView ctx = StringView())
        : code(c), context(ctx) {}

    explicit error(std::error_code ec, StringView ctx = StringView())
        : Sys(ec), context(ctx) {}

    // 延迟格式化：调用时才展开成人类可读 UTF-8 消息。
    WINPP_NODISCARD String message() const {
        if (code != 0) return FormatWin32Message(code);
        if (Sys) return FormatStdError(Sys);
        return String();
    }

    explicit operator bool() const noexcept {
        return code != 0 || static_cast<bool>(Sys);
    }
};

// 构造自有业务错误（code=0，Sys 带 WinPPErrorCategory）。失败状态恒为 true。
WINPP_NODISCARD WINPP_API error MakeError(WinPPErrorCode code,
                                          StringView context = StringView()) noexcept;

// 捕获当前线程的 GetLastError()；若错误码为 0 则返回 lastErrorUnavailable。
WINPP_NODISCARD WINPP_API error CaptureLastError(StringView context = StringView()) noexcept;

// 高频错误码判定
inline bool IsNotFound(const error& e) noexcept      { return e.code == 2u;   }  // ERROR_FILE_NOT_FOUND
inline bool IsAccessDenied(const error& e) noexcept  { return e.code == 5u;   }  // ERROR_ACCESS_DENIED
inline bool IsAlreadyExists(const error& e) noexcept { return e.code == 183u; }  // ERROR_ALREADY_EXISTS

}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/error.inl
// ============================================================
// 唯一实现源：error 相关
// header-only 模式由 error.hpp 尾部 include；库模式由 src/error.cpp include。

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <string>
#include <system_error>

namespace winpp {
namespace detail {

class winpp_error_category : public std::error_category {
public:
    const char* name() const noexcept override { return "winpp"; }

    std::string message(int ev) const override {
        switch (static_cast<WinPPErrorCode>(ev)) {
            case WinPPErrorCode::noText:
                return "目标中没有可用的文本数据";
            case WinPPErrorCode::typeMismatch:
                return "值类型与预期不匹配";
            case WinPPErrorCode::lastErrorUnavailable:
                return "Win32 API 失败但未提供错误码";
            case WinPPErrorCode::shellFailure:
                return "Shell 操作失败";
            case WinPPErrorCode::invalidTask:
                return "无效的异步任务";
            case WinPPErrorCode::taskConsumed:
                return "异步任务结果已被取走";
            default:
                return "WinAPI++ 错误";
        }
    }
};

}  // namespace detail

WINPP_INLINE const std::error_category& WinPPErrorCategory() noexcept {
    static detail::winpp_error_category category;
    return category;
}

WINPP_INLINE String FormatWin32Message(unsigned long code) {
    wchar_t buf[512];
    const DWORD n = ::FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        static_cast<DWORD>(code),
        0,
        buf,
        static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])),
        nullptr);

    if (n == 0) {
        String msg("未知错误（Win32 错误码 ");
        msg += std::to_string(code);
        msg += "）";
        return msg;
    }

    std::wstring w(buf, n);
    while (!w.empty() && (w.back() == L'\r' || w.back() == L'\n')) {
        w.pop_back();
    }
    return ToUtf8(WStringView(w.data(), w.size()));
}

WINPP_INLINE String FormatStdError(const std::error_code& ec) {
    if (!ec) return String();

    const std::string msg = ec.message();
    if (msg.empty()) return String();

    // 自有错误类别与 generic_category 的消息已是 UTF-8 / ASCII。
    if (&ec.category() == &WinPPErrorCategory() ||
        &ec.category() == &std::generic_category()) {
        return String(msg);
    }

    // Windows system_category 的消息来自 FormatMessageA（当前 ANSI 代码页），转 UTF-8。
    if (&ec.category() == &std::system_category()) {
        const int n = ::MultiByteToWideChar(
            CP_ACP, 0, msg.data(), static_cast<int>(msg.size()), nullptr, 0);
        if (n > 0) {
            std::wstring w(static_cast<std::size_t>(n), L'\0');
            ::MultiByteToWideChar(
                CP_ACP, 0, msg.data(), static_cast<int>(msg.size()), &w[0], n);
            return ToUtf8(WStringView(w.data(), w.size()));
        }
    }
    return String(msg);
}

WINPP_INLINE error MakeError(WinPPErrorCode code, StringView context) noexcept {
    return error(std::error_code(static_cast<int>(code), WinPPErrorCategory()), context);
}

WINPP_INLINE error CaptureLastError(StringView context) noexcept {
    const unsigned long code = static_cast<unsigned long>(::GetLastError());
    if (code == 0) {
        return MakeError(WinPPErrorCode::lastErrorUnavailable, context);
    }
    return error(code, context);
}

}  // namespace winpp
#endif

// ============================================================
// 来源: include/winpp/core/result.hpp
// ============================================================
// WinAPI++ 结果类型 result<T>
//
// 设计要点（见 Plan0 §6.2 / §3.5）：
//   - 三档标准统一自研，不别名到 std::expected，避免语义分叉。
//   - 不抛异常；失败时 value() 直接 terminate（配合调试断言）。
//   - C++11 用匿名 union + 手动生命周期管理实现，无额外分配。


#include <exception>
#include <new>
#include <type_traits>
#include <utility>

namespace winpp {

template <class T>
class result {
public:
    typedef T value_type;

    result(const T& v) : m_bHasValue(true) { new (&m_storage.value) T(v); }
    result(T&& v)      : m_bHasValue(true) { new (&m_storage.value) T(std::move(v)); }
    result(winpp::error e) : m_bHasValue(false) { new (&m_storage.err) winpp::error(std::move(e)); }

    result(const result& o) : m_bHasValue(o.m_bHasValue) {
        if (m_bHasValue) new (&m_storage.value) T(o.m_storage.value);
        else      new (&m_storage.err) winpp::error(o.m_storage.err);
    }

    result(result&& o) noexcept : m_bHasValue(o.m_bHasValue) {
        if (m_bHasValue) new (&m_storage.value) T(std::move(o.m_storage.value));
        else      new (&m_storage.err) winpp::error(std::move(o.m_storage.err));
    }

    result& operator=(const result& o) {
        if (this != &o) {
            if (m_bHasValue == o.m_bHasValue) {
                if (m_bHasValue) m_storage.value = o.m_storage.value;
                else      m_storage.err = o.m_storage.err;
            } else {
                destroy();
                m_bHasValue = o.m_bHasValue;
                if (m_bHasValue) new (&m_storage.value) T(o.m_storage.value);
                else      new (&m_storage.err) winpp::error(o.m_storage.err);
            }
        }
        return *this;
    }

    result& operator=(result&& o) noexcept {
        if (this != &o) {
            if (m_bHasValue == o.m_bHasValue) {
                if (m_bHasValue) m_storage.value = std::move(o.m_storage.value);
                else      m_storage.err = std::move(o.m_storage.err);
            } else {
                destroy();
                m_bHasValue = o.m_bHasValue;
                if (m_bHasValue) new (&m_storage.value) T(std::move(o.m_storage.value));
                else      new (&m_storage.err) winpp::error(std::move(o.m_storage.err));
            }
        }
        return *this;
    }

    ~result() { destroy(); }

    bool HasValue() const noexcept { return m_bHasValue; }
    explicit operator bool() const noexcept { return m_bHasValue; }

    T&       value() &       { check(); return m_storage.value; }
    const T& value() const & { check(); return m_storage.value; }
    T&&      value() &&      { check(); return std::move(m_storage.value); }

    // 仅在失败时有效
    const winpp::error& error() const noexcept { return m_storage.err; }

    template <class U>
    T ValueOr(U&& fallback) const {
        return m_bHasValue ? m_storage.value : static_cast<T>(std::forward<U>(fallback));
    }

    // 链式变换：成功时把值交给 f，失败时原样传递错误。
    template <class F>
    auto map(F&& f) const
        -> result<typename std::decay<decltype(f(std::declval<const T&>()))>::type> {
        typedef typename std::decay<decltype(f(std::declval<const T&>()))>::type U;
        if (m_bHasValue) return result<U>(f(m_storage.value));
        return result<U>(m_storage.err);
    }

    // 链式衔接：f 自己返回 result<U>，失败短路。
    template <class F>
    auto AndThen(F&& f) const -> decltype(f(std::declval<const T&>())) {
        typedef decltype(f(std::declval<const T&>())) R;
        if (m_bHasValue) return f(m_storage.value);
        return R(m_storage.err);
    }

private:
    void check() const {
        if (!m_bHasValue) std::terminate();
    }

    void destroy() noexcept {
        if (m_bHasValue) m_storage.value.~T();
        else      m_storage.err.~error();
    }

    union storage {
        T            value;
        winpp::error err;
        storage() {}
        ~storage() {}
    };

    storage m_storage;
    bool    m_bHasValue;
};

// ---------------------------------------------------------------
// result<void>
// ---------------------------------------------------------------
template <>
class result<void> {
public:
    typedef void value_type;

    result() : m_bHasValue(true) {}
    result(winpp::error e) : err_(std::move(e)), m_bHasValue(false) {}

    bool HasValue() const noexcept { return m_bHasValue; }
    explicit operator bool() const noexcept { return m_bHasValue; }

    void value() const { if (!m_bHasValue) std::terminate(); }

    const winpp::error& error() const noexcept { return err_; }

    // void 版本只保留 AndThen：衔接下一个可失败动作。
    template <class F>
    auto AndThen(F&& f) const -> decltype(f()) {
        typedef decltype(f()) R;
        if (m_bHasValue) return f();
        return R(err_);
    }

private:
    winpp::error err_;
    bool         m_bHasValue;
};

// ---------------------------------------------------------------
// 工厂
// ---------------------------------------------------------------
template <class T>
result<typename std::decay<T>::type> Ok(T&& v) {
    return result<typename std::decay<T>::type>(std::forward<T>(v));
}

inline result<void> fail(winpp::error e) {
    return result<void>(std::move(e));
}

}  // namespace winpp

// ============================================================
// 来源: include/winpp/core/check.hpp
// ============================================================
// WinAPI++ 错误传播宏
//
// WINPP_TRY(var, expr)：
//   执行 expr（必须返回 result<T>）；
//   失败则把 error 直接 return 给调用者（依赖 result<T> 的隐式构造）；
//   成功则把值移动构造到 var。
//
// 用法：
//   winpp::result<int> twice() {
//       WINPP_TRY(v, parse_number("42"));
//       return winpp::Ok(v * 2);
//   }


#include <utility>

#define WINPP_TRY_CONCAT_(a, b) a##b
#define WINPP_TRY_CONCAT(a, b) WINPP_TRY_CONCAT_(a, b)

#define WINPP_TRY(var, expr)                                              \
    auto WINPP_TRY_CONCAT(winpp_try_, __LINE__) = (expr);                 \
    if (!WINPP_TRY_CONCAT(winpp_try_, __LINE__))                          \
        return WINPP_TRY_CONCAT(winpp_try_, __LINE__).error();            \
    auto var = std::move(WINPP_TRY_CONCAT(winpp_try_, __LINE__).value())

// result<void> 没有值可绑定，用这个只做短路传播。
#define WINPP_TRY_VOID(expr)                                              \
    auto WINPP_TRY_CONCAT(winpp_try_, __LINE__) = (expr);                 \
    if (!WINPP_TRY_CONCAT(winpp_try_, __LINE__))                          \
        return WINPP_TRY_CONCAT(winpp_try_, __LINE__).error()

// ============================================================
// 来源: include/winpp/core/handle.hpp
// ============================================================
// WinAPI++ 统一句柄与底层 RAII 句柄
//
// 统一 Handle 模型（见 Plan0）：
//   - handle 是纯数据结构体：HandleID（表内唯一编号） + kind（浅层类型信息）。
//   - 实际资源对象放在内部句柄表的槽位里，由 InternalXXHandle 持有。
//   - handle 自身不暴露业务方法；所有操作由各命名空间自由函数完成。
//   - 拷贝/移动/析构仅用于引用计数型 RAII：最后一个 handle 销毁时释放资源并回池。
//   - 槽位复用池按 HandleKind 分组；HandleID 由槽位下标 + generation 组成，
//     实际类型通过 kind 与表内条目二次核对。
// 另外保留 BasicHandle<Traits> 作为底层 Win32 句柄的轻量 RAII 封装。


#include <memory>
#include <utility>

namespace winpp {

enum class HandleKind : unsigned int {
    invalid = 0,
    file,
    process,
    thread,
    registry,
    window,
    button,
    edit,
    list_box,
    tray_icon,
    device_context,
    pen,
    brush,
    font,
    back_buffer,
    event,
    mutex,
    semaphore,
    module,
    service,
    service_manager,
    console,
    memory,
    socket,
    token
};

namespace detail {

// 所有 InternalXXHandle 的公共基类：类型擦除标记 + 可选存活探测。
// IsAlive() 默认 true；窗口/控件等句柄可覆盖，在系统对象被外部销毁后返回 false。
struct InternalHandleBase {
    virtual ~InternalHandleBase() {}
    virtual bool IsAlive() const noexcept { return true; }
};

// 内部句柄表的导出入口（实现见 detail/handle_table.inl）。
WINPP_API void retainHandle(unsigned long long id) noexcept;
WINPP_API void releaseHandle(unsigned long long id) noexcept;
WINPP_API unsigned long long insertHandle(const std::shared_ptr<InternalHandleBase>& obj, HandleKind kind);
WINPP_API std::shared_ptr<InternalHandleBase> lockHandle(unsigned long long id, HandleKind kind) noexcept;
WINPP_API bool isValidHandle(unsigned long long id, HandleKind kind) noexcept;

}  // namespace detail

// 统一句柄结构体：HandleID 全局唯一，kind 描述资源类别。
// 特殊成员函数用于 RAII 引用计数；不提供任何业务成员函数。
struct handle {
    unsigned long long HandleID;
    HandleKind         kind;

    handle() noexcept : HandleID(0), kind(HandleKind::invalid) {}

    handle(const handle& o) : HandleID(o.HandleID), kind(o.kind) {
        if (HandleID != 0) detail::retainHandle(HandleID);
    }

    handle(handle&& o) noexcept : HandleID(o.HandleID), kind(o.kind) {
        o.HandleID = 0;
        o.kind = HandleKind::invalid;
    }

    handle& operator=(const handle& o) {
        if (this != &o) {
            if (o.HandleID != 0) detail::retainHandle(o.HandleID);
            if (HandleID != 0) detail::releaseHandle(HandleID);
            HandleID = o.HandleID;
            kind = o.kind;
        }
        return *this;
    }

    handle& operator=(handle&& o) noexcept {
        if (this != &o) {
            if (HandleID != 0) detail::releaseHandle(HandleID);
            HandleID = o.HandleID;
            kind = o.kind;
            o.HandleID = 0;
            o.kind = HandleKind::invalid;
        }
        return *this;
    }

    ~handle() {
        if (HandleID != 0) detail::releaseHandle(HandleID);
    }
};

// 与需求文档中 Handle 命名兼容的别名。
using Handle = handle;

// 句柄当前是否有效（表内仍存在，且类型与 HandleID 指向的条目一致）。
WINPP_NODISCARD inline bool IsValid(const handle& h) noexcept {
    if (h.HandleID == 0) return false;
    return detail::isValidHandle(h.HandleID, h.kind);
}

// 提前释放当前 handle（置为无效）。若还有同一 HandleID 的拷贝，资源在最后一个拷贝销毁时才释放。
inline void close(handle& h) noexcept {
    if (h.HandleID != 0) {
        detail::releaseHandle(h.HandleID);
        h.HandleID = 0;
        h.kind = HandleKind::invalid;
    }
}

namespace detail {

// 内部使用：按 HandleKind + 参数构造 InternalXXHandle 并插入句柄表。
template <class InternalT, class... Args>
WINPP_NODISCARD inline handle makeHandle(HandleKind kind, Args&&... args) {
    std::shared_ptr<InternalHandleBase> obj(new InternalT(std::forward<Args>(args)...));
    handle h;
    h.HandleID = insertHandle(obj, kind);
    h.kind = kind;
    return h;
}

// 内部使用：接管一个已 new 出来的 InternalXXHandle。
template <class InternalT>
WINPP_NODISCARD inline handle makeHandleOwned(HandleKind kind, InternalT* raw) {
    std::shared_ptr<InternalHandleBase> obj(raw);
    handle h;
    h.HandleID = insertHandle(obj, kind);
    h.kind = kind;
    return h;
}

// 内部使用：按 HandleID 查表并核对 Handle.kind，返回带引用生命周期的内部对象。
template <class InternalT>
WINPP_NODISCARD inline std::shared_ptr<InternalT> resolveHandle(const handle& h,
                                                                HandleKind expectedKind) noexcept {
    if (h.HandleID == 0 || h.kind != expectedKind) return std::shared_ptr<InternalT>();
    std::shared_ptr<InternalHandleBase> base = lockHandle(h.HandleID, expectedKind);
    if (!base) return std::shared_ptr<InternalT>();
    return std::static_pointer_cast<InternalT>(base);
}

// 内部使用：给内部回调构造一个同 HandleID 的临时 handle（增加一次引用）。
inline handle cloneHandle(unsigned long long id, HandleKind kind) noexcept {
    handle h;
    if (id != 0) {
        retainHandle(id);
        h.HandleID = id;
        h.kind = kind;
    }
    return h;
}

}  // namespace detail

// =====================================================================
// 底层 Win32 句柄的轻量 RAII 封装（供内部实现使用，也可直接作为低层工具）
// =====================================================================

template <class traits>
class BasicHandle {
public:
    typedef typename traits::value_type value_type;

    BasicHandle() noexcept : m_hHandle(traits::invalid()) {}

    explicit BasicHandle(value_type h) noexcept : m_hHandle(h) {}

    BasicHandle(BasicHandle&& other) noexcept : m_hHandle(other.release()) {}

    BasicHandle& operator=(BasicHandle&& other) noexcept {
        if (this != &other) reset(other.release());
        return *this;
    }

    BasicHandle(const BasicHandle&) = delete;
    BasicHandle& operator=(const BasicHandle&) = delete;

    ~BasicHandle() { reset(); }

    bool IsValid() const noexcept { return m_hHandle != traits::invalid(); }

    // 逃生通道
    value_type get() const noexcept { return m_hHandle; }

    // 放弃所有权
    value_type release() noexcept {
        const value_type h = m_hHandle;
        m_hHandle = traits::invalid();
        return h;
    }

    void reset(value_type h = traits::invalid()) noexcept {
        if (IsValid()) traits::close(m_hHandle);
        m_hHandle = h;
    }

    explicit operator bool() const noexcept { return IsValid(); }

private:
    value_type m_hHandle;
};

}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/handle_table.inl
// ============================================================
// 唯一实现源：统一句柄表（槽位复用池 + generation 唯一 ID + 引用计数）

#include <map>
#include <mutex>
#include <utility>
#include <vector>

namespace winpp {
namespace detail {

class HandleTable {
public:
    struct Slot {
        std::shared_ptr<InternalHandleBase> obj;
        HandleKind   kind;
        unsigned int generation;
        unsigned int refCount;
        bool         alive;

        Slot() : obj(), kind(HandleKind::invalid), generation(0), refCount(0), alive(false) {}
    };

    unsigned long long insert(const std::shared_ptr<InternalHandleBase>& obj, HandleKind kind) {
        std::lock_guard<std::mutex> lock(m_mutex);

        unsigned int idx = 0;
        std::vector<unsigned int>& pool = m_freePool[kind];
        if (!pool.empty()) {
            idx = pool.back();
            pool.pop_back();
        } else {
            idx = static_cast<unsigned int>(m_slots.size());
            m_slots.push_back(Slot());
        }

        Slot& s = m_slots[idx];
        ++s.generation;
        if (s.generation == 0) s.generation = 1;
        s.obj = obj;
        s.kind = kind;
        s.refCount = 1;   // 返回给调用方的那一个 handle
        s.alive = true;
        return makeID(idx, s.generation);
    }

    void retain(unsigned long long id) noexcept {
        std::lock_guard<std::mutex> lock(m_mutex);
        Slot* s = find(id);
        if (s != nullptr && s->alive && s->refCount != 0xffffffffu) {
            ++s->refCount;
        }
    }

    void release(unsigned long long id) noexcept {
        std::shared_ptr<InternalHandleBase> dying;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            Slot* s = find(id);
            if (s == nullptr || !s->alive || s->refCount == 0) return;

            --s->refCount;
            if (s->refCount == 0) {
                dying = std::move(s->obj);
                const HandleKind k = s->kind;
                s->kind = HandleKind::invalid;
                s->alive = false;
                m_freePool[k].push_back(indexOf(id));
            }
        }
        // dying 在锁外析构，允许资源释放逻辑间接访问句柄表。
    }

    std::shared_ptr<InternalHandleBase> lock(unsigned long long id, HandleKind kind) noexcept {
        std::shared_ptr<InternalHandleBase> obj;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            Slot* s = find(id);
            if (s == nullptr || !s->alive || s->kind != kind) {
                return obj;
            }
            obj = s->obj;
        }
        // 在表锁之外做存活探测（IsWindow 等系统调用），避免锁内回调。
        if (!obj || !obj->IsAlive()) return std::shared_ptr<InternalHandleBase>();
        return obj;
    }

    bool valid(unsigned long long id, HandleKind kind) noexcept {
        std::shared_ptr<InternalHandleBase> obj;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            Slot* s = find(id);
            if (s == nullptr || !s->alive || s->kind != kind || !s->obj) return false;
            obj = s->obj;
        }
        return obj->IsAlive();
    }

private:
    static unsigned long long makeID(unsigned int idx, unsigned int generation) noexcept {
        return (static_cast<unsigned long long>(generation) << 32) |
               static_cast<unsigned long long>(idx + 1u);
    }

    static unsigned int indexOf(unsigned long long id) noexcept {
        return static_cast<unsigned int>(id & 0xffffffffull) - 1u;
    }

    static unsigned int generationOf(unsigned long long id) noexcept {
        return static_cast<unsigned int>(id >> 32);
    }

    Slot* find(unsigned long long id) noexcept {
        if (id == 0) return nullptr;
        const unsigned int low = static_cast<unsigned int>(id & 0xffffffffull);
        if (low == 0) return nullptr;
        const unsigned int idx = low - 1u;
        if (idx >= m_slots.size()) return nullptr;
        Slot& s = m_slots[idx];
        if (s.generation != generationOf(id)) return nullptr;
        return &s;
    }

    std::mutex m_mutex;
    std::vector<Slot> m_slots;
    std::map<HandleKind, std::vector<unsigned int> > m_freePool;
};

inline HandleTable& handleTable() {
    static HandleTable* inst = new HandleTable();
    return *inst;
}

WINPP_INLINE void retainHandle(unsigned long long id) noexcept {
    if (id != 0) handleTable().retain(id);
}

WINPP_INLINE void releaseHandle(unsigned long long id) noexcept {
    if (id != 0) handleTable().release(id);
}

WINPP_INLINE unsigned long long insertHandle(const std::shared_ptr<InternalHandleBase>& obj,
                                             HandleKind kind) {
    return handleTable().insert(obj, kind);
}

WINPP_INLINE std::shared_ptr<InternalHandleBase> lockHandle(unsigned long long id,
                                                            HandleKind kind) noexcept {
    return handleTable().lock(id, kind);
}

WINPP_INLINE bool isValidHandle(unsigned long long id, HandleKind kind) noexcept {
    return handleTable().valid(id, kind);
}

}  // namespace detail
}  // namespace winpp
#endif

// ============================================================
// 来源: include/winpp/core/traits.hpp
// ============================================================
// WinAPI++ 句柄 traits 与常用句柄别名
//
// 这里集中 include <windows.h>，其余核心头尽量不碰它。


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <winsvc.h>

namespace winpp {

// 文件 / 管道等内核对象：无效值是 INVALID_HANDLE_VALUE
struct FileTraits {
    typedef HANDLE value_type;
    static value_type invalid() noexcept { return INVALID_HANDLE_VALUE; }
    static void close(value_type h) noexcept {
        if (h != INVALID_HANDLE_VALUE && h != nullptr) ::CloseHandle(h);
    }
};

// 事件 / 互斥量 / 信号量等同步对象：无效值是 nullptr
struct EventTraits {
    typedef HANDLE value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::CloseHandle(h); }
};

struct MutexTraits {
    typedef HANDLE value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::CloseHandle(h); }
};

struct SemaphoreTraits {
    typedef HANDLE value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::CloseHandle(h); }
};

// 模块（DLL）句柄：用 FreeLibrary 释放
struct ModuleTraits {
    typedef HMODULE value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::FreeLibrary(h); }
};

// 注册表键：用 RegCloseKey 释放
struct RegistryTraits {
    typedef HKEY value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::RegCloseKey(h); }
};

// 服务控制管理器 / 服务句柄：用 CloseServiceHandle 释放
struct ServiceTraits {
    typedef SC_HANDLE value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::CloseServiceHandle(h); }
};

// GDI 对象：统一用 DeleteObject 释放
struct PenTraits {
    typedef HPEN value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::DeleteObject(h); }
};

struct BrushTraits {
    typedef HBRUSH value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::DeleteObject(h); }
};

struct FontTraits {
    typedef HFONT value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::DeleteObject(h); }
};

struct BitmapTraits {
    typedef HBITMAP value_type;
    static value_type invalid() noexcept { return nullptr; }
    static void close(value_type h) noexcept { if (h != nullptr) ::DeleteObject(h); }
};

typedef BasicHandle<FileTraits>      FileHandle;
typedef BasicHandle<EventTraits>     EventHandle;
typedef BasicHandle<MutexTraits>     MutexHandle;
typedef BasicHandle<SemaphoreTraits> SemaphoreHandle;
typedef BasicHandle<ModuleTraits>    ModuleHandle;
typedef BasicHandle<ServiceTraits>   ServiceHandle;
typedef BasicHandle<RegistryTraits>  RegistryKey;
typedef BasicHandle<PenTraits>       PenHandle;
typedef BasicHandle<BrushTraits>     BrushHandle;
typedef BasicHandle<FontTraits>      FontHandle;
typedef BasicHandle<BitmapTraits>    BitmapHandle;

}  // namespace winpp


// ============================================================
// 来源: include/winpp/fs/file.hpp
// ============================================================
// WinAPI++ 文件对象
//
// 设计要点（见 Plan0 §6.6 精神）：
//   - RAII 持有 HANDLE，move-only。
//   - 入参一律 UTF-8 StringView，内部转 UTF-16。
//   - 读文本自动处理 UTF-8 BOM 与 UTF-16 BOM。


#include <string>
#include <utility>
#include <vector>

namespace winpp {
namespace fs {

enum class access {
    read,
    write,
    read_write
};

class WINPP_API file {
public:
    file() noexcept : m_hFile() {}
    explicit file(HANDLE h) noexcept : m_hFile(h) {}

    file(file&& other) noexcept : m_hFile(std::move(other.m_hFile)) {}
    file& operator=(file&& other) noexcept {
        if (this != &other) m_hFile = std::move(other.m_hFile);
        return *this;
    }

    file(const file&) = delete;
    file& operator=(const file&) = delete;

    ~file() {}

    bool   IsValid() const noexcept { return m_hFile.IsValid(); }
    HANDLE GetNative() const noexcept { return m_hFile.get(); }
    void   close() noexcept { m_hFile.reset(); }

    // 读整个文件为 UTF-8 文本（自动识别 BOM）。
    WINPP_NODISCARD result<String> ReadText() const;

    // 读整个文件为原始字节。
    WINPP_NODISCARD result<std::vector<unsigned char> > ReadAll() const;

    // 写入 UTF-8 文本。
    WINPP_NODISCARD result<void> write(StringView data);

    WINPP_NODISCARD result<unsigned long long> GetSize() const;

private:
    winpp::FileHandle m_hFile;
};

// 打开文件。write 模式使用 CREATE_ALWAYS（不存在则创建、存在则截断）。
// 返回统一句柄：Handle.kind == HandleKind::file。
WINPP_NODISCARD WINPP_API result<handle> open(StringView path, access acc);

// ---- 文件句柄操作（自由函数；第一参数为 HandleKind::file 的 handle）----
WINPP_NODISCARD WINPP_API result<String> ReadText(const handle& h);
WINPP_NODISCARD WINPP_API result<std::vector<unsigned char> > ReadAll(const handle& h);
WINPP_NODISCARD WINPP_API result<void> write(const handle& h, StringView data);
WINPP_NODISCARD WINPP_API result<unsigned long long> GetSize(const handle& h);
WINPP_NODISCARD WINPP_API result<HANDLE> GetNative(const handle& h);

}  // namespace fs
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/fs.inl
// ============================================================
// 唯一实现源：文件对象
// header-only 模式由 file.hpp 尾部 include；库模式由 src/fs.cpp include。

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstring>
#include <string>
#include <vector>

namespace winpp {
namespace detail {
struct InternalFileHandle : InternalHandleBase {
    fs::file m_file;
    explicit InternalFileHandle(fs::file&& f) : m_file(std::move(f)) {}
};
}  // namespace detail
namespace fs {

WINPP_INLINE result<std::vector<unsigned char> > file::ReadAll() const {
    if (!m_hFile.IsValid()) return winpp::error(6u, "file::ReadAll");  // ERROR_INVALID_HANDLE

    LARGE_INTEGER GetSize;
    GetSize.QuadPart = 0;
    if (!::GetFileSizeEx(m_hFile.get(), &GetSize)) return winpp::CaptureLastError("GetFileSizeEx");
    if (GetSize.QuadPart <= 0) return std::vector<unsigned char>();

    std::vector<unsigned char> buf(static_cast<std::size_t>(GetSize.QuadPart));
    std::size_t total = 0;
    while (total < buf.size()) {
        DWORD n = 0;
        const DWORD want = static_cast<DWORD>(buf.size() - total);
        if (!::ReadFile(m_hFile.get(), &buf[total], want, &n, nullptr)) {
            return winpp::CaptureLastError("ReadFile");
        }
        if (n == 0) break;
        total += n;
    }
    buf.resize(total);
    return buf;
}

WINPP_INLINE result<String> file::ReadText() const {
    WINPP_TRY(raw, ReadAll());

    const unsigned char* p = raw.empty() ? nullptr : &raw[0];
    const std::size_t n = raw.size();

    // UTF-8 BOM
    if (n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) {
        return String(reinterpret_cast<const char*>(p + 3), n - 3);
    }

    // UTF-16 LE BOM
    if (n >= 2 && p[0] == 0xFF && p[1] == 0xFE) {
        std::wstring w;
        w.reserve((n - 2) / 2);
        for (std::size_t i = 2; i + 1 < n; i += 2) {
            w.push_back(static_cast<wchar_t>(p[i] | (static_cast<unsigned>(p[i + 1]) << 8)));
        }
        return winpp::ToUtf8(winpp::WStringView(w.data(), w.size()));
    }

    // UTF-16 BE BOM
    if (n >= 2 && p[0] == 0xFE && p[1] == 0xFF) {
        std::wstring w;
        w.reserve((n - 2) / 2);
        for (std::size_t i = 2; i + 1 < n; i += 2) {
            w.push_back(static_cast<wchar_t>((static_cast<unsigned>(p[i]) << 8) | p[i + 1]));
        }
        return winpp::ToUtf8(winpp::WStringView(w.data(), w.size()));
    }

    return String(reinterpret_cast<const char*>(p), n);
}

WINPP_INLINE result<void> file::write(StringView data) {
    if (!m_hFile.IsValid()) return winpp::error(6u, "file::write");

    std::size_t total = 0;
    while (total < data.size()) {
        DWORD n = 0;
        const DWORD want = static_cast<DWORD>(data.size() - total);
        if (!::WriteFile(m_hFile.get(), data.data() + total, want, &n, nullptr)) {
            return winpp::CaptureLastError("WriteFile");
        }
        total += n;
    }
    return result<void>();
}

WINPP_INLINE result<unsigned long long> file::GetSize() const {
    if (!m_hFile.IsValid()) return winpp::error(6u, "file::GetSize");

    LARGE_INTEGER s;
    s.QuadPart = 0;
    if (!::GetFileSizeEx(m_hFile.get(), &s)) return winpp::CaptureLastError("GetFileSizeEx");
    return static_cast<unsigned long long>(s.QuadPart);
}

WINPP_INLINE result<handle> open(StringView path, access acc) {
    DWORD desired = 0;
    DWORD disposition = OPEN_EXISTING;
    switch (acc) {
        case access::read:
            desired = GENERIC_READ;
            break;
        case access::write:
            desired = GENERIC_WRITE;
            disposition = CREATE_ALWAYS;
            break;
        case access::read_write:
            desired = GENERIC_READ | GENERIC_WRITE;
            disposition = OPEN_ALWAYS;
            break;
    }

    const winpp::WideString wpath(path);
    const HANDLE h = ::CreateFileW(wpath.c_str(), desired, FILE_SHARE_READ, nullptr,
                                   disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return winpp::CaptureLastError("CreateFileW");
    return winpp::detail::makeHandle<winpp::detail::InternalFileHandle>(
        winpp::HandleKind::file, file(h));
}

WINPP_INLINE result<String> ReadText(const handle& h) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::ReadText");
    return p->m_file.ReadText();
}

WINPP_INLINE result<std::vector<unsigned char> > ReadAll(const handle& h) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::ReadAll");
    return p->m_file.ReadAll();
}

WINPP_INLINE result<void> write(const handle& h, StringView data) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::write");
    return p->m_file.write(data);
}

WINPP_INLINE result<unsigned long long> GetSize(const handle& h) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::GetSize");
    return p->m_file.GetSize();
}

WINPP_INLINE result<HANDLE> GetNative(const handle& h) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::GetNative");
    return p->m_file.GetNative();
}
}  // namespace fs
}  // namespace winpp
#endif

// ============================================================
// 来源: include/winpp/fs/path.hpp
// ============================================================
// WinAPI++ 路径工具


#include <string>

namespace winpp {
namespace fs {

// 拼接两段路径，自动补反斜杠；b 为绝对路径时直接返回 b。
WINPP_NODISCARD WINPP_API String join(StringView a, StringView b);

// 展开为绝对路径（GetFullPathNameW）。
WINPP_NODISCARD WINPP_API result<String> GetFullPath(StringView p);

// 文件或目录是否存在。
WINPP_NODISCARD WINPP_API bool exists(StringView p);

// 删除文件。
WINPP_NODISCARD WINPP_API result<void> remove(StringView p);

// 取系统已知文件夹（CSIDL_APPDATA / CSIDL_LOCAL_APPDATA / CSIDL_PROFILE 等）。
WINPP_NODISCARD WINPP_API result<String> GetKnownFolder(int csidl);

}  // namespace fs
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/path.inl
// ============================================================
// 唯一实现源：路径工具

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>

#include <string>

namespace winpp {
namespace fs {

WINPP_INLINE String join(StringView a, StringView b) {
    if (a.empty()) return String(b.data(), b.size());
    if (b.empty()) return String(a.data(), a.size());

    // b 是绝对路径（盘符或 UNC）时直接返回 b
    if (b.size() >= 2 && b[1] == ':') return String(b.data(), b.size());
    if (b.size() >= 2 && b[0] == '\\' && b[1] == '\\') return String(b.data(), b.size());

    String r(a.data(), a.size());
    const char last = r.empty() ? '\0' : r[r.size() - 1];
    if (last != '\\' && last != '/') r.push_back('\\');
    r.append(b.data(), b.size());
    return r;
}

WINPP_INLINE result<String> GetFullPath(StringView p) {
    const winpp::WideString wp(p);
    const DWORD need = ::GetFullPathNameW(wp.c_str(), 0, nullptr, nullptr);
    if (need == 0) return winpp::CaptureLastError("GetFullPathNameW");

    std::wstring buf(static_cast<std::size_t>(need), L'\0');
    const DWORD n = ::GetFullPathNameW(wp.c_str(), need, &buf[0], nullptr);
    if (n == 0) return winpp::CaptureLastError("GetFullPathNameW");
    buf.resize(n);
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

WINPP_INLINE bool exists(StringView p) {
    const winpp::WideString wp(p);
    return ::GetFileAttributesW(wp.c_str()) != INVALID_FILE_ATTRIBUTES;
}

WINPP_INLINE result<void> remove(StringView p) {
    const winpp::WideString wp(p);
    if (!::DeleteFileW(wp.c_str())) return winpp::CaptureLastError("DeleteFileW");
    return result<void>();
}

WINPP_INLINE result<String> GetKnownFolder(int csidl) {
    wchar_t buf[MAX_PATH];
    const HRESULT hr = ::SHGetFolderPathW(nullptr, csidl, nullptr, 0, buf);
    if (FAILED(hr)) {
        const DWORD code = static_cast<DWORD>(hr);
        if (HRESULT_FACILITY(code) == FACILITY_WIN32) {
            return winpp::error(static_cast<unsigned long>(HRESULT_CODE(code)), "SHGetFolderPathW");
        }
        return winpp::MakeError(winpp::WinPPErrorCode::shellFailure, "SHGetFolderPathW");
    }
    return winpp::ToUtf8(winpp::WStringView(buf));
}

}  // namespace fs
}  // namespace winpp
#endif


// ============================================================
// 来源: include/winpp/io/stream.hpp
// ============================================================
// WinAPI++ 同/异步文件/控制台 IO 流
//
// 层次：
//   Stream
//    ├── InStream  ── FileInStream  ── SyncFileInStream / AsyncFileInStream
//    │              └ ConsoleInStream ── SyncConsoleInStream / AsyncConsoleInStream
//    └── OutStream ── FileOutStream  ── SyncFileOutStream / AsyncFileOutStream
//                   └ ConsoleOutStream ── SyncConsoleOutStream / AsyncConsoleOutStream
//
// InStream / OutStream 冻结公共 API：所有 In 类共享相同方法集合，所有 Out 类共享相同方法集合；
// 具体实现由受保护虚钩子完成。Sync 类直接阻塞调用 Win32，Async 类把操作排入线程池上的
// 每流串行队列（保持同一流的操作顺序），通过 IoTask 返回结果。


// ============================================================
// 来源: include/winpp/io/task.hpp
// ============================================================
// WinAPI++ IO 异步任务：统一同步/异步流的结果载体（线程安全、可等待）


#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <utility>

namespace winpp {
namespace io {

namespace detail {

// 共享任务状态：工作线程 Complete，调用方 Wait/WaitFor。
template <class T>
class TaskState {
public:
    TaskState() : m_done(false), m_result() {}

    void Complete(result<T>&& value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_done) return;
        m_result.reset(new result<T>(std::move(value)));
        m_done = true;
        m_cv.notify_all();
    }

    bool IsReady() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_done;
    }

    bool WaitFor(unsigned long timeout_ms) {
        std::unique_lock<std::mutex> lock(m_mutex);
        if (m_done) return true;
        return m_cv.wait_for(lock, std::chrono::milliseconds(static_cast<long long>(timeout_ms)),
                             [this]() { return m_done; });
    }

    // 等待完成并取走结果（单消费语义；重复 Wait 返回 taskConsumed）。
    result<T> Wait() {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this]() { return m_done; });
        if (!m_result) {
            return winpp::MakeError(winpp::WinPPErrorCode::taskConsumed, "io::IoTask::Wait");
        }
        result<T> out = std::move(*m_result);
        m_result.reset();
        return out;
    }

private:
    mutable std::mutex m_mutex;
    std::condition_variable m_cv;
    bool m_done;
    std::unique_ptr<result<T> > m_result;
};

}  // namespace detail

template <class T>
class IoTask {
public:
    IoTask() noexcept : m_state() {}

    explicit IoTask(std::shared_ptr<detail::TaskState<T> > state) noexcept
        : m_state(std::move(state)) {}

    bool IsValid() const noexcept { return static_cast<bool>(m_state); }

    bool IsReady() const noexcept {
        return m_state ? m_state->IsReady() : false;
    }

    bool WaitFor(unsigned long timeout_ms) {
        return m_state ? m_state->WaitFor(timeout_ms) : false;
    }

    WINPP_NODISCARD result<T> Wait() {
        if (!m_state) {
            return winpp::MakeError(winpp::WinPPErrorCode::invalidTask, "io::IoTask::Wait");
        }
        return m_state->Wait();
    }

    WINPP_NODISCARD result<T> Get() { return Wait(); }

private:
    std::shared_ptr<detail::TaskState<T> > m_state;
};

namespace detail {

template <class T>
inline IoTask<T> MakeReadyTask(result<T> value) {
    std::shared_ptr<TaskState<T> > state = std::make_shared<TaskState<T> >();
    state->Complete(std::move(value));
    return IoTask<T>(state);
}

}  // namespace detail

}  // namespace io
}  // namespace winpp

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstddef>
#include <memory>
#include <vector>

namespace winpp {
namespace io {

namespace detail {
class SerialQueue;
}  // namespace detail

// ---------------------------------------------------------------------------
// 公共基类：持有资源 Handle 与原生句柄（不负责关闭，由统一句柄表管理）
// ---------------------------------------------------------------------------
class Stream {
public:
    virtual ~Stream();

    Stream(const Stream&) = delete;
    Stream& operator=(const Stream&) = delete;

    // 流是否有效：构造时句柄校验通过且句柄表仍存活。
    bool IsValid() const noexcept;
    const winpp::handle& GetHandle() const noexcept { return m_handle; }

    // 显式等待当前流队列中已提交的任务全部完成（队列屏障，不产生额外 I/O）。
    // Sync 流没有异步队列，立即成功；Async 流会阻塞到调用时排在队列前面的全部任务完成。
    // 注意：与 OutStream::Flush()（文件 FlushFileBuffers / 控制台无操作）语义不同。
    WINPP_NODISCARD result<void> flush();

protected:
    Stream() noexcept;

    // 队列排空钩子：Sync 流默认成功，Async 流覆盖为串行队列屏障等待。
    virtual result<void> FlushPendingImpl();

    winpp::handle m_handle;
    HANDLE m_hNative;
    bool m_valid;
};

// ---------------------------------------------------------------------------
// 输入流（冻结 API；具体类只实现受保护钩子）
// ---------------------------------------------------------------------------
class InStream : public Stream {
public:
    ~InStream() override;

    // 同步读取最多 size 字节到 buffer（阻塞直到有数据/EOF/错误）；返回实际字节数，EOF 为 0。
    WINPP_NODISCARD result<std::size_t> Read(void* buffer, std::size_t size);
    // 同步读取最多 maxBytes 字节，返回实际读到的字节（EOF 为空 vector）。
    WINPP_NODISCARD result<std::vector<unsigned char> > Read(std::size_t maxBytes);
    // 同步读到 EOF。
    WINPP_NODISCARD result<std::vector<unsigned char> > ReadAll();

    // 异步读取最多 maxBytes 字节（结果在 IoTask 中）。
    WINPP_NODISCARD IoTask<std::vector<unsigned char> > ReadAsync(std::size_t maxBytes);
    // 异步读到 EOF。
    WINPP_NODISCARD IoTask<std::vector<unsigned char> > ReadAllAsync();

protected:
    InStream() noexcept;

    virtual result<std::size_t> ReadSome(void* buffer, std::size_t size) = 0;
    virtual IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) = 0;
    virtual IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() = 0;
};

// ---------------------------------------------------------------------------
// 输出流（冻结 API；具体类只实现受保护钩子）
// ---------------------------------------------------------------------------
class OutStream : public Stream {
public:
    ~OutStream() override;

    // 同步写（可能部分写）；返回实际写入字节数。
    WINPP_NODISCARD result<std::size_t> Write(const void* data, std::size_t size);
    WINPP_NODISCARD result<std::size_t> Write(StringView text);
    // 同步写完整个缓冲区（循环直到全部写入或出错）。
    WINPP_NODISCARD result<void> WriteAll(const void* data, std::size_t size);
    WINPP_NODISCARD result<void> WriteAll(StringView text);
    // 刷新缓冲（文件：FlushFileBuffers；控制台输出：无操作成功）。
    WINPP_NODISCARD result<void> Flush();

    // 异步写：data 由任务拥有（vector 版本 move 进去；StringView 版本复制字节）。
    WINPP_NODISCARD IoTask<std::size_t> WriteAsync(std::vector<unsigned char> data);
    WINPP_NODISCARD IoTask<std::size_t> WriteAsync(StringView text);
    WINPP_NODISCARD IoTask<void> WriteAllAsync(std::vector<unsigned char> data);
    WINPP_NODISCARD IoTask<void> WriteAllAsync(StringView text);
    WINPP_NODISCARD IoTask<void> FlushAsync();

protected:
    OutStream() noexcept;

    virtual result<std::size_t> WriteSome(const void* data, std::size_t size) = 0;
    virtual result<void> FlushImpl() = 0;
    virtual IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) = 0;
    virtual IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) = 0;
    virtual IoTask<void> FlushAsyncImpl() = 0;
};

// ---------------------------------------------------------------------------
// 中间层：File 版 / Console 版（受保护构造，抽象基类）
// ---------------------------------------------------------------------------
class FileInStream : public InStream {
protected:
    explicit FileInStream(const winpp::handle& file);
};

class ConsoleInStream : public InStream {
protected:
    explicit ConsoleInStream(const winpp::handle& console);
};

class FileOutStream : public OutStream {
protected:
    explicit FileOutStream(const winpp::handle& file);
};

class ConsoleOutStream : public OutStream {
protected:
    explicit ConsoleOutStream(const winpp::handle& console);
};

// ---------------------------------------------------------------------------
// 叶子类：File / Console × Sync / Async
// ---------------------------------------------------------------------------
class SyncFileInStream : public FileInStream {
public:
    explicit SyncFileInStream(const winpp::handle& file);
protected:
    result<std::size_t> ReadSome(void* buffer, std::size_t size) override;
    IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) override;
    IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() override;
};

class AsyncFileInStream : public FileInStream {
public:
    explicit AsyncFileInStream(const winpp::handle& file);
protected:
    result<std::size_t> ReadSome(void* buffer, std::size_t size) override;
    IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) override;
    IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() override;
    result<void> FlushPendingImpl() override;
private:
    std::shared_ptr<detail::SerialQueue> m_queue;
};

class SyncConsoleInStream : public ConsoleInStream {
public:
    explicit SyncConsoleInStream(const winpp::handle& console);
protected:
    result<std::size_t> ReadSome(void* buffer, std::size_t size) override;
    IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) override;
    IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() override;
};

class AsyncConsoleInStream : public ConsoleInStream {
public:
    explicit AsyncConsoleInStream(const winpp::handle& console);
protected:
    result<std::size_t> ReadSome(void* buffer, std::size_t size) override;
    IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) override;
    IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() override;
    result<void> FlushPendingImpl() override;
private:
    std::shared_ptr<detail::SerialQueue> m_queue;
};

class SyncFileOutStream : public FileOutStream {
public:
    explicit SyncFileOutStream(const winpp::handle& file);
protected:
    result<std::size_t> WriteSome(const void* data, std::size_t size) override;
    result<void> FlushImpl() override;
    IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> FlushAsyncImpl() override;
};

class AsyncFileOutStream : public FileOutStream {
public:
    explicit AsyncFileOutStream(const winpp::handle& file);
protected:
    result<std::size_t> WriteSome(const void* data, std::size_t size) override;
    result<void> FlushImpl() override;
    IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> FlushAsyncImpl() override;
    result<void> FlushPendingImpl() override;
private:
    std::shared_ptr<detail::SerialQueue> m_queue;
};

class SyncConsoleOutStream : public ConsoleOutStream {
public:
    explicit SyncConsoleOutStream(const winpp::handle& console);
protected:
    result<std::size_t> WriteSome(const void* data, std::size_t size) override;
    result<void> FlushImpl() override;
    IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> FlushAsyncImpl() override;
};

class AsyncConsoleOutStream : public ConsoleOutStream {
public:
    explicit AsyncConsoleOutStream(const winpp::handle& console);
protected:
    result<std::size_t> WriteSome(const void* data, std::size_t size) override;
    result<void> FlushImpl() override;
    IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> FlushAsyncImpl() override;
    result<void> FlushPendingImpl() override;
private:
    std::shared_ptr<detail::SerialQueue> m_queue;
};

// ---------------------------------------------------------------------------
// 控制台标准句柄（HandleKind::console；不关闭进程标准句柄）
// ---------------------------------------------------------------------------
WINPP_NODISCARD result<winpp::handle> GetConsoleIn();
WINPP_NODISCARD result<winpp::handle> GetConsoleOut();
WINPP_NODISCARD result<winpp::handle> GetConsoleErr();

}  // namespace io
}  // namespace winpp


// ============================================================
// 来源: include/winpp/detail/io.inl
// ============================================================
// 唯一实现源：同/异步文件/控制台 IO 流（全部 inline，三形态共用）

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <new>
#include <thread>
#include <utility>
#include <vector>

namespace winpp {
namespace detail {

// 控制台标准句柄：不拥有、不关闭进程标准句柄（stdin/stdout/stderr）。
struct InternalConsoleHandle : InternalHandleBase {
    enum class Direction {
        input,
        output,
        error
    };

    HANDLE    m_h;
    Direction m_direction;

    InternalConsoleHandle(HANDLE h, Direction direction) noexcept
        : m_h(h), m_direction(direction) {}

    bool IsAlive() const noexcept override {
        return m_h != nullptr && m_h != INVALID_HANDLE_VALUE;
    }
};

}  // namespace detail

namespace io {
namespace detail {

// ---------------------------------------------------------------------------
// 全局 IO 线程池：惰性创建、进程级泄漏单例（线程阻塞在条件变量上直到进程结束）
// ---------------------------------------------------------------------------
class ThreadPool {
public:
    static ThreadPool& Instance() {
        static ThreadPool* instance = new ThreadPool();
        return *instance;
    }

    void Post(std::function<void()> job) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_jobs.push_back(std::move(job));
        m_cv.notify_one();
    }

private:
    ThreadPool() : m_stop(false) {
        unsigned int count = std::thread::hardware_concurrency();
        if (count < 4u) count = 4u;
        if (count > 16u) count = 16u;
        for (unsigned int i = 0; i < count; ++i) {
            std::thread([this]() { Worker(); }).detach();
        }
    }

    void Worker() {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                m_cv.wait(lock, [this]() { return m_stop || !m_jobs.empty(); });
                if (m_stop && m_jobs.empty()) return;
                job = std::move(m_jobs.front());
                m_jobs.pop_front();
            }
            try {
                job();
            } catch (...) {
                // 任务正常路径自行完成 TaskState；此处仅防线程意外终止。
            }
        }
    }

    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::deque<std::function<void()> > m_jobs;
    bool m_stop;
};

// ---------------------------------------------------------------------------
// 每流串行队列：同一流的异步操作 FIFO 执行，由线程池驱动（无每流常驻线程）
// ---------------------------------------------------------------------------
class SerialQueue : public std::enable_shared_from_this<SerialQueue> {
public:
    void Enqueue(std::function<void()> job) {
        bool start = false;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_jobs.push_back(std::move(job));
            if (!m_running) {
                m_running = true;
                start = true;
            }
        }
        if (start) {
            std::shared_ptr<SerialQueue> self = shared_from_this();
            ThreadPool::Instance().Post([self]() { self->Drain(); });
        }
    }

private:
    void Drain() {
        for (;;) {
            std::function<void()> job;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if (m_jobs.empty()) {
                    m_running = false;
                    return;
                }
                job = std::move(m_jobs.front());
                m_jobs.pop_front();
            }
            try {
                job();
            } catch (...) {
                // 同 ThreadPool：防线程终止；任务正常路径自行完成。
            }
        }
    }

    std::mutex m_mutex;
    std::deque<std::function<void()> > m_jobs;
    bool m_running = false;
};

// ---------------------------------------------------------------------------
// Win32 读写基础
// ---------------------------------------------------------------------------
inline bool IsInvalidHandle(HANDLE h) noexcept {
    return h == nullptr || h == INVALID_HANDLE_VALUE;
}

inline winpp::error ErrorFromCode(DWORD code, const char* context) {
    if (code == 0) {
        return winpp::MakeError(winpp::WinPPErrorCode::lastErrorUnavailable, context);
    }
    return winpp::error(static_cast<unsigned long>(code), context);
}

inline result<std::size_t> ReadFileSome(HANDLE h, void* buffer, std::size_t size,
                                        const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (size == 0) return static_cast<std::size_t>(0);
    if (buffer == nullptr) return winpp::error(87u, context);

    const std::size_t maxChunk = static_cast<std::size_t>(0xFFFFFFFFu);
    const DWORD want = static_cast<DWORD>(size > maxChunk ? maxChunk : size);
    DWORD got = 0;
    if (!::ReadFile(h, buffer, want, &got, nullptr)) {
        const DWORD err = ::GetLastError();
        if (err == ERROR_BROKEN_PIPE || err == ERROR_HANDLE_EOF) {
            return static_cast<std::size_t>(0);  // 管道/文件 EOF
        }
        return ErrorFromCode(err, context);
    }
    return static_cast<std::size_t>(got);
}

inline result<std::size_t> WriteFileSome(HANDLE h, const void* data, std::size_t size,
                                         const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (size == 0) return static_cast<std::size_t>(0);
    if (data == nullptr) return winpp::error(87u, context);

    const std::size_t maxChunk = static_cast<std::size_t>(0xFFFFFFFFu);
    const DWORD want = static_cast<DWORD>(size > maxChunk ? maxChunk : size);
    DWORD wrote = 0;
    if (!::WriteFile(h, data, want, &wrote, nullptr)) {
        return ErrorFromCode(::GetLastError(), context);
    }
    return static_cast<std::size_t>(wrote);
}

inline result<void> FlushFileSome(HANDLE h, const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (!::FlushFileBuffers(h)) return ErrorFromCode(::GetLastError(), context);
    return result<void>();
}

inline result<std::vector<unsigned char> > ReadVectorSync(HANDLE h, std::size_t maxBytes,
                                                          const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (maxBytes == 0) return std::vector<unsigned char>();

    std::vector<unsigned char> buf(maxBytes);
    result<std::size_t> r = ReadFileSome(h, buf.data(), maxBytes, context);
    if (!r) return r.error();
    buf.resize(static_cast<std::size_t>(r.value()));
    return result<std::vector<unsigned char> >(std::move(buf));
}

inline result<std::vector<unsigned char> > ReadAllSync(HANDLE h, const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);

    std::vector<unsigned char> out;
    unsigned char chunk[16384];
    for (;;) {
        result<std::size_t> r = ReadFileSome(h, chunk, sizeof(chunk), context);
        if (!r) return r.error();
        if (r.value() == 0) break;
        out.insert(out.end(), chunk, chunk + r.value());
    }
    return result<std::vector<unsigned char> >(std::move(out));
}

inline result<void> WriteAllSync(HANDLE h, const void* data, std::size_t size,
                                 const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (size == 0) return result<void>();
    if (data == nullptr) return winpp::error(87u, context);

    const unsigned char* p = static_cast<const unsigned char*>(data);
    std::size_t left = size;
    while (left > 0) {
        result<std::size_t> r = WriteFileSome(h, p, left, context);
        if (!r) return r.error();
        if (r.value() == 0) return winpp::error(29u, context);  // ERROR_WRITE_FAULT
        p += r.value();
        left -= r.value();
    }
    return result<void>();
}

inline std::vector<unsigned char> CopyBytes(StringView text) {
    std::vector<unsigned char> data;
    if (!text.empty() && text.data() != nullptr) {
        const unsigned char* p = reinterpret_cast<const unsigned char*>(text.data());
        data.assign(p, p + text.size());
    }
    return data;
}

// ---------------------------------------------------------------------------
// 异步操作构造器：任务持有 handle 副本保活，完成 TaskState
// ---------------------------------------------------------------------------
inline IoTask<std::size_t> EnqueueReadSome(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, void* buffer, std::size_t size, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(6u, context)));
    }
    if (size == 0) return MakeReadyTask<std::size_t>(result<std::size_t>(static_cast<std::size_t>(0)));
    if (buffer == nullptr) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(87u, context)));
    }

    std::shared_ptr<TaskState<std::size_t> > core = std::make_shared<TaskState<std::size_t> >();
    queue->Enqueue([core, keeper, h, buffer, size, context]() {
        (void)keeper;
        core->Complete(ReadFileSome(h, buffer, size, context));
    });
    return IoTask<std::size_t>(core);
}

inline IoTask<std::vector<unsigned char> > EnqueueReadVector(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, std::size_t maxBytes, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, context)));
    }
    if (maxBytes == 0) {
        return MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(std::vector<unsigned char>()));
    }

    std::shared_ptr<TaskState<std::vector<unsigned char> > > core =
        std::make_shared<TaskState<std::vector<unsigned char> > >();
    std::shared_ptr<std::vector<unsigned char> > buf =
        std::make_shared<std::vector<unsigned char> >(maxBytes);
    queue->Enqueue([core, buf, keeper, h, maxBytes, context]() {
        (void)keeper;
        try {
            result<std::size_t> r = ReadFileSome(h, buf->data(), maxBytes, context);
            if (!r) {
                core->Complete(result<std::vector<unsigned char> >(r.error()));
                return;
            }
            buf->resize(static_cast<std::size_t>(r.value()));
            core->Complete(result<std::vector<unsigned char> >(std::move(*buf)));
        } catch (...) {
            core->Complete(result<std::vector<unsigned char> >(winpp::error(8u, context)));
        }
    });
    return IoTask<std::vector<unsigned char> >(core);
}

inline IoTask<std::vector<unsigned char> > EnqueueReadAll(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, context)));
    }

    std::shared_ptr<TaskState<std::vector<unsigned char> > > core =
        std::make_shared<TaskState<std::vector<unsigned char> > >();
    queue->Enqueue([core, keeper, h, context]() {
        (void)keeper;
        try {
            result<std::vector<unsigned char> > r = ReadAllSync(h, context);
            core->Complete(std::move(r));
        } catch (...) {
            core->Complete(result<std::vector<unsigned char> >(winpp::error(8u, context)));
        }
    });
    return IoTask<std::vector<unsigned char> >(core);
}

inline IoTask<std::size_t> EnqueueWriteRaw(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, const void* data, std::size_t size, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(6u, context)));
    }
    if (size == 0) return MakeReadyTask<std::size_t>(result<std::size_t>(static_cast<std::size_t>(0)));
    if (data == nullptr) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(87u, context)));
    }

    std::shared_ptr<TaskState<std::size_t> > core = std::make_shared<TaskState<std::size_t> >();
    queue->Enqueue([core, keeper, h, data, size, context]() {
        (void)keeper;
        core->Complete(WriteFileSome(h, data, size, context));
    });
    return IoTask<std::size_t>(core);
}

inline IoTask<std::size_t> EnqueueWriteVector(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, std::vector<unsigned char>&& data, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(6u, context)));
    }
    if (data.empty()) return MakeReadyTask<std::size_t>(result<std::size_t>(static_cast<std::size_t>(0)));

    std::shared_ptr<TaskState<std::size_t> > core = std::make_shared<TaskState<std::size_t> >();
    std::shared_ptr<std::vector<unsigned char> > buf =
        std::make_shared<std::vector<unsigned char> >(std::move(data));
    queue->Enqueue([core, buf, keeper, h, context]() {
        (void)keeper;
        try {
            core->Complete(WriteFileSome(h, buf->data(), buf->size(), context));
        } catch (...) {
            core->Complete(result<std::size_t>(winpp::error(8u, context)));
        }
    });
    return IoTask<std::size_t>(core);
}

inline IoTask<void> EnqueueWriteAll(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, std::vector<unsigned char>&& data, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<void>(result<void>(winpp::error(6u, context)));
    }
    if (data.empty()) return MakeReadyTask<void>(result<void>());

    std::shared_ptr<TaskState<void> > core = std::make_shared<TaskState<void> >();
    std::shared_ptr<std::vector<unsigned char> > buf =
        std::make_shared<std::vector<unsigned char> >(std::move(data));
    queue->Enqueue([core, buf, keeper, h, context]() {
        (void)keeper;
        try {
            result<void> r = WriteAllSync(h, buf->data(), buf->size(), context);
            core->Complete(std::move(r));
        } catch (...) {
            core->Complete(result<void>(winpp::error(8u, context)));
        }
    });
    return IoTask<void>(core);
}

inline IoTask<void> EnqueueFlush(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, bool console, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<void>(result<void>(winpp::error(6u, context)));
    }

    std::shared_ptr<TaskState<void> > core = std::make_shared<TaskState<void> >();
    queue->Enqueue([core, keeper, h, console, context]() {
        (void)keeper;
        if (console) {
            core->Complete(result<void>());
            return;
        }
        core->Complete(FlushFileSome(h, context));
    });
    return IoTask<void>(core);
}

// 队列屏障：等待调用前已提交到该 SerialQueue 的所有任务完成，不产生 I/O。
inline result<void> FlushQueue(const std::shared_ptr<SerialQueue>& queue,
                               const char* context) {
    if (!queue) return winpp::error(6u, context);

    std::shared_ptr<TaskState<void> > core = std::make_shared<TaskState<void> >();
    queue->Enqueue([core]() {
        core->Complete(result<void>());
    });
    return IoTask<void>(core).Wait();
}

}  // namespace detail

// ---------------------------------------------------------------------------
// Stream 基类与 InStream / OutStream 冻结 API 实现
// ---------------------------------------------------------------------------
inline Stream::Stream() noexcept : m_handle(), m_hNative(nullptr), m_valid(false) {}
inline Stream::~Stream() {}
inline bool Stream::IsValid() const noexcept {
    return m_valid && !detail::IsInvalidHandle(m_hNative) && winpp::IsValid(m_handle);
}
inline result<void> Stream::FlushPendingImpl() {
    return result<void>();
}
inline result<void> Stream::flush() {
    if (!IsValid()) return winpp::error(6u, "io::Stream::flush");
    return FlushPendingImpl();
}

inline InStream::InStream() noexcept : Stream() {}
inline InStream::~InStream() {}
inline OutStream::OutStream() noexcept : Stream() {}
inline OutStream::~OutStream() {}

inline result<std::size_t> InStream::Read(void* buffer, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::InStream::Read");
    if (size == 0) return static_cast<std::size_t>(0);
    if (buffer == nullptr) return winpp::error(87u, "io::InStream::Read");
    return ReadSome(buffer, size);
}

inline result<std::vector<unsigned char> > InStream::Read(std::size_t maxBytes) {
    if (!IsValid()) return winpp::error(6u, "io::InStream::Read");
    if (maxBytes == 0) return std::vector<unsigned char>();

    std::vector<unsigned char> buf(maxBytes);
    result<std::size_t> r = ReadSome(buf.data(), maxBytes);
    if (!r) return r.error();
    buf.resize(static_cast<std::size_t>(r.value()));
    return result<std::vector<unsigned char> >(std::move(buf));
}

inline result<std::vector<unsigned char> > InStream::ReadAll() {
    if (!IsValid()) return winpp::error(6u, "io::InStream::ReadAll");

    std::vector<unsigned char> out;
    unsigned char chunk[16384];
    for (;;) {
        result<std::size_t> r = ReadSome(chunk, sizeof(chunk));
        if (!r) return r.error();
        if (r.value() == 0) break;
        out.insert(out.end(), chunk, chunk + r.value());
    }
    return result<std::vector<unsigned char> >(std::move(out));
}

inline IoTask<std::vector<unsigned char> > InStream::ReadAsync(std::size_t maxBytes) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::InStream::ReadAsync")));
    }
    return ReadAsyncImpl(maxBytes);
}

inline IoTask<std::vector<unsigned char> > InStream::ReadAllAsync() {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::InStream::ReadAllAsync")));
    }
    return ReadAllAsyncImpl();
}

inline result<std::size_t> OutStream::Write(const void* data, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::OutStream::Write");
    if (size == 0) return static_cast<std::size_t>(0);
    if (data == nullptr) return winpp::error(87u, "io::OutStream::Write");
    return WriteSome(data, size);
}

inline result<std::size_t> OutStream::Write(StringView text) {
    return Write(text.data(), text.size());
}

inline result<void> OutStream::WriteAll(const void* data, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::OutStream::WriteAll");
    if (size == 0) return result<void>();
    if (data == nullptr) return winpp::error(87u, "io::OutStream::WriteAll");

    const unsigned char* p = static_cast<const unsigned char*>(data);
    std::size_t left = size;
    while (left > 0) {
        result<std::size_t> r = WriteSome(p, left);
        if (!r) return r.error();
        if (r.value() == 0) return winpp::error(29u, "io::OutStream::WriteAll");  // ERROR_WRITE_FAULT
        p += r.value();
        left -= r.value();
    }
    return result<void>();
}

inline result<void> OutStream::WriteAll(StringView text) {
    return WriteAll(text.data(), text.size());
}

inline result<void> OutStream::Flush() {
    if (!IsValid()) return winpp::error(6u, "io::OutStream::Flush");
    return FlushImpl();
}

inline IoTask<std::size_t> OutStream::WriteAsync(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::OutStream::WriteAsync")));
    }
    return WriteAsyncImpl(std::move(data));
}

inline IoTask<std::size_t> OutStream::WriteAsync(StringView text) {
    return WriteAsync(detail::CopyBytes(text));
}

inline IoTask<void> OutStream::WriteAllAsync(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(result<void>(winpp::error(6u, "io::OutStream::WriteAllAsync")));
    }
    return WriteAllAsyncImpl(std::move(data));
}

inline IoTask<void> OutStream::WriteAllAsync(StringView text) {
    return WriteAllAsync(detail::CopyBytes(text));
}

inline IoTask<void> OutStream::FlushAsync() {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(result<void>(winpp::error(6u, "io::OutStream::FlushAsync")));
    }
    return FlushAsyncImpl();
}

// ---------------------------------------------------------------------------
// File / Console 中间层构造
// ---------------------------------------------------------------------------
inline FileInStream::FileInStream(const winpp::handle& file) : InStream() {
    if (!winpp::IsValid(file) || file.kind != winpp::HandleKind::file) return;
    result<HANDLE> native = winpp::fs::GetNative(file);
    if (!native) return;
    if (detail::IsInvalidHandle(native.value())) return;
    m_handle = file;
    m_hNative = native.value();
    m_valid = true;
}

inline ConsoleInStream::ConsoleInStream(const winpp::handle& console) : InStream() {
    if (!winpp::IsValid(console) || console.kind != winpp::HandleKind::console) return;
    std::shared_ptr<winpp::detail::InternalConsoleHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalConsoleHandle>(
            console, winpp::HandleKind::console);
    if (!p || p->m_direction != winpp::detail::InternalConsoleHandle::Direction::input) return;
    if (detail::IsInvalidHandle(p->m_h)) return;
    m_handle = console;
    m_hNative = p->m_h;
    m_valid = true;
}

inline FileOutStream::FileOutStream(const winpp::handle& file) : OutStream() {
    if (!winpp::IsValid(file) || file.kind != winpp::HandleKind::file) return;
    result<HANDLE> native = winpp::fs::GetNative(file);
    if (!native) return;
    if (detail::IsInvalidHandle(native.value())) return;
    m_handle = file;
    m_hNative = native.value();
    m_valid = true;
}

inline ConsoleOutStream::ConsoleOutStream(const winpp::handle& console) : OutStream() {
    if (!winpp::IsValid(console) || console.kind != winpp::HandleKind::console) return;
    std::shared_ptr<winpp::detail::InternalConsoleHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalConsoleHandle>(
            console, winpp::HandleKind::console);
    if (!p) return;
    if (p->m_direction != winpp::detail::InternalConsoleHandle::Direction::output &&
        p->m_direction != winpp::detail::InternalConsoleHandle::Direction::error) return;
    if (detail::IsInvalidHandle(p->m_h)) return;
    m_handle = console;
    m_hNative = p->m_h;
    m_valid = true;
}

// ---------------------------------------------------------------------------
// SyncFileInStream / AsyncFileInStream
// ---------------------------------------------------------------------------
inline SyncFileInStream::SyncFileInStream(const winpp::handle& file) : FileInStream(file) {}

inline result<std::size_t> SyncFileInStream::ReadSome(void* buffer, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::SyncFileInStream::Read");
    return detail::ReadFileSome(m_hNative, buffer, size, "io::SyncFileInStream::Read");
}

inline IoTask<std::vector<unsigned char> > SyncFileInStream::ReadAsyncImpl(std::size_t maxBytes) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::SyncFileInStream::ReadAsync")));
    }
    return detail::MakeReadyTask<std::vector<unsigned char> >(
        detail::ReadVectorSync(m_hNative, maxBytes, "io::SyncFileInStream::ReadAsync"));
}

inline IoTask<std::vector<unsigned char> > SyncFileInStream::ReadAllAsyncImpl() {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::SyncFileInStream::ReadAllAsync")));
    }
    return detail::MakeReadyTask<std::vector<unsigned char> >(
        detail::ReadAllSync(m_hNative, "io::SyncFileInStream::ReadAllAsync"));
}

inline AsyncFileInStream::AsyncFileInStream(const winpp::handle& file) : FileInStream(file) {
    if (m_valid) m_queue = std::make_shared<detail::SerialQueue>();
}

inline result<std::size_t> AsyncFileInStream::ReadSome(void* buffer, std::size_t size) {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncFileInStream::Read");
    return detail::EnqueueReadSome(m_queue, m_handle, m_hNative, buffer, size,
                                   "io::AsyncFileInStream::Read").Wait();
}

inline IoTask<std::vector<unsigned char> > AsyncFileInStream::ReadAsyncImpl(std::size_t maxBytes) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::AsyncFileInStream::ReadAsync")));
    }
    return detail::EnqueueReadVector(m_queue, m_handle, m_hNative, maxBytes,
                                     "io::AsyncFileInStream::ReadAsync");
}

inline IoTask<std::vector<unsigned char> > AsyncFileInStream::ReadAllAsyncImpl() {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::AsyncFileInStream::ReadAllAsync")));
    }
    return detail::EnqueueReadAll(m_queue, m_handle, m_hNative,
                                  "io::AsyncFileInStream::ReadAllAsync");
}

inline result<void> AsyncFileInStream::FlushPendingImpl() {
    if (!m_queue) return winpp::error(6u, "io::AsyncFileInStream::flush");
    return detail::FlushQueue(m_queue, "io::AsyncFileInStream::flush");
}

// ---------------------------------------------------------------------------
// SyncConsoleInStream / AsyncConsoleInStream
// ---------------------------------------------------------------------------
inline SyncConsoleInStream::SyncConsoleInStream(const winpp::handle& console) : ConsoleInStream(console) {}

inline result<std::size_t> SyncConsoleInStream::ReadSome(void* buffer, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::SyncConsoleInStream::Read");
    return detail::ReadFileSome(m_hNative, buffer, size, "io::SyncConsoleInStream::Read");
}

inline IoTask<std::vector<unsigned char> > SyncConsoleInStream::ReadAsyncImpl(std::size_t maxBytes) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::SyncConsoleInStream::ReadAsync")));
    }
    return detail::MakeReadyTask<std::vector<unsigned char> >(
        detail::ReadVectorSync(m_hNative, maxBytes, "io::SyncConsoleInStream::ReadAsync"));
}

inline IoTask<std::vector<unsigned char> > SyncConsoleInStream::ReadAllAsyncImpl() {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::SyncConsoleInStream::ReadAllAsync")));
    }
    return detail::MakeReadyTask<std::vector<unsigned char> >(
        detail::ReadAllSync(m_hNative, "io::SyncConsoleInStream::ReadAllAsync"));
}

inline AsyncConsoleInStream::AsyncConsoleInStream(const winpp::handle& console) : ConsoleInStream(console) {
    if (m_valid) m_queue = std::make_shared<detail::SerialQueue>();
}

inline result<std::size_t> AsyncConsoleInStream::ReadSome(void* buffer, std::size_t size) {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncConsoleInStream::Read");
    return detail::EnqueueReadSome(m_queue, m_handle, m_hNative, buffer, size,
                                   "io::AsyncConsoleInStream::Read").Wait();
}

inline IoTask<std::vector<unsigned char> > AsyncConsoleInStream::ReadAsyncImpl(std::size_t maxBytes) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::AsyncConsoleInStream::ReadAsync")));
    }
    return detail::EnqueueReadVector(m_queue, m_handle, m_hNative, maxBytes,
                                     "io::AsyncConsoleInStream::ReadAsync");
}

inline IoTask<std::vector<unsigned char> > AsyncConsoleInStream::ReadAllAsyncImpl() {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::AsyncConsoleInStream::ReadAllAsync")));
    }
    return detail::EnqueueReadAll(m_queue, m_handle, m_hNative,
                                  "io::AsyncConsoleInStream::ReadAllAsync");
}

inline result<void> AsyncConsoleInStream::FlushPendingImpl() {
    if (!m_queue) return winpp::error(6u, "io::AsyncConsoleInStream::flush");
    return detail::FlushQueue(m_queue, "io::AsyncConsoleInStream::flush");
}

// ---------------------------------------------------------------------------
// SyncFileOutStream
// ---------------------------------------------------------------------------
inline SyncFileOutStream::SyncFileOutStream(const winpp::handle& file) : FileOutStream(file) {}

inline result<std::size_t> SyncFileOutStream::WriteSome(const void* data, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::SyncFileOutStream::Write");
    return detail::WriteFileSome(m_hNative, data, size, "io::SyncFileOutStream::Write");
}

inline result<void> SyncFileOutStream::FlushImpl() {
    if (!IsValid()) return winpp::error(6u, "io::SyncFileOutStream::Flush");
    return detail::FlushFileSome(m_hNative, "io::SyncFileOutStream::Flush");
}

inline IoTask<std::size_t> SyncFileOutStream::WriteAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::SyncFileOutStream::WriteAsync")));
    }
    return detail::MakeReadyTask<std::size_t>(
        detail::WriteFileSome(m_hNative, data.empty() ? nullptr : data.data(), data.size(),
                              "io::SyncFileOutStream::WriteAsync"));
}

inline IoTask<void> SyncFileOutStream::WriteAllAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::SyncFileOutStream::WriteAllAsync")));
    }
    return detail::MakeReadyTask<void>(
        detail::WriteAllSync(m_hNative, data.empty() ? nullptr : data.data(), data.size(),
                             "io::SyncFileOutStream::WriteAllAsync"));
}

inline IoTask<void> SyncFileOutStream::FlushAsyncImpl() {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::SyncFileOutStream::FlushAsync")));
    }
    return detail::MakeReadyTask<void>(
        detail::FlushFileSome(m_hNative, "io::SyncFileOutStream::FlushAsync"));
}

// ---------------------------------------------------------------------------
// AsyncFileOutStream
// ---------------------------------------------------------------------------
inline AsyncFileOutStream::AsyncFileOutStream(const winpp::handle& file) : FileOutStream(file) {
    if (m_valid) m_queue = std::make_shared<detail::SerialQueue>();
}

inline result<std::size_t> AsyncFileOutStream::WriteSome(const void* data, std::size_t size) {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncFileOutStream::Write");
    return detail::EnqueueWriteRaw(m_queue, m_handle, m_hNative, data, size,
                                   "io::AsyncFileOutStream::Write").Wait();
}

inline result<void> AsyncFileOutStream::FlushImpl() {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncFileOutStream::Flush");
    return detail::EnqueueFlush(m_queue, m_handle, m_hNative, false,
                                "io::AsyncFileOutStream::Flush").Wait();
}

inline IoTask<std::size_t> AsyncFileOutStream::WriteAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::AsyncFileOutStream::WriteAsync")));
    }
    return detail::EnqueueWriteVector(m_queue, m_handle, m_hNative, std::move(data),
                                      "io::AsyncFileOutStream::WriteAsync");
}

inline IoTask<void> AsyncFileOutStream::WriteAllAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::AsyncFileOutStream::WriteAllAsync")));
    }
    return detail::EnqueueWriteAll(m_queue, m_handle, m_hNative, std::move(data),
                                   "io::AsyncFileOutStream::WriteAllAsync");
}

inline IoTask<void> AsyncFileOutStream::FlushAsyncImpl() {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::AsyncFileOutStream::FlushAsync")));
    }
    return detail::EnqueueFlush(m_queue, m_handle, m_hNative, false,
                                "io::AsyncFileOutStream::FlushAsync");
}

inline result<void> AsyncFileOutStream::FlushPendingImpl() {
    if (!m_queue) return winpp::error(6u, "io::AsyncFileOutStream::flush");
    return detail::FlushQueue(m_queue, "io::AsyncFileOutStream::flush");
}

// ---------------------------------------------------------------------------
// SyncConsoleOutStream
// ---------------------------------------------------------------------------
inline SyncConsoleOutStream::SyncConsoleOutStream(const winpp::handle& console) : ConsoleOutStream(console) {}

inline result<std::size_t> SyncConsoleOutStream::WriteSome(const void* data, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::SyncConsoleOutStream::Write");
    return detail::WriteFileSome(m_hNative, data, size, "io::SyncConsoleOutStream::Write");
}

inline result<void> SyncConsoleOutStream::FlushImpl() {
    if (!IsValid()) return winpp::error(6u, "io::SyncConsoleOutStream::Flush");
    return result<void>();  // 控制台输出无用户态缓冲
}

inline IoTask<std::size_t> SyncConsoleOutStream::WriteAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::SyncConsoleOutStream::WriteAsync")));
    }
    return detail::MakeReadyTask<std::size_t>(
        detail::WriteFileSome(m_hNative, data.empty() ? nullptr : data.data(), data.size(),
                              "io::SyncConsoleOutStream::WriteAsync"));
}

inline IoTask<void> SyncConsoleOutStream::WriteAllAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::SyncConsoleOutStream::WriteAllAsync")));
    }
    return detail::MakeReadyTask<void>(
        detail::WriteAllSync(m_hNative, data.empty() ? nullptr : data.data(), data.size(),
                             "io::SyncConsoleOutStream::WriteAllAsync"));
}

inline IoTask<void> SyncConsoleOutStream::FlushAsyncImpl() {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::SyncConsoleOutStream::FlushAsync")));
    }
    return detail::MakeReadyTask<void>(result<void>());
}

// ---------------------------------------------------------------------------
// AsyncConsoleOutStream
// ---------------------------------------------------------------------------
inline AsyncConsoleOutStream::AsyncConsoleOutStream(const winpp::handle& console) : ConsoleOutStream(console) {
    if (m_valid) m_queue = std::make_shared<detail::SerialQueue>();
}

inline result<std::size_t> AsyncConsoleOutStream::WriteSome(const void* data, std::size_t size) {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncConsoleOutStream::Write");
    return detail::EnqueueWriteRaw(m_queue, m_handle, m_hNative, data, size,
                                   "io::AsyncConsoleOutStream::Write").Wait();
}

inline result<void> AsyncConsoleOutStream::FlushImpl() {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncConsoleOutStream::Flush");
    return detail::EnqueueFlush(m_queue, m_handle, m_hNative, true,
                                "io::AsyncConsoleOutStream::Flush").Wait();
}

inline IoTask<std::size_t> AsyncConsoleOutStream::WriteAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::AsyncConsoleOutStream::WriteAsync")));
    }
    return detail::EnqueueWriteVector(m_queue, m_handle, m_hNative, std::move(data),
                                      "io::AsyncConsoleOutStream::WriteAsync");
}

inline IoTask<void> AsyncConsoleOutStream::WriteAllAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::AsyncConsoleOutStream::WriteAllAsync")));
    }
    return detail::EnqueueWriteAll(m_queue, m_handle, m_hNative, std::move(data),
                                   "io::AsyncConsoleOutStream::WriteAllAsync");
}

inline IoTask<void> AsyncConsoleOutStream::FlushAsyncImpl() {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::AsyncConsoleOutStream::FlushAsync")));
    }
    return detail::EnqueueFlush(m_queue, m_handle, m_hNative, true,
                                "io::AsyncConsoleOutStream::FlushAsync");
}

inline result<void> AsyncConsoleOutStream::FlushPendingImpl() {
    if (!m_queue) return winpp::error(6u, "io::AsyncConsoleOutStream::flush");
    return detail::FlushQueue(m_queue, "io::AsyncConsoleOutStream::flush");
}

// ---------------------------------------------------------------------------
// 控制台标准句柄获取（HandleKind::console；不关闭进程标准句柄）
// ---------------------------------------------------------------------------
inline result<winpp::handle> GetConsoleIn() {
    HANDLE h = ::GetStdHandle(STD_INPUT_HANDLE);
    if (h == nullptr || h == INVALID_HANDLE_VALUE) {
        return winpp::CaptureLastError("GetStdHandle(STD_INPUT_HANDLE)");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalConsoleHandle>(
        winpp::HandleKind::console, h, winpp::detail::InternalConsoleHandle::Direction::input);
}

inline result<winpp::handle> GetConsoleOut() {
    HANDLE h = ::GetStdHandle(STD_OUTPUT_HANDLE);
    if (h == nullptr || h == INVALID_HANDLE_VALUE) {
        return winpp::CaptureLastError("GetStdHandle(STD_OUTPUT_HANDLE)");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalConsoleHandle>(
        winpp::HandleKind::console, h, winpp::detail::InternalConsoleHandle::Direction::output);
}

inline result<winpp::handle> GetConsoleErr() {
    HANDLE h = ::GetStdHandle(STD_ERROR_HANDLE);
    if (h == nullptr || h == INVALID_HANDLE_VALUE) {
        return winpp::CaptureLastError("GetStdHandle(STD_ERROR_HANDLE)");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalConsoleHandle>(
        winpp::HandleKind::console, h, winpp::detail::InternalConsoleHandle::Direction::error);
}

}  // namespace io
}  // namespace winpp

// ============================================================
// 来源: include/winpp/mem/memory.hpp
// ============================================================
// WinAPI++ 内存管理（虚拟内存区域 / 进程堆块 / 内存状态查询）
//
// 分配结果是统一 winpp::handle（HandleKind::memory），RAII 自动释放：
//   - alloc() 使用 VirtualAlloc(MEM_COMMIT|MEM_RESERVE)，释放时 VirtualFree(MEM_RELEASE)
//   - AllocHeap() 使用进程默认堆 HeapAlloc，释放时 HeapFree(GetProcessHeap(), ...)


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

// ============================================================
// 来源: include/winpp/detail/memory.inl
// ============================================================
// 唯一实现源：内存管理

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
#endif

// ============================================================
// 来源: include/winpp/net/socket.hpp
// ============================================================
// WinAPI++ 网络 API（Winsock 2）：TCP / UDP / DNS / 地址端点
//
// 套接字使用统一 winpp::handle（HandleKind::socket）：
//   - InternalSocketHandle 持有 SOCKET，最后一个 handle 副本释放时 closesocket；
//   - WSAStartup/WSACleanup 由内部引用计数状态机自动管理，无需调用方初始化；
//   - 所有阻塞/非阻塞细节沿用 Winsock 语义；错误码使用 WSAGetLastError()。

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>


#include <cstddef>
#include <vector>

namespace winpp {
namespace net {

enum class AddressFamily : int {
    unspecified = AF_UNSPEC,
    inet = AF_INET,
    inet6 = AF_INET6
};

enum class SocketType : int {
    stream = SOCK_STREAM,
    datagram = SOCK_DGRAM,
    raw = SOCK_RAW
};

enum class Protocol : int {
    unspecified = 0,
    tcp = IPPROTO_TCP,
    udp = IPPROTO_UDP
};

enum class ShutdownHow : int {
    receive = SD_RECEIVE,
    send = SD_SEND,
    both = SD_BOTH
};

// 通用端点（IPv4 / IPv6 均可）；由 ResolveHost / Accept / Get*Endpoint 产生。
struct Endpoint {
    sockaddr_storage storage;
    int length;

    Endpoint() noexcept : storage(), length(0) {}
    bool IsValid() const noexcept {
        return length > 0 && length <= static_cast<int>(sizeof(sockaddr_storage));
    }
};

// ---- 套接字创建（返回 HandleKind::socket）----
WINPP_NODISCARD WINPP_API result<handle> OpenSocket(
    AddressFamily family, SocketType type, Protocol protocol = Protocol::unspecified);

// ---- 绑定 / 监听 / 接收 / 连接 ----
// host 为空表示任意本地地址（INADDR_ANY / in6addr_any）。
WINPP_NODISCARD WINPP_API result<void> BindSocket(
    const handle& sock, StringView host, unsigned short port);
WINPP_NODISCARD WINPP_API result<void> BindSocket(
    const handle& sock, const Endpoint& endpoint);

WINPP_NODISCARD WINPP_API result<void> ListenSocket(
    const handle& sock, int backlog = SOMAXCONN);
WINPP_NODISCARD WINPP_API result<handle> AcceptSocket(const handle& listener);

WINPP_NODISCARD WINPP_API result<void> ConnectSocket(
    const handle& sock, StringView host, unsigned short port);
WINPP_NODISCARD WINPP_API result<void> ConnectSocket(
    const handle& sock, const Endpoint& endpoint);

// ---- TCP 发送 / 接收（流式；发送可能部分完成）----
WINPP_NODISCARD WINPP_API result<std::size_t> SendSocket(
    const handle& sock, const void* data, std::size_t size, int flags = 0);
WINPP_NODISCARD WINPP_API result<void> SendAllSocket(
    const handle& sock, const void* data, std::size_t size);
WINPP_NODISCARD WINPP_API result<std::size_t> ReceiveSocket(
    const handle& sock, void* buffer, std::size_t size, int flags = 0);

// ---- UDP 发送 / 接收 ----
WINPP_NODISCARD WINPP_API result<std::size_t> SendToSocket(
    const handle& sock, const void* data, std::size_t size,
    const Endpoint& peer, int flags = 0);
WINPP_NODISCARD WINPP_API result<std::size_t> ReceiveFromSocket(
    const handle& sock, void* buffer, std::size_t size,
    Endpoint& peer, int flags = 0);

// ---- 关闭发送/接收方向（不释放套接字；释放由 handle RAII 完成）----
WINPP_NODISCARD WINPP_API result<void> ShutdownSocket(
    const handle& sock, ShutdownHow how = ShutdownHow::both);

// ---- 套接字选项 ----
WINPP_NODISCARD WINPP_API result<void> SetSocketOption(
    const handle& sock, int level, int option, const void* value, int length);
WINPP_NODISCARD WINPP_API result<std::vector<unsigned char> > GetSocketOption(
    const handle& sock, int level, int option, int length);
// 0 表示不超时（阻塞）；单位毫秒。
WINPP_NODISCARD WINPP_API result<void> SetSocketTimeout(
    const handle& sock, unsigned long timeout_ms, bool receive = true);
WINPP_NODISCARD WINPP_API result<void> SetSocketNonBlocking(
    const handle& sock, bool enabled);
WINPP_NODISCARD WINPP_API result<void> SetSocketReuseAddress(
    const handle& sock, bool enabled);
WINPP_NODISCARD WINPP_API result<void> SetSocketNoDelay(
    const handle& sock, bool enabled);

// ---- 端点查询与 DNS ----
WINPP_NODISCARD WINPP_API result<Endpoint> GetSocketLocalEndpoint(const handle& sock);
WINPP_NODISCARD WINPP_API result<Endpoint> GetSocketPeerEndpoint(const handle& sock);

WINPP_NODISCARD WINPP_API result<std::vector<Endpoint> > ResolveHost(
    StringView host, unsigned short port,
    AddressFamily family = AddressFamily::unspecified,
    SocketType type = SocketType::stream);

WINPP_NODISCARD WINPP_API AddressFamily EndpointFamily(const Endpoint& ep) noexcept;
WINPP_NODISCARD WINPP_API unsigned short EndpointPort(const Endpoint& ep) noexcept;
WINPP_NODISCARD WINPP_API result<String> EndpointHost(const Endpoint& ep);

// 原生 SOCKET（逃生通道；调用方不得 closesocket，否则破坏 RAII）。
WINPP_NODISCARD WINPP_API result<SOCKET> SocketGetNative(const handle& sock);

}  // namespace net
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/socket.inl
// ============================================================
// 唯一实现源：Winsock 2 网络 API（全部 inline，三形态共用）

#include <windows.h>

#include <climits>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace winpp {
namespace detail {

// 进程级 Winsock 引用计数：每个 socket 句柄 / DNS 解析持有一次租约。
class WinsockState {
public:
    static WinsockState& Instance() {
        static WinsockState* instance = new WinsockState();
        return *instance;
    }

    result<void> Acquire() {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_refs == 0) {
            WSADATA data;
            ::ZeroMemory(&data, sizeof(data));
            const int rc = ::WSAStartup(MAKEWORD(2, 2), &data);
            if (rc != 0) return winpp::error(static_cast<unsigned long>(rc), "WSAStartup");
        }
        ++m_refs;
        return result<void>();
    }

    void Release() noexcept {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_refs == 0) return;
        --m_refs;
        if (m_refs == 0) ::WSACleanup();
    }

private:
    WinsockState() : m_refs(0) {}

    std::mutex m_mutex;
    unsigned int m_refs;
};

// HandleKind::socket 的真实对象：拥有 SOCKET，并持有 Winsock 运行期租约。
struct InternalSocketHandle : InternalHandleBase {
    SOCKET m_socket;

    explicit InternalSocketHandle(SOCKET s) noexcept : m_socket(s) {}

    ~InternalSocketHandle() {
        if (m_socket != INVALID_SOCKET) {
            ::closesocket(m_socket);
            WinsockState::Instance().Release();
        }
    }

    bool IsAlive() const noexcept override { return m_socket != INVALID_SOCKET; }
};

}  // namespace detail

namespace net {
namespace detail {

inline winpp::error CaptureWsaError(const char* context) {
    const int code = ::WSAGetLastError();
    if (code == 0) {
        return winpp::MakeError(winpp::WinPPErrorCode::lastErrorUnavailable, context);
    }
    return winpp::error(static_cast<unsigned long>(code), context);
}

inline std::shared_ptr<winpp::detail::InternalSocketHandle> ResolveSocket(
    const handle& h, const char* context) {
    (void)context;
    return winpp::detail::resolveHandle<winpp::detail::InternalSocketHandle>(
        h, winpp::HandleKind::socket);
}

inline result<std::vector<Endpoint> > ResolveEndpoints(
    StringView host, unsigned short port, AddressFamily family,
    SocketType type, bool passive) {
    auto lease = winpp::detail::WinsockState::Instance().Acquire();
    if (!lease) return lease.error();

    struct ReleaseGuard {
        ~ReleaseGuard() noexcept { winpp::detail::WinsockState::Instance().Release(); }
    } guard;

    std::string hostName;
    const char* node = nullptr;
    if (!host.empty()) {
        hostName.assign(host.data(), host.size());
        node = hostName.c_str();
    }

    const std::string portText = std::to_string(static_cast<unsigned int>(port));
    addrinfo hints;
    ::ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = static_cast<int>(family);
    hints.ai_socktype = static_cast<int>(type);
    hints.ai_protocol = 0;
    hints.ai_flags = passive ? AI_PASSIVE : 0;

    addrinfo* list = nullptr;
    const int rc = ::getaddrinfo(node, portText.c_str(), &hints, &list);
    if (rc != 0) return winpp::error(static_cast<unsigned long>(rc), "getaddrinfo");

    std::vector<Endpoint> out;
    for (addrinfo* ai = list; ai != nullptr; ai = ai->ai_next) {
        if (ai->ai_addr == nullptr || ai->ai_addrlen == 0 ||
            ai->ai_addrlen > sizeof(sockaddr_storage)) {
            continue;
        }
        Endpoint ep;
        std::memcpy(&ep.storage, ai->ai_addr, ai->ai_addrlen);
        ep.length = static_cast<int>(ai->ai_addrlen);
        out.push_back(ep);
    }
    ::freeaddrinfo(list);

    if (out.empty()) return winpp::error(11001u, "getaddrinfo");  // WSAHOST_NOT_FOUND
    return out;
}

}  // namespace detail

WINPP_INLINE result<handle> OpenSocket(AddressFamily family, SocketType type,
                                       Protocol protocol) {
    auto lease = winpp::detail::WinsockState::Instance().Acquire();
    if (!lease) return lease.error();

    const SOCKET s = ::socket(static_cast<int>(family), static_cast<int>(type),
                              static_cast<int>(protocol));
    if (s == INVALID_SOCKET) {
        winpp::error err = detail::CaptureWsaError("socket");
        winpp::detail::WinsockState::Instance().Release();
        return err;
    }
    return winpp::detail::makeHandle<winpp::detail::InternalSocketHandle>(
        winpp::HandleKind::socket, s);
}

WINPP_INLINE result<void> BindSocket(const handle& sock, const Endpoint& endpoint) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::BindSocket");
    if (!p) return winpp::error(6u, "net::BindSocket");
    if (!endpoint.IsValid()) return winpp::error(87u, "net::BindSocket");

    if (::bind(p->m_socket, reinterpret_cast<const sockaddr*>(&endpoint.storage),
               endpoint.length) == SOCKET_ERROR) {
        return detail::CaptureWsaError("bind");
    }
    return result<void>();
}

WINPP_INLINE result<void> BindSocket(const handle& sock, StringView host,
                                     unsigned short port) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::BindSocket");
    if (!p) return winpp::error(6u, "net::BindSocket");

    auto endpoints = detail::ResolveEndpoints(
        host, port, AddressFamily::unspecified, SocketType::stream, true);
    if (!endpoints) return endpoints.error();

    winpp::error last;
    const std::vector<Endpoint>& list = endpoints.value();
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (::bind(p->m_socket,
                   reinterpret_cast<const sockaddr*>(&list[i].storage),
                   list[i].length) == 0) {
            return result<void>();
        }
        last = detail::CaptureWsaError("bind");
    }
    if (last) return last;
    return winpp::error(10022u, "bind");  // WSAEINVAL
}

WINPP_INLINE result<void> ListenSocket(const handle& sock, int backlog) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ListenSocket");
    if (!p) return winpp::error(6u, "net::ListenSocket");

    if (::listen(p->m_socket, backlog) == SOCKET_ERROR) {
        return detail::CaptureWsaError("listen");
    }
    return result<void>();
}

WINPP_INLINE result<handle> AcceptSocket(const handle& listenerHandle) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(listenerHandle, "net::AcceptSocket");
    if (!p) return winpp::error(6u, "net::AcceptSocket");

    auto lease = winpp::detail::WinsockState::Instance().Acquire();
    if (!lease) return lease.error();

    const SOCKET s = ::accept(p->m_socket, nullptr, nullptr);
    if (s == INVALID_SOCKET) {
        winpp::error err = detail::CaptureWsaError("accept");
        winpp::detail::WinsockState::Instance().Release();
        return err;
    }
    return winpp::detail::makeHandle<winpp::detail::InternalSocketHandle>(
        winpp::HandleKind::socket, s);
}

WINPP_INLINE result<void> ConnectSocket(const handle& sock, const Endpoint& endpoint) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ConnectSocket");
    if (!p) return winpp::error(6u, "net::ConnectSocket");
    if (!endpoint.IsValid()) return winpp::error(87u, "net::ConnectSocket");

    if (::connect(p->m_socket, reinterpret_cast<const sockaddr*>(&endpoint.storage),
                  endpoint.length) == SOCKET_ERROR) {
        return detail::CaptureWsaError("connect");
    }
    return result<void>();
}

WINPP_INLINE result<void> ConnectSocket(const handle& sock, StringView host,
                                        unsigned short port) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ConnectSocket");
    if (!p) return winpp::error(6u, "net::ConnectSocket");
    if (host.empty()) return winpp::error(87u, "net::ConnectSocket");

    auto endpoints = detail::ResolveEndpoints(
        host, port, AddressFamily::unspecified, SocketType::stream, false);
    if (!endpoints) return endpoints.error();

    winpp::error last;
    const std::vector<Endpoint>& list = endpoints.value();
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (::connect(p->m_socket,
                      reinterpret_cast<const sockaddr*>(&list[i].storage),
                      list[i].length) == 0) {
            return result<void>();
        }
        last = detail::CaptureWsaError("connect");
    }
    if (last) return last;
    return winpp::error(10022u, "connect");  // WSAEINVAL
}

WINPP_INLINE result<std::size_t> SendSocket(const handle& sock, const void* data,
                                           std::size_t size, int flags) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SendSocket");
    if (!p) return winpp::error(6u, "net::SendSocket");
    if (size == 0) return static_cast<std::size_t>(0);
    if (data == nullptr) return winpp::error(87u, "net::SendSocket");

    const int want = size > static_cast<std::size_t>(INT_MAX)
                         ? INT_MAX
                         : static_cast<int>(size);
    const int n = ::send(p->m_socket, static_cast<const char*>(data), want, flags);
    if (n == SOCKET_ERROR) return detail::CaptureWsaError("send");
    return static_cast<std::size_t>(n);
}

WINPP_INLINE result<void> SendAllSocket(const handle& sock, const void* data,
                                        std::size_t size) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SendAllSocket");
    if (!p) return winpp::error(6u, "net::SendAllSocket");
    if (size == 0) return result<void>();
    if (data == nullptr) return winpp::error(87u, "net::SendAllSocket");

    const char* bytes = static_cast<const char*>(data);
    std::size_t left = size;
    while (left > 0) {
        const int want = left > static_cast<std::size_t>(INT_MAX)
                             ? INT_MAX
                             : static_cast<int>(left);
        const int n = ::send(p->m_socket, bytes, want, 0);
        if (n == SOCKET_ERROR) return detail::CaptureWsaError("send");
        if (n == 0) return winpp::error(static_cast<unsigned long>(WSAECONNRESET),
                                        "net::SendAllSocket");
        bytes += n;
        left -= static_cast<std::size_t>(n);
    }
    return result<void>();
}

WINPP_INLINE result<std::size_t> ReceiveSocket(const handle& sock, void* buffer,
                                              std::size_t size, int flags) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ReceiveSocket");
    if (!p) return winpp::error(6u, "net::ReceiveSocket");
    if (size == 0) return static_cast<std::size_t>(0);
    if (buffer == nullptr) return winpp::error(87u, "net::ReceiveSocket");

    const int want = size > static_cast<std::size_t>(INT_MAX)
                         ? INT_MAX
                         : static_cast<int>(size);
    const int n = ::recv(p->m_socket, static_cast<char*>(buffer), want, flags);
    if (n == SOCKET_ERROR) return detail::CaptureWsaError("recv");
    return static_cast<std::size_t>(n);
}

WINPP_INLINE result<std::size_t> SendToSocket(const handle& sock, const void* data,
                                              std::size_t size, const Endpoint& peer,
                                              int flags) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SendToSocket");
    if (!p) return winpp::error(6u, "net::SendToSocket");
    if (!peer.IsValid()) return winpp::error(87u, "net::SendToSocket");
    if (size == 0) return static_cast<std::size_t>(0);
    if (data == nullptr) return winpp::error(87u, "net::SendToSocket");

    const int want = size > static_cast<std::size_t>(INT_MAX)
                         ? INT_MAX
                         : static_cast<int>(size);
    const int n = ::sendto(p->m_socket, static_cast<const char*>(data), want, flags,
                           reinterpret_cast<const sockaddr*>(&peer.storage),
                           peer.length);
    if (n == SOCKET_ERROR) return detail::CaptureWsaError("sendto");
    return static_cast<std::size_t>(n);
}

WINPP_INLINE result<std::size_t> ReceiveFromSocket(const handle& sock, void* buffer,
                                                  std::size_t size, Endpoint& peer,
                                                  int flags) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ReceiveFromSocket");
    if (!p) return winpp::error(6u, "net::ReceiveFromSocket");
    if (size == 0) return static_cast<std::size_t>(0);
    if (buffer == nullptr) return winpp::error(87u, "net::ReceiveFromSocket");

    const int want = size > static_cast<std::size_t>(INT_MAX)
                         ? INT_MAX
                         : static_cast<int>(size);
    sockaddr_storage from;
    ::ZeroMemory(&from, sizeof(from));
    int fromLen = static_cast<int>(sizeof(from));
    const int n = ::recvfrom(p->m_socket, static_cast<char*>(buffer), want, flags,
                             reinterpret_cast<sockaddr*>(&from), &fromLen);
    if (n == SOCKET_ERROR) return detail::CaptureWsaError("recvfrom");

    peer.storage = from;
    peer.length = fromLen;
    return static_cast<std::size_t>(n);
}

WINPP_INLINE result<void> ShutdownSocket(const handle& sock, ShutdownHow how) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ShutdownSocket");
    if (!p) return winpp::error(6u, "net::ShutdownSocket");

    if (::shutdown(p->m_socket, static_cast<int>(how)) == SOCKET_ERROR) {
        return detail::CaptureWsaError("shutdown");
    }
    return result<void>();
}

WINPP_INLINE result<void> SetSocketOption(const handle& sock, int level, int option,
                                          const void* value, int length) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SetSocketOption");
    if (!p) return winpp::error(6u, "net::SetSocketOption");
    if (length < 0 || (length > 0 && value == nullptr)) {
        return winpp::error(87u, "net::SetSocketOption");
    }

    if (::setsockopt(p->m_socket, level, option,
                     static_cast<const char*>(value), length) == SOCKET_ERROR) {
        return detail::CaptureWsaError("setsockopt");
    }
    return result<void>();
}

WINPP_INLINE result<std::vector<unsigned char> > GetSocketOption(
    const handle& sock, int level, int option, int length) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::GetSocketOption");
    if (!p) return winpp::error(6u, "net::GetSocketOption");
    if (length <= 0) return winpp::error(87u, "net::GetSocketOption");

    std::vector<unsigned char> buf(static_cast<std::size_t>(length));
    int optLen = length;
    if (::getsockopt(p->m_socket, level, option,
                     reinterpret_cast<char*>(buf.data()), &optLen) == SOCKET_ERROR) {
        return detail::CaptureWsaError("getsockopt");
    }
    if (optLen < 0) optLen = 0;
    if (static_cast<std::size_t>(optLen) > buf.size()) optLen = static_cast<int>(buf.size());
    buf.resize(static_cast<std::size_t>(optLen));
    return buf;
}

WINPP_INLINE result<void> SetSocketTimeout(const handle& sock, unsigned long timeout_ms,
                                           bool receive) {
    const DWORD ms = static_cast<DWORD>(timeout_ms);
    return SetSocketOption(sock, SOL_SOCKET, receive ? SO_RCVTIMEO : SO_SNDTIMEO,
                           &ms, static_cast<int>(sizeof(ms)));
}

WINPP_INLINE result<void> SetSocketNonBlocking(const handle& sock, bool enabled) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SetSocketNonBlocking");
    if (!p) return winpp::error(6u, "net::SetSocketNonBlocking");

    u_long mode = enabled ? 1ul : 0ul;
    if (::ioctlsocket(p->m_socket, FIONBIO, &mode) == SOCKET_ERROR) {
        return detail::CaptureWsaError("ioctlsocket");
    }
    return result<void>();
}

WINPP_INLINE result<void> SetSocketReuseAddress(const handle& sock, bool enabled) {
    BOOL flag = enabled ? TRUE : FALSE;
    return SetSocketOption(sock, SOL_SOCKET, SO_REUSEADDR, &flag,
                           static_cast<int>(sizeof(flag)));
}

WINPP_INLINE result<void> SetSocketNoDelay(const handle& sock, bool enabled) {
    BOOL flag = enabled ? TRUE : FALSE;
    return SetSocketOption(sock, IPPROTO_TCP, TCP_NODELAY, &flag,
                           static_cast<int>(sizeof(flag)));
}

WINPP_INLINE result<Endpoint> GetSocketLocalEndpoint(const handle& sock) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::GetSocketLocalEndpoint");
    if (!p) return winpp::error(6u, "net::GetSocketLocalEndpoint");

    sockaddr_storage storage;
    ::ZeroMemory(&storage, sizeof(storage));
    int len = static_cast<int>(sizeof(storage));
    if (::getsockname(p->m_socket, reinterpret_cast<sockaddr*>(&storage), &len) == SOCKET_ERROR) {
        return detail::CaptureWsaError("getsockname");
    }

    Endpoint ep;
    ep.storage = storage;
    ep.length = len;
    return ep;
}

WINPP_INLINE result<Endpoint> GetSocketPeerEndpoint(const handle& sock) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::GetSocketPeerEndpoint");
    if (!p) return winpp::error(6u, "net::GetSocketPeerEndpoint");

    sockaddr_storage storage;
    ::ZeroMemory(&storage, sizeof(storage));
    int len = static_cast<int>(sizeof(storage));
    if (::getpeername(p->m_socket, reinterpret_cast<sockaddr*>(&storage), &len) == SOCKET_ERROR) {
        return detail::CaptureWsaError("getpeername");
    }

    Endpoint ep;
    ep.storage = storage;
    ep.length = len;
    return ep;
}

WINPP_INLINE result<std::vector<Endpoint> > ResolveHost(
    StringView host, unsigned short port, AddressFamily family, SocketType type) {
    if (host.empty()) return winpp::error(87u, "net::ResolveHost");
    return detail::ResolveEndpoints(host, port, family, type, false);
}

WINPP_INLINE AddressFamily EndpointFamily(const Endpoint& ep) noexcept {
    if (!ep.IsValid()) return AddressFamily::unspecified;
    const ADDRESS_FAMILY f = reinterpret_cast<const sockaddr*>(&ep.storage)->sa_family;
    if (f == AF_INET) return AddressFamily::inet;
    if (f == AF_INET6) return AddressFamily::inet6;
    return AddressFamily::unspecified;
}

WINPP_INLINE unsigned short EndpointPort(const Endpoint& ep) noexcept {
    const AddressFamily family = EndpointFamily(ep);
    if (family == AddressFamily::inet) {
        return ::ntohs(reinterpret_cast<const sockaddr_in*>(&ep.storage)->sin_port);
    }
    if (family == AddressFamily::inet6) {
        return ::ntohs(reinterpret_cast<const sockaddr_in6*>(&ep.storage)->sin6_port);
    }
    return 0u;
}

WINPP_INLINE result<String> EndpointHost(const Endpoint& ep) {
    if (!ep.IsValid()) return winpp::error(87u, "net::EndpointHost");

    auto lease = winpp::detail::WinsockState::Instance().Acquire();
    if (!lease) return lease.error();
    struct ReleaseGuard {
        ~ReleaseGuard() noexcept { winpp::detail::WinsockState::Instance().Release(); }
    } guard;

    char host[NI_MAXHOST];
    const int rc = ::getnameinfo(reinterpret_cast<const sockaddr*>(&ep.storage),
                                 ep.length, host, NI_MAXHOST, nullptr, 0,
                                 NI_NUMERICHOST);
    if (rc != 0) return winpp::error(static_cast<unsigned long>(rc), "getnameinfo");
    return String(host);
}

WINPP_INLINE result<SOCKET> SocketGetNative(const handle& sock) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SocketGetNative");
    if (!p) return winpp::error(6u, "net::SocketGetNative");
    return p->m_socket;
}

}  // namespace net
}  // namespace winpp
#endif


// ============================================================
// 来源: include/winpp/sys/process.hpp
// ============================================================
// WinAPI++ 进程
//
// 设计要点（见 Plan0 §6.6）：
//   - run() 同步执行并可选捕获 stdout / stderr。
//   - spawn() 异步启动，可 wait / kill。
//   - 命令行一律 UTF-8，内部转 UTF-16。


#include <string>
#include <utility>

namespace winpp {
namespace sys {

struct ProcessOptions {
    StringView command_line;     // 完整命令行（含程序名）
    StringView working_dir;      // 空表示继承当前目录
    bool        capture_stdout = false;
    bool        capture_stderr = false;
    unsigned long timeout_ms = 0;  // 0 = 不超时；超时后终止子进程并返回 1460 (ERROR_TIMEOUT)
};

struct ProcessResult {
    unsigned long exit_code = 0;
    String        out;            // 仅 capture_stdout
    String        err;            // 仅 capture_stderr
};

// 同步执行，等待结束。
WINPP_NODISCARD WINPP_API result<ProcessResult> run(const ProcessOptions& opts);

class WINPP_API process {
public:
    process() noexcept;
    process(process&& other) noexcept;
    process& operator=(process&& other) noexcept;
    process(const process&) = delete;
    process& operator=(const process&) = delete;
    ~process();

    // 异步启动（不等待）。capture_stdout/stderr 仅对 run() 生效。
    // 返回统一句柄：Handle.kind == HandleKind::process。
    WINPP_NODISCARD static result<handle> spawn(const ProcessOptions& opts);

    bool   IsValid() const noexcept;
    HANDLE GetNative() const noexcept;

    // 等待结束并返回退出码。
    WINPP_NODISCARD result<unsigned long> wait() noexcept;

    void kill(unsigned long exit_code = 1) noexcept;

    // spawn 时捕获到的输出（wait 之后可用）
    const String& GetCapturedStdout() const noexcept;
    const String& GetCapturedStderr() const noexcept;

private:
    HANDLE      m_hProcess;
    HANDLE      m_hThread;
    String m_strOut;
    String m_strErr;
};

// ---- 进程句柄操作（自由函数；第一参数为 HandleKind::process 的 handle）----
WINPP_NODISCARD WINPP_API result<unsigned long> wait(const handle& p);
WINPP_NODISCARD WINPP_API result<void> kill(const handle& p, unsigned long exit_code = 1);
WINPP_NODISCARD WINPP_API result<String> GetCapturedStdout(const handle& p);
WINPP_NODISCARD WINPP_API result<String> GetCapturedStderr(const handle& p);
WINPP_NODISCARD WINPP_API result<HANDLE> GetNative(const handle& p);

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/process.inl
// ============================================================
// 唯一实现源：进程与管道

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <string>
#include <thread>
#include <utility>

namespace winpp {
namespace detail {
struct InternalProcessHandle : InternalHandleBase {
    sys::process m_process;
    explicit InternalProcessHandle(sys::process&& p) : m_process(std::move(p)) {}
};
}  // namespace detail
namespace sys {
namespace detail {

struct pipe_pair {
    HANDLE read;
    HANDLE write;
};

WINPP_INLINE result<pipe_pair> make_pipe() {
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = nullptr;
    sa.bInheritHandle = TRUE;

    pipe_pair p;
    p.read = nullptr;
    p.write = nullptr;
    if (!::CreatePipe(&p.read, &p.write, &sa, 0)) return winpp::CaptureLastError("CreatePipe");
    if (!::SetHandleInformation(p.read, HANDLE_FLAG_INHERIT, 0)) {
        const DWORD err = ::GetLastError();
        ::CloseHandle(p.read);
        ::CloseHandle(p.write);
        if (err != 0) return winpp::error(static_cast<unsigned long>(err), "SetHandleInformation");
        return winpp::CaptureLastError("SetHandleInformation");
    }
    return p;
}

WINPP_INLINE String drain(HANDLE h) {
    String out;
    char buf[4096];
    DWORD n = 0;
    while (::ReadFile(h, buf, sizeof(buf), &n, nullptr) && n > 0) {
        out.append(buf, n);
    }
    return out;
}

WINPP_INLINE void close_quietly(HANDLE& h) noexcept {
    if (h != nullptr && h != INVALID_HANDLE_VALUE) {
        ::CloseHandle(h);
        h = nullptr;
    }
}

}  // namespace detail

WINPP_INLINE result<ProcessResult> run(const ProcessOptions& opts) {
    ProcessResult result;
    if (opts.command_line.empty()) return winpp::error(87u, "CreateProcessW");  // ERROR_INVALID_PARAMETER

    detail::pipe_pair out_pipe;
    out_pipe.read = nullptr;
    out_pipe.write = nullptr;
    detail::pipe_pair err_pipe;
    err_pipe.read = nullptr;
    err_pipe.write = nullptr;

    if (opts.capture_stdout) {
        auto pr = detail::make_pipe();
        if (!pr) return pr.error();
        out_pipe = pr.value();
    }
    if (opts.capture_stderr) {
        auto pr = detail::make_pipe();
        if (!pr) {
            // 第二个管道创建失败：回收第一个管道，避免泄漏。
            detail::close_quietly(out_pipe.read);
            detail::close_quietly(out_pipe.write);
            return pr.error();
        }
        err_pipe = pr.value();
    }

    std::wstring cmdline = winpp::ToWide(opts.command_line);
    std::wstring wdir = winpp::ToWide(opts.working_dir);

    STARTUPINFOW si;
    ::ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);

    if (out_pipe.write != nullptr || err_pipe.write != nullptr) {
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdInput = ::GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = out_pipe.write ? out_pipe.write : ::GetStdHandle(STD_OUTPUT_HANDLE);
        // 未捕获 stderr 时必须接回父进程的 STD_ERROR，不能复用 stdout 管道。
        si.hStdError = err_pipe.write ? err_pipe.write : ::GetStdHandle(STD_ERROR_HANDLE);
    }

    PROCESS_INFORMATION pi;
    ::ZeroMemory(&pi, sizeof(pi));

    // 仅在需要继承管道写端时开启句柄继承；不捕获输出时不继承任何句柄。
    const BOOL bInherit = (out_pipe.write != nullptr || err_pipe.write != nullptr) ? TRUE : FALSE;
    const BOOL Ok = ::CreateProcessW(
        nullptr,
        &cmdline[0],
        nullptr,
        nullptr,
        bInherit,
        CREATE_NO_WINDOW,
        nullptr,
        wdir.empty() ? nullptr : &wdir[0],
        &si,
        &pi);

    // 父进程不再需要写端，关掉后子进程退出时读端才能读到 EOF。
    detail::close_quietly(out_pipe.write);
    detail::close_quietly(err_pipe.write);

    if (!Ok) {
        detail::close_quietly(out_pipe.read);
        detail::close_quietly(err_pipe.read);
        return winpp::CaptureLastError("CreateProcessW");
    }

    // 两个管道各开一个线程读，避免子进程输出过多时互相阻塞。
    std::thread t_out;
    std::thread t_err;
    if (out_pipe.read != nullptr) {
        t_out = std::thread([&result, &out_pipe]() {
            result.out = detail::drain(out_pipe.read);
        });
    }
    if (err_pipe.read != nullptr) {
        t_err = std::thread([&result, &err_pipe]() {
            result.err = detail::drain(err_pipe.read);
        });
    }

    const DWORD waitMs = opts.timeout_ms == 0 ? INFINITE : static_cast<DWORD>(opts.timeout_ms);
    const DWORD waitRc = ::WaitForSingleObject(pi.hProcess, waitMs);
    const bool timedOut = (waitRc == WAIT_TIMEOUT);
    if (timedOut) {
        ::TerminateProcess(pi.hProcess, 1460u);  // ERROR_TIMEOUT
        ::WaitForSingleObject(pi.hProcess, INFINITE);
    }

    if (t_out.joinable()) t_out.join();
    if (t_err.joinable()) t_err.join();

    DWORD code = 0;
    ::GetExitCodeProcess(pi.hProcess, &code);
    result.exit_code = static_cast<unsigned long>(code);

    ::CloseHandle(pi.hThread);
    ::CloseHandle(pi.hProcess);
    detail::close_quietly(out_pipe.read);
    detail::close_quietly(err_pipe.read);

    if (timedOut) return winpp::error(1460u, "sys::run timeout");  // ERROR_TIMEOUT
    if (waitRc == WAIT_FAILED) return winpp::CaptureLastError("WaitForSingleObject");
    return result;
}

WINPP_INLINE process::process() noexcept : m_hProcess(nullptr), m_hThread(nullptr) {}

WINPP_INLINE process::process(process&& other) noexcept
    : m_hProcess(other.m_hProcess),
      m_hThread(other.m_hThread),
      m_strOut(std::move(other.m_strOut)),
      m_strErr(std::move(other.m_strErr)) {
    other.m_hProcess = nullptr;
    other.m_hThread = nullptr;
}

WINPP_INLINE process& process::operator=(process&& other) noexcept {
    if (this != &other) {
        if (m_hProcess != nullptr) ::CloseHandle(m_hProcess);
        if (m_hThread != nullptr) ::CloseHandle(m_hThread);
        m_hProcess = other.m_hProcess;
        m_hThread = other.m_hThread;
        m_strOut = std::move(other.m_strOut);
        m_strErr = std::move(other.m_strErr);
        other.m_hProcess = nullptr;
        other.m_hThread = nullptr;
    }
    return *this;
}

WINPP_INLINE process::~process() {
    if (m_hProcess != nullptr) ::CloseHandle(m_hProcess);
    if (m_hThread != nullptr) ::CloseHandle(m_hThread);
}

WINPP_INLINE bool process::IsValid() const noexcept { return m_hProcess != nullptr; }

WINPP_INLINE HANDLE process::GetNative() const noexcept { return m_hProcess; }

WINPP_INLINE result<handle> process::spawn(const ProcessOptions& opts) {
    if (opts.command_line.empty()) return winpp::error(87u, "CreateProcessW");  // ERROR_INVALID_PARAMETER
    std::wstring cmdline = winpp::ToWide(opts.command_line);
    std::wstring wdir = winpp::ToWide(opts.working_dir);

    STARTUPINFOW si;
    ::ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);

    PROCESS_INFORMATION pi;
    ::ZeroMemory(&pi, sizeof(pi));

    const BOOL Ok = ::CreateProcessW(nullptr, &cmdline[0], nullptr, nullptr, FALSE,
                                     CREATE_NO_WINDOW, nullptr,
                                     wdir.empty() ? nullptr : &wdir[0], &si, &pi);
    if (!Ok) return winpp::CaptureLastError("CreateProcessW");

    process p;
    p.m_hProcess = pi.hProcess;
    p.m_hThread = pi.hThread;
    return winpp::detail::makeHandle<winpp::detail::InternalProcessHandle>(
        winpp::HandleKind::process, std::move(p));
}

WINPP_INLINE result<unsigned long> process::wait() noexcept {
    if (m_hProcess == nullptr) return winpp::error(6u, "process::wait");
    ::WaitForSingleObject(m_hProcess, INFINITE);
    DWORD code = 0;
    if (!::GetExitCodeProcess(m_hProcess, &code)) return winpp::CaptureLastError("GetExitCodeProcess");
    return static_cast<unsigned long>(code);
}

WINPP_INLINE void process::kill(unsigned long exit_code) noexcept {
    if (m_hProcess != nullptr) ::TerminateProcess(m_hProcess, static_cast<UINT>(exit_code));
}

WINPP_INLINE const String& process::GetCapturedStdout() const noexcept { return m_strOut; }
WINPP_INLINE const String& process::GetCapturedStderr() const noexcept { return m_strErr; }

WINPP_INLINE result<unsigned long> wait(const handle& h) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::wait");
    return p->m_process.wait();
}

WINPP_INLINE result<void> kill(const handle& h, unsigned long exit_code) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::kill");
    p->m_process.kill(exit_code);
    return result<void>();
}

WINPP_INLINE result<String> GetCapturedStdout(const handle& h) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::GetCapturedStdout");
    return p->m_process.GetCapturedStdout();
}

WINPP_INLINE result<String> GetCapturedStderr(const handle& h) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::GetCapturedStderr");
    return p->m_process.GetCapturedStderr();
}

WINPP_INLINE result<HANDLE> GetNative(const handle& h) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::GetNative");
    return p->m_process.GetNative();
}

}  // namespace sys
}  // namespace winpp
#endif

// ============================================================
// 来源: include/winpp/sys/registry.hpp
// ============================================================
// WinAPI++ 注册表
//
// 薄封装 RegOpenKeyExW / RegQueryValueExW / RegSetValueExW 等。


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

    WINPP_NODISCARD result<String>      GetString(StringView name) const;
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
WINPP_NODISCARD WINPP_API result<String> GetString(const handle& h, StringView name);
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

// ============================================================
// 来源: include/winpp/detail/registry.inl
// ============================================================
// 唯一实现源：注册表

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
namespace detail {
struct InternalRegistryHandle : InternalHandleBase {
    sys::key m_key;
    explicit InternalRegistryHandle(HKEY h) : m_key(h) {}
};
}  // namespace detail
namespace sys {

WINPP_INLINE key::key(key&& other) noexcept : m_hKey(std::move(other.m_hKey)) {}

WINPP_INLINE key& key::operator=(key&& other) noexcept {
    if (this != &other) m_hKey = std::move(other.m_hKey);
    return *this;
}

WINPP_INLINE key::~key() {}

WINPP_INLINE result<handle> key::open(HKEY root, StringView subkey, unsigned long access) {
    const winpp::WideString wsub(subkey);
    HKEY h = nullptr;
    const LONG rc = ::RegOpenKeyExW(root, wsub.c_str(), 0, static_cast<DWORD>(access), &h);
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegOpenKeyExW");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalRegistryHandle>(winpp::HandleKind::registry, h);
}

WINPP_INLINE result<handle> key::create(HKEY root, StringView subkey, unsigned long access) {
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
    return winpp::detail::makeHandle<winpp::detail::InternalRegistryHandle>(winpp::HandleKind::registry, h);
}

WINPP_INLINE result<String> key::GetString(StringView name) const {
    if (!m_hKey.IsValid()) return winpp::error(6u, "key::GetString");

    const winpp::WideString wname(name);
    DWORD type = 0;
    DWORD GetSize = 0;
    LONG rc = ::RegQueryValueExW(m_hKey.get(), wname.c_str(), nullptr, &type, nullptr, &GetSize);
    if (rc != ERROR_SUCCESS) {
        return winpp::error(static_cast<unsigned long>(rc), "RegQueryValueExW");
    }
    if (type != REG_SZ && type != REG_EXPAND_SZ) {
        return winpp::MakeError(winpp::WinPPErrorCode::typeMismatch, "key::GetString");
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
    if (type != REG_DWORD) return winpp::MakeError(winpp::WinPPErrorCode::typeMismatch, "key::GetDword");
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

WINPP_INLINE result<String> GetString(const handle& h, StringView name) {
    std::shared_ptr<winpp::detail::InternalRegistryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalRegistryHandle>(h, winpp::HandleKind::registry);
    if (!p) return winpp::error(6u, "sys::GetString");
    return p->m_key.GetString(name);
}

WINPP_INLINE result<unsigned long> GetDword(const handle& h, StringView name) {
    std::shared_ptr<winpp::detail::InternalRegistryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalRegistryHandle>(h, winpp::HandleKind::registry);
    if (!p) return winpp::error(6u, "sys::GetDword");
    return p->m_key.GetDword(name);
}

WINPP_INLINE result<void> SetString(const handle& h, StringView name, StringView value) {
    std::shared_ptr<winpp::detail::InternalRegistryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalRegistryHandle>(h, winpp::HandleKind::registry);
    if (!p) return winpp::error(6u, "sys::SetString");
    return p->m_key.SetString(name, value);
}

WINPP_INLINE result<void> SetDword(const handle& h, StringView name, unsigned long value) {
    std::shared_ptr<winpp::detail::InternalRegistryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalRegistryHandle>(h, winpp::HandleKind::registry);
    if (!p) return winpp::error(6u, "sys::SetDword");
    return p->m_key.SetDword(name, value);
}

WINPP_INLINE result<void> RemoveValue(const handle& h, StringView name) {
    std::shared_ptr<winpp::detail::InternalRegistryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalRegistryHandle>(h, winpp::HandleKind::registry);
    if (!p) return winpp::error(6u, "sys::RemoveValue");
    return p->m_key.RemoveValue(name);
}

WINPP_INLINE result<void> RemoveSubkey(const handle& h, StringView subkey) {
    std::shared_ptr<winpp::detail::InternalRegistryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalRegistryHandle>(h, winpp::HandleKind::registry);
    if (!p) return winpp::error(6u, "sys::RemoveSubkey");
    return p->m_key.RemoveSubkey(subkey);
}

WINPP_INLINE result<void> RemoveTree(const handle& h, StringView subkey) {
    std::shared_ptr<winpp::detail::InternalRegistryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalRegistryHandle>(h, winpp::HandleKind::registry);
    if (!p) return winpp::error(6u, "sys::RemoveTree");
    return p->m_key.RemoveTree(subkey);
}

WINPP_INLINE result<HKEY> GetKeyNative(const handle& h) {
    std::shared_ptr<winpp::detail::InternalRegistryHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalRegistryHandle>(h, winpp::HandleKind::registry);
    if (!p) return winpp::error(6u, "sys::GetKeyNative");
    return p->m_key.GetNative();
}

}  // namespace sys
}  // namespace winpp
#endif

// ============================================================
// 来源: include/winpp/sys/env.hpp
// ============================================================
// WinAPI++ 环境变量


#include <string>

namespace winpp {
namespace sys {

WINPP_NODISCARD WINPP_API result<String> GetEnv(StringView name);
WINPP_NODISCARD WINPP_API result<void> SetEnv(StringView name, StringView value);
WINPP_NODISCARD WINPP_API result<void> UnsetEnv(StringView name);

// 展开 %VAR% 形式的环境变量引用
WINPP_NODISCARD WINPP_API String ExpandEnv(StringView input);

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/env.inl
// ============================================================
// 唯一实现源：环境变量

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <string>

namespace winpp {
namespace sys {

WINPP_INLINE result<String> GetEnv(StringView name) {
    const winpp::WideString wname(name);
    ::SetLastError(ERROR_SUCCESS);
    const DWORD need = ::GetEnvironmentVariableW(wname.c_str(), nullptr, 0);
    if (need == 0) {
        const DWORD err = ::GetLastError();
        if (err == ERROR_ENVVAR_NOT_FOUND) {
            return winpp::error(203u, "GetEnvironmentVariableW");  // ERROR_ENVVAR_NOT_FOUND
        }
        if (err == ERROR_SUCCESS) return String();  // 变量存在但值为空
        return winpp::error(static_cast<unsigned long>(err), "GetEnvironmentVariableW");
    }

    std::wstring buf(static_cast<std::size_t>(need), L'\0');
    ::SetLastError(ERROR_SUCCESS);
    const DWORD n = ::GetEnvironmentVariableW(wname.c_str(), &buf[0], need);
    if (n == 0) {
        const DWORD err = ::GetLastError();
        if (err == ERROR_SUCCESS) return String();  // 空值
        return winpp::error(static_cast<unsigned long>(err), "GetEnvironmentVariableW");
    }
    buf.resize(static_cast<std::size_t>(n));
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

WINPP_INLINE result<void> SetEnv(StringView name, StringView value) {
    const winpp::WideString wname(name);
    const winpp::WideString wvalue(value);
    if (!::SetEnvironmentVariableW(wname.c_str(), wvalue.c_str())) {
        return winpp::CaptureLastError("SetEnvironmentVariableW");
    }
    return result<void>();
}

WINPP_INLINE result<void> UnsetEnv(StringView name) {
    const winpp::WideString wname(name);
    if (!::SetEnvironmentVariableW(wname.c_str(), nullptr)) {
        return winpp::CaptureLastError("SetEnvironmentVariableW");
    }
    return result<void>();
}

WINPP_INLINE String ExpandEnv(StringView input) {
    const winpp::WideString win(input);
    const DWORD need = ::ExpandEnvironmentStringsW(win.c_str(), nullptr, 0);
    if (need == 0) return String(input.data(), input.size());

    std::wstring buf(static_cast<std::size_t>(need), L'\0');
    const DWORD n = ::ExpandEnvironmentStringsW(win.c_str(), &buf[0], need);
    if (n == 0) return String(input.data(), input.size());
    buf.resize(static_cast<std::size_t>(n > 0 ? n - 1 : 0));
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

}  // namespace sys
}  // namespace winpp
#endif

// ============================================================
// 来源: include/winpp/sys/time.hpp
// ============================================================
// WinAPI++ 时间


#include <string>

namespace winpp {
namespace sys {

struct SystemTime {
    unsigned short year;
    unsigned short month;
    unsigned short day;
    unsigned short hour;
    unsigned short minute;
    unsigned short second;
    unsigned short millisecond;
};

WINPP_NODISCARD WINPP_API SystemTime NowLocal();
WINPP_NODISCARD WINPP_API SystemTime NowUtc();

// Unix 毫秒时间戳（1970-01-01 起）
WINPP_NODISCARD WINPP_API unsigned long long NowUnixMillis();

// 格式化为 "YYYY-MM-DD HH:MM:SS"
WINPP_NODISCARD WINPP_API String FormatTime(const SystemTime& t);

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/time.inl
// ============================================================
// 唯一实现源：时间

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstdio>
#include <string>

namespace winpp {
namespace sys {

namespace detail {

inline SystemTime from_systemtime(const SYSTEMTIME& st) {
    SystemTime t;
    t.year = st.wYear;
    t.month = st.wMonth;
    t.day = st.wDay;
    t.hour = st.wHour;
    t.minute = st.wMinute;
    t.second = st.wSecond;
    t.millisecond = st.wMilliseconds;
    return t;
}

}  // namespace detail

WINPP_INLINE SystemTime NowLocal() {
    SYSTEMTIME st;
    ::GetLocalTime(&st);
    return detail::from_systemtime(st);
}

WINPP_INLINE SystemTime NowUtc() {
    SYSTEMTIME st;
    ::GetSystemTime(&st);
    return detail::from_systemtime(st);
}

WINPP_INLINE unsigned long long NowUnixMillis() {
    FILETIME ft;
    ::GetSystemTimeAsFileTime(&ft);

    ULARGE_INTEGER u;
    u.LowPart = ft.dwLowDateTime;
    u.HighPart = ft.dwHighDateTime;

    // FILETIME 是 100ns 单位，起点 1601-01-01；
    // 转成毫秒后减去 1601 到 1970 的偏移。
    const unsigned long long ms = u.QuadPart / 10000ull;
    const unsigned long long epoch_offset = 11644473600000ull;
    return ms >= epoch_offset ? ms - epoch_offset : 0ull;
}

WINPP_INLINE String FormatTime(const SystemTime& t) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%04u-%02u-%02u %02u:%02u:%02u",
                  static_cast<unsigned>(t.year),
                  static_cast<unsigned>(t.month),
                  static_cast<unsigned>(t.day),
                  static_cast<unsigned>(t.hour),
                  static_cast<unsigned>(t.minute),
                  static_cast<unsigned>(t.second));
    return String(buf);
}

}  // namespace sys
}  // namespace winpp
#endif

// ============================================================
// 来源: include/winpp/sys/service.hpp
// ============================================================
// WinAPI++ Windows 服务（Service Control Manager / Service）
//
// 统一 Handle 机制：
//   - OpenServiceManager -> HandleKind::service_manager
//   - ServiceOpen / ServiceCreate -> HandleKind::service
//   - 具体操作由 sys 命名空间自由函数完成（避免与 Win32 宏 StartService 等同名）。


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <winsvc.h>

#include <string>
#include <vector>

namespace winpp {
namespace sys {

enum class ServiceState : unsigned long {
    stopped = SERVICE_STOPPED,
    start_pending = SERVICE_START_PENDING,
    stop_pending = SERVICE_STOP_PENDING,
    running = SERVICE_RUNNING,
    continue_pending = SERVICE_CONTINUE_PENDING,
    pause_pending = SERVICE_PAUSE_PENDING,
    paused = SERVICE_PAUSED
};

enum class ServiceStartType : unsigned long {
    boot = SERVICE_BOOT_START,
    system = SERVICE_SYSTEM_START,
    auto_start = SERVICE_AUTO_START,
    demand = SERVICE_DEMAND_START,
    disabled = SERVICE_DISABLED
};

enum class ServiceErrorControl : unsigned long {
    ignore = SERVICE_ERROR_IGNORE,
    normal = SERVICE_ERROR_NORMAL,
    severe = SERVICE_ERROR_SEVERE,
    critical = SERVICE_ERROR_CRITICAL
};

enum class ServiceControlCode : unsigned long {
    stop = SERVICE_CONTROL_STOP,
    pause = SERVICE_CONTROL_PAUSE,
    continue_service = SERVICE_CONTROL_CONTINUE,
    interrogate = SERVICE_CONTROL_INTERROGATE,
    shutdown = SERVICE_CONTROL_SHUTDOWN,
    param_change = SERVICE_CONTROL_PARAMCHANGE,
    netbind_add = SERVICE_CONTROL_NETBINDADD,
    netbind_remove = SERVICE_CONTROL_NETBINDREMOVE,
    netbind_enable = SERVICE_CONTROL_NETBINDENABLE,
    netbind_disable = SERVICE_CONTROL_NETBINDDISABLE
};

struct ServiceStatus {
    ServiceState  state = ServiceState::stopped;
    unsigned long service_type = 0;
    unsigned long controls_accepted = 0;
    unsigned long win32_exit_code = 0;
    unsigned long service_specific_exit_code = 0;
    unsigned long checkpoint = 0;
    unsigned long wait_hint = 0;
    unsigned long process_id = 0;
};

struct ServiceCreateOptions {
    StringView service_name;
    StringView display_name;
    StringView binary_path;
    StringView account;      // 空 = LocalSystem
    StringView password;     // 空则传 nullptr
    unsigned long desired_access = SERVICE_ALL_ACCESS;
    unsigned long service_type = SERVICE_WIN32_OWN_PROCESS;
    ServiceStartType start_type = ServiceStartType::demand;
    ServiceErrorControl error_control = ServiceErrorControl::normal;
};

struct ServiceChangeOptions {
    unsigned long service_type = SERVICE_NO_CHANGE;
    unsigned long start_type = SERVICE_NO_CHANGE;
    unsigned long error_control = SERVICE_NO_CHANGE;
    StringView binary_path;
    StringView load_order_group;
    StringView account;
    StringView password;
    StringView display_name;
};

struct ServiceConfig {
    unsigned long service_type = 0;
    ServiceStartType start_type = ServiceStartType::demand;
    ServiceErrorControl error_control = ServiceErrorControl::normal;
    String binary_path;
    String load_order_group;
    std::vector<String> dependencies;
    String account;
    String display_name;
};

// SCM 句柄（HandleKind::service_manager）
WINPP_NODISCARD WINPP_API result<handle> OpenServiceManager(
    unsigned long access = SC_MANAGER_CONNECT);

// 服务句柄（HandleKind::service）
WINPP_NODISCARD WINPP_API result<handle> ServiceOpen(
    const handle& manager, StringView name, unsigned long access = SERVICE_QUERY_STATUS);
WINPP_NODISCARD WINPP_API result<handle> ServiceCreate(
    const handle& manager, const ServiceCreateOptions& options);
WINPP_NODISCARD WINPP_API result<void> ServiceDelete(const handle& service);
WINPP_NODISCARD WINPP_API result<void> ServiceStart(const handle& service);

WINPP_NODISCARD WINPP_API result<ServiceStatus> ServiceControl(
    const handle& service, unsigned long control);
WINPP_NODISCARD WINPP_API result<ServiceStatus> ServiceControl(
    const handle& service, ServiceControlCode control);
WINPP_NODISCARD WINPP_API result<ServiceStatus> ServiceStop(const handle& service);
WINPP_NODISCARD WINPP_API result<ServiceStatus> ServicePause(const handle& service);
WINPP_NODISCARD WINPP_API result<ServiceStatus> ServiceContinue(const handle& service);

WINPP_NODISCARD WINPP_API result<ServiceStatus> ServiceQueryStatus(const handle& service);
WINPP_NODISCARD WINPP_API result<ServiceConfig> ServiceQueryConfig(const handle& service);
WINPP_NODISCARD WINPP_API result<void> ServiceChangeConfig(
    const handle& service, const ServiceChangeOptions& options);

// 取原生 SC_HANDLE（service 或 service_manager 均可）
WINPP_NODISCARD WINPP_API result<SC_HANDLE> ServiceGetNative(const handle& h);

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/service.inl
// ============================================================
// 唯一实现源：Windows 服务（SCM / Service）

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <winsvc.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace winpp {
namespace detail {

struct InternalServiceManagerHandle : InternalHandleBase {
    winpp::ServiceHandle m_handle;
    explicit InternalServiceManagerHandle(SC_HANDLE h) : m_handle(h) {}
};

struct InternalServiceHandle : InternalHandleBase {
    winpp::ServiceHandle m_handle;
    explicit InternalServiceHandle(SC_HANDLE h) : m_handle(h) {}
};

}  // namespace detail

namespace sys {

namespace detail {

inline String serviceWideToUtf8(const wchar_t* p) {
    if (p == nullptr) return String();
    const std::wstring w(p);
    return winpp::ToUtf8(winpp::WStringView(w.data(), w.size()));
}

inline ServiceStatus serviceStatusFromWin32(const SERVICE_STATUS& st) {
    ServiceStatus s;
    s.state = static_cast<ServiceState>(st.dwCurrentState);
    s.service_type = st.dwServiceType;
    s.controls_accepted = st.dwControlsAccepted;
    s.win32_exit_code = st.dwWin32ExitCode;
    s.service_specific_exit_code = st.dwServiceSpecificExitCode;
    s.checkpoint = st.dwCheckPoint;
    s.wait_hint = st.dwWaitHint;
    s.process_id = 0;
    return s;
}

inline ServiceStatus serviceStatusFromProcess(const SERVICE_STATUS_PROCESS& st) {
    ServiceStatus s;
    s.state = static_cast<ServiceState>(st.dwCurrentState);
    s.service_type = st.dwServiceType;
    s.controls_accepted = st.dwControlsAccepted;
    s.win32_exit_code = st.dwWin32ExitCode;
    s.service_specific_exit_code = st.dwServiceSpecificExitCode;
    s.checkpoint = st.dwCheckPoint;
    s.wait_hint = st.dwWaitHint;
    s.process_id = st.dwProcessId;
    return s;
}

inline std::shared_ptr<winpp::detail::InternalServiceHandle> serviceHandle(
    const handle& h, const char* context) {
    (void)context;
    return winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
        h, winpp::HandleKind::service);
}

}  // namespace detail

WINPP_INLINE result<handle> OpenServiceManager(unsigned long access) {
    SC_HANDLE h = ::OpenSCManagerW(nullptr, nullptr, static_cast<DWORD>(access));
    if (h == nullptr) return winpp::CaptureLastError("OpenSCManagerW");
    return winpp::detail::makeHandle<winpp::detail::InternalServiceManagerHandle>(
        winpp::HandleKind::service_manager, h);
}

WINPP_INLINE result<handle> ServiceOpen(const handle& manager, StringView name,
                                        unsigned long access) {
    std::shared_ptr<winpp::detail::InternalServiceManagerHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceManagerHandle>(
            manager, winpp::HandleKind::service_manager);
    if (!p) return winpp::error(6u, "sys::ServiceOpen");
    const winpp::WideString wname(name);
    SC_HANDLE h = ::OpenServiceW(p->m_handle.get(), wname.c_str(), static_cast<DWORD>(access));
    if (h == nullptr) return winpp::CaptureLastError("OpenServiceW");
    return winpp::detail::makeHandle<winpp::detail::InternalServiceHandle>(
        winpp::HandleKind::service, h);
}

WINPP_INLINE result<handle> ServiceCreate(const handle& manager,
                                          const ServiceCreateOptions& options) {
    std::shared_ptr<winpp::detail::InternalServiceManagerHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceManagerHandle>(
            manager, winpp::HandleKind::service_manager);
    if (!p) return winpp::error(6u, "sys::ServiceCreate");
    if (options.service_name.empty() || options.binary_path.empty()) {
        return winpp::error(87u, "sys::ServiceCreate");  // ERROR_INVALID_PARAMETER
    }

    const winpp::WideString wname(options.service_name);
    const winpp::WideString wdisplay(options.display_name);
    const winpp::WideString wbinary(options.binary_path);
    const winpp::WideString waccount(options.account);
    const winpp::WideString wpassword(options.password);

    const wchar_t* pDisplay = options.display_name.empty() ? nullptr : wdisplay.c_str();
    const wchar_t* pAccount = options.account.empty() ? nullptr : waccount.c_str();
    const wchar_t* pPassword = options.password.empty() ? nullptr : wpassword.c_str();

    SC_HANDLE h = ::CreateServiceW(
        p->m_handle.get(), wname.c_str(), pDisplay,
        static_cast<DWORD>(options.desired_access),
        static_cast<DWORD>(options.service_type),
        static_cast<DWORD>(options.start_type),
        static_cast<DWORD>(options.error_control),
        wbinary.c_str(), nullptr, nullptr, nullptr, pAccount, pPassword);
    if (h == nullptr) return winpp::CaptureLastError("CreateServiceW");
    return winpp::detail::makeHandle<winpp::detail::InternalServiceHandle>(
        winpp::HandleKind::service, h);
}

WINPP_INLINE result<void> ServiceDelete(const handle& service) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceDelete");
    if (!::DeleteService(p->m_handle.get())) {
        return winpp::CaptureLastError("DeleteServiceW");
    }
    return result<void>();
}

WINPP_INLINE result<void> ServiceStart(const handle& service) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceStart");
    if (!::StartServiceW(p->m_handle.get(), 0, nullptr)) {
        return winpp::CaptureLastError("StartServiceW");
    }
    return result<void>();
}

WINPP_INLINE result<ServiceStatus> ServiceControl(const handle& service, unsigned long control) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceControl");
    SERVICE_STATUS st;
    ::ZeroMemory(&st, sizeof(st));
    if (!::ControlService(p->m_handle.get(), static_cast<DWORD>(control), &st)) {
        return winpp::CaptureLastError("ControlService");
    }
    return winpp::sys::detail::serviceStatusFromWin32(st);
}

WINPP_INLINE result<ServiceStatus> ServiceControl(const handle& service,
                                                  ServiceControlCode control) {
    return ServiceControl(service, static_cast<unsigned long>(control));
}

WINPP_INLINE result<ServiceStatus> ServiceStop(const handle& service) {
    return ServiceControl(service, static_cast<unsigned long>(SERVICE_CONTROL_STOP));
}

WINPP_INLINE result<ServiceStatus> ServicePause(const handle& service) {
    return ServiceControl(service, static_cast<unsigned long>(SERVICE_CONTROL_PAUSE));
}

WINPP_INLINE result<ServiceStatus> ServiceContinue(const handle& service) {
    return ServiceControl(service, static_cast<unsigned long>(SERVICE_CONTROL_CONTINUE));
}

WINPP_INLINE result<ServiceStatus> ServiceQueryStatus(const handle& service) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceQueryStatus");

    SERVICE_STATUS_PROCESS st;
    ::ZeroMemory(&st, sizeof(st));
    DWORD needed = 0;
    if (!::QueryServiceStatusEx(p->m_handle.get(), SC_STATUS_PROCESS_INFO,
                                 reinterpret_cast<LPBYTE>(&st),
                                 static_cast<DWORD>(sizeof(st)), &needed)) {
        return winpp::CaptureLastError("QueryServiceStatusEx");
    }
    return winpp::sys::detail::serviceStatusFromProcess(st);
}

WINPP_INLINE result<ServiceConfig> ServiceQueryConfig(const handle& service) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceQueryConfig");

    DWORD needed = 0;
    if (!::QueryServiceConfigW(p->m_handle.get(), nullptr, 0, &needed)) {
        const DWORD err = ::GetLastError();
        if (err != ERROR_INSUFFICIENT_BUFFER) {
            return winpp::error(static_cast<unsigned long>(err), "QueryServiceConfigW");
        }
    }
    if (needed < sizeof(QUERY_SERVICE_CONFIGW)) needed = static_cast<DWORD>(sizeof(QUERY_SERVICE_CONFIGW));
    std::vector<unsigned char> buf(needed);
    DWORD needed2 = 0;
    if (!::QueryServiceConfigW(p->m_handle.get(),
                               reinterpret_cast<LPQUERY_SERVICE_CONFIGW>(&buf[0]),
                               needed, &needed2)) {
        return winpp::CaptureLastError("QueryServiceConfigW");
    }

    const QUERY_SERVICE_CONFIGW* cfg =
        reinterpret_cast<const QUERY_SERVICE_CONFIGW*>(&buf[0]);
    ServiceConfig out;
    out.service_type = cfg->dwServiceType;
    out.start_type = static_cast<ServiceStartType>(cfg->dwStartType);
    out.error_control = static_cast<ServiceErrorControl>(cfg->dwErrorControl);
    out.binary_path = winpp::sys::detail::serviceWideToUtf8(cfg->lpBinaryPathName);
    out.load_order_group = winpp::sys::detail::serviceWideToUtf8(cfg->lpLoadOrderGroup);
    out.account = winpp::sys::detail::serviceWideToUtf8(cfg->lpServiceStartName);
    out.display_name = winpp::sys::detail::serviceWideToUtf8(cfg->lpDisplayName);

    if (cfg->lpDependencies != nullptr) {
        const wchar_t* cur = cfg->lpDependencies;
        while (*cur != L'\0') {
            const std::wstring one(cur);
            out.dependencies.push_back(
                winpp::ToUtf8(winpp::WStringView(one.data(), one.size())));
            cur += one.size() + 1;
        }
    }
    return out;
}

WINPP_INLINE result<void> ServiceChangeConfig(const handle& service,
                                              const ServiceChangeOptions& options) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceChangeConfig");

    const winpp::WideString wbinary(options.binary_path);
    const winpp::WideString wload(options.load_order_group);
    const winpp::WideString waccount(options.account);
    const winpp::WideString wpassword(options.password);
    const winpp::WideString wdisplay(options.display_name);

    const wchar_t* pBinary = options.binary_path.empty() ? nullptr : wbinary.c_str();
    const wchar_t* pLoad = options.load_order_group.empty() ? nullptr : wload.c_str();
    const wchar_t* pAccount = options.account.empty() ? nullptr : waccount.c_str();
    const wchar_t* pPassword = options.password.empty() ? nullptr : wpassword.c_str();
    const wchar_t* pDisplay = options.display_name.empty() ? nullptr : wdisplay.c_str();

    if (!::ChangeServiceConfigW(p->m_handle.get(), options.service_type, options.start_type,
                                options.error_control, pBinary, pLoad, nullptr, nullptr,
                                pAccount, pPassword, pDisplay)) {
        return winpp::CaptureLastError("ChangeServiceConfigW");
    }
    return result<void>();
}

WINPP_INLINE result<SC_HANDLE> ServiceGetNative(const handle& h) {
    if (h.kind == winpp::HandleKind::service) {
        std::shared_ptr<winpp::detail::InternalServiceHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
                h, winpp::HandleKind::service);
        if (!p) return winpp::error(6u, "sys::ServiceGetNative");
        return p->m_handle.get();
    }
    if (h.kind == winpp::HandleKind::service_manager) {
        std::shared_ptr<winpp::detail::InternalServiceManagerHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalServiceManagerHandle>(
                h, winpp::HandleKind::service_manager);
        if (!p) return winpp::error(6u, "sys::ServiceGetNative");
        return p->m_handle.get();
    }
    return winpp::error(6u, "sys::ServiceGetNative");
}

}  // namespace sys
}  // namespace winpp
#endif

// ============================================================
// 来源: include/winpp/sys/module.hpp
// ============================================================
// WinAPI++ DLL / 模块加载
//
// 模块句柄使用 HandleKind::module：
//   - ModuleLoad / ModuleLoadEx 返回拥有所有权的模块句柄（最后释放时 FreeLibrary）
//   - ModuleOpen / ModuleMain 返回非拥有句柄（不调用 FreeLibrary）


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

namespace winpp {
namespace sys {

// 加载 DLL/模块（LoadLibraryW），返回拥有该模块引用的 handle；释放最后一个 handle 时 FreeLibrary。
WINPP_NODISCARD WINPP_API result<handle> ModuleLoad(StringView path);

// 按标志加载（LoadLibraryExW）；flags 为 LOAD_LIBRARY_* 等。
WINPP_NODISCARD WINPP_API result<handle> ModuleLoadEx(StringView path,
                                                      unsigned long flags = 0);

// 查询已加载模块（GetModuleHandleW），返回非拥有 handle（不自动 FreeLibrary）。
WINPP_NODISCARD WINPP_API result<handle> ModuleOpen(StringView name);

// 当前进程主模块（GetModuleHandleW(nullptr)），非拥有 handle。
WINPP_NODISCARD WINPP_API result<handle> ModuleMain();

// 取导出符号地址（GetProcAddress）；name 必须是 NUL 安全的 ASCII 导出名。
WINPP_NODISCARD WINPP_API result<FARPROC> ModuleSymbol(const handle& module,
                                                       StringView name);

// 模块文件完整路径（GetModuleFileNameW → UTF-8）。
WINPP_NODISCARD WINPP_API result<String> ModulePath(const handle& module);

// 取原生 HMODULE（逃生通道）。
WINPP_NODISCARD WINPP_API result<HMODULE> ModuleGetNative(const handle& module);

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/module.inl
// ============================================================
// 唯一实现源：DLL / 模块加载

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
#endif

// ============================================================
// 来源: include/winpp/sys/token.hpp
// ============================================================
// WinAPI++ 安全令牌（Access Token）API
//
// 令牌句柄使用 HandleKind::token，内部 InternalTokenHandle 拥有 HANDLE，
// 最后一个 handle 副本释放时 CloseHandle。



#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstddef>
#include <vector>

namespace winpp {
namespace sys {

enum class TokenType : int {
    primary = TokenPrimary,
    impersonation = TokenImpersonation
};

enum class ImpersonationLevel : int {
    anonymous = SecurityAnonymous,
    identification = SecurityIdentification,
    impersonation = SecurityImpersonation,
    delegation = SecurityDelegation
};

// 打开当前进程令牌（GetCurrentProcess + OpenProcessToken）。
WINPP_NODISCARD WINPP_API result<handle> TokenOpenProcess(
    unsigned long access = TOKEN_QUERY);

// 打开指定进程（HandleKind::process）的令牌。
WINPP_NODISCARD WINPP_API result<handle> TokenOpenProcess(
    const handle& process, unsigned long access = TOKEN_QUERY);

// 打开当前线程的模拟令牌（OpenThreadToken）；无线程令牌时返回 ERROR_NO_TOKEN (1008)。
WINPP_NODISCARD WINPP_API result<handle> TokenOpenThread(
    unsigned long access = TOKEN_QUERY, bool openAsSelf = false);

// 复制令牌（DuplicateTokenEx）。
WINPP_NODISCARD WINPP_API result<handle> TokenDuplicate(
    const handle& token, unsigned long desiredAccess = TOKEN_ALL_ACCESS,
    TokenType type = TokenType::impersonation,
    ImpersonationLevel level = ImpersonationLevel::impersonation);

// 令牌信息（GetTokenInformation 两段缓冲；infoClass 为 TOKEN_INFORMATION_CLASS 值）。
WINPP_NODISCARD WINPP_API result<std::vector<unsigned char> > TokenQuery(
    const handle& token, int infoClass);

// 常见类型化查询。
WINPP_NODISCARD WINPP_API result<bool> TokenElevated(const handle& token);
WINPP_NODISCARD WINPP_API result<String> TokenUserSid(const handle& token);

// 权限（LUID / 启用 / 查询）。
WINPP_NODISCARD WINPP_API result<LUID> TokenPrivilegeValue(StringView name);
WINPP_NODISCARD WINPP_API result<void> TokenSetPrivilege(
    const handle& token, StringView name, bool enable = true);
WINPP_NODISCARD WINPP_API result<bool> TokenHasPrivilege(
    const handle& token, StringView name);

// 模拟 / 结束模拟（ImpersonateLoggedOnUser / RevertToSelf）。
WINPP_NODISCARD WINPP_API result<void> TokenImpersonate(const handle& token);
WINPP_NODISCARD WINPP_API result<void> TokenRevertToSelf();

// 原生 HANDLE（逃生通道；调用方不得 CloseHandle）。
WINPP_NODISCARD WINPP_API result<HANDLE> TokenGetNative(const handle& token);

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/token.inl
// ============================================================
// 唯一实现源：安全令牌 API

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <sddl.h>

#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace winpp {
namespace detail {

struct InternalTokenHandle : InternalHandleBase {
    HANDLE m_token;

    explicit InternalTokenHandle(HANDLE h) noexcept : m_token(h) {}

    ~InternalTokenHandle() {
        if (m_token != nullptr && m_token != INVALID_HANDLE_VALUE) {
            ::CloseHandle(m_token);
        }
    }

    bool IsAlive() const noexcept override {
        return m_token != nullptr && m_token != INVALID_HANDLE_VALUE;
    }
};

}  // namespace detail

namespace sys {

WINPP_INLINE result<handle> TokenOpenProcess(unsigned long access) {
    HANDLE h = nullptr;
    if (!::OpenProcessToken(::GetCurrentProcess(), static_cast<DWORD>(access), &h)) {
        return winpp::CaptureLastError("OpenProcessToken");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalTokenHandle>(
        winpp::HandleKind::token, h);
}

WINPP_INLINE result<handle> TokenOpenProcess(const handle& process, unsigned long access) {
    auto native = winpp::sys::GetNative(process);
    if (!native) return native.error();

    HANDLE h = nullptr;
    if (!::OpenProcessToken(native.value(), static_cast<DWORD>(access), &h)) {
        return winpp::CaptureLastError("OpenProcessToken");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalTokenHandle>(
        winpp::HandleKind::token, h);
}

WINPP_INLINE result<handle> TokenOpenThread(unsigned long access, bool openAsSelf) {
    HANDLE h = nullptr;
    if (!::OpenThreadToken(::GetCurrentThread(), static_cast<DWORD>(access),
                           openAsSelf ? TRUE : FALSE, &h)) {
        return winpp::CaptureLastError("OpenThreadToken");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalTokenHandle>(
        winpp::HandleKind::token, h);
}

WINPP_INLINE result<handle> TokenDuplicate(const handle& token, unsigned long desiredAccess,
                                           TokenType type, ImpersonationLevel level) {
    std::shared_ptr<winpp::detail::InternalTokenHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTokenHandle>(
            token, winpp::HandleKind::token);
    if (!p) return winpp::error(6u, "sys::TokenDuplicate");

    HANDLE h = nullptr;
    if (!::DuplicateTokenEx(p->m_token, static_cast<DWORD>(desiredAccess), nullptr,
                            static_cast<SECURITY_IMPERSONATION_LEVEL>(static_cast<int>(level)),
                            static_cast<TOKEN_TYPE>(static_cast<int>(type)), &h)) {
        return winpp::CaptureLastError("DuplicateTokenEx");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalTokenHandle>(
        winpp::HandleKind::token, h);
}

WINPP_INLINE result<std::vector<unsigned char> > TokenQuery(const handle& token, int infoClass) {
    std::shared_ptr<winpp::detail::InternalTokenHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTokenHandle>(
            token, winpp::HandleKind::token);
    if (!p) return winpp::error(6u, "sys::TokenQuery");

    const TOKEN_INFORMATION_CLASS cls = static_cast<TOKEN_INFORMATION_CLASS>(infoClass);
    DWORD needed = 0;
    ::SetLastError(ERROR_SUCCESS);
    if (!::GetTokenInformation(p->m_token, cls, nullptr, 0, &needed)) {
        const DWORD err = ::GetLastError();
        // 某些信息类别（如 TokenElevation）返回 ERROR_BAD_LENGTH(24) 且同时给出 needed；
        // 只要 needed > 0 就继续按所需缓冲查询。
        if (needed == 0) {
            if (err == ERROR_SUCCESS) return winpp::error(122u, "GetTokenInformation");
            return winpp::error(static_cast<unsigned long>(err), "GetTokenInformation");
        }
    }
    if (needed == 0) return winpp::error(122u, "GetTokenInformation");

    std::vector<unsigned char> buf(static_cast<std::size_t>(needed));
    DWORD written = 0;
    if (!::GetTokenInformation(p->m_token, cls, buf.data(), needed, &written)) {
        return winpp::CaptureLastError("GetTokenInformation");
    }
    if (written > 0 && written < buf.size()) {
        buf.resize(static_cast<std::size_t>(written));
    }
    return buf;
}

WINPP_INLINE result<bool> TokenElevated(const handle& token) {
    auto data = TokenQuery(token, static_cast<int>(TokenElevation));
    if (!data) return data.error();
    if (data.value().size() < sizeof(TOKEN_ELEVATION)) {
        return winpp::error(13u, "sys::TokenElevated");  // ERROR_INVALID_DATA
    }
    TOKEN_ELEVATION elev;
    ::ZeroMemory(&elev, sizeof(elev));
    std::memcpy(&elev, data.value().data(), sizeof(elev));
    return elev.TokenIsElevated != 0;
}

WINPP_INLINE result<String> TokenUserSid(const handle& token) {
    auto data = TokenQuery(token, static_cast<int>(TokenUser));
    if (!data) return data.error();
    if (data.value().size() < sizeof(TOKEN_USER)) {
        return winpp::error(13u, "sys::TokenUserSid");
    }

    TOKEN_USER user;
    ::ZeroMemory(&user, sizeof(user));
    std::memcpy(&user, data.value().data(), sizeof(user));

    LPWSTR sidText = nullptr;
    if (!::ConvertSidToStringSidW(user.User.Sid, &sidText)) {
        return winpp::CaptureLastError("ConvertSidToStringSidW");
    }
    const std::wstring wide(sidText);
    ::LocalFree(sidText);
    return winpp::ToUtf8(winpp::WStringView(wide.data(), wide.size()));
}

WINPP_INLINE result<LUID> TokenPrivilegeValue(StringView name) {
    if (name.empty()) return winpp::error(87u, "sys::TokenPrivilegeValue");
    const winpp::WideString wname(name);
    LUID luid;
    ::ZeroMemory(&luid, sizeof(luid));
    if (!::LookupPrivilegeValueW(nullptr, wname.c_str(), &luid)) {
        return winpp::CaptureLastError("LookupPrivilegeValueW");
    }
    return luid;
}

WINPP_INLINE result<void> TokenSetPrivilege(const handle& token, StringView name, bool enable) {
    std::shared_ptr<winpp::detail::InternalTokenHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTokenHandle>(
            token, winpp::HandleKind::token);
    if (!p) return winpp::error(6u, "sys::TokenSetPrivilege");

    auto luid = TokenPrivilegeValue(name);
    if (!luid) return luid.error();

    TOKEN_PRIVILEGES tp;
    ::ZeroMemory(&tp, sizeof(tp));
    tp.PrivilegeCount = 1;
    tp.Privileges[0].Luid = luid.value();
    tp.Privileges[0].Attributes = enable ? SE_PRIVILEGE_ENABLED : 0;

    ::SetLastError(ERROR_SUCCESS);
    if (!::AdjustTokenPrivileges(p->m_token, FALSE, &tp,
                                 static_cast<DWORD>(sizeof(tp)), nullptr, nullptr)) {
        return winpp::CaptureLastError("AdjustTokenPrivileges");
    }
    if (::GetLastError() == ERROR_NOT_ALL_ASSIGNED) {
        return winpp::error(static_cast<unsigned long>(ERROR_NOT_ALL_ASSIGNED),
                            "AdjustTokenPrivileges");
    }
    return result<void>();
}

WINPP_INLINE result<bool> TokenHasPrivilege(const handle& token, StringView name) {
    auto luid = TokenPrivilegeValue(name);
    if (!luid) return luid.error();

    auto data = TokenQuery(token, static_cast<int>(TokenPrivileges));
    if (!data) return data.error();
    if (data.value().size() < sizeof(DWORD)) return winpp::error(13u, "sys::TokenHasPrivilege");

    const TOKEN_PRIVILEGES* tp = reinterpret_cast<const TOKEN_PRIVILEGES*>(data.value().data());
    const DWORD count = tp->PrivilegeCount;
    const std::size_t bytesNeeded =
        sizeof(DWORD) + static_cast<std::size_t>(count) * sizeof(LUID_AND_ATTRIBUTES);
    if (count > 4096u || data.value().size() < bytesNeeded) {
        return winpp::error(13u, "sys::TokenHasPrivilege");
    }

    for (DWORD i = 0; i < count; ++i) {
        const LUID_AND_ATTRIBUTES& entry = tp->Privileges[i];
        if (entry.Luid.LowPart == luid.value().LowPart &&
            entry.Luid.HighPart == luid.value().HighPart) {
            return (entry.Attributes & SE_PRIVILEGE_ENABLED) != 0;
        }
    }
    return false;
}

WINPP_INLINE result<void> TokenImpersonate(const handle& token) {
    std::shared_ptr<winpp::detail::InternalTokenHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTokenHandle>(
            token, winpp::HandleKind::token);
    if (!p) return winpp::error(6u, "sys::TokenImpersonate");

    if (!::ImpersonateLoggedOnUser(p->m_token)) {
        return winpp::CaptureLastError("ImpersonateLoggedOnUser");
    }
    return result<void>();
}

WINPP_INLINE result<void> TokenRevertToSelf() {
    if (!::RevertToSelf()) return winpp::CaptureLastError("RevertToSelf");
    return result<void>();
}

WINPP_INLINE result<HANDLE> TokenGetNative(const handle& token) {
    std::shared_ptr<winpp::detail::InternalTokenHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTokenHandle>(
            token, winpp::HandleKind::token);
    if (!p) return winpp::error(6u, "sys::TokenGetNative");
    return p->m_token;
}

}  // namespace sys
}  // namespace winpp
#endif


// ============================================================
// 来源: include/winpp/ui/window.hpp
// ============================================================
// WinAPI++ 窗口与消息循环
//
// 设计要点（见 Plan0 §6.5）：
//   - WndProc 用 GWLP_USERDATA 绑定内部 window 对象，未注册的消息走 DefWindowProcW。
//   - 消息处理器用运行时 unordered_map 注册；回调第一个参数为窗口 Handle。
//   - 对外工厂返回统一 Handle（HandleKind::window），业务操作由 ui 命名空间自由函数完成。


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>

namespace winpp {
namespace ui {

struct WindowOptions {
    StringView   title;
    int           width  = 800;
    int           height = 600;
    unsigned long style  = WS_OVERLAPPEDWINDOW;
    bool          center = true;
};

// 消息处理器：第一个参数是窗口 Handle（HandleKind::window）。
typedef std::function<LRESULT(winpp::handle, UINT, WPARAM, LPARAM)> handler;

// 内部窗口实现类；对外请使用 window::create() 返回的 Handle 与 ui 命名空间自由函数。
class window {
public:
    typedef ::winpp::ui::handler handler;

    window() noexcept : m_hWnd(nullptr), m_selfHandleID(0) {}
    window(window&& other) noexcept;
    window& operator=(window&& other) noexcept;
    window(const window&) = delete;
    window& operator=(const window&) = delete;
    ~window();

    // 创建窗口，返回统一句柄（HandleKind::window）。
    WINPP_NODISCARD static result<handle> create(const WindowOptions& opts);

    bool IsValid() const noexcept;
    HWND GetNative() const noexcept { return m_hWnd; }

    void show(int cmd = SW_SHOW) noexcept;
    void hide() noexcept;
    void close() noexcept;
    void SetTitle(StringView title);

    // 注册 / 注销某条消息的处理器
    void on(UINT msg, handler h);
    void off(UINT msg);

    // 局部消息循环，直到收到 WM_QUIT
    int run();

private:
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT dispatch(UINT msg, WPARAM wp, LPARAM lp);

    HWND m_hWnd;
    unsigned long long m_selfHandleID;
    std::unordered_map<UINT, handler> m_mapHandlers;
    mutable std::mutex m_mtx;   // 保护 m_mapHandlers（回调执行期间不持锁）
};

// 全局消息循环（不需要绑定某个窗口时使用）
int MessageLoop();

}  // namespace ui
}  // namespace winpp

// GUI 层实现全部内联，无条件包含

// ============================================================
// 来源: include/winpp/detail/window.inl
// ============================================================
// 唯一实现源：窗口（全部 inline，三形态共用）

#include <memory>
#include <utility>

namespace winpp {
namespace detail {
struct InternalWindowHandle : InternalHandleBase {
    winpp::ui::window m_window;
    explicit InternalWindowHandle(winpp::ui::window&& w) : m_window(std::move(w)) {}
    bool IsAlive() const noexcept override { return m_window.IsValid(); }
};
}  // namespace detail

namespace ui {

namespace detail {

inline const wchar_t* window_class_name() {
    return L"WinppWindowClass";
}

}  // namespace detail

inline window::window(window&& other) noexcept
    : m_hWnd(other.m_hWnd), m_selfHandleID(other.m_selfHandleID),
      m_mapHandlers(std::move(other.m_mapHandlers)) {
    other.m_hWnd = nullptr;
    other.m_selfHandleID = 0;
    if (m_hWnd != nullptr) {
        ::SetWindowLongPtrW(m_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    }
}

inline window& window::operator=(window&& other) noexcept {
    if (this != &other) {
        if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::DestroyWindow(m_hWnd);
        m_hWnd = other.m_hWnd;
        m_selfHandleID = other.m_selfHandleID;
        m_mapHandlers = std::move(other.m_mapHandlers);
        other.m_hWnd = nullptr;
        other.m_selfHandleID = 0;
        if (m_hWnd != nullptr) {
            ::SetWindowLongPtrW(m_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        }
    }
    return *this;
}

inline window::~window() {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) {
        ::DestroyWindow(m_hWnd);
    }
    m_hWnd = nullptr;
}

inline bool window::IsValid() const noexcept {
    return m_hWnd != nullptr && ::IsWindow(m_hWnd) != 0;
}

inline void window::show(int cmd) noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::ShowWindow(m_hWnd, cmd);
}

inline void window::hide() noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::ShowWindow(m_hWnd, SW_HIDE);
}

inline void window::close() noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::PostMessageW(m_hWnd, WM_CLOSE, 0, 0);
}

inline void window::SetTitle(StringView title) {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return;
    const winpp::WideString w(title);
    ::SetWindowTextW(m_hWnd, w.c_str());
}

inline void window::on(UINT msg, handler h) {
    std::lock_guard<std::mutex> lock(m_mtx);
    m_mapHandlers[msg] = std::move(h);
}

inline void window::off(UINT msg) {
    std::lock_guard<std::mutex> lock(m_mtx);
    m_mapHandlers.erase(msg);
}

inline int window::run() {
    MSG msg;
    while (::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

inline LRESULT CALLBACK window::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        window* self = static_cast<window*>(cs->lpCreateParams);
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hWnd = hwnd;
    }

    window* self = reinterpret_cast<window*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self != nullptr) {
        return self->dispatch(msg, wp, lp);
    }
    return ::DefWindowProcW(hwnd, msg, wp, lp);
}

inline LRESULT window::dispatch(UINT msg, WPARAM wp, LPARAM lp) {
    // 在锁内只拷贝任务函数，释放锁后再执行；处理器内部 on/off 不会破坏正在执行的函数对象。
    handler cb;
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        std::unordered_map<UINT, handler>::iterator it = m_mapHandlers.find(msg);
        if (it != m_mapHandlers.end()) cb = it->second;
    }
    if (cb) {
        winpp::handle self = winpp::detail::cloneHandle(m_selfHandleID, winpp::HandleKind::window);
        return cb(std::move(self), msg, wp, lp);
    }
    if (msg == WM_DESTROY) {
        ::PostQuitMessage(0);
    }
    return ::DefWindowProcW(m_hWnd, msg, wp, lp);
}

inline result<handle> window::create(const WindowOptions& opts) {
    static bool registered = false;
    const HINSTANCE hInst = ::GetModuleHandleW(nullptr);

    if (!registered) {
        WNDCLASSEXW wc;
        ::ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = &window::wnd_proc;
        wc.hInstance = hInst;
        wc.hCursor = ::LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));  // IDC_ARROW
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        wc.lpszClassName = detail::window_class_name();
        if (::RegisterClassExW(&wc) == 0) {
            return winpp::CaptureLastError("RegisterClassExW");
        }
        registered = true;
    }

    int x = CW_USEDEFAULT;
    int y = CW_USEDEFAULT;
    int w = opts.width;
    int h = opts.height;

    if (opts.center) {
        RECT rc;
        rc.left = 0;
        rc.top = 0;
        rc.right = w;
        rc.bottom = h;
        ::AdjustWindowRectEx(&rc, static_cast<DWORD>(opts.style), FALSE, 0);
        w = rc.right - rc.left;
        h = rc.bottom - rc.top;
        x = (::GetSystemMetrics(SM_CXSCREEN) - w) / 2;
        y = (::GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    }

    window self;
    const winpp::WideString wtitle(opts.title);

    const HWND hwnd = ::CreateWindowExW(
        0,
        detail::window_class_name(),
        wtitle.c_str(),
        static_cast<DWORD>(opts.style),
        x, y, w, h,
        nullptr, nullptr, hInst, &self);

    if (hwnd == nullptr) {
        return winpp::CaptureLastError("CreateWindowExW");
    }
    self.m_hWnd = hwnd;

    winpp::handle wh = winpp::detail::makeHandle<winpp::detail::InternalWindowHandle>(
        winpp::HandleKind::window, std::move(self));
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(wh, winpp::HandleKind::window);
    if (p) p->m_window.m_selfHandleID = wh.HandleID;
    return wh;
}

inline int MessageLoop() {
    MSG msg;
    while (::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

}  // namespace ui
}  // namespace winpp

// ============================================================
// 来源: include/winpp/ui/dpi.hpp
// ============================================================
// WinAPI++ DPI 感知
//
// 通过 GetProcAddress 动态加载新 API，老系统自动降级。


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

namespace winpp {
namespace ui {

// 开启进程级 DPI 感知（优先 Per-Monitor V2，失败降级为系统级）。
void EnableDpiAwareness();

// 取窗口 DPI；老系统回退到 96。
unsigned int GetWindowDpi(HWND hwnd);

}  // namespace ui
}  // namespace winpp


// ============================================================
// 来源: include/winpp/detail/dpi.inl
// ============================================================
// 唯一实现源：DPI（全部 inline）

// GetProcAddress 返回 FARPROC，转换成具体函数指针在 GCC 下会触发
// -Wcast-function-type。这是动态加载的标准做法，局部抑制。
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wcast-function-type"
#endif

namespace winpp {
namespace ui {

inline void EnableDpiAwareness() {
    typedef BOOL(WINAPI * SetProcessDpiAwarenessContextFn)(HANDLE);
    typedef BOOL(WINAPI * SetProcessDPIAwareFn)();

    const HMODULE user32 = ::GetModuleHandleW(L"user32.dll");
    if (user32 != nullptr) {
        SetProcessDpiAwarenessContextFn fn = reinterpret_cast<SetProcessDpiAwarenessContextFn>(
            ::GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
        if (fn != nullptr) {
            // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = (HANDLE)-4
            if (fn(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)))) return;
        }
    }

    const HMODULE huser32 = ::LoadLibraryW(L"user32.dll");
    if (huser32 != nullptr) {
        SetProcessDPIAwareFn fn = reinterpret_cast<SetProcessDPIAwareFn>(
            ::GetProcAddress(huser32, "SetProcessDPIAware"));
        if (fn != nullptr) fn();
        ::FreeLibrary(huser32);
    }
}

inline unsigned int GetWindowDpi(HWND hwnd) {
    typedef UINT(WINAPI * GetDpiForWindowFn)(HWND);

    const HMODULE user32 = ::GetModuleHandleW(L"user32.dll");
    if (user32 != nullptr) {
        GetDpiForWindowFn fn = reinterpret_cast<GetDpiForWindowFn>(
            ::GetProcAddress(user32, "GetDpiForWindow"));
        if (fn != nullptr && hwnd != nullptr) return fn(hwnd);
    }

    const HDC DeviceContext = ::GetDC(hwnd);
    if (DeviceContext == nullptr) return 96u;
    const unsigned int dpi = static_cast<unsigned int>(::GetDeviceCaps(DeviceContext, LOGPIXELSX));
    ::ReleaseDC(hwnd, DeviceContext);
    return dpi == 0 ? 96u : dpi;
}

}  // namespace ui
}  // namespace winpp

#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic pop
#endif

// ============================================================
// 来源: include/winpp/ui/controls.hpp
// ============================================================
// WinAPI++ 控件薄壳
//
// 只做创建、取文本、启停、显隐这类薄封装，不引入布局引擎。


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
namespace ui {

class control {
public:
    control() noexcept : m_hWnd(nullptr) {}
    control(control&& other) noexcept;
    control& operator=(control&& other) noexcept;
    control(const control&) = delete;
    control& operator=(const control&) = delete;
    ~control();

    bool IsValid() const noexcept;
    HWND GetNative() const noexcept { return m_hWnd; }

    void SetText(StringView text);
    String GetText() const;
    void SetEnabled(bool on);
    void show(int cmd = SW_SHOW);
    void hide() noexcept;

protected:
    void destroy() noexcept;
    HWND m_hWnd;
};

class button : public control {
public:
    // 返回统一句柄（HandleKind::button）；parent 为窗口 Handle。
    WINPP_NODISCARD static result<handle> create(const handle& parent, StringView text,
                                                 int id, int x, int y, int w, int h);
};

class edit : public control {
public:
    // 返回统一句柄（HandleKind::edit）；parent 为窗口 Handle。
    WINPP_NODISCARD static result<handle> create(const handle& parent, StringView text,
                                                 int id, int x, int y, int w, int h);
};

class ListBox : public control {
public:
    // 返回统一句柄（HandleKind::list_box）；parent 为窗口 Handle。
    WINPP_NODISCARD static result<handle> create(const handle& parent, int id,
                                                 int x, int y, int w, int h);

    void        AddItem(StringView text);
    int         GetCount() const;
    String GetItem(int index) const;
    int         GetSelection() const;
    void        SetSelection(int index);
};

}  // namespace ui
}  // namespace winpp


// ============================================================
// 来源: include/winpp/detail/controls.inl
// ============================================================
// 唯一实现源：控件（全部 inline）

#include <memory>
#include <utility>

namespace winpp {
namespace detail {
struct InternalButtonHandle : InternalHandleBase {
    winpp::ui::button m_control;
    explicit InternalButtonHandle(winpp::ui::button&& c) : m_control(std::move(c)) {}
    bool IsAlive() const noexcept override { return m_control.IsValid(); }
};
struct InternalEditHandle : InternalHandleBase {
    winpp::ui::edit m_control;
    explicit InternalEditHandle(winpp::ui::edit&& c) : m_control(std::move(c)) {}
    bool IsAlive() const noexcept override { return m_control.IsValid(); }
};
struct InternalListBoxHandle : InternalHandleBase {
    winpp::ui::ListBox m_control;
    explicit InternalListBoxHandle(winpp::ui::ListBox&& c) : m_control(std::move(c)) {}
    bool IsAlive() const noexcept override { return m_control.IsValid(); }
};
}  // namespace detail

namespace ui {

inline control::control(control&& other) noexcept : m_hWnd(other.m_hWnd) {
    other.m_hWnd = nullptr;
}

inline control& control::operator=(control&& other) noexcept {
    if (this != &other) {
        destroy();
        m_hWnd = other.m_hWnd;
        other.m_hWnd = nullptr;
    }
    return *this;
}

inline control::~control() {
    destroy();
}

inline void control::destroy() noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) {
        ::DestroyWindow(m_hWnd);
    }
    m_hWnd = nullptr;
}

inline bool control::IsValid() const noexcept {
    return m_hWnd != nullptr && ::IsWindow(m_hWnd) != 0;
}

inline void control::SetText(StringView text) {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return;
    const winpp::WideString w(text);
    ::SetWindowTextW(m_hWnd, w.c_str());
}

inline String control::GetText() const {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return String();
    const int len = ::GetWindowTextLengthW(m_hWnd);
    if (len <= 0) return String();

    std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
    const int got = ::GetWindowTextW(m_hWnd, &buf[0], len + 1);
    if (got <= 0) return String();
    buf.resize(static_cast<std::size_t>(got));
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

inline void control::SetEnabled(bool on) {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::EnableWindow(m_hWnd, on ? TRUE : FALSE);
}

inline void control::show(int cmd) {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::ShowWindow(m_hWnd, cmd);
}

inline void control::hide() noexcept {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) ::ShowWindow(m_hWnd, SW_HIDE);
}

inline result<handle> button::create(const handle& parent, StringView text, int id,
                                     int x, int y, int w, int h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> pw =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(parent, winpp::HandleKind::window);
    if (!pw) return winpp::error(6u, "button::create");
    const HWND parentHwnd = pw->m_window.GetNative();

    const winpp::WideString wtext(text);
    const HWND hwnd = ::CreateWindowExW(
        0, L"BUTTON", wtext.c_str(),
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x, y, w, h, parentHwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        ::GetModuleHandleW(nullptr), nullptr);
    if (hwnd == nullptr) return winpp::CaptureLastError("CreateWindowExW(button)");

    button b;
    b.m_hWnd = hwnd;
    return winpp::detail::makeHandle<winpp::detail::InternalButtonHandle>(
        winpp::HandleKind::button, std::move(b));
}

inline result<handle> edit::create(const handle& parent, StringView text, int id,
                                 int x, int y, int w, int h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> pw =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(parent, winpp::HandleKind::window);
    if (!pw) return winpp::error(6u, "edit::create");
    const HWND parentHwnd = pw->m_window.GetNative();

    const winpp::WideString wtext(text);
    const HWND hwnd = ::CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", wtext.c_str(),
        WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
        x, y, w, h, parentHwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        ::GetModuleHandleW(nullptr), nullptr);
    if (hwnd == nullptr) return winpp::CaptureLastError("CreateWindowExW(edit)");

    edit e;
    e.m_hWnd = hwnd;
    return winpp::detail::makeHandle<winpp::detail::InternalEditHandle>(
        winpp::HandleKind::edit, std::move(e));
}

inline result<handle> ListBox::create(const handle& parent, int id, int x, int y, int w, int h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> pw =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(parent, winpp::HandleKind::window);
    if (!pw) return winpp::error(6u, "ListBox::create");
    const HWND parentHwnd = pw->m_window.GetNative();

    const HWND hwnd = ::CreateWindowExW(
        WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
        x, y, w, h, parentHwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        ::GetModuleHandleW(nullptr), nullptr);
    if (hwnd == nullptr) return winpp::CaptureLastError("CreateWindowExW(ListBox)");

    ListBox lb;
    lb.m_hWnd = hwnd;
    return winpp::detail::makeHandle<winpp::detail::InternalListBoxHandle>(
        winpp::HandleKind::list_box, std::move(lb));
}

inline void ListBox::AddItem(StringView text) {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return;
    const winpp::WideString w(text);
    ::SendMessageW(m_hWnd, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(w.c_str()));
}

inline int ListBox::GetCount() const {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return 0;
    return static_cast<int>(::SendMessageW(m_hWnd, LB_GETCOUNT, 0, 0));
}

inline String ListBox::GetItem(int index) const {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return String();
    const LRESULT len = ::SendMessageW(m_hWnd, LB_GETTEXTLEN,
                                       static_cast<WPARAM>(index), 0);
    if (len <= 0) return String();

    std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
    ::SendMessageW(m_hWnd, LB_GETTEXT, static_cast<WPARAM>(index),
                   reinterpret_cast<LPARAM>(&buf[0]));
    buf.resize(static_cast<std::size_t>(len));
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

inline int ListBox::GetSelection() const {
    if (m_hWnd == nullptr || !::IsWindow(m_hWnd)) return -1;
    return static_cast<int>(::SendMessageW(m_hWnd, LB_GETCURSEL, 0, 0));
}

inline void ListBox::SetSelection(int index) {
    if (m_hWnd != nullptr && ::IsWindow(m_hWnd)) {
        ::SendMessageW(m_hWnd, LB_SETCURSEL, static_cast<WPARAM>(index), 0);
    }
}

}  // namespace ui
}  // namespace winpp

// ============================================================
// 来源: include/winpp/ui/dialog.hpp
// ============================================================
// WinAPI++ 简单对话框


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

namespace winpp {
namespace ui {

// 消息框。返回值语义与 MessageBoxW 一致（IDOK / IDCANCEL / IDYES 等）。
inline int ShowMessageBox(HWND owner, StringView GetText, StringView caption,
                       unsigned int type = MB_OK | MB_ICONINFORMATION) {
    const winpp::WideString wtext(GetText);
    const winpp::WideString wcaption(caption);
    return static_cast<int>(::MessageBoxW(owner, wtext.c_str(), wcaption.c_str(), type));
}

}  // namespace ui
}  // namespace winpp

// ============================================================
// 来源: include/winpp/ui/tray.hpp
// ============================================================
// WinAPI++ 托盘图标


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

namespace winpp {
namespace ui {

class TrayIcon {
public:
    TrayIcon() noexcept;
    ~TrayIcon();

    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    // 创建托盘图标句柄（HandleKind::tray_icon）。owner 为窗口 Handle。
    WINPP_NODISCARD static result<handle> create(const handle& owner, unsigned int id,
                                                 StringView tooltip, HICON icon = nullptr);

    // 添加托盘图标。owner 接收 uCallbackMessage（WM_APP + 1）。（内部实现）
    result<void> add(HWND owner, unsigned int id, StringView tooltip, HICON icon = nullptr);

    void remove();
    void SetTooltip(StringView tooltip);

    bool IsAdded() const noexcept { return m_bAdded; }

private:
    NOTIFYICONDATAW m_nid;
    bool            m_bAdded;
};

// ---- 托盘图标句柄操作（自由函数；第一参数为 HandleKind::tray_icon 的 handle）----
WINPP_NODISCARD result<void> RemoveTrayIcon(const handle& h);
WINPP_NODISCARD result<void> SetTrayTooltip(const handle& h, StringView tooltip);
WINPP_NODISCARD bool IsTrayIconAdded(const handle& h) noexcept;

}  // namespace ui
}  // namespace winpp


// ============================================================
// 来源: include/winpp/detail/tray.inl
// ============================================================
// 唯一实现源：托盘图标（全部 inline）

#include <memory>

namespace winpp {
namespace detail {
struct InternalTrayIconHandle : InternalHandleBase {
    winpp::ui::TrayIcon m_tray;
};
}  // namespace detail

namespace ui {

inline TrayIcon::TrayIcon() noexcept : m_bAdded(false) {
    ::ZeroMemory(&m_nid, sizeof(m_nid));
    m_nid.cbSize = sizeof(m_nid);
}

inline TrayIcon::~TrayIcon() {
    remove();
}

inline result<handle> TrayIcon::create(const handle& owner, unsigned int id,
                                        StringView tooltip, HICON icon) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> pw =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(owner, winpp::HandleKind::window);
    if (!pw) return winpp::error(6u, "TrayIcon::create");
    const HWND ownerHwnd = pw->m_window.GetNative();

    winpp::detail::InternalTrayIconHandle* raw = new winpp::detail::InternalTrayIconHandle();
    result<void> r = raw->m_tray.add(ownerHwnd, id, tooltip, icon);
    if (!r) {
        delete raw;
        return r.error();
    }
    return winpp::detail::makeHandleOwned<winpp::detail::InternalTrayIconHandle>(
        winpp::HandleKind::tray_icon, raw);
}

inline result<void> TrayIcon::add(HWND owner, unsigned int id, StringView tooltip, HICON icon) {
    if (m_bAdded) remove();

    ::ZeroMemory(&m_nid, sizeof(m_nid));
    m_nid.cbSize = sizeof(m_nid);
    m_nid.hWnd = owner;
    m_nid.uID = id;
    m_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    m_nid.uCallbackMessage = WM_APP + 1;
    m_nid.hIcon = (icon != nullptr) ? icon : ::LoadIconW(nullptr, MAKEINTRESOURCEW(32512));  // IDI_APPLICATION

    const winpp::WideString wtip(tooltip);
    ::lstrcpynW(m_nid.szTip, wtip.c_str(), 128);

    if (!::Shell_NotifyIconW(NIM_ADD, &m_nid)) {
        return winpp::CaptureLastError("Shell_NotifyIconW(NIM_ADD)");
    }
    m_bAdded = true;
    return result<void>();
}

inline void TrayIcon::remove() {
    if (!m_bAdded) return;
    ::Shell_NotifyIconW(NIM_DELETE, &m_nid);
    m_bAdded = false;
}

inline void TrayIcon::SetTooltip(StringView tooltip) {
    if (!m_bAdded) return;
    const winpp::WideString wtip(tooltip);
    ::lstrcpynW(m_nid.szTip, wtip.c_str(), 128);
    m_nid.uFlags = NIF_TIP;
    ::Shell_NotifyIconW(NIM_MODIFY, &m_nid);
}

inline result<void> RemoveTrayIcon(const handle& h) {
    std::shared_ptr<winpp::detail::InternalTrayIconHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTrayIconHandle>(h, winpp::HandleKind::tray_icon);
    if (!p) return winpp::error(6u, "ui::RemoveTrayIcon");
    p->m_tray.remove();
    return result<void>();
}

inline result<void> SetTrayTooltip(const handle& h, StringView tooltip) {
    std::shared_ptr<winpp::detail::InternalTrayIconHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTrayIconHandle>(h, winpp::HandleKind::tray_icon);
    if (!p) return winpp::error(6u, "ui::SetTrayTooltip");
    p->m_tray.SetTooltip(tooltip);
    return result<void>();
}

inline bool IsTrayIconAdded(const handle& h) noexcept {
    std::shared_ptr<winpp::detail::InternalTrayIconHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalTrayIconHandle>(h, winpp::HandleKind::tray_icon);
    return p && p->m_tray.IsAdded();
}

}  // namespace ui
}  // namespace winpp

// ============================================================
// 来源: include/winpp/ui/clipboard.hpp
// ============================================================
// WinAPI++ 剪贴板


#include <string>

namespace winpp {
namespace ui {

WINPP_NODISCARD WINPP_API result<String> GetClipboardText();
WINPP_NODISCARD WINPP_API result<void> SetClipboardText(StringView GetText);

}  // namespace ui
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)

// ============================================================
// 来源: include/winpp/detail/clipboard.inl
// ============================================================
// 唯一实现源：剪贴板

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstring>
#include <string>

namespace winpp {
namespace ui {

WINPP_INLINE result<String> GetClipboardText() {
    if (!::OpenClipboard(nullptr)) return winpp::CaptureLastError("OpenClipboard");

    HANDLE h = ::GetClipboardData(CF_UNICODETEXT);
    if (h == nullptr) {
        ::CloseClipboard();
        return winpp::MakeError(winpp::WinPPErrorCode::noText, "ui::GetClipboardText");
    }

    const wchar_t* p = static_cast<const wchar_t*>(::GlobalLock(h));
    if (p == nullptr) {
        ::CloseClipboard();
        return winpp::CaptureLastError("GlobalLock");
    }

    const String result = winpp::ToUtf8(winpp::WStringView(p));
    ::GlobalUnlock(h);
    ::CloseClipboard();
    return result;
}

WINPP_INLINE result<void> SetClipboardText(StringView GetText) {
    const winpp::WideString w(GetText);
    const std::size_t bytes = (w.str().size() + 1) * sizeof(wchar_t);

    if (!::OpenClipboard(nullptr)) return winpp::CaptureLastError("OpenClipboard");
    ::EmptyClipboard();

    HGLOBAL h = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (h == nullptr) {
        ::CloseClipboard();
        return winpp::CaptureLastError("GlobalAlloc");
    }

    void* p = ::GlobalLock(h);
    if (p == nullptr) {
        ::GlobalFree(h);
        ::CloseClipboard();
        return winpp::CaptureLastError("GlobalLock");
    }
    std::memcpy(p, w.c_str(), bytes);
    ::GlobalUnlock(h);

    if (::SetClipboardData(CF_UNICODETEXT, h) == nullptr) {
        ::GlobalFree(h);
        ::CloseClipboard();
        return winpp::CaptureLastError("SetClipboardData");
    }

    // SetClipboardData 成功后，内存归系统所有，不要 GlobalFree。
    ::CloseClipboard();
    return result<void>();
}

}  // namespace ui
}  // namespace winpp
#endif

// ============================================================
// 来源: include/winpp/ui/ops.hpp
// ============================================================
// WinAPI++ 界面层 Handle 操作（窗口 / 控件 / DPI）
//
// 所有函数都通过第一个 handle 参数定位内部表项并核对 Handle.kind。


namespace winpp {
namespace ui {

// ---- 窗口 Handle（HandleKind::window）；show/hide/GetNative 也接受控件 ----
WINPP_NODISCARD result<void> show(const handle& h, int cmd = SW_SHOW);
WINPP_NODISCARD result<void> hide(const handle& h);
WINPP_NODISCARD result<void> close(const handle& h);
WINPP_NODISCARD result<void> SetTitle(const handle& h, StringView title);
WINPP_NODISCARD result<void> on(const handle& h, UINT msg, handler fn);
WINPP_NODISCARD result<void> off(const handle& h, UINT msg);
WINPP_NODISCARD result<int> run(const handle& h);
WINPP_NODISCARD result<HWND> GetNative(const handle& h);

// ---- 控件 Handle（HandleKind::button / edit / list_box）----
WINPP_NODISCARD result<void> SetText(const handle& h, StringView text);
WINPP_NODISCARD result<String> GetText(const handle& h);
WINPP_NODISCARD result<void> SetEnabled(const handle& h, bool on);

// ---- ListBox Handle（HandleKind::list_box）----
WINPP_NODISCARD result<void> AddItem(const handle& h, StringView text);
WINPP_NODISCARD result<int> GetCount(const handle& h);
WINPP_NODISCARD result<String> GetItem(const handle& h, int index);
WINPP_NODISCARD result<int> GetSelection(const handle& h);
WINPP_NODISCARD result<void> SetSelection(const handle& h, int index);

// ---- DPI（窗口 Handle 重载）----
WINPP_NODISCARD result<unsigned int> GetWindowDpi(const handle& h);

}  // namespace ui
}  // namespace winpp


// ============================================================
// 来源: include/winpp/detail/ui_ops.inl
// ============================================================
// 唯一实现源：界面层 Handle 操作（全部 inline）

#include <memory>
#include <utility>

namespace winpp {
namespace detail {

inline std::shared_ptr<winpp::ui::control> lockControl(const winpp::handle& h) {
    if (h.kind == winpp::HandleKind::button) {
        std::shared_ptr<InternalButtonHandle> p = resolveHandle<InternalButtonHandle>(h, h.kind);
        if (p) return std::shared_ptr<winpp::ui::control>(p, &p->m_control);
    } else if (h.kind == winpp::HandleKind::edit) {
        std::shared_ptr<InternalEditHandle> p = resolveHandle<InternalEditHandle>(h, h.kind);
        if (p) return std::shared_ptr<winpp::ui::control>(p, &p->m_control);
    } else if (h.kind == winpp::HandleKind::list_box) {
        std::shared_ptr<InternalListBoxHandle> p = resolveHandle<InternalListBoxHandle>(h, h.kind);
        if (p) return std::shared_ptr<winpp::ui::control>(p, &p->m_control);
    }
    return std::shared_ptr<winpp::ui::control>();
}

}  // namespace detail

namespace ui {

inline result<void> show(const handle& h, int cmd) {
    if (h.kind == winpp::HandleKind::window) {
        std::shared_ptr<winpp::detail::InternalWindowHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
        if (!p) return winpp::error(6u, "ui::show");
        p->m_window.show(cmd);
        return result<void>();
    }
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::show");
    c->show(cmd);
    return result<void>();
}

inline result<void> hide(const handle& h) {
    if (h.kind == winpp::HandleKind::window) {
        std::shared_ptr<winpp::detail::InternalWindowHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
        if (!p) return winpp::error(6u, "ui::hide");
        p->m_window.hide();
        return result<void>();
    }
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::hide");
    c->hide();
    return result<void>();
}

inline result<void> close(const handle& h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::close");
    p->m_window.close();
    return result<void>();
}

inline result<void> SetTitle(const handle& h, StringView title) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::SetTitle");
    p->m_window.SetTitle(title);
    return result<void>();
}

inline result<void> on(const handle& h, UINT msg, handler fn) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::on");
    p->m_window.on(msg, std::move(fn));
    return result<void>();
}

inline result<void> off(const handle& h, UINT msg) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::off");
    p->m_window.off(msg);
    return result<void>();
}

inline result<int> run(const handle& h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::run");
    return p->m_window.run();
}

inline result<HWND> GetNative(const handle& h) {
    if (h.kind == winpp::HandleKind::window) {
        std::shared_ptr<winpp::detail::InternalWindowHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
        if (!p) return winpp::error(6u, "ui::GetNative");
        return p->m_window.GetNative();
    }
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::GetNative");
    return c->GetNative();
}

inline result<void> SetText(const handle& h, StringView text) {
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::SetText");
    c->SetText(text);
    return result<void>();
}

inline result<String> GetText(const handle& h) {
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::GetText");
    return c->GetText();
}

inline result<void> SetEnabled(const handle& h, bool on) {
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::SetEnabled");
    c->SetEnabled(on);
    return result<void>();
}

inline result<void> AddItem(const handle& h, StringView text) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::AddItem");
    p->m_control.AddItem(text);
    return result<void>();
}

inline result<int> GetCount(const handle& h) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::GetCount");
    return p->m_control.GetCount();
}

inline result<String> GetItem(const handle& h, int index) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::GetItem");
    return p->m_control.GetItem(index);
}

inline result<int> GetSelection(const handle& h) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::GetSelection");
    return p->m_control.GetSelection();
}

inline result<void> SetSelection(const handle& h, int index) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::SetSelection");
    p->m_control.SetSelection(index);
    return result<void>();
}

inline result<unsigned int> GetWindowDpi(const handle& h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::GetWindowDpi");
    return winpp::ui::GetWindowDpi(p->m_window.GetNative());
}

}  // namespace ui
}  // namespace winpp


// ============================================================
// 来源: include/winpp/gdi/dc.hpp
// ============================================================
// WinAPI++ GDI 设备上下文
//
// 设计要点：
//   - 窗口 DC 与内存 DC 统一由 DeviceContext 管理，析构时按来源释放。
//   - 对外工厂返回统一 Handle（HandleKind::device_context / back_buffer）。
//   - 绘制操作由 gdi 命名空间自由函数接收 Handle。


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

namespace winpp {
namespace gdi {

// 内部 DC 实现类；对外请使用 Handle 与 gdi 命名空间自由函数。
class DeviceContext {
public:
    DeviceContext() noexcept : m_hDc(nullptr), m_hOwner(nullptr), m_bOwns(false) {}
    explicit DeviceContext(HDC h) noexcept : m_hDc(h), m_hOwner(nullptr), m_bOwns(false) {}

    DeviceContext(DeviceContext&& other) noexcept;
    DeviceContext& operator=(DeviceContext&& other) noexcept;
    DeviceContext(const DeviceContext&) = delete;
    DeviceContext& operator=(const DeviceContext&) = delete;
    ~DeviceContext();

    bool IsValid() const noexcept { return m_hDc != nullptr; }
    HDC  GetNative() const noexcept { return m_hDc; }

    // 借用外部 DC（如 BeginPaint 拿到的），析构不释放。返回统一句柄。
    WINPP_NODISCARD static result<handle> borrow(HDC h);

    // 窗口 DC（GetDC / ReleaseDC）；hwnd 传 nullptr 表示屏幕 DC。返回统一句柄。
    WINPP_NODISCARD static result<handle> FromWindow(HWND hwnd);

    // 内存 DC（CreateCompatibleDC / DeleteDC）。返回统一句柄。
    WINPP_NODISCARD static result<handle> CreateCompatible(HDC src);

    void release() noexcept;

    // ---- 内部绘制成员（对外统一走 gdi 自由函数）----
    // 返回 Win32 调用是否成功；失败时返回带 GetLastError() 的错误。
    result<void> FillRect(const RECT& rc, HBRUSH brush);
    result<void> TextOut(int x, int y, StringView text);
    result<void> TextRect(const RECT& rc, StringView text, unsigned format = DT_LEFT);
    result<void> SetTextColor(COLORREF color);
    result<void> SetBkMode(int mode);
    result<void> SetBkColor(COLORREF color);
    result<void> DrawRectangle(const RECT& rc);
    result<void> DrawLine(int x1, int y1, int x2, int y2);
    result<void> DrawEllipse(const RECT& rc);

private:
    HDC  m_hDc;
    HWND m_hOwner;
    bool m_bOwns;
};

// 双缓冲：先画到内存位图，再一次性贴回目标 DC
class BackBuffer {
public:
    BackBuffer() noexcept;
    BackBuffer(BackBuffer&& other) noexcept;
    BackBuffer& operator=(BackBuffer&& other) noexcept;
    BackBuffer(const BackBuffer&) = delete;
    BackBuffer& operator=(const BackBuffer&) = delete;
    ~BackBuffer();

    // 返回统一句柄（HandleKind::back_buffer）。
    // raw HDC 版不延长目标 DC 生命周期；Handle 版会把目标 DC 的 handle 保存在
    // BackBuffer 内部，直到 BackBuffer 释放才释放该引用。
    WINPP_NODISCARD static result<handle> create(HDC target, int width, int height);
    WINPP_NODISCARD static result<handle> create(const handle& targetDc, int width, int height);

    bool IsValid() const noexcept { return m_hMemDc != nullptr; }
    HDC  GetNative() const noexcept { return m_hMemDc; }

    WINPP_NODISCARD result<void> flush(int x = 0, int y = 0);

private:
    void destroy() noexcept;

    HDC     m_hMemDc;
    HBITMAP m_hBitmap;
    HGDIOBJ m_hOldBitmap;
    HDC     m_hTarget;
    int     m_nWidth;
    int     m_nHeight;
    winpp::handle m_targetDc;   // 可选：延长目标 DC 生命周期（Handle 重载）
};

// ---- GDI 句柄操作（第一参数为 HandleKind::device_context 的 handle）----
WINPP_NODISCARD result<void> FillRect(const handle& dc, const RECT& rc, const handle& brush);
WINPP_NODISCARD result<void> TextOut(const handle& dc, int x, int y, StringView text);
WINPP_NODISCARD result<void> TextRect(const handle& dc, const RECT& rc, StringView text,
                                      unsigned format = DT_LEFT);
WINPP_NODISCARD result<void> SetTextColor(const handle& dc, COLORREF color);
WINPP_NODISCARD result<void> SetBkMode(const handle& dc, int mode);
WINPP_NODISCARD result<void> SetBkColor(const handle& dc, COLORREF color);
WINPP_NODISCARD result<void> DrawRectangle(const handle& dc, const RECT& rc);
WINPP_NODISCARD result<void> DrawLine(const handle& dc, int x1, int y1, int x2, int y2);
WINPP_NODISCARD result<void> DrawEllipse(const handle& dc, const RECT& rc);

// 双缓冲句柄操作（HandleKind::back_buffer）
WINPP_NODISCARD result<void> flush(const handle& backBuffer, int x = 0, int y = 0);

// 取 DC 原生句柄（device_context 或 back_buffer 均可）
WINPP_NODISCARD result<HDC> GetDc(const handle& h);

}  // namespace gdi
}  // namespace winpp


// ============================================================
// 来源: include/winpp/detail/gdi.inl
// ============================================================
// 唯一实现源：GDI（全部 inline，三形态共用）

// ============================================================
// 来源: include/winpp/gdi/objects.hpp
// ============================================================
// WinAPI++ GDI 对象（画笔 / 画刷 / 字体）


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

namespace winpp {
namespace gdi {

typedef winpp::PenHandle   pen;
typedef winpp::BrushHandle brush;
typedef winpp::FontHandle  font;

// 工厂返回统一句柄：HandleKind::pen / brush / font。
WINPP_NODISCARD result<handle> MakePen(COLORREF color, int width = 1, int style = PS_SOLID);
WINPP_NODISCARD result<handle> MakeSolidBrush(COLORREF color);
WINPP_NODISCARD result<handle> MakeFont(StringView face, int height,
                                         int weight = FW_NORMAL);

// 取 GDI 对象原生句柄（pen / brush / font）
WINPP_NODISCARD result<HGDIOBJ> GetObject(const handle& h);

// 把 GDI 对象选进 DC，析构时自动恢复原对象。参数均为 Handle。
// 内部保存 DC 与 GDI 对象的 handle 副本，保证 selector 存活期间两者不会被释放。
class ObjectSelector {
public:
    ObjectSelector(const handle& dc, const handle& obj) noexcept;
    ~ObjectSelector();

    ObjectSelector(const ObjectSelector&) = delete;
    ObjectSelector& operator=(const ObjectSelector&) = delete;

    HGDIOBJ GetOld() const noexcept { return m_old; }

private:
    winpp::handle m_dc;    // 保活 DC
    winpp::handle m_obj;   // 保活被选中的 GDI 对象
    HDC     m_hdc;
    HGDIOBJ m_old;
};

}  // namespace gdi
}  // namespace winpp

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <memory>
#include <utility>

namespace winpp {
namespace detail {

struct InternalDcHandle : InternalHandleBase {
    winpp::gdi::DeviceContext m_ctx;
    explicit InternalDcHandle(winpp::gdi::DeviceContext&& d) : m_ctx(std::move(d)) {}
};
struct InternalBackBufferHandle : InternalHandleBase {
    winpp::gdi::BackBuffer m_bb;
    explicit InternalBackBufferHandle(winpp::gdi::BackBuffer&& b) : m_bb(std::move(b)) {}
};
struct InternalPenHandle : InternalHandleBase {
    winpp::gdi::pen m_pen;
    explicit InternalPenHandle(winpp::gdi::pen&& p) : m_pen(std::move(p)) {}
};
struct InternalBrushHandle : InternalHandleBase {
    winpp::gdi::brush m_brush;
    explicit InternalBrushHandle(winpp::gdi::brush&& b) : m_brush(std::move(b)) {}
};
struct InternalFontHandle : InternalHandleBase {
    winpp::gdi::font m_font;
    explicit InternalFontHandle(winpp::gdi::font&& f) : m_font(std::move(f)) {}
};

}  // namespace detail

namespace gdi {

// ---------------------------------------------------------------
// DeviceContext
// ---------------------------------------------------------------
inline DeviceContext::DeviceContext(DeviceContext&& other) noexcept
    : m_hDc(other.m_hDc), m_hOwner(other.m_hOwner), m_bOwns(other.m_bOwns) {
    other.m_hDc = nullptr;
    other.m_hOwner = nullptr;
    other.m_bOwns = false;
}

inline DeviceContext& DeviceContext::operator=(DeviceContext&& other) noexcept {
    if (this != &other) {
        release();
        m_hDc = other.m_hDc;
        m_hOwner = other.m_hOwner;
        m_bOwns = other.m_bOwns;
        other.m_hDc = nullptr;
        other.m_hOwner = nullptr;
        other.m_bOwns = false;
    }
    return *this;
}

inline DeviceContext::~DeviceContext() {
    release();
}

inline void DeviceContext::release() noexcept {
    if (m_hDc == nullptr) return;
    if (m_bOwns) {
        if (m_hOwner != nullptr) {
            ::ReleaseDC(m_hOwner, m_hDc);
        } else {
            ::DeleteDC(m_hDc);
        }
    }
    m_hDc = nullptr;
    m_hOwner = nullptr;
    m_bOwns = false;
}

inline result<handle> DeviceContext::borrow(HDC h) {
    if (h == nullptr) return winpp::error(87u, "DeviceContext::borrow");
    DeviceContext d;
    d.m_hDc = h;
    d.m_bOwns = false;
    return winpp::detail::makeHandle<winpp::detail::InternalDcHandle>(
        winpp::HandleKind::device_context, std::move(d));
}

inline result<handle> DeviceContext::FromWindow(HWND hwnd) {
    const HDC h = ::GetDC(hwnd);
    if (h == nullptr) return winpp::CaptureLastError("GetDC");

    DeviceContext d;
    d.m_hDc = h;
    d.m_hOwner = hwnd;
    d.m_bOwns = true;
    return winpp::detail::makeHandle<winpp::detail::InternalDcHandle>(
        winpp::HandleKind::device_context, std::move(d));
}

inline result<handle> DeviceContext::CreateCompatible(HDC src) {
    const HDC h = ::CreateCompatibleDC(src);
    if (h == nullptr) return winpp::CaptureLastError("CreateCompatibleDC");

    DeviceContext d;
    d.m_hDc = h;
    d.m_bOwns = true;
    return winpp::detail::makeHandle<winpp::detail::InternalDcHandle>(
        winpp::HandleKind::device_context, std::move(d));
}

inline result<void> DeviceContext::FillRect(const RECT& rc, HBRUSH brush) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::FillRect");
    if (!::FillRect(m_hDc, &rc, brush)) return winpp::CaptureLastError("FillRect");
    return result<void>();
}

inline result<void> DeviceContext::TextOut(int x, int y, StringView text) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::TextOut");
    const winpp::WideString w(text);
    if (!::TextOutW(m_hDc, x, y, w.c_str(), static_cast<int>(w.str().size()))) {
        return winpp::CaptureLastError("TextOutW");
    }
    return result<void>();
}

inline result<void> DeviceContext::TextRect(const RECT& rc, StringView text, unsigned format) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::TextRect");
    const winpp::WideString w(text);
    RECT r = rc;
    const int n = ::DrawTextW(m_hDc, w.c_str(), static_cast<int>(w.str().size()), &r, format);
    if (n == 0 && !text.empty()) return winpp::CaptureLastError("DrawTextW");
    return result<void>();
}

inline result<void> DeviceContext::SetTextColor(COLORREF color) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::SetTextColor");
    if (::SetTextColor(m_hDc, color) == CLR_INVALID) {
        return winpp::CaptureLastError("SetTextColor");
    }
    return result<void>();
}

inline result<void> DeviceContext::SetBkMode(int mode) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::SetBkMode");
    if (::SetBkMode(m_hDc, mode) == 0) return winpp::CaptureLastError("SetBkMode");
    return result<void>();
}

inline result<void> DeviceContext::SetBkColor(COLORREF color) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::SetBkColor");
    if (::SetBkColor(m_hDc, color) == CLR_INVALID) {
        return winpp::CaptureLastError("SetBkColor");
    }
    return result<void>();
}

inline result<void> DeviceContext::DrawRectangle(const RECT& rc) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::DrawRectangle");
    if (!::Rectangle(m_hDc, rc.left, rc.top, rc.right, rc.bottom)) {
        return winpp::CaptureLastError("Rectangle");
    }
    return result<void>();
}

inline result<void> DeviceContext::DrawLine(int x1, int y1, int x2, int y2) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::DrawLine");
    if (!::MoveToEx(m_hDc, x1, y1, nullptr)) return winpp::CaptureLastError("MoveToEx");
    if (!::LineTo(m_hDc, x2, y2)) return winpp::CaptureLastError("LineTo");
    return result<void>();
}

inline result<void> DeviceContext::DrawEllipse(const RECT& rc) {
    if (m_hDc == nullptr) return winpp::error(6u, "DeviceContext::DrawEllipse");
    if (!::Ellipse(m_hDc, rc.left, rc.top, rc.right, rc.bottom)) {
        return winpp::CaptureLastError("Ellipse");
    }
    return result<void>();
}

// ---------------------------------------------------------------
// BackBuffer
// ---------------------------------------------------------------
inline BackBuffer::BackBuffer() noexcept
    : m_hMemDc(nullptr), m_hBitmap(nullptr), m_hOldBitmap(nullptr),
      m_hTarget(nullptr), m_nWidth(0), m_nHeight(0), m_targetDc() {}

inline BackBuffer::BackBuffer(BackBuffer&& other) noexcept
    : m_hMemDc(other.m_hMemDc), m_hBitmap(other.m_hBitmap), m_hOldBitmap(other.m_hOldBitmap),
      m_hTarget(other.m_hTarget), m_nWidth(other.m_nWidth), m_nHeight(other.m_nHeight),
      m_targetDc(std::move(other.m_targetDc)) {
    other.m_hMemDc = nullptr;
    other.m_hBitmap = nullptr;
    other.m_hOldBitmap = nullptr;
    other.m_hTarget = nullptr;
    other.m_nWidth = 0;
    other.m_nHeight = 0;
}

inline BackBuffer& BackBuffer::operator=(BackBuffer&& other) noexcept {
    if (this != &other) {
        destroy();
        m_hMemDc = other.m_hMemDc;
        m_hBitmap = other.m_hBitmap;
        m_hOldBitmap = other.m_hOldBitmap;
        m_hTarget = other.m_hTarget;
        m_nWidth = other.m_nWidth;
        m_nHeight = other.m_nHeight;
        m_targetDc = std::move(other.m_targetDc);
        other.m_hMemDc = nullptr;
        other.m_hBitmap = nullptr;
        other.m_hOldBitmap = nullptr;
        other.m_hTarget = nullptr;
        other.m_nWidth = 0;
        other.m_nHeight = 0;
    }
    return *this;
}

inline BackBuffer::~BackBuffer() {
    destroy();
}

inline void BackBuffer::destroy() noexcept {
    if (m_hMemDc != nullptr) {
        if (m_hOldBitmap != nullptr) ::SelectObject(m_hMemDc, m_hOldBitmap);
        ::DeleteDC(m_hMemDc);
    }
    if (m_hBitmap != nullptr) ::DeleteObject(m_hBitmap);
    m_hMemDc = nullptr;
    m_hBitmap = nullptr;
    m_hOldBitmap = nullptr;
    m_hTarget = nullptr;
    m_nWidth = 0;
    m_nHeight = 0;
    m_targetDc = winpp::handle();
}

inline result<handle> BackBuffer::create(HDC target, int width, int height) {
    if (target == nullptr || width <= 0 || height <= 0) {
        return winpp::error(87u, "BackBuffer::create");  // ERROR_INVALID_PARAMETER
    }

    const HDC mem = ::CreateCompatibleDC(target);
    if (mem == nullptr) return winpp::CaptureLastError("CreateCompatibleDC");

    const HBITMAP bmp = ::CreateCompatibleBitmap(target, width, height);
    if (bmp == nullptr) {
        ::DeleteDC(mem);
        return winpp::CaptureLastError("CreateCompatibleBitmap");
    }

    const HGDIOBJ oldObj = ::SelectObject(mem, bmp);
    if (oldObj == nullptr || oldObj == HGDI_ERROR) {
        const DWORD err = ::GetLastError();
        ::DeleteObject(bmp);
        ::DeleteDC(mem);
        if (err != 0) return winpp::error(static_cast<unsigned long>(err), "SelectObject");
        return winpp::CaptureLastError("SelectObject");
    }

    BackBuffer bb;
    bb.m_hMemDc = mem;
    bb.m_hBitmap = bmp;
    bb.m_hOldBitmap = oldObj;
    bb.m_hTarget = target;
    bb.m_nWidth = width;
    bb.m_nHeight = height;
    return winpp::detail::makeHandle<winpp::detail::InternalBackBufferHandle>(
        winpp::HandleKind::back_buffer, std::move(bb));
}

inline result<handle> BackBuffer::create(const handle& targetDc, int width, int height) {
    std::shared_ptr<winpp::detail::InternalDcHandle> pDc =
        winpp::detail::resolveHandle<winpp::detail::InternalDcHandle>(
            targetDc, winpp::HandleKind::device_context);
    if (!pDc) return winpp::error(6u, "BackBuffer::create");
    const HDC hdc = pDc->m_ctx.GetNative();
    if (hdc == nullptr) return winpp::error(6u, "BackBuffer::create");

    auto bh = create(hdc, width, height);
    if (!bh) return bh;

    std::shared_ptr<winpp::detail::InternalBackBufferHandle> pBb =
        winpp::detail::resolveHandle<winpp::detail::InternalBackBufferHandle>(
            bh.value(), winpp::HandleKind::back_buffer);
    if (pBb) pBb->m_bb.m_targetDc = targetDc;  // 保活目标 DC
    return bh;
}

inline result<void> BackBuffer::flush(int x, int y) {
    if (m_hMemDc == nullptr || m_hTarget == nullptr) {
        return winpp::error(6u, "BackBuffer::flush");
    }
    if (!::BitBlt(m_hTarget, x, y, m_nWidth, m_nHeight, m_hMemDc, 0, 0, SRCCOPY)) {
        return winpp::CaptureLastError("BitBlt");
    }
    return result<void>();
}

// ---------------------------------------------------------------
// GDI 对象工厂
// ---------------------------------------------------------------
inline result<handle> MakePen(COLORREF color, int width, int style) {
    const HPEN h = ::CreatePen(style, width, color);
    if (h == nullptr) return winpp::CaptureLastError("CreatePen");
    return winpp::detail::makeHandle<winpp::detail::InternalPenHandle>(
        winpp::HandleKind::pen, pen(h));
}

inline result<handle> MakeSolidBrush(COLORREF color) {
    const HBRUSH h = ::CreateSolidBrush(color);
    if (h == nullptr) return winpp::CaptureLastError("CreateSolidBrush");
    return winpp::detail::makeHandle<winpp::detail::InternalBrushHandle>(
        winpp::HandleKind::brush, brush(h));
}

inline result<handle> MakeFont(StringView face, int height, int weight) {
    const winpp::WideString wface(face);
    const HFONT h = ::CreateFontW(
        height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, wface.c_str());
    if (h == nullptr) return winpp::CaptureLastError("CreateFontW");
    return winpp::detail::makeHandle<winpp::detail::InternalFontHandle>(
        winpp::HandleKind::font, font(h));
}

inline result<HGDIOBJ> GetObject(const handle& h) {
    if (h.kind == winpp::HandleKind::pen) {
        std::shared_ptr<winpp::detail::InternalPenHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalPenHandle>(h, winpp::HandleKind::pen);
        if (!p) return winpp::error(6u, "gdi::GetObject");
        return reinterpret_cast<HGDIOBJ>(p->m_pen.get());
    }
    if (h.kind == winpp::HandleKind::brush) {
        std::shared_ptr<winpp::detail::InternalBrushHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalBrushHandle>(h, winpp::HandleKind::brush);
        if (!p) return winpp::error(6u, "gdi::GetObject");
        return reinterpret_cast<HGDIOBJ>(p->m_brush.get());
    }
    if (h.kind == winpp::HandleKind::font) {
        std::shared_ptr<winpp::detail::InternalFontHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalFontHandle>(h, winpp::HandleKind::font);
        if (!p) return winpp::error(6u, "gdi::GetObject");
        return reinterpret_cast<HGDIOBJ>(p->m_font.get());
    }
    return winpp::error(6u, "gdi::GetObject");
}

inline result<HDC> GetDc(const handle& h) {
    if (h.kind == winpp::HandleKind::device_context) {
        std::shared_ptr<winpp::detail::InternalDcHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalDcHandle>(h, winpp::HandleKind::device_context);
        if (!p) return winpp::error(6u, "gdi::GetDc");
        return p->m_ctx.GetNative();
    }
    if (h.kind == winpp::HandleKind::back_buffer) {
        std::shared_ptr<winpp::detail::InternalBackBufferHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalBackBufferHandle>(h, winpp::HandleKind::back_buffer);
        if (!p) return winpp::error(6u, "gdi::GetDc");
        return p->m_bb.GetNative();
    }
    return winpp::error(6u, "gdi::GetDc");
}

// ---------------------------------------------------------------
// Handle 绘制操作：把 Win32 返回值检查结果原样返回
// ---------------------------------------------------------------
#define WINPP_GDI_DC_GUARD(name) \
    std::shared_ptr<winpp::detail::InternalDcHandle> pDc = \
        winpp::detail::resolveHandle<winpp::detail::InternalDcHandle>(dc, winpp::HandleKind::device_context); \
    if (!pDc) return winpp::error(6u, name)

inline result<void> FillRect(const handle& dc, const RECT& rc, const handle& brush) {
    WINPP_GDI_DC_GUARD("gdi::FillRect");
    std::shared_ptr<winpp::detail::InternalBrushHandle> pBrush =
        winpp::detail::resolveHandle<winpp::detail::InternalBrushHandle>(brush, winpp::HandleKind::brush);
    if (!pBrush) return winpp::error(6u, "gdi::FillRect");
    return pDc->m_ctx.FillRect(rc, pBrush->m_brush.get());
}

inline result<void> TextOut(const handle& dc, int x, int y, StringView text) {
    WINPP_GDI_DC_GUARD("gdi::TextOut");
    return pDc->m_ctx.TextOut(x, y, text);
}

inline result<void> TextRect(const handle& dc, const RECT& rc, StringView text, unsigned format) {
    WINPP_GDI_DC_GUARD("gdi::TextRect");
    return pDc->m_ctx.TextRect(rc, text, format);
}

inline result<void> SetTextColor(const handle& dc, COLORREF color) {
    WINPP_GDI_DC_GUARD("gdi::SetTextColor");
    return pDc->m_ctx.SetTextColor(color);
}

inline result<void> SetBkMode(const handle& dc, int mode) {
    WINPP_GDI_DC_GUARD("gdi::SetBkMode");
    return pDc->m_ctx.SetBkMode(mode);
}

inline result<void> SetBkColor(const handle& dc, COLORREF color) {
    WINPP_GDI_DC_GUARD("gdi::SetBkColor");
    return pDc->m_ctx.SetBkColor(color);
}

inline result<void> DrawRectangle(const handle& dc, const RECT& rc) {
    WINPP_GDI_DC_GUARD("gdi::DrawRectangle");
    return pDc->m_ctx.DrawRectangle(rc);
}

inline result<void> DrawLine(const handle& dc, int x1, int y1, int x2, int y2) {
    WINPP_GDI_DC_GUARD("gdi::DrawLine");
    return pDc->m_ctx.DrawLine(x1, y1, x2, y2);
}

inline result<void> DrawEllipse(const handle& dc, const RECT& rc) {
    WINPP_GDI_DC_GUARD("gdi::DrawEllipse");
    return pDc->m_ctx.DrawEllipse(rc);
}

inline result<void> flush(const handle& backBuffer, int x, int y) {
    std::shared_ptr<winpp::detail::InternalBackBufferHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalBackBufferHandle>(backBuffer, winpp::HandleKind::back_buffer);
    if (!p) return winpp::error(6u, "gdi::flush");
    return p->m_bb.flush(x, y);
}

// ---------------------------------------------------------------
// ObjectSelector（Handle 版）：保存 dc/obj handle 保活
// ---------------------------------------------------------------
inline ObjectSelector::ObjectSelector(const handle& dc, const handle& obj) noexcept
    : m_dc(dc), m_obj(obj), m_hdc(nullptr), m_old(nullptr) {
    std::shared_ptr<winpp::detail::InternalDcHandle> pDc =
        winpp::detail::resolveHandle<winpp::detail::InternalDcHandle>(dc, winpp::HandleKind::device_context);
    if (!pDc) {
        m_dc = winpp::handle();
        m_obj = winpp::handle();
        return;
    }

    HGDIOBJ raw = nullptr;
    if (obj.kind == winpp::HandleKind::pen) {
        std::shared_ptr<winpp::detail::InternalPenHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalPenHandle>(obj, winpp::HandleKind::pen);
        if (p) raw = reinterpret_cast<HGDIOBJ>(p->m_pen.get());
    } else if (obj.kind == winpp::HandleKind::brush) {
        std::shared_ptr<winpp::detail::InternalBrushHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalBrushHandle>(obj, winpp::HandleKind::brush);
        if (p) raw = reinterpret_cast<HGDIOBJ>(p->m_brush.get());
    } else if (obj.kind == winpp::HandleKind::font) {
        std::shared_ptr<winpp::detail::InternalFontHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalFontHandle>(obj, winpp::HandleKind::font);
        if (p) raw = reinterpret_cast<HGDIOBJ>(p->m_font.get());
    }
    if (raw == nullptr) {
        m_dc = winpp::handle();
        m_obj = winpp::handle();
        return;
    }

    m_hdc = pDc->m_ctx.GetNative();
    if (m_hdc == nullptr) {
        m_dc = winpp::handle();
        m_obj = winpp::handle();
        return;
    }

    const HGDIOBJ old = ::SelectObject(m_hdc, raw);
    if (old == nullptr || old == HGDI_ERROR) {
        m_hdc = nullptr;
        m_dc = winpp::handle();
        m_obj = winpp::handle();
        return;
    }
    m_old = old;
}

inline ObjectSelector::~ObjectSelector() {
    // m_dc / m_obj 的 handle 成员在析构函数体之后才释放，此时 DC 与对象仍存活。
    if (m_hdc != nullptr && m_old != nullptr) ::SelectObject(m_hdc, m_old);
}

#undef WINPP_GDI_DC_GUARD

}  // namespace gdi
}  // namespace winpp


// ============================================================
// 来源: include/winpp/com/com_ptr.hpp
// ============================================================
// WinAPI++ COM 智能指针
//
// 轻量 ComPtr：只做引用计数管理，不追求与 WRL 等价。


#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <unknwn.h>

namespace winpp {
namespace com {

// 初始化 COM（STA）。重复调用是安全的。
inline result<void> initialize() {
    const HRESULT hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        return winpp::error(static_cast<unsigned long>(hr), "CoInitializeEx");
    }
    return result<void>();
}

inline void uninitialize() {
    ::CoUninitialize();
}

template <class T>
class ComPtr {
public:
    ComPtr() noexcept : m_pUnknown(nullptr) {}
    explicit ComPtr(T* p) noexcept : m_pUnknown(p) {}

    ComPtr(ComPtr&& other) noexcept : m_pUnknown(other.m_pUnknown) { other.m_pUnknown = nullptr; }

    ComPtr& operator=(ComPtr&& other) noexcept {
        if (this != &other) {
            reset();
            m_pUnknown = other.m_pUnknown;
            other.m_pUnknown = nullptr;
        }
        return *this;
    }

    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;

    ~ComPtr() { reset(); }

    T*  get() const noexcept { return m_pUnknown; }
    T** put() noexcept { reset(); return &m_pUnknown; }
    T*  operator->() const noexcept { return m_pUnknown; }
    explicit operator bool() const noexcept { return m_pUnknown != nullptr; }

    void reset(T* p = nullptr) noexcept {
        if (m_pUnknown != nullptr) m_pUnknown->Release();
        m_pUnknown = p;
    }

    T* detach() noexcept {
        T* p = m_pUnknown;
        m_pUnknown = nullptr;
        return p;
    }

private:
    T* m_pUnknown;
};

// 按 CLSID + IID 创建对象
template <class T>
WINPP_NODISCARD result<ComPtr<T>> create(REFCLSID clsid, REFIID iid) {
    ComPtr<T> p;
    const HRESULT hr = ::CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER,
                                          iid, reinterpret_cast<void**>(p.put()));
    if (FAILED(hr)) {
        return winpp::error(static_cast<unsigned long>(hr), "CoCreateInstance");
    }
    return p;
}

}  // namespace com
}  // namespace winpp
