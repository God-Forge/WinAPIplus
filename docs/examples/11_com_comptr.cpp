// 11 · com：initialize / uninitialize / ComPtr / create / put / get / reset / detach
//
// 使用 Shell 的 ShellLink COM 对象（不弹出 UI）。
//
// 注意：所有 ComPtr 必须在 com::uninitialize() 之前析构，下面用内层作用域保证顺序。
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/11_com_comptr.cpp -o build/11_com_comptr.exe -lole32 -loleaut32 -luuid
#include <winpp/winpp.hpp>
#include <shlobj.h>

#include <cstdio>
#include <utility>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    // ---- 初始化 COM（STA） ----
    auto init = winpp::com::initialize();
    if (!init) {
        std::printf("COM initialize failed: %s\n", init.error().message().c_str());
        return 1;
    }

    {
        // ---- com::create<T>：CLSID + IID 创建对象并包装 ----
        auto linkR = winpp::com::create<IShellLinkW>(CLSID_ShellLink, IID_IShellLinkW);
        if (!linkR) {
            std::printf("com::create failed: %s\n", linkR.error().message().c_str());
            winpp::com::uninitialize();
            return 1;
        }
        winpp::com::ComPtr<IShellLinkW>& link = linkR.value();
        std::printf("ComPtr bool=%d get()=%p\n",
                    link ? 1 : 0, static_cast<void*>(link.get()));

        // operator-> 访问接口方法
        link->SetDescription(L"WinAPI++ COM example");
        wchar_t desc[128] = {0};
        if (SUCCEEDED(link->GetDescription(desc, 128))) {
            const std::wstring wdesc(desc);
            std::printf("description=%s\n",
                        winpp::ToUtf8(winpp::WStringView(wdesc)).c_str());
        }

        // ---- put()：把输出参数交给 COM 方法 ----
        winpp::com::ComPtr<IPersistFile> persist;
        HRESULT hr = link->QueryInterface(IID_IPersistFile,
                                          reinterpret_cast<void**>(persist.put()));
        std::printf("QueryInterface(IPersistFile) hr=0x%08lx bool=%d\n",
                    static_cast<unsigned long>(hr), persist ? 1 : 0);

        // ---- 移动语义 ----
        winpp::com::ComPtr<IShellLinkW> moved(std::move(link));
        std::printf("after move: source bool=%d dest bool=%d\n",
                    link ? 1 : 0, moved ? 1 : 0);

        // ---- reset()：释放并置空 ----
        moved.reset();
        std::printf("after reset: bool=%d\n", moved ? 1 : 0);

        // 重新创建一个成员，用于 detach() 演示
        auto again = winpp::com::create<IShellLinkW>(CLSID_ShellLink, IID_IShellLinkW);
        if (again) {
            IShellLinkW* raw = again.value().detach();
            std::printf("after detach: bool=%d raw=%p\n",
                        again.value() ? 1 : 0, static_cast<void*>(raw));
            if (raw != nullptr) raw->Release(); // detach 后由调用方负责释放
        }
        // 离开作用域时 persist / linkR / moved / again 依次析构，全部在 uninitialize() 之前
    }

    winpp::com::uninitialize();
    return 0;
}
