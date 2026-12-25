#pragma once
#include "outland/game/campaign/Campaign.hpp"
#include <raylib.h>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

// The first mission, La longa vojo (the long road): the towboat's skipper has six boxes of fish on ice
// for Vilaĝa Vendejo, the shop in Fajrejo, and the pickup on loan is going that way. It is a favour, asked
// once the player has the house: they can say no, or never ask. On the way it shows how driving, the
// little map and the big one work, and it leaves the player where the rest of Verda begins.
//
// These are its rules and its words (docs/long-road.md). The game finds the road, places the shopkeeper,
// draws the boxes in the bed and the line on the maps, and pays.
namespace outland::game::campaign {

class LongRoad {
public:
    enum class Step : std::uint8_t {
        Open,      // the skipper would ask
        Pickup,    // said yes: to the pickup
        Driving,   // on the road
        There,     // pulled up at the shop: a word with the shopkeeper
        Paid,      // done; the skipper has yet to say so
        Done,
    };
    static constexpr const char* keeper = "Vendisto";   // the shopkeeper in Fajrejo; no name given
    static constexpr int full = 6, box_pay = 100;       // boxes of fish; kronoj for each that gets there
    static constexpr float knock = 9;                   // the damage (of the pickup's 100) that loses a box
    static constexpr float arrive = 42;                 // this near the shopkeeper is there
    static constexpr float hail = 10;                   // this near the fish can be handed over: past the pickups parked at the shop's front
    static constexpr float astray = 45;                 // this far off the line: find the way again

    static constexpr float first_call = 3000, top_call = 2430, high = 40;   // where the skipper rings: metres left; and how high up the second

    struct Frame {
        float dt{0};
        Vector3 feet{}, pickup{}, shop{};   // the player, the pickup, the shopkeeper
        bool sound{true};                   // the pickup still runs
        bool driving{false};                // the player is at its wheel
        float speed{0}, health{100};
        bool map_open{false};
    };
    struct News {
        std::string phone;       // the skipper rings ("" no)
        bool box_lost{false};
        bool lost{false};        // the pickup is finished, the fish with it: the skipper would ask again
        bool moved_on{false};    // the step changed (save)
    };

    void restore(int step, int boxes);
    [[nodiscard]] Step step() const { return step_; }
    [[nodiscard]] int boxes() const { return boxes_; }
    [[nodiscard]] int pay() const { return boxes_ * box_pay; }
    [[nodiscard]] bool on() const { return step_ == Step::Pickup || step_ == Step::Driving || step_ == Step::There; }
    [[nodiscard]] bool loaded() const { return on(); }              // the boxes are in the bed
    [[nodiscard]] bool by_shop(Vector3 feet, Vector3 shop) const;   // there, and near enough to hand it over
    [[nodiscard]] bool finished() const { return step_ >= Step::Paid; }

    void accept();                                                  // the player said yes
    void hand_over();                                               // the shopkeeper has the fish
    void thanked() { if (step_ == Step::Paid) step_ = Step::Done; }
    News update(const Frame& frame);

    // The road, from the pickup to the shop; what is left of it, for the maps; and how far that is.
    void set_road(std::vector<Vector3> points);
    [[nodiscard]] bool has_road() const { return road_.size() > 1; }
    [[nodiscard]] bool off_road() const { return off_ > astray; }
    [[nodiscard]] std::span<const Vector3> ahead() const;
    [[nodiscard]] float left() const;                               // metres

    // The goal of the moment, and a word on how things work under it ("" none).
    [[nodiscard]] std::string objective(bool at_the_wheel) const;
    [[nodiscard]] std::string lesson(bool touch) const;

    // The words. ({name} is the player's.)
    [[nodiscard]] const std::vector<Line>& asking() const;          // the skipper: will you?
    [[nodiscard]] std::vector<Line> handing_over() const;           // the shopkeeper
    static const std::vector<Line>& thanks();                       // the skipper, afterwards

private:
    void set(Step step) { step_ = step; moved_ = true; }
    Step step_{Step::Open};
    int boxes_{full};
    bool again_{false}, moved_{false};
    bool saw_map_{false};
    float health_{-1}, hurt_{0};      // the pickup's at the last look; damage since the last box was lost
    float driven_{0};
    int rung_{0};                     // the skipper's calls made
    std::vector<Vector3> road_;
    std::vector<float> along_;        // metres to each point of it
    std::size_t at_{0};               // the stretch the pickup is on
    float progress_{0}, off_{0};
};

} // namespace outland::game::campaign
