#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <cstring>

WINPP_TEST_CASE("内存：虚拟内存分配、读写、保护与查询") {
    auto m = winpp::mem::alloc(4096);
    WINPP_CHECK(static_cast<bool>(m));
    if (!m) return;

    WINPP_CHECK(m.value().kind == winpp::HandleKind::memory);
    auto ptr = winpp::mem::GetPointer(m.value());
    WINPP_CHECK(static_cast<bool>(ptr));
    if (!ptr) return;
    WINPP_CHECK(ptr.value() != nullptr);

    auto sz = winpp::mem::GetSize(m.value());
    WINPP_CHECK(static_cast<bool>(sz));
    if (sz) WINPP_CHECK_EQ(sz.value(), 4096u);

    unsigned char* p = static_cast<unsigned char*>(ptr.value());
    for (int i = 0; i < 16; ++i) p[i] = static_cast<unsigned char>(i + 1);
    for (int i = 0; i < 16; ++i) WINPP_CHECK_EQ(p[i], static_cast<unsigned char>(i + 1));

    auto oldProtect = winpp::mem::protect(m.value(), winpp::mem::Protection::read_only);
    WINPP_CHECK(static_cast<bool>(oldProtect));
    if (oldProtect) WINPP_CHECK_EQ(oldProtect.value(), static_cast<unsigned long>(PAGE_READWRITE));

    auto q = winpp::mem::query(m.value());
    WINPP_CHECK(static_cast<bool>(q));
    if (q) {
        WINPP_CHECK(q.value().state == MEM_COMMIT);
        WINPP_CHECK(q.value().region_size >= 4096u);
        WINPP_CHECK(q.value().base_address == ptr.value());
        WINPP_CHECK(q.value().protect == PAGE_READONLY);
    }

    auto back = winpp::mem::protect(m.value(), winpp::mem::Protection::read_write);
    WINPP_CHECK(static_cast<bool>(back));
    if (back) WINPP_CHECK_EQ(back.value(), static_cast<unsigned long>(PAGE_READONLY));
    WINPP_CHECK_EQ(p[0], static_cast<unsigned char>(1));

    // lock/unlock 可能因工作集配额失败；这里验证调用不崩溃且无效句柄有错误。
    auto lk = winpp::mem::lock(m.value());
    auto ul = winpp::mem::unlock(m.value());
    (void)lk;
    (void)ul;

    winpp::close(m.value());
    WINPP_CHECK(!winpp::IsValid(m.value()));
}

WINPP_TEST_CASE("内存：堆分配、清零与保护限制") {
    auto h = winpp::mem::AllocHeap(128, HEAP_ZERO_MEMORY);
    WINPP_CHECK(static_cast<bool>(h));
    if (!h) return;

    WINPP_CHECK(h.value().kind == winpp::HandleKind::memory);
    auto ptr = winpp::mem::GetPointer(h.value());
    auto sz = winpp::mem::GetSize(h.value());
    WINPP_CHECK(static_cast<bool>(ptr));
    WINPP_CHECK(static_cast<bool>(sz));
    if (ptr && sz) {
        WINPP_CHECK_EQ(sz.value(), 128u);
        unsigned char* p = static_cast<unsigned char*>(ptr.value());
        for (int i = 0; i < 128; ++i) WINPP_CHECK_EQ(p[i], static_cast<unsigned char>(0));
        p[0] = 42;
    }

    // 堆块不允许页面保护修改 / 锁定
    auto pr = winpp::mem::protect(h.value(), winpp::mem::Protection::read_only);
    WINPP_CHECK(!pr);
    if (!pr) WINPP_CHECK_EQ(pr.error().code, 87u);
    auto lk = winpp::mem::lock(h.value());
    WINPP_CHECK(!lk);
    if (!lk) WINPP_CHECK_EQ(lk.error().code, 87u);

    // 堆块仍可 query
    auto q = winpp::mem::query(h.value());
    WINPP_CHECK(static_cast<bool>(q));

    winpp::close(h.value());
    WINPP_CHECK(!winpp::IsValid(h.value()));
}

WINPP_TEST_CASE("内存：零大小、无效 Handle 与错类型") {
    auto z = winpp::mem::alloc(0);
    WINPP_CHECK(!z);
    if (!z) WINPP_CHECK_EQ(z.error().code, 87u);

    auto hz = winpp::mem::AllocHeap(0);
    WINPP_CHECK(!hz);
    if (!hz) WINPP_CHECK_EQ(hz.error().code, 87u);

    winpp::handle empty;
    auto gp = winpp::mem::GetPointer(empty);
    auto gs = winpp::mem::GetSize(empty);
    auto pr = winpp::mem::protect(empty, winpp::mem::Protection::read_only);
    auto qu = winpp::mem::query(empty);
    auto lk = winpp::mem::lock(empty);
    auto ul = winpp::mem::unlock(empty);
    WINPP_CHECK(!gp);
    WINPP_CHECK(!gs);
    WINPP_CHECK(!pr);
    WINPP_CHECK(!qu);
    WINPP_CHECK(!lk);
    WINPP_CHECK(!ul);
    if (!gp) WINPP_CHECK_EQ(gp.error().code, 6u);
    if (!gs) WINPP_CHECK_EQ(gs.error().code, 6u);
    if (!pr) WINPP_CHECK_EQ(pr.error().code, 6u);
    if (!qu) WINPP_CHECK_EQ(qu.error().code, 6u);
    if (!lk) WINPP_CHECK_EQ(lk.error().code, 6u);
    if (!ul) WINPP_CHECK_EQ(ul.error().code, 6u);

    const char* path = "test_memory_wrong.txt";
    auto f = winpp::fs::open(path, winpp::fs::access::write);
    WINPP_CHECK(static_cast<bool>(f));
    if (f) {
        auto wrong = winpp::mem::GetPointer(f.value());
        WINPP_CHECK(!wrong);
        if (!wrong) WINPP_CHECK_EQ(wrong.error().code, 6u);
        winpp::close(f.value());
        WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
    }
}

WINPP_TEST_CASE("内存：系统内存状态与页参数") {
    auto st = winpp::mem::GetStatus();
    WINPP_CHECK(static_cast<bool>(st));
    if (st) {
        WINPP_CHECK(st.value().total_physical > 0ull);
        WINPP_CHECK(st.value().available_physical <= st.value().total_physical);
        WINPP_CHECK(st.value().total_virtual > 0ull);
        WINPP_CHECK(st.value().memory_load <= 100ul);
    }
    const unsigned long page = winpp::mem::PageSize();
    const unsigned long gran = winpp::mem::AllocationGranularity();
    WINPP_CHECK(page >= 4096ul);
    WINPP_CHECK(gran >= 4096ul);
    WINPP_CHECK_EQ((gran % page), 0ul);
}
