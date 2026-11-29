// WinAPI++ 通用 RAII 句柄
//
// 设计要点（见 Plan0 §6.3）：
//   - 一个模板 + 若干 traits，避免手写 N 个 RAII 类。
//   - 移动后源对象自动置为 invalid；不可拷贝。
//   - Get() 是逃生通道：随时能拿回原始句柄直接调 Win32。
#pragma once

#include <winpp/compat/config.hpp>

namespace winpp {

template <class Traits>
class BasicHandle {
public:
    typedef typename Traits::value_type value_type;

    BasicHandle() noexcept : m_hHandle(Traits::invalid()) {}

    explicit BasicHandle(value_type h) noexcept : m_hHandle(h) {}

    BasicHandle(BasicHandle&& other) noexcept : m_hHandle(other.Release()) {}

    BasicHandle& operator=(BasicHandle&& other) noexcept {
        if (this != &other) Reset(other.Release());
        return *this;
    }

    BasicHandle(const BasicHandle&) = delete;
    BasicHandle& operator=(const BasicHandle&) = delete;

    ~BasicHandle() { Reset(); }

    bool IsValid() const noexcept { return m_hHandle != Traits::invalid(); }

    // 逃生通道
    value_type Get() const noexcept { return m_hHandle; }

    // 放弃所有权
    value_type Release() noexcept {
        const value_type h = m_hHandle;
        m_hHandle = Traits::invalid();
        return h;
    }

    void Reset(value_type h = Traits::invalid()) noexcept {
        if (IsValid()) Traits::Close(m_hHandle);
        m_hHandle = h;
    }

    explicit operator bool() const noexcept { return IsValid(); }

private:
    value_type m_hHandle;
};

}  // namespace winpp
