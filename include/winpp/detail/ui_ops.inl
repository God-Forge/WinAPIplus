// 唯一实现源：界面层 Handle 操作（全部 inline）
#include <winpp/ui/ops.hpp>

#include <memory>
#include <utility>

namespace winpp {
namespace detail {

inline std::shared_ptr<winpp::ui::control> lockControl(const winpp::handle& h) {
    if (h.kind == winpp::HandleKind::button) {
        std::shared_ptr<InternalButtonHandle> p = resolveHandle<InternalButtonHandle>(h, h.kind);
        if (p) return std::shared_ptr<winpp::ui::control>(p, &p->m_control);
    } else if (h.kind == winpp::HandleKind::edit) {
        std::shared_ptr<InternalEditHandle> p = resolveHandle<InternalEditHandle>(h, h.kind);
        if (p) return std::shared_ptr<winpp::ui::control>(p, &p->m_control);
    } else if (h.kind == winpp::HandleKind::list_box) {
        std::shared_ptr<InternalListBoxHandle> p = resolveHandle<InternalListBoxHandle>(h, h.kind);
        if (p) return std::shared_ptr<winpp::ui::control>(p, &p->m_control);
    }
    return std::shared_ptr<winpp::ui::control>();
}

}  // namespace detail

namespace ui {

inline result<void> show(const handle& h, int cmd) {
    if (h.kind == winpp::HandleKind::window) {
        std::shared_ptr<winpp::detail::InternalWindowHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
        if (!p) return winpp::error(6u, "ui::show");
        p->m_window.show(cmd);
        return result<void>();
    }
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::show");
    c->show(cmd);
    return result<void>();
}

inline result<void> hide(const handle& h) {
    if (h.kind == winpp::HandleKind::window) {
        std::shared_ptr<winpp::detail::InternalWindowHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
        if (!p) return winpp::error(6u, "ui::hide");
        p->m_window.hide();
        return result<void>();
    }
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::hide");
    c->hide();
    return result<void>();
}

inline result<void> close(const handle& h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::close");
    p->m_window.close();
    return result<void>();
}

inline result<void> SetTitle(const handle& h, StringView title) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::SetTitle");
    p->m_window.SetTitle(title);
    return result<void>();
}

inline result<void> on(const handle& h, UINT msg, handler fn) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::on");
    p->m_window.on(msg, std::move(fn));
    return result<void>();
}

inline result<void> off(const handle& h, UINT msg) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::off");
    p->m_window.off(msg);
    return result<void>();
}

inline result<int> run(const handle& h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::run");
    return p->m_window.run();
}

inline result<HWND> GetNative(const handle& h) {
    if (h.kind == winpp::HandleKind::window) {
        std::shared_ptr<winpp::detail::InternalWindowHandle> p =
            winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
        if (!p) return winpp::error(6u, "ui::GetNative");
        return p->m_window.GetNative();
    }
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::GetNative");
    return c->GetNative();
}

inline result<void> SetText(const handle& h, StringView GetText) {
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::SetText");
    c->SetText(GetText);
    return result<void>();
}

inline result<std::string> GetText(const handle& h) {
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::GetText");
    return c->GetText();
}

inline result<void> SetEnabled(const handle& h, bool on) {
    std::shared_ptr<control> c = winpp::detail::lockControl(h);
    if (!c) return winpp::error(6u, "ui::SetEnabled");
    c->SetEnabled(on);
    return result<void>();
}

inline result<void> AddItem(const handle& h, StringView GetText) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::AddItem");
    p->m_control.AddItem(GetText);
    return result<void>();
}

inline result<int> GetCount(const handle& h) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::GetCount");
    return p->m_control.GetCount();
}

inline result<std::string> GetItem(const handle& h, int index) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::GetItem");
    return p->m_control.GetItem(index);
}

inline result<int> GetSelection(const handle& h) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::GetSelection");
    return p->m_control.GetSelection();
}

inline result<void> SetSelection(const handle& h, int index) {
    std::shared_ptr<winpp::detail::InternalListBoxHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalListBoxHandle>(h, winpp::HandleKind::list_box);
    if (!p) return winpp::error(6u, "ui::SetSelection");
    p->m_control.SetSelection(index);
    return result<void>();
}

inline result<unsigned int> GetWindowDpi(const handle& h) {
    std::shared_ptr<winpp::detail::InternalWindowHandle> p =
        winpp::detail::resolveHandle<winpp::detail::InternalWindowHandle>(h, winpp::HandleKind::window);
    if (!p) return winpp::error(6u, "ui::GetWindowDpi");
    return winpp::ui::GetWindowDpi(p->m_window.GetNative());
}

}  // namespace ui
}  // namespace winpp
