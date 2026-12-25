// 22 · sys：LoadLibrary/LoadLibraryEx 与导出符号调用（模块示例之二）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/22_sys_module_load.cpp -o build/22_sys_module_load.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    auto mod = winpp::sys::ModuleLoad("kernel32.dll");
    if (!mod) {
        std::printf("ModuleLoad failed: %s\n", mod.error().message().c_str());
        return 1;
    }

    auto sym = winpp::sys::ModuleSymbol(mod.value(), "GetCurrentProcessId");
    if (sym) {
        const INT_PTR pid = sym.value()();
        std::printf("GetCurrentProcessId via FARPROC=%lld direct=%lu\n",
                    static_cast<long long>(pid),
                    static_cast<unsigned long>(::GetCurrentProcessId()));
    } else {
        std::printf("ModuleSymbol failed: code=%lu\n", sym.error().code);
    }

    auto missing = winpp::sys::ModuleSymbol(mod.value(), "NoSuchSymbol_Docs");
    std::printf("missing symbol ok=%d code=%lu\n", missing ? 1 : 0,
                missing ? 0ul : missing.error().code);

    auto ex = winpp::sys::ModuleLoadEx("kernel32.dll", 0);
    std::printf("ModuleLoadEx ok=%d\n", ex ? 1 : 0);
    if (ex) winpp::close(ex.value());

    auto bad = winpp::sys::ModuleLoad("WinAPI++_missing_module_12345.dll");
    std::printf("missing module ok=%d code=%lu\n", bad ? 1 : 0,
                bad ? 0ul : bad.error().code);

    winpp::close(mod.value());
    std::printf("after close valid=%d\n", winpp::IsValid(mod.value()) ? 1 : 0);
    return 0;
}
