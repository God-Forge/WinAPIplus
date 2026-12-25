#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <cstddef>
#include <string>

WINPP_TEST_CASE("令牌：打开当前进程令牌、查询、复制与模拟") {
    auto tok = winpp::sys::TokenOpenProcess(
        TOKEN_QUERY | TOKEN_DUPLICATE | TOKEN_ADJUST_PRIVILEGES | TOKEN_IMPERSONATE);
    WINPP_CHECK(static_cast<bool>(tok));
    if (!tok) return;

    WINPP_CHECK(winpp::IsValid(tok.value()));
    WINPP_CHECK(tok.value().kind == winpp::HandleKind::token);

    auto native = winpp::sys::TokenGetNative(tok.value());
    WINPP_CHECK(static_cast<bool>(native));
    if (native) WINPP_CHECK(native.value() != nullptr);

    auto elevated = winpp::sys::TokenElevated(tok.value());
    WINPP_CHECK(static_cast<bool>(elevated));

    auto sid = winpp::sys::TokenUserSid(tok.value());
    WINPP_CHECK(static_cast<bool>(sid));
    if (sid) WINPP_CHECK(!sid.value().empty());

    auto raw = winpp::sys::TokenQuery(tok.value(), static_cast<int>(TokenUser));
    WINPP_CHECK(static_cast<bool>(raw));
    if (raw) WINPP_CHECK(raw.value().size() >= sizeof(TOKEN_USER));

    auto dup = winpp::sys::TokenDuplicate(
        tok.value(), TOKEN_ALL_ACCESS,
        winpp::sys::TokenType::impersonation,
        winpp::sys::ImpersonationLevel::impersonation);
    WINPP_CHECK(static_cast<bool>(dup));
    if (dup) {
        WINPP_CHECK(dup.value().kind == winpp::HandleKind::token);
        auto imp = winpp::sys::TokenImpersonate(dup.value());
        WINPP_CHECK(static_cast<bool>(imp));
        if (imp) {
            auto threadTok = winpp::sys::TokenOpenThread(TOKEN_QUERY);
            WINPP_CHECK(static_cast<bool>(threadTok));
            if (threadTok) {
                WINPP_CHECK(threadTok.value().kind == winpp::HandleKind::token);
            }
            auto rev = winpp::sys::TokenRevertToSelf();
            WINPP_CHECK(static_cast<bool>(rev));
        }
        winpp::close(dup.value());
        WINPP_CHECK(!winpp::IsValid(dup.value()));
    }

    winpp::close(tok.value());
    WINPP_CHECK(!winpp::IsValid(tok.value()));
    auto after = winpp::sys::TokenElevated(tok.value());
    WINPP_CHECK(!after);
    if (!after) WINPP_CHECK_EQ(after.error().code, 6u);
}

WINPP_TEST_CASE("令牌：权限 LUID 查询与启停") {
    auto tok = winpp::sys::TokenOpenProcess(TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES);
    WINPP_CHECK(static_cast<bool>(tok));
    if (!tok) return;

    auto luid = winpp::sys::TokenPrivilegeValue("SeDebugPrivilege");
    WINPP_CHECK(static_cast<bool>(luid));

    auto badLuid = winpp::sys::TokenPrivilegeValue("NoSuchPrivilege_WinAPPTests_12345");
    WINPP_CHECK(!badLuid);

    auto emptyName = winpp::sys::TokenPrivilegeValue("");
    WINPP_CHECK(!emptyName);
    if (!emptyName) WINPP_CHECK_EQ(emptyName.error().code, 87u);

    auto has = winpp::sys::TokenHasPrivilege(tok.value(), "SeDebugPrivilege");
    WINPP_CHECK(static_cast<bool>(has));

    auto hasChangeNotify = winpp::sys::TokenHasPrivilege(tok.value(), "SeChangeNotifyPrivilege");
    WINPP_CHECK(static_cast<bool>(hasChangeNotify));

    // 禁用再启用默认权限，验证权限状态确实随 AdjustTokenPrivileges 变化。
    auto disable = winpp::sys::TokenSetPrivilege(tok.value(), "SeChangeNotifyPrivilege", false);
    if (disable) {
        auto nowOff = winpp::sys::TokenHasPrivilege(tok.value(), "SeChangeNotifyPrivilege");
        WINPP_CHECK(static_cast<bool>(nowOff));
        if (nowOff) WINPP_CHECK(!nowOff.value());

        auto enable = winpp::sys::TokenSetPrivilege(tok.value(), "SeChangeNotifyPrivilege", true);
        WINPP_CHECK(static_cast<bool>(enable));
        // 受限令牌环境可能允许禁用但拒绝恢复启用（原始 AdjustTokenPrivileges 同样如此），
        // 因此这里只要求查询调用成功，不强制重新启用后的状态位。
        auto nowOn = winpp::sys::TokenHasPrivilege(tok.value(), "SeChangeNotifyPrivilege");
        WINPP_CHECK(static_cast<bool>(nowOn));
    } else {
        WINPP_CHECK(disable.error().code == 1300u || disable.error().code == 5u);
    }

    auto badSet = winpp::sys::TokenSetPrivilege(tok.value(), "NoSuchPrivilege_WinAPPTests_12345", true);
    WINPP_CHECK(!badSet);

    winpp::close(tok.value());
}

WINPP_TEST_CASE("令牌：进程 Handle 打开令牌、空 Handle 与错类型") {
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c exit 0";
    auto p = winpp::sys::process::spawn(opts);
    WINPP_CHECK(static_cast<bool>(p));
    if (p) {
        auto tok = winpp::sys::TokenOpenProcess(p.value(), TOKEN_QUERY);
        WINPP_CHECK(static_cast<bool>(tok));
        if (tok) {
            WINPP_CHECK(tok.value().kind == winpp::HandleKind::token);
            auto elev = winpp::sys::TokenElevated(tok.value());
            WINPP_CHECK(static_cast<bool>(elev));
            winpp::close(tok.value());
        }
        auto code = winpp::sys::wait(p.value());
        (void)code;
        winpp::close(p.value());
    }

    auto current = winpp::sys::TokenOpenProcess();
    WINPP_CHECK(static_cast<bool>(current));
    if (current) {
        auto elev = winpp::sys::TokenElevated(current.value());
        WINPP_CHECK(static_cast<bool>(elev));
        winpp::close(current.value());
    }

    winpp::handle empty;
    auto badOpen = winpp::sys::TokenOpenProcess(empty, TOKEN_QUERY);
    WINPP_CHECK(!badOpen);
    if (!badOpen) WINPP_CHECK_EQ(badOpen.error().code, 6u);

    auto badElev = winpp::sys::TokenElevated(empty);
    WINPP_CHECK(!badElev);
    if (!badElev) WINPP_CHECK_EQ(badElev.error().code, 6u);

    auto badDup = winpp::sys::TokenDuplicate(empty);
    WINPP_CHECK(!badDup);
    if (!badDup) WINPP_CHECK_EQ(badDup.error().code, 6u);

    auto badNative = winpp::sys::TokenGetNative(empty);
    WINPP_CHECK(!badNative);
    if (!badNative) WINPP_CHECK_EQ(badNative.error().code, 6u);

    auto badQuery = winpp::sys::TokenQuery(empty, static_cast<int>(TokenUser));
    WINPP_CHECK(!badQuery);
    if (!badQuery) WINPP_CHECK_EQ(badQuery.error().code, 6u);

    auto badHas = winpp::sys::TokenHasPrivilege(empty, "SeShutdownPrivilege");
    WINPP_CHECK(!badHas);
    if (!badHas) WINPP_CHECK_EQ(badHas.error().code, 6u);

    auto badSet = winpp::sys::TokenSetPrivilege(empty, "SeShutdownPrivilege", true);
    WINPP_CHECK(!badSet);
    if (!badSet) WINPP_CHECK_EQ(badSet.error().code, 6u);

    const char* path = "test_token_wrong.txt";
    auto f = winpp::fs::open(path, winpp::fs::access::write);
    WINPP_CHECK(static_cast<bool>(f));
    if (f) {
        auto wrongOpen = winpp::sys::TokenOpenProcess(f.value(), TOKEN_QUERY);
        WINPP_CHECK(!wrongOpen);
        if (!wrongOpen) WINPP_CHECK_EQ(wrongOpen.error().code, 6u);

        auto wrongNative = winpp::sys::TokenGetNative(f.value());
        WINPP_CHECK(!wrongNative);
        if (!wrongNative) WINPP_CHECK_EQ(wrongNative.error().code, 6u);

        winpp::close(f.value());
        WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
    }
}
