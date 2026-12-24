#include "outland/game/fora_haveno/Families.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#include <algorithm>

namespace outland::game::fora_haveno {
namespace town = world::fora_haveno;
using life::Activity;
using life::Occupation;

bool trade(const std::string& building) { return building == town::tackle_post || building == town::tackle_home; }
bool keepers(const std::string& building) { return building == town::keepers_home; }
int household(const std::string& building) { return trade(building) ? 3 : keepers(building) ? 4 : 0; }
bool post(const std::string& building) {
    return building == town::tackle_post || building == town::shed_post || building == town::towboat_post || building == town::lighthouse_post;
}

std::vector<int> settle(life::Island& island) {
    const auto find = [&](const char* id) {
        const auto at = std::find_if(island.places.begin(), island.places.end(), [&](const life::Place& p) { return p.building_id == id; });
        return at == island.places.end() ? -1 : static_cast<int>(at - island.places.begin());
    };
    struct Job { int place; Occupation work; };
    const int shop = find(town::tackle_post), shed = find(town::shed_post), berth = find(town::towboat_post), light = find(town::lighthouse_post);
    // Over the shop, its two keepers and one from the shed; next door, the other and the towboat's two.
    const Job family[]{{shop, Occupation::Shopkeeper}, {shop, Occupation::Shopkeeper}, {shed, Occupation::BoatMechanic},
                       {berth, Occupation::TowboatHand}, {berth, Occupation::TowboatHand}, {shed, Occupation::BoatMechanic}};
    std::vector<int> settled;
    int hand = 0, next_door = 3, watch = 0;
    for (auto& r : island.residents) {
        if (r.home < 0) continue;
        const auto& home = island.places[static_cast<std::size_t>(r.home)].building_id;
        Job job{-1, Occupation::Unemployed};
        if (home == town::tackle_post && hand < 3) job = family[hand++];
        else if (home == town::tackle_home && next_door < 6) job = family[next_door++];
        else if (keepers(home)) {
            // (Three keep the watches; the eldest has done with the stairs.)
            if (watch == 3) {r.occupation = Occupation::Retired; settled.push_back(r.id); ++watch; continue;}
            if (watch < 3) {r.shift = watch++; job = {light, Occupation::LighthouseKeeper};}
        }
        if (job.place < 0) continue;
        r.occupation = job.work;
        r.work = job.place;
        settled.push_back(r.id);
    }
    return settled;
}

std::vector<life::Block> watch(const life::Resident& keeper, life::Weekday day) {
    using A = Activity;
    const bool church = day == life::Weekday::Sunday && keeper.churchgoer;
    std::vector<life::Block> plan;
    if (keeper.shift == 0) plan = {{0, A::Sleep}, {450, A::Home}, {570, church ? A::Worship : A::Stroll}, {690, A::Home}, {960, A::Work}};
    else if (keeper.shift == 1) plan = {{0, A::Work}, {420, A::Home}, {480, A::Sleep}, {840, A::Home}, {930, A::Visit}, {1050, A::Home}, {1200, A::Sleep}, {1410, A::Home}};
    else plan = {{0, A::Sleep}, {390, A::Home}, {480, church ? A::Worship : A::Work}, {720, A::Home}, {780, A::Work}, {960, A::Shopping}, {1050, A::Home}, {1320, A::Sleep}};
    return plan;
}

std::string trade_name(const life::Island& island) {
    for (const auto& r : island.residents)
        if (r.home >= 0 && trade(island.places[static_cast<std::size_t>(r.home)].building_id)) return r.family_name;
    return {};
}

economy::Listing lodging() {
    economy::Listing home;
    home.building = town::lodging;
    home.id = std::string("home_") + town::lodging;
    home.name = "the house up the hill, Fora Haveno";
    home.centre = town::at(town::lodging_house.x, town::lodging_house.y, town::high);
    home.yaw = town::yaw;
    home.size = town::lodging_size;
    home.house = true;
    home.board = home.centre;
    home.parking = town::at(town::lodging_pickup.x, town::lodging_pickup.y, town::high);
    return home;
}

} // namespace outland::game::fora_haveno
