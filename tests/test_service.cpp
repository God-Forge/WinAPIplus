#include <winpp_test.h>
#include <winpp/winpp.hpp>

WINPP_TEST_CASE("服务：打开 SCM 并按 Handle 查询状态") {
    auto mgr = winpp::sys::OpenServiceManager(SC_MANAGER_CONNECT);
    if (!mgr) {
        WINPP_CHECK(true);  // 无法连接 SCM 的环境直接跳过
        return;
    }
    WINPP_CHECK(winpp::IsValid(mgr.value()));
    WINPP_CHECK(mgr.value().kind == winpp::HandleKind::service_manager);

    auto mgrNative = winpp::sys::ServiceGetNative(mgr.value());
    WINPP_CHECK(static_cast<bool>(mgrNative));
    if (mgrNative) WINPP_CHECK(mgrNative.value() != nullptr);

    auto svc = winpp::sys::ServiceOpen(mgr.value(), "EventLog", SERVICE_QUERY_STATUS);
    if (!svc) {
        WINPP_CHECK(true);  // 受限环境下可能无权打开指定服务
        return;
    }
    WINPP_CHECK(winpp::IsValid(svc.value()));
    WINPP_CHECK(svc.value().kind == winpp::HandleKind::service);

    auto st = winpp::sys::ServiceQueryStatus(svc.value());
    WINPP_CHECK(static_cast<bool>(st));
    if (st) {
        // 只做基本范围检查，不假设服务一定在运行
        WINPP_CHECK(st.value().service_type != 0u);
    }

    auto native = winpp::sys::ServiceGetNative(svc.value());
    WINPP_CHECK(static_cast<bool>(native));
    if (native) WINPP_CHECK(native.value() != nullptr);
}

WINPP_TEST_CASE("服务：错类型 Handle 被拒绝") {
    auto mgr = winpp::sys::OpenServiceManager(SC_MANAGER_CONNECT);
    if (!mgr) {
        WINPP_CHECK(true);
        return;
    }
    auto bad = winpp::sys::ServiceQueryStatus(mgr.value());
    WINPP_CHECK(!bad);
    if (!bad) WINPP_CHECK_EQ(bad.error().code, 6u);

    auto missing = winpp::sys::ServiceOpen(mgr.value(), "WinAPPTests_NoSuchService_12345");
    WINPP_CHECK(!missing);
}

WINPP_TEST_CASE("服务：创建后可删除（需管理员权限，受限时跳过）") {
    auto mgr = winpp::sys::OpenServiceManager(SC_MANAGER_CONNECT | SC_MANAGER_CREATE_SERVICE);
    if (!mgr) {
        WINPP_CHECK(true);
        return;
    }

    winpp::sys::ServiceCreateOptions opts;
    opts.service_name = "WinAPPTests_Service_12345";
    opts.display_name = "WinAPI++ test service";
    opts.binary_path = "C:\\Windows\\System32\\cmd.exe /c exit 0";
    opts.desired_access = SERVICE_QUERY_STATUS | DELETE;

    auto svc = winpp::sys::ServiceCreate(mgr.value(), opts);
    if (!svc) {
        WINPP_CHECK(true);  // 无管理员权限或服务已存在时跳过
        return;
    }

    WINPP_CHECK(winpp::IsValid(svc.value()));
    WINPP_CHECK(svc.value().kind == winpp::HandleKind::service);

    auto st = winpp::sys::ServiceQueryStatus(svc.value());
    WINPP_CHECK(static_cast<bool>(st));
    if (st) WINPP_CHECK(st.value().state == winpp::sys::ServiceState::stopped);

    WINPP_CHECK(static_cast<bool>(winpp::sys::ServiceDelete(svc.value())));
}
