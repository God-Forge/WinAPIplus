// WinAPI++ 字符串：UTF-8 高性能字符串类 + UTF-8 <-> UTF-16 转换
//
// 约定：
//   - 公共 API 入参统一用 StringView（UTF-8，非拥有视图）；
//   - 公共 API 返回的文本统一用 winpp::String（UTF-8，拥有内存）；
//   - 内部与 Win32 交界处统一转 UTF-16 后调用 W 版 API。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>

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
#  include <winpp/detail/string.inl>
#endif
