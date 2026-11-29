// WinAPI++ 进程
//
// 设计要点（见 Plan0 §6.6）：
//   - Run() 同步执行并可选捕获 stdout / stderr。
//   - Spawn() 异步启动，可 Wait / Kill。
//   - 命令行一律 UTF-8，内部转 UTF-16。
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

namespace winpp {
namespace sys {

struct ProcessOptions {
    StringView command_line;     // 完整命令行（含程序名）
    StringView working_dir;      // 空表示继承当前目录
    bool        capture_stdout = false;
    bool        capture_stderr = false;
};

struct ProcessResult {
    unsigned long exit_code = 0;
    std::string   out;            // 仅 capture_stdout
    std::string   err;            // 仅 capture_stderr
};

// 同步执行，等待结束。
WINPP_NODISCARD WINPP_API Result<ProcessResult> Run(const ProcessOptions& opts);

class WINPP_API Process {
public:
    Process() noexcept;
    Process(Process&& other) noexcept;
    Process& operator=(Process&& other) noexcept;
    Process(const Process&) = delete;
    Process& operator=(const Process&) = delete;
    ~Process();

    // 异步启动（不等待）。capture_stdout/stderr 仅对 Run() 生效。
    WINPP_NODISCARD static Result<Process> Spawn(const ProcessOptions& opts);

    bool   IsValid() const noexcept;
    HANDLE GetNative() const noexcept;

    // 等待结束并返回退出码。
    WINPP_NODISCARD Result<unsigned long> Wait() noexcept;

    void Kill(unsigned long exit_code = 1) noexcept;

    // Spawn 时捕获到的输出（Wait 之后可用）
    const std::string& GetCapturedStdout() const noexcept;
    const std::string& GetCapturedStderr() const noexcept;

private:
    HANDLE      m_hProcess;
    HANDLE      m_hThread;
    std::string m_strOut;
    std::string m_strErr;
};

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/process.inl>
#endif
