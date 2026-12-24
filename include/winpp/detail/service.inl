// 唯一实现源：Windows 服务（SCM / Service）
#include <winpp/sys/service.hpp>
#include <winpp/core/string.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <winsvc.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace winpp {
namespace detail {

struct InternalServiceManagerHandle : InternalHandleBase {
    winpp::ServiceHandle m_handle;
    explicit InternalServiceManagerHandle(SC_HANDLE h) : m_handle(h) {}
};

struct InternalServiceHandle : InternalHandleBase {
    winpp::ServiceHandle m_handle;
    explicit InternalServiceHandle(SC_HANDLE h) : m_handle(h) {}
};

}  // namespace detail

namespace sys {

namespace detail {

inline std::string serviceWideToUtf8(const wchar_t* p) {
    if (p == nullptr) return std::string();
    const std::wstring w(p);
    return winpp::ToUtf8(winpp::WStringView(w.data(), w.size()));
}

inline ServiceStatus serviceStatusFromWin32(const SERVICE_STATUS& st) {
    ServiceStatus s;
    s.state = static_cast<ServiceState>(st.dwCurrentState);
    s.service_type = st.dwServiceType;
    s.controls_accepted = st.dwControlsAccepted;
    s.win32_exit_code = st.dwWin32ExitCode;
    s.service_specific_exit_code = st.dwServiceSpecificExitCode;
    s.checkpoint = st.dwCheckPoint;
    s.wait_hint = st.dwWaitHint;
    s.process_id = 0;
    return s;
}

inline ServiceStatus serviceStatusFromProcess(const SERVICE_STATUS_PROCESS& st) {
    ServiceStatus s;
    s.state = static_cast<ServiceState>(st.dwCurrentState);
    s.service_type = st.dwServiceType;
    s.controls_accepted = st.dwControlsAccepted;
    s.win32_exit_code = st.dwWin32ExitCode;
    s.service_specific_exit_code = st.dwServiceSpecificExitCode;
    s.checkpoint = st.dwCheckPoint;
    s.wait_hint = st.dwWaitHint;
    s.process_id = st.dwProcessId;
    return s;
}

inline std::shared_ptr<winpp::detail::InternalServiceHandle> serviceHandle(
    const handle& h, const char* context) {
    (void)context;
    return winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
        h, winpp::HandleKind::service);
}

}  // namespace detail

WINPP_INLINE result<handle> OpenServiceManager(unsigned long access) {
    SC_HANDLE h = ::OpenSCManagerW(nullptr, nullptr, static_cast<DWORD>(access));
    if (h == nullptr) return winpp::CaptureLastError("OpenSCManagerW");
    return winpp::detail::makeHandle<winpp::detail::InternalServiceManagerHandle>(
        winpp::HandleKind::service_manager, h);
}

WINPP_INLINE result<handle> ServiceOpen(const handle& manager, StringView name,
                                        unsigned long access) {
    std::shared_ptr<winpp::detail::InternalServiceManagerHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceManagerHandle>(
            manager, winpp::HandleKind::service_manager);
    if (!p) return winpp::error(6u, "sys::ServiceOpen");
    const winpp::WideString wname(name);
    SC_HANDLE h = ::OpenServiceW(p->m_handle.get(), wname.c_str(), static_cast<DWORD>(access));
    if (h == nullptr) return winpp::CaptureLastError("OpenServiceW");
    return winpp::detail::makeHandle<winpp::detail::InternalServiceHandle>(
        winpp::HandleKind::service, h);
}

WINPP_INLINE result<handle> ServiceCreate(const handle& manager,
                                          const ServiceCreateOptions& options) {
    std::shared_ptr<winpp::detail::InternalServiceManagerHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceManagerHandle>(
            manager, winpp::HandleKind::service_manager);
    if (!p) return winpp::error(6u, "sys::ServiceCreate");
    if (options.service_name.empty() || options.binary_path.empty()) {
        return winpp::error(87u, "sys::ServiceCreate");  // ERROR_INVALID_PARAMETER
    }

    const winpp::WideString wname(options.service_name);
    const winpp::WideString wdisplay(options.display_name);
    const winpp::WideString wbinary(options.binary_path);
    const winpp::WideString waccount(options.account);
    const winpp::WideString wpassword(options.password);

    const wchar_t* pDisplay = options.display_name.empty() ? nullptr : wdisplay.c_str();
    const wchar_t* pAccount = options.account.empty() ? nullptr : waccount.c_str();
    const wchar_t* pPassword = options.password.empty() ? nullptr : wpassword.c_str();

    SC_HANDLE h = ::CreateServiceW(
        p->m_handle.get(), wname.c_str(), pDisplay,
        static_cast<DWORD>(options.desired_access),
        static_cast<DWORD>(options.service_type),
        static_cast<DWORD>(options.start_type),
        static_cast<DWORD>(options.error_control),
        wbinary.c_str(), nullptr, nullptr, nullptr, pAccount, pPassword);
    if (h == nullptr) return winpp::CaptureLastError("CreateServiceW");
    return winpp::detail::makeHandle<winpp::detail::InternalServiceHandle>(
        winpp::HandleKind::service, h);
}

WINPP_INLINE result<void> ServiceDelete(const handle& service) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceDelete");
    if (!::DeleteService(p->m_handle.get())) {
        return winpp::CaptureLastError("DeleteServiceW");
    }
    return result<void>();
}

WINPP_INLINE result<void> ServiceStart(const handle& service) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceStart");
    if (!::StartServiceW(p->m_handle.get(), 0, nullptr)) {
        return winpp::CaptureLastError("StartServiceW");
    }
    return result<void>();
}

WINPP_INLINE result<ServiceStatus> ServiceControl(const handle& service, unsigned long control) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceControl");
    SERVICE_STATUS st;
    ::ZeroMemory(&st, sizeof(st));
    if (!::ControlService(p->m_handle.get(), static_cast<DWORD>(control), &st)) {
        return winpp::CaptureLastError("ControlService");
    }
    return winpp::sys::detail::serviceStatusFromWin32(st);
}

WINPP_INLINE result<ServiceStatus> ServiceControl(const handle& service,
                                                  ServiceControlCode control) {
    return ServiceControl(service, static_cast<unsigned long>(control));
}

WINPP_INLINE result<ServiceStatus> ServiceStop(const handle& service) {
    return ServiceControl(service, static_cast<unsigned long>(SERVICE_CONTROL_STOP));
}

WINPP_INLINE result<ServiceStatus> ServicePause(const handle& service) {
    return ServiceControl(service, static_cast<unsigned long>(SERVICE_CONTROL_PAUSE));
}

WINPP_INLINE result<ServiceStatus> ServiceContinue(const handle& service) {
    return ServiceControl(service, static_cast<unsigned long>(SERVICE_CONTROL_CONTINUE));
}

WINPP_INLINE result<ServiceStatus> ServiceQueryStatus(const handle& service) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceQueryStatus");

    SERVICE_STATUS_PROCESS st;
    ::ZeroMemory(&st, sizeof(st));
    DWORD needed = 0;
    if (!::QueryServiceStatusEx(p->m_handle.get(), SC_STATUS_PROCESS_INFO,
                                 reinterpret_cast<LPBYTE>(&st),
                                 static_cast<DWORD>(sizeof(st)), &needed)) {
        return winpp::CaptureLastError("QueryServiceStatusEx");
    }
    return winpp::sys::detail::serviceStatusFromProcess(st);
}

WINPP_INLINE result<ServiceConfig> ServiceQueryConfig(const handle& service) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceQueryConfig");

    DWORD needed = 0;
    if (!::QueryServiceConfigW(p->m_handle.get(), nullptr, 0, &needed)) {
        const DWORD err = ::GetLastError();
        if (err != ERROR_INSUFFICIENT_BUFFER) {
            return winpp::error(static_cast<unsigned long>(err), "QueryServiceConfigW");
        }
    }
    if (needed < sizeof(QUERY_SERVICE_CONFIGW)) needed = static_cast<DWORD>(sizeof(QUERY_SERVICE_CONFIGW));
    std::vector<unsigned char> buf(needed);
    DWORD needed2 = 0;
    if (!::QueryServiceConfigW(p->m_handle.get(),
                               reinterpret_cast<LPQUERY_SERVICE_CONFIGW>(&buf[0]),
                               needed, &needed2)) {
        return winpp::CaptureLastError("QueryServiceConfigW");
    }

    const QUERY_SERVICE_CONFIGW* cfg =
        reinterpret_cast<const QUERY_SERVICE_CONFIGW*>(&buf[0]);
    ServiceConfig out;
    out.service_type = cfg->dwServiceType;
    out.start_type = static_cast<ServiceStartType>(cfg->dwStartType);
    out.error_control = static_cast<ServiceErrorControl>(cfg->dwErrorControl);
    out.binary_path = winpp::sys::detail::serviceWideToUtf8(cfg->lpBinaryPathName);
    out.load_order_group = winpp::sys::detail::serviceWideToUtf8(cfg->lpLoadOrderGroup);
    out.account = winpp::sys::detail::serviceWideToUtf8(cfg->lpServiceStartName);
    out.display_name = winpp::sys::detail::serviceWideToUtf8(cfg->lpDisplayName);

    if (cfg->lpDependencies != nullptr) {
        const wchar_t* cur = cfg->lpDependencies;
        while (*cur != L'\0') {
            const std::wstring one(cur);
            out.dependencies.push_back(
                winpp::ToUtf8(winpp::WStringView(one.data(), one.size())));
            cur += one.size() + 1;
        }
    }
    return out;
}

WINPP_INLINE result<void> ServiceChangeConfig(const handle& service,
                                              const ServiceChangeOptions& options) {
    std::shared_ptr<winpp::detail::InternalServiceHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
            service, winpp::HandleKind::service);
    if (!p) return winpp::error(6u, "sys::ServiceChangeConfig");

    const winpp::WideString wbinary(options.binary_path);
    const winpp::WideString wload(options.load_order_group);
    const winpp::WideString waccount(options.account);
    const winpp::WideString wpassword(options.password);
    const winpp::WideString wdisplay(options.display_name);

    const wchar_t* pBinary = options.binary_path.empty() ? nullptr : wbinary.c_str();
    const wchar_t* pLoad = options.load_order_group.empty() ? nullptr : wload.c_str();
    const wchar_t* pAccount = options.account.empty() ? nullptr : waccount.c_str();
    const wchar_t* pPassword = options.password.empty() ? nullptr : wpassword.c_str();
    const wchar_t* pDisplay = options.display_name.empty() ? nullptr : wdisplay.c_str();

    if (!::ChangeServiceConfigW(p->m_handle.get(), options.service_type, options.start_type,
                                options.error_control, pBinary, pLoad, nullptr, nullptr,
                                pAccount, pPassword, pDisplay)) {
        return winpp::CaptureLastError("ChangeServiceConfigW");
    }
    return result<void>();
}

WINPP_INLINE result<SC_HANDLE> ServiceGetNative(const handle& h) {
    if (h.kind == winpp::HandleKind::service) {
        std::shared_ptr<winpp::detail::InternalServiceHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalServiceHandle>(
                h, winpp::HandleKind::service);
        if (!p) return winpp::error(6u, "sys::ServiceGetNative");
        return p->m_handle.get();
    }
    if (h.kind == winpp::HandleKind::service_manager) {
        std::shared_ptr<winpp::detail::InternalServiceManagerHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalServiceManagerHandle>(
                h, winpp::HandleKind::service_manager);
        if (!p) return winpp::error(6u, "sys::ServiceGetNative");
        return p->m_handle.get();
    }
    return winpp::error(6u, "sys::ServiceGetNative");
}

}  // namespace sys
}  // namespace winpp
