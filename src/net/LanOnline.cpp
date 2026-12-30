// The shared island over LAN (OUTLAND_LAN_ONLINE): people join and come back while the game runs,
// nobody is dropped for loading slowly, what must arrive arrives (SureLink), and the host sends
// everybody's positions in one datagram instead of one each. See docs/lan-play.md.
#include "outland/net/LanSession.hpp"
#include <algorithm>
#include <cmath>

namespace outland::net {
namespace {
constexpr std::size_t bundle_bytes = 1200;   // fits one Wi-Fi packet with its headers
constexpr double same_key_moment = 3;        // two games with one key heard this close together are two people
// At most 24 bytes, never half a letter.
std::string clean_name(std::string name) {
    while (name.size() > 24) {
        while (name.size() > 1 && (static_cast<unsigned char>(name.back()) & 0xC0) == 0x80) name.pop_back();
        name.pop_back();
    }
    return name.empty() ? std::string("PLAYER") : name;
}
}

LanSession::Phase LanSession::phase() const {
    return in_match_ ? (playing_ ? Phase::Playing : Phase::Loading) : seen_start_ ? Phase::Back : Phase::Lobby;
}

std::string LanSession::look_of(std::uint8_t slot) const {
    for (const auto& p : roster_.players) if (p.slot == slot) return p.look;
    return {};
}

std::size_t LanSession::undelivered() const {
    std::size_t n = link_.waiting();
    for (const auto& p : peers_) n += p.link.waiting();
    return n;
}

void LanSession::forget_online() {
    known_.clear();
    latest_.clear();
    link_ = SureLink{};
    seed_ = 0;
    clock_ = last_poll_ = -1;
    next_subnets_ = 0;
    playing_ = true;
    seen_start_ = false;
}

void LanSession::set_look(const std::string& look) {
    if (look == look_) return;
    look_ = look;
    if (role_ == Role::Host) {
        for (auto& p : roster_.players) if (p.slot == 0) p.look = look;
        broadcast_roster();
    } else if (role_ == Role::Client) send_online(Msg::Look, encode(Look{look}), 0);
}

void LanSession::send_phase() {
    Writer w;
    w.u8(static_cast<std::uint8_t>(phase()));
    send_to(host_address_, Msg::Ping, w.bytes, slot_, 0);
}

void LanSession::set_playing(bool playing) {
    if (playing_ == playing) return;
    playing_ = playing;
    // Said at once (and again, in case it is lost): the game is about to stop answering.
    if (role_ == Role::Client && match_ != 0) for (int i = 0; i < 3; ++i) send_phase();
}

void LanSession::ask_to_join(double now) {
    Writer w;
    w.str(name_); w.str(look_); w.u64(key_); w.u32(nonce_);
    send_to(host_address_, Msg::Join, w.bytes, slot_, 0);
    next_join_ = now + 1;
}

void LanSession::lose_host(const std::string& why) {
    status_ = why;
    const bool was = in_match_;
    socket_.close();
    role_ = discovery_.is_open() ? Role::Browsing : Role::Off;
    match_ = 0;
    roster_ = {};
    in_match_ = joining_ = false;
    forget_online();
    if (was) inbox_.push_back({{Msg::Leave, 0, everyone, 0}, {}});
}

// ---------------------------------------------------------------- sending

void LanSession::flush(Peer& p) {
    p.link.flush(last_poll_, [&](const SureItem& item) {
        send_to(p.address, Msg::Sure, encode_sure(p.link.id(), item), 0, p.slot);
    });
}

void LanSession::flush_client() {
    link_.flush(last_poll_, [&](const SureItem& item) {
        send_to(host_address_, Msg::Sure, encode_sure(link_.id(), item), slot_, 0);
    });
}

void LanSession::note_state(std::uint8_t slot, const std::vector<std::uint8_t>& state) {
    if (state.size() > 255) return;
    const auto found = std::find_if(latest_.begin(), latest_.end(), [&](const Latest& l) { return l.slot == slot; });
    if (found == latest_.end()) latest_.push_back({slot, state, true});
    else {found->state = state; found->fresh = true;}
}

void LanSession::send_online(Msg type, const std::vector<std::uint8_t>& payload, std::uint8_t to) {
    if (role_ == Role::Host) {
        if (type == Msg::State) {note_state(0, payload); return;}
        for (auto& p : peers_) {
            if (to != everyone && to != p.slot) continue;
            if (sure(type)) {p.link.push({type, 0, to, match_}, payload); flush(p);}
            else if (p.phase != static_cast<std::uint8_t>(Phase::Loading)) send_to(p.address, type, payload, 0, to);
        }
    } else if (role_ == Role::Client && match_ != 0) {
        if (sure(type)) {link_.push({type, slot_, to, match_}, payload); flush_client();}
        else send_to(host_address_, type, payload, slot_, to);
    }
}

void LanSession::send_bundles() {
    for (const auto& p : peers_) {
        if (p.phase == static_cast<std::uint8_t>(Phase::Loading)) continue;
        Writer w;
        for (const auto& l : latest_) {
            if (!l.fresh || l.slot == p.slot) continue;
            if (w.bytes.size() + l.state.size() + 2 > bundle_bytes) {
                send_to(p.address, Msg::Bundle, w.bytes, 0, p.slot);
                w.bytes.clear();
            }
            w.u8(l.slot); w.u8(static_cast<std::uint8_t>(l.state.size()));
            w.bytes.insert(w.bytes.end(), l.state.begin(), l.state.end());
        }
        if (!w.bytes.empty()) send_to(p.address, Msg::Bundle, w.bytes, 0, p.slot);
    }
    for (auto& l : latest_) l.fresh = false;
}

// ---------------------------------------------------------------- every frame

void LanSession::poll_online(double now) {
    // This game itself was away (loading, or the phone was asleep): that is nobody else's silence.
    if (last_poll_ >= 0 && now - last_poll_ > 1) {
        const double away = now - last_poll_;
        for (auto& p : peers_) p.heard += away;
        host_heard_ += away;
    }
    last_poll_ = now;
    std::vector<std::uint8_t> datagram;
    Address from;
    while (socket_.receive(datagram, from)) {
        Header header;
        std::size_t at = 0;
        if (!unpack(datagram, header, at)) continue;
        handle_online(header, {datagram.begin() + static_cast<std::ptrdiff_t>(at), datagram.end()}, from, now);
    }
    if (role_ == Role::Host) {
        if (announce && now >= next_beacon_) {
            next_beacon_ = now + beacon_every;
            const bool room = peers_.size() + 1 < static_cast<std::size_t>(max_players);
            const Beacon beacon{name_, roster_.mode, roster_.level, static_cast<std::uint8_t>(peers_.size() + 1), socket_.port(),
                                room && (!in_match_ || roster_.mode == open_mode), roster_.sides};
            const auto bytes = pack({Msg::Beacon, 0, everyone, match_}, encode(beacon));
            socket_.send(Address::broadcast(discovery_port), bytes);
            if (now >= next_subnets_) {next_subnets_ = now + 5; subnets_ = LanSocket::subnets();}   // (Wi-Fi may come up later)
            for (const auto net : subnets_) socket_.send({net, discovery_port}, bytes);
            if (announce_loopback) socket_.send(Address::loopback(discovery_port), bytes);
        }
        std::vector<std::uint8_t> gone;
        for (const auto& p : peers_) {
            const auto at = static_cast<Phase>(p.phase);
            const double patience = at == Phase::Playing ? playing_patience :
                                    at == Phase::Loading || (at == Phase::Lobby && in_match_) ? loading_patience : lobby_patience;
            if (now - p.heard > patience) gone.push_back(p.slot);
        }
        for (const auto slot : gone) drop_peer(slot);
        if (now >= next_ping_) {
            next_ping_ = now + ping_every;
            Writer w;
            w.f64(clock_);
            const auto roster = encode(roster_);
            for (const auto& p : peers_) {
                send_to(p.address, Msg::Ping, w.bytes, 0, p.slot);
                send_to(p.address, Msg::Roster, roster, 0, p.slot);
                // Still in the lobby: the start was lost on the way.
                if (in_match_ && p.phase == static_cast<std::uint8_t>(Phase::Lobby)) send_to(p.address, Msg::Start, encode(start_message()), 0, p.slot);
            }
        }
        if (now >= next_bundle_) {next_bundle_ = now + bundle_every; send_bundles();}
        for (auto& p : peers_) flush(p);
        return;
    }
    if (role_ == Role::Client) {
        if (now >= next_ping_) {next_ping_ = now + ping_every; send_phase();}
        const double silent = now - host_heard_;
        if (silent > (in_match_ ? loading_patience : lobby_patience)) {lose_host("Lost the host"); return;}
        // Quiet for a while: perhaps it is loading, perhaps it has given us up. Ask to be let back in.
        if (silent > host_quiet) joining_ = true;
        if (joining_ && now >= next_join_) ask_to_join(now);
        flush_client();
    } else if (joining_ && now >= next_join_) {
        if (now - host_heard_ > lobby_patience) {joining_ = false; status_ = "The host did not answer";}
        else ask_to_join(now);
    }
}

// ---------------------------------------------------------------- the host

void LanSession::welcome(const Peer& p) {
    Writer w;
    w.u8(p.slot); w.u32(p.link.id());
    send_to(p.address, Msg::Welcome, w.bytes, 0, p.slot);
    broadcast_roster();
    if (in_match_ && p.phase == static_cast<std::uint8_t>(Phase::Lobby)) send_to(p.address, Msg::Start, encode(start_message()), 0, p.slot);
}

void LanSession::drop_peer(std::uint8_t slot) {
    std::erase_if(peers_, [&](const Peer& p) { return p.slot == slot; });
    std::erase_if(roster_.players, [&](const RosterEntry& e) { return e.slot == slot; });
    std::erase_if(latest_, [&](const Latest& l) { return l.slot == slot; });
    inbox_.push_back({{Msg::Leave, slot, everyone, match_}, {}});
    broadcast_roster();
}

void LanSession::host_heard_join(const std::vector<std::uint8_t>& payload, const Address& from, double now) {
    Reader r(payload.data(), payload.size());
    const std::string name = clean_name(r.str());
    std::string look = r.str();
    std::uint64_t key = r.u64();
    const std::uint32_t nonce = r.u32();
    if (!r.ok()) return;
    if (look.size() > 64) look.clear();
    Peer* here = nullptr;
    for (auto& p : peers_) if (p.address == from) here = &p;
    if (!here && key != 0) for (auto& p : peers_) if (p.key == key) here = &p;
    if (here && !(here->address == from) && here->nonce != nonce && now - here->heard < same_key_moment) {here = nullptr; key = 0;}   // a copied save: somebody else
    // The same run of their game: the welcome was lost, or their address changed.
    if (here && here->nonce == nonce) {here->address = from; here->heard = now; welcome(*here); return;}
    const auto known = std::find_if(known_.begin(), known_.end(), [&](const Known& k) { return key != 0 && k.key == key; });
    const bool same_run = known != known_.end() && known->nonce == nonce;
    const auto refuse = [&](const char* why) {
        Writer w;
        w.str(why);
        socket_.send(from, pack({Msg::Reject, 0, everyone, match_}, w.bytes));
    };
    // Into a running match only where the mode allows it, or straight back into the one they were in.
    if (in_match_ && roster_.mode != open_mode && !same_run) return refuse("The match has started");
    if (here) drop_peer(here->slot);   // the game was started again: the old one is over
    if (peers_.size() + 1 >= static_cast<std::size_t>(max_players)) return refuse("The game is full");
    // Their old place if nobody has it, else one that nobody is likely to come back for.
    std::uint8_t slot = 0;
    if (known != known_.end() && !peer(known->slot)) slot = known->slot;
    for (std::uint8_t s = 1; slot == 0 && s < max_players; ++s)
        if (!peer(s) && std::none_of(known_.begin(), known_.end(), [&](const Known& k) { return k.slot == s; })) slot = s;
    for (std::uint8_t s = 1; slot == 0 && s < max_players; ++s) if (!peer(s)) slot = s;
    std::erase_if(known_, [&](const Known& k) { return k.slot == slot || (key != 0 && k.key == key); });
    if (key != 0) known_.push_back({key, nonce, slot});
    Peer fresh;
    fresh.slot = slot; fresh.name = name; fresh.address = from; fresh.heard = now;
    fresh.key = key; fresh.nonce = nonce;
    fresh.link = SureLink{++links_made_};
    // (Back in a match they never left: their world is already loaded.)
    fresh.phase = static_cast<std::uint8_t>(in_match_ && same_run ? Phase::Playing : Phase::Lobby);
    peers_.push_back(std::move(fresh));
    roster_.players.push_back({slot, name, look, ++visits_});
    welcome(peers_.back());
    if (in_match_) inbox_.push_back({{Msg::Join, slot, everyone, match_}, {}});   // the game: tell them what has happened
}

void LanSession::host_message(const Header& header, const std::vector<std::uint8_t>& payload) {
    if (header.type == Msg::Look) {
        Look look;
        if (!decode(payload, look)) return;
        for (auto& p : roster_.players) if (p.slot == header.from) p.look = look.id;
        broadcast_roster();
        return;
    }
    if (header.to == everyone || header.to == 0) inbox_.push_back({header, payload});
    for (auto& p : peers_)
        if (p.slot != header.from && (header.to == everyone || header.to == p.slot)) {p.link.push(header, payload); flush(p);}
}

// ---------------------------------------------------------------- receiving

void LanSession::handle_online(const Header& header, const std::vector<std::uint8_t>& payload, const Address& from, double now) {
    const auto receipt = [&](const Address& to, const SureLink& link, std::uint8_t target) {
        Writer w;
        w.u32(link.id()); w.u32(link.received());
        send_to(to, Msg::Receipt, w.bytes, slot_, target);
    };
    const auto acknowledged = [&](SureLink& link) {
        Reader r(payload.data(), payload.size());
        const auto id = r.u32(), up_to = r.u32();
        if (r.ok() && id == link.id()) link.acknowledged(up_to);
    };
    if (role_ == Role::Host) {
        if (header.type == Msg::Join) {host_heard_join(payload, from, now); return;}
        if (header.match != match_) return;
        Peer* sender = peer(header.from);
        if (!sender || !(sender->address == from)) return;
        sender->heard = now;
        switch (header.type) {
        case Msg::Ping:
            if (payload.size() == 1 && payload[0] <= static_cast<std::uint8_t>(Phase::Back)) sender->phase = payload[0];
            return;
        case Msg::Leave: drop_peer(sender->slot); return;
        case Msg::Receipt: acknowledged(sender->link); return;
        case Msg::State:
            note_state(sender->slot, payload);
            inbox_.push_back({header, payload});
            return;
        case Msg::Sure: {
            std::uint32_t link = 0;
            SureItem item;
            if (!decode_sure(payload, link, item) || link != sender->link.id()) return;
            const auto slot = sender->slot;
            const auto ready = sender->link.arrived(std::move(item));
            receipt(from, sender->link, slot);
            for (const auto& m : ready) host_message({m.header.type, slot, m.header.to, match_}, m.payload);
            return;
        }
#ifdef OUTLAND_LAN_PEOPLE
        // The people and cars round a player: for everyone near enough to see any of them.
        case Msg::People: {
            const auto feet = [&](std::uint8_t slot, Vector3& at) {
                for (const auto& l : latest_) if (PlayerState s; l.slot == slot && decode(l.state, s)) {at = s.feet; return true;}
                return false;
            };
            Vector3 here{}, there{};
            const bool known = feet(sender->slot, here);
            inbox_.push_back({header, payload});
            for (const auto& p : peers_) {
                if (p.slot == sender->slot || p.phase == static_cast<std::uint8_t>(Phase::Loading)) continue;
                if (known && feet(p.slot, there) && std::hypot(here.x - there.x, here.z - there.z) > people_reach) continue;
                send_to(p.address, Msg::People, payload, sender->slot, everyone);
            }
            return;
        }
#endif
        default: return;
        }
    }
    // A client (or one still browsing, mid-join).
    if (!(from == host_address_)) return;
    if (header.type == Msg::Welcome) {
        Reader r(payload.data(), payload.size());
        const auto slot = r.u8();
        const auto link = r.u32();
        if (!joining_ || !r.ok() || slot == 0 || slot >= max_players) return;
        if (in_match_ && header.match != match_) return;   // another game at the old address
        host_heard_ = now;
        slot_ = slot;
        match_ = header.match;
        role_ = Role::Client;
        joining_ = false;
        if (link != link_.id()) link_.restart(link);
        if (!in_match_) status_ = "In the lobby - waiting for the host to start";
        return;
    }
    if (header.type == Msg::Reject) {
        if (!joining_) return;
        Reader r(payload.data(), payload.size());
        const std::string why = "Could not join: " + r.str();
        if (role_ == Role::Client) lose_host(why);
        joining_ = false;
        status_ = why;
        return;
    }
    if (header.match != match_ || match_ == 0) return;
    host_heard_ = now;
    joining_ = false;   // (it knows us)
    switch (header.type) {
    case Msg::Roster: {
        Roster roster;
        if (!decode(payload, roster)) return;
        // Who has gone, who has come: the host says so with the roster.
        if (in_match_ && !roster_.players.empty()) {
            const auto find = [](const Roster& in, std::uint8_t slot) -> const RosterEntry* {
                for (const auto& p : in.players) if (p.slot == slot) return &p;
                return nullptr;
            };
            for (const auto& old : roster_.players) {
                const auto* still = find(roster, old.slot);
                if (old.slot != slot_ && old.slot != 0 && (!still || still->visit != old.visit)) inbox_.push_back({{Msg::Leave, old.slot, everyone, match_}, {old.name.begin(), old.name.end()}});
            }
            for (const auto& p : roster.players) {
                const auto* before = find(roster_, p.slot);
                if (p.slot != slot_ && p.slot != 0 && (!before || before->visit != p.visit)) inbox_.push_back({{Msg::Join, p.slot, everyone, match_}, {}});
            }
        }
        roster_ = std::move(roster);
        return;
    }
    case Msg::Start: {
        Start start;
        if (!decode(payload, start) || in_match_ || (seen_start_ && start.seed == seed_)) return;
        seed_ = start.seed;
        clock_ = start.clock;
        start_ = start;
        in_match_ = seen_start_ = true;
        send_phase();
        return;
    }
    case Msg::Ping: {
        Reader r(payload.data(), payload.size());
        const double clock = r.f64();
        if (r.ok() && clock >= 0) clock_ = clock;
        return;
    }
    case Msg::Leave: if (header.from == 0) lose_host("The host left"); return;
    case Msg::Receipt: acknowledged(link_); return;
    case Msg::Sure: {
        std::uint32_t link = 0;
        SureItem item;
        if (!decode_sure(payload, link, item) || link != link_.id()) return;
        const auto ready = link_.arrived(std::move(item));
        receipt(from, link_, 0);
        for (const auto& m : ready) inbox_.push_back({{m.header.type, m.header.from, m.header.to, match_}, m.payload});
        return;
    }
    case Msg::Bundle:
        for (std::size_t at = 0; at + 2 <= payload.size();) {
            const std::uint8_t slot = payload[at];
            const std::size_t size = payload[at + 1];
            at += 2;
            if (at + size > payload.size()) return;
            const auto begin = payload.begin() + static_cast<std::ptrdiff_t>(at);
            if (slot != slot_) inbox_.push_back({{Msg::State, slot, everyone, match_}, {begin, begin + static_cast<std::ptrdiff_t>(size)}});
            at += size;
        }
        return;
    default: inbox_.push_back({header, payload});
    }
}

}
