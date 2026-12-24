// 唯一实现源：路径工具
#include <winpp/fs/path.hpp>
#include <winpp/core/check.hpp>
#include <winpp/core/string.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>

#include <string>

namespace winpp {
namespace fs {

WINPP_INLINE String join(StringView a, StringView b) {
    if (a.empty()) return String(b.data(), b.size());
    if (b.empty()) return String(a.data(), a.size());

    // b 是绝对路径（盘符或 UNC）时直接返回 b
    if (b.size() >= 2 && b[1] == ':') return String(b.data(), b.size());
    if (b.size() >= 2 && b[0] == '\\' && b[1] == '\\') return String(b.data(), b.size());

    String r(a.data(), a.size());
    const char last = r.empty() ? '\0' : r[r.size() - 1];
    if (last != '\\' && last != '/') r.push_back('\\');
    r.append(b.data(), b.size());
    return r;
}

WINPP_INLINE result<String> GetFullPath(StringView p) {
    const winpp::WideString wp(p);
    const DWORD need = ::GetFullPathNameW(wp.c_str(), 0, nullptr, nullptr);
    if (need == 0) return winpp::CaptureLastError("GetFullPathNameW");

    std::wstring buf(static_cast<std::size_t>(need), L'\0');
    const DWORD n = ::GetFullPathNameW(wp.c_str(), need, &buf[0], nullptr);
    if (n == 0) return winpp::CaptureLastError("GetFullPathNameW");
    buf.resize(n);
    return winpp::ToUtf8(winpp::WStringView(buf.data(), buf.size()));
}

WINPP_INLINE bool exists(StringView p) {
    const winpp::WideString wp(p);
    return ::GetFileAttributesW(wp.c_str()) != INVALID_FILE_ATTRIBUTES;
}

WINPP_INLINE result<void> remove(StringView p) {
    const winpp::WideString wp(p);
    if (!::DeleteFileW(wp.c_str())) return winpp::CaptureLastError("DeleteFileW");
    return result<void>();
}

WINPP_INLINE result<String> GetKnownFolder(int csidl) {
    wchar_t buf[MAX_PATH];
    const HRESULT hr = ::SHGetFolderPathW(nullptr, csidl, nullptr, 0, buf);
    if (FAILED(hr)) {
        const DWORD code = static_cast<DWORD>(hr);
        if (HRESULT_FACILITY(code) == FACILITY_WIN32) {
            return winpp::error(static_cast<unsigned long>(HRESULT_CODE(code)), "SHGetFolderPathW");
        }
        return winpp::MakeError(winpp::WinPPErrorCode::shellFailure, "SHGetFolderPathW");
    }
    return winpp::ToUtf8(winpp::WStringView(buf));
}

}  // namespace fs
}  // namespace winpp
