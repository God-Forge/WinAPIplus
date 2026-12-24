// 唯一实现源：文件对象
// header-only 模式由 file.hpp 尾部 include；库模式由 src/fs.cpp include。
#include <winpp/fs/file.hpp>
#include <winpp/core/check.hpp>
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
#include <vector>

namespace winpp {
namespace detail {
struct InternalFileHandle : InternalHandleBase {
    fs::file m_file;
    explicit InternalFileHandle(fs::file&& f) : m_file(std::move(f)) {}
};
}  // namespace detail
namespace fs {

WINPP_INLINE result<std::vector<unsigned char> > file::ReadAll() const {
    if (!m_hFile.IsValid()) return winpp::error(6u, "file::ReadAll");  // ERROR_INVALID_HANDLE

    LARGE_INTEGER GetSize;
    GetSize.QuadPart = 0;
    if (!::GetFileSizeEx(m_hFile.get(), &GetSize)) return winpp::CaptureLastError("GetFileSizeEx");
    if (GetSize.QuadPart <= 0) return std::vector<unsigned char>();

    std::vector<unsigned char> buf(static_cast<std::size_t>(GetSize.QuadPart));
    std::size_t total = 0;
    while (total < buf.size()) {
        DWORD n = 0;
        const DWORD want = static_cast<DWORD>(buf.size() - total);
        if (!::ReadFile(m_hFile.get(), &buf[total], want, &n, nullptr)) {
            return winpp::CaptureLastError("ReadFile");
        }
        if (n == 0) break;
        total += n;
    }
    buf.resize(total);
    return buf;
}

WINPP_INLINE result<std::string> file::ReadText() const {
    WINPP_TRY(raw, ReadAll());

    const unsigned char* p = raw.empty() ? nullptr : &raw[0];
    const std::size_t n = raw.size();

    // UTF-8 BOM
    if (n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) {
        return std::string(reinterpret_cast<const char*>(p + 3), n - 3);
    }

    // UTF-16 LE BOM
    if (n >= 2 && p[0] == 0xFF && p[1] == 0xFE) {
        std::wstring w;
        w.reserve((n - 2) / 2);
        for (std::size_t i = 2; i + 1 < n; i += 2) {
            w.push_back(static_cast<wchar_t>(p[i] | (static_cast<unsigned>(p[i + 1]) << 8)));
        }
        return winpp::ToUtf8(winpp::WStringView(w.data(), w.size()));
    }

    // UTF-16 BE BOM
    if (n >= 2 && p[0] == 0xFE && p[1] == 0xFF) {
        std::wstring w;
        w.reserve((n - 2) / 2);
        for (std::size_t i = 2; i + 1 < n; i += 2) {
            w.push_back(static_cast<wchar_t>((static_cast<unsigned>(p[i]) << 8) | p[i + 1]));
        }
        return winpp::ToUtf8(winpp::WStringView(w.data(), w.size()));
    }

    return std::string(reinterpret_cast<const char*>(p), n);
}

WINPP_INLINE result<void> file::write(StringView data) {
    if (!m_hFile.IsValid()) return winpp::error(6u, "file::write");

    std::size_t total = 0;
    while (total < data.size()) {
        DWORD n = 0;
        const DWORD want = static_cast<DWORD>(data.size() - total);
        if (!::WriteFile(m_hFile.get(), data.data() + total, want, &n, nullptr)) {
            return winpp::CaptureLastError("WriteFile");
        }
        total += n;
    }
    return result<void>();
}

WINPP_INLINE result<unsigned long long> file::GetSize() const {
    if (!m_hFile.IsValid()) return winpp::error(6u, "file::GetSize");

    LARGE_INTEGER s;
    s.QuadPart = 0;
    if (!::GetFileSizeEx(m_hFile.get(), &s)) return winpp::CaptureLastError("GetFileSizeEx");
    return static_cast<unsigned long long>(s.QuadPart);
}

WINPP_INLINE result<handle> open(StringView path, access acc) {
    DWORD desired = 0;
    DWORD disposition = OPEN_EXISTING;
    switch (acc) {
        case access::read:
            desired = GENERIC_READ;
            break;
        case access::write:
            desired = GENERIC_WRITE;
            disposition = CREATE_ALWAYS;
            break;
        case access::read_write:
            desired = GENERIC_READ | GENERIC_WRITE;
            disposition = OPEN_ALWAYS;
            break;
    }

    const winpp::WideString wpath(path);
    const HANDLE h = ::CreateFileW(wpath.c_str(), desired, FILE_SHARE_READ, nullptr,
                                   disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return winpp::CaptureLastError("CreateFileW");
    return winpp::detail::makeHandle<winpp::detail::InternalFileHandle>(
        winpp::HandleKind::file, file(h));
}

WINPP_INLINE result<std::string> ReadText(const handle& h) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::ReadText");
    return p->m_file.ReadText();
}

WINPP_INLINE result<std::vector<unsigned char> > ReadAll(const handle& h) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::ReadAll");
    return p->m_file.ReadAll();
}

WINPP_INLINE result<void> write(const handle& h, StringView data) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::write");
    return p->m_file.write(data);
}

WINPP_INLINE result<unsigned long long> GetSize(const handle& h) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::GetSize");
    return p->m_file.GetSize();
}

WINPP_INLINE result<HANDLE> GetNative(const handle& h) {
    std::shared_ptr<winpp::detail::InternalFileHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalFileHandle>(h, winpp::HandleKind::file);
    if (!p) return winpp::error(6u, "fs::GetNative");
    return p->m_file.GetNative();
}
}  // namespace fs
}  // namespace winpp
