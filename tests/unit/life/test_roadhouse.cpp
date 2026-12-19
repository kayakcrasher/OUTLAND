#include "outland/game/life/Roadhouse.hpp"
#include <cmath>
#include <iostream>
#include <set>
#include <string>
using namespace outland::game::life;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failures; std::cerr << "FAIL: " << what << '\n'; }
}
int count(const Roadhouse& r, RoadhouseRole role) {
    int n = 0;
    for (const auto& a : r.actors()) n += a.role == role;
    return n;
}
// Inside the bar, on its forecourt or on its terrace (the model: the bar x -13..13, z -8..8; the
// forecourt z -16..-8 and round the west end; the terrace x 13..21).
bool on_the_premises(Vector3 p) { return p.x > -13.9F && p.x < 21 && p.z > -16.1F && p.z < 8 && p.y > .1F && p.y < 1.5F; }
} // namespace

int main() {
    const auto& seats = Roadhouse::seats();
    check(seats.size() == 35, "35 seats: 9 stools, 6 in the booths, 8 at the long table, 12 on the terrace (" + std::to_string(seats.size()) + ")");
    check(Roadhouse::busy(12.5F) > Roadhouse::busy(15) && Roadhouse::busy(3) < Roadhouse::busy(15) && Roadhouse::busy(19) > .8F,
          "busiest at mealtimes, quiet in the small hours");

    // Lunchtime: the staff at work and the place already half full.
    Roadhouse lunch;
    lunch.start(7, 12.0F);
    check(count(lunch, RoadhouseRole::Bartender) == 2 && count(lunch, RoadhouseRole::Cook) == 2 && count(lunch, RoadhouseRole::Waitress) == 2,
          "two bartenders, two cooks, two waitresses");
    check(count(lunch, RoadhouseRole::Diner) >= 15, "diners in at lunchtime: " + std::to_string(count(lunch, RoadhouseRole::Diner)));

    // An hour of it, a tenth of a second at a time.
    int most = 0, walking_in = 0, waiting = 0, plates_carried = 0;
    bool bar_served = false, terrace_served = false, booth_served = false, long_served = false;
    std::set<int> plates_before;
    for (const auto& a : lunch.actors()) if (a.role == RoadhouseRole::Diner && a.plate) plates_before.insert(a.seat);
    bool off_premises = false, shared = false, sitting_off_seat = false, staff_wandered = false;
    for (int step = 0; step < 36000; ++step) {
        lunch.update(.1F, 12.0F + static_cast<float>(step) / 36000.0F);
        std::set<int> taken;
        int seated = 0;
        for (const auto& a : lunch.actors()) {
            if (!on_the_premises(a.at)) off_premises = true;
            if (a.role == RoadhouseRole::Diner) {
                if (!taken.insert(a.seat).second) shared = true;
                if (a.motion == RoadhouseMotion::Sit) {
                    ++seated;
                    const auto& s = seats[static_cast<std::size_t>(a.seat)];
                    if (std::hypot(a.at.x - s.seat.x, a.at.z - s.seat.z) > .01F || std::abs(a.at.y - s.seat.y) > .01F) sitting_off_seat = true;
                    if (!a.plate) ++waiting;
                    if (a.plate && !plates_before.count(a.seat)) {
                        bar_served |= s.bar; terrace_served |= s.terrace; long_served |= s.long_table;
                        booth_served |= !s.bar && !s.terrace && !s.long_table;
                    }
                }
                if (a.motion == RoadhouseMotion::Walk && a.at.z < -12) ++walking_in;
            } else {
                plates_carried += a.carrying;
                // Staff keep to their places: the bartenders behind the bar, the cooks in the kitchen.
                if (a.role == RoadhouseRole::Bartender && (a.at.z < 4.0F || a.at.x > 1.2F)) staff_wandered = true;
                if (a.role == RoadhouseRole::Cook && (a.at.z < 3.5F || a.at.x < 1.0F)) staff_wandered = true;
            }
        }
        most = std::max(most, seated);
        if (step == 18000) plates_before.clear();
    }
    check(!off_premises, "everyone stays on the premises");
    check(!shared, "one diner a seat");
    check(!sitting_off_seat, "a sitting diner is on their seat");
    check(!staff_wandered, "bartenders behind the bar, cooks in the kitchen");
    check(walking_in > 0, "diners walk in from the car park");
    check(waiting > 0 && plates_carried > 0, "diners wait while the plates are carried to them");
    check(bar_served && booth_served && long_served && terrace_served, "food reaches the stools, the booths, the long table and the terrace");
    check(most >= 18, "the lunchtime crowd: " + std::to_string(most) + " sitting at once");
    check(lunch.served() >= 20, "diners eat up and go: " + std::to_string(lunch.served()) + " in the hour");

    // The small hours: a handful.
    Roadhouse night;
    night.start(11, 3.0F);
    for (int step = 0; step < 6000; ++step) night.update(.1F, 3.0F);
    check(count(night, RoadhouseRole::Diner) <= 8, "a quiet night: " + std::to_string(count(night, RoadhouseRole::Diner)) + " diners");
    check(count(night, RoadhouseRole::Bartender) == 2, "but the bar is open");

    if (failures) { std::cerr << failures << " failure(s)\n"; return 1; }
    std::cout << "[PASS] La Ringo's staff and diners\n";
    return 0;
}
