// 28 · io：异步文件流、IoTask、Stream::flush 队列屏障（IO 示例之二）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/28_io_async_flush.cpp -o build/28_io_async_flush.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    const char* path = "WinAPI++DocsExampleIO2.txt";

    {
        auto f = winpp::fs::open(path, winpp::fs::access::write);
        if (!f) return 1;
        winpp::io::AsyncFileOutStream out(f.value());
        auto t1 = out.WriteAsync(winpp::StringView("async "));
        auto t2 = out.WriteAsync(winpp::StringView("flush"));
        auto flushed = out.flush();
        std::printf("async write flush ok=%d ready=%d/%d\n",
                    flushed ? 1 : 0, t1.IsReady() ? 1 : 0, t2.IsReady() ? 1 : 0);
        auto r1 = t1.Wait();
        auto r2 = t2.Wait();
        std::printf("write results=%llu/%llu\n",
                    r1 ? (unsigned long long)r1.value() : 0ull,
                    r2 ? (unsigned long long)r2.value() : 0ull);
    }

    {
        auto f = winpp::fs::open(path, winpp::fs::access::read);
        if (!f) return 1;
        winpp::io::AsyncFileInStream in(f.value());
        auto head = in.ReadAsync(6);
        auto rest = in.ReadAllAsync();
        auto flushed = in.flush();
        std::printf("async read flush ok=%d ready=%d/%d\n",
                    flushed ? 1 : 0, head.IsReady() ? 1 : 0, rest.IsReady() ? 1 : 0);
        auto r1 = head.Wait();
        auto r2 = rest.Wait();
        if (r1) {
            std::printf("head=[%.*s]\n", (int)r1.value().size(),
                        reinterpret_cast<const char*>(r1.value().data()));
        }
        if (r2) {
            std::printf("rest=[%.*s]\n", (int)r2.value().size(),
                        reinterpret_cast<const char*>(r2.value().data()));
        }
    }

    (void)winpp::fs::remove(path);
    return 0;
}
