// WinAPI++ 结果类型 Result<T>
//
// 设计要点（见 Plan0 §6.2 / §3.5）：
//   - 三档标准统一自研，不别名到 std::expected，避免语义分叉。
//   - 不抛异常；失败时 Value() 直接 terminate（配合调试断言）。
//   - C++11 用匿名 union + 手动生命周期管理实现，无额外分配。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>

#include <exception>
#include <new>
#include <type_traits>
#include <utility>

namespace winpp {

template <class T>
class Result {
public:
    typedef T value_type;

    Result(const T& v) : m_bHasValue(true) { new (&m_storage.Value) T(v); }
    Result(T&& v)      : m_bHasValue(true) { new (&m_storage.Value) T(std::move(v)); }
    Result(winpp::Error e) : m_bHasValue(false) { new (&m_storage.err) winpp::Error(std::move(e)); }

    Result(const Result& o) : m_bHasValue(o.m_bHasValue) {
        if (m_bHasValue) new (&m_storage.Value) T(o.m_storage.Value);
        else      new (&m_storage.err) winpp::Error(o.m_storage.err);
    }

    Result(Result&& o) noexcept : m_bHasValue(o.m_bHasValue) {
        if (m_bHasValue) new (&m_storage.Value) T(std::move(o.m_storage.Value));
        else      new (&m_storage.err) winpp::Error(std::move(o.m_storage.err));
    }

    Result& operator=(const Result& o) {
        if (this != &o) {
            if (m_bHasValue == o.m_bHasValue) {
                if (m_bHasValue) m_storage.Value = o.m_storage.Value;
                else      m_storage.err = o.m_storage.err;
            } else {
                destroy();
                m_bHasValue = o.m_bHasValue;
                if (m_bHasValue) new (&m_storage.Value) T(o.m_storage.Value);
                else      new (&m_storage.err) winpp::Error(o.m_storage.err);
            }
        }
        return *this;
    }

    Result& operator=(Result&& o) noexcept {
        if (this != &o) {
            if (m_bHasValue == o.m_bHasValue) {
                if (m_bHasValue) m_storage.Value = std::move(o.m_storage.Value);
                else      m_storage.err = std::move(o.m_storage.err);
            } else {
                destroy();
                m_bHasValue = o.m_bHasValue;
                if (m_bHasValue) new (&m_storage.Value) T(std::move(o.m_storage.Value));
                else      new (&m_storage.err) winpp::Error(std::move(o.m_storage.err));
            }
        }
        return *this;
    }

    ~Result() { destroy(); }

    bool HasValue() const noexcept { return m_bHasValue; }
    explicit operator bool() const noexcept { return m_bHasValue; }

    T&       Value() &       { check(); return m_storage.Value; }
    const T& Value() const & { check(); return m_storage.Value; }
    T&&      Value() &&      { check(); return std::move(m_storage.Value); }

    // 仅在失败时有效
    const winpp::Error& Error() const noexcept { return m_storage.err; }

    template <class U>
    T ValueOr(U&& fallback) const {
        return m_bHasValue ? m_storage.Value : static_cast<T>(std::forward<U>(fallback));
    }

    // 链式变换：成功时把值交给 f，失败时原样传递错误。
    template <class F>
    auto map(F&& f) const
        -> Result<typename std::decay<decltype(f(std::declval<const T&>()))>::type> {
        typedef typename std::decay<decltype(f(std::declval<const T&>()))>::type U;
        if (m_bHasValue) return Result<U>(f(m_storage.Value));
        return Result<U>(m_storage.err);
    }

    // 链式衔接：f 自己返回 Result<U>，失败短路。
    template <class F>
    auto AndThen(F&& f) const -> decltype(f(std::declval<const T&>())) {
        typedef decltype(f(std::declval<const T&>())) R;
        if (m_bHasValue) return f(m_storage.Value);
        return R(m_storage.err);
    }

private:
    void check() const {
        if (!m_bHasValue) std::terminate();
    }

    void destroy() noexcept {
        if (m_bHasValue) m_storage.Value.~T();
        else      m_storage.err.~Error();
    }

    union Storage {
        T            Value;
        winpp::Error err;
        Storage() {}
        ~Storage() {}
    };

    Storage m_storage;
    bool    m_bHasValue;
};

// ---------------------------------------------------------------
// Result<void>
// ---------------------------------------------------------------
template <>
class Result<void> {
public:
    typedef void value_type;

    Result() : m_bHasValue(true) {}
    Result(winpp::Error e) : err_(std::move(e)), m_bHasValue(false) {}

    bool HasValue() const noexcept { return m_bHasValue; }
    explicit operator bool() const noexcept { return m_bHasValue; }

    void Value() const { if (!m_bHasValue) std::terminate(); }

    const winpp::Error& Error() const noexcept { return err_; }

    // void 版本只保留 AndThen：衔接下一个可失败动作。
    template <class F>
    auto AndThen(F&& f) const -> decltype(f()) {
        typedef decltype(f()) R;
        if (m_bHasValue) return f();
        return R(err_);
    }

private:
    winpp::Error err_;
    bool         m_bHasValue;
};

// ---------------------------------------------------------------
// 工厂
// ---------------------------------------------------------------
template <class T>
Result<typename std::decay<T>::type> Ok(T&& v) {
    return Result<typename std::decay<T>::type>(std::forward<T>(v));
}

inline Result<void> Fail(winpp::Error e) {
    return Result<void>(std::move(e));
}

}  // namespace winpp
