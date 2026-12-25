// 唯一实现源：error 相关
// header-only 模式由 error.hpp 尾部 include；库模式由 src/error.cpp include。
#include <winpp/core/error.hpp>
#include <winpp/core/string.hpp>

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
