#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>

// ---------------------------------------------------------------
// map / AndThen
// ---------------------------------------------------------------
WINPP_TEST_CASE("map：成功时变换值") {
    auto r = winpp::Ok(21).map([](int v) { return v * 2; });
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.Value(), 42);
}

WINPP_TEST_CASE("map：失败时原样传递错误") {
    winpp::Result<int> bad(winpp::Error(7, "map 测试"));
    auto r = bad.map([](int v) { return v * 2; });
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.Error().Code, 7u);
}

WINPP_TEST_CASE("map：改变值类型") {
    auto r = winpp::Ok(123).map([](int v) { return std::to_string(v); });
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.Value(), std::string("123"));
}

WINPP_TEST_CASE("AndThen：成功时衔接") {
    auto r = winpp::Ok(10).AndThen([](int v) -> winpp::Result<std::string> {
        return winpp::Ok(std::to_string(v + 1));
    });
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.Value(), std::string("11"));
}

WINPP_TEST_CASE("AndThen：前一步失败则短路") {
    bool called = false;
    auto r = winpp::Result<int>(winpp::Error(3))
                 .AndThen([&called](int v) -> winpp::Result<int> {
                     called = true;
                     return winpp::Ok(v);
                 });
    WINPP_CHECK(!called);
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.Error().Code, 3u);
}

WINPP_TEST_CASE("AndThen：后一步失败也传递错误") {
    auto r = winpp::Ok(1).AndThen([](int) -> winpp::Result<int> {
        return winpp::Result<int>(winpp::Error(11));
    });
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.Error().Code, 11u);
}

// ---------------------------------------------------------------
// WINPP_TRY
// ---------------------------------------------------------------
namespace {

winpp::Result<int> halve(int v) {
    if (v % 2 != 0) return winpp::Error(100, "halve");
    return winpp::Ok(v / 2);
}

winpp::Result<int> quarter(int v) {
    WINPP_TRY(h, halve(v));
    WINPP_TRY(q, halve(h));
    return winpp::Ok(q);
}

winpp::Result<void> require_positive(int v) {
    if (v <= 0) return winpp::Error(101, "require_positive");
    return winpp::Result<void>();
}

winpp::Result<int> checked_double(int v) {
    WINPP_TRY_VOID(require_positive(v));
    return winpp::Ok(v * 2);
}

}  // namespace

WINPP_TEST_CASE("WINPP_TRY：成功链路") {
    auto r = quarter(8);
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.Value(), 2);
}

WINPP_TEST_CASE("WINPP_TRY：中途短路并保留错误码") {
    auto r = quarter(6);  // 6 -> 3，第二次 halve 失败
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.Error().Code, 100u);
}

WINPP_TEST_CASE("WINPP_TRY：Result<void> 也能传播") {
    WINPP_CHECK(checked_double(5).HasValue());
    auto bad = checked_double(-1);
    WINPP_CHECK(!bad);
    WINPP_CHECK_EQ(bad.Error().Code, 101u);
}

// ---------------------------------------------------------------
// Result<void>::AndThen
// ---------------------------------------------------------------
WINPP_TEST_CASE("Result<void> AndThen：成功衔接") {
    auto r = winpp::Result<void>().AndThen([]() -> winpp::Result<int> {
        return winpp::Ok(5);
    });
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.Value(), 5);
}

WINPP_TEST_CASE("Result<void> AndThen：失败短路") {
    auto r = winpp::Fail(winpp::Error(13)).AndThen([]() -> winpp::Result<int> {
        return winpp::Ok(5);
    });
    WINPP_CHECK(!r);
    WINPP_CHECK_EQ(r.Error().Code, 13u);
}
