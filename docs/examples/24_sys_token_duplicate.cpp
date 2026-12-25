// 24 · sys：复制模拟令牌、模拟登录与恢复（令牌示例之二）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/24_sys_token_duplicate.cpp -o build/24_sys_token_duplicate.exe -ladvapi32
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);
    auto tok = winpp::sys::TokenOpenProcess(TOKEN_QUERY | TOKEN_DUPLICATE | TOKEN_IMPERSONATE);
    if (!tok) {
        std::printf("open token failed: code=%lu\n", tok.error().code);
        return 0;
    }

    auto dup = winpp::sys::TokenDuplicate(
        tok.value(), TOKEN_ALL_ACCESS,
        winpp::sys::TokenType::impersonation,
        winpp::sys::ImpersonationLevel::impersonation);
    if (!dup) {
        std::printf("TokenDuplicate failed: code=%lu\n", dup.error().code);
        return 0;
    }

    auto imp = winpp::sys::TokenImpersonate(dup.value());
    std::printf("TokenImpersonate ok=%d\n", imp ? 1 : 0);
    if (imp) {
        auto threadTok = winpp::sys::TokenOpenThread(TOKEN_QUERY);
        std::printf("thread token kind=%u valid=%d\n",
                    threadTok ? static_cast<unsigned>(threadTok.value().kind) : 0u,
                    threadTok ? (winpp::IsValid(threadTok.value()) ? 1 : 0) : 0);
        if (threadTok) winpp::close(threadTok.value());
        auto rev = winpp::sys::TokenRevertToSelf();
        std::printf("TokenRevertToSelf ok=%d\n", rev ? 1 : 0);
    }

    winpp::close(dup.value());
    winpp::close(tok.value());
    return 0;
}
