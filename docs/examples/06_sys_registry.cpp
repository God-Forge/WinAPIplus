// 06 · sys：key（注册表读写）
//
// 只操作 HKEY_CURRENT_USER\Software\WinAPI++DocsExample，运行结束会删除该键。
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/06_sys_registry.cpp -o build/06_sys_registry.exe -ladvapi32
#include <winpp/winpp.hpp>

#include <cstdio>

static const char* kTestKey = "Software\\WinAPI++DocsExample";

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    // ---- create：创建或打开（不存在则创建） ----
    auto kr = winpp::sys::key::create(
        HKEY_CURRENT_USER, kTestKey, KEY_READ | KEY_WRITE);
    if (!kr) {
        std::printf("create key failed: %s\n", kr.error().message().c_str());
        return 1;
    }
    winpp::sys::key& k = kr.value();
    std::printf("key IsValid=%d GetNative=%p\n",
                k.IsValid() ? 1 : 0, static_cast<void*>(k.GetNative()));

    // ---- SetString / GetString ----
    auto s1 = k.SetString("Greeting", "Hello, WinAPI++");
    if (!s1) std::printf("SetString failed: %s\n", s1.error().message().c_str());
    auto g1 = k.GetString("Greeting");
    if (g1) std::printf("GetString: %s\n", g1.value().c_str());

    // ---- SetDword / GetDword ----
    auto d1 = k.SetDword("Count", 42);
    if (!d1) std::printf("SetDword failed: %s\n", d1.error().message().c_str());
    auto gd = k.GetDword("Count");
    if (gd) std::printf("GetDword: %lu\n", gd.value());

    // ---- RemoveValue：删除后读取应失败 ----
    auto rv = k.RemoveValue("Count");
    if (rv) {
        auto after = k.GetDword("Count");
        std::printf("GetDword after RemoveValue: ok=%d code=%lu\n",
                    after ? 1 : 0, after ? 0ul : after.error().code);
    }

    // ---- open：打开已存在的子键 ----
    auto childCreate = winpp::sys::key::create(k.GetNative(), "Child", KEY_READ | KEY_WRITE);
    if (childCreate) {
        auto childOpen = winpp::sys::key::open(k.GetNative(), "Child");
        if (childOpen) {
            auto cv = childOpen.value().SetString("Name", "Child");
            std::printf("child SetString ok=%d\n", (cv && childOpen) ? 1 : 0);
        }
        auto rs = k.RemoveSubkey("Child");
        std::printf("RemoveSubkey ok=%d\n", rs ? 1 : 0);
    }

    // ---- RemoveTree：递归删除子键树 ----
    auto deep = winpp::sys::key::create(k.GetNative(), "Sub\\Deep", KEY_WRITE);
    if (deep) {
        auto rt = k.RemoveTree("Sub");
        std::printf("RemoveTree ok=%d\n", rt ? 1 : 0);
    }

    // ---- 清理：从 HKCU\Software 删除整个测试键 ----
    auto sw = winpp::sys::key::open(HKEY_CURRENT_USER, "Software", KEY_ALL_ACCESS);
    if (sw) {
        auto cleanup = sw.value().RemoveTree("WinAPI++DocsExample");
        std::printf("cleanup ok=%d\n", cleanup ? 1 : 0);
    }
    return 0;
}
