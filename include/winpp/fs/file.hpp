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
    Read,
    Write,
    read_write
};

class WINPP_API File {
public:
    File() noexcept : m_hFile() {}
    explicit File(HANDLE h) noexcept : m_hFile(h) {}

    File(File&& other) noexcept : m_hFile(std::move(other.m_hFile)) {}
    File& operator=(File&& other) noexcept {
        if (this != &other) m_hFile = std::move(other.m_hFile);
        return *this;
    }

    File(const File&) = delete;
    File& operator=(const File&) = delete;

    ~File() {}

    bool   IsValid() const noexcept { return m_hFile.IsValid(); }
    HANDLE GetNative() const noexcept { return m_hFile.Get(); }
    void   Close() noexcept { m_hFile.Reset(); }

    // 读整个文件为 UTF-8 文本（自动识别 BOM）。
    WINPP_NODISCARD Result<std::string> ReadText() const;

    // 读整个文件为原始字节。
    WINPP_NODISCARD Result<std::vector<unsigned char> > ReadAll() const;

    // 写入 UTF-8 文本。
    WINPP_NODISCARD Result<void> Write(StringView data);

    WINPP_NODISCARD Result<unsigned long long> GetSize() const;

private:
    winpp::FileHandle m_hFile;
};

// 打开文件。Write 模式使用 CREATE_ALWAYS（不存在则创建、存在则截断）。
WINPP_NODISCARD WINPP_API Result<File> Open(StringView path, access acc);

}  // namespace fs
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/fs.inl>
#endif
