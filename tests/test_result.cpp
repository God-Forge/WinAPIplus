#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <string>
#include <utility>

WINPP_TEST_CASE("result<int> 成功路径") {
    winpp::result<int> r(42);
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK(static_cast<bool>(r));
    WINPP_CHECK_EQ(r.value(), 42);
}

WINPP_TEST_CASE("result<int> 失败路径") {
    winpp::result<int> r(winpp::error(5, "测试上下文"));
    WINPP_CHECK(!r.HasValue());
    WINPP_CHECK(!static_cast<bool>(r));
    WINPP_CHECK_EQ(r.error().code, 5u);
}

WINPP_TEST_CASE("result<std::string> 移动构造与析构") {
    winpp::result<std::string> a(std::string("你好"));
    winpp::result<std::string> b(std::move(a));
    WINPP_CHECK(b.HasValue());
    WINPP_CHECK_EQ(b.value(), std::string("你好"));
}

WINPP_TEST_CASE("result<std::string> 赋值切换状态") {
    winpp::result<std::string> r(std::string("甲"));
    r = winpp::result<std::string>(winpp::error(7));
    WINPP_CHECK(!r.HasValue());
    WINPP_CHECK_EQ(r.error().code, 7u);

    r = winpp::result<std::string>(std::string("乙"));
    WINPP_CHECK(r.HasValue());
    WINPP_CHECK_EQ(r.value(), std::string("乙"));
}

WINPP_TEST_CASE("result<void> 成功与失败") {
    winpp::result<void> good;
    WINPP_CHECK(good.HasValue());
    WINPP_CHECK(static_cast<bool>(good));

    winpp::result<void> bad(winpp::error(2));
    WINPP_CHECK(!bad);
    WINPP_CHECK_EQ(bad.error().code, 2u);
}

WINPP_TEST_CASE("Ok() / fail() 工厂") {
    auto a = winpp::Ok(7);
    WINPP_CHECK(a.HasValue());
    WINPP_CHECK_EQ(a.value(), 7);

    auto b = winpp::fail(winpp::error(1));
    WINPP_CHECK(!b);
}

WINPP_TEST_CASE("ValueOr 回退值") {
    winpp::result<int> good(10);
    WINPP_CHECK_EQ(good.ValueOr(99), 10);

    winpp::result<int> bad(winpp::error(3));
    WINPP_CHECK_EQ(bad.ValueOr(99), 99);
}
