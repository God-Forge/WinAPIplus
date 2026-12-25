// 23 · sys：进程令牌查询（SID / 提权 / 权限）（令牌示例之一）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/23_sys_token_query.cpp -o build/23_sys_token_query.exe -ladvapi32
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);
    auto tok = winpp::sys::TokenOpenProcess(TOKEN_QUERY);
    if (!tok) {
        std::printf("TokenOpenProcess failed: %s\n", tok.error().message().c_str());
        return 1;
    }

    auto elevated = winpp::sys::TokenElevated(tok.value());
    auto sid = winpp::sys::TokenUserSid(tok.value());
    auto luid = winpp::sys::TokenPrivilegeValue("SeDebugPrivilege");
    auto hasDebug = winpp::sys::TokenHasPrivilege(tok.value(), "SeDebugPrivilege");
    auto hasNotify = winpp::sys::TokenHasPrivilege(tok.value(), "SeChangeNotifyPrivilege");
    auto raw = winpp::sys::TokenQuery(tok.value(), static_cast<int>(TokenUser));

    std::printf("elevated=%d\n", (elevated && elevated.value()) ? 1 : 0);
    std::printf("user SID=%s\n", sid ? sid.value().c_str() : "(error)");
    std::printf("SeDebugPrivilege LUID=%lu:%lu enabled=%d\n",
                luid ? luid.value().HighPart : 0ul,
                luid ? luid.value().LowPart : 0ul,
                (hasDebug && hasDebug.value()) ? 1 : 0);
    std::printf("SeChangeNotify enabled=%d\n", (hasNotify && hasNotify.value()) ? 1 : 0);
    std::printf("TOKEN_USER raw bytes=%u\n", raw ? (unsigned)raw.value().size() : 0u);

    winpp::close(tok.value());
    return 0;
}
