// Ŝtata Malliberejo's day: the schedule by the island clock, and the inmates and guards walking it
// (into their cells at night, the mess hall at meals, the yard by day), through the doors only.
#include "outland/game/law/PrisonYard.hpp"
#include "outland/world/StatePrison.hpp"
#include <cmath>
#include <iostream>
#include <string>

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failures; std::cerr << "FAIL: " << what << "\n"; }
}
using namespace outland;
using namespace outland::world::prison;
using game::law::PrisonPhase;

bool in_cell(Vector3 l, int k) {
    const float x0 = cell_x0 + static_cast<float>(k) * cell_w;
    return l.z > cell_front && l.z < cell_back && l.x > x0 && l.x < x0 + cell_w;
}
bool in_mess(Vector3 l) { return l.x > mess_x0 && l.x < mess_x1 && l.z > mess_z0 && l.z < mess_z1; }
bool in_yard(Vector3 l) { return l.x > yard_x0 - 1 && l.x < yard_x1 + 1 && l.z > yard_z0 - 1 && l.z < yard_z1 + 1; }

// Walls a step may only cross at a door: the cell block's front, the mess hall's west wall, the
// cell fronts (at each cell's doorway) and the walls between cells.
bool through_a_door(Vector3 a, Vector3 b) {
    const auto crosses = [](float p, float q, float at) { return (p - at) * (q - at) < 0; };
    if (crosses(a.z, b.z, block_z0)) {
        const float t = (block_z0 - a.z) / (b.z - a.z), x = a.x + (b.x - a.x) * t;
        if (std::fabs(x) > yard_door_half) return false;
    }
    if (crosses(a.x, b.x, mess_x0)) {
        const float t = (mess_x0 - a.x) / (b.x - a.x), z = a.z + (b.z - a.z) * t;
        if (z > mess_z0 && z < mess_z1 && std::fabs(z - mess_door.y) > 1.3F) return false;
    }
    if (crosses(a.z, b.z, cell_front)) {
        const float t = (cell_front - a.z) / (b.z - a.z), x = a.x + (b.x - a.x) * t;
        if (x > cell_x0 && x < shu_x0) {
            const float in = std::fmod(x - cell_x0, cell_w);
            if (in < .25F || in > 1.35F) return false;
        }
    }
    if (a.z > cell_front && b.z > cell_front && std::floor((a.x - cell_x0) / cell_w) != std::floor((b.x - cell_x0) / cell_w))
        return false;
    return true;
}
} // namespace

int main() {
    using game::law::phase_at;
    check(phase_at(3) == PrisonPhase::LightsOut && phase_at(23) == PrisonPhase::LightsOut, "lights out at night");
    check(phase_at(6.7F) == PrisonPhase::Count && phase_at(21.7F) == PrisonPhase::Count, "the counts");
    check(phase_at(7.5F) == PrisonPhase::Breakfast && phase_at(12.5F) == PrisonPhase::Lunch && phase_at(17.5F) == PrisonPhase::Dinner, "meals");
    check(phase_at(10) == PrisonPhase::Yard && phase_at(15) == PrisonPhase::Yard, "yard time");
    check(phase_at(19) == PrisonPhase::FreeTime, "free time");
    check(phase_at(24 + 10) == PrisonPhase::Yard && phase_at(NAN) == phase_at(12), "the clock wraps; nonsense is midday");

    game::law::PrisonYard yard;
    yard.start({0, 0, 0}, 0, 11, {}, 10);
    for (int k = 0; k < 5; ++k) yard.admit(k % 2 == 0, {});
    check(yard.inmates() == 14, "fourteen inmates");
    for (const auto& p : yard.people())
        if (!p.guard) check(p.cell != player_cell && p.cell >= 0 && p.cell < cells, "a cell of his own, not the player's");

    // Run a day from 10:00, a minute of island time a second; record where everyone is.
    bool doors = true;
    bool night_ok = true, meal_ok = true, yard_ok = true, count_ok = true, rover_mess = false, rover_cells = false;
    const float dt = .1F;
    for (float hour = 10; hour < 10 + 24; hour += dt / 60) {
        std::vector<Vector3> before;
        for (const auto& p : yard.people()) before.push_back(p.local);
        yard.update(dt, hour);
        for (std::size_t i = 0; i < before.size(); ++i) {
            const auto& p = yard.people()[i];
            if (!through_a_door(before[i], p.local)) {
                if (doors) std::cerr << "through a wall: " << (p.guard ? "guard" : "inmate") << " " << before[i].x << "," << before[i].z
                                     << " -> " << p.local.x << "," << p.local.z << " at " << hour << "\n";
                doors = false;
            }
        }
        // Each phase's people, settled (40 island minutes in).
        const float h = std::fmod(hour, 24.0F);
        const auto settled = [&](float from, float to) { return h > from && h < to; };
        for (const auto& p : yard.people()) {
            if (p.guard) {
                if (p.rover && settled(17.6F, 17.95F) && in_mess(p.local)) rover_mess = true;
                if (p.rover && settled(2, 5) && p.local.z > block_z0) rover_cells = true;
                continue;
            }
            if (settled(1, 6) && !in_cell(p.local, p.cell)) night_ok = false;
            if (settled(6.9F, 6.99F) && !(p.local.z > block_z0 && p.local.z < cell_front && std::fabs(p.local.x - (cell_x0 + p.cell * cell_w + 1.2F)) < 1)) count_ok = false;
            if (settled(12.7F, 12.95F) && !in_mess(p.local)) meal_ok = false;
            if (settled(14, 16.5F) && !in_yard(p.local)) yard_ok = false;
        }
    }
    check(doors, "nobody walks through a wall");
    check(night_ok, "everyone in his own cell at night");
    check(count_ok, "everyone at his cell door for the count");
    check(meal_ok, "everyone in the mess hall at lunch");
    check(yard_ok, "everyone in the yard in the afternoon");
    check(rover_mess && rover_cells, "the rover follows them: the mess hall at meals, the cells at night");
    check(game::law::phase_name(PrisonPhase::Yard) == std::string("Yard time"), "names");

    if (failures) return 1;
    std::cout << "prison day ok\n";
    return 0;
}
