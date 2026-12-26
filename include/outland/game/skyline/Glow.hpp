#pragma once
#include "outland/engine/render/ViewFrustum.hpp"
#include "outland/world/sky/DayNight.hpp"
#include <raylib.h>
#include <functional>
#include <span>
#include <string>
#include <vector>

namespace outland::world { class VerdaRegion; }

// The Verdan office tower after dark: windows with people still at work, the lobby, the lamps at the
// door, the sign over it and the stars on the crown. Found once in the model by its texture sheet
// (tools/skyline_tower.py) and kept as one small mesh, added over the darkened scene in one call. The
// bank, the central offices, the police headquarters (game::banka, police_hq), Kristala Turo
// (kristala), the truck depot (transporto), Porto Luma's cranes (luma) and the blocks of flats (flats)
// shine the same way.
namespace outland::game::skyline {

// How many of the offices are lit at this hour, 0 .. 1: most at dusk, a few all night.
float offices_lit(float hour);
struct Shine {
    std::vector<float> at, uv;           // three corners to a triangle, in the model's coordinates
    std::vector<unsigned char> colour;
    int always{0};                       // corners that shine all night: sign, stars, lamps, lobby
    int windows{0};                      // office windows after them: the last to go dark first
    int each{6};                         // corners to a window
    bool plain{false};                   // light alone, not the model's own picture
    float nearer{.0007F};                // drawn this much of the way to the eye, to win over its wall
    float (*lit)(float hour){offices_lit};   // how many of the windows are lit
};
// `corners`, `uvs` and `normals` as the model has them: four corners to a panel.
Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals);

class TowerGlow {
public:
    TowerGlow() = default;
    ~TowerGlow();
    TowerGlow(const TowerGlow&) = delete;
    TowerGlow& operator=(const TowerGlow&) = delete;
    void rebuild(const world::VerdaRegion& region);
    int towers() const { return static_cast<int>(towers_.size()); }
    using Models = std::function<Model*(const std::string&)>;
    // Inside BeginMode3D, after the night's darkening. `reach` as for the models (they stop at 320 m).
    void draw(Vector3 camera, const engine::ViewFrustum& view, const world::sky::SkyState& sky, float reach, const Models& models);
private:
    // A kind of building: its model, and its shining parts once that is loaded.
    using Find = Shine (*)(std::span<const float>, std::span<const float>, std::span<const float>);
    struct Look { std::string model; Find find; Mesh mesh{}; Material material{}; int always{0}, windows{0}, each{6}; float nearer{0}; bool plain{false}, tried{false}; float (*lit)(float){offices_lit}; };
    struct Tower { Vector3 at; float yaw; Vector3 size; int look; };
    int look(const char* model, Find find);
    std::vector<Look> looks_;
    std::vector<Tower> towers_;
};
}
