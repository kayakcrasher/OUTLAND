// Ŝtata Malliberejo's day: the schedule by the island clock, and the inmates and guards walking it
// (into their cells at night, the mess hall at meals, the yard by day), through the doors only.
#include "outland/game/law/PrisonYard.hpp"
#include "outland/world/StatePrison.hpp"
#include "outland/game/career/Career.hpp"
#include "outland/game/law/Contraband.hpp"
#include <raymath.h>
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
    yard.fight_in(1e9F);   // a quiet day (fights are below)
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

    // Kept light: in the middle of yard time the background inmates hold their spots (only the
    // dealer and the snitch walk about).
    {
        game::law::PrisonYard y;
        y.start({0, 0, 0}, 0, 7, {}, 9.9F);
        for (int k = 0; k < 4; ++k) y.admit(k % 2 == 0, {});
        y.fight_in(1e9F);
        for (int t = 0; t < 3000; ++t) y.update(.1F, 10);   // five minutes: everyone has got there
        std::vector<Vector3> was;
        for (const auto& p : y.people()) was.push_back(p.local);
        int walking = 0, moved = 0, background = 0;
        for (int t = 0; t < 3000; ++t) {
            y.update(.1F, 10.5F);
            for (const auto& p : y.people()) if (!p.guard && p.walking && p.bot != y.dealer() && p.bot != y.snitch()) ++walking;
        }
        for (std::size_t i = 0; i < was.size(); ++i) {
            const auto& p = y.people()[i];
            if (p.guard || p.bot == y.dealer() || p.bot == y.snitch()) continue;
            ++background;
            if (std::hypot(p.local.x - was[i].x, p.local.z - was[i].z) > .1F) ++moved;
        }
        check(background >= 8 && moved == 0, "background inmates stay at their spots through a phase");
        check(walking == 0, "...and don't wander");
    }

    // A yard fight: two go at it, a guard breaks it up (or one goes down),
    // and someone ends up in the SHU or on the ground. Nobody walks through a wall.
    {
        game::law::PrisonYard y;
        y.start({0, 0, 0}, 0, 5, {}, 10);
        for (int t = 0; t < 100; ++t) y.update(.1F, 10);   // settled
        y.fight_in(0);
        y.update(.1F, 10);
        check(y.fight_on(), "a fight breaks out in the yard");
        int watchers = 0;
        for (const auto& p : y.people()) if (p.watching >= 0) ++watchers;
        check(watchers == 0, "no crowd: the rest of the yard carries on");
        bool guard_coming = false;
        for (const auto& p : y.people()) if (p.guard && p.responding != game::law::PrisonYard::no_foe) guard_coming = true;
        check(guard_coming, "a guard comes running");
        y.fight_in(1e9F);
        bool punched = false, shu = false, walls = true;
        for (int t = 0; t < 1200; ++t) {
            std::vector<Vector3> before;
            for (const auto& p : y.people()) before.push_back(p.local);
            y.update(.1F, 10);
            for (std::size_t i = 0; i < before.size(); ++i) {
                const auto& p = y.people()[i];
                if (p.move == game::law::PrisonMove::Punch) punched = true;
                if (p.shu > 0) shu = true;
                if (p.shu <= 0 && p.down <= 0 && !through_a_door(before[i], p.local) && Vector3Distance(before[i], p.local) < 2) walls = false;
            }
        }
        check(punched, "punches thrown");
        check(shu, "the guard takes someone to the SHU");
        check(!y.fight_on(), "it's over");
        check(walls, "nobody fights or runs through a wall");
        bool lifting = false;
        for (int t = 0; t < 3000 && !lifting; ++t) {
            y.update(.1F, 10);
            for (const auto& p : y.people()) if (p.move == game::law::PrisonMove::Press || p.move == game::law::PrisonMove::PullUp) lifting = true;
        }
        check(lifting, "someone works out at the weights");
    }

    // The player picks a fight: he fights back, and a guard comes for the player.
    {
        game::law::PrisonYard y;
        y.start({0, 0, 0}, 0, 21, {}, 10);
        y.fight_in(1e9F);
        for (int t = 0; t < 100; ++t) y.update(.1F, 10);
        const game::law::PrisonPerson* mark = nullptr;
        for (const auto& p : y.people()) if (!p.guard && p.local.z < block_z0 && p.local.x < mess_x0) { mark = &p; break; }
        check(mark != nullptr, "someone in the yard");
        if (mark) {
            const int bot = mark->bot;
            const Vector3 me{mark->local.x - 1.0F, 0, mark->local.z};
            y.set_player(me, true);
            check(y.player_punch(me, 0, 10).bot < 0, "a punch at nobody");          // facing +z, he's to the east
            const auto hit = y.player_punch(me, 90, 10);
            check(hit.bot == bot && !hit.knocked_out, "the punch lands");
            check(y.player_fighting(), "he fights back");
            float hurt = 0;
            bool caught = false;
            for (int t = 0; t < 600 && !caught; ++t) {
                y.update(.1F, 10);
                hurt += y.take_player_damage();
                caught = y.take_player_caught();
            }
            check(hurt > 0, "his punches land on the player");
            check(caught, "a guard breaks it up and takes the player");
            check(!y.player_fighting(), "and it's over");
            // A knockout: enough punches put him down.
            y.fight_in(1e9F);
            const game::law::PrisonPerson* next = nullptr;
            for (const auto& p : y.people()) if (!p.guard && p.down <= 0 && p.shu <= 0 && p.local.z < block_z0 && p.local.x < mess_x0) { next = &p; break; }
            if (next) {
                const Vector3 at{next->local.x - 1.0F, 0, next->local.z};
                y.set_player(at, true);
                bool out = false;
                for (int k = 0; k < 10 && !out; ++k) out = y.player_punch(at, 90, 30).knocked_out;
                check(out, "four hard punches put him down");
                check(game::law::PrisonYard::downed(*y.find(next->bot)), "down");
            }
        }
    }

    // Strength at the weights: five sets a day, slower near the top, saved with the career.
    {
        game::career::Career c;
        float total = 0;
        for (int k = 0; k < 5; ++k) total += c.work_out(3);
        check(total > 5 && c.state().strength > 5, "five sets build strength");
        check(c.work_out(3) == 0, "done for the day");
        check(c.work_out(4) > 0, "tomorrow, again");
        c.yard_win();
        game::career::Career back;
        check(back.parse(c.serialise()) && std::fabs(back.state().strength - c.state().strength) < .01F && back.state().yard_wins == 1 &&
              back.state().workout_sets == 1, "saved");
        check(back.state().cigarettes == 3, "his cigarettes are yours, and saved");
        game::career::Career strong;
        for (int d = 0; d < 400; ++d) for (int k = 0; k < 5; ++k) strong.work_out(d);
        check(strong.state().strength <= game::career::Career::strength_max, "capped");
    }

    // Contraband: the dealer's deals, the shelf, shakedowns, and out the gate.
    {
        using namespace game::law;
        Contraband c;
        int cigs = 4;
        std::int64_t kr = 300;
        check(!c.buy(deals[2], cigs, kr) && cigs == 4 && c.shank == 0, "a shank costs six cigarettes");
        check(c.buy(deals[0], cigs, kr) && cigs == 9 && kr == 50, "cigarettes for kroner");
        check(!c.buy(deals[0], cigs, kr) && kr == 50, "the books are empty");
        check(c.buy(deals[2], cigs, kr) && cigs == 3 && c.shank == 1 && c.carrying(), "a shank");
        check(c.buy(deals[1], cigs, kr) && cigs == 0, "painkillers");
        check(c.shakedown(false) == Contraband::Found::OnYou && !c.carrying(), "found on you, taken");
        c.shank = 1;
        c.stash();
        check(!c.carrying() && c.stashed(), "on the shelf");
        check(c.shakedown(false) == Contraband::Found::Nothing && c.stashed(), "a search of you alone misses the shelf");
        check(c.shakedown(true) == Contraband::Found::InCell && !c.stashed(), "a cell toss finds it");
        c.file = 1;
        c.stash();
        c.take();
        check(c.file == 1 && !c.stashed(), "off the shelf again");
        c.released();
        check(!c.carrying() && !c.stashed(), "nothing leaves with you");

        PrisonYard y;
        y.start({0, 0, 0}, 0, 4, {}, 10);
        y.fight_in(1e9F);
        check(y.dealer() >= 0 && y.find(y.dealer())->gang && y.dealer() != y.mark_snitch(), "a gang man deals, and he isn't the snitch");
        const int dealer = y.dealer();
        check(y.remove(dealer) && y.dealer() >= 0 && y.dealer() != dealer, "a new dealer when he's gone");
        for (int t = 0; t < 50; ++t) y.update(.1F, 10);
        y.set_player({0, 0, -10}, true);
        check(y.shakedown_player() && y.shakedown_coming(), "a guard comes over to search you");
        bool searched = false;
        for (int t = 0; t < 900 && !searched; ++t) { y.update(.1F, 10); searched = y.take_player_searched(); }
        check(searched && !y.shakedown_coming(), "hands on the wall");
        check(!y.take_player_caught(), "a search isn't a fight");
    }

    // Escapes: the drain's corner and the truck's hours; who's watching; the career afterwards.
    {
        using namespace game::law;
        check(escape::truck_in(9) && escape::truck_in(16.5F) && !escape::truck_in(7.5F) && !escape::truck_in(22), "the truck calls in the day");
        check(!world::prison::inside({culvert_exit.x, 0, culvert_exit.y}) && culvert_exit.y > fence_half, "the culvert comes out past the fence");
        check(truck_drop.y < -fence_half, "the truck drops you past the gate");
        PrisonYard y;
        y.start({0, 0, 0}, 0, 2, {}, 10);
        bool seen_once = false, clear_once = false;
        for (int t = 0; t < 3000; ++t) {
            y.update(.1F, 10);
            if (y.guard_near({drain.x, 0, drain.y}, escape::watch_radius)) seen_once = true; else clear_once = true;
        }
        check(seen_once && clear_once, "in yard time the guard's beat passes the drain, now and then");
        game::career::Career c;
        c.jailed();
        c.escaped();
        check(!c.in_prison() && c.state().record && c.state().notoriety > 0, "out, and on file");
    }

    if (failures) return 1;
    std::cout << "prison day ok\n";
    return 0;
}
