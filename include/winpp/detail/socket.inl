// 唯一实现源：Winsock 2 网络 API（全部 inline，三形态共用）
#include <winpp/net/socket.hpp>

#include <windows.h>

#include <climits>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace winpp {
namespace detail {

// 进程级 Winsock 引用计数：每个 socket 句柄 / DNS 解析持有一次租约。
class WinsockState {
public:
    static WinsockState& Instance() {
        static WinsockState* instance = new WinsockState();
        return *instance;
    }

    result<void> Acquire() {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_refs == 0) {
            WSADATA data;
            ::ZeroMemory(&data, sizeof(data));
            const int rc = ::WSAStartup(MAKEWORD(2, 2), &data);
            if (rc != 0) return winpp::error(static_cast<unsigned long>(rc), "WSAStartup");
        }
        ++m_refs;
        return result<void>();
    }

    void Release() noexcept {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_refs == 0) return;
        --m_refs;
        if (m_refs == 0) ::WSACleanup();
    }

private:
    WinsockState() : m_refs(0) {}

    std::mutex m_mutex;
    unsigned int m_refs;
};

// HandleKind::socket 的真实对象：拥有 SOCKET，并持有 Winsock 运行期租约。
struct InternalSocketHandle : InternalHandleBase {
    SOCKET m_socket;

    explicit InternalSocketHandle(SOCKET s) noexcept : m_socket(s) {}

    ~InternalSocketHandle() {
        if (m_socket != INVALID_SOCKET) {
            ::closesocket(m_socket);
            WinsockState::Instance().Release();
        }
    }

    bool IsAlive() const noexcept override { return m_socket != INVALID_SOCKET; }
};

}  // namespace detail

namespace net {
namespace detail {

inline winpp::error CaptureWsaError(const char* context) {
    const int code = ::WSAGetLastError();
    if (code == 0) {
        return winpp::MakeError(winpp::WinPPErrorCode::lastErrorUnavailable, context);
    }
    return winpp::error(static_cast<unsigned long>(code), context);
}

inline std::shared_ptr<winpp::detail::InternalSocketHandle> ResolveSocket(
    const handle& h, const char* context) {
    (void)context;
    return winpp::detail::resolveHandle<winpp::detail::InternalSocketHandle>(
        h, winpp::HandleKind::socket);
}

inline result<std::vector<Endpoint> > ResolveEndpoints(
    StringView host, unsigned short port, AddressFamily family,
    SocketType type, bool passive) {
    auto lease = winpp::detail::WinsockState::Instance().Acquire();
    if (!lease) return lease.error();

    struct ReleaseGuard {
        ~ReleaseGuard() noexcept { winpp::detail::WinsockState::Instance().Release(); }
    } guard;

    std::string hostName;
    const char* node = nullptr;
    if (!host.empty()) {
        hostName.assign(host.data(), host.size());
        node = hostName.c_str();
    }

    const std::string portText = std::to_string(static_cast<unsigned int>(port));
    addrinfo hints;
    ::ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = static_cast<int>(family);
    hints.ai_socktype = static_cast<int>(type);
    hints.ai_protocol = 0;
    hints.ai_flags = passive ? AI_PASSIVE : 0;

    addrinfo* list = nullptr;
    const int rc = ::getaddrinfo(node, portText.c_str(), &hints, &list);
    if (rc != 0) return winpp::error(static_cast<unsigned long>(rc), "getaddrinfo");

    std::vector<Endpoint> out;
    for (addrinfo* ai = list; ai != nullptr; ai = ai->ai_next) {
        if (ai->ai_addr == nullptr || ai->ai_addrlen == 0 ||
            ai->ai_addrlen > sizeof(sockaddr_storage)) {
            continue;
        }
        Endpoint ep;
        std::memcpy(&ep.storage, ai->ai_addr, ai->ai_addrlen);
        ep.length = static_cast<int>(ai->ai_addrlen);
        out.push_back(ep);
    }
    ::freeaddrinfo(list);

    if (out.empty()) return winpp::error(11001u, "getaddrinfo");  // WSAHOST_NOT_FOUND
    return out;
}

}  // namespace detail

WINPP_INLINE result<handle> OpenSocket(AddressFamily family, SocketType type,
                                       Protocol protocol) {
    auto lease = winpp::detail::WinsockState::Instance().Acquire();
    if (!lease) return lease.error();

    const SOCKET s = ::socket(static_cast<int>(family), static_cast<int>(type),
                              static_cast<int>(protocol));
    if (s == INVALID_SOCKET) {
        winpp::error err = detail::CaptureWsaError("socket");
        winpp::detail::WinsockState::Instance().Release();
        return err;
    }
    return winpp::detail::makeHandle<winpp::detail::InternalSocketHandle>(
        winpp::HandleKind::socket, s);
}

WINPP_INLINE result<void> BindSocket(const handle& sock, const Endpoint& endpoint) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::BindSocket");
    if (!p) return winpp::error(6u, "net::BindSocket");
    if (!endpoint.IsValid()) return winpp::error(87u, "net::BindSocket");

    if (::bind(p->m_socket, reinterpret_cast<const sockaddr*>(&endpoint.storage),
               endpoint.length) == SOCKET_ERROR) {
        return detail::CaptureWsaError("bind");
    }
    return result<void>();
}

WINPP_INLINE result<void> BindSocket(const handle& sock, StringView host,
                                     unsigned short port) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::BindSocket");
    if (!p) return winpp::error(6u, "net::BindSocket");

    auto endpoints = detail::ResolveEndpoints(
        host, port, AddressFamily::unspecified, SocketType::stream, true);
    if (!endpoints) return endpoints.error();

    winpp::error last;
    const std::vector<Endpoint>& list = endpoints.value();
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (::bind(p->m_socket,
                   reinterpret_cast<const sockaddr*>(&list[i].storage),
                   list[i].length) == 0) {
            return result<void>();
        }
        last = detail::CaptureWsaError("bind");
    }
    if (last) return last;
    return winpp::error(10022u, "bind");  // WSAEINVAL
}

WINPP_INLINE result<void> ListenSocket(const handle& sock, int backlog) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ListenSocket");
    if (!p) return winpp::error(6u, "net::ListenSocket");

    if (::listen(p->m_socket, backlog) == SOCKET_ERROR) {
        return detail::CaptureWsaError("listen");
    }
    return result<void>();
}

WINPP_INLINE result<handle> AcceptSocket(const handle& listenerHandle) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(listenerHandle, "net::AcceptSocket");
    if (!p) return winpp::error(6u, "net::AcceptSocket");

    auto lease = winpp::detail::WinsockState::Instance().Acquire();
    if (!lease) return lease.error();

    const SOCKET s = ::accept(p->m_socket, nullptr, nullptr);
    if (s == INVALID_SOCKET) {
        winpp::error err = detail::CaptureWsaError("accept");
        winpp::detail::WinsockState::Instance().Release();
        return err;
    }
    return winpp::detail::makeHandle<winpp::detail::InternalSocketHandle>(
        winpp::HandleKind::socket, s);
}

WINPP_INLINE result<void> ConnectSocket(const handle& sock, const Endpoint& endpoint) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ConnectSocket");
    if (!p) return winpp::error(6u, "net::ConnectSocket");
    if (!endpoint.IsValid()) return winpp::error(87u, "net::ConnectSocket");

    if (::connect(p->m_socket, reinterpret_cast<const sockaddr*>(&endpoint.storage),
                  endpoint.length) == SOCKET_ERROR) {
        return detail::CaptureWsaError("connect");
    }
    return result<void>();
}

WINPP_INLINE result<void> ConnectSocket(const handle& sock, StringView host,
                                        unsigned short port) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ConnectSocket");
    if (!p) return winpp::error(6u, "net::ConnectSocket");
    if (host.empty()) return winpp::error(87u, "net::ConnectSocket");

    auto endpoints = detail::ResolveEndpoints(
        host, port, AddressFamily::unspecified, SocketType::stream, false);
    if (!endpoints) return endpoints.error();

    winpp::error last;
    const std::vector<Endpoint>& list = endpoints.value();
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (::connect(p->m_socket,
                      reinterpret_cast<const sockaddr*>(&list[i].storage),
                      list[i].length) == 0) {
            return result<void>();
        }
        last = detail::CaptureWsaError("connect");
    }
    if (last) return last;
    return winpp::error(10022u, "connect");  // WSAEINVAL
}

WINPP_INLINE result<std::size_t> SendSocket(const handle& sock, const void* data,
                                           std::size_t size, int flags) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SendSocket");
    if (!p) return winpp::error(6u, "net::SendSocket");
    if (size == 0) return static_cast<std::size_t>(0);
    if (data == nullptr) return winpp::error(87u, "net::SendSocket");

    const int want = size > static_cast<std::size_t>(INT_MAX)
                         ? INT_MAX
                         : static_cast<int>(size);
    const int n = ::send(p->m_socket, static_cast<const char*>(data), want, flags);
    if (n == SOCKET_ERROR) return detail::CaptureWsaError("send");
    return static_cast<std::size_t>(n);
}

WINPP_INLINE result<void> SendAllSocket(const handle& sock, const void* data,
                                        std::size_t size) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SendAllSocket");
    if (!p) return winpp::error(6u, "net::SendAllSocket");
    if (size == 0) return result<void>();
    if (data == nullptr) return winpp::error(87u, "net::SendAllSocket");

    const char* bytes = static_cast<const char*>(data);
    std::size_t left = size;
    while (left > 0) {
        const int want = left > static_cast<std::size_t>(INT_MAX)
                             ? INT_MAX
                             : static_cast<int>(left);
        const int n = ::send(p->m_socket, bytes, want, 0);
        if (n == SOCKET_ERROR) return detail::CaptureWsaError("send");
        if (n == 0) return winpp::error(static_cast<unsigned long>(WSAECONNRESET),
                                        "net::SendAllSocket");
        bytes += n;
        left -= static_cast<std::size_t>(n);
    }
    return result<void>();
}

WINPP_INLINE result<std::size_t> ReceiveSocket(const handle& sock, void* buffer,
                                              std::size_t size, int flags) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ReceiveSocket");
    if (!p) return winpp::error(6u, "net::ReceiveSocket");
    if (size == 0) return static_cast<std::size_t>(0);
    if (buffer == nullptr) return winpp::error(87u, "net::ReceiveSocket");

    const int want = size > static_cast<std::size_t>(INT_MAX)
                         ? INT_MAX
                         : static_cast<int>(size);
    const int n = ::recv(p->m_socket, static_cast<char*>(buffer), want, flags);
    if (n == SOCKET_ERROR) return detail::CaptureWsaError("recv");
    return static_cast<std::size_t>(n);
}

WINPP_INLINE result<std::size_t> SendToSocket(const handle& sock, const void* data,
                                              std::size_t size, const Endpoint& peer,
                                              int flags) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SendToSocket");
    if (!p) return winpp::error(6u, "net::SendToSocket");
    if (!peer.IsValid()) return winpp::error(87u, "net::SendToSocket");
    if (size == 0) return static_cast<std::size_t>(0);
    if (data == nullptr) return winpp::error(87u, "net::SendToSocket");

    const int want = size > static_cast<std::size_t>(INT_MAX)
                         ? INT_MAX
                         : static_cast<int>(size);
    const int n = ::sendto(p->m_socket, static_cast<const char*>(data), want, flags,
                           reinterpret_cast<const sockaddr*>(&peer.storage),
                           peer.length);
    if (n == SOCKET_ERROR) return detail::CaptureWsaError("sendto");
    return static_cast<std::size_t>(n);
}

WINPP_INLINE result<std::size_t> ReceiveFromSocket(const handle& sock, void* buffer,
                                                  std::size_t size, Endpoint& peer,
                                                  int flags) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ReceiveFromSocket");
    if (!p) return winpp::error(6u, "net::ReceiveFromSocket");
    if (size == 0) return static_cast<std::size_t>(0);
    if (buffer == nullptr) return winpp::error(87u, "net::ReceiveFromSocket");

    const int want = size > static_cast<std::size_t>(INT_MAX)
                         ? INT_MAX
                         : static_cast<int>(size);
    sockaddr_storage from;
    ::ZeroMemory(&from, sizeof(from));
    int fromLen = static_cast<int>(sizeof(from));
    const int n = ::recvfrom(p->m_socket, static_cast<char*>(buffer), want, flags,
                             reinterpret_cast<sockaddr*>(&from), &fromLen);
    if (n == SOCKET_ERROR) return detail::CaptureWsaError("recvfrom");

    peer.storage = from;
    peer.length = fromLen;
    return static_cast<std::size_t>(n);
}

WINPP_INLINE result<void> ShutdownSocket(const handle& sock, ShutdownHow how) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::ShutdownSocket");
    if (!p) return winpp::error(6u, "net::ShutdownSocket");

    if (::shutdown(p->m_socket, static_cast<int>(how)) == SOCKET_ERROR) {
        return detail::CaptureWsaError("shutdown");
    }
    return result<void>();
}

WINPP_INLINE result<void> SetSocketOption(const handle& sock, int level, int option,
                                          const void* value, int length) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SetSocketOption");
    if (!p) return winpp::error(6u, "net::SetSocketOption");
    if (length < 0 || (length > 0 && value == nullptr)) {
        return winpp::error(87u, "net::SetSocketOption");
    }

    if (::setsockopt(p->m_socket, level, option,
                     static_cast<const char*>(value), length) == SOCKET_ERROR) {
        return detail::CaptureWsaError("setsockopt");
    }
    return result<void>();
}

WINPP_INLINE result<std::vector<unsigned char> > GetSocketOption(
    const handle& sock, int level, int option, int length) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::GetSocketOption");
    if (!p) return winpp::error(6u, "net::GetSocketOption");
    if (length <= 0) return winpp::error(87u, "net::GetSocketOption");

    std::vector<unsigned char> buf(static_cast<std::size_t>(length));
    int optLen = length;
    if (::getsockopt(p->m_socket, level, option,
                     reinterpret_cast<char*>(buf.data()), &optLen) == SOCKET_ERROR) {
        return detail::CaptureWsaError("getsockopt");
    }
    if (optLen < 0) optLen = 0;
    if (static_cast<std::size_t>(optLen) > buf.size()) optLen = static_cast<int>(buf.size());
    buf.resize(static_cast<std::size_t>(optLen));
    return buf;
}

WINPP_INLINE result<void> SetSocketTimeout(const handle& sock, unsigned long timeout_ms,
                                           bool receive) {
    const DWORD ms = static_cast<DWORD>(timeout_ms);
    return SetSocketOption(sock, SOL_SOCKET, receive ? SO_RCVTIMEO : SO_SNDTIMEO,
                           &ms, static_cast<int>(sizeof(ms)));
}

WINPP_INLINE result<void> SetSocketNonBlocking(const handle& sock, bool enabled) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SetSocketNonBlocking");
    if (!p) return winpp::error(6u, "net::SetSocketNonBlocking");

    u_long mode = enabled ? 1ul : 0ul;
    if (::ioctlsocket(p->m_socket, FIONBIO, &mode) == SOCKET_ERROR) {
        return detail::CaptureWsaError("ioctlsocket");
    }
    return result<void>();
}

WINPP_INLINE result<void> SetSocketReuseAddress(const handle& sock, bool enabled) {
    BOOL flag = enabled ? TRUE : FALSE;
    return SetSocketOption(sock, SOL_SOCKET, SO_REUSEADDR, &flag,
                           static_cast<int>(sizeof(flag)));
}

WINPP_INLINE result<void> SetSocketNoDelay(const handle& sock, bool enabled) {
    BOOL flag = enabled ? TRUE : FALSE;
    return SetSocketOption(sock, IPPROTO_TCP, TCP_NODELAY, &flag,
                           static_cast<int>(sizeof(flag)));
}

WINPP_INLINE result<Endpoint> GetSocketLocalEndpoint(const handle& sock) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::GetSocketLocalEndpoint");
    if (!p) return winpp::error(6u, "net::GetSocketLocalEndpoint");

    sockaddr_storage storage;
    ::ZeroMemory(&storage, sizeof(storage));
    int len = static_cast<int>(sizeof(storage));
    if (::getsockname(p->m_socket, reinterpret_cast<sockaddr*>(&storage), &len) == SOCKET_ERROR) {
        return detail::CaptureWsaError("getsockname");
    }

    Endpoint ep;
    ep.storage = storage;
    ep.length = len;
    return ep;
}

WINPP_INLINE result<Endpoint> GetSocketPeerEndpoint(const handle& sock) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::GetSocketPeerEndpoint");
    if (!p) return winpp::error(6u, "net::GetSocketPeerEndpoint");

    sockaddr_storage storage;
    ::ZeroMemory(&storage, sizeof(storage));
    int len = static_cast<int>(sizeof(storage));
    if (::getpeername(p->m_socket, reinterpret_cast<sockaddr*>(&storage), &len) == SOCKET_ERROR) {
        return detail::CaptureWsaError("getpeername");
    }

    Endpoint ep;
    ep.storage = storage;
    ep.length = len;
    return ep;
}

WINPP_INLINE result<std::vector<Endpoint> > ResolveHost(
    StringView host, unsigned short port, AddressFamily family, SocketType type) {
    if (host.empty()) return winpp::error(87u, "net::ResolveHost");
    return detail::ResolveEndpoints(host, port, family, type, false);
}

WINPP_INLINE AddressFamily EndpointFamily(const Endpoint& ep) noexcept {
    if (!ep.IsValid()) return AddressFamily::unspecified;
    const ADDRESS_FAMILY f = reinterpret_cast<const sockaddr*>(&ep.storage)->sa_family;
    if (f == AF_INET) return AddressFamily::inet;
    if (f == AF_INET6) return AddressFamily::inet6;
    return AddressFamily::unspecified;
}

WINPP_INLINE unsigned short EndpointPort(const Endpoint& ep) noexcept {
    const AddressFamily family = EndpointFamily(ep);
    if (family == AddressFamily::inet) {
        return ::ntohs(reinterpret_cast<const sockaddr_in*>(&ep.storage)->sin_port);
    }
    if (family == AddressFamily::inet6) {
        return ::ntohs(reinterpret_cast<const sockaddr_in6*>(&ep.storage)->sin6_port);
    }
    return 0u;
}

WINPP_INLINE result<String> EndpointHost(const Endpoint& ep) {
    if (!ep.IsValid()) return winpp::error(87u, "net::EndpointHost");

    auto lease = winpp::detail::WinsockState::Instance().Acquire();
    if (!lease) return lease.error();
    struct ReleaseGuard {
        ~ReleaseGuard() noexcept { winpp::detail::WinsockState::Instance().Release(); }
    } guard;

    char host[NI_MAXHOST];
    const int rc = ::getnameinfo(reinterpret_cast<const sockaddr*>(&ep.storage),
                                 ep.length, host, NI_MAXHOST, nullptr, 0,
                                 NI_NUMERICHOST);
    if (rc != 0) return winpp::error(static_cast<unsigned long>(rc), "getnameinfo");
    return String(host);
}

WINPP_INLINE result<SOCKET> SocketGetNative(const handle& sock) {
    std::shared_ptr<winpp::detail::InternalSocketHandle> p =
        detail::ResolveSocket(sock, "net::SocketGetNative");
    if (!p) return winpp::error(6u, "net::SocketGetNative");
    return p->m_socket;
}

}  // namespace net
}  // namespace winpp
