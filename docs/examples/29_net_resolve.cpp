// 29 · net：ResolveHost 与 Endpoint 工具（网络示例之一）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/29_net_resolve.cpp -o build/29_net_resolve.exe -lws2_32
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    ::SetConsoleOutputCP(CP_UTF8);

    auto list = winpp::net::ResolveHost("localhost", 80,
                                        winpp::net::AddressFamily::unspecified,
                                        winpp::net::SocketType::stream);
    if (!list) {
        std::printf("ResolveHost failed: code=%lu\n", list.error().code);
        return 0;
    }
    std::printf("localhost endpoints=%u\n", (unsigned)list.value().size());
    const std::size_t n = list.value().size() < 3 ? list.value().size() : 3;
    for (std::size_t i = 0; i < n; ++i) {
        const winpp::net::Endpoint& ep = list.value()[i];
        auto host = winpp::net::EndpointHost(ep);
        std::printf("  [%u] family=%d port=%u host=%s\n", (unsigned)i,
                    static_cast<int>(winpp::net::EndpointFamily(ep)),
                    (unsigned)winpp::net::EndpointPort(ep),
                    host ? host.value().c_str() : "?");
    }

    auto bad = winpp::net::ResolveHost("no_such_host_docs_12345.invalid", 80);
    std::printf("bad host ok=%d code=%lu\n", bad ? 1 : 0,
                bad ? 0ul : bad.error().code);

    winpp::net::Endpoint empty;
    std::printf("empty endpoint valid=%d hostOk=%d\n", empty.IsValid() ? 1 : 0,
                winpp::net::EndpointHost(empty) ? 1 : 0);
    return 0;
}
