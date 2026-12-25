// WinAPI++ 统一句柄与底层 RAII 句柄
//
// 统一 Handle 模型（见 Plan0）：
//   - handle 是纯数据结构体：HandleID（表内唯一编号） + kind（浅层类型信息）。
//   - 实际资源对象放在内部句柄表的槽位里，由 InternalXXHandle 持有。
//   - handle 自身不暴露业务方法；所有操作由各命名空间自由函数完成。
//   - 拷贝/移动/析构仅用于引用计数型 RAII：最后一个 handle 销毁时释放资源并回池。
//   - 槽位复用池按 HandleKind 分组；HandleID 由槽位下标 + generation 组成，
//     实际类型通过 kind 与表内条目二次核对。
// 另外保留 BasicHandle<Traits> 作为底层 Win32 句柄的轻量 RAII 封装。
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>

#include <memory>
#include <utility>

namespace winpp {

enum class HandleKind : unsigned int {
    invalid = 0,
    file,
    process,
    thread,
    registry,
    window,
    button,
    edit,
    list_box,
    tray_icon,
    device_context,
    pen,
    brush,
    font,
    back_buffer,
    event,
    mutex,
    semaphore,
    module,
    service,
    service_manager,
    console,
    memory,
    socket,
    token
};

namespace detail {

// 所有 InternalXXHandle 的公共基类：类型擦除标记 + 可选存活探测。
// IsAlive() 默认 true；窗口/控件等句柄可覆盖，在系统对象被外部销毁后返回 false。
struct InternalHandleBase {
    virtual ~InternalHandleBase() {}
    virtual bool IsAlive() const noexcept { return true; }
};

// 内部句柄表的导出入口（实现见 detail/handle_table.inl）。
WINPP_API void retainHandle(unsigned long long id) noexcept;
WINPP_API void releaseHandle(unsigned long long id) noexcept;
WINPP_API unsigned long long insertHandle(const std::shared_ptr<InternalHandleBase>& obj, HandleKind kind);
WINPP_API std::shared_ptr<InternalHandleBase> lockHandle(unsigned long long id, HandleKind kind) noexcept;
WINPP_API bool isValidHandle(unsigned long long id, HandleKind kind) noexcept;

}  // namespace detail

// 统一句柄结构体：HandleID 全局唯一，kind 描述资源类别。
// 特殊成员函数用于 RAII 引用计数；不提供任何业务成员函数。
struct handle {
    unsigned long long HandleID;
    HandleKind         kind;

    handle() noexcept : HandleID(0), kind(HandleKind::invalid) {}

    handle(const handle& o) : HandleID(o.HandleID), kind(o.kind) {
        if (HandleID != 0) detail::retainHandle(HandleID);
    }

    handle(handle&& o) noexcept : HandleID(o.HandleID), kind(o.kind) {
        o.HandleID = 0;
        o.kind = HandleKind::invalid;
    }

    handle& operator=(const handle& o) {
        if (this != &o) {
            if (o.HandleID != 0) detail::retainHandle(o.HandleID);
            if (HandleID != 0) detail::releaseHandle(HandleID);
            HandleID = o.HandleID;
            kind = o.kind;
        }
        return *this;
    }

    handle& operator=(handle&& o) noexcept {
        if (this != &o) {
            if (HandleID != 0) detail::releaseHandle(HandleID);
            HandleID = o.HandleID;
            kind = o.kind;
            o.HandleID = 0;
            o.kind = HandleKind::invalid;
        }
        return *this;
    }

    ~handle() {
        if (HandleID != 0) detail::releaseHandle(HandleID);
    }
};

// 与需求文档中 Handle 命名兼容的别名。
using Handle = handle;

// 句柄当前是否有效（表内仍存在，且类型与 HandleID 指向的条目一致）。
WINPP_NODISCARD inline bool IsValid(const handle& h) noexcept {
    if (h.HandleID == 0) return false;
    return detail::isValidHandle(h.HandleID, h.kind);
}

// 提前释放当前 handle（置为无效）。若还有同一 HandleID 的拷贝，资源在最后一个拷贝销毁时才释放。
inline void close(handle& h) noexcept {
    if (h.HandleID != 0) {
        detail::releaseHandle(h.HandleID);
        h.HandleID = 0;
        h.kind = HandleKind::invalid;
    }
}

namespace detail {

// 内部使用：按 HandleKind + 参数构造 InternalXXHandle 并插入句柄表。
template <class InternalT, class... Args>
WINPP_NODISCARD inline handle makeHandle(HandleKind kind, Args&&... args) {
    std::shared_ptr<InternalHandleBase> obj(new InternalT(std::forward<Args>(args)...));
    handle h;
    h.HandleID = insertHandle(obj, kind);
    h.kind = kind;
    return h;
}

// 内部使用：接管一个已 new 出来的 InternalXXHandle。
template <class InternalT>
WINPP_NODISCARD inline handle makeHandleOwned(HandleKind kind, InternalT* raw) {
    std::shared_ptr<InternalHandleBase> obj(raw);
    handle h;
    h.HandleID = insertHandle(obj, kind);
    h.kind = kind;
    return h;
}

// 内部使用：按 HandleID 查表并核对 Handle.kind，返回带引用生命周期的内部对象。
template <class InternalT>
WINPP_NODISCARD inline std::shared_ptr<InternalT> resolveHandle(const handle& h,
                                                                HandleKind expectedKind) noexcept {
    if (h.HandleID == 0 || h.kind != expectedKind) return std::shared_ptr<InternalT>();
    std::shared_ptr<InternalHandleBase> base = lockHandle(h.HandleID, expectedKind);
    if (!base) return std::shared_ptr<InternalT>();
    return std::static_pointer_cast<InternalT>(base);
}

// 内部使用：给内部回调构造一个同 HandleID 的临时 handle（增加一次引用）。
inline handle cloneHandle(unsigned long long id, HandleKind kind) noexcept {
    handle h;
    if (id != 0) {
        retainHandle(id);
        h.HandleID = id;
        h.kind = kind;
    }
    return h;
}

}  // namespace detail

// =====================================================================
// 底层 Win32 句柄的轻量 RAII 封装（供内部实现使用，也可直接作为低层工具）
// =====================================================================

template <class traits>
class BasicHandle {
public:
    typedef typename traits::value_type value_type;

    BasicHandle() noexcept : m_hHandle(traits::invalid()) {}

    explicit BasicHandle(value_type h) noexcept : m_hHandle(h) {}

    BasicHandle(BasicHandle&& other) noexcept : m_hHandle(other.release()) {}

    BasicHandle& operator=(BasicHandle&& other) noexcept {
        if (this != &other) reset(other.release());
        return *this;
    }

    BasicHandle(const BasicHandle&) = delete;
    BasicHandle& operator=(const BasicHandle&) = delete;

    ~BasicHandle() { reset(); }

    bool IsValid() const noexcept { return m_hHandle != traits::invalid(); }

    // 逃生通道
    value_type get() const noexcept { return m_hHandle; }

    // 放弃所有权
    value_type release() noexcept {
        const value_type h = m_hHandle;
        m_hHandle = traits::invalid();
        return h;
    }

    void reset(value_type h = traits::invalid()) noexcept {
        if (IsValid()) traits::close(m_hHandle);
        m_hHandle = h;
    }

    explicit operator bool() const noexcept { return IsValid(); }

private:
    value_type m_hHandle;
};

}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/handle_table.inl>
#endif
