// 唯一实现源：进程与管道
#include <winpp/sys/process.hpp>
#include <winpp/core/check.hpp>
#include <winpp/core/string.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <string>
#include <thread>
#include <utility>

namespace winpp {
namespace detail {
struct InternalProcessHandle : InternalHandleBase {
    sys::process m_process;
    explicit InternalProcessHandle(sys::process&& p) : m_process(std::move(p)) {}
};
}  // namespace detail
namespace sys {
namespace detail {

struct pipe_pair {
    HANDLE read;
    HANDLE write;
};

WINPP_INLINE result<pipe_pair> make_pipe() {
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = nullptr;
    sa.bInheritHandle = TRUE;

    pipe_pair p;
    p.read = nullptr;
    p.write = nullptr;
    if (!::CreatePipe(&p.read, &p.write, &sa, 0)) return winpp::CaptureLastError("CreatePipe");
    if (!::SetHandleInformation(p.read, HANDLE_FLAG_INHERIT, 0)) {
        const DWORD err = ::GetLastError();
        ::CloseHandle(p.read);
        ::CloseHandle(p.write);
        if (err != 0) return winpp::error(static_cast<unsigned long>(err), "SetHandleInformation");
        return winpp::CaptureLastError("SetHandleInformation");
    }
    return p;
}

WINPP_INLINE String drain(HANDLE h) {
    String out;
    char buf[4096];
    DWORD n = 0;
    while (::ReadFile(h, buf, sizeof(buf), &n, nullptr) && n > 0) {
        out.append(buf, n);
    }
    return out;
}

WINPP_INLINE void close_quietly(HANDLE& h) noexcept {
    if (h != nullptr && h != INVALID_HANDLE_VALUE) {
        ::CloseHandle(h);
        h = nullptr;
    }
}

}  // namespace detail

WINPP_INLINE result<ProcessResult> run(const ProcessOptions& opts) {
    ProcessResult result;
    if (opts.command_line.empty()) return winpp::error(87u, "CreateProcessW");  // ERROR_INVALID_PARAMETER

    detail::pipe_pair out_pipe;
    out_pipe.read = nullptr;
    out_pipe.write = nullptr;
    detail::pipe_pair err_pipe;
    err_pipe.read = nullptr;
    err_pipe.write = nullptr;

    if (opts.capture_stdout) {
        auto pr = detail::make_pipe();
        if (!pr) return pr.error();
        out_pipe = pr.value();
    }
    if (opts.capture_stderr) {
        auto pr = detail::make_pipe();
        if (!pr) {
            // 第二个管道创建失败：回收第一个管道，避免泄漏。
            detail::close_quietly(out_pipe.read);
            detail::close_quietly(out_pipe.write);
            return pr.error();
        }
        err_pipe = pr.value();
    }

    std::wstring cmdline = winpp::ToWide(opts.command_line);
    std::wstring wdir = winpp::ToWide(opts.working_dir);

    STARTUPINFOW si;
    ::ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);

    if (out_pipe.write != nullptr || err_pipe.write != nullptr) {
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdInput = ::GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = out_pipe.write ? out_pipe.write : ::GetStdHandle(STD_OUTPUT_HANDLE);
        // 未捕获 stderr 时必须接回父进程的 STD_ERROR，不能复用 stdout 管道。
        si.hStdError = err_pipe.write ? err_pipe.write : ::GetStdHandle(STD_ERROR_HANDLE);
    }

    PROCESS_INFORMATION pi;
    ::ZeroMemory(&pi, sizeof(pi));

    // 仅在需要继承管道写端时开启句柄继承；不捕获输出时不继承任何句柄。
    const BOOL bInherit = (out_pipe.write != nullptr || err_pipe.write != nullptr) ? TRUE : FALSE;
    const BOOL Ok = ::CreateProcessW(
        nullptr,
        &cmdline[0],
        nullptr,
        nullptr,
        bInherit,
        CREATE_NO_WINDOW,
        nullptr,
        wdir.empty() ? nullptr : &wdir[0],
        &si,
        &pi);

    // 父进程不再需要写端，关掉后子进程退出时读端才能读到 EOF。
    detail::close_quietly(out_pipe.write);
    detail::close_quietly(err_pipe.write);

    if (!Ok) {
        detail::close_quietly(out_pipe.read);
        detail::close_quietly(err_pipe.read);
        return winpp::CaptureLastError("CreateProcessW");
    }

    // 两个管道各开一个线程读，避免子进程输出过多时互相阻塞。
    std::thread t_out;
    std::thread t_err;
    if (out_pipe.read != nullptr) {
        t_out = std::thread([&result, &out_pipe]() {
            result.out = detail::drain(out_pipe.read);
        });
    }
    if (err_pipe.read != nullptr) {
        t_err = std::thread([&result, &err_pipe]() {
            result.err = detail::drain(err_pipe.read);
        });
    }

    const DWORD waitMs = opts.timeout_ms == 0 ? INFINITE : static_cast<DWORD>(opts.timeout_ms);
    const DWORD waitRc = ::WaitForSingleObject(pi.hProcess, waitMs);
    const bool timedOut = (waitRc == WAIT_TIMEOUT);
    if (timedOut) {
        ::TerminateProcess(pi.hProcess, 1460u);  // ERROR_TIMEOUT
        ::WaitForSingleObject(pi.hProcess, INFINITE);
    }

    if (t_out.joinable()) t_out.join();
    if (t_err.joinable()) t_err.join();

    DWORD code = 0;
    ::GetExitCodeProcess(pi.hProcess, &code);
    result.exit_code = static_cast<unsigned long>(code);

    ::CloseHandle(pi.hThread);
    ::CloseHandle(pi.hProcess);
    detail::close_quietly(out_pipe.read);
    detail::close_quietly(err_pipe.read);

    if (timedOut) return winpp::error(1460u, "sys::run timeout");  // ERROR_TIMEOUT
    if (waitRc == WAIT_FAILED) return winpp::CaptureLastError("WaitForSingleObject");
    return result;
}

WINPP_INLINE process::process() noexcept : m_hProcess(nullptr), m_hThread(nullptr) {}

WINPP_INLINE process::process(process&& other) noexcept
    : m_hProcess(other.m_hProcess),
      m_hThread(other.m_hThread),
      m_strOut(std::move(other.m_strOut)),
      m_strErr(std::move(other.m_strErr)) {
    other.m_hProcess = nullptr;
    other.m_hThread = nullptr;
}

WINPP_INLINE process& process::operator=(process&& other) noexcept {
    if (this != &other) {
        if (m_hProcess != nullptr) ::CloseHandle(m_hProcess);
        if (m_hThread != nullptr) ::CloseHandle(m_hThread);
        m_hProcess = other.m_hProcess;
        m_hThread = other.m_hThread;
        m_strOut = std::move(other.m_strOut);
        m_strErr = std::move(other.m_strErr);
        other.m_hProcess = nullptr;
        other.m_hThread = nullptr;
    }
    return *this;
}

WINPP_INLINE process::~process() {
    if (m_hProcess != nullptr) ::CloseHandle(m_hProcess);
    if (m_hThread != nullptr) ::CloseHandle(m_hThread);
}

WINPP_INLINE bool process::IsValid() const noexcept { return m_hProcess != nullptr; }

WINPP_INLINE HANDLE process::GetNative() const noexcept { return m_hProcess; }

WINPP_INLINE result<handle> process::spawn(const ProcessOptions& opts) {
    if (opts.command_line.empty()) return winpp::error(87u, "CreateProcessW");  // ERROR_INVALID_PARAMETER
    std::wstring cmdline = winpp::ToWide(opts.command_line);
    std::wstring wdir = winpp::ToWide(opts.working_dir);

    STARTUPINFOW si;
    ::ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);

    PROCESS_INFORMATION pi;
    ::ZeroMemory(&pi, sizeof(pi));

    const BOOL Ok = ::CreateProcessW(nullptr, &cmdline[0], nullptr, nullptr, FALSE,
                                     CREATE_NO_WINDOW, nullptr,
                                     wdir.empty() ? nullptr : &wdir[0], &si, &pi);
    if (!Ok) return winpp::CaptureLastError("CreateProcessW");

    process p;
    p.m_hProcess = pi.hProcess;
    p.m_hThread = pi.hThread;
    return winpp::detail::makeHandle<winpp::detail::InternalProcessHandle>(
        winpp::HandleKind::process, std::move(p));
}

WINPP_INLINE result<unsigned long> process::wait() noexcept {
    if (m_hProcess == nullptr) return winpp::error(6u, "process::wait");
    ::WaitForSingleObject(m_hProcess, INFINITE);
    DWORD code = 0;
    if (!::GetExitCodeProcess(m_hProcess, &code)) return winpp::CaptureLastError("GetExitCodeProcess");
    return static_cast<unsigned long>(code);
}

WINPP_INLINE void process::kill(unsigned long exit_code) noexcept {
    if (m_hProcess != nullptr) ::TerminateProcess(m_hProcess, static_cast<UINT>(exit_code));
}

WINPP_INLINE const String& process::GetCapturedStdout() const noexcept { return m_strOut; }
WINPP_INLINE const String& process::GetCapturedStderr() const noexcept { return m_strErr; }

WINPP_INLINE result<unsigned long> wait(const handle& h) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::wait");
    return p->m_process.wait();
}

WINPP_INLINE result<void> kill(const handle& h, unsigned long exit_code) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::kill");
    p->m_process.kill(exit_code);
    return result<void>();
}

WINPP_INLINE result<String> GetCapturedStdout(const handle& h) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::GetCapturedStdout");
    return p->m_process.GetCapturedStdout();
}

WINPP_INLINE result<String> GetCapturedStderr(const handle& h) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::GetCapturedStderr");
    return p->m_process.GetCapturedStderr();
}

WINPP_INLINE result<HANDLE> GetNative(const handle& h) {
    std::shared_ptr<winpp::detail::InternalProcessHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalProcessHandle>(h, winpp::HandleKind::process);
    if (!p) return winpp::error(6u, "sys::GetNative");
    return p->m_process.GetNative();
}

}  // namespace sys
}  // namespace winpp
