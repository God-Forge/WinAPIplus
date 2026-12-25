#include <winpp_test.h>
#include <winpp/winpp.hpp>

#include <cstring>
#include <string>
#include <vector>

WINPP_TEST_CASE("网络：地址解析与端点工具") {
    auto list = winpp::net::ResolveHost("localhost", 80, winpp::net::AddressFamily::inet,
                                        winpp::net::SocketType::stream);
    WINPP_CHECK(static_cast<bool>(list));
    if (list) {
        WINPP_CHECK(!list.value().empty());
        const winpp::net::Endpoint& ep = list.value()[0];
        WINPP_CHECK(ep.IsValid());
        WINPP_CHECK(winpp::net::EndpointFamily(ep) == winpp::net::AddressFamily::inet);
        WINPP_CHECK_EQ(winpp::net::EndpointPort(ep), static_cast<unsigned short>(80));
        auto host = winpp::net::EndpointHost(ep);
        WINPP_CHECK(static_cast<bool>(host));
        if (host) WINPP_CHECK(!host.value().empty());
    }

    auto byIp = winpp::net::ResolveHost("127.0.0.1", 443);
    WINPP_CHECK(static_cast<bool>(byIp));
    if (byIp) {
        WINPP_CHECK(!byIp.value().empty());
        if (!byIp.value().empty()) {
            WINPP_CHECK_EQ(winpp::net::EndpointPort(byIp.value()[0]),
                           static_cast<unsigned short>(443));
        }
    }

    auto emptyHost = winpp::net::ResolveHost("", 80);
    WINPP_CHECK(!emptyHost);
    if (!emptyHost) WINPP_CHECK_EQ(emptyHost.error().code, 87u);

    auto badHost = winpp::net::ResolveHost("no_such_host_winapp_12345.invalid", 80);
    WINPP_CHECK(!badHost);

    winpp::net::Endpoint empty;
    WINPP_CHECK(!empty.IsValid());
    WINPP_CHECK(winpp::net::EndpointFamily(empty) == winpp::net::AddressFamily::unspecified);
    WINPP_CHECK_EQ(winpp::net::EndpointPort(empty), static_cast<unsigned short>(0));
    auto badHostText = winpp::net::EndpointHost(empty);
    WINPP_CHECK(!badHostText);
    if (!badHostText) WINPP_CHECK_EQ(badHostText.error().code, 87u);
}

WINPP_TEST_CASE("网络：TCP 回环收发与端点") {
    auto listener = winpp::net::OpenSocket(winpp::net::AddressFamily::inet,
                                           winpp::net::SocketType::stream,
                                           winpp::net::Protocol::tcp);
    WINPP_CHECK(static_cast<bool>(listener));
    if (!listener) return;
    WINPP_CHECK(listener.value().kind == winpp::HandleKind::socket);

    auto native = winpp::net::SocketGetNative(listener.value());
    WINPP_CHECK(static_cast<bool>(native));
    if (native) WINPP_CHECK(native.value() != INVALID_SOCKET);

    WINPP_CHECK(static_cast<bool>(winpp::net::SetSocketReuseAddress(listener.value(), true)));
    WINPP_CHECK(static_cast<bool>(winpp::net::BindSocket(listener.value(), "127.0.0.1", 0)));
    WINPP_CHECK(static_cast<bool>(winpp::net::ListenSocket(listener.value(), 1)));

    auto local = winpp::net::GetSocketLocalEndpoint(listener.value());
    WINPP_CHECK(static_cast<bool>(local));
    if (!local) return;
    const unsigned short port = winpp::net::EndpointPort(local.value());
    WINPP_CHECK(port != 0u);
    auto localHost = winpp::net::EndpointHost(local.value());
    WINPP_CHECK(static_cast<bool>(localHost));
    if (localHost) WINPP_CHECK_EQ(localHost.value(), std::string("127.0.0.1"));

    auto client = winpp::net::OpenSocket(winpp::net::AddressFamily::inet,
                                         winpp::net::SocketType::stream,
                                         winpp::net::Protocol::tcp);
    WINPP_CHECK(static_cast<bool>(client));
    if (!client) return;

    WINPP_CHECK(static_cast<bool>(winpp::net::ConnectSocket(client.value(), "127.0.0.1", port)));
    auto server = winpp::net::AcceptSocket(listener.value());
    WINPP_CHECK(static_cast<bool>(server));
    if (!server) return;

    auto clientLocal = winpp::net::GetSocketLocalEndpoint(client.value());
    auto serverPeer = winpp::net::GetSocketPeerEndpoint(server.value());
    WINPP_CHECK(static_cast<bool>(clientLocal));
    WINPP_CHECK(static_cast<bool>(serverPeer));
    if (clientLocal && serverPeer) {
        WINPP_CHECK_EQ(winpp::net::EndpointPort(clientLocal.value()),
                       winpp::net::EndpointPort(serverPeer.value()));
    }

    WINPP_CHECK(static_cast<bool>(winpp::net::SetSocketTimeout(client.value(), 3000u, true)));
    WINPP_CHECK(static_cast<bool>(winpp::net::SetSocketNoDelay(client.value(), true)));

    auto type = winpp::net::GetSocketOption(client.value(), SOL_SOCKET, SO_TYPE, sizeof(int));
    WINPP_CHECK(static_cast<bool>(type));
    if (type && type.value().size() >= sizeof(int)) {
        int value = 0;
        std::memcpy(&value, type.value().data(), sizeof(value));
        WINPP_CHECK_EQ(value, static_cast<int>(SOCK_STREAM));
    }

    WINPP_CHECK(static_cast<bool>(winpp::net::SendAllSocket(client.value(), "hello", 5)));
    char buffer[16];
    std::memset(buffer, 0, sizeof(buffer));
    auto got = winpp::net::ReceiveSocket(server.value(), buffer, sizeof(buffer));
    WINPP_CHECK(static_cast<bool>(got));
    if (got) WINPP_CHECK_EQ(std::string(buffer, got.value()), std::string("hello"));

    auto reply = winpp::net::SendSocket(server.value(), "ok!", 3);
    WINPP_CHECK(static_cast<bool>(reply));
    if (reply) WINPP_CHECK_EQ(reply.value(), 3u);

    std::memset(buffer, 0, sizeof(buffer));
    auto back = winpp::net::ReceiveSocket(client.value(), buffer, sizeof(buffer));
    WINPP_CHECK(static_cast<bool>(back));
    if (back) WINPP_CHECK_EQ(std::string(buffer, back.value()), std::string("ok!"));

    WINPP_CHECK(static_cast<bool>(winpp::net::ShutdownSocket(server.value(),
                                                             winpp::net::ShutdownHow::send)));
    std::memset(buffer, 0, sizeof(buffer));
    auto eof = winpp::net::ReceiveSocket(client.value(), buffer, sizeof(buffer));
    WINPP_CHECK(static_cast<bool>(eof));
    if (eof) WINPP_CHECK_EQ(eof.value(), 0u);

    winpp::close(client.value());
    winpp::close(server.value());
    winpp::close(listener.value());
    WINPP_CHECK(!winpp::IsValid(client.value()));
    WINPP_CHECK(!winpp::IsValid(server.value()));
    WINPP_CHECK(!winpp::IsValid(listener.value()));
}

WINPP_TEST_CASE("网络：UDP 数据报收发") {
    auto recvSock = winpp::net::OpenSocket(winpp::net::AddressFamily::inet,
                                           winpp::net::SocketType::datagram,
                                           winpp::net::Protocol::udp);
    WINPP_CHECK(static_cast<bool>(recvSock));
    if (!recvSock) return;
    WINPP_CHECK(static_cast<bool>(winpp::net::BindSocket(recvSock.value(), "127.0.0.1", 0)));

    auto local = winpp::net::GetSocketLocalEndpoint(recvSock.value());
    WINPP_CHECK(static_cast<bool>(local));
    if (!local) return;
    WINPP_CHECK(winpp::net::EndpointPort(local.value()) != 0u);

    auto sendSock = winpp::net::OpenSocket(winpp::net::AddressFamily::inet,
                                           winpp::net::SocketType::datagram,
                                           winpp::net::Protocol::udp);
    WINPP_CHECK(static_cast<bool>(sendSock));
    if (!sendSock) return;

    auto sent = winpp::net::SendToSocket(sendSock.value(), "ping", 4, local.value());
    WINPP_CHECK(static_cast<bool>(sent));
    if (sent) WINPP_CHECK_EQ(sent.value(), 4u);

    WINPP_CHECK(static_cast<bool>(winpp::net::SetSocketTimeout(recvSock.value(), 3000u, true)));
    char buffer[16];
    std::memset(buffer, 0, sizeof(buffer));
    winpp::net::Endpoint peer;
    auto got = winpp::net::ReceiveFromSocket(recvSock.value(), buffer, sizeof(buffer), peer);
    WINPP_CHECK(static_cast<bool>(got));
    if (got) {
        WINPP_CHECK_EQ(got.value(), 4u);
        WINPP_CHECK_EQ(std::string(buffer, got.value()), std::string("ping"));
        WINPP_CHECK(peer.IsValid());
        WINPP_CHECK(winpp::net::EndpointPort(peer) != 0u);
        auto peerHost = winpp::net::EndpointHost(peer);
        WINPP_CHECK(static_cast<bool>(peerHost));
    }

    winpp::close(sendSock.value());
    winpp::close(recvSock.value());
}

WINPP_TEST_CASE("网络：错误参数、错类型与关闭后操作") {
    auto badFamily = winpp::net::OpenSocket(static_cast<winpp::net::AddressFamily>(999),
                                           winpp::net::SocketType::stream);
    WINPP_CHECK(!badFamily);

    auto sock = winpp::net::OpenSocket(winpp::net::AddressFamily::inet,
                                       winpp::net::SocketType::stream,
                                       winpp::net::Protocol::tcp);
    WINPP_CHECK(static_cast<bool>(sock));
    if (!sock) return;

    auto emptyConnect = winpp::net::ConnectSocket(sock.value(), "", 80);
    WINPP_CHECK(!emptyConnect);
    if (!emptyConnect) WINPP_CHECK_EQ(emptyConnect.error().code, 87u);

    winpp::net::Endpoint emptyEp;
    auto badBind = winpp::net::BindSocket(sock.value(), emptyEp);
    WINPP_CHECK(!badBind);
    if (!badBind) WINPP_CHECK_EQ(badBind.error().code, 87u);

    auto badSend = winpp::net::SendSocket(sock.value(), nullptr, 4);
    WINPP_CHECK(!badSend);
    if (!badSend) WINPP_CHECK_EQ(badSend.error().code, 87u);
    auto badSendAll = winpp::net::SendAllSocket(sock.value(), nullptr, 4);
    WINPP_CHECK(!badSendAll);
    auto badRecv = winpp::net::ReceiveSocket(sock.value(), nullptr, 4);
    WINPP_CHECK(!badRecv);
    auto badTo = winpp::net::SendToSocket(sock.value(), "x", 1, emptyEp);
    WINPP_CHECK(!badTo);
    if (!badTo) WINPP_CHECK_EQ(badTo.error().code, 87u);
    auto badOptLen = winpp::net::GetSocketOption(sock.value(), SOL_SOCKET, SO_TYPE, 0);
    WINPP_CHECK(!badOptLen);
    if (!badOptLen) WINPP_CHECK_EQ(badOptLen.error().code, 87u);
    auto badOptSet = winpp::net::SetSocketOption(sock.value(), SOL_SOCKET, SO_REUSEADDR,
                                                 nullptr, 4);
    WINPP_CHECK(!badOptSet);
    if (!badOptSet) WINPP_CHECK_EQ(badOptSet.error().code, 87u);

    WINPP_CHECK(static_cast<bool>(winpp::net::SetSocketNonBlocking(sock.value(), true)));

    winpp::close(sock.value());
    WINPP_CHECK(!winpp::IsValid(sock.value()));
    auto afterClose = winpp::net::SendSocket(sock.value(), "x", 1);
    WINPP_CHECK(!afterClose);
    if (!afterClose) WINPP_CHECK_EQ(afterClose.error().code, 6u);

    winpp::handle empty;
    auto emptyNative = winpp::net::SocketGetNative(empty);
    WINPP_CHECK(!emptyNative);
    if (!emptyNative) WINPP_CHECK_EQ(emptyNative.error().code, 6u);

    const char* path = "test_net_wrong.txt";
    auto f = winpp::fs::open(path, winpp::fs::access::write);
    WINPP_CHECK(static_cast<bool>(f));
    if (f) {
        auto wrong = winpp::net::SocketGetNative(f.value());
        WINPP_CHECK(!wrong);
        if (!wrong) WINPP_CHECK_EQ(wrong.error().code, 6u);
        auto wrongTimeout = winpp::net::SetSocketTimeout(f.value(), 1000u);
        WINPP_CHECK(!wrongTimeout);
        if (!wrongTimeout) WINPP_CHECK_EQ(wrongTimeout.error().code, 6u);
        winpp::close(f.value());
        WINPP_CHECK(static_cast<bool>(winpp::fs::remove(path)));
    }
}
