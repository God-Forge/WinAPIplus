// WinAPI++ 安全令牌（Access Token）API
//
// 令牌句柄使用 HandleKind::token，内部 InternalTokenHandle 拥有 HANDLE，
// 最后一个 handle 副本释放时 CloseHandle。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>
#include <winpp/core/string.hpp>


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
#  include <winpp/detail/token.inl>
#endif
