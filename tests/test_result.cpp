#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>
#include <utility>

WINPP_TEST_CASE("Result<int> 成功路径") {
    winpp::Result<int> r(42);
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK(static_cast<bool>(r));
    WINPP_CHECK_EQ(r.Value(), 42);
}

WINPP_TEST_CASE("Result<int> 失败路径") {
    winpp::Result<int> r(winpp::Error(5, "测试上下文"));
    WINPP_CHECK(!r.HasValue());
    WINPP_CHECK(!static_cast<bool>(r));
    WINPP_CHECK_EQ(r.Error().Code, 5u);
}

WINPP_TEST_CASE("Result<std::string> 移动构造与析构") {
    winpp::Result<std::string> a(std::string("你好"));
    winpp::Result<std::string> b(std::move(a));
    WINPP_CHECK(b.HasValue());
    WINPP_CHECK_EQ(b.Value(), std::string("你好"));
}

WINPP_TEST_CASE("Result<std::string> 赋值切换状态") {
    winpp::Result<std::string> r(std::string("甲"));
    r = winpp::Result<std::string>(winpp::Error(7));
    WINPP_CHECK(!r.HasValue());
    WINPP_CHECK_EQ(r.Error().Code, 7u);

    r = winpp::Result<std::string>(std::string("乙"));
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.Value(), std::string("乙"));
}

WINPP_TEST_CASE("Result<void> 成功与失败") {
    winpp::Result<void> good;
    WINPP_CHECK(good.HasValue());
    WINPP_CHECK(static_cast<bool>(good));

    winpp::Result<void> bad(winpp::Error(2));
    WINPP_CHECK(!bad);
    WINPP_CHECK_EQ(bad.Error().Code, 2u);
}

WINPP_TEST_CASE("Ok() / Fail() 工厂") {
    auto a = winpp::Ok(7);
    WINPP_CHECK(a.HasValue());
    WINPP_CHECK_EQ(a.Value(), 7);

    auto b = winpp::Fail(winpp::Error(1));
    WINPP_CHECK(!b);
}

WINPP_TEST_CASE("ValueOr 回退值") {
    winpp::Result<int> good(10);
    WINPP_CHECK_EQ(good.ValueOr(99), 10);

    winpp::Result<int> bad(winpp::Error(3));
    WINPP_CHECK_EQ(bad.ValueOr(99), 99);
}
