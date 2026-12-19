#pragma once
#include <raylib.h>
#include <cstdint>
#include <random>
#include <vector>

// La Ringo's people: the staff and the diners of the ring road's bar and grill
// (civic/la_ringo_*.glb, world::highways::RestArea::building).
//
// A light, scripted routine rather than full AI, so it costs next to nothing:
// - Two bartenders work behind the bar. Each serves the stools.
// - Two cooks work the grill and the fridge and put each order out on the pass.
// - Two waitresses carry plates from the pass to the booths, the brotherhood's long table and
//   the terrace.
// - Diners walk in from the car park, sit down and wait for their food. They eat, then walk back
//   out. There are more of them at mealtimes and fewer in the small hours.
//
// Everything is in the bar's own frame: x across (+x toward the terrace), z out of the back
// (-z is the front, the door at z -8), y above the bar's base. A yaw of 0 faces +z. The Renderer
// turns it into the world with the building's position and yaw.
namespace outland::game::life {

enum class RoadhouseRole : std::uint8_t { Bartender, Cook, Waitress, Diner };
enum class RoadhouseMotion : std::uint8_t { Stand, Walk, Sit, Work };

struct RoadhouseSeat {
    Vector3 seat{};       // the top of the seat, under the hips
    float yaw{0};         // the way a diner sitting there faces
    Vector3 plate{};      // where the plate goes, on the table, counter or picnic table
    Vector3 serve{};      // where the staff stand to set it down
    bool bar{false};      // a stool: the bartenders serve it
    bool terrace{false};  // out on the terrace (the waitresses go round by the side door)
    bool long_table{false};
};

struct RoadhouseActor {
    RoadhouseRole role{RoadhouseRole::Diner};
    RoadhouseMotion motion{RoadhouseMotion::Stand};
    Vector3 at{};          // feet, or for a diner sitting down the seat's top
    float yaw{0};
    float speed{0};        // m/s while walking
    std::uint32_t seed{0}; // which face (the Renderer's character pool)
    bool carrying{false};  // staff with a plate in hand
    bool plate{false};     // a diner with a plate in front of them
    float eaten{0};        // how much of it is gone, 0..1
    int seat{-1};          // a diner's seat, else -1
};

class Roadhouse {
public:
    // Open for the day: the staff at work and as many diners in their seats as the hour brings,
    // some still waiting for food, some halfway through it.
    void start(std::uint32_t seed, float hour);
    void update(float dt, float hour);

    [[nodiscard]] const std::vector<RoadhouseActor>& actors() const { return view_; }
    [[nodiscard]] int pass_plates() const { return static_cast<int>(ready_.size()); }   // plates waiting on the pass
    [[nodiscard]] static const std::vector<RoadhouseSeat>& seats();
    // Where a plate waiting on the pass sits (k: 0, 1, 2...).
    [[nodiscard]] static Vector3 pass_plate(int k);
    // How full the place wants to be at this hour (0..1 of the seats).
    [[nodiscard]] static float busy(float hour);
    [[nodiscard]] int served() const { return served_; }   // plates eaten and diners gone, since start()

private:
    enum class Step : std::uint8_t { Idle, Going, Waiting, Eating, Leaving, Fetch, Deliver, Back, Cooking, Gone };
    struct Person {
        RoadhouseActor body;
        Step step{Step::Idle};
        std::vector<Vector3> path;   // still to walk
        float timer{0};
        float face{0};               // the yaw to turn to at the end of the walk
        int order{-1};               // staff: the seat whose plate they carry
        std::vector<int> batch;      // a cook: the orders on the grill (up to three at once)
        Vector3 home{};              // staff: where they stand when there is nothing to do
    };
    void walk(Person& p, std::vector<Vector3> path, float face);
    bool advance(Person& p, float dt);   // along the path; true on arrival
    void arrive(float hour);
    std::vector<Vector3> way_in(const RoadhouseSeat& s) const;
    std::vector<Vector3> way_from_pass(const RoadhouseSeat& s) const;
    float random(float lo, float hi);

    std::mt19937 rng_{1};
    std::vector<Person> people_;
    std::vector<RoadhouseActor> view_;
    std::vector<int> orders_;   // seats waiting for the cooks, oldest first
    std::vector<int> ready_;    // seats whose plates are on the pass
    std::vector<bool> taken_;
    float next_arrival_{0};
    std::uint32_t faces_{0};
    int served_{0};
};

} // namespace outland::game::life
