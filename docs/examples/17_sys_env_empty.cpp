// 17 · sys：环境变量空值、展开与缺失错误（环境专用示例）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/17_sys_env_empty.cpp -o build/17_sys_env_empty.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    (void)winpp::sys::SetEnv("WINPP_DOC_BASE", "D:\\demo");
    (void)winpp::sys::SetEnv("WINPP_DOC_EMPTY", "");

    auto base = winpp::sys::GetEnv("WINPP_DOC_BASE");
    auto empty = winpp::sys::GetEnv("WINPP_DOC_EMPTY");
    std::printf("base=[%s] ok=%d\n", base ? base.value().c_str() : "", base ? 1 : 0);
    std::printf("empty ok=%d size=%u\n", empty ? 1 : 0,
                empty ? (unsigned)empty.value().size() : 0u);

    const winpp::String expanded = winpp::sys::ExpandEnv("%WINPP_DOC_BASE%\\sub\\file.txt");
    std::printf("expanded=[%s]\n", expanded.c_str());

    (void)winpp::sys::UnsetEnv("WINPP_DOC_EMPTY");
    auto missing = winpp::sys::GetEnv("WINPP_DOC_EMPTY");
    std::printf("missing ok=%d code=%lu\n", missing ? 1 : 0,
                missing ? 0ul : missing.error().code);

    (void)winpp::sys::UnsetEnv("WINPP_DOC_BASE");
    return 0;
}
