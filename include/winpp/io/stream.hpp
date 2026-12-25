// WinAPI++ 同/异步文件/控制台 IO 流
//
// 层次：
//   Stream
//    ├── InStream  ── FileInStream  ── SyncFileInStream / AsyncFileInStream
//    │              └ ConsoleInStream ── SyncConsoleInStream / AsyncConsoleInStream
//    └── OutStream ── FileOutStream  ── SyncFileOutStream / AsyncFileOutStream
//                   └ ConsoleOutStream ── SyncConsoleOutStream / AsyncConsoleOutStream
//
// InStream / OutStream 冻结公共 API：所有 In 类共享相同方法集合，所有 Out 类共享相同方法集合；
// 具体实现由受保护虚钩子完成。Sync 类直接阻塞调用 Win32，Async 类把操作排入线程池上的
// 每流串行队列（保持同一流的操作顺序），通过 IoTask 返回结果。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>
#include <winpp/io/task.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>

#include <cstddef>
#include <memory>
#include <vector>

namespace winpp {
namespace io {

namespace detail {
class SerialQueue;
}  // namespace detail

// ---------------------------------------------------------------------------
// 公共基类：持有资源 Handle 与原生句柄（不负责关闭，由统一句柄表管理）
// ---------------------------------------------------------------------------
class Stream {
public:
    virtual ~Stream();

    Stream(const Stream&) = delete;
    Stream& operator=(const Stream&) = delete;

    // 流是否有效：构造时句柄校验通过且句柄表仍存活。
    bool IsValid() const noexcept;
    const winpp::handle& GetHandle() const noexcept { return m_handle; }

    // 显式等待当前流队列中已提交的任务全部完成（队列屏障，不产生额外 I/O）。
    // Sync 流没有异步队列，立即成功；Async 流会阻塞到调用时排在队列前面的全部任务完成。
    // 注意：与 OutStream::Flush()（文件 FlushFileBuffers / 控制台无操作）语义不同。
    WINPP_NODISCARD result<void> flush();

protected:
    Stream() noexcept;

    // 队列排空钩子：Sync 流默认成功，Async 流覆盖为串行队列屏障等待。
    virtual result<void> FlushPendingImpl();

    winpp::handle m_handle;
    HANDLE m_hNative;
    bool m_valid;
};

// ---------------------------------------------------------------------------
// 输入流（冻结 API；具体类只实现受保护钩子）
// ---------------------------------------------------------------------------
class InStream : public Stream {
public:
    ~InStream() override;

    // 同步读取最多 size 字节到 buffer（阻塞直到有数据/EOF/错误）；返回实际字节数，EOF 为 0。
    WINPP_NODISCARD result<std::size_t> Read(void* buffer, std::size_t size);
    // 同步读取最多 maxBytes 字节，返回实际读到的字节（EOF 为空 vector）。
    WINPP_NODISCARD result<std::vector<unsigned char> > Read(std::size_t maxBytes);
    // 同步读到 EOF。
    WINPP_NODISCARD result<std::vector<unsigned char> > ReadAll();

    // 异步读取最多 maxBytes 字节（结果在 IoTask 中）。
    WINPP_NODISCARD IoTask<std::vector<unsigned char> > ReadAsync(std::size_t maxBytes);
    // 异步读到 EOF。
    WINPP_NODISCARD IoTask<std::vector<unsigned char> > ReadAllAsync();

protected:
    InStream() noexcept;

    virtual result<std::size_t> ReadSome(void* buffer, std::size_t size) = 0;
    virtual IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) = 0;
    virtual IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() = 0;
};

// ---------------------------------------------------------------------------
// 输出流（冻结 API；具体类只实现受保护钩子）
// ---------------------------------------------------------------------------
class OutStream : public Stream {
public:
    ~OutStream() override;

    // 同步写（可能部分写）；返回实际写入字节数。
    WINPP_NODISCARD result<std::size_t> Write(const void* data, std::size_t size);
    WINPP_NODISCARD result<std::size_t> Write(StringView text);
    // 同步写完整个缓冲区（循环直到全部写入或出错）。
    WINPP_NODISCARD result<void> WriteAll(const void* data, std::size_t size);
    WINPP_NODISCARD result<void> WriteAll(StringView text);
    // 刷新缓冲（文件：FlushFileBuffers；控制台输出：无操作成功）。
    WINPP_NODISCARD result<void> Flush();

    // 异步写：data 由任务拥有（vector 版本 move 进去；StringView 版本复制字节）。
    WINPP_NODISCARD IoTask<std::size_t> WriteAsync(std::vector<unsigned char> data);
    WINPP_NODISCARD IoTask<std::size_t> WriteAsync(StringView text);
    WINPP_NODISCARD IoTask<void> WriteAllAsync(std::vector<unsigned char> data);
    WINPP_NODISCARD IoTask<void> WriteAllAsync(StringView text);
    WINPP_NODISCARD IoTask<void> FlushAsync();

protected:
    OutStream() noexcept;

    virtual result<std::size_t> WriteSome(const void* data, std::size_t size) = 0;
    virtual result<void> FlushImpl() = 0;
    virtual IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) = 0;
    virtual IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) = 0;
    virtual IoTask<void> FlushAsyncImpl() = 0;
};

// ---------------------------------------------------------------------------
// 中间层：File 版 / Console 版（受保护构造，抽象基类）
// ---------------------------------------------------------------------------
class FileInStream : public InStream {
protected:
    explicit FileInStream(const winpp::handle& file);
};

class ConsoleInStream : public InStream {
protected:
    explicit ConsoleInStream(const winpp::handle& console);
};

class FileOutStream : public OutStream {
protected:
    explicit FileOutStream(const winpp::handle& file);
};

class ConsoleOutStream : public OutStream {
protected:
    explicit ConsoleOutStream(const winpp::handle& console);
};

// ---------------------------------------------------------------------------
// 叶子类：File / Console × Sync / Async
// ---------------------------------------------------------------------------
class SyncFileInStream : public FileInStream {
public:
    explicit SyncFileInStream(const winpp::handle& file);
protected:
    result<std::size_t> ReadSome(void* buffer, std::size_t size) override;
    IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) override;
    IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() override;
};

class AsyncFileInStream : public FileInStream {
public:
    explicit AsyncFileInStream(const winpp::handle& file);
protected:
    result<std::size_t> ReadSome(void* buffer, std::size_t size) override;
    IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) override;
    IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() override;
    result<void> FlushPendingImpl() override;
private:
    std::shared_ptr<detail::SerialQueue> m_queue;
};

class SyncConsoleInStream : public ConsoleInStream {
public:
    explicit SyncConsoleInStream(const winpp::handle& console);
protected:
    result<std::size_t> ReadSome(void* buffer, std::size_t size) override;
    IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) override;
    IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() override;
};

class AsyncConsoleInStream : public ConsoleInStream {
public:
    explicit AsyncConsoleInStream(const winpp::handle& console);
protected:
    result<std::size_t> ReadSome(void* buffer, std::size_t size) override;
    IoTask<std::vector<unsigned char> > ReadAsyncImpl(std::size_t maxBytes) override;
    IoTask<std::vector<unsigned char> > ReadAllAsyncImpl() override;
    result<void> FlushPendingImpl() override;
private:
    std::shared_ptr<detail::SerialQueue> m_queue;
};

class SyncFileOutStream : public FileOutStream {
public:
    explicit SyncFileOutStream(const winpp::handle& file);
protected:
    result<std::size_t> WriteSome(const void* data, std::size_t size) override;
    result<void> FlushImpl() override;
    IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> FlushAsyncImpl() override;
};

class AsyncFileOutStream : public FileOutStream {
public:
    explicit AsyncFileOutStream(const winpp::handle& file);
protected:
    result<std::size_t> WriteSome(const void* data, std::size_t size) override;
    result<void> FlushImpl() override;
    IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> FlushAsyncImpl() override;
    result<void> FlushPendingImpl() override;
private:
    std::shared_ptr<detail::SerialQueue> m_queue;
};

class SyncConsoleOutStream : public ConsoleOutStream {
public:
    explicit SyncConsoleOutStream(const winpp::handle& console);
protected:
    result<std::size_t> WriteSome(const void* data, std::size_t size) override;
    result<void> FlushImpl() override;
    IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> FlushAsyncImpl() override;
};

class AsyncConsoleOutStream : public ConsoleOutStream {
public:
    explicit AsyncConsoleOutStream(const winpp::handle& console);
protected:
    result<std::size_t> WriteSome(const void* data, std::size_t size) override;
    result<void> FlushImpl() override;
    IoTask<std::size_t> WriteAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> WriteAllAsyncImpl(std::vector<unsigned char> data) override;
    IoTask<void> FlushAsyncImpl() override;
    result<void> FlushPendingImpl() override;
private:
    std::shared_ptr<detail::SerialQueue> m_queue;
};

// ---------------------------------------------------------------------------
// 控制台标准句柄（HandleKind::console；不关闭进程标准句柄）
// ---------------------------------------------------------------------------
WINPP_NODISCARD result<winpp::handle> GetConsoleIn();
WINPP_NODISCARD result<winpp::handle> GetConsoleOut();
WINPP_NODISCARD result<winpp::handle> GetConsoleErr();

}  // namespace io
}  // namespace winpp

#include <winpp/detail/io.inl>
