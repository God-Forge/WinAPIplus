#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>
#include <thread>
#include <vector>

namespace {

std::string bytesToString(const std::vector<unsigned char>& v) {
    return std::string(v.begin(), v.end());
}

// 验证冻结 API：任意 InStream/OutStream 引用都能调用同一套方法。
size_t InApiSurface(winpp::io::InStream& in) {
    char buf[4];
    (void)in.Read(buf, sizeof(buf));
    (void)in.Read(static_cast<size_t>(4));
    (void)in.ReadAll();
    (void)in.ReadAsync(static_cast<size_t>(4));
    (void)in.ReadAllAsync();
    return in.IsValid() ? 1u : 0u;
}

size_t OutApiSurface(winpp::io::OutStream& out) {
    (void)out.Write(static_cast<const void*>(nullptr), static_cast<size_t>(0));
    (void)out.Write(winpp::StringView());
    (void)out.WriteAll(static_cast<const void*>(nullptr), static_cast<size_t>(0));
    (void)out.WriteAll(winpp::StringView());
    (void)out.Flush();
    (void)out.WriteAsync(std::vector<unsigned char>());
    (void)out.WriteAsync(winpp::StringView());
    (void)out.WriteAllAsync(std::vector<unsigned char>());
    (void)out.WriteAllAsync(winpp::StringView());
    (void)out.FlushAsync();
    return out.IsValid() ? 1u : 0u;
}

}  // namespace

WINPP_TEST_CASE("IO：同步文件写入与读取") {
    const char* path = "test_io_sync.txt";
    {
        auto f = winpp::fs::open(path, winpp::fs::access::read_write);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;
        winpp::io::SyncFileOutStream out(f.value());
        WINPP_CHECK(out.IsValid());
        auto w1 = out.Write(winpp::StringView("hello "));
        WINPP_CHECK(static_cast<bool>(w1));
        if (w1) WINPP_CHECK_EQ(w1.value(), 6u);
        auto w2 = out.Write(winpp::StringView("WinAPI++"));
        WINPP_CHECK(static_cast<bool>(w2));
        WINPP_CHECK(static_cast<bool>(out.WriteAll("!")));
        WINPP_CHECK(static_cast<bool>(out.Flush()));
        auto fa = out.WriteAsync(std::vector<unsigned char>{'A', 'B'});
        auto ra = fa.Wait();
        WINPP_CHECK(static_cast<bool>(ra));
        if (ra) WINPP_CHECK_EQ(ra.value(), 2u);
        // 重复 Wait 返回 taskConsumed（自有业务错误，布尔值为 true）
        auto again = fa.Wait();
        WINPP_CHECK(!again);
        if (!again) {
            WINPP_CHECK(static_cast<bool>(again.error()));
            WINPP_CHECK_EQ(again.error().code, 0u);
            WINPP_CHECK(!again.error().message().empty());
        }
        winpp::io::OutStream& base = out;
        WINPP_CHECK_EQ(OutApiSurface(base), 1u);  // 空操作不产生实际读写
    }

    {
        auto f = winpp::fs::open(path, winpp::fs::access::read);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;
        winpp::io::SyncFileInStream in(f.value());
        WINPP_CHECK(in.IsValid());
        char prefix[6] = {0};
        auto r = in.Read(prefix, 6);
        WINPP_CHECK(static_cast<bool>(r));
        if (r) WINPP_CHECK_EQ(r.value(), 6u);
        WINPP_CHECK_EQ(std::string(prefix, 6), std::string("hello "));

        auto rest = in.ReadAll();
        WINPP_CHECK(static_cast<bool>(rest));
        if (rest) WINPP_CHECK_EQ(bytesToString(rest.value()), std::string("WinAPI++!AB"));

        winpp::io::InStream& base = in;
        WINPP_CHECK_EQ(InApiSurface(base), 1u);  // 已到 EOF，后续读取立即返回
    }
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}

WINPP_TEST_CASE("IO：同步大块写入后按块读取") {
    const char* path = "test_io_large.txt";
    std::string payload;
    payload.reserve(70000);
    for (int i = 0; i < 7000; ++i) payload += "0123456789";

    {
        auto f = winpp::fs::open(path, winpp::fs::access::write);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;
        winpp::io::SyncFileOutStream out(f.value());
        WINPP_CHECK(static_cast<bool>(out.WriteAll(payload)));
        WINPP_CHECK(static_cast<bool>(out.Flush()));
    }
    {
        auto f = winpp::fs::open(path, winpp::fs::access::read);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;
        winpp::io::SyncFileInStream in(f.value());
        auto part1 = in.Read(static_cast<size_t>(30000));
        WINPP_CHECK(static_cast<bool>(part1));
        if (part1) WINPP_CHECK_EQ(part1.value().size(), 30000u);
        auto rest = in.ReadAll();
        WINPP_CHECK(static_cast<bool>(rest));
        if (rest && part1) WINPP_CHECK_EQ(part1.value().size() + rest.value().size(), payload.size());
        if (rest && part1) {
            std::vector<unsigned char> all(part1.value());
            all.insert(all.end(), rest.value().begin(), rest.value().end());
            WINPP_CHECK_EQ(bytesToString(all), payload);
        }
    }
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}

WINPP_TEST_CASE("IO：异步文件写入保序与 Flush") {
    const char* path = "test_io_async.txt";
    {
        auto f = winpp::fs::open(path, winpp::fs::access::read_write);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;
        winpp::io::AsyncFileOutStream out(f.value());
        WINPP_CHECK(out.IsValid());

        winpp::io::IoTask<size_t> t1 = out.WriteAsync(winpp::StringView("AAA"));
        winpp::io::IoTask<size_t> t2 = out.WriteAsync(winpp::StringView("BBB"));
        winpp::io::IoTask<size_t> t3 = out.WriteAsync(winpp::StringView("CCC"));
        winpp::io::IoTask<void> tw = out.WriteAllAsync(winpp::StringView("DDD"));
        winpp::io::IoTask<void> tf = out.FlushAsync();
        WINPP_CHECK(t1.IsValid());
        WINPP_CHECK(tf.WaitFor(5000));

        auto r1 = t1.Wait();
        auto r2 = t2.Wait();
        auto r3 = t3.Wait();
        auto rw = tw.Wait();
        auto rf = tf.Wait();
        WINPP_CHECK(static_cast<bool>(r1));
        WINPP_CHECK(static_cast<bool>(r2));
        WINPP_CHECK(static_cast<bool>(r3));
        WINPP_CHECK(static_cast<bool>(rw));
        WINPP_CHECK(static_cast<bool>(rf));
        if (r1) WINPP_CHECK_EQ(r1.value(), 3u);
        if (r2) WINPP_CHECK_EQ(r2.value(), 3u);
        if (r3) WINPP_CHECK_EQ(r3.value(), 3u);
    }

    {
        auto f = winpp::fs::open(path, winpp::fs::access::read);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;
        winpp::io::SyncFileInStream in(f.value());
        auto all = in.ReadAll();
        WINPP_CHECK(static_cast<bool>(all));
        if (all) WINPP_CHECK_EQ(bytesToString(all.value()), std::string("AAABBBCCCDDD"));
    }
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}

WINPP_TEST_CASE("IO：异步文件读取顺序与 WaitFor") {
    const char* path = "test_io_async_in.txt";
    {
        auto f = winpp::fs::open(path, winpp::fs::access::write);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;
        winpp::io::SyncFileOutStream out(f.value());
        WINPP_CHECK(static_cast<bool>(out.WriteAll("abcdefghij")));
        WINPP_CHECK(static_cast<bool>(out.Flush()));
    }
    {
        auto f = winpp::fs::open(path, winpp::fs::access::read);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;
        winpp::io::AsyncFileInStream in(f.value());
        WINPP_CHECK(in.IsValid());

        auto t1 = in.ReadAsync(static_cast<size_t>(3));
        auto t2 = in.ReadAsync(static_cast<size_t>(4));
        auto t3 = in.ReadAllAsync();
        WINPP_CHECK(t1.WaitFor(5000));
        auto r1 = t1.Wait();
        auto r2 = t2.Wait();
        auto r3 = t3.Wait();
        WINPP_CHECK(static_cast<bool>(r1));
        WINPP_CHECK(static_cast<bool>(r2));
        WINPP_CHECK(static_cast<bool>(r3));
        if (r1) WINPP_CHECK_EQ(bytesToString(r1.value()), std::string("abc"));
        if (r2) WINPP_CHECK_EQ(bytesToString(r2.value()), std::string("defg"));
        if (r3) WINPP_CHECK_EQ(bytesToString(r3.value()), std::string("hij"));

        // 异步流上的同步 API 也保持串行顺序（已到 EOF）
        auto eofRead = in.Read(static_cast<size_t>(4));
        WINPP_CHECK(static_cast<bool>(eofRead));
        if (eofRead) WINPP_CHECK_EQ(eofRead.value().size(), 0u);
    }
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}

WINPP_TEST_CASE("IO：控制台句柄、方向与流类型校验") {
    auto inH = winpp::io::GetConsoleIn();
    auto outH = winpp::io::GetConsoleOut();
    auto errH = winpp::io::GetConsoleErr();
    WINPP_CHECK(static_cast<bool>(inH));
    WINPP_CHECK(static_cast<bool>(outH));
    WINPP_CHECK(static_cast<bool>(errH));
    if (!inH || !outH || !errH) return;

    WINPP_CHECK(inH.value().kind == winpp::HandleKind::console);
    WINPP_CHECK(outH.value().kind == winpp::HandleKind::console);
    WINPP_CHECK(errH.value().kind == winpp::HandleKind::console);

    winpp::io::SyncConsoleInStream in(inH.value());
    winpp::io::SyncConsoleOutStream out(outH.value());
    winpp::io::SyncConsoleOutStream err(errH.value());
    winpp::io::AsyncConsoleOutStream aout(outH.value());
    WINPP_CHECK(in.IsValid());
    WINPP_CHECK(out.IsValid());
    WINPP_CHECK(err.IsValid());
    WINPP_CHECK(aout.IsValid());

    // 方向不匹配必须构造出无效流
    winpp::io::SyncConsoleOutStream wrongOut(inH.value());
    winpp::io::SyncConsoleInStream wrongIn(outH.value());
    WINPP_CHECK(!wrongOut.IsValid());
    WINPP_CHECK(!wrongIn.IsValid());

    // 句柄类别不匹配必须无效
    winpp::handle empty;
    winpp::io::SyncConsoleInStream emptyIn(empty);
    WINPP_CHECK(!emptyIn.IsValid());
    auto badRead = emptyIn.ReadAll();
    WINPP_CHECK(!badRead);
    if (!badRead) WINPP_CHECK_EQ(badRead.error().code, 6u);

    auto invalidTask = winpp::io::IoTask<int>();
    WINPP_CHECK(!invalidTask.IsValid());
    auto tr = invalidTask.Wait();
    WINPP_CHECK(!tr);
    if (!tr) {
        WINPP_CHECK(static_cast<bool>(tr.error()));
        WINPP_CHECK(!tr.error().message().empty());
    }

    // 控制台输出流：空写/空 Flush 不产生实际输出
    auto w0 = out.Write(winpp::StringView());
    WINPP_CHECK(static_cast<bool>(w0));
    if (w0) WINPP_CHECK_EQ(w0.value(), 0u);
    WINPP_CHECK(static_cast<bool>(out.Flush()));
    auto aw = aout.WriteAsync(winpp::StringView());
    auto ar = aw.Wait();
    WINPP_CHECK(static_cast<bool>(ar));
    auto af = aout.Flush();
    WINPP_CHECK(static_cast<bool>(af));
}

WINPP_TEST_CASE("IO：文件与错误句柄类型拒绝") {
    const char* path = "test_io_invalid.txt";
    auto f = winpp::fs::open(path, winpp::fs::access::write);
    WINPP_CHECK(static_cast<bool>(f));
    if (!f) return;

    // 文件 Handle 传给 Console 版本 -> 无效
    winpp::io::SyncConsoleInStream badIn(f.value());
    winpp::io::SyncConsoleOutStream badOut(f.value());
    WINPP_CHECK(!badIn.IsValid());
    WINPP_CHECK(!badOut.IsValid());

    // 无效 Handle 传给 File 版本 -> 操作错误码 6
    winpp::handle empty;
    winpp::io::SyncFileOutStream badFile(empty);
    WINPP_CHECK(!badFile.IsValid());
    auto w = badFile.WriteAll("x");
    WINPP_CHECK(!w);
    if (!w) WINPP_CHECK_EQ(w.error().code, 6u);

    auto t = badFile.WriteAsync(winpp::StringView("x"));
    auto r = t.Wait();
    WINPP_CHECK(!r);
    if (!r) WINPP_CHECK_EQ(r.error().code, 6u);

    winpp::close(f.value());
    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}

WINPP_TEST_CASE("IO：flush 显式等待当前队列任务完成") {
    const char* path = "test_io_flush.txt";

    {
        auto f = winpp::fs::open(path, winpp::fs::access::read_write);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;

        winpp::io::AsyncFileOutStream out(f.value());
        WINPP_CHECK(out.IsValid());
        auto t1 = out.WriteAsync(winpp::StringView("AAA"));
        auto t2 = out.WriteAsync(winpp::StringView("BBB"));
        auto t3 = out.WriteAsync(winpp::StringView("CCC"));

        auto fres = out.flush();
        WINPP_CHECK(static_cast<bool>(fres));
        // flush 返回时，调用前已提交的三个任务都必须完成
        WINPP_CHECK(t1.IsReady());
        WINPP_CHECK(t2.IsReady());
        WINPP_CHECK(t3.IsReady());

        auto r1 = t1.Wait();
        auto r2 = t2.Wait();
        auto r3 = t3.Wait();
        WINPP_CHECK(static_cast<bool>(r1));
        WINPP_CHECK(static_cast<bool>(r2));
        WINPP_CHECK(static_cast<bool>(r3));
        if (r1) WINPP_CHECK_EQ(r1.value(), 3u);
        if (r2) WINPP_CHECK_EQ(r2.value(), 3u);
        if (r3) WINPP_CHECK_EQ(r3.value(), 3u);

        // 队列已空时再次 flush 也应立即成功
        WINPP_CHECK(static_cast<bool>(out.flush()));
    }

    {
        auto f = winpp::fs::open(path, winpp::fs::access::read);
        WINPP_CHECK(static_cast<bool>(f));
        if (!f) return;

        winpp::io::AsyncFileInStream in(f.value());
        WINPP_CHECK(in.IsValid());
        auto t1 = in.ReadAsync(static_cast<std::size_t>(3));
        auto t2 = in.ReadAsync(static_cast<std::size_t>(3));

        auto fres = in.flush();
        WINPP_CHECK(static_cast<bool>(fres));
        WINPP_CHECK(t1.IsReady());
        WINPP_CHECK(t2.IsReady());

        auto r1 = t1.Wait();
        auto r2 = t2.Wait();
        WINPP_CHECK(static_cast<bool>(r1));
        WINPP_CHECK(static_cast<bool>(r2));
        if (r1) WINPP_CHECK_EQ(bytesToString(r1.value()), std::string("AAA"));
        if (r2) WINPP_CHECK_EQ(bytesToString(r2.value()), std::string("BBB"));
        WINPP_CHECK(static_cast<bool>(in.flush()));
    }

    {
        winpp::handle empty;
        winpp::io::SyncFileInStream bad(empty);
        auto fr = bad.flush();
        WINPP_CHECK(!fr);
        if (!fr) WINPP_CHECK_EQ(fr.error().code, 6u);

        winpp::io::AsyncFileInStream badAsync(empty);
        auto fa = badAsync.flush();
        WINPP_CHECK(!fa);
        if (!fa) WINPP_CHECK_EQ(fa.error().code, 6u);
    }

    WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
}
