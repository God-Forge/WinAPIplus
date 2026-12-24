// WinAPI++ Windows 服务（Service Control Manager / Service）
//
// 统一 Handle 机制：
//   - OpenServiceManager -> HandleKind::service_manager
//   - ServiceOpen / ServiceCreate -> HandleKind::service
//   - 具体操作由 sys 命名空间自由函数完成（避免与 Win32 宏 StartService 等同名）。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>
#include <winpp/core/traits.hpp>
#include <winpp/core/string.hpp>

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
#  include <winpp/detail/service.inl>
#endif
