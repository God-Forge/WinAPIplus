// WinAPI++ 文件对象
//
// 设计要点（见 Plan0 §6.6 精神）：
//   - RAII 持有 HANDLE，move-only。
//   - 入参一律 UTF-8 StringView，内部转 UTF-16。
//   - 读文本自动处理 UTF-8 BOM 与 UTF-16 BOM。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>
#include <winpp/core/traits.hpp>

#include <string>
#include <utility>
#include <vector>

namespace winpp {
namespace fs {

enum class access {
    read,
    write,
    read_write
};

class WINPP_API file {
public:
    file() noexcept : m_hFile() {}
    explicit file(HANDLE h) noexcept : m_hFile(h) {}

    file(file&& other) noexcept : m_hFile(std::move(other.m_hFile)) {}
    file& operator=(file&& other) noexcept {
        if (this != &other) m_hFile = std::move(other.m_hFile);
        return *this;
    }

    file(const file&) = delete;
    file& operator=(const file&) = delete;

    ~file() {}

    bool   IsValid() const noexcept { return m_hFile.IsValid(); }
    HANDLE GetNative() const noexcept { return m_hFile.get(); }
    void   close() noexcept { m_hFile.reset(); }

    // 读整个文件为 UTF-8 文本（自动识别 BOM）。
    WINPP_NODISCARD result<std::string> ReadText() const;

    // 读整个文件为原始字节。
    WINPP_NODISCARD result<std::vector<unsigned char> > ReadAll() const;

    // 写入 UTF-8 文本。
    WINPP_NODISCARD result<void> write(StringView data);

    WINPP_NODISCARD result<unsigned long long> GetSize() const;

private:
    winpp::FileHandle m_hFile;
};

// 打开文件。write 模式使用 CREATE_ALWAYS（不存在则创建、存在则截断）。
// 返回统一句柄：Handle.kind == HandleKind::file。
WINPP_NODISCARD WINPP_API result<handle> open(StringView path, access acc);

// ---- 文件句柄操作（自由函数；第一参数为 HandleKind::file 的 handle）----
WINPP_NODISCARD WINPP_API result<std::string> ReadText(const handle& h);
WINPP_NODISCARD WINPP_API result<std::vector<unsigned char> > ReadAll(const handle& h);
WINPP_NODISCARD WINPP_API result<void> write(const handle& h, StringView data);
WINPP_NODISCARD WINPP_API result<unsigned long long> GetSize(const handle& h);
WINPP_NODISCARD WINPP_API result<HANDLE> GetNative(const handle& h);

}  // namespace fs
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/fs.inl>
#endif
