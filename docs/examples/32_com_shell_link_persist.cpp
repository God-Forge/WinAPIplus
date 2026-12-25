// 32 · com：ShellLink 持久化到 .lnk 并重新加载（第二份 COM 示例）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/32_com_shell_link_persist.cpp -o build/32_com_shell_link_persist.exe -lole32 -loleaut32 -luuid
#include <winpp/winpp.hpp>
#include <shlobj.h>

#include <cstdio>
#include <string>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);
    const char* lnk = "WinAPI++DocsExampleLink.lnk";
    const std::string path = "WinAPI++DocsExampleLink.lnk";

    auto init = winpp::com::initialize();
    if (!init) {
        std::printf("COM init failed: %s\n", init.error().message().c_str());
        return 1;
    }

    {
        auto linkR = winpp::com::create<IShellLinkW>(CLSID_ShellLink, IID_IShellLinkW);
        if (linkR) {
            auto& link = linkR.value();
            (void)link->SetDescription(L"WinAPI++ persisted ShellLink");
            (void)link->SetArguments(L"--demo");

            winpp::com::ComPtr<IPersistFile> pf;
            const HRESULT qi = link->QueryInterface(IID_IPersistFile,
                                                     reinterpret_cast<void**>(pf.put()));
            auto full = winpp::fs::GetFullPath(path);
            std::wstring wpath;
            if (full) wpath = winpp::ToWide(winpp::StringView(full.value()));
            HRESULT saved = E_FAIL;
            if (SUCCEEDED(qi) && pf && !wpath.empty()) {
                saved = pf->Save(wpath.c_str(), TRUE);
            }
            unsigned long long fileSize = 0;
            if (SUCCEEDED(saved)) {
                auto rf = winpp::fs::open(path, winpp::fs::access::read);
                if (rf) {
                    auto sz = winpp::fs::GetSize(rf.value());
                    if (sz) fileSize = static_cast<unsigned long long>(sz.value());
                    winpp::close(rf.value());
                }
            }
            std::printf("save lnk ok=%d hr=0x%08lx size=%llu\n",
                        SUCCEEDED(saved) ? 1 : 0,
                        static_cast<unsigned long>(saved), fileSize);

            auto link2R = winpp::com::create<IShellLinkW>(CLSID_ShellLink, IID_IShellLinkW);
            if (link2R && !wpath.empty()) {
                winpp::com::ComPtr<IPersistFile> pf2;
                const HRESULT qi2 = link2R.value()->QueryInterface(
                    IID_IPersistFile, reinterpret_cast<void**>(pf2.put()));
                if (SUCCEEDED(qi2) && pf2) {
                    const HRESULT loaded = pf2->Load(wpath.c_str(), STGM_READ);
                    wchar_t desc[128] = {0};
                    wchar_t args[128] = {0};
                    if (SUCCEEDED(loaded)) {
                        (void)link2R.value()->GetDescription(desc, 128);
                        (void)link2R.value()->GetArguments(args, 128);
                        std::wstring wd(desc), wa(args);
                        std::printf("reload ok=1 desc=[%s] args=[%s]\n",
                                    winpp::ToUtf8(winpp::WStringView(wd)).c_str(),
                                    winpp::ToUtf8(winpp::WStringView(wa)).c_str());
                    } else {
                        std::printf("reload failed hr=0x%08lx\n", static_cast<unsigned long>(loaded));
                    }
                }
            }
        }
    }

    winpp::com::uninitialize();
    (void)winpp::fs::remove(path);
    (void)lnk;
    return 0;
}
