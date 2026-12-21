#include "outland/world/repairs/Pier.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cmath>
#include <limits>

namespace outland::world::repairs {
Pier install(VerdaRegion& region) {
    if (!region.coastal_layout()) return {};
    constexpr auto replacement="assets/repairs/strando_pier.glb";
    for (auto& town:region.runtime_settlements()) for (auto& a:town.assets) {
        if ((a.model_path=="assets/verda/city/beach/strando_pier.glb" || a.model_path==replacement)
            && std::abs(a.position.x)<.05F && std::abs(a.position.z+2626.08F)<.1F &&
            std::abs(std::abs(a.rotation_y)-180)<.01F) {
            a.model_path=replacement;
            physics::WorldCollision::invalidate_index();
            return {a.position,true};
        }
    }
    return {};
}

void Pier::add_shop(std::vector<game::life::Place>& places) const {
    if (!present) return;
    game::life::Place booth;
    booth.id=booth.building_id="strando_tackle";
    booth.kind=game::life::PlaceKind::Shop;
    booth.indoor=false;
    booth.door=booth.interior={center.x+6.6F,center.y+11,center.z-90.4F};
    places.push_back(booth);
}

float Pier::surface(Vector3 p,float from) const {
    // Ground-centred GLB. Pile bottoms sit 11 m below the boards. The end
    // fascia extends .12 m past the last plank, shifting the centre by .06.
    const float deck=center.y+11;
    const float along=center.z+100.06F-p.z;
    if (present && from>=deck-1 && along>=0 && along<=200 &&
        std::abs(p.x-center.x)<=(along<186 ? 3.F : 10.F)) return deck;
    return std::numeric_limits<float>::quiet_NaN();
}
}
