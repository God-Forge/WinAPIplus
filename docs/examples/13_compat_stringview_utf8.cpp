// 13 · compat：StringView / WStringView / span / 配置宏（UTF-8 切片与只读视图）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/13_compat_stringview_utf8.cpp -o build/13_compat_stringview_utf8.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    winpp::StringView sv("hello, WinAPI++");
    const winpp::StringView part = sv.substr(7, 7);
    std::printf("StringView=%s size=%u substr=[%.*s] find=%u\n",
                sv.data(), (unsigned)sv.size(), (int)part.size(), part.data(),
                (unsigned)sv.find("WinAPI"));
    std::printf("compare(hello)=%d compare(world)=%d\n",
                sv.compare("hello, WinAPI++"), sv.compare("world"));

    winpp::WStringView wsv(L"wide view");
    std::printf("WStringView size=%u\n", (unsigned)wsv.size());
    winpp::WideString wide("wide text");
    std::printf("WideString str size=%u\n", (unsigned)wide.str().size());

    int arr[4] = {1, 2, 3, 4};
    winpp::span<int> sp(arr, 3);
    std::printf("span size=%u [1]=%d\n", (unsigned)sp.size(), sp[1]);

    std::printf("WINPP_CXX_STD=%ld STRING_VIEW=%d SPAN=%d\n",
                (long)WINPP_CXX_STD,
                WINPP_HAS_STRING_VIEW,
                WINPP_HAS_SPAN);
    return 0;
}
