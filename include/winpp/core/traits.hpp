// WinAPI++ 句柄 traits 与常用句柄别名
//
// 这里集中 include <windows.h>，其余核心头尽量不碰它。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/core/handle.hpp>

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
