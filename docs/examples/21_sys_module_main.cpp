// 21 · sys：主模块、模块路径与原生句柄（模块示例之一）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/21_sys_module_main.cpp -o build/21_sys_module_main.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    auto mainMod = winpp::sys::ModuleMain();
    if (!mainMod) {
        std::printf("ModuleMain failed: %s\n", mainMod.error().message().c_str());
        return 1;
    }
    std::printf("module handle kind=%u valid=%d\n",
                static_cast<unsigned>(mainMod.value().kind),
                winpp::IsValid(mainMod.value()) ? 1 : 0);

    auto native = winpp::sys::ModuleGetNative(mainMod.value());
    auto path = winpp::sys::ModulePath(mainMod.value());
    std::printf("HMODULE=%p path=%s\n",
                native ? static_cast<void*>(native.value()) : nullptr,
                path ? path.value().c_str() : "(error)");

    auto k32 = winpp::sys::ModuleOpen("kernel32.dll");
    if (k32) {
        auto kpath = winpp::sys::ModulePath(k32.value());
        std::printf("kernel32 path=%s\n", kpath ? kpath.value().c_str() : "(error)");
        // 非拥有句柄不 FreeLibrary
    } else {
        std::printf("kernel32 not loaded: code=%lu\n", k32.error().code);
    }
    return 0;
}
