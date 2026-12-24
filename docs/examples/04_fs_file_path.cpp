// 04 · fs：file / open / 路径工具
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/04_fs_file_path.cpp -o build/04_fs_file_path.exe -lshell32
#include <winpp/winpp.hpp>
#include <shlobj.h>

#include <cstdio>
#include <string>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    // ---- 路径工具：join ----
    std::printf("join: %s\n",
                winpp::fs::join("C:\\Windows", "System32").c_str());
    std::printf("join(absolute b keeps b): %s\n",
                winpp::fs::join("C:\\Windows", "D:\\data\\a.txt").c_str());

    // ---- 已知文件夹 ----
    auto local = winpp::fs::GetKnownFolder(CSIDL_LOCAL_APPDATA);
    if (!local) {
        std::printf("GetKnownFolder failed: %s\n", local.error().message().c_str());
        return 1;
    }
    std::printf("LOCAL_APPDATA: %s\n", local.value().c_str());

    auto profile = winpp::fs::GetKnownFolder(CSIDL_PROFILE);
    if (profile) std::printf("PROFILE: %s\n", profile.value().c_str());

    // 示例文件写在当前工作目录（受限沙箱里也能写工作区；也可换成任意可写目录）
    const std::string path = "WinAPI++DocsExample.txt";
    std::printf("example file (cwd): %s\n", path.c_str());
    std::printf("exists before: %d\n", winpp::fs::exists(path) ? 1 : 0);

    // ---- 写文件：access::write = 创建或截断 ----
    auto wf = winpp::fs::open(path, winpp::fs::access::write);
    if (!wf) {
        std::printf("open(write) failed: %s\n", wf.error().message().c_str());
        return 1;
    }
    std::printf("write handle: IsValid=%d GetNative=%p\n",
                wf.value().IsValid() ? 1 : 0,
                static_cast<void*>(wf.value().GetNative()));
    auto wr = wf.value().write("你好，WinAPI++\n第二行：file::write 示例\n");
    if (!wr) {
        std::printf("write failed: %s\n", wr.error().message().c_str());
        return 1;
    }
    wf.value().close();
    std::printf("exists after write: %d\n", winpp::fs::exists(path) ? 1 : 0);

    // ---- 读文本 / 原始字节 / 大小 ----
    auto rf = winpp::fs::open(path, winpp::fs::access::read);
    if (!rf) {
        std::printf("open(read) failed: %s\n", rf.error().message().c_str());
        return 1;
    }
    auto text = rf.value().ReadText();
    // ReadText 会把文件指针推到末尾；用逃生通道 GetNative() 回到开头再读原始字节
    ::SetFilePointer(rf.value().GetNative(), 0, nullptr, FILE_BEGIN);
    auto bytes = rf.value().ReadAll();
    auto size = rf.value().GetSize();
    if (!text || !bytes || !size) {
        std::printf("read failed\n");
        return 1;
    }
    std::printf("text (%u chars):\n%s", (unsigned)text.value().size(), text.value().c_str());
    std::printf("ReadAll bytes=%u, GetSize=%llu\n",
                (unsigned)bytes.value().size(), (unsigned long long)size.value());
    rf.value().close();

    // ---- 读写模式：不存在则创建、存在则保留内容 ----
    auto rwf = winpp::fs::open(path, winpp::fs::access::read_write);
    if (rwf) {
        auto sz = rwf.value().GetSize();
        if (sz) std::printf("read_write GetSize=%llu\n", (unsigned long long)sz.value());
        rwf.value().close();
    }

    // ---- 展开为绝对路径 ----
    auto full = winpp::fs::GetFullPath(path);
    if (full) std::printf("GetFullPath: %s\n", full.value().c_str());

    // ---- 删除文件 ----
    auto rm = winpp::fs::remove(path);
    if (!rm) {
        std::printf("remove failed: %s\n", rm.error().message().c_str());
        return 1;
    }
    std::printf("exists after remove: %d\n", winpp::fs::exists(path) ? 1 : 0);
    return 0;
}
