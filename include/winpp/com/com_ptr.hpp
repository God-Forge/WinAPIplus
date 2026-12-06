// WinAPI++ COM 智能指针
//
// 轻量 ComPtr：只做引用计数管理，不追求与 WRL 等价。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/result.hpp>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <windows.h>
#include <unknwn.h>

namespace winpp {
namespace com {

// 初始化 COM（STA）。重复调用是安全的。
inline result<void> initialize() {
    const HRESULT hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        return winpp::error(static_cast<unsigned long>(hr), "CoInitializeEx");
    }
    return result<void>();
}

inline void uninitialize() {
    ::CoUninitialize();
}

template <class T>
class ComPtr {
public:
    ComPtr() noexcept : m_pUnknown(nullptr) {}
    explicit ComPtr(T* p) noexcept : m_pUnknown(p) {}

    ComPtr(ComPtr&& other) noexcept : m_pUnknown(other.m_pUnknown) { other.m_pUnknown = nullptr; }

    ComPtr& operator=(ComPtr&& other) noexcept {
        if (this != &other) {
            reset();
            m_pUnknown = other.m_pUnknown;
            other.m_pUnknown = nullptr;
        }
        return *this;
    }

    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;

    ~ComPtr() { reset(); }

    T*  get() const noexcept { return m_pUnknown; }
    T** put() noexcept { reset(); return &m_pUnknown; }
    T*  operator->() const noexcept { return m_pUnknown; }
    explicit operator bool() const noexcept { return m_pUnknown != nullptr; }

    void reset(T* p = nullptr) noexcept {
        if (m_pUnknown != nullptr) m_pUnknown->Release();
        m_pUnknown = p;
    }

    T* detach() noexcept {
        T* p = m_pUnknown;
        m_pUnknown = nullptr;
        return p;
    }

private:
    T* m_pUnknown;
};

// 按 CLSID + IID 创建对象
template <class T>
WINPP_NODISCARD result<ComPtr<T>> create(REFCLSID clsid, REFIID iid) {
    ComPtr<T> p;
    const HRESULT hr = ::CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER,
                                          iid, reinterpret_cast<void**>(p.put()));
    if (FAILED(hr)) {
        return winpp::error(static_cast<unsigned long>(hr), "CoCreateInstance");
    }
    return p;
}

}  // namespace com
}  // namespace winpp
