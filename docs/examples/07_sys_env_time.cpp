// 07 · sys：环境变量与时间
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/07_sys_env_time.cpp -o build/07_sys_env_time.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    // ---- SetEnv / GetEnv ----
    auto se = winpp::sys::SetEnv("WINPP_EXAMPLE_VAR", "hello-env");
    if (!se) {
        std::printf("SetEnv failed: %s\n", se.error().message().c_str());
        return 1;
    }
    auto ge = winpp::sys::GetEnv("WINPP_EXAMPLE_VAR");
    if (ge) std::printf("GetEnv: %s\n", ge.value().c_str());

    // ---- ExpandEnv：展开 %VAR% ----
    std::printf("ExpandEnv: %s\n",
                winpp::sys::ExpandEnv("%WINPP_EXAMPLE_VAR%\\sub").c_str());

    // ---- UnsetEnv：删除后 GetEnv 返回错误（203 = ERROR_ENVVAR_NOT_FOUND） ----
    auto ue = winpp::sys::UnsetEnv("WINPP_EXAMPLE_VAR");
    if (!ue) {
        std::printf("UnsetEnv failed: %s\n", ue.error().message().c_str());
        return 1;
    }
    auto missing = winpp::sys::GetEnv("WINPP_EXAMPLE_VAR");
    if (!missing) {
        std::printf("GetEnv after UnsetEnv: code=%lu message=%s\n",
                    missing.error().code, missing.error().message().c_str());
    }

    // ---- 时间 ----
    winpp::sys::SystemTime local = winpp::sys::NowLocal();
    winpp::sys::SystemTime utc = winpp::sys::NowUtc();
    std::printf("NowLocal: %s\n", winpp::sys::FormatTime(local).c_str());
    std::printf("NowUtc:   %s\n", winpp::sys::FormatTime(utc).c_str());
    std::printf("NowUnixMillis: %llu\n",
                static_cast<unsigned long long>(winpp::sys::NowUnixMillis()));
    std::printf("local fields: %04u-%02u-%02u %02u:%02u:%02u.%03u\n",
                static_cast<unsigned>(local.year), static_cast<unsigned>(local.month),
                static_cast<unsigned>(local.day), static_cast<unsigned>(local.hour),
                static_cast<unsigned>(local.minute), static_cast<unsigned>(local.second),
                static_cast<unsigned>(local.millisecond));
    return 0;
}
