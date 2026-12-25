// 06 · sys：key（注册表读写，统一 Handle API）
//
// 只操作 HKEY_CURRENT_USER\Software\WinAPI++DocsExample，运行结束会删除该键。
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/06_sys_registry.cpp -o build/06_sys_registry.exe -ladvapi32
#include <winpp/winpp.hpp>

#include <cstdio>

static const char* kTestKey = "Software\\WinAPI++DocsExample";

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    auto kr = winpp::sys::key::create(
        HKEY_CURRENT_USER, kTestKey, KEY_READ | KEY_WRITE);
    if (!kr) {
        std::printf("跳过：无法写入 HKCU\\Software（code=%lu，%s）\n",
                    kr.error().code, kr.error().message().c_str());
        return 0;
    }
    winpp::handle k = kr.value();
    auto kh = winpp::sys::GetKeyNative(k);
    std::printf("key IsValid=%d GetNative=%p\n",
                winpp::IsValid(k) ? 1 : 0,
                kh ? static_cast<void*>(kh.value()) : nullptr);

    auto s1 = winpp::sys::SetString(k, "Greeting", "Hello, WinAPI++");
    if (!s1) std::printf("SetString failed: %s\n", s1.error().message().c_str());
    auto g1 = winpp::sys::GetString(k, "Greeting");
    if (g1) std::printf("GetString: %s\n", g1.value().c_str());

    auto d1 = winpp::sys::SetDword(k, "Count", 42);
    if (!d1) std::printf("SetDword failed: %s\n", d1.error().message().c_str());
    auto gd = winpp::sys::GetDword(k, "Count");
    if (gd) std::printf("GetDword: %lu\n", gd.value());

    auto rv = winpp::sys::RemoveValue(k, "Count");
    if (rv) {
        auto after = winpp::sys::GetDword(k, "Count");
        std::printf("GetDword after RemoveValue: ok=%d code=%lu\n",
                    after ? 1 : 0, after ? 0ul : after.error().code);
    }

    if (kh) {
        auto childCreate = winpp::sys::key::create(kh.value(), "Child", KEY_READ | KEY_WRITE);
        if (childCreate) {
            auto childOpen = winpp::sys::key::open(kh.value(), "Child");
            if (childOpen) {
                auto cv = winpp::sys::SetString(childOpen.value(), "Name", "Child");
                std::printf("child SetString ok=%d\n", cv ? 1 : 0);
            }
            auto rs = winpp::sys::RemoveSubkey(k, "Child");
            std::printf("RemoveSubkey ok=%d\n", rs ? 1 : 0);
        }
        auto deep = winpp::sys::key::create(kh.value(), "Sub\\Deep", KEY_WRITE);
        if (deep) {
            auto rt = winpp::sys::RemoveTree(k, "Sub");
            std::printf("RemoveTree ok=%d\n", rt ? 1 : 0);
        }
    }

    auto sw = winpp::sys::key::open(HKEY_CURRENT_USER, "Software", KEY_ALL_ACCESS);
    if (sw) {
        auto cleanup = winpp::sys::RemoveTree(sw.value(), "WinAPI++DocsExample");
        std::printf("cleanup ok=%d\n", cleanup ? 1 : 0);
    }
    return 0;
}
