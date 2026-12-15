#include "Network/Network.h"

#include <asio/ip/tcp.hpp>
#include <asio/write.hpp>

#include <chrono>
#include <cstdio>
#include <source_location>
#include <stdexcept>
#include <thread>
#include <utility>

namespace {

using namespace Feather2D::Net;
using namespace std::chrono_literals;
constexpr auto loopback = "127.0.0.1";

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error( \
    "Check failed at line " + std::to_string(__LINE__) + ": " #expr); } while (false)

void until(auto ready, std::source_location where = std::source_location::current()) {
    const auto deadline = std::chrono::steady_clock::now() + 4s;
    while (!ready()) {
        if (std::chrono::steady_clock::now() >= deadline)
            throw std::runtime_error("Timeout at line " + std::to_string(where.line()));
        std::this_thread::sleep_for(1ms);
    }
}

// Accumulate across polls. Other sockets must not see events intended for this one.
auto receive(auto &receiver, std::size_t count, auto &...others) {
    decltype(receiver.poll()) events;
    until([&] {
        CHECK((others.poll().empty() && ...));
        for (auto &e : receiver.poll())
            events.push_back(std::move(e));
        return events.size() >= count;
    });
    CHECK(events.size() == count);
    return events;
}

PeerId waitPair(TcpServer &server, TcpClient &client, EventType type) {
    std::vector<Event> local, remote;
    until([&] {
        for (auto &e : server.poll()) local.push_back(std::move(e));
        for (auto &e : client.poll()) remote.push_back(std::move(e));
        return !local.empty() && !remote.empty();
    });
    CHECK(local.size() == 1 && local[0].type == type);
    CHECK(remote.size() == 1 && remote[0].type == type);
    CHECK(client.connected() == (type == EventType::Connected));
    return local[0].peer;
}

PeerId join(TcpServer &server, TcpClient &client) {
    CHECK(client.connect(loopback, server.port()));
    return waitPair(server, client, EventType::Connected);
}

void testTcp() {
    TcpServer server, other;
    TcpClient a, b;
    CHECK(!a.connect("bad-address", 1234));
    CHECK(!a.connect(loopback, 0));
    CHECK(!a.send(1, "offline"));
    CHECK(!server.listen(0, 2, "bad-address"));
    CHECK(server.listen(0, 2, loopback));
    const auto port = server.port();
    CHECK(port != 0 && !other.listen(port, 2, loopback));
    server.close();
    CHECK(server.listen(port, 2, loopback));

    const auto first = join(server, a);
    const auto second = join(server, b);
    CHECK(first != second && server.peerCount() == 2);
    TcpClient extra;
    CHECK(extra.connect(loopback, port));
    until([&] {
        CHECK(server.poll().empty());
        for (const auto &event : extra.poll())
            if (event.type == EventType::Disconnected) return true;
        return false;
    });
    CHECK(!extra.connected() && server.peerCount() == 2);

    CHECK(!a.send(0, "reserved"));
    CHECK(!server.send(first, 1, std::string(maxMessageSize + 1, 'x')));
    const std::string binary("a\0b", 3), large(maxMessageSize, 'x');
    CHECK(a.send(1, binary));
    CHECK(a.send(65535, ""));
    CHECK(a.send(2, large));
    const auto batch = receive(server, 3, a, b);
    for (const auto &event : batch)
        CHECK(event.type == EventType::Message && event.peer == first);
    CHECK(batch[0].channel == 1 && batch[0].data == binary);
    CHECK(batch[1].channel == 65535 && batch[1].data.empty());
    CHECK(batch[2].channel == 2 && batch[2].data == large);

    MessageDispatcher dispatcher;
    bool delivered = false;
    dispatcher.on(1, [&](PeerId from, std::string_view bytes) {
        CHECK(from == first && bytes == binary);
        delivered = true;
    });
    CHECK(!dispatcher.dispatch({EventType::Disconnected, first, 1, "closed"}));
    CHECK(!dispatcher.dispatch(batch[1]) && !delivered);
    CHECK(dispatcher.dispatch(batch[0]) && delivered);
    dispatcher.on(1, {});
    CHECK(!dispatcher.dispatch(batch[0]));

    CHECK(server.send(second, 7, binary));
    const auto reply = receive(b, 1, server, a).front();
    CHECK(reply.type == EventType::Message && reply.channel == 7 && reply.data == binary);
    server.disconnect(first);
    CHECK(waitPair(server, a, EventType::Disconnected) == first);
    CHECK(!server.send(first, 1, "gone") && server.peerCount() == 1);
    const auto rejoined = join(server, a);
    a.close();
    const auto left = receive(server, 1, b).front();
    CHECK(left.type == EventType::Disconnected && left.peer == rejoined);
    server.close();
    CHECK(receive(b, 1).front().type == EventType::Disconnected);
}

void testSendLimits() {
    TcpServer server;
    TcpClient client;
    CHECK(server.listen(0, 1, loopback));
    const auto peer = join(server, client);

    for (int i = 0; i < 256; ++i)
        CHECK(client.send(1, std::to_string(i)));
    CHECK(!client.send(1, "full"));
    const auto batch = receive(server, 256, client);
    for (int i = 0; i < 256; ++i)
        CHECK(batch[i].data == std::to_string(i));
    CHECK(client.send(1, "resumed"));
    CHECK(receive(server, 1, client).front().data == "resumed");

    // The byte cap must also work before the packet count limit is reached.
    const std::string large(maxMessageSize, 'x');
    int accepted = 0;
    while (accepted < 17 && server.send(peer, 1, large))
        ++accepted;
    CHECK(accepted == 15 || accepted == 16); // 1 MiB with or without frame headers
    for (const auto &message : receive(client, accepted, server))
        CHECK(message.data == large);
}

void testLifecycle() {
    TcpServer server;
    TcpClient client{500ms};
    CHECK(!server.listen(0, 0, loopback));
    CHECK(server.listen(0, 1, loopback));
    const auto port = server.port();
    server.close();
    CHECK(client.connect(loopback, port));
    const auto failed = receive(client, 1).front();
    CHECK(failed.type == EventType::Disconnected && !failed.data.empty());
    CHECK(!client.connected() && client.poll().empty());

    CHECK(server.listen(0, 1, loopback));
    CHECK(client.connect(loopback, server.port()));
    client.close(); // Cancel an in-flight connect before the first poll.
    server.close();
    CHECK(client.poll().empty() && server.poll().empty());
    CHECK(server.listen(0, 1, loopback));
    join(server, client);
    CHECK(client.send(1, std::string(maxMessageSize, 'a')));
    client.close();
    server.close(); // Outstanding read, accept and write must all be cancellable.
    CHECK(!client.connected() && server.port() == 0 && server.peerCount() == 0);
}

void testWireFormat() {
    TcpServer server;
    CHECK(server.listen(0, 1, loopback));
    asio::io_context io;
    asio::ip::tcp::socket socket(io);
    socket.connect({asio::ip::address_v4::loopback(), server.port()});
    CHECK(receive(server, 1).front().type == EventType::Connected);

    // Split the header and body, then coalesce the tail, a heartbeat and another frame.
    constexpr unsigned char bytes[]{
        0, 0, 0, 3, 0x12, 0x34, 'a', 'b', 'c',
        0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 2
    };
    asio::write(socket, asio::buffer(bytes, 2));
    CHECK(server.poll().empty());
    asio::write(socket, asio::buffer(bytes + 2, 5));
    CHECK(server.poll().empty());
    asio::write(socket, asio::buffer(bytes + 7, sizeof(bytes) - 7));
    const auto batch = receive(server, 2);
    CHECK(batch[0].channel == 0x1234 && batch[0].data == "abc");
    CHECK(batch[1].channel == 2 && batch[1].data.empty());
    constexpr unsigned char oversized[]{0, 1, 0, 1, 0, 1};
    asio::write(socket, asio::buffer(oversized));
    CHECK(receive(server, 1).front().type == EventType::Disconnected);
    socket.close();
    socket.connect({asio::ip::address_v4::loopback(), server.port()});
    CHECK(receive(server, 1).front().type == EventType::Connected);
    constexpr unsigned char invalidHeartbeat[]{0, 0, 0, 1, 0, 0};
    asio::write(socket, asio::buffer(invalidHeartbeat));
    CHECK(receive(server, 1).front().type == EventType::Disconnected);
}

void testHeartbeat() {
    TcpServer server{600ms};
    TcpClient active{600ms}, silent{600ms};
    CHECK(server.listen(0, 2, loopback));
    join(server, active);
    const auto idle = join(server, silent);
    // Only the active client keeps pumping I/O. Heartbeats never reach the game.
    const auto expired = receive(server, 1, active).front();
    CHECK(expired.type == EventType::Disconnected && expired.peer == idle);
    CHECK(server.peerCount() == 1 && active.connected());
}

void testUdp() {
    UdpSocket sender, receiver;
    CHECK(sender.bind(0, loopback) && receiver.bind(0, loopback));
    const auto port = receiver.port();
    CHECK(port != 0 && sender.port() != 0);
    CHECK(!sender.sendTo("bad-address", port, "x"));
    CHECK(!sender.sendTo(loopback, port, std::string(maxDatagramSize + 1, 'x')));
    const std::string binary("p\0q", 3);
    CHECK(sender.sendTo(loopback, port, binary));
    const auto packet = receive(receiver, 1, sender).front();
    CHECK(packet.address == loopback && packet.port == sender.port() && packet.data == binary);
    CHECK(receiver.sendTo(packet.address, packet.port, ""));
    CHECK(receive(sender, 1, receiver).front().data.empty());
    receiver.close();
    CHECK(receiver.bind(port, loopback));
}

} // namespace

int main() {
    try {
        testTcp();
        testLifecycle();
        testSendLimits();
        testWireFormat();
        testHeartbeat();
        testUdp();
        std::puts("All network checks passed");
        return 0;
    } catch (const std::exception &error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
