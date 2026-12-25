// 20 · sys：创建并删除临时服务（服务示例之二，需要管理员权限）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/20_sys_service_create_delete.cpp -o build/20_sys_service_create_delete.exe -ladvapi32
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);
    auto mgr = winpp::sys::OpenServiceManager(SC_MANAGER_CONNECT | SC_MANAGER_CREATE_SERVICE);
    if (!mgr) {
        std::printf("SCM open skipped/denied: code=%lu\n", mgr.error().code);
        return 0;
    }

    winpp::sys::ServiceCreateOptions opts;
    opts.service_name = "WinAPPDocsExampleSvc";
    opts.display_name = "WinAPI++ Docs Example Service";
    opts.binary_path = "C:\\Windows\\System32\\cmd.exe /c exit 0";
    opts.desired_access = SERVICE_QUERY_STATUS | SERVICE_CHANGE_CONFIG | DELETE;

    auto svc = winpp::sys::ServiceCreate(mgr.value(), opts);
    if (!svc) {
        std::printf("ServiceCreate skipped/denied: code=%lu\n", svc.error().code);
        return 0;
    }

    auto st = winpp::sys::ServiceQueryStatus(svc.value());
    std::printf("created state=%lu (stopped=%lu)\n",
                st ? static_cast<unsigned long>(st.value().state) : 0ul,
                static_cast<unsigned long>(winpp::sys::ServiceState::stopped));

    auto del = winpp::sys::ServiceDelete(svc.value());
    std::printf("ServiceDelete ok=%d\n", del ? 1 : 0);
    winpp::close(svc.value());
    return 0;
}
