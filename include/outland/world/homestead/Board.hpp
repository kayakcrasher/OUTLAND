#pragma once
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>

namespace outland::world::homestead {
// The second Borda vojo welcome board crosses the kitchen at Supra Sovaĝejo.
// Match the shipped pair precisely, including transforms. Respect Creator edits.
inline bool clear_kitchen(VerdaRegion& region) {
    WorldAsset* board=nullptr;
    bool home=false;
    for (auto& town:region.runtime_settlements()) for (auto& a:town.assets) {
        if (a.id=="creator_residential_trailer_06_kit7" &&
            a.model_path=="assets/verda/residential/trailers/trailer_06.glb" &&
            std::hypot(a.position.x+1838.64746F,a.position.z+594.440735F)<.03F &&
            std::abs(a.position.y-31.059F)<.03F && std::abs(a.rotation_y+17.014F)<.03F) home=true;
        if (a.id=="creator_city_country_borda_vojo_sign_kit2" &&
            a.model_path=="assets/verda/city/country/borda_vojo_sign.glb" &&
            std::hypot(a.position.x+1838.46008F,a.position.z+596.8512F)<.03F &&
            std::abs(a.position.y-31.058F)<.03F && std::abs(a.rotation_y+17.132F)<.03F) board=&a;
    }
    if (!home || !board) return false;
    // Right shoulder 24 metres down the track. The road runs almost north here.
    constexpr float x=-1837.96F, z=-606.333F;
    for (const auto& town:region.settlements()) for (const auto& a:town.assets)
        if (std::hypot(a.position.x-x,a.position.z-z)<1.6F+.5F*std::hypot(a.size.x,a.size.z)) return false;
    float ground=terrain::TerrainHeight::sample(x,z);
    for (float dx:{-1.3F,1.3F}) {
        float y=terrain::TerrainHeight::sample(x+dx,z);
        if (std::abs(y-ground)>.12F) return false;
        ground=std::min(ground,y);
    }
    board->position={x,ground,z};
    board->rotation_y=0;
    physics::WorldCollision::invalidate_index();
    return true;
}
}
