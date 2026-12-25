// 27 · io：同步文件输入/输出流（IO 示例之一）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/27_io_sync_file.cpp -o build/27_io_sync_file.exe
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);
    const char* path = "WinAPI++DocsExampleIO1.txt";

    {
        auto f = winpp::fs::open(path, winpp::fs::access::write);
        if (!f) return 1;
        winpp::io::SyncFileOutStream out(f.value());
        auto w1 = out.Write(winpp::StringView("hello "));
        auto w2 = out.WriteAll(winpp::StringView("stream IO"));
        auto fl = out.Flush();
        std::printf("sync write ok=%d/%d/%d\n", w1 ? 1 : 0, w2 ? 1 : 0, fl ? 1 : 0);
    }

    {
        auto f = winpp::fs::open(path, winpp::fs::access::read);
        if (!f) return 1;
        winpp::io::SyncFileInStream in(f.value());
        char head[6] = {0};
        auto r1 = in.Read(head, 6);
        auto all = in.ReadAll();
        std::printf("read head=%.*s count=%llu rest=%.*s\n",
                    r1 ? (int)r1.value() : 0, head,
                    r1 ? (unsigned long long)r1.value() : 0ull,
                    all ? (int)all.value().size() : 0,
                    all ? reinterpret_cast<const char*>(all.value().data()) : "");
    }

    (void)winpp::fs::remove(path);
    return 0;
}
