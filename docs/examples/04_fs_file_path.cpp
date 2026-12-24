// 04 · fs：file / open / 路径工具（统一 Handle API）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/04_fs_file_path.cpp -o build/04_fs_file_path.exe -lshell32
#include <winpp/winpp.hpp>
#include <shlobj.h>

#include <cstdio>
#include <string>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    std::printf("join: %s\n",
                winpp::fs::join("C:\\Windows", "System32").c_str());
    std::printf("join(absolute b keeps b): %s\n",
                winpp::fs::join("C:\\Windows", "D:\\data\\a.txt").c_str());

    auto local = winpp::fs::GetKnownFolder(CSIDL_LOCAL_APPDATA);
    if (!local) {
        std::printf("GetKnownFolder failed: %s\n", local.error().message().c_str());
        return 1;
    }
    std::printf("LOCAL_APPDATA: %s\n", local.value().c_str());

    auto profile = winpp::fs::GetKnownFolder(CSIDL_PROFILE);
    if (profile) std::printf("PROFILE: %s\n", profile.value().c_str());

    const std::string path = "WinAPI++DocsExample.txt";
    std::printf("example file (cwd): %s\n", path.c_str());
    std::printf("exists before: %d\n", winpp::fs::exists(path) ? 1 : 0);

    auto wf = winpp::fs::open(path, winpp::fs::access::write);
    if (!wf) {
        std::printf("open(write) failed: %s\n", wf.error().message().c_str());
        return 1;
    }
    auto wh = winpp::fs::GetNative(wf.value());
    std::printf("write handle: IsValid=%d GetNative=%p\n",
                winpp::IsValid(wf.value()) ? 1 : 0,
                wh ? static_cast<void*>(wh.value()) : nullptr);
    auto wr = winpp::fs::write(wf.value(), "你好，WinAPI++\n第二行：fs::write 示例\n");
    if (!wr) {
        std::printf("write failed: %s\n", wr.error().message().c_str());
        return 1;
    }
    winpp::close(wf.value());
    std::printf("exists after write: %d\n", winpp::fs::exists(path) ? 1 : 0);

    auto rf = winpp::fs::open(path, winpp::fs::access::read);
    if (!rf) {
        std::printf("open(read) failed: %s\n", rf.error().message().c_str());
        return 1;
    }
    auto text = winpp::fs::ReadText(rf.value());
    // ReadText 会把文件指针推到末尾；用逃生通道 GetNative 回到开头再读原始字节
    auto rh = winpp::fs::GetNative(rf.value());
    if (rh) ::SetFilePointer(rh.value(), 0, nullptr, FILE_BEGIN);
    auto bytes = winpp::fs::ReadAll(rf.value());
    auto size = winpp::fs::GetSize(rf.value());
    if (!text || !bytes || !size) {
        std::printf("read failed\n");
        return 1;
    }
    std::printf("text (%u chars):\n%s", (unsigned)text.value().size(), text.value().c_str());
    std::printf("ReadAll bytes=%u, GetSize=%llu\n",
                (unsigned)bytes.value().size(), (unsigned long long)size.value());
    winpp::close(rf.value());

    auto rwf = winpp::fs::open(path, winpp::fs::access::read_write);
    if (rwf) {
        auto sz = winpp::fs::GetSize(rwf.value());
        if (sz) std::printf("read_write GetSize=%llu\n", (unsigned long long)sz.value());
        winpp::close(rwf.value());
    }

    auto full = winpp::fs::GetFullPath(path);
    if (full) std::printf("GetFullPath: %s\n", full.value().c_str());

    auto rm = winpp::fs::remove(path);
    if (!rm) {
        std::printf("remove failed: %s\n", rm.error().message().c_str());
        return 1;
    }
    std::printf("exists after remove: %d\n", winpp::fs::exists(path) ? 1 : 0);
    return 0;
}
