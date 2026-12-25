// 30 · net：TCP 回环连接与收发（网络示例之二）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/30_net_tcp_loopback.cpp -o build/30_net_tcp_loopback.exe -lws2_32
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    auto listener = winpp::net::OpenSocket(winpp::net::AddressFamily::inet,
                                           winpp::net::SocketType::stream,
                                           winpp::net::Protocol::tcp);
    if (!listener) {
        std::printf("OpenSocket listener failed: code=%lu\n", listener.error().code);
        return 0;
    }
    (void)winpp::net::SetSocketReuseAddress(listener.value(), true);
    if (!winpp::net::BindSocket(listener.value(), "127.0.0.1", 0) ||
        !winpp::net::ListenSocket(listener.value(), 1)) {
        std::printf("bind/listen failed\n");
        return 0;
    }

    auto local = winpp::net::GetSocketLocalEndpoint(listener.value());
    if (!local) return 0;
    const unsigned short port = winpp::net::EndpointPort(local.value());
    std::printf("listener bound port=%u\n", (unsigned)port);

    auto client = winpp::net::OpenSocket(winpp::net::AddressFamily::inet,
                                         winpp::net::SocketType::stream,
                                         winpp::net::Protocol::tcp);
    if (!client) return 0;
    auto connected = winpp::net::ConnectSocket(client.value(), "127.0.0.1", port);
    auto server = winpp::net::AcceptSocket(listener.value());
    std::printf("connect=%d accept=%d\n", connected ? 1 : 0, server ? 1 : 0);
    if (!server) return 0;

    (void)winpp::net::SetSocketTimeout(client.value(), 3000u, true);
    auto sent = winpp::net::SendAllSocket(client.value(), "ping", 4);
    char buf[16] = {0};
    auto got = winpp::net::ReceiveSocket(server.value(), buf, sizeof(buf));
    std::printf("send=%d recv=[%.*s]\n", sent ? 1 : 0,
                got ? (int)got.value() : 0, buf);

    auto reply = winpp::net::SendSocket(server.value(), "pong", 4);
    char back[16] = {0};
    auto gotBack = winpp::net::ReceiveSocket(client.value(), back, sizeof(back));
    std::printf("reply=%d recv=[%.*s]\n", reply ? 1 : 0,
                gotBack ? (int)gotBack.value() : 0, back);

    (void)winpp::net::ShutdownSocket(server.value(), winpp::net::ShutdownHow::both);
    winpp::close(client.value());
    winpp::close(server.value());
    winpp::close(listener.value());
    return 0;
}
