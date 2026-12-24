#pragma once
#include "outland/world/BuildingPurpose.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/TreeKinds.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <map>
#include <string>

// Puts the game's own models down for the coast's villages (world/kabo, world/insulo).
namespace outland::world::coast {

struct Report { int models{0}, homes{0}, shops{0}, lamps{0}, boats{0}, roads{0}, cleared{0}, missing{0}, trees{0}; };

inline const std::string verdan = "assets/verda/city/verdan/", suda = "assets/verda/city/suda/", country = "assets/verda/city/country/",
                         fora = "assets/fora-haveno/city/", civic = "assets/verda/city/civic/", own = "assets/coast/",
                         lamp_model = "assets/street-furniture/street-lamp-port.glb";

class Builder {
public:
    Builder(Settlement& town, Report& report, std::string prefix) : town_(town), report_(report), prefix_(std::move(prefix)) {}
    // (x, z): where the model's footprint is centred; `yaw` 0 has its front (its -z) to the north, 180
    // to the south; y: where its own y = 0 goes (a quay's deck, a hull's waterline) - the world places a
    // model by its lowest point.
    bool put(const std::string& path, float x, float z, float yaw, float y, AssetType type = AssetType::Wall, bool solid = true) {
        const auto* mesh = physics::MeshCollisionLibrary::get(path);
        if (!mesh) {++report_.missing; return false;}
        const Vector3 lo = mesh->source_min, hi = mesh->source_max;
        const float r = yaw * DEG2RAD, cx = (lo.x + hi.x) * .5F, cz = (lo.z + hi.z) * .5F;
        WorldAsset a;
        const auto stem = path.substr(path.rfind('/') + 1, path.size() - path.rfind('/') - 5);
        a.id = prefix_ + stem + "_" + std::to_string(++number_[stem]);   // (shops are told by their model's name)
        a.type = type;
        a.model_path = path;
        a.position = {x - (cx * std::cos(r) + cz * std::sin(r)), y + lo.y, z - (cz * std::cos(r) - cx * std::sin(r))};
        a.size = {hi.x - lo.x, hi.y - lo.y, hi.z - lo.z};
        a.rotation_y = yaw;
        a.collision = solid;
        a.vehicle.home = a.position;
        a.vehicle.home_yaw = a.rotation_y;
        town_.assets.push_back(std::move(a));
        ++report_.models;
        return true;
    }
    // What a building is used for: a marker `inside` (right, up, back from its front) its footprint's middle.
    void use(BuildingPurpose purpose, float x, float z, float yaw, float y, Vector3 inside) {
        const float r = yaw * DEG2RAD;
        GameplayMarker m;
        m.id = prefix_ + (purpose == BuildingPurpose::Home ? "home_" : "place_") + std::to_string(++uses_);
        m.type = GameplayMarkerType::BuildingPurpose;
        m.purpose = purpose;
        m.position = {x + inside.x * std::cos(r) + inside.z * std::sin(r), y + inside.y, z - inside.x * std::sin(r) + inside.z * std::cos(r)};
        m.size = {1.2F, 2.2F, 1.2F};
        m.rotation_y = yaw;
        town_.gameplay_markers.push_back(std::move(m));
        report_.homes += purpose == BuildingPurpose::Home;
        report_.shops += purpose == BuildingPurpose::Shop || purpose == BuildingPurpose::Pub;
        if (purpose == BuildingPurpose::Home) town_.survivors += 3;
    }
    void lamp(float x, float z, float yaw, float y) { report_.lamps += put(lamp_model, x, z, yaw, y); }
    // A tree of the island's own kinds, on the ground where it stands.
    void tree(float x, float z, TreeKind kind, float height) {
        WorldAsset a;
        a.id = prefix_ + "tree_" + std::to_string(++report_.trees);
        a.type = AssetType::Tree;
        a.position = a.vehicle.home = {x, terrain::TerrainHeight::sample(x, z), z};
        a.size = tree_size(kind, height);
        town_.assets.push_back(std::move(a));
    }
private:
    Settlement& town_;
    Report& report_;
    std::string prefix_;
    std::map<std::string, int> number_;
    int uses_{0};
};

}
