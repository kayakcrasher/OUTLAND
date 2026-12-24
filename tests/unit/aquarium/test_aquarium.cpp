// La Granda Forfluo's rules (docs/aquarium.md): the twenty-two lost fish, each going home to a tank
// that holds its kind; netting, carrying, bringing home and the pay; the save line.
#include "outland/game/aquarium/Aquarium.hpp"
#include "outland/world/Aquarium.hpp"
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>

using namespace outland;
namespace aq = game::aquarium;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
}

int main() {
    // Every tank gets fish back; every species of the island's sea is among them.
    std::set<int> tanks;
    std::set<int> species;
    for (std::size_t i = 0; i < aq::lost_count; ++i) {
        const auto& f = aq::lost[i];
        check(f.tank >= 0 && f.tank < static_cast<int>(world::aquarium::tanks.size()), "a real tank");
        tanks.insert(f.tank);
        species.insert(static_cast<int>(f.species));
        check(aq::school(f.species) >= 1 && aq::reward(f.species) > 0, "a school and a reward");
        const auto c = aq::seen_centre(i);
        check(std::hypot(c.x - f.at.x, c.z - f.at.z) <= aq::seen_radius(i), "the fish is inside its circle on the map");
        // The deep's big ones go to the big tank; the harbour's to the harbour's.
        if (f.reach == aq::Reach::Deep) check(f.tank == 0, "the deep's fish go to Granda Oceano");
        if (f.reach == aq::Reach::Quay) check(f.tank == 1, "the harbours' fish go to Haveno");
    }
    check(tanks.size() == 4, "all four tanks");
    check(species.size() == game::fishing::species_count, "every kind of fish in Verda's sea");

    aq::Hunt hunt;
    check(hunt.serialise().empty(), "nothing to save at first");
    check(!hunt.started() && hunt.home() == 0 && hunt.carried() == 0, "a fresh hunt");
    hunt.start();
    check(hunt.serialise() == "v1 S " + std::string(aq::lost_count, '0'), "started: saved");
    // Net two, bring them home: paid for each.
    check(hunt.net(0) && hunt.net(17), "netted");
    check(!hunt.net(0), "never twice");
    check(hunt.carried() == 2 && hunt.nearest_lost(aq::lost[0].at, 3) == -1, "in the live well, not out there");
    const auto pay = hunt.deliver();
    check(pay == aq::reward(aq::lost[0].species) + aq::reward(aq::lost[17].species), "paid for each");
    check(hunt.home() == 2 && hunt.carried() == 0 && hunt.home_in(aq::lost[17].tank) == 1, "home in their tanks");
    check(hunt.deliver() == 0, "nothing carried, nothing paid");
    // The rest; the last pays the bonus, once.
    std::int64_t rest = 0;
    for (std::size_t i = 0; i < aq::lost_count; ++i) {
        hunt.net(i);
        if (i % 5 == 4) rest += hunt.deliver();
    }
    const auto last = hunt.deliver();
    rest += last;
    check(hunt.done() && last >= aq::all_home_bonus, "all home: the bonus");
    // The save round trip, and bad lines refused.
    aq::Hunt copy;
    check(copy.parse(hunt.serialise()) && copy.done() && copy.started(), "round trip");
    aq::Hunt half;
    half.net(3);
    check(copy.parse(half.serialise()) && copy.state(3) == aq::State::Carried && copy.home() == 0, "a carried fish round trip");
    check(!copy.parse("v1 S 00") && !copy.parse("v2 S " + std::string(aq::lost_count, '0')) &&
          !copy.parse("v1 X " + std::string(aq::lost_count, '0')) && !copy.parse("v1 S " + std::string(aq::lost_count, 'z')),
          "bad lines refused");
    check(copy.state(3) == aq::State::Carried, "a refused line changes nothing");
    // The tanks: keep_out moves you out to the glass.
    const auto& big = world::aquarium::tanks[0];
    const auto in = world::aquarium::to_world({0, 0, (big.z0 + big.z1) * .5F});
    check(world::aquarium::in_tank(in) == 0, "inside the big tank");
    check(world::aquarium::in_tank(world::aquarium::keep_out(in, .4F)) == -1, "kept out");
    const auto glass = world::aquarium::to_world({0, 0, big.z0 + .1F});
    const auto out = world::aquarium::to_local(world::aquarium::keep_out(glass, .4F));
    check(out.z < big.z0 - .35F, "out on the visitors' side of the glass");
    check(world::aquarium::at_desk(world::aquarium::desk()), "the desk");
    std::cout << "aquarium ok\n";
    return 0;
}
