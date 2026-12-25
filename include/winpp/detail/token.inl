// 唯一实现源：安全令牌 API
#include <winpp/sys/token.hpp>
#include <winpp/sys/process.hpp>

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
