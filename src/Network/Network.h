#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Feather2D::Net {

using PeerId = std::uint32_t;
inline constexpr std::size_t maxMessageSize = 64 * 1024;
inline constexpr std::size_t maxDatagramSize = 65507;
inline constexpr auto defaultTimeout = std::chrono::seconds(15);

enum class EventType { Connected, Disconnected, Message };

struct Event {
    EventType type;
    PeerId peer;
    std::uint16_t channel = 0;
    std::string data; // Binary message, or diagnostic for Disconnected.
};

// Optional mapping for games with several independent message types.
class MessageDispatcher {
public:
    using Handler = std::function<void(PeerId, std::string_view)>;

    void on(std::uint16_t channel, Handler handler);
    bool dispatch(const Event &event) const;

private:
    std::unordered_map<std::uint16_t, Handler> handlers_;
};

namespace detail {
    struct TcpTransport;
    struct UdpTransport;
}

// Use each object from a single thread. Call poll() every frame, including
// while menus are visible. No callbacks run in the background. Addresses are
// IPv4 literals. Channel 0 is reserved for automatic heartbeat frames.
class TcpServer {
public:
    explicit TcpServer(std::chrono::milliseconds idleTimeout = defaultTimeout);
    ~TcpServer();

    // Port zero requests an ephemeral port. Query port() after listen().
    bool listen(std::uint16_t port, std::size_t maxPeers = 32, std::string_view bindAddress = "0.0.0.0");
    std::uint16_t port() const;
    std::size_t peerCount() const;
    bool send(PeerId peer, std::uint16_t channel, std::string_view data);
    void disconnect(PeerId peer);
    std::vector<Event> poll();
    void close();

private:
    std::chrono::milliseconds timeout_;
    std::unique_ptr<detail::TcpTransport> transport_;
};

class TcpClient {
public:
    explicit TcpClient(std::chrono::milliseconds idleTimeout = defaultTimeout);
    ~TcpClient();

    // True means the attempt started. Await Connected or Disconnected via poll().
    bool connect(std::string_view address, std::uint16_t port);
    bool connected() const;
    // True means queued, not acknowledged. A full queue rejects the new message.
    bool send(std::uint16_t channel, std::string_view data);
    std::vector<Event> poll();
    void close();

private:
    std::chrono::milliseconds timeout_;
    std::unique_ptr<detail::TcpTransport> transport_;
};

struct Datagram {
    std::string address;
    std::uint16_t port;
    std::string data;
};

// Raw datagrams, without delivery guarantees or TCP framing.
class UdpSocket {
public:
    UdpSocket();
    ~UdpSocket();

    bool bind(std::uint16_t port, std::string_view bindAddress = "0.0.0.0");
    std::uint16_t port() const;
    bool sendTo(std::string_view address, std::uint16_t port, std::string_view data);
    std::vector<Datagram> poll();
    void close();

private:
    std::unique_ptr<detail::UdpTransport> transport_;
};

// Active non-loopback IPv4 interfaces, private addresses first.
std::vector<std::string> localAddresses();

} // namespace Feather2D::Net
