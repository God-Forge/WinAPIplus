// 18 · sys：注册表类型不匹配与清理（第二份注册表示例）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/18_sys_registry_types.cpp -o build/18_sys_registry_types.exe -ladvapi32
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);
    const char* subkey = "Software\\WinAPI++DocsExampleTypes";

    auto k = winpp::sys::key::create(HKEY_CURRENT_USER, subkey, KEY_ALL_ACCESS);
    if (!k) {
        std::printf("create key skipped/denied: code=%lu\n", k.error().code);
        return 0;
    }

    (void)winpp::sys::SetString(k.value(), "Name", "WinAPI++");
    (void)winpp::sys::SetDword(k.value(), "Count", 7);
    (void)winpp::sys::SetDword(k.value(), "Zero", 0);

    auto name = winpp::sys::GetString(k.value(), "Name");
    auto count = winpp::sys::GetDword(k.value(), "Count");
    auto zero = winpp::sys::GetDword(k.value(), "Zero");
    std::printf("Name=%s Count=%lu Zero=%lu\n",
                name ? name.value().c_str() : "",
                count ? count.value() : 0ul,
                zero ? zero.value() : 0ul);

    auto wrongType = winpp::sys::GetString(k.value(), "Count");
    std::printf("GetString(Count) ok=%d error=%s\n",
                wrongType ? 1 : 0,
                wrongType ? "" : wrongType.error().message().c_str());

    (void)winpp::sys::RemoveValue(k.value(), "Zero");
    auto gone = winpp::sys::GetDword(k.value(), "Zero");
    std::printf("after RemoveValue exists=%d\n", gone ? 1 : 0);

    winpp::close(k.value());
    auto sw = winpp::sys::key::open(HKEY_CURRENT_USER, "Software", KEY_ALL_ACCESS);
    if (sw) {
        (void)winpp::sys::RemoveTree(sw.value(), "WinAPI++DocsExampleTypes");
    }
    return 0;
}
