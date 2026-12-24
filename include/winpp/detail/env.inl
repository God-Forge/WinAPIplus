// 唯一实现源：环境变量
#include <winpp/sys/env.hpp>
#include <winpp/core/string.hpp>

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
