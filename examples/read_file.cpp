// M2 示例：读取文件并打印
#include <winpp/winpp.hpp>

#include <cstdio>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("用法: read_file <路径>\n");
        return 1;
    }

    auto f = winpp::fs::Open(argv[1], winpp::fs::access::Read);
    if (!f) {
        std::printf("打开失败：%s\n", f.Error().message().c_str());
        return 1;
    }

    auto GetText = f.Value().ReadText();
    if (!GetText) {
        std::printf("读取失败：%s\n", GetText.Error().message().c_str());
        return 1;
    }

    std::printf("%s", GetText.Value().c_str());
    return 0;
}
