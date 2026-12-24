// 02 · core：BasicHandle / traits / UTF-8 ↔ UTF-16 转换
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/02_core_handle_string.cpp -o build/02_core_handle_string.exe
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>
#include <utility>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    // ---- UTF-8 ↔ UTF-16 ----
    const std::string utf8 = "你好，WinAPI++";
    std::wstring wide = winpp::ToWide(utf8);
    winpp::String back = winpp::ToUtf8(winpp::WStringView(wide.data(), wide.size()));
    std::printf("ToWide size=%u, ToUtf8 back=%s\n",
                (unsigned)wide.size(), back.c_str());

    // ---- WideString 适配器：持有转换结果，可直接隐式转 const wchar_t* ----
    winpp::WideString ws("标题与正文");
    const std::wstring& wsRef = ws.str();
    std::printf("WideString str().size()=%u, c_str length=%u\n",
                (unsigned)wsRef.size(), (unsigned)std::wstring(ws.c_str()).size());

    // 需要 const wchar_t* 的 Win32 API 可直接接收 WideString（隐式转换）
    std::printf("lstrlenW(ws)=%d\n", ::lstrlenW(ws));

    // ---- BasicHandle + traits ----
    winpp::EventHandle ev(::CreateEventW(nullptr, TRUE, FALSE, nullptr));
    if (!ev.IsValid()) {
        std::printf("CreateEventW failed: %lu\n", ::GetLastError());
        return 1;
    }
    std::printf("event: IsValid=%d get()=%p\n",
                ev.IsValid() ? 1 : 0, static_cast<void*>(ev.get()));

    // 移动后源对象自动置为无效
    winpp::EventHandle moved(std::move(ev));
    std::printf("after move: source valid=%d, dest valid=%d\n",
                ev.IsValid() ? 1 : 0, moved.IsValid() ? 1 : 0);

    // release() 放弃所有权，返回原始句柄
    HANDLE raw = moved.release();
    std::printf("after release: valid=%d raw=%p\n",
                moved.IsValid() ? 1 : 0, static_cast<void*>(raw));
    ::CloseHandle(raw);

    // reset() 重新接管；reset() 不传参数 = 关闭并置空
    moved.reset(::CreateEventW(nullptr, FALSE, FALSE, nullptr));
    std::printf("after reset(new): valid=%d\n", moved.IsValid() ? 1 : 0);
    moved.reset();
    std::printf("after reset(): valid=%d\n", moved.IsValid() ? 1 : 0);

    // traits 的无效值（FileTraits 为 INVALID_HANDLE_VALUE，其余为 nullptr）
    std::printf("FileTraits::invalid()=%p EventTraits::invalid()=%p\n",
                static_cast<void*>(winpp::FileTraits::invalid()),
                static_cast<void*>(winpp::EventTraits::invalid()));

    // 其他别名：FileHandle / MutexHandle / ModuleHandle / RegistryKey / PenHandle ...
    winpp::MutexHandle mutex;
    std::printf("default MutexHandle IsValid=%d\n", mutex.IsValid() ? 1 : 0);
    return 0;
}
