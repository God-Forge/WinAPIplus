// 01 · core：error / result / WINPP_TRY 错误传播
//
// 编译（MinGW，无预编译库；默认 header-only）：
//   g++ -std=c++17 -I include docs/examples/01_core_error_result.cpp -o build/01_core_error_result.exe
#include <winpp/winpp.hpp>

#include <cstdio>
#include <string>

static std::string toStr(winpp::StringView sv) {
    return std::string(sv.data(), sv.size());
}

static winpp::result<int> parsePositive(int n) {
    if (n < 0) return winpp::error(87u, "parsePositive"); // ERROR_INVALID_PARAMETER
    return winpp::Ok(n);
}

// WINPP_TRY：expr 失败时把 error 直接 return 给调用者，成功则绑定值
static winpp::result<int> doubleIt(int n) {
    WINPP_TRY(v, parsePositive(n));
    return winpp::Ok(v * 2);
}

static winpp::result<void> ensureNonZero(int n) {
    if (n == 0) return winpp::error(87u, "ensureNonZero");
    return winpp::result<void>();
}

// WINPP_TRY_VOID：只做失败短路，不绑定值
static winpp::result<int> checkedTriple(int n) {
    WINPP_TRY_VOID(ensureNonZero(n));
    return winpp::Ok(n * 3);
}

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    // ---- 构造与取值 ----
    winpp::result<int> r = winpp::Ok(21);
    std::printf("ok: HasValue=%d value=%d\n", r.HasValue() ? 1 : 0, r.value());

    // ---- 链式变换：map / AndThen / ValueOr ----
    winpp::result<int> mapped = winpp::Ok(21).map([](int v) { return v * 2; });
    winpp::result<int> chained = mapped.AndThen([](int v) -> winpp::result<int> {
        return doubleIt(v);
    });
    std::printf("map + AndThen: %d\n", chained.value());

    winpp::result<int> bad = winpp::error(2u, "demo");
    std::printf("ValueOr on failure: %d\n", bad.ValueOr(-1));

    // ---- error 字段与延迟格式化 message() ----
    if (!bad) {
        const winpp::error& e = bad.error();
        std::printf("error: code=%lu context=%s message=%s\n",
                    e.code, toStr(e.context).c_str(), e.message().c_str());
    }

    // ---- 错误码判定与捕获 ----
    std::printf("IsNotFound(2)=%d IsAccessDenied(5)=%d IsAlreadyExists(183)=%d\n",
                winpp::IsNotFound(winpp::error(2u)) ? 1 : 0,
                winpp::IsAccessDenied(winpp::error(5u)) ? 1 : 0,
                winpp::IsAlreadyExists(winpp::error(183u)) ? 1 : 0);
    std::printf("FormatWin32Message(2)=%s\n", winpp::FormatWin32Message(2u).c_str());

    // CaptureLastError 读取当前线程的 GetLastError()（这里没有失败调用，所以可能为 0）
    ::SetLastError(ERROR_ACCESS_DENIED);
    winpp::error last = winpp::CaptureLastError("demo");
    std::printf("CaptureLastError: code=%lu message=%s\n",
                last.code, last.message().c_str());

    // ---- fail() 与 result<void> ----
    winpp::result<void> f = winpp::fail(winpp::error(5u, "demo"));
    std::printf("fail(): HasValue=%d code=%lu\n",
                f.HasValue() ? 1 : 0, f.error().code);

    // ---- 宏短路 ----
    winpp::result<int> okCase = doubleIt(5);
    winpp::result<int> badCase = doubleIt(-1);
    std::printf("WINPP_TRY ok=%d, failure code=%lu\n",
                okCase.value(), badCase.error().code);

    winpp::result<int> zeroCase = checkedTriple(0);
    std::printf("WINPP_TRY_VOID failure code=%lu\n", zeroCase.error().code);
    return 0;
}
