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
inline Result<void> Initialize() {
    const HRESULT hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        return winpp::Error(static_cast<unsigned long>(hr), "CoInitializeEx");
    }
    return Result<void>();
}

inline void Uninitialize() {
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
            Reset();
            m_pUnknown = other.m_pUnknown;
            other.m_pUnknown = nullptr;
        }
        return *this;
    }

    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;

    ~ComPtr() { Reset(); }

    T*  Get() const noexcept { return m_pUnknown; }
    T** Put() noexcept { Reset(); return &m_pUnknown; }
    T*  operator->() const noexcept { return m_pUnknown; }
    explicit operator bool() const noexcept { return m_pUnknown != nullptr; }

    void Reset(T* p = nullptr) noexcept {
        if (m_pUnknown != nullptr) m_pUnknown->Release();
        m_pUnknown = p;
    }

    T* Detach() noexcept {
        T* p = m_pUnknown;
        m_pUnknown = nullptr;
        return p;
    }

private:
    T* m_pUnknown;
};

// 按 CLSID + IID 创建对象
template <class T>
WINPP_NODISCARD Result<ComPtr<T>> Create(REFCLSID clsid, REFIID iid) {
    ComPtr<T> p;
    const HRESULT hr = ::CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER,
                                          iid, reinterpret_cast<void**>(p.Put()));
    if (FAILED(hr)) {
        return winpp::Error(static_cast<unsigned long>(hr), "CoCreateInstance");
    }
    return p;
}

}  // namespace com
}  // namespace winpp
