#pragma once
#include "outland/net/LanProtocol.hpp"
#include <cstdint>
#include <deque>
#include <map>
#include <vector>

// One direction-pair of a LAN connection that loses nothing: what someone took, dropped, hit or
// threw is numbered, sent again until the other end says it has it, and handed over once, in order.
// (Positions go without: the next one is along in a twentieth of a second.) docs/lan-play.md
namespace outland::net {

struct SureItem {
    std::uint32_t number{0};
    Header header;                       // the message inside (its type, from and to)
    std::vector<std::uint8_t> payload;
};

class SureLink {
public:
    static constexpr std::size_t window = 32;        // on their way at once
    static constexpr std::size_t most_waiting = 4096;
    static constexpr double first_wait = .15, longest_wait = 2;

    SureLink() = default;
    explicit SureLink(std::uint32_t id) : id_(id) {}
    [[nodiscard]] std::uint32_t id() const { return id_; }
    // The other end forgot this link and made a new one: whatever it never said it had goes again.
    void restart(std::uint32_t id);

    // False when far too much is waiting (the other end has been gone for long).
    bool push(const Header& header, const std::vector<std::uint8_t>& payload);
    // What to send now: new messages, and those not answered in time. `send(item)` for each.
    template <class Send> void flush(double now, Send&& send) {
        std::size_t n = 0;
        for (auto& w : waiting_) {
            if (++n > window) break;
            if (now < w.next) continue;
            w.next = now + w.wait;
            w.wait = w.wait * 2 < longest_wait ? w.wait * 2 : longest_wait;
            send(w.item);
        }
    }
    void acknowledged(std::uint32_t up_to);          // the other end has everything up to this number
    [[nodiscard]] std::size_t waiting() const { return waiting_.size(); }

    // A numbered message came in; whatever is now next in line, in order.
    std::vector<SureItem> arrived(SureItem item);
    [[nodiscard]] std::uint32_t received() const { return next_in_ - 1; }   // to acknowledge

private:
    struct Waiting { SureItem item; double next{0}, wait{first_wait}; };
    std::uint32_t id_{0}, next_out_{1}, next_in_{1};
    std::deque<Waiting> waiting_;
    std::map<std::uint32_t, SureItem> early_;
};

// The message as it travels: the link's id, the number, then the message inside.
std::vector<std::uint8_t> encode_sure(std::uint32_t link, const SureItem& item);
bool decode_sure(const std::vector<std::uint8_t>& payload, std::uint32_t& link, SureItem& item);

}
