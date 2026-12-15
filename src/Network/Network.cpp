#include "Network.h"

#include <asio/ip/tcp.hpp>
#include <asio/ip/udp.hpp>
#include <asio/read.hpp>
#include <asio/write.hpp>

#include <algorithm>
#include <array>
#include <deque>
#include <optional>
#include <utility>

#ifdef _WIN32
#include <iphlpapi.h>
#else
#include <ifaddrs.h>
#include <net/if.h>
#endif

namespace Feather2D::Net {
namespace {
using asio::ip::address_v4;
using asio::ip::tcp;
using asio::ip::udp;
using Error = asio::error_code;
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
constexpr PeerId serverId = 1;
constexpr std::size_t headerSize = 6;
constexpr std::size_t maxQueuedBytes = 1024 * 1024;
constexpr std::size_t maxQueuedFrames = 256;

std::optional<address_v4> parseAddress(std::string_view text) {
    if (text.empty() || text.size() > 15 || text.find('\0') != text.npos)
        return {};
    Error ec;
    auto address = asio::ip::make_address_v4(text, ec);
    if (ec)
        return {};
    return address;
}

// Network byte order: uint32 payload length, uint16 channel, payload.
std::string makeFrame(std::uint16_t channel, std::string_view data) {
    const auto size = data.size();
    std::string frame(headerSize, '\0');
    for (unsigned i = 0; i < 4; ++i)
        frame[i] = static_cast<char>(size >> (24 - i * 8));
    frame[4] = static_cast<char>(channel >> 8);
    frame[5] = static_cast<char>(channel);
    frame.append(data);
    return frame;
}
} // namespace

namespace detail {

struct Connection {
    Connection(PeerId id, tcp::socket socket) : id(id), socket(std::move(socket)) {}

    PeerId id;
    tcp::socket socket;
    bool connected = false;
    Clock::time_point lastReceived = Clock::now(), lastSent = lastReceived;
    std::array<unsigned char, headerSize> header{};
    std::string body;
    std::deque<std::string> outgoing;
    std::size_t queuedBytes = 0;
};

// Each handler retains its connection (including the current I/O buffers)
// until completion, even if a disconnect already removed it from peers.
struct TcpTransport {
    using Peer = std::shared_ptr<Connection>;

    asio::io_context io;
    tcp::acceptor acceptor{io};
    std::unordered_map<PeerId, Peer> peers;
    std::vector<Event> events;
    std::chrono::milliseconds timeout;
    PeerId nextId = 0;
    std::size_t limit = 0;
    std::uint16_t port = 0;

    explicit TcpTransport(std::chrono::milliseconds idle) : timeout(std::max(idle, 1ms)) {}

    ~TcpTransport() {
        Error ignored;
        acceptor.close(ignored);
        for (auto &[id, peer] : peers)
            peer->socket.close(ignored);
    }

    void drop(Peer peer, std::string reason) {
        if (!peer->socket.is_open())
            return;
        Error ignored;
        peer->socket.close(ignored);
        peers.erase(peer->id);
        events.push_back({EventType::Disconnected, peer->id, 0, std::move(reason)});
    }

    void start(const Peer &peer) {
        Error ec;
        peer->socket.set_option(tcp::no_delay(true), ec);
        if (ec)
            return drop(peer, ec.message());
        peer->connected = true;
        peer->lastReceived = peer->lastSent = Clock::now();
        events.push_back({EventType::Connected, peer->id, 0, {}});
        readHeader(peer);
    }

    void acceptNext() {
        acceptor.async_accept([this](Error ec, tcp::socket socket) {
            if (!ec && peers.size() < limit) {
                do { ++nextId; } while (nextId == 0 || peers.contains(nextId));
                auto peer = std::make_shared<Connection>(nextId, std::move(socket));
                peers.emplace(nextId, peer);
                start(peer);
            }
            // At capacity the incoming socket closes here. Do not leave a
            // client waiting for a vacant slot in the listener backlog.
            acceptNext();
        });
    }

    void readHeader(const Peer &peer) {
        asio::async_read(peer->socket, asio::buffer(peer->header), [this, peer](Error ec, std::size_t) {
            if (!peer->socket.is_open())
                return;
            if (ec)
                return drop(peer, ec.message());
            const auto &h = peer->header;
            const std::uint32_t size = (std::uint32_t(h[0]) << 24) | (h[1] << 16) | (h[2] << 8) | h[3];
            const auto channel = static_cast<std::uint16_t>((h[4] << 8) | h[5]);
            if (size > maxMessageSize || (channel == 0 && size != 0))
                return drop(peer, "Invalid frame header");
            if (size == 0) {
                peer->lastReceived = Clock::now();
                if (channel != 0)
                    events.push_back({EventType::Message, peer->id, channel, {}});
                return readHeader(peer);
            }
            peer->body.resize(size);
            asio::async_read(peer->socket, asio::buffer(peer->body), [this, peer, channel](Error err, std::size_t) {
                if (!peer->socket.is_open())
                    return;
                if (err)
                    return drop(peer, err.message());
                peer->lastReceived = Clock::now();
                events.push_back({EventType::Message, peer->id, channel, std::move(peer->body)});
                readHeader(peer);
            });
        });
    }

    void writeNext(const Peer &peer) {
        asio::async_write(peer->socket, asio::buffer(peer->outgoing.front()), [this, peer](Error ec, std::size_t) {
            if (!peer->socket.is_open())
                return;
            if (ec)
                return drop(peer, ec.message());
            peer->lastSent = Clock::now();
            peer->queuedBytes -= peer->outgoing.front().size();
            peer->outgoing.pop_front();
            if (!peer->outgoing.empty())
                writeNext(peer);
        });
    }

    bool queue(PeerId id, std::uint16_t channel, std::string_view data) {
        const auto it = peers.find(id);
        if (it == peers.end() || data.size() > maxMessageSize)
            return false;
        const auto &peer = it->second;
        if (!peer->connected || peer->outgoing.size() >= maxQueuedFrames ||
            peer->queuedBytes + headerSize + data.size() > maxQueuedBytes)
            return false;
        peer->outgoing.push_back(makeFrame(channel, data));
        peer->queuedBytes += peer->outgoing.back().size();
        if (peer->outgoing.size() == 1)
            writeNext(peer);
        return true;
    }

    std::vector<Event> poll() {
        // Bound work even when a sender continuously fills the receive buffer.
        for (int i = 0; i < 128 && io.poll_one() != 0; ++i) {}
        const auto now = Clock::now();
        for (auto it = peers.begin(); it != peers.end();) {
            const auto peer = (it++)->second;
            if (now - peer->lastReceived >= timeout)
                drop(peer, "Connection timed out");
            else if (peer->connected && peer->outgoing.empty() && now - peer->lastSent >= timeout / 2)
                queue(peer->id, 0, {});
        }
        return std::exchange(events, {});
    }
};

struct UdpTransport {
    asio::io_context io;
    udp::socket socket{io};
    std::array<char, maxDatagramSize> buffer;
    std::uint16_t port = 0;
};

} // namespace detail

TcpServer::TcpServer(std::chrono::milliseconds idleTimeout) : timeout_(idleTimeout) {}
TcpServer::~TcpServer() = default;

bool TcpServer::listen(std::uint16_t port, std::size_t maxPeers, std::string_view bindAddress) {
    auto ip = parseAddress(bindAddress);
    if (!ip || !maxPeers || transport_)
        return false;
    auto server = std::make_unique<detail::TcpTransport>(timeout_);
    Error ec;
    auto &acceptor = server->acceptor;
    acceptor.open(tcp::v4(), ec);
#ifndef _WIN32
    if (!ec) acceptor.set_option(tcp::acceptor::reuse_address(true), ec);
#endif
    if (!ec) acceptor.bind({*ip, port}, ec);
    if (!ec) acceptor.listen(asio::socket_base::max_listen_connections, ec);
    if (!ec) server->port = acceptor.local_endpoint(ec).port();
    if (ec)
        return false;
    server->limit = maxPeers;
    server->acceptNext();
    transport_ = std::move(server);
    return true;
}

std::uint16_t TcpServer::port() const { return transport_ ? transport_->port : 0; }
std::size_t TcpServer::peerCount() const { return transport_ ? transport_->peers.size() : 0; }

bool TcpServer::send(PeerId peer, std::uint16_t channel, std::string_view data) {
    return transport_ && channel != 0 && transport_->queue(peer, channel, data);
}

void TcpServer::disconnect(PeerId peer) {
    if (!transport_)
        return;
    auto it = transport_->peers.find(peer);
    if (it != transport_->peers.end())
        transport_->drop(it->second, "Disconnected by server");
}

std::vector<Event> TcpServer::poll() {
    return transport_ ? transport_->poll() : std::vector<Event>{};
}

void TcpServer::close() { transport_.reset(); }

TcpClient::TcpClient(std::chrono::milliseconds idleTimeout) : timeout_(idleTimeout) {}
TcpClient::~TcpClient() = default;

bool TcpClient::connect(std::string_view address, std::uint16_t port) {
    auto ip = parseAddress(address);
    if (!ip || ip->is_unspecified() || !port || (transport_ && !transport_->peers.empty()))
        return false;
    auto client = std::make_unique<detail::TcpTransport>(timeout_);
    auto peer = std::make_shared<detail::Connection>(serverId, tcp::socket(client->io));
    Error ec;
    peer->socket.open(tcp::v4(), ec);
    if (ec)
        return false;
    client->peers.emplace(serverId, peer);
    peer->socket.async_connect({*ip, port}, [t = client.get(), peer](Error error) {
        if (!peer->socket.is_open())
            return;
        if (error)
            return t->drop(peer, error.message());
        t->start(peer);
    });
    transport_ = std::move(client);
    return true;
}

bool TcpClient::connected() const {
    return transport_ && !transport_->peers.empty() && transport_->peers.begin()->second->connected;
}

bool TcpClient::send(std::uint16_t channel, std::string_view data) {
    return transport_ && channel != 0 && transport_->queue(serverId, channel, data);
}

std::vector<Event> TcpClient::poll() {
    return transport_ ? transport_->poll() : std::vector<Event>{};
}

void TcpClient::close() { transport_.reset(); }

UdpSocket::UdpSocket() = default;
UdpSocket::~UdpSocket() = default;

bool UdpSocket::bind(std::uint16_t port, std::string_view bindAddress) {
    auto ip = parseAddress(bindAddress);
    if (!ip || transport_)
        return false;
    auto state = std::make_unique<detail::UdpTransport>();
    Error ec;
    state->socket.open(udp::v4(), ec);
    if (!ec) state->socket.bind({*ip, port}, ec);
    if (!ec) state->socket.non_blocking(true, ec);
    if (!ec) state->port = state->socket.local_endpoint(ec).port();
    if (ec)
        return false;
    transport_ = std::move(state);
    return true;
}

std::uint16_t UdpSocket::port() const { return transport_ ? transport_->port : 0; }

bool UdpSocket::sendTo(std::string_view address, std::uint16_t port, std::string_view data) {
    auto ip = parseAddress(address);
    if (!transport_ || !ip || ip->is_unspecified() || !port || data.size() > maxDatagramSize)
        return false;
    Error ec;
    auto sent = transport_->socket.send_to(asio::buffer(data), udp::endpoint(*ip, port), 0, ec);
    return !ec && sent == data.size();
}

std::vector<Datagram> UdpSocket::poll() {
    std::vector<Datagram> packets;
    while (transport_ && packets.size() < 64) {
        Error ec;
        udp::endpoint from;
        auto count = transport_->socket.receive_from(asio::buffer(transport_->buffer), from, 0, ec);
        if (ec)
            break;
        packets.push_back({from.address().to_string(), from.port(), {transport_->buffer.data(), count}});
    }
    return packets;
}

void UdpSocket::close() { transport_.reset(); }

void MessageDispatcher::on(std::uint16_t channel, Handler handler) {
    if (handler && channel != 0)
        handlers_[channel] = std::move(handler);
    else
        handlers_.erase(channel);
}

bool MessageDispatcher::dispatch(const Event &event) const {
    const auto it = handlers_.find(event.channel);
    if (event.type != EventType::Message || it == handlers_.end())
        return false;
    auto handler = it->second; // The handler can unregister itself.
    handler(event.peer, event.data);
    return true;
}

std::vector<std::string> localAddresses() {
    std::vector<std::string> result;
    auto add = [&](const sockaddr *sa) {
        if (!sa || sa->sa_family != AF_INET)
            return;
        const auto ip = address_v4(ntohl(reinterpret_cast<const sockaddr_in *>(sa)->sin_addr.s_addr));
        if (ip.is_loopback() || ip.is_unspecified())
            return;
        auto text = ip.to_string();
        if (std::find(result.begin(), result.end(), text) != result.end())
            return;
        const auto b = ip.to_bytes();
        const bool local = b[0] == 10 || (b[0] == 192 && b[1] == 168) ||
                           (b[0] == 172 && b[1] >= 16 && b[1] <= 31);
        result.insert(local ? result.begin() : result.end(), std::move(text));
    };
#ifdef _WIN32
    ULONG size = 15000;
    std::vector<unsigned char> bytes(size);
    for (int attempt = 0; attempt < 3; ++attempt) {
        auto *adapters = reinterpret_cast<IP_ADAPTER_ADDRESSES *>(bytes.data());
        ULONG status = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST |
                                            GAA_FLAG_SKIP_DNS_SERVER, nullptr, adapters, &size);
        if (status == ERROR_BUFFER_OVERFLOW) {
            bytes.resize(size);
            continue;
        }
        if (status == NO_ERROR) {
            for (auto *it = adapters; it; it = it->Next)
                if (it->OperStatus == IfOperStatusUp)
                    for (auto *a = it->FirstUnicastAddress; a; a = a->Next)
                        add(a->Address.lpSockaddr);
        }
        break;
    }
#else
    ifaddrs *interfaces = nullptr;
    if (getifaddrs(&interfaces) == 0) {
        for (auto *it = interfaces; it; it = it->ifa_next)
            if (it->ifa_flags & IFF_UP)
                add(it->ifa_addr);
        freeifaddrs(interfaces);
    }
#endif
    return result;
}

} // namespace Feather2D::Net
