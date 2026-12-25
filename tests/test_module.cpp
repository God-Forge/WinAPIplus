#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

WINPP_TEST_CASE("模块：主模块、原生句柄与路径") {
    auto m = winpp::sys::ModuleMain();
    WINPP_CHECK(static_cast<bool>(m));
    if (!m) return;

    WINPP_CHECK(winpp::IsValid(m.value()));
    WINPP_CHECK(m.value().kind == winpp::HandleKind::module);

    auto native = winpp::sys::ModuleGetNative(m.value());
    WINPP_CHECK(static_cast<bool>(native));
    if (native) WINPP_CHECK(native.value() != nullptr);

    auto path = winpp::sys::ModulePath(m.value());
    WINPP_CHECK(static_cast<bool>(path));
    if (path) WINPP_CHECK(!path.value().empty());
}

WINPP_TEST_CASE("模块：加载 DLL、取导出符号与释放") {
    auto m = winpp::sys::ModuleLoad("kernel32.dll");
    WINPP_CHECK(static_cast<bool>(m));
    if (!m) return;

    WINPP_CHECK(m.value().kind == winpp::HandleKind::module);
    auto path = winpp::sys::ModulePath(m.value());
    WINPP_CHECK(static_cast<bool>(path));
    if (path) WINPP_CHECK(!path.value().empty());

    auto sym = winpp::sys::ModuleSymbol(m.value(), "GetCurrentProcessId");
    WINPP_CHECK(static_cast<bool>(sym));
    if (sym) {
        typedef DWORD (WINAPI *GetCurrentProcessIdFn)();
        GetCurrentProcessIdFn fn = reinterpret_cast<GetCurrentProcessIdFn>(sym.value());
        WINPP_CHECK(fn != nullptr);
        if (fn) WINPP_CHECK_EQ(fn(), ::GetCurrentProcessId());
    }

    auto missing = winpp::sys::ModuleSymbol(m.value(), "NoSuchSymbol_WinAPPTests_12345");
    WINPP_CHECK(!missing);

    winpp::close(m.value());
    WINPP_CHECK(!winpp::IsValid(m.value()));
}

WINPP_TEST_CASE("模块：LoadEx、ModuleOpen 与错误参数") {
    auto ex = winpp::sys::ModuleLoadEx("kernel32.dll", 0);
    WINPP_CHECK(static_cast<bool>(ex));
    if (ex) {
        auto sym = winpp::sys::ModuleSymbol(ex.value(), "GetCurrentProcessId");
        WINPP_CHECK(static_cast<bool>(sym));
        winpp::close(ex.value());
    }

    auto open = winpp::sys::ModuleOpen("kernel32.dll");
    WINPP_CHECK(static_cast<bool>(open));
    if (open) {
        WINPP_CHECK(open.value().kind == winpp::HandleKind::module);
        auto sym = winpp::sys::ModuleSymbol(open.value(), "GetCurrentProcessId");
        WINPP_CHECK(static_cast<bool>(sym));
    }

    auto missing = winpp::sys::ModuleOpen("no_such_module_winapp_12345.dll");
    WINPP_CHECK(!missing);

    auto empty = winpp::sys::ModuleLoad("");
    WINPP_CHECK(!empty);
    if (!empty) WINPP_CHECK_EQ(empty.error().code, 87u);

    auto emptyEx = winpp::sys::ModuleLoadEx("");
    WINPP_CHECK(!emptyEx);
    if (!emptyEx) WINPP_CHECK_EQ(emptyEx.error().code, 87u);
}

WINPP_TEST_CASE("模块：错类型 Handle 与空符号名被拒绝") {
    auto mainMod = winpp::sys::ModuleMain();
    if (mainMod) {
        auto emptySym = winpp::sys::ModuleSymbol(mainMod.value(), "");
        WINPP_CHECK(!emptySym);
        if (!emptySym) WINPP_CHECK_EQ(emptySym.error().code, 87u);
    }

    const char* path = "test_module_wrong.txt";
    auto f = winpp::fs::open(path, winpp::fs::access::write);
    WINPP_CHECK(static_cast<bool>(f));
    if (!f) return;

    auto sym = winpp::sys::ModuleSymbol(f.value(), "GetCurrentProcessId");
    WINPP_CHECK(!sym);
    if (!sym) WINPP_CHECK_EQ(sym.error().code, 6u);

    auto mp = winpp::sys::ModulePath(f.value());
    WINPP_CHECK(!mp);
    if (!mp) WINPP_CHECK_EQ(mp.error().code, 6u);

    auto mn = winpp::sys::ModuleGetNative(f.value());
    WINPP_CHECK(!mn);
    if (!mn) WINPP_CHECK_EQ(mn.error().code, 6u);

    winpp::close(f.value());
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}
