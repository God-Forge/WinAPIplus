// 03 · compat：StringView / WStringView / span / 配置宏
//
// 同一份源码可用 C++11 / C++17 / C++23 编译：
//   g++ -std=c++11 -I include docs/examples/03_compat_shims.cpp -o build/03_cpp11.exe
//   g++ -std=c++17 -I include docs/examples/03_compat_shims.cpp -o build/03_cpp17.exe
//   g++ -std=c++23 -I include docs/examples/03_compat_shims.cpp -o build/03_cpp23.exe
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>

int main() {
    std::printf("WINPP_CXX_STD=%d\n", WINPP_CXX_STD);

#if WINPP_HAS_STRING_VIEW
    std::printf("WINPP_HAS_STRING_VIEW=1（使用 std::string_view）\n");
#else
    std::printf("WINPP_HAS_STRING_VIEW=0（使用自研 BasicStringView）\n");
#endif
#if WINPP_HAS_SPAN
    std::printf("WINPP_HAS_SPAN=1（使用 std::span）\n");
#else
    std::printf("WINPP_HAS_SPAN=0（使用自研 span）\n");
#endif

    // ---- StringView：只读字符视图（不拥有内存） ----
    winpp::StringView sv("hello WinAPI++");
    winpp::StringView sub = sv.substr(6, 6);
    const std::string subStr(sub.data(), sub.size());
    std::printf("size=%u substr=%s find('W')=%u compare(hello)=%d\n",
                (unsigned)sv.size(), subStr.c_str(),
                (unsigned)sv.find('W'), sv.compare(winpp::StringView("hello")));

    // ---- WStringView ----
    winpp::WStringView wsv(L"wide");
    std::printf("WStringView size=%u empty=%d\n",
                (unsigned)wsv.size(), wsv.empty() ? 1 : 0);

    // ---- span：连续元素视图（数组、指针+长度） ----
    int arr[3] = {10, 20, 30};
    winpp::span<int> sp(arr);
    int sum = 0;
    for (winpp::span<int>::size_type i = 0; i < sp.size(); ++i) sum += sp[i];
    std::printf("span size=%u empty=%d sum=%d first=%d\n",
                (unsigned)sp.size(), sp.empty() ? 1 : 0, sum, sp[0]);

    // 指针 + 长度构造（C++20 的 std::span 与自研垫片都支持）
    winpp::span<int> sp2(arr, 2);
    std::printf("span(ptr,len) size=%u\n", (unsigned)sp2.size());
    return 0;
}
