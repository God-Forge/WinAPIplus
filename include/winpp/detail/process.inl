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
namespace sys {
namespace detail {

struct pipe_pair {
    HANDLE Read;
    HANDLE Write;
};

WINPP_INLINE Result<pipe_pair> make_pipe() {
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = nullptr;
    sa.bInheritHandle = TRUE;

    pipe_pair p;
    p.Read = nullptr;
    p.Write = nullptr;
    if (!::CreatePipe(&p.Read, &p.Write, &sa, 0)) return winpp::CaptureLastError("CreatePipe");
    ::SetHandleInformation(p.Read, HANDLE_FLAG_INHERIT, 0);
    return p;
}

WINPP_INLINE std::string drain(HANDLE h) {
    std::string out;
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

WINPP_INLINE Result<ProcessResult> Run(const ProcessOptions& opts) {
    ProcessResult result;

    detail::pipe_pair out_pipe;
    out_pipe.Read = nullptr;
    out_pipe.Write = nullptr;
    detail::pipe_pair err_pipe;
    err_pipe.Read = nullptr;
    err_pipe.Write = nullptr;

    if (opts.capture_stdout) {
        WINPP_TRY(p, detail::make_pipe());
        out_pipe = p;
    }
    if (opts.capture_stderr) {
        WINPP_TRY(p, detail::make_pipe());
        err_pipe = p;
    }

    std::wstring cmdline = winpp::ToWide(opts.command_line);
    std::wstring wdir = winpp::ToWide(opts.working_dir);

    STARTUPINFOW si;
    ::ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);

    if (out_pipe.Write != nullptr || err_pipe.Write != nullptr) {
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdInput = ::GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = out_pipe.Write ? out_pipe.Write : ::GetStdHandle(STD_OUTPUT_HANDLE);
        si.hStdError = err_pipe.Write
                           ? err_pipe.Write
                           : (out_pipe.Write ? out_pipe.Write : ::GetStdHandle(STD_ERROR_HANDLE));
    }

    PROCESS_INFORMATION pi;
    ::ZeroMemory(&pi, sizeof(pi));

    const BOOL Ok = ::CreateProcessW(
        nullptr,
        &cmdline[0],
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        wdir.empty() ? nullptr : &wdir[0],
        &si,
        &pi);

    // 父进程不再需要写端，关掉后子进程退出时读端才能读到 EOF。
    detail::close_quietly(out_pipe.Write);
    detail::close_quietly(err_pipe.Write);

    if (!Ok) {
        detail::close_quietly(out_pipe.Read);
        detail::close_quietly(err_pipe.Read);
        return winpp::CaptureLastError("CreateProcessW");
    }

    // 两个管道各开一个线程读，避免子进程输出过多时互相阻塞。
    std::thread t_out;
    std::thread t_err;
    if (out_pipe.Read != nullptr) {
        t_out = std::thread([&result, &out_pipe]() {
            result.out = detail::drain(out_pipe.Read);
        });
    }
    if (err_pipe.Read != nullptr) {
        t_err = std::thread([&result, &err_pipe]() {
            result.err = detail::drain(err_pipe.Read);
        });
    }

    ::WaitForSingleObject(pi.hProcess, INFINITE);

    if (t_out.joinable()) t_out.join();
    if (t_err.joinable()) t_err.join();

    DWORD code = 0;
    ::GetExitCodeProcess(pi.hProcess, &code);
    result.exit_code = static_cast<unsigned long>(code);

    ::CloseHandle(pi.hThread);
    ::CloseHandle(pi.hProcess);
    detail::close_quietly(out_pipe.Read);
    detail::close_quietly(err_pipe.Read);

    return result;
}

WINPP_INLINE Process::Process() noexcept : m_hProcess(nullptr), m_hThread(nullptr) {}

WINPP_INLINE Process::Process(Process&& other) noexcept
    : m_hProcess(other.m_hProcess),
      m_hThread(other.m_hThread),
      m_strOut(std::move(other.m_strOut)),
      m_strErr(std::move(other.m_strErr)) {
    other.m_hProcess = nullptr;
    other.m_hThread = nullptr;
}

WINPP_INLINE Process& Process::operator=(Process&& other) noexcept {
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

WINPP_INLINE Process::~Process() {
    if (m_hProcess != nullptr) ::CloseHandle(m_hProcess);
    if (m_hThread != nullptr) ::CloseHandle(m_hThread);
}

WINPP_INLINE bool Process::IsValid() const noexcept { return m_hProcess != nullptr; }

WINPP_INLINE HANDLE Process::GetNative() const noexcept { return m_hProcess; }

WINPP_INLINE Result<Process> Process::Spawn(const ProcessOptions& opts) {
    std::wstring cmdline = winpp::ToWide(opts.command_line);
    std::wstring wdir = winpp::ToWide(opts.working_dir);

    STARTUPINFOW si;
    ::ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);

    PROCESS_INFORMATION pi;
    ::ZeroMemory(&pi, sizeof(pi));

    const BOOL Ok = ::CreateProcessW(nullptr, &cmdline[0], nullptr, nullptr, TRUE,
                                     CREATE_NO_WINDOW, nullptr,
                                     wdir.empty() ? nullptr : &wdir[0], &si, &pi);
    if (!Ok) return winpp::CaptureLastError("CreateProcessW");

    Process p;
    p.m_hProcess = pi.hProcess;
    p.m_hThread = pi.hThread;
    return p;
}

WINPP_INLINE Result<unsigned long> Process::Wait() noexcept {
    if (m_hProcess == nullptr) return winpp::Error(6u, "Process::Wait");
    ::WaitForSingleObject(m_hProcess, INFINITE);
    DWORD code = 0;
    if (!::GetExitCodeProcess(m_hProcess, &code)) return winpp::CaptureLastError("GetExitCodeProcess");
    return static_cast<unsigned long>(code);
}

WINPP_INLINE void Process::Kill(unsigned long exit_code) noexcept {
    if (m_hProcess != nullptr) ::TerminateProcess(m_hProcess, static_cast<UINT>(exit_code));
}

WINPP_INLINE const std::string& Process::GetCapturedStdout() const noexcept { return m_strOut; }
WINPP_INLINE const std::string& Process::GetCapturedStderr() const noexcept { return m_strErr; }

}  // namespace sys
}  // namespace winpp
