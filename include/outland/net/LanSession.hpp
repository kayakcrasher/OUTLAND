#pragma once
#include "outland/net/LanProtocol.hpp"
#include "outland/net/LanSocket.hpp"
#ifdef OUTLAND_LAN_ONLINE
#include "outland/net/SureLink.hpp"
#endif
#include <cstdint>
#include <optional>
#include <utility>
#include <string>
#include <vector>

// LAN play: one game hosts (slot 0) and announces itself on the local network; others browse,
// join, wait in the lobby and start together when the host does. In the match every message goes
// through the host, which relays it to whoever it is for. Desktop and Android; not the browser.
namespace outland::net {

struct HostInfo {
    std::string name;
    Address address;       // the host's game socket
    Beacon beacon;
    double heard{0};
#ifdef OUTLAND_LAN_ONLINE
    std::uint32_t match{0};        // the same game heard over two networks is one game
    bool foreign{false};           // another version of OUTLAND: listed, so its player knows why, but closed
#endif
};

struct Peer {
    std::uint8_t slot{0};
    std::string name;
    Address address;
    double heard{0};
#ifdef OUTLAND_LAN_ONLINE
    std::uint64_t key{0};          // who they are, from one evening to the next (0: nobody we would know again)
    std::uint32_t nonce{0};        // this run of their game
    std::uint8_t phase{0};         // LanSession::Phase, as they last said
    SureLink link{};
#endif
};

struct Inbound {
    Header header;
    std::vector<std::uint8_t> payload;
};

class LanSession {
public:
    enum class Role { Off, Browsing, Host, Client };
    static constexpr double beacon_every = 1.0, ping_every = 1.0, timeout = 8.0, host_forget = 4.0;

    LanSession() = default;
    LanSession(const LanSession&) = delete;
    LanSession& operator=(const LanSession&) = delete;
    ~LanSession() { stop(); }

    static bool supported() { return LanSocket::supported(); }
    // Host a game, announced as `name` (the lobby's mode and bot level can change until it starts).
    bool host(const std::string& name, std::uint8_t mode, std::uint8_t level, double now);
    // Look for games on the network.
    bool browse();
    bool join(const HostInfo& host, const std::string& name, double now);
    // Tell the others and close.
    void stop();
    // Receive and route everything waiting; beacons, pings, timeouts. Call every frame.
    void poll(double now);

    // The host's lobby: the mode, the bots and who plays on whose side (net::Sides).
    void set_lobby(std::uint8_t mode, std::uint8_t level, std::uint8_t sides = 0);
    // The host starts the match: everyone (the host too) gets it from take_start().
    void start_match(std::uint64_t seed);
    std::optional<Start> take_start() { auto s = start_; start_.reset(); return s; }

    // In play: a message to everyone (or one slot), relayed by the host.
    template <class T> void send(Msg type, const T& message, std::uint8_t to = everyone) { send_raw(type, encode(message), to); }
    void send_raw(Msg type, const std::vector<std::uint8_t>& payload, std::uint8_t to = everyone);
    std::vector<Inbound> take_inbox() { return std::exchange(inbox_, {}); }

    [[nodiscard]] Role role() const { return role_; }
    [[nodiscard]] bool active() const { return role_ == Role::Host || role_ == Role::Client; }
    [[nodiscard]] bool hosting() const { return role_ == Role::Host; }
    [[nodiscard]] bool in_match() const { return in_match_; }
    void end_match() { in_match_ = false; }
    [[nodiscard]] std::uint8_t slot() const { return slot_; }
    [[nodiscard]] std::uint32_t match() const { return match_; }
    [[nodiscard]] const std::vector<HostInfo>& hosts() const { return hosts_; }
    [[nodiscard]] const Roster& roster() const { return roster_; }
    [[nodiscard]] std::string name_of(std::uint8_t slot) const;
    [[nodiscard]] const std::string& status() const { return status_; }
    [[nodiscard]] std::uint16_t port() const { return socket_.port(); }
#ifdef OUTLAND_LAN_ONLINE
    // ---- the shared island (docs/lan-play.md). src/net/LanOnline.cpp.
    // Where a player's game is: in the lobby, loading the world (it can't answer meanwhile), in
    // play, or back in the lobby from a match that goes on.
    enum class Phase : std::uint8_t { Lobby, Loading, Playing, Back };
    static constexpr double lobby_patience = 45, loading_patience = 120, playing_patience = 15;
    static constexpr double host_quiet = 5, bundle_every = .05;
    // Who this is: a number kept with the online character (so they get their old place back), and
    // what they wear. Before host() or join(); set_look at any time.
    void set_identity(std::uint64_t key, const std::string& look) { key_ = key; look_ = look; }
    void set_look(const std::string& look);
    // The mode people may join while it is running (255: none).
    std::uint8_t open_mode{255};
    // False while the world loads: nobody is dropped for not answering then.
    void set_playing(bool playing);
    // The island's clock in minutes: the host's game says it, everyone else hears it (-1: not yet).
    void set_clock(double minutes) { if (role_ == Role::Host) clock_ = minutes; }
    [[nodiscard]] double clock() const { return clock_; }
    // A client that hasn't heard the host for some seconds (it keeps trying to get back).
    [[nodiscard]] bool host_silent(double now) const { return role_ == Role::Client && now - host_heard_ > host_quiet; }
    [[nodiscard]] std::string look_of(std::uint8_t slot) const;
    // Messages still on their way (tests).
    [[nodiscard]] std::size_t undelivered() const;
    // Tests: this share of what is sent gets lost on the way (0..1), and how much was sent.
    double lose{0};
    bool announce{true};   // (false: no beacons, so other games on this machine don't hear of it)
    std::size_t datagrams{0}, bytes{0};
#endif
    // For tests on one machine: also announce to the loopback address.
    bool announce_loopback{true};

private:
    void send_to(const Address& to, Msg type, const std::vector<std::uint8_t>& payload, std::uint8_t from, std::uint8_t target);
    void handle(const Header& header, const std::vector<std::uint8_t>& payload, std::size_t at, const Address& from, double now);
    void broadcast_roster();
    Peer* peer(std::uint8_t slot);
#ifdef OUTLAND_LAN_ONLINE
    void poll_online(double now);
    void handle_online(const Header& header, const std::vector<std::uint8_t>& payload, const Address& from, double now);
    void host_heard_join(const std::vector<std::uint8_t>& payload, const Address& from, double now);
    void host_message(const Header& header, const std::vector<std::uint8_t>& payload);   // a sure one, from a client
    void welcome(const Peer& p);
    void drop_peer(std::uint8_t slot);
    void send_bundles();
    void send_online(Msg type, const std::vector<std::uint8_t>& payload, std::uint8_t to);
    void flush(Peer& p);
    void flush_client();
    void ask_to_join(double now);
    void send_phase();
    void lose_host(const std::string& why);
    void note_state(std::uint8_t slot, const std::vector<std::uint8_t>& state);
    [[nodiscard]] Phase phase() const;
    void forget_online();
    [[nodiscard]] Start start_message() const { return {roster_.mode, roster_.level, seed_, roster_.sides, clock_}; }
    struct Known { std::uint64_t key; std::uint32_t nonce; std::uint8_t slot; };
    struct Latest { std::uint8_t slot; std::vector<std::uint8_t> state; bool fresh; };
    std::uint64_t key_{0}, seed_{0};
    std::string look_;
    std::uint32_t nonce_{0}, links_made_{0};
    std::uint8_t visits_{0};
    std::uint32_t luck_{1};
    bool playing_{true}, seen_start_{false};
    double clock_{-1}, last_poll_{-1}, next_bundle_{0}, next_subnets_{0};
    std::vector<std::uint32_t> subnets_;   // the host: every network it calls on
    std::vector<Known> known_;         // the host: everyone who has been in this game
    std::vector<Latest> latest_;       // the host: each player's newest state, for the next bundle
    SureLink link_;                    // a client's, with the host
#endif

    Role role_{Role::Off};
    LanSocket socket_, discovery_;
    std::uint8_t slot_{0};
    std::uint32_t match_{0};
    std::string name_;
    Roster roster_;
    std::vector<Peer> peers_;          // the host's clients
    Address host_address_;
    double host_heard_{0}, next_beacon_{0}, next_ping_{0};
    std::vector<HostInfo> hosts_;
    std::optional<Start> start_;
    bool in_match_{false};
    bool joining_{false};
    double next_join_{0};
    std::vector<Inbound> inbox_;
    std::string status_;
};

}
