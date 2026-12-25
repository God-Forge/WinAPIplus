// WinAPI++ IO 异步任务：统一同步/异步流的结果载体（线程安全、可等待）
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/result.hpp>

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <utility>

namespace winpp {
namespace io {

namespace detail {

// 共享任务状态：工作线程 Complete，调用方 Wait/WaitFor。
template <class T>
class TaskState {
public:
    TaskState() : m_done(false), m_result() {}

    void Complete(result<T>&& value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_done) return;
        m_result.reset(new result<T>(std::move(value)));
        m_done = true;
        m_cv.notify_all();
    }

    bool IsReady() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_done;
    }

    bool WaitFor(unsigned long timeout_ms) {
        std::unique_lock<std::mutex> lock(m_mutex);
        if (m_done) return true;
        return m_cv.wait_for(lock, std::chrono::milliseconds(static_cast<long long>(timeout_ms)),
                             [this]() { return m_done; });
    }

    // 等待完成并取走结果（单消费语义；重复 Wait 返回 taskConsumed）。
    result<T> Wait() {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this]() { return m_done; });
        if (!m_result) {
            return winpp::MakeError(winpp::WinPPErrorCode::taskConsumed, "io::IoTask::Wait");
        }
        result<T> out = std::move(*m_result);
        m_result.reset();
        return out;
    }

private:
    mutable std::mutex m_mutex;
    std::condition_variable m_cv;
    bool m_done;
    std::unique_ptr<result<T> > m_result;
};

}  // namespace detail

template <class T>
class IoTask {
public:
    IoTask() noexcept : m_state() {}

    explicit IoTask(std::shared_ptr<detail::TaskState<T> > state) noexcept
        : m_state(std::move(state)) {}

    bool IsValid() const noexcept { return static_cast<bool>(m_state); }

    bool IsReady() const noexcept {
        return m_state ? m_state->IsReady() : false;
    }

    bool WaitFor(unsigned long timeout_ms) {
        return m_state ? m_state->WaitFor(timeout_ms) : false;
    }

    WINPP_NODISCARD result<T> Wait() {
        if (!m_state) {
            return winpp::MakeError(winpp::WinPPErrorCode::invalidTask, "io::IoTask::Wait");
        }
        return m_state->Wait();
    }

    WINPP_NODISCARD result<T> Get() { return Wait(); }

private:
    std::shared_ptr<detail::TaskState<T> > m_state;
};

namespace detail {

template <class T>
inline IoTask<T> MakeReadyTask(result<T> value) {
    std::shared_ptr<TaskState<T> > state = std::make_shared<TaskState<T> >();
    state->Complete(std::move(value));
    return IoTask<T>(state);
}

}  // namespace detail

}  // namespace io
}  // namespace winpp
