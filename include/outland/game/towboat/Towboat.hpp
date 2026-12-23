#pragma once
#include "outland/game/boats/Boat.hpp"
#include "outland/world/Marina.hpp"
#include <raylib.h>
#include <string>
#include <vector>

// La trenŝipo de Fora Haveno (docs/towboat.md): called by anyone in trouble at sea - in the water, or
// at the helm of a boat that is wrecked or dry - she steams in from the offing, takes them aboard, puts
// their boat on her line and brings both to the nearest harbour. The rules only: no drawing, and the
// caller says what the water is like (game::boats::Probe).
namespace outland::game::towboat {

inline constexpr float half_length = 6.75F, half_beam = 2.6F, draught = 2.2F;
inline constexpr float speed = 13;                 // m/s on her way out
inline constexpr float ride = 20;                  // seconds under tow before the harbour (USE skips it)
inline constexpr float patience = 120;             // seconds she waits alongside
inline constexpr float reach_swimming = 9, reach_helm = 80;   // from her side: a hand up, or a line thrown
inline constexpr int fee = 150;                    // for the boat; lives are saved for nothing

enum class Stage { Moored, Coming, Alongside, Towing, Leaving };

class Towboat {
public:
    [[nodiscard]] Stage stage() const { return stage_; }
    [[nodiscard]] bool out() const { return stage_ != Stage::Moored; }
    [[nodiscard]] bool aboard() const { return stage_ == Stage::Towing; }
    // Sets out for `who`, down a clear stretch of deep water. False: there is no way in to them.
    bool call(Vector3 who, const boats::Probe& water);
    // One step; `who` is where the caller is now, `time` the swell's clock. True: she has just come alongside.
    bool update(float dt, Vector3 who, float sea, float time);
    // How far a point is from her side.
    [[nodiscard]] float gap(Vector3 from) const;
    [[nodiscard]] bool in_reach(Vector3 from, bool at_helm) const { return stage_ == Stage::Alongside && gap(from) <= (at_helm ? reach_helm : reach_swimming); }
    // They are aboard; their boat (its half length; 0: none), where she lies and heads.
    void board(float boat_half_length, Vector3 boat, float boat_yaw);
    void hurry() { if (stage_ == Stage::Towing) under_way_ = ride; }
    [[nodiscard]] bool arrived() const { return stage_ == Stage::Towing && under_way_ >= ride; }
    [[nodiscard]] bool given_up() const { return stage_ == Stage::Alongside && waited_ > patience; }
    void dismiss();                                             // not wanted after all: she steams home
    void moor() { *this = {}; }

    [[nodiscard]] Vector3 position() const { return at_; }     // on the waterline
    [[nodiscard]] float yaw() const { return yaw_; }           // degrees, as boats::Boat
    [[nodiscard]] float pitch() const { return pitch_; }
    [[nodiscard]] float roll() const { return roll_; }
    [[nodiscard]] float way() const { return speed_; }         // m/s ahead
    [[nodiscard]] Vector3 point(Vector3 local) const;          // of her model (x across, y up, z to the bow)
    [[nodiscard]] Vector3 deck() const { return point({.85F, 1.02F, -4.6F}); }   // where they stand
    [[nodiscard]] bool towing_boat() const { return tow_half_ > 0; }
    [[nodiscard]] Vector3 tow() const { return tow_; }
    [[nodiscard]] float tow_yaw() const { return tow_yaw_; }
    [[nodiscard]] float tow_half() const { return tow_half_; }
    struct Foam { Vector3 at; float yaw, born, strength; };
    [[nodiscard]] const std::vector<Foam>& wake() const { return wake_; }

private:
    void steer(float toward, float wanted, float dt);
    Stage stage_{Stage::Moored};
    Vector3 at_{}, tow_{};
    Vector2 out_{0, 1}, lane_{};   // the way back to open water, and where that lane starts
    float standoff_{0}, yaw_{0}, speed_{0}, pitch_{0}, roll_{0};
    float waited_{0}, under_way_{0}, tow_yaw_{0}, tow_half_{0};
    std::vector<Foam> wake_;
};

// Where she brings people in, nearest first: Fora Haveno's quay and the marinas.
struct Berth { Vector3 at; float yaw; };
struct Harbour {
    std::string name;
    Vector3 ashore;                // feet
    float yaw;                     // degrees: the way they face
    const world::marina::Marina* marina{nullptr};
    // Places for a boat that long, the likeliest first.
    [[nodiscard]] std::vector<Berth> berths(float length) const;
};
std::vector<Harbour> harbours(Vector3 from);

// A boat that will not bring anyone home: wrecked, her engine gone, or dry.
[[nodiscard]] inline bool in_trouble(bool destroyed, float health, float engine, float fuel, bool rowed) {
    return destroyed || health <= 0 || (!rowed && (engine <= 5 || fuel <= 0));
}

// The model, her tow line and her wake. `hull` is the towboat's own model, drawn from `keel`: its
// middle and its lowest point in the design's frame.
void draw(const Towboat& boat, const Model& hull, Vector3 keel, float time);
}
