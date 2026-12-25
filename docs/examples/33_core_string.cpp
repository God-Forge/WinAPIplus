// 33 · core：winpp::String（UTF-8 / SSO / 码点 / 比较 / 转换）（第三份 core 示例）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/33_core_string.cpp -o build/33_core_string.exe
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    winpp::String s = "你好";
    s += "，WinAPI++";
    std::printf("size=%llu codepoints=%llu valid=%d text=%s\n",
                (unsigned long long)s.size(),
                (unsigned long long)s.CodePointCount(),
                s.IsValidUtf8() ? 1 : 0, s.c_str());

    winpp::String part = s.substr(0, 6);
    std::printf("substr(0,6)=%s find(WinAPI)=%llu\n", part.c_str(),
                (unsigned long long)s.find("WinAPI"));

    winpp::String copy = s;
    copy += "!";
    std::printf("copy=%s original=%s compare=%d\n",
                copy.c_str(), s.c_str(), s.compare(copy));

    winpp::StringView view = s;
    std::string stdText = s.to_string();
    std::printf("StringView size=%llu to_string size=%llu equalStd=%d\n",
                (unsigned long long)view.size(),
                (unsigned long long)stdText.size(),
                (s == stdText) ? 1 : 0);

    winpp::String moved(std::move(copy));
    std::printf("moved=%s sourceEmpty=%d\n", moved.c_str(), copy.empty() ? 1 : 0);
    return 0;
}
