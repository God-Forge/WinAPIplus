// 19 · sys：服务状态与配置查询（服务示例之一）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/19_sys_service_query.cpp -o build/19_sys_service_query.exe -ladvapi32
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);
    auto mgr = winpp::sys::OpenServiceManager(SC_MANAGER_CONNECT);
    if (!mgr) {
        std::printf("OpenServiceManager failed: code=%lu\n", mgr.error().code);
        return 0;
    }

    auto svc = winpp::sys::ServiceOpen(mgr.value(), "EventLog", SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG);
    if (!svc) {
        svc = winpp::sys::ServiceOpen(mgr.value(), "Dnscache", SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG);
    }
    if (!svc) {
        std::printf("ServiceOpen failed: code=%lu\n", svc.error().code);
        return 0;
    }

    auto st = winpp::sys::ServiceQueryStatus(svc.value());
    if (st) {
        std::printf("state=%lu process_id=%lu exit=%lu\n",
                    static_cast<unsigned long>(st.value().state),
                    st.value().process_id,
                    st.value().win32_exit_code);
    } else {
        std::printf("QueryStatus failed: code=%lu\n", st.error().code);
    }

    auto cfg = winpp::sys::ServiceQueryConfig(svc.value());
    if (cfg) {
        std::printf("binary=[%s] display=[%s] account=[%s] start=%lu\n",
                    cfg.value().binary_path.c_str(),
                    cfg.value().display_name.c_str(),
                    cfg.value().account.c_str(),
                    static_cast<unsigned long>(cfg.value().start_type));
    } else {
        std::printf("QueryConfig failed: code=%lu\n", cfg.error().code);
    }
    winpp::close(svc.value());
    return 0;
}
