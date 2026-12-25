// 唯一实现源：同/异步文件/控制台 IO 流（全部 inline，三形态共用）
#include <winpp/io/stream.hpp>
#include <winpp/fs/file.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <new>
#include <thread>
#include <utility>
#include <vector>

namespace winpp {
namespace detail {

// 控制台标准句柄：不拥有、不关闭进程标准句柄（stdin/stdout/stderr）。
struct InternalConsoleHandle : InternalHandleBase {
    enum class Direction {
        input,
        output,
        error
    };

    HANDLE    m_h;
    Direction m_direction;

    InternalConsoleHandle(HANDLE h, Direction direction) noexcept
        : m_h(h), m_direction(direction) {}

    bool IsAlive() const noexcept override {
        return m_h != nullptr && m_h != INVALID_HANDLE_VALUE;
    }
};

}  // namespace detail

namespace io {
namespace detail {

// ---------------------------------------------------------------------------
// 全局 IO 线程池：惰性创建、进程级泄漏单例（线程阻塞在条件变量上直到进程结束）
// ---------------------------------------------------------------------------
class ThreadPool {
public:
    static ThreadPool& Instance() {
        static ThreadPool* instance = new ThreadPool();
        return *instance;
    }

    void Post(std::function<void()> job) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_jobs.push_back(std::move(job));
        m_cv.notify_one();
    }

private:
    ThreadPool() : m_stop(false) {
        unsigned int count = std::thread::hardware_concurrency();
        if (count < 4u) count = 4u;
        if (count > 16u) count = 16u;
        for (unsigned int i = 0; i < count; ++i) {
            std::thread([this]() { Worker(); }).detach();
        }
    }

    void Worker() {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                m_cv.wait(lock, [this]() { return m_stop || !m_jobs.empty(); });
                if (m_stop && m_jobs.empty()) return;
                job = std::move(m_jobs.front());
                m_jobs.pop_front();
            }
            try {
                job();
            } catch (...) {
                // 任务正常路径自行完成 TaskState；此处仅防线程意外终止。
            }
        }
    }

    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::deque<std::function<void()> > m_jobs;
    bool m_stop;
};

// ---------------------------------------------------------------------------
// 每流串行队列：同一流的异步操作 FIFO 执行，由线程池驱动（无每流常驻线程）
// ---------------------------------------------------------------------------
class SerialQueue : public std::enable_shared_from_this<SerialQueue> {
public:
    void Enqueue(std::function<void()> job) {
        bool start = false;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_jobs.push_back(std::move(job));
            if (!m_running) {
                m_running = true;
                start = true;
            }
        }
        if (start) {
            std::shared_ptr<SerialQueue> self = shared_from_this();
            ThreadPool::Instance().Post([self]() { self->Drain(); });
        }
    }

private:
    void Drain() {
        for (;;) {
            std::function<void()> job;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if (m_jobs.empty()) {
                    m_running = false;
                    return;
                }
                job = std::move(m_jobs.front());
                m_jobs.pop_front();
            }
            try {
                job();
            } catch (...) {
                // 同 ThreadPool：防线程终止；任务正常路径自行完成。
            }
        }
    }

    std::mutex m_mutex;
    std::deque<std::function<void()> > m_jobs;
    bool m_running = false;
};

// ---------------------------------------------------------------------------
// Win32 读写基础
// ---------------------------------------------------------------------------
inline bool IsInvalidHandle(HANDLE h) noexcept {
    return h == nullptr || h == INVALID_HANDLE_VALUE;
}

inline winpp::error ErrorFromCode(DWORD code, const char* context) {
    if (code == 0) {
        return winpp::MakeError(winpp::WinPPErrorCode::lastErrorUnavailable, context);
    }
    return winpp::error(static_cast<unsigned long>(code), context);
}

inline result<std::size_t> ReadFileSome(HANDLE h, void* buffer, std::size_t size,
                                        const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (size == 0) return static_cast<std::size_t>(0);
    if (buffer == nullptr) return winpp::error(87u, context);

    const std::size_t maxChunk = static_cast<std::size_t>(0xFFFFFFFFu);
    const DWORD want = static_cast<DWORD>(size > maxChunk ? maxChunk : size);
    DWORD got = 0;
    if (!::ReadFile(h, buffer, want, &got, nullptr)) {
        const DWORD err = ::GetLastError();
        if (err == ERROR_BROKEN_PIPE || err == ERROR_HANDLE_EOF) {
            return static_cast<std::size_t>(0);  // 管道/文件 EOF
        }
        return ErrorFromCode(err, context);
    }
    return static_cast<std::size_t>(got);
}

inline result<std::size_t> WriteFileSome(HANDLE h, const void* data, std::size_t size,
                                         const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (size == 0) return static_cast<std::size_t>(0);
    if (data == nullptr) return winpp::error(87u, context);

    const std::size_t maxChunk = static_cast<std::size_t>(0xFFFFFFFFu);
    const DWORD want = static_cast<DWORD>(size > maxChunk ? maxChunk : size);
    DWORD wrote = 0;
    if (!::WriteFile(h, data, want, &wrote, nullptr)) {
        return ErrorFromCode(::GetLastError(), context);
    }
    return static_cast<std::size_t>(wrote);
}

inline result<void> FlushFileSome(HANDLE h, const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (!::FlushFileBuffers(h)) return ErrorFromCode(::GetLastError(), context);
    return result<void>();
}

inline result<std::vector<unsigned char> > ReadVectorSync(HANDLE h, std::size_t maxBytes,
                                                          const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (maxBytes == 0) return std::vector<unsigned char>();

    std::vector<unsigned char> buf(maxBytes);
    result<std::size_t> r = ReadFileSome(h, buf.data(), maxBytes, context);
    if (!r) return r.error();
    buf.resize(static_cast<std::size_t>(r.value()));
    return result<std::vector<unsigned char> >(std::move(buf));
}

inline result<std::vector<unsigned char> > ReadAllSync(HANDLE h, const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);

    std::vector<unsigned char> out;
    unsigned char chunk[16384];
    for (;;) {
        result<std::size_t> r = ReadFileSome(h, chunk, sizeof(chunk), context);
        if (!r) return r.error();
        if (r.value() == 0) break;
        out.insert(out.end(), chunk, chunk + r.value());
    }
    return result<std::vector<unsigned char> >(std::move(out));
}

inline result<void> WriteAllSync(HANDLE h, const void* data, std::size_t size,
                                 const char* context) {
    if (IsInvalidHandle(h)) return winpp::error(6u, context);
    if (size == 0) return result<void>();
    if (data == nullptr) return winpp::error(87u, context);

    const unsigned char* p = static_cast<const unsigned char*>(data);
    std::size_t left = size;
    while (left > 0) {
        result<std::size_t> r = WriteFileSome(h, p, left, context);
        if (!r) return r.error();
        if (r.value() == 0) return winpp::error(29u, context);  // ERROR_WRITE_FAULT
        p += r.value();
        left -= r.value();
    }
    return result<void>();
}

inline std::vector<unsigned char> CopyBytes(StringView text) {
    std::vector<unsigned char> data;
    if (!text.empty() && text.data() != nullptr) {
        const unsigned char* p = reinterpret_cast<const unsigned char*>(text.data());
        data.assign(p, p + text.size());
    }
    return data;
}

// ---------------------------------------------------------------------------
// 异步操作构造器：任务持有 handle 副本保活，完成 TaskState
// ---------------------------------------------------------------------------
inline IoTask<std::size_t> EnqueueReadSome(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, void* buffer, std::size_t size, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(6u, context)));
    }
    if (size == 0) return MakeReadyTask<std::size_t>(result<std::size_t>(static_cast<std::size_t>(0)));
    if (buffer == nullptr) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(87u, context)));
    }

    std::shared_ptr<TaskState<std::size_t> > core = std::make_shared<TaskState<std::size_t> >();
    queue->Enqueue([core, keeper, h, buffer, size, context]() {
        (void)keeper;
        core->Complete(ReadFileSome(h, buffer, size, context));
    });
    return IoTask<std::size_t>(core);
}

inline IoTask<std::vector<unsigned char> > EnqueueReadVector(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, std::size_t maxBytes, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, context)));
    }
    if (maxBytes == 0) {
        return MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(std::vector<unsigned char>()));
    }

    std::shared_ptr<TaskState<std::vector<unsigned char> > > core =
        std::make_shared<TaskState<std::vector<unsigned char> > >();
    std::shared_ptr<std::vector<unsigned char> > buf =
        std::make_shared<std::vector<unsigned char> >(maxBytes);
    queue->Enqueue([core, buf, keeper, h, maxBytes, context]() {
        (void)keeper;
        try {
            result<std::size_t> r = ReadFileSome(h, buf->data(), maxBytes, context);
            if (!r) {
                core->Complete(result<std::vector<unsigned char> >(r.error()));
                return;
            }
            buf->resize(static_cast<std::size_t>(r.value()));
            core->Complete(result<std::vector<unsigned char> >(std::move(*buf)));
        } catch (...) {
            core->Complete(result<std::vector<unsigned char> >(winpp::error(8u, context)));
        }
    });
    return IoTask<std::vector<unsigned char> >(core);
}

inline IoTask<std::vector<unsigned char> > EnqueueReadAll(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, context)));
    }

    std::shared_ptr<TaskState<std::vector<unsigned char> > > core =
        std::make_shared<TaskState<std::vector<unsigned char> > >();
    queue->Enqueue([core, keeper, h, context]() {
        (void)keeper;
        try {
            result<std::vector<unsigned char> > r = ReadAllSync(h, context);
            core->Complete(std::move(r));
        } catch (...) {
            core->Complete(result<std::vector<unsigned char> >(winpp::error(8u, context)));
        }
    });
    return IoTask<std::vector<unsigned char> >(core);
}

inline IoTask<std::size_t> EnqueueWriteRaw(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, const void* data, std::size_t size, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(6u, context)));
    }
    if (size == 0) return MakeReadyTask<std::size_t>(result<std::size_t>(static_cast<std::size_t>(0)));
    if (data == nullptr) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(87u, context)));
    }

    std::shared_ptr<TaskState<std::size_t> > core = std::make_shared<TaskState<std::size_t> >();
    queue->Enqueue([core, keeper, h, data, size, context]() {
        (void)keeper;
        core->Complete(WriteFileSome(h, data, size, context));
    });
    return IoTask<std::size_t>(core);
}

inline IoTask<std::size_t> EnqueueWriteVector(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, std::vector<unsigned char>&& data, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<std::size_t>(result<std::size_t>(winpp::error(6u, context)));
    }
    if (data.empty()) return MakeReadyTask<std::size_t>(result<std::size_t>(static_cast<std::size_t>(0)));

    std::shared_ptr<TaskState<std::size_t> > core = std::make_shared<TaskState<std::size_t> >();
    std::shared_ptr<std::vector<unsigned char> > buf =
        std::make_shared<std::vector<unsigned char> >(std::move(data));
    queue->Enqueue([core, buf, keeper, h, context]() {
        (void)keeper;
        try {
            core->Complete(WriteFileSome(h, buf->data(), buf->size(), context));
        } catch (...) {
            core->Complete(result<std::size_t>(winpp::error(8u, context)));
        }
    });
    return IoTask<std::size_t>(core);
}

inline IoTask<void> EnqueueWriteAll(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, std::vector<unsigned char>&& data, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<void>(result<void>(winpp::error(6u, context)));
    }
    if (data.empty()) return MakeReadyTask<void>(result<void>());

    std::shared_ptr<TaskState<void> > core = std::make_shared<TaskState<void> >();
    std::shared_ptr<std::vector<unsigned char> > buf =
        std::make_shared<std::vector<unsigned char> >(std::move(data));
    queue->Enqueue([core, buf, keeper, h, context]() {
        (void)keeper;
        try {
            result<void> r = WriteAllSync(h, buf->data(), buf->size(), context);
            core->Complete(std::move(r));
        } catch (...) {
            core->Complete(result<void>(winpp::error(8u, context)));
        }
    });
    return IoTask<void>(core);
}

inline IoTask<void> EnqueueFlush(
    const std::shared_ptr<SerialQueue>& queue, const winpp::handle& keeper,
    HANDLE h, bool console, const char* context) {
    if (!queue || IsInvalidHandle(h)) {
        return MakeReadyTask<void>(result<void>(winpp::error(6u, context)));
    }

    std::shared_ptr<TaskState<void> > core = std::make_shared<TaskState<void> >();
    queue->Enqueue([core, keeper, h, console, context]() {
        (void)keeper;
        if (console) {
            core->Complete(result<void>());
            return;
        }
        core->Complete(FlushFileSome(h, context));
    });
    return IoTask<void>(core);
}

// 队列屏障：等待调用前已提交到该 SerialQueue 的所有任务完成，不产生 I/O。
inline result<void> FlushQueue(const std::shared_ptr<SerialQueue>& queue,
                               const char* context) {
    if (!queue) return winpp::error(6u, context);

    std::shared_ptr<TaskState<void> > core = std::make_shared<TaskState<void> >();
    queue->Enqueue([core]() {
        core->Complete(result<void>());
    });
    return IoTask<void>(core).Wait();
}

}  // namespace detail

// ---------------------------------------------------------------------------
// Stream 基类与 InStream / OutStream 冻结 API 实现
// ---------------------------------------------------------------------------
inline Stream::Stream() noexcept : m_handle(), m_hNative(nullptr), m_valid(false) {}
inline Stream::~Stream() {}
inline bool Stream::IsValid() const noexcept {
    return m_valid && !detail::IsInvalidHandle(m_hNative) && winpp::IsValid(m_handle);
}
inline result<void> Stream::FlushPendingImpl() {
    return result<void>();
}
inline result<void> Stream::flush() {
    if (!IsValid()) return winpp::error(6u, "io::Stream::flush");
    return FlushPendingImpl();
}

inline InStream::InStream() noexcept : Stream() {}
inline InStream::~InStream() {}
inline OutStream::OutStream() noexcept : Stream() {}
inline OutStream::~OutStream() {}

inline result<std::size_t> InStream::Read(void* buffer, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::InStream::Read");
    if (size == 0) return static_cast<std::size_t>(0);
    if (buffer == nullptr) return winpp::error(87u, "io::InStream::Read");
    return ReadSome(buffer, size);
}

inline result<std::vector<unsigned char> > InStream::Read(std::size_t maxBytes) {
    if (!IsValid()) return winpp::error(6u, "io::InStream::Read");
    if (maxBytes == 0) return std::vector<unsigned char>();

    std::vector<unsigned char> buf(maxBytes);
    result<std::size_t> r = ReadSome(buf.data(), maxBytes);
    if (!r) return r.error();
    buf.resize(static_cast<std::size_t>(r.value()));
    return result<std::vector<unsigned char> >(std::move(buf));
}

inline result<std::vector<unsigned char> > InStream::ReadAll() {
    if (!IsValid()) return winpp::error(6u, "io::InStream::ReadAll");

    std::vector<unsigned char> out;
    unsigned char chunk[16384];
    for (;;) {
        result<std::size_t> r = ReadSome(chunk, sizeof(chunk));
        if (!r) return r.error();
        if (r.value() == 0) break;
        out.insert(out.end(), chunk, chunk + r.value());
    }
    return result<std::vector<unsigned char> >(std::move(out));
}

inline IoTask<std::vector<unsigned char> > InStream::ReadAsync(std::size_t maxBytes) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::InStream::ReadAsync")));
    }
    return ReadAsyncImpl(maxBytes);
}

inline IoTask<std::vector<unsigned char> > InStream::ReadAllAsync() {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::InStream::ReadAllAsync")));
    }
    return ReadAllAsyncImpl();
}

inline result<std::size_t> OutStream::Write(const void* data, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::OutStream::Write");
    if (size == 0) return static_cast<std::size_t>(0);
    if (data == nullptr) return winpp::error(87u, "io::OutStream::Write");
    return WriteSome(data, size);
}

inline result<std::size_t> OutStream::Write(StringView text) {
    return Write(text.data(), text.size());
}

inline result<void> OutStream::WriteAll(const void* data, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::OutStream::WriteAll");
    if (size == 0) return result<void>();
    if (data == nullptr) return winpp::error(87u, "io::OutStream::WriteAll");

    const unsigned char* p = static_cast<const unsigned char*>(data);
    std::size_t left = size;
    while (left > 0) {
        result<std::size_t> r = WriteSome(p, left);
        if (!r) return r.error();
        if (r.value() == 0) return winpp::error(29u, "io::OutStream::WriteAll");  // ERROR_WRITE_FAULT
        p += r.value();
        left -= r.value();
    }
    return result<void>();
}

inline result<void> OutStream::WriteAll(StringView text) {
    return WriteAll(text.data(), text.size());
}

inline result<void> OutStream::Flush() {
    if (!IsValid()) return winpp::error(6u, "io::OutStream::Flush");
    return FlushImpl();
}

inline IoTask<std::size_t> OutStream::WriteAsync(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::OutStream::WriteAsync")));
    }
    return WriteAsyncImpl(std::move(data));
}

inline IoTask<std::size_t> OutStream::WriteAsync(StringView text) {
    return WriteAsync(detail::CopyBytes(text));
}

inline IoTask<void> OutStream::WriteAllAsync(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(result<void>(winpp::error(6u, "io::OutStream::WriteAllAsync")));
    }
    return WriteAllAsyncImpl(std::move(data));
}

inline IoTask<void> OutStream::WriteAllAsync(StringView text) {
    return WriteAllAsync(detail::CopyBytes(text));
}

inline IoTask<void> OutStream::FlushAsync() {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(result<void>(winpp::error(6u, "io::OutStream::FlushAsync")));
    }
    return FlushAsyncImpl();
}

// ---------------------------------------------------------------------------
// File / Console 中间层构造
// ---------------------------------------------------------------------------
inline FileInStream::FileInStream(const winpp::handle& file) : InStream() {
    if (!winpp::IsValid(file) || file.kind != winpp::HandleKind::file) return;
    result<HANDLE> native = winpp::fs::GetNative(file);
    if (!native) return;
    if (detail::IsInvalidHandle(native.value())) return;
    m_handle = file;
    m_hNative = native.value();
    m_valid = true;
}

inline ConsoleInStream::ConsoleInStream(const winpp::handle& console) : InStream() {
    if (!winpp::IsValid(console) || console.kind != winpp::HandleKind::console) return;
    std::shared_ptr<winpp::detail::InternalConsoleHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalConsoleHandle>(
            console, winpp::HandleKind::console);
    if (!p || p->m_direction != winpp::detail::InternalConsoleHandle::Direction::input) return;
    if (detail::IsInvalidHandle(p->m_h)) return;
    m_handle = console;
    m_hNative = p->m_h;
    m_valid = true;
}

inline FileOutStream::FileOutStream(const winpp::handle& file) : OutStream() {
    if (!winpp::IsValid(file) || file.kind != winpp::HandleKind::file) return;
    result<HANDLE> native = winpp::fs::GetNative(file);
    if (!native) return;
    if (detail::IsInvalidHandle(native.value())) return;
    m_handle = file;
    m_hNative = native.value();
    m_valid = true;
}

inline ConsoleOutStream::ConsoleOutStream(const winpp::handle& console) : OutStream() {
    if (!winpp::IsValid(console) || console.kind != winpp::HandleKind::console) return;
    std::shared_ptr<winpp::detail::InternalConsoleHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalConsoleHandle>(
            console, winpp::HandleKind::console);
    if (!p) return;
    if (p->m_direction != winpp::detail::InternalConsoleHandle::Direction::output &&
        p->m_direction != winpp::detail::InternalConsoleHandle::Direction::error) return;
    if (detail::IsInvalidHandle(p->m_h)) return;
    m_handle = console;
    m_hNative = p->m_h;
    m_valid = true;
}

// ---------------------------------------------------------------------------
// SyncFileInStream / AsyncFileInStream
// ---------------------------------------------------------------------------
inline SyncFileInStream::SyncFileInStream(const winpp::handle& file) : FileInStream(file) {}

inline result<std::size_t> SyncFileInStream::ReadSome(void* buffer, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::SyncFileInStream::Read");
    return detail::ReadFileSome(m_hNative, buffer, size, "io::SyncFileInStream::Read");
}

inline IoTask<std::vector<unsigned char> > SyncFileInStream::ReadAsyncImpl(std::size_t maxBytes) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::SyncFileInStream::ReadAsync")));
    }
    return detail::MakeReadyTask<std::vector<unsigned char> >(
        detail::ReadVectorSync(m_hNative, maxBytes, "io::SyncFileInStream::ReadAsync"));
}

inline IoTask<std::vector<unsigned char> > SyncFileInStream::ReadAllAsyncImpl() {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::SyncFileInStream::ReadAllAsync")));
    }
    return detail::MakeReadyTask<std::vector<unsigned char> >(
        detail::ReadAllSync(m_hNative, "io::SyncFileInStream::ReadAllAsync"));
}

inline AsyncFileInStream::AsyncFileInStream(const winpp::handle& file) : FileInStream(file) {
    if (m_valid) m_queue = std::make_shared<detail::SerialQueue>();
}

inline result<std::size_t> AsyncFileInStream::ReadSome(void* buffer, std::size_t size) {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncFileInStream::Read");
    return detail::EnqueueReadSome(m_queue, m_handle, m_hNative, buffer, size,
                                   "io::AsyncFileInStream::Read").Wait();
}

inline IoTask<std::vector<unsigned char> > AsyncFileInStream::ReadAsyncImpl(std::size_t maxBytes) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::AsyncFileInStream::ReadAsync")));
    }
    return detail::EnqueueReadVector(m_queue, m_handle, m_hNative, maxBytes,
                                     "io::AsyncFileInStream::ReadAsync");
}

inline IoTask<std::vector<unsigned char> > AsyncFileInStream::ReadAllAsyncImpl() {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::AsyncFileInStream::ReadAllAsync")));
    }
    return detail::EnqueueReadAll(m_queue, m_handle, m_hNative,
                                  "io::AsyncFileInStream::ReadAllAsync");
}

inline result<void> AsyncFileInStream::FlushPendingImpl() {
    if (!m_queue) return winpp::error(6u, "io::AsyncFileInStream::flush");
    return detail::FlushQueue(m_queue, "io::AsyncFileInStream::flush");
}

// ---------------------------------------------------------------------------
// SyncConsoleInStream / AsyncConsoleInStream
// ---------------------------------------------------------------------------
inline SyncConsoleInStream::SyncConsoleInStream(const winpp::handle& console) : ConsoleInStream(console) {}

inline result<std::size_t> SyncConsoleInStream::ReadSome(void* buffer, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::SyncConsoleInStream::Read");
    return detail::ReadFileSome(m_hNative, buffer, size, "io::SyncConsoleInStream::Read");
}

inline IoTask<std::vector<unsigned char> > SyncConsoleInStream::ReadAsyncImpl(std::size_t maxBytes) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::SyncConsoleInStream::ReadAsync")));
    }
    return detail::MakeReadyTask<std::vector<unsigned char> >(
        detail::ReadVectorSync(m_hNative, maxBytes, "io::SyncConsoleInStream::ReadAsync"));
}

inline IoTask<std::vector<unsigned char> > SyncConsoleInStream::ReadAllAsyncImpl() {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::SyncConsoleInStream::ReadAllAsync")));
    }
    return detail::MakeReadyTask<std::vector<unsigned char> >(
        detail::ReadAllSync(m_hNative, "io::SyncConsoleInStream::ReadAllAsync"));
}

inline AsyncConsoleInStream::AsyncConsoleInStream(const winpp::handle& console) : ConsoleInStream(console) {
    if (m_valid) m_queue = std::make_shared<detail::SerialQueue>();
}

inline result<std::size_t> AsyncConsoleInStream::ReadSome(void* buffer, std::size_t size) {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncConsoleInStream::Read");
    return detail::EnqueueReadSome(m_queue, m_handle, m_hNative, buffer, size,
                                   "io::AsyncConsoleInStream::Read").Wait();
}

inline IoTask<std::vector<unsigned char> > AsyncConsoleInStream::ReadAsyncImpl(std::size_t maxBytes) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::AsyncConsoleInStream::ReadAsync")));
    }
    return detail::EnqueueReadVector(m_queue, m_handle, m_hNative, maxBytes,
                                     "io::AsyncConsoleInStream::ReadAsync");
}

inline IoTask<std::vector<unsigned char> > AsyncConsoleInStream::ReadAllAsyncImpl() {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::vector<unsigned char> >(
            result<std::vector<unsigned char> >(winpp::error(6u, "io::AsyncConsoleInStream::ReadAllAsync")));
    }
    return detail::EnqueueReadAll(m_queue, m_handle, m_hNative,
                                  "io::AsyncConsoleInStream::ReadAllAsync");
}

inline result<void> AsyncConsoleInStream::FlushPendingImpl() {
    if (!m_queue) return winpp::error(6u, "io::AsyncConsoleInStream::flush");
    return detail::FlushQueue(m_queue, "io::AsyncConsoleInStream::flush");
}

// ---------------------------------------------------------------------------
// SyncFileOutStream
// ---------------------------------------------------------------------------
inline SyncFileOutStream::SyncFileOutStream(const winpp::handle& file) : FileOutStream(file) {}

inline result<std::size_t> SyncFileOutStream::WriteSome(const void* data, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::SyncFileOutStream::Write");
    return detail::WriteFileSome(m_hNative, data, size, "io::SyncFileOutStream::Write");
}

inline result<void> SyncFileOutStream::FlushImpl() {
    if (!IsValid()) return winpp::error(6u, "io::SyncFileOutStream::Flush");
    return detail::FlushFileSome(m_hNative, "io::SyncFileOutStream::Flush");
}

inline IoTask<std::size_t> SyncFileOutStream::WriteAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::SyncFileOutStream::WriteAsync")));
    }
    return detail::MakeReadyTask<std::size_t>(
        detail::WriteFileSome(m_hNative, data.empty() ? nullptr : data.data(), data.size(),
                              "io::SyncFileOutStream::WriteAsync"));
}

inline IoTask<void> SyncFileOutStream::WriteAllAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::SyncFileOutStream::WriteAllAsync")));
    }
    return detail::MakeReadyTask<void>(
        detail::WriteAllSync(m_hNative, data.empty() ? nullptr : data.data(), data.size(),
                             "io::SyncFileOutStream::WriteAllAsync"));
}

inline IoTask<void> SyncFileOutStream::FlushAsyncImpl() {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::SyncFileOutStream::FlushAsync")));
    }
    return detail::MakeReadyTask<void>(
        detail::FlushFileSome(m_hNative, "io::SyncFileOutStream::FlushAsync"));
}

// ---------------------------------------------------------------------------
// AsyncFileOutStream
// ---------------------------------------------------------------------------
inline AsyncFileOutStream::AsyncFileOutStream(const winpp::handle& file) : FileOutStream(file) {
    if (m_valid) m_queue = std::make_shared<detail::SerialQueue>();
}

inline result<std::size_t> AsyncFileOutStream::WriteSome(const void* data, std::size_t size) {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncFileOutStream::Write");
    return detail::EnqueueWriteRaw(m_queue, m_handle, m_hNative, data, size,
                                   "io::AsyncFileOutStream::Write").Wait();
}

inline result<void> AsyncFileOutStream::FlushImpl() {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncFileOutStream::Flush");
    return detail::EnqueueFlush(m_queue, m_handle, m_hNative, false,
                                "io::AsyncFileOutStream::Flush").Wait();
}

inline IoTask<std::size_t> AsyncFileOutStream::WriteAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::AsyncFileOutStream::WriteAsync")));
    }
    return detail::EnqueueWriteVector(m_queue, m_handle, m_hNative, std::move(data),
                                      "io::AsyncFileOutStream::WriteAsync");
}

inline IoTask<void> AsyncFileOutStream::WriteAllAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::AsyncFileOutStream::WriteAllAsync")));
    }
    return detail::EnqueueWriteAll(m_queue, m_handle, m_hNative, std::move(data),
                                   "io::AsyncFileOutStream::WriteAllAsync");
}

inline IoTask<void> AsyncFileOutStream::FlushAsyncImpl() {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::AsyncFileOutStream::FlushAsync")));
    }
    return detail::EnqueueFlush(m_queue, m_handle, m_hNative, false,
                                "io::AsyncFileOutStream::FlushAsync");
}

inline result<void> AsyncFileOutStream::FlushPendingImpl() {
    if (!m_queue) return winpp::error(6u, "io::AsyncFileOutStream::flush");
    return detail::FlushQueue(m_queue, "io::AsyncFileOutStream::flush");
}

// ---------------------------------------------------------------------------
// SyncConsoleOutStream
// ---------------------------------------------------------------------------
inline SyncConsoleOutStream::SyncConsoleOutStream(const winpp::handle& console) : ConsoleOutStream(console) {}

inline result<std::size_t> SyncConsoleOutStream::WriteSome(const void* data, std::size_t size) {
    if (!IsValid()) return winpp::error(6u, "io::SyncConsoleOutStream::Write");
    return detail::WriteFileSome(m_hNative, data, size, "io::SyncConsoleOutStream::Write");
}

inline result<void> SyncConsoleOutStream::FlushImpl() {
    if (!IsValid()) return winpp::error(6u, "io::SyncConsoleOutStream::Flush");
    return result<void>();  // 控制台输出无用户态缓冲
}

inline IoTask<std::size_t> SyncConsoleOutStream::WriteAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::SyncConsoleOutStream::WriteAsync")));
    }
    return detail::MakeReadyTask<std::size_t>(
        detail::WriteFileSome(m_hNative, data.empty() ? nullptr : data.data(), data.size(),
                              "io::SyncConsoleOutStream::WriteAsync"));
}

inline IoTask<void> SyncConsoleOutStream::WriteAllAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::SyncConsoleOutStream::WriteAllAsync")));
    }
    return detail::MakeReadyTask<void>(
        detail::WriteAllSync(m_hNative, data.empty() ? nullptr : data.data(), data.size(),
                             "io::SyncConsoleOutStream::WriteAllAsync"));
}

inline IoTask<void> SyncConsoleOutStream::FlushAsyncImpl() {
    if (!IsValid()) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::SyncConsoleOutStream::FlushAsync")));
    }
    return detail::MakeReadyTask<void>(result<void>());
}

// ---------------------------------------------------------------------------
// AsyncConsoleOutStream
// ---------------------------------------------------------------------------
inline AsyncConsoleOutStream::AsyncConsoleOutStream(const winpp::handle& console) : ConsoleOutStream(console) {
    if (m_valid) m_queue = std::make_shared<detail::SerialQueue>();
}

inline result<std::size_t> AsyncConsoleOutStream::WriteSome(const void* data, std::size_t size) {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncConsoleOutStream::Write");
    return detail::EnqueueWriteRaw(m_queue, m_handle, m_hNative, data, size,
                                   "io::AsyncConsoleOutStream::Write").Wait();
}

inline result<void> AsyncConsoleOutStream::FlushImpl() {
    if (!IsValid() || !m_queue) return winpp::error(6u, "io::AsyncConsoleOutStream::Flush");
    return detail::EnqueueFlush(m_queue, m_handle, m_hNative, true,
                                "io::AsyncConsoleOutStream::Flush").Wait();
}

inline IoTask<std::size_t> AsyncConsoleOutStream::WriteAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<std::size_t>(
            result<std::size_t>(winpp::error(6u, "io::AsyncConsoleOutStream::WriteAsync")));
    }
    return detail::EnqueueWriteVector(m_queue, m_handle, m_hNative, std::move(data),
                                      "io::AsyncConsoleOutStream::WriteAsync");
}

inline IoTask<void> AsyncConsoleOutStream::WriteAllAsyncImpl(std::vector<unsigned char> data) {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::AsyncConsoleOutStream::WriteAllAsync")));
    }
    return detail::EnqueueWriteAll(m_queue, m_handle, m_hNative, std::move(data),
                                   "io::AsyncConsoleOutStream::WriteAllAsync");
}

inline IoTask<void> AsyncConsoleOutStream::FlushAsyncImpl() {
    if (!IsValid() || !m_queue) {
        return detail::MakeReadyTask<void>(
            result<void>(winpp::error(6u, "io::AsyncConsoleOutStream::FlushAsync")));
    }
    return detail::EnqueueFlush(m_queue, m_handle, m_hNative, true,
                                "io::AsyncConsoleOutStream::FlushAsync");
}

inline result<void> AsyncConsoleOutStream::FlushPendingImpl() {
    if (!m_queue) return winpp::error(6u, "io::AsyncConsoleOutStream::flush");
    return detail::FlushQueue(m_queue, "io::AsyncConsoleOutStream::flush");
}

// ---------------------------------------------------------------------------
// 控制台标准句柄获取（HandleKind::console；不关闭进程标准句柄）
// ---------------------------------------------------------------------------
inline result<winpp::handle> GetConsoleIn() {
    HANDLE h = ::GetStdHandle(STD_INPUT_HANDLE);
    if (h == nullptr || h == INVALID_HANDLE_VALUE) {
        return winpp::CaptureLastError("GetStdHandle(STD_INPUT_HANDLE)");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalConsoleHandle>(
        winpp::HandleKind::console, h, winpp::detail::InternalConsoleHandle::Direction::input);
}

inline result<winpp::handle> GetConsoleOut() {
    HANDLE h = ::GetStdHandle(STD_OUTPUT_HANDLE);
    if (h == nullptr || h == INVALID_HANDLE_VALUE) {
        return winpp::CaptureLastError("GetStdHandle(STD_OUTPUT_HANDLE)");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalConsoleHandle>(
        winpp::HandleKind::console, h, winpp::detail::InternalConsoleHandle::Direction::output);
}

inline result<winpp::handle> GetConsoleErr() {
    HANDLE h = ::GetStdHandle(STD_ERROR_HANDLE);
    if (h == nullptr || h == INVALID_HANDLE_VALUE) {
        return winpp::CaptureLastError("GetStdHandle(STD_ERROR_HANDLE)");
    }
    return winpp::detail::makeHandle<winpp::detail::InternalConsoleHandle>(
        winpp::HandleKind::console, h, winpp::detail::InternalConsoleHandle::Direction::error);
}

}  // namespace io
}  // namespace winpp
