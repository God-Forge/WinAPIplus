// WinAPI++ 结果类型 result<T>
//
// 设计要点（见 Plan0 §6.2 / §3.5）：
//   - 三档标准统一自研，不别名到 std::expected，避免语义分叉。
//   - 不抛异常；失败时 value() 直接 terminate（配合调试断言）。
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
class result {
public:
    typedef T value_type;

    result(const T& v) : m_bHasValue(true) { new (&m_storage.value) T(v); }
    result(T&& v)      : m_bHasValue(true) { new (&m_storage.value) T(std::move(v)); }
    result(winpp::error e) : m_bHasValue(false) { new (&m_storage.err) winpp::error(std::move(e)); }

    result(const result& o) : m_bHasValue(o.m_bHasValue) {
        if (m_bHasValue) new (&m_storage.value) T(o.m_storage.value);
        else      new (&m_storage.err) winpp::error(o.m_storage.err);
    }

    result(result&& o) noexcept : m_bHasValue(o.m_bHasValue) {
        if (m_bHasValue) new (&m_storage.value) T(std::move(o.m_storage.value));
        else      new (&m_storage.err) winpp::error(std::move(o.m_storage.err));
    }

    result& operator=(const result& o) {
        if (this != &o) {
            if (m_bHasValue == o.m_bHasValue) {
                if (m_bHasValue) m_storage.value = o.m_storage.value;
                else      m_storage.err = o.m_storage.err;
            } else {
                destroy();
                m_bHasValue = o.m_bHasValue;
                if (m_bHasValue) new (&m_storage.value) T(o.m_storage.value);
                else      new (&m_storage.err) winpp::error(o.m_storage.err);
            }
        }
        return *this;
    }

    result& operator=(result&& o) noexcept {
        if (this != &o) {
            if (m_bHasValue == o.m_bHasValue) {
                if (m_bHasValue) m_storage.value = std::move(o.m_storage.value);
                else      m_storage.err = std::move(o.m_storage.err);
            } else {
                destroy();
                m_bHasValue = o.m_bHasValue;
                if (m_bHasValue) new (&m_storage.value) T(std::move(o.m_storage.value));
                else      new (&m_storage.err) winpp::error(std::move(o.m_storage.err));
            }
        }
        return *this;
    }

    ~result() { destroy(); }

    bool HasValue() const noexcept { return m_bHasValue; }
    explicit operator bool() const noexcept { return m_bHasValue; }

    T&       value() &       { check(); return m_storage.value; }
    const T& value() const & { check(); return m_storage.value; }
    T&&      value() &&      { check(); return std::move(m_storage.value); }

    // 仅在失败时有效
    const winpp::error& error() const noexcept { return m_storage.err; }

    template <class U>
    T ValueOr(U&& fallback) const {
        return m_bHasValue ? m_storage.value : static_cast<T>(std::forward<U>(fallback));
    }

    // 链式变换：成功时把值交给 f，失败时原样传递错误。
    template <class F>
    auto map(F&& f) const
        -> result<typename std::decay<decltype(f(std::declval<const T&>()))>::type> {
        typedef typename std::decay<decltype(f(std::declval<const T&>()))>::type U;
        if (m_bHasValue) return result<U>(f(m_storage.value));
        return result<U>(m_storage.err);
    }

    // 链式衔接：f 自己返回 result<U>，失败短路。
    template <class F>
    auto AndThen(F&& f) const -> decltype(f(std::declval<const T&>())) {
        typedef decltype(f(std::declval<const T&>())) R;
        if (m_bHasValue) return f(m_storage.value);
        return R(m_storage.err);
    }

private:
    void check() const {
        if (!m_bHasValue) std::terminate();
    }

    void destroy() noexcept {
        if (m_bHasValue) m_storage.value.~T();
        else      m_storage.err.~error();
    }

    union storage {
        T            value;
        winpp::error err;
        storage() {}
        ~storage() {}
    };

    storage m_storage;
    bool    m_bHasValue;
};

// ---------------------------------------------------------------
// result<void>
// ---------------------------------------------------------------
template <>
class result<void> {
public:
    typedef void value_type;

    result() : m_bHasValue(true) {}
    result(winpp::error e) : err_(std::move(e)), m_bHasValue(false) {}

    bool HasValue() const noexcept { return m_bHasValue; }
    explicit operator bool() const noexcept { return m_bHasValue; }

    void value() const { if (!m_bHasValue) std::terminate(); }

    const winpp::error& error() const noexcept { return err_; }

    // void 版本只保留 AndThen：衔接下一个可失败动作。
    template <class F>
    auto AndThen(F&& f) const -> decltype(f()) {
        typedef decltype(f()) R;
        if (m_bHasValue) return f();
        return R(err_);
    }

private:
    winpp::error err_;
    bool         m_bHasValue;
};

// ---------------------------------------------------------------
// 工厂
// ---------------------------------------------------------------
template <class T>
result<typename std::decay<T>::type> Ok(T&& v) {
    return result<typename std::decay<T>::type>(std::forward<T>(v));
}

inline result<void> fail(winpp::error e) {
    return result<void>(std::move(e));
}

}  // namespace winpp
