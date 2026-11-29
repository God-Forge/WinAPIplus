// WinAPI++ 字符串转换
//
// 规则（见 Plan0 §6.4）：公开 API 入参一律 StringView（UTF-8），
// 返回值一律 std::string（UTF-8）。内部与 Win32 交界处统一转 UTF-16。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>

#include <string>

namespace winpp {

WINPP_NODISCARD WINPP_API std::string  ToUtf8(WStringView w);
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
