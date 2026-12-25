// WinAPI++ 错误类型
//
// 设计要点（见 Plan0 §6.1）：
//   - message() 延迟格式化：正常路径零开销，只有真要打印时才调 FormatMessageW。
//   - 非 Win32 来源的错误使用自有 WinPPErrorCode + std::error_code（WinPPErrorCategory），
//     不用 code=0 伪装失败；error::message() 统一产出 UTF-8。
//   - error.context 拥有自己的内存，允许传入临时 StringView / std::string。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/string.hpp>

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
#  include <winpp/detail/error.inl>
#endif
