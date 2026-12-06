#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

// ---------------------------------------------------------------
// map / AndThen
// ---------------------------------------------------------------
WINPP_TEST_CASE("map：成功时变换值") {
    auto r = winpp::Ok(21).map([](int v) { return v * 2; });
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.value(), 42);
}

WINPP_TEST_CASE("map：失败时原样传递错误") {
    winpp::result<int> bad(winpp::error(7, "map 测试"));
    auto r = bad.map([](int v) { return v * 2; });
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.error().code, 7u);
}

WINPP_TEST_CASE("map：改变值类型") {
    auto r = winpp::Ok(123).map([](int v) { return std::to_string(v); });
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.value(), std::string("123"));
}

WINPP_TEST_CASE("AndThen：成功时衔接") {
    auto r = winpp::Ok(10).AndThen([](int v) -> winpp::result<std::string> {
        return winpp::Ok(std::to_string(v + 1));
    });
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.value(), std::string("11"));
}

WINPP_TEST_CASE("AndThen：前一步失败则短路") {
    bool called = false;
    auto r = winpp::result<int>(winpp::error(3))
                 .AndThen([&called](int v) -> winpp::result<int> {
                     called = true;
                     return winpp::Ok(v);
                 });
    WINPP_CHECK(!called);
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.error().code, 3u);
}

WINPP_TEST_CASE("AndThen：后一步失败也传递错误") {
    auto r = winpp::Ok(1).AndThen([](int) -> winpp::result<int> {
        return winpp::result<int>(winpp::error(11));
    });
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.error().code, 11u);
}

// ---------------------------------------------------------------
// WINPP_TRY
// ---------------------------------------------------------------
namespace {

winpp::result<int> halve(int v) {
    if (v % 2 != 0) return winpp::error(100, "halve");
    return winpp::Ok(v / 2);
}

winpp::result<int> quarter(int v) {
    WINPP_TRY(h, halve(v));
    WINPP_TRY(q, halve(h));
    return winpp::Ok(q);
}

winpp::result<void> require_positive(int v) {
    if (v <= 0) return winpp::error(101, "require_positive");
    return winpp::result<void>();
}

winpp::result<int> checked_double(int v) {
    WINPP_TRY_VOID(require_positive(v));
    return winpp::Ok(v * 2);
}

}  // namespace

WINPP_TEST_CASE("WINPP_TRY：成功链路") {
    auto r = quarter(8);
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.value(), 2);
}

WINPP_TEST_CASE("WINPP_TRY：中途短路并保留错误码") {
    auto r = quarter(6);  // 6 -> 3，第二次 halve 失败
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.error().code, 100u);
}

WINPP_TEST_CASE("WINPP_TRY：result<void> 也能传播") {
    WINPP_CHECK(checked_double(5).HasValue());
    auto bad = checked_double(-1);
    WINPP_CHECK(!bad);
    WINPP_CHECK_EQ(bad.error().code, 101u);
}

// ---------------------------------------------------------------
// result<void>::AndThen
// ---------------------------------------------------------------
WINPP_TEST_CASE("result<void> AndThen：成功衔接") {
    auto r = winpp::result<void>().AndThen([]() -> winpp::result<int> {
        return winpp::Ok(5);
    });
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.value(), 5);
}

WINPP_TEST_CASE("result<void> AndThen：失败短路") {
    auto r = winpp::fail(winpp::error(13)).AndThen([]() -> winpp::result<int> {
        return winpp::Ok(5);
    });
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.error().code, 13u);
}
