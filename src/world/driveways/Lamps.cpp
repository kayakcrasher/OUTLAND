#include "outland/world/driveways/Lamps.hpp"
#include "outland/world/driveways/Driveways.hpp"
#include "outland/world/Supermarkets.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"

namespace outland::world::driveways {

int install(VerdaRegion& region) {
    if (!region.coastal_layout()) return 0;
    struct Move { Vector3 from, to; bool grounded{false}; };   // (grounded: off its pavement, onto the land)
    std::vector<Move> moves;
    // Between the depot's rigs, not in front of one.
    for (const float x : {-540.0F, -580.0F}) moves.push_back({{x, 0, -92.4F}, {x - 7, 0, -92.4F}});
    // Clear of each yard's widened mouth, on the side it stood.
    for (const auto& yard : layout::freight_yards) {
        const auto cut = yard_cut(yard);
        for (const float side : {-1.0F, 1.0F}) moves.push_back({cut.at(9.4F, side * 9.3F), cut.at(9.4F, side * 13), true});
    }
    // Off the loading driveways (x 15-23.6 in a store's frame).
    for (const auto& store : supermarkets::find(region)) moves.push_back({store.at(20, 0, -17.7F), store.at(26, 0, -17.7F), true});
    // Along the pavement from the front of Roka's workshop.
    moves.push_back({{-1686, 0, 322.75F}, {-1678, 0, 322.75F}});
    // The tree in a bay of La Ringo Oriento's truck park, out past the park's end.
    for (const auto& rest : highways::rest_areas()) {
        const float a = rest.truck_park_yaw * DEG2RAD;
        const auto at = [&](float x, float z) {
            return Vector3{rest.truck_park.x + x * std::cos(a) + z * std::sin(a), 0, rest.truck_park.z - x * std::sin(a) + z * std::cos(a)};
        };
        moves.push_back({at(-38.6F, 7.7F), at(-49, 7.7F), true});
    }
    int moved = 0;
    for (auto& town : region.runtime_settlements())
        for (auto& asset : town.assets) {
            if (asset.type != AssetType::Tree && asset.model_path.find("/street_light") == std::string::npos) continue;
            for (const auto& move : moves) {
                if (std::hypot(asset.position.x - move.from.x, asset.position.z - move.from.z) > .5F) continue;
                asset.position.x = move.to.x;
                asset.position.z = move.to.z;
                if (move.grounded) asset.position.y = terrain::TerrainHeight::sample(move.to.x, move.to.z);
                asset.vehicle.home = asset.position;
                ++moved;
                break;
            }
        }
    return moved;
}

}
