// WinAPI++ DLL / 模块加载
//
// 模块句柄使用 HandleKind::module：
//   - ModuleLoad / ModuleLoadEx 返回拥有所有权的模块句柄（最后释放时 FreeLibrary）
//   - ModuleOpen / ModuleMain 返回非拥有句柄（不调用 FreeLibrary）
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
#  include <winpp/detail/module.inl>
#endif
