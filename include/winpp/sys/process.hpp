// WinAPI++ 进程
//
// 设计要点（见 Plan0 §6.6）：
//   - run() 同步执行并可选捕获 stdout / stderr。
//   - spawn() 异步启动，可 wait / kill。
//   - 命令行一律 UTF-8，内部转 UTF-16。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>
#include <winpp/core/string.hpp>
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
    unsigned long timeout_ms = 0;  // 0 = 不超时；超时后终止子进程并返回 1460 (ERROR_TIMEOUT)
};

struct ProcessResult {
    unsigned long exit_code = 0;
    String        out;            // 仅 capture_stdout
    String        err;            // 仅 capture_stderr
};

// 同步执行，等待结束。
WINPP_NODISCARD WINPP_API result<ProcessResult> run(const ProcessOptions& opts);

class WINPP_API process {
public:
    process() noexcept;
    process(process&& other) noexcept;
    process& operator=(process&& other) noexcept;
    process(const process&) = delete;
    process& operator=(const process&) = delete;
    ~process();

    // 异步启动（不等待）。capture_stdout/stderr 仅对 run() 生效。
    // 返回统一句柄：Handle.kind == HandleKind::process。
    WINPP_NODISCARD static result<handle> spawn(const ProcessOptions& opts);

    bool   IsValid() const noexcept;
    HANDLE GetNative() const noexcept;

    // 等待结束并返回退出码。
    WINPP_NODISCARD result<unsigned long> wait() noexcept;

    void kill(unsigned long exit_code = 1) noexcept;

    // spawn 时捕获到的输出（wait 之后可用）
    const String& GetCapturedStdout() const noexcept;
    const String& GetCapturedStderr() const noexcept;

private:
    HANDLE      m_hProcess;
    HANDLE      m_hThread;
    String m_strOut;
    String m_strErr;
};

// ---- 进程句柄操作（自由函数；第一参数为 HandleKind::process 的 handle）----
WINPP_NODISCARD WINPP_API result<unsigned long> wait(const handle& p);
WINPP_NODISCARD WINPP_API result<void> kill(const handle& p, unsigned long exit_code = 1);
WINPP_NODISCARD WINPP_API result<String> GetCapturedStdout(const handle& p);
WINPP_NODISCARD WINPP_API result<String> GetCapturedStderr(const handle& p);
WINPP_NODISCARD WINPP_API result<HANDLE> GetNative(const handle& p);

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/process.inl>
#endif
