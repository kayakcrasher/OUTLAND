#include "outland/world/fora_haveno/ForaHaveno.hpp"
#include "outland/world/TreeKinds.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <string>
#include <unordered_map>

namespace outland::world::fora_haveno {
namespace {

const std::string own = "assets/fora-haveno/city/", city = "assets/verda/city/", suda = city + "suda/", country = city + "country/",
                  verdan = city + "verdan/", nature = city + "nature/", lamp_model = "assets/street-furniture/street-lamp-port.glb";
constexpr float paving = .15F;      // the pavements' height over the land
constexpr float lamp_post = .677F;  // a lamp's post, behind its model's middle

float land(float x, float z) {
    const Vector3 p = at(x, z);
    return terrain::TerrainHeight::sample(p.x, p.z);
}

// Puts things down by the town's own plan. `turn`: 0 has a model's front (its -z) to the sea.
class Builder {
public:
    Builder(Settlement& town, Report& report) : town_(town), report_(report) {}
    // The model's design origin at (x, z), y as given.
    bool put(const std::string& path, float x, float z, float turn, float y, AssetType type = AssetType::Wall, bool solid = true) {
        const auto* mesh = physics::MeshCollisionLibrary::get(path);
        if (!mesh) {++report_.missing; return false;}
        const Vector3 lo = mesh->source_min, hi = mesh->source_max;
        const float r = (yaw + turn) * DEG2RAD, cx = (lo.x + hi.x) * .5F, cz = (lo.z + hi.z) * .5F;
        WorldAsset a;
        const auto stem = path.substr(path.rfind('/') + 1, path.size() - path.rfind('/') - 5);
        a.id = "fora_" + stem + "_" + std::to_string(++number_[stem]);   // (shops are told by their model's name)
        a.type = type;
        a.model_path = path;
        a.position = at(x, z, y + lo.y);
        a.position.x += cx * std::cos(r) + cz * std::sin(r);
        a.position.z += cz * std::cos(r) - cx * std::sin(r);
        a.size = {hi.x - lo.x, hi.y - lo.y, hi.z - lo.z};
        a.rotation_y = yaw + turn;
        a.collision = solid;
        a.vehicle.home = a.position;
        a.vehicle.home_yaw = a.rotation_y;
        town_.assets.push_back(std::move(a));
        ++report_.models;
        return true;
    }
    // What a building is used for: a marker just inside its door, (right, up, back) from its origin.
    void use(BuildingPurpose purpose, float x, float z, float turn, float y, Vector3 inside, const char* named = nullptr) {
        const float r = turn * DEG2RAD;
        GameplayMarker m;
        m.id = "fora_" + std::string(purpose == BuildingPurpose::Home ? "home_" : purpose == BuildingPurpose::Dock ? "quay_" : "place_") + std::to_string(++uses_);
        if (named) m.id = named;
        m.type = GameplayMarkerType::BuildingPurpose;
        m.purpose = purpose;
        m.position = at(x + inside.x * std::cos(r) + inside.z * std::sin(r), z - inside.x * std::sin(r) + inside.z * std::cos(r), y + inside.y);
        m.size = {1.2F, 2.2F, 1.2F};
        m.rotation_y = yaw + turn;
        town_.gameplay_markers.push_back(std::move(m));
        report_.homes += purpose == BuildingPurpose::Home;
        report_.shops += purpose == BuildingPurpose::Shop || purpose == BuildingPurpose::Pub || purpose == BuildingPurpose::Garage;
        if (purpose == BuildingPurpose::Home) town_.survivors += 3;
    }
    // A lamp whose post stands at (x, z), reaching over whatever lies `turn` from +x (90: toward the sea).
    void lamp(float x, float z, float turn, float y) {
        const float r = turn * DEG2RAD;
        report_.lamps += put(lamp_model, x + std::cos(r) * lamp_post, z - std::sin(r) * lamp_post, turn, y);
    }
    void tree(float x, float z, TreeKind kind, float height) {
        WorldAsset a;
        a.id = "fora_tree_" + std::to_string(++report_.trees);
        a.type = AssetType::Tree;
        a.position = a.vehicle.home = at(x, z, land(x, z));
        a.size = tree_size(kind, height);
        town_.assets.push_back(std::move(a));
    }
    void rock(const char* model, float x, float z, float turn, float bed) {
        report_.rocks += put(nature + model, x, z, turn, land(x, z) - bed, AssetType::Rock);
    }
    void car(const char* kind, float x, float z, float turn, float y) {
        GameplayMarker m;
        m.id = std::string("vehicle_spawn_") + kind + "_fora_" + std::to_string(++report_.cars);
        m.type = GameplayMarkerType::VehicleSpawn;
        m.position = at(x, z, y);
        m.size = {2, 1.6F, 4.4F};
        m.rotation_y = yaw + turn;
        town_.gameplay_markers.push_back(std::move(m));
    }
    void loot(const char* table, float x, float z, float y) {
        GameplayMarker m;
        m.id = std::string("loot_spawn_") + table + "_fora_" + std::to_string(++loot_);
        m.type = GameplayMarkerType::LootSpawn;
        m.position = at(x, z, y + .1F);
        town_.gameplay_markers.push_back(std::move(m));
    }
private:
    Settlement& town_;
    Report& report_;
    std::unordered_map<std::string, int> number_;
    int uses_{0}, loot_{0};
};

void streets(Settlement& town) {
    const auto lay = [&](float x0, float z0, float x1, float z1, float width) { town.roads.push_back({at(x0, z0), at(x1, z1), width, RoadType::Asphalt}); };
    const float west = cross_streets.front(), east = cross_streets.back();
    lay(west, quay_street, east, quay_street, quay_street_width);
    lay(west, middle_street, east, middle_street, street);
    lay(west, back_street, east, back_street, street);
    for (const float x : cross_streets) lay(x, quay_street, x, back_street, street);
}

void harbour(Builder& b, Report& report) {
    const float top = low + quay_top;
#ifdef OUTLAND_FORA_DOCKS
    b.put("assets/fora-haveno/fora-docks/harbour_apron.glb", 0, 0, 0, low);
#else
    b.put(own + "harbour_apron.glb", 0, 0, 0, low);
#endif
    b.put(own + "mole.glb", 0, 0, 0, low);
    // The lighthouse, its door back along the mole; its keepers stand their watch before the door.
    const float along = std::atan2(mole_elbow.y - mole_head.y, mole_head.x - mole_elbow.x) * RAD2DEG;
    b.put(own + "fora_lighthouse.glb", mole_head.x, mole_head.y, along, top + .02F, AssetType::House);
    b.use(BuildingPurpose::Dock, mole_head.x, mole_head.y, along + 90, top + .02F, {-1.7F, .1F, -5.6F}, lighthouse_post);
    // Their house, on its yard off the mole.
    const float run = std::hypot(mole_head.x - mole_elbow.x, mole_head.y - mole_elbow.y);
    const Vector2 yard{mole_elbow.x + (mole_head.x - mole_elbow.x) / run * keepers_along, mole_elbow.y + (mole_head.y - mole_elbow.y) / run * keepers_along};
    if (b.put(own + "keepers_house.glb", yard.x, yard.y, along, low, AssetType::House)) b.use(BuildingPurpose::Home, yard.x, yard.y, along, top, {-2.2F, .3F, 8.6F}, keepers_home);
    // The family's repair shed at the quay's west end, a boat on the cradle in it, and their towboat.
    if (b.put(own + "boat_shed.glb", boat_shed.x, boat_shed.y, 0, top, AssetType::House)) b.use(BuildingPurpose::Garage, boat_shed.x, boat_shed.y, 0, top, {1.6F, .1F, -2.4F}, shed_post);
    report.boats += b.put(own + "towboat.glb", towboat.x, towboat.y, 90, layout::sea_level);   // (solid: walk aboard)
    b.use(BuildingPurpose::Dock, -82, 3.6F, 0, top, {0, .1F, 0}, towboat_post);
    // The fish market on the quay, the jetty off it past the market, the fleet along the wall.
    if (b.put(suda + "fish_market.glb", 42, 13.2F, 0, top, AssetType::House)) b.use(BuildingPurpose::Shop, 42, 13.2F, 0, top, {0, .35F, -4.0F});   // (its way in is clear of the front stalls)
#ifdef OUTLAND_FORA_DOCKS
    b.put("assets/fora-haveno/fora-docks/boatejo.glb", 74, 0, 180, layout::sea_level);
#else
    b.put(city + "civic/fishers_jetty.glb", 74, -22, 180, top - 10);
#endif
    int hull = 0;
    for (const float x : {-36.0F, -14.0F, 38.0F}) {
        static constexpr const char* hulls[]{"trawler_green.glb", "trawler_blue.glb", "trawler_yellow.glb"};
        report.boats += b.put(suda + hulls[hull++], x, -2.9F, x < 0 ? 90.0F : -90.0F, layout::sea_level, AssetType::Wall, false);
    }
    report.boats += b.put(suda + "rowing_boats.glb", -25, -2.7F, 90, layout::sea_level, AssetType::Wall, false);
    report.boats += b.put(suda + "rowing_boats.glb", -87.6F, -46, 0, layout::sea_level, AssetType::Wall, false);
    b.use(BuildingPurpose::Dock, -10, 3.5F, 0, top, {0, .1F, 0});
    b.put(country + "boat_trailer.glb", -87, 9, 20, top);
    b.car("truck", 82, 17.5F, 90, top);
    b.car("hatchback", -55, 18, -90, top);
    b.loot("general", 24, 12, top);
    b.loot("medical", -92, 14, top);
    // Lamps: the street's, along the quay's back edge; the quay's own; the mole's, by its parapet.
    for (const float x : {-80.0F, -48.0F, -16.0F, 16.0F, 66.0F, 90.0F}) b.lamp(x, 23.2F, -90, top);
    for (const float x : {-76.0F, -26.0F, 24.0F, 62.0F}) b.lamp(x, 2.4F, -90, top);
    for (const float z : {-16.0F, -44.0F, -72.0F}) b.lamp(-mole_half + mole_elbow.x + 1.3F, z, 0, top);
    const float length = std::hypot(mole_head.x - mole_elbow.x, mole_head.y - mole_elbow.y);
    const Vector2 way{(mole_head.x - mole_elbow.x) / length, (mole_head.y - mole_elbow.y) / length};
    for (const float s : {18.0F, 46.0F}) b.lamp(mole_elbow.x + way.x * s + way.y * 2.7F, mole_elbow.y + way.y * s - way.x * 2.7F, along - 90, top);
    b.put(city + "beach/coin_viewer.glb", mole_head.x + 6.6F, mole_head.y - 3, -60, top + .02F);
    b.loot("camp", mole_head.x - 5, mole_head.y + 5, top);
}

void square(Builder& b) {
    b.put(own + "placo_apron.glb", 0, 0, 0, low);
    const float terrace = high + paving;
    if (b.put(city + "civic/church_baptist.glb", 0, 67.4F, 0, terrace, AssetType::House)) b.use(BuildingPurpose::Church, 0, 67.4F, 0, terrace, {0, .3F, -6.5F});
    for (const float x : {-19.0F, 19.0F}) for (const float z : {60.0F, 71.0F}) {
        b.tree(x, z, TreeKind::Street, 6.5F);
    }
    for (const float x : {-7.0F, 7.0F}) b.lamp(x, 46.0F, 90, low + paving);
}

// The terraces along the quay street: a shop under the first house of each, the pub in the second's third.
void terraces(Builder& b) {
    struct Row { const std::string& folder; const char* model; float x; bool pub; };
    const Row rows[]{{suda, "harbour_row_c.glb", -75.6F, false}, {suda, "harbour_row_b.glb", -50.4F, true},
                     {own, "harbour_row_d.glb", 50.4F, false}, {suda, "harbour_row_a.glb", 75.6F, false}};
    constexpr float z = 40.2F;   // (any nearer and the street would lose its pavement: world::pavements)
    for (const auto& row : rows) {
        if (!b.put(row.folder + row.model, row.x, z, 0, low + paving, AssetType::House)) continue;
        for (int k = 0; k < 4; ++k) {
            const auto purpose = k == 0 ? BuildingPurpose::Shop : k == 2 && row.pub ? BuildingPurpose::Pub : BuildingPurpose::Home;
            // (The westernmost shop, and the flat next door: the family's with the shed and the towboat.)
            const char* named = &row != rows ? nullptr : k == 0 ? tackle_post : k == 1 ? tackle_home : nullptr;
            b.use(purpose, row.x, z, 0, low + paving, {-12 + 6.0F * static_cast<float>(k) + 4.8F, .2F, -5.3F}, named);
        }
    }
    for (const float x : {-63.0F, 63.0F}) b.put("assets/fora-haveno/ground/front_apron.glb", x, 0, 0, low);
    // Their yards climb the slope behind: trees, sheds' worth of wood.
    for (const float side : {-1.0F, 1.0F}) {
        b.tree(side * 83, 58, TreeKind::Oak, 8);
        b.tree(side * 66, 70, TreeKind::Oak, 9);
        b.tree(side * 48, 60, TreeKind::Street, 6.5F);
        b.tree(side * 55, 74, TreeKind::Street, 7);
        b.tree(side * 41, 73, TreeKind::Oak, 7.5F);
        b.put(country + "woodpile.glb", side * 73, 51, side * 6, land(side * 73, 51) - .05F);
    }
}

void upper_town(Builder& b) {
    enum class Lot { Insula, Farmhouse, Store, Garage };
    struct House { Lot lot; const char* colour; float x; bool back; };
    constexpr House houses[]{
        {Lot::Insula, "sky", -80, false}, {Lot::Farmhouse, "cream", -63, false}, {Lot::Insula, "rose", -46, false},
        {Lot::Farmhouse, "blue", -80, true}, {Lot::Insula, "ochre", -63, true}, {Lot::Farmhouse, "grey", -46, true},
        {Lot::Store, "", -16, false}, {Lot::Garage, "", 16, false},
        {Lot::Farmhouse, "cream", -17, true}, {Lot::Insula, "white", 0, true}, {Lot::Farmhouse, "blue", 17, true},
        {Lot::Farmhouse, "grey", 46, false}, {Lot::Insula, "white", 63, false}, {Lot::Farmhouse, "blue", 80, false},
        {Lot::Insula, "sky", 46, true}, {Lot::Farmhouse, "cream", 63, true}, {Lot::Insula, "rose", 80, true},
    };
    constexpr float front = middle_street + street / 2 + pavement + .5F, rear = back_street - street / 2 - pavement - .5F;
    for (const auto& h : houses) {
        std::string model;
        float deep = 0;            // how far its front stands out from its origin
        Vector3 inside{};
        auto purpose = BuildingPurpose::Home;
        switch (h.lot) {
            case Lot::Insula: model = verdan + "insula_domo_" + h.colour + ".glb"; deep = 8.4F; inside = {0, .75F, -2.4F}; break;
            case Lot::Farmhouse: model = country + "farmhouse_" + h.colour + ".glb"; deep = 7.0F; inside = {0, .5F, -2.7F}; break;
            case Lot::Store: model = country + "general_store.glb"; deep = 9.5F; inside = {0, .4F, -5.2F}; purpose = BuildingPurpose::Shop; break;
            case Lot::Garage: model = country + "mechanic_shed.glb"; deep = 5.32F; inside = {0, .2F, -3.7F}; purpose = BuildingPurpose::Garage; break;
        }
        const float z = h.back ? rear - deep : front + deep, turn = h.back ? 180.0F : 0.0F;
        const bool empty = !h.back && h.x == lodging_house.x;   // (nobody lives there until somebody is lent it)
#ifdef OUTLAND_FORA_COTTAGE
        // Match the original filename to preserve all numbered house IDs.
        if (empty) model = own + "fora-cottage/farmhouse_cream.glb";
#endif
        if (b.put(model, h.x, z, turn, high, AssetType::House) && !empty) b.use(purpose, h.x, z, turn, high, inside);
    }
    // Gardens between the backs, and trees along the hill's foot over the back street.
    for (const float x : {-71.5F, -54.5F, -8.5F, 8.5F, 54.5F, 71.5F}) b.tree(x, 109.5F, std::abs(x) > 60 ? TreeKind::Oak : TreeKind::Street, std::abs(x) > 60 ? 8.0F : 6.5F);
    for (const float x : {-70.0F, -52.0F, 6.0F, 24.0F, 50.0F, 76.0F}) b.tree(x, 140.5F, TreeKind::Oak, 8.5F);
    b.put(country + "woodpile.glb", -63, 109, 4, high);
    b.put(country + "woodpile.glb", 84, 108.5F, 184, high);   // (clear of the house's back porch: BUG-058)
    b.put(country + "boat_trailer.glb", 24.5F, 98, 0, high);
    b.car("truck", 4, 98, 180, high);
    b.car("hatchback", -71.5F, 120, 0, high);
    b.car("hatchback", 54.6F, 100, 180, high);
    b.loot("general", 9, 108, high);
    b.loot("camp", 25, 105, high);
}

void street_lamps(Builder& b) {
    const float middle = middle_street + street / 2 + .5F, rear = back_street - street / 2 - .5F;
    // (Not in front of a car parked between the houses: it drives straight out over the pavement.)
    for (const float x : {-71.5F, -50.0F, 0.0F, 50.0F, 71.5F}) b.lamp(x, middle, 90, high + paving);
    for (const float x : {-67.5F, -8.5F, 8.5F, 71.5F}) b.lamp(x, rear, -90, high + paving);
    int side = 1;
    for (const float x : cross_streets) for (const float z : {60.0F, 109.0F}) {
        side = -side;
        const float post = x + static_cast<float>(side) * (street / 2 + .5F);
        b.lamp(post, z, side > 0 ? 180.0F : 0.0F, land(post, z) + paving);
    }
}

// Rough stone along the shore either side of the quay, where the level ground runs out.
void shore(Builder& b) {
    for (const float side : {-1.0F, 1.0F}) for (int k = 0; k < 16; ++k) {
        const float s = static_cast<float>(k), x = side * (half + 3 + std::fmod(s * 5.7F, 9.0F)), z = 3 + s * 2.6F;
        b.rock(k % 3 ? "boulder_a.glb" : "boulder_b.glb", x, z, s * 67, .5F);
    }
}

} // namespace

Report install(VerdaRegion& region) {
    Report report;
    if (!terrain::TerrainHeight::coastal_layout()) return report;
    auto& towns = region.runtime_settlements();
    if (towns.empty() || std::any_of(towns.begin(), towns.end(), [](const Settlement& s) { return s.id == id; })) return report;
    Settlement town;
    town.id = id;
    town.name = name;
    town.state = SettlementState::Peaceful;
    town.center = at(-9, 41, low);   // (on the square)
    streets(town);
    Builder b(town, report);
    harbour(b, report);
    square(b);
    terraces(b);
    upper_town(b);
    street_lamps(b);
    shore(b);
    towns.push_back(std::move(town));
    physics::WorldCollision::invalidate_index();
    return report;
}

} // namespace outland::world::fora_haveno
