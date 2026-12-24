// 唯一实现源：剪贴板
#include <winpp/ui/clipboard.hpp>
#include <winpp/core/string.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstring>
#include <string>

namespace winpp {
namespace ui {

WINPP_INLINE result<String> GetClipboardText() {
    if (!::OpenClipboard(nullptr)) return winpp::CaptureLastError("OpenClipboard");

    HANDLE h = ::GetClipboardData(CF_UNICODETEXT);
    if (h == nullptr) {
        ::CloseClipboard();
        return winpp::MakeError(winpp::WinPPErrorCode::noText, "ui::GetClipboardText");
    }

    const wchar_t* p = static_cast<const wchar_t*>(::GlobalLock(h));
    if (p == nullptr) {
        ::CloseClipboard();
        return winpp::CaptureLastError("GlobalLock");
    }

    const String result = winpp::ToUtf8(winpp::WStringView(p));
    ::GlobalUnlock(h);
    ::CloseClipboard();
    return result;
}

WINPP_INLINE result<void> SetClipboardText(StringView GetText) {
    const winpp::WideString w(GetText);
    const std::size_t bytes = (w.str().size() + 1) * sizeof(wchar_t);

    if (!::OpenClipboard(nullptr)) return winpp::CaptureLastError("OpenClipboard");
    ::EmptyClipboard();

    HGLOBAL h = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (h == nullptr) {
        ::CloseClipboard();
        return winpp::CaptureLastError("GlobalAlloc");
    }

    void* p = ::GlobalLock(h);
    if (p == nullptr) {
        ::GlobalFree(h);
        ::CloseClipboard();
        return winpp::CaptureLastError("GlobalLock");
    }
    std::memcpy(p, w.c_str(), bytes);
    ::GlobalUnlock(h);

    if (::SetClipboardData(CF_UNICODETEXT, h) == nullptr) {
        ::GlobalFree(h);
        ::CloseClipboard();
        return winpp::CaptureLastError("SetClipboardData");
    }

    // SetClipboardData 成功后，内存归系统所有，不要 GlobalFree。
    ::CloseClipboard();
    return result<void>();
}

}  // namespace ui
}  // namespace winpp
