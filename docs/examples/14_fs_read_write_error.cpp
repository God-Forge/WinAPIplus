// 14 · fs：写入/原始字节/大小/错误路径（第二份 fs 示例）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/14_fs_read_write_error.cpp -o build/14_fs_read_write_error.exe
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);
    const std::string path = "WinAPI++DocsExample2.bin";

    {
        auto f = winpp::fs::open(path, winpp::fs::access::write);
        if (!f) {
            std::printf("open(write) failed: %s\n", f.error().message().c_str());
            return 1;
        }
        if (!winpp::fs::write(f.value(), "line1\nline2\n")) {
            std::printf("write failed\n");
            return 1;
        }
        winpp::close(f.value());
    }

    auto full = winpp::fs::GetFullPath(path);
    std::printf("full path: %s\n", full ? full.value().c_str() : "(error)");

    {
        auto f = winpp::fs::open(path, winpp::fs::access::read);
        if (!f) return 1;
        auto bytes = winpp::fs::ReadAll(f.value());
        auto text = winpp::fs::ReadText(f.value());
        auto size = winpp::fs::GetSize(f.value());
        if (bytes && text && size) {
            std::printf("ReadAll=%u bytes, GetSize=%llu, ReadText:\n%s",
                        (unsigned)bytes.value().size(),
                        (unsigned long long)size.value(),
                        text.value().c_str());
        }
        winpp::close(f.value());
    }

    auto missing = winpp::fs::open("WinAPI++_not_exists_12345.txt", winpp::fs::access::read);
    if (!missing) {
        std::printf("missing file: code=%lu error=%s\n",
                    missing.error().code, missing.error().message().c_str());
    }
    const bool removed = static_cast<bool>(winpp::fs::remove(path));
    std::printf("remove=%d exists=%d\n",
                removed ? 1 : 0, winpp::fs::exists(path) ? 1 : 0);
    return 0;
}
