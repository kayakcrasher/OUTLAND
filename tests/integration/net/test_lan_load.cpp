// LAN online under load: twelve people (the cap, the maintainer 2026-12-25) on one shared island, in real
// time. Every client finds the game the way a phone does - from the host's beacons, not a handed address -
// joins, and then all twelve play for 20 s at play size: each sends its state 20 times a second and a message
// that must arrive (a hit) once a second. Measured: the host's datagrams and bytes a second, how often each
// player hears every other, how old those updates are when they arrive, that every must-arrive message
// arrives, and that nobody is dropped. Loopback, so this is the code's load, not the Wi-Fi's.
#include "outland/net/LanSession.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>
using namespace outland::net;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
double seconds() {
    static const auto t0 = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() + 100;
}
constexpr std::uint8_t explore = 3;   // game::GameMode::Explore
constexpr int players = 12;
struct Player {
    std::unique_ptr<LanSession> lan = std::make_unique<LanSession>();
    std::map<int, int> states;             // updates heard, by sender's slot
    std::vector<double> ages;              // how old each update was on arrival (s)
    int hits = 0;                          // must-arrive messages heard
    bool started = false;
};
// Poll everyone for `span` seconds at 60 Hz, calling `each` once per frame first.
template <class F> void run(std::vector<std::unique_ptr<Player>>& all, double span, F&& each) {
    const double end = seconds() + span;
    double next = seconds();
    while (seconds() < end) {
        const double now = seconds();
        each(now);
        for (auto& p : all) {
            p->lan->poll(now);
            for (auto& m : p->lan->take_inbox()) {
                if (m.header.type == Msg::State) {
                    PlayerState s;
                    if (decode(m.payload, s)) {
                        ++p->states[m.header.from];
                        p->ages.push_back(now - static_cast<double>(s.time));
                    }
                } else if (m.header.type == Msg::Hit) {
                    ++p->hits;
                }
            }
            if (p->lan->take_start()) p->started = true;
        }
        next += 1.0 / 60;
        std::this_thread::sleep_until(std::chrono::steady_clock::now() + std::chrono::duration<double>(std::max(0.0, next - seconds())));
    }
}
}

int main() {
    if (!LanSession::supported()) { std::printf("no sockets here: skipped\n"); return 0; }
    std::vector<std::unique_ptr<Player>> all;
    all.push_back(std::make_unique<Player>());
    auto& host = *all.front()->lan;
    check(host.host("HOST", explore, 1, seconds()), "the host opens a game");
    // Each client browses, finds the host by its beacon, and joins - one after another, as people arrive.
    for (int k = 1; k < players; ++k) {
        all.push_back(std::make_unique<Player>());
        auto& lan = *all.back()->lan;
        lan.set_identity(1000 + static_cast<std::uint64_t>(k), "");
        check(lan.browse(), "player " + std::to_string(k) + " browses");
        const HostInfo* found = nullptr;
        const double give_up = seconds() + 6;
        run(all, 0.1, [](double) {});
        while (!found && seconds() < give_up) {
            for (const auto& h : lan.hosts())
                if (h.address.port == host.port()) found = &h;
            if (!found) run(all, 0.1, [](double) {});
        }
        check(found != nullptr, "player " + std::to_string(k) + " hears the game's beacon");
        if (!found) continue;
        const HostInfo where = *found;
        check(lan.join(where, "LUDANTO " + std::to_string(k), seconds()), "player " + std::to_string(k) + " joins");
        run(all, 0.4, [](double) {});
    }
    run(all, 1.5, [](double) {});
    check(host.roster().players.size() == static_cast<std::size_t>(players),
          "all twelve in the game: " + std::to_string(host.roster().players.size()));
    host.set_lobby(explore, 1);
    host.start_match(0x12AB);
    for (auto& p : all) p->lan->set_playing(true);
    run(all, 1.5, [](double) {});
    int started = 0;
    for (auto& p : all) started += p->started || p->lan->in_match();
    check(started == players, "the match starts for everyone: " + std::to_string(started));

    // Twenty seconds of play.
    for (auto& p : all) { p->states.clear(); p->ages.clear(); p->hits = 0; }
    const auto datagrams = host.datagrams, bytes = host.bytes;
    constexpr double play = 20;
    double next_state = seconds(), next_hit = seconds() + 1;
    int hits_sent = 0;
    run(all, play, [&](double now) {
        if (now >= next_state) {
            next_state += 1.0 / 20;
            for (auto& p : all) {
                const auto slot = static_cast<float>(p->lan->slot());
                p->lan->send(Msg::State, PlayerState{static_cast<float>(now), {slot * 10, 0, slot}, 0, 0, {1, 0, 0}, 100, 0, StateAlive | StateGrounded});
            }
        }
        if (now >= next_hit) {
            next_hit += 1;
            for (auto& p : all) { p->lan->send(Msg::Hit, Hit{p->lan->slot(), 5, {}, 1}); ++hits_sent; }
        }
    });
    run(all, 1.5, [](double) {});   // (the last must-arrive messages home)
    const double rate = static_cast<double>(host.datagrams - datagrams) / play;
    const double kbs = static_cast<double>(host.bytes - bytes) / play / 1024;
    std::printf("  twelve players: the host sends %.0f datagrams/s, %.1f KB/s\n", rate, kbs);
    check(rate < 1000, "the host's datagrams stay under 1,000 a second");
    check(kbs < 400, "the host's traffic stays under 400 KB/s");

    // Everyone hears everyone, often enough to move smoothly, and not late.
    int fewest = 1 << 30;
    std::vector<double> ages;
    for (auto& p : all) {
        for (auto& q : all) {
            if (p == q) continue;
            fewest = std::min(fewest, p->states[q->lan->slot()]);
        }
        ages.insert(ages.end(), p->ages.begin(), p->ages.end());
    }
    std::sort(ages.begin(), ages.end());
    const double p95 = ages.empty() ? 1e9 : ages[ages.size() * 95 / 100];
    std::printf("  each hears each other at least %.1f times a second; 95%% of updates within %.0f ms\n", fewest / play, p95 * 1000);
    check(fewest / play >= 10, "every player hears every other at least 10 times a second");
    check(p95 < 0.15, "95% of updates arrive within 150 ms");
    // Every must-arrive message reaches everyone but its sender, and nobody was dropped.
    int heard = 0;
    for (auto& p : all) heard += p->hits;
    check(heard == hits_sent * (players - 1), "every hit arrives everywhere: " + std::to_string(heard) + " of " + std::to_string(hits_sent * (players - 1)));
    check(host.roster().players.size() == static_cast<std::size_t>(players), "nobody dropped: " + std::to_string(host.roster().players.size()));

    for (auto& p : all) p->lan->stop();
    if (failures) return 1;
    std::printf("[PASS] twelve on the shared island\n");
    return 0;
}
