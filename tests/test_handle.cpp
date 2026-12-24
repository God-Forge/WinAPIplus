#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>
#include <utility>

WINPP_TEST_CASE("句柄默认无效") {
    winpp::FileHandle h;
    WINPP_CHECK(!h.IsValid());
    WINPP_CHECK(!h);
    WINPP_CHECK(h.get() == INVALID_HANDLE_VALUE);
}

WINPP_TEST_CASE("句柄移动后源失效") {
    winpp::FileHandle a;
    winpp::FileHandle b(std::move(a));
    WINPP_CHECK(!b.IsValid());
    WINPP_CHECK(!a.IsValid());
}

WINPP_TEST_CASE("error::message() 能格式化 Win32 错误码") {
    const winpp::error e(2, "test");
    const winpp::String msg = e.message();
    WINPP_CHECK(!msg.empty());
}

WINPP_TEST_CASE("CaptureLastError() 捕获错误码") {
    ::SetLastError(1234);
    const winpp::error e = winpp::CaptureLastError("test");
    WINPP_CHECK_EQ(e.code, 1234u);
}

WINPP_TEST_CASE("error 布尔语义") {
    winpp::error none;
    WINPP_CHECK(!static_cast<bool>(none));

    winpp::error bad(5);
    WINPP_CHECK(static_cast<bool>(bad));
    WINPP_CHECK(winpp::IsAccessDenied(bad));
}

WINPP_TEST_CASE("统一 Handle：默认无效") {
    winpp::handle h;
    WINPP_CHECK(!winpp::IsValid(h));
    WINPP_CHECK_EQ(h.HandleID, 0ull);
    WINPP_CHECK(h.kind == winpp::HandleKind::invalid);
}

WINPP_TEST_CASE("统一 Handle：RAII 离开作用域后自动关闭") {
    const std::string path = "test_handle_raii.txt";
    {
        auto r = winpp::fs::open(path, winpp::fs::access::read_write);
        WINPP_CHECK(static_cast<bool>(r));
        if (r) {
            WINPP_CHECK(winpp::IsValid(r.value()));
            WINPP_CHECK(r.value().kind == winpp::HandleKind::file);
            WINPP_CHECK(r.value().HandleID != 0);
        }
    }
    // 句柄析构后文件已关闭，可以删除成功（仍打开时 DeleteFile 会失败）
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}

WINPP_TEST_CASE("统一 Handle：拷贝共享资源，最后一个副本释放") {
    const std::string path = "test_handle_copy.txt";
    {
        auto a = winpp::fs::open(path, winpp::fs::access::read_write);
        WINPP_CHECK(static_cast<bool>(a));
        if (!a) return;
        winpp::handle b = a.value();
        WINPP_CHECK(b.HandleID == a.value().HandleID);
        WINPP_CHECK(winpp::IsValid(b));

        winpp::close(a.value());
        WINPP_CHECK(!winpp::IsValid(a.value()));
        WINPP_CHECK(winpp::IsValid(b));

        auto w = winpp::fs::write(b, "data");
        WINPP_CHECK(static_cast<bool>(w));
    }
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}

WINPP_TEST_CASE("统一 Handle：复用池与 generation 唯一 ID") {
    const std::string path = "test_handle_pool.txt";
    {
        auto a = winpp::fs::open(path, winpp::fs::access::read_write);
        WINPP_CHECK(static_cast<bool>(a));
        if (!a) return;
        const unsigned long long id1 = a.value().HandleID;
        winpp::close(a.value());
        WINPP_CHECK(!winpp::IsValid(a.value()));

        auto stale = winpp::fs::GetSize(a.value());
        WINPP_CHECK(!stale);

        auto b = winpp::fs::open(path, winpp::fs::access::read_write);
        WINPP_CHECK(static_cast<bool>(b));
        if (!b) return;
        const unsigned long long id2 = b.value().HandleID;
        WINPP_CHECK(id2 != 0);
        WINPP_CHECK(id2 != id1);
        // 槽位复用：同一文件类的空闲槽位被复用，低 32 位槽位索引一致，generation 改变
        WINPP_CHECK((id2 & 0xffffffffull) == (id1 & 0xffffffffull));
        WINPP_CHECK(winpp::IsValid(b.value()));
    }
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}

WINPP_TEST_CASE("统一 Handle：Kind 核对拒绝错类型操作") {
    const std::string path = "test_handle_kind.txt";
    auto f = winpp::fs::open(path, winpp::fs::access::read_write);
    WINPP_CHECK(static_cast<bool>(f));
    if (!f) return;

    auto pen = winpp::gdi::MakePen(RGB(1, 2, 3), 1);
    WINPP_CHECK(static_cast<bool>(pen));
    if (pen) {
        auto wrong1 = winpp::ui::GetNative(f.value());
        WINPP_CHECK(!wrong1);
        if (!wrong1) WINPP_CHECK_EQ(wrong1.error().code, 6u);

        auto wrong2 = winpp::fs::ReadText(pen.value());
        WINPP_CHECK(!wrong2);
        if (!wrong2) WINPP_CHECK_EQ(wrong2.error().code, 6u);
    }

    // 篡改 kind 后必须失效
    winpp::handle forged = f.value();
    forged.kind = winpp::HandleKind::pen;
    WINPP_CHECK(!winpp::IsValid(forged));
    auto r = winpp::fs::GetSize(forged);
    WINPP_CHECK(!r);

    winpp::close(forged);
    winpp::close(f.value());
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}

WINPP_TEST_CASE("error：自有错误类别、拥有式 context 与零 LastError") {
    winpp::error e = winpp::MakeError(winpp::WinPPErrorCode::noText, "ctx");
    WINPP_CHECK(static_cast<bool>(e));
    WINPP_CHECK_EQ(e.code, 0u);
    WINPP_CHECK(static_cast<bool>(e.Sys));
    WINPP_CHECK(!e.message().empty());
    WINPP_CHECK_EQ(e.context, "ctx");
    WINPP_CHECK_EQ(std::string(e.Sys.category().name()), std::string("winpp"));

    // 传入临时 std::string 作为 context：error 内部必须拥有副本
    winpp::error e2 = winpp::MakeError(winpp::WinPPErrorCode::typeMismatch, std::string("temp context"));
    WINPP_CHECK_EQ(e2.context, "temp context");

    // GetLastError()==0 也不能产生布尔值为 false 的空错误
    ::SetLastError(0);
    winpp::error e3 = winpp::CaptureLastError("zero");
    WINPP_CHECK(static_cast<bool>(e3));
    WINPP_CHECK(!e3.message().empty());

    ::SetLastError(5);
    winpp::error e4 = winpp::CaptureLastError("five");
    WINPP_CHECK_EQ(e4.code, 5u);
    WINPP_CHECK(!e4.message().empty());
}
