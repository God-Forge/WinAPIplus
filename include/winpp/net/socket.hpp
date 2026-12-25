// WinAPI++ 网络 API（Winsock 2）：TCP / UDP / DNS / 地址端点
//
// 套接字使用统一 winpp::handle（HandleKind::socket）：
//   - InternalSocketHandle 持有 SOCKET，最后一个 handle 副本释放时 closesocket；
//   - WSAStartup/WSACleanup 由内部引用计数状态机自动管理，无需调用方初始化；
//   - 所有阻塞/非阻塞细节沿用 Winsock 语义；错误码使用 WSAGetLastError()。
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/error.hpp>
#include <winpp/core/handle.hpp>
#include <winpp/core/result.hpp>
#include <winpp/core/string.hpp>

#include <cstddef>
#include <vector>

namespace winpp {
namespace net {

enum class AddressFamily : int {
    unspecified = AF_UNSPEC,
    inet = AF_INET,
    inet6 = AF_INET6
};

enum class SocketType : int {
    stream = SOCK_STREAM,
    datagram = SOCK_DGRAM,
    raw = SOCK_RAW
};

enum class Protocol : int {
    unspecified = 0,
    tcp = IPPROTO_TCP,
    udp = IPPROTO_UDP
};

enum class ShutdownHow : int {
    receive = SD_RECEIVE,
    send = SD_SEND,
    both = SD_BOTH
};

// 通用端点（IPv4 / IPv6 均可）；由 ResolveHost / Accept / Get*Endpoint 产生。
struct Endpoint {
    sockaddr_storage storage;
    int length;

    Endpoint() noexcept : storage(), length(0) {}
    bool IsValid() const noexcept {
        return length > 0 && length <= static_cast<int>(sizeof(sockaddr_storage));
    }
};

// ---- 套接字创建（返回 HandleKind::socket）----
WINPP_NODISCARD WINPP_API result<handle> OpenSocket(
    AddressFamily family, SocketType type, Protocol protocol = Protocol::unspecified);

// ---- 绑定 / 监听 / 接收 / 连接 ----
// host 为空表示任意本地地址（INADDR_ANY / in6addr_any）。
WINPP_NODISCARD WINPP_API result<void> BindSocket(
    const handle& sock, StringView host, unsigned short port);
WINPP_NODISCARD WINPP_API result<void> BindSocket(
    const handle& sock, const Endpoint& endpoint);

WINPP_NODISCARD WINPP_API result<void> ListenSocket(
    const handle& sock, int backlog = SOMAXCONN);
WINPP_NODISCARD WINPP_API result<handle> AcceptSocket(const handle& listener);

WINPP_NODISCARD WINPP_API result<void> ConnectSocket(
    const handle& sock, StringView host, unsigned short port);
WINPP_NODISCARD WINPP_API result<void> ConnectSocket(
    const handle& sock, const Endpoint& endpoint);

// ---- TCP 发送 / 接收（流式；发送可能部分完成）----
WINPP_NODISCARD WINPP_API result<std::size_t> SendSocket(
    const handle& sock, const void* data, std::size_t size, int flags = 0);
WINPP_NODISCARD WINPP_API result<void> SendAllSocket(
    const handle& sock, const void* data, std::size_t size);
WINPP_NODISCARD WINPP_API result<std::size_t> ReceiveSocket(
    const handle& sock, void* buffer, std::size_t size, int flags = 0);

// ---- UDP 发送 / 接收 ----
WINPP_NODISCARD WINPP_API result<std::size_t> SendToSocket(
    const handle& sock, const void* data, std::size_t size,
    const Endpoint& peer, int flags = 0);
WINPP_NODISCARD WINPP_API result<std::size_t> ReceiveFromSocket(
    const handle& sock, void* buffer, std::size_t size,
    Endpoint& peer, int flags = 0);

// ---- 关闭发送/接收方向（不释放套接字；释放由 handle RAII 完成）----
WINPP_NODISCARD WINPP_API result<void> ShutdownSocket(
    const handle& sock, ShutdownHow how = ShutdownHow::both);

// ---- 套接字选项 ----
WINPP_NODISCARD WINPP_API result<void> SetSocketOption(
    const handle& sock, int level, int option, const void* value, int length);
WINPP_NODISCARD WINPP_API result<std::vector<unsigned char> > GetSocketOption(
    const handle& sock, int level, int option, int length);
// 0 表示不超时（阻塞）；单位毫秒。
WINPP_NODISCARD WINPP_API result<void> SetSocketTimeout(
    const handle& sock, unsigned long timeout_ms, bool receive = true);
WINPP_NODISCARD WINPP_API result<void> SetSocketNonBlocking(
    const handle& sock, bool enabled);
WINPP_NODISCARD WINPP_API result<void> SetSocketReuseAddress(
    const handle& sock, bool enabled);
WINPP_NODISCARD WINPP_API result<void> SetSocketNoDelay(
    const handle& sock, bool enabled);

// ---- 端点查询与 DNS ----
WINPP_NODISCARD WINPP_API result<Endpoint> GetSocketLocalEndpoint(const handle& sock);
WINPP_NODISCARD WINPP_API result<Endpoint> GetSocketPeerEndpoint(const handle& sock);

WINPP_NODISCARD WINPP_API result<std::vector<Endpoint> > ResolveHost(
    StringView host, unsigned short port,
    AddressFamily family = AddressFamily::unspecified,
    SocketType type = SocketType::stream);

WINPP_NODISCARD WINPP_API AddressFamily EndpointFamily(const Endpoint& ep) noexcept;
WINPP_NODISCARD WINPP_API unsigned short EndpointPort(const Endpoint& ep) noexcept;
WINPP_NODISCARD WINPP_API result<String> EndpointHost(const Endpoint& ep);

// 原生 SOCKET（逃生通道；调用方不得 closesocket，否则破坏 RAII）。
WINPP_NODISCARD WINPP_API result<SOCKET> SocketGetNative(const handle& sock);

}  // namespace net
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/socket.inl>
#endif
