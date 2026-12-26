#include "outland/game/fora_haveno/Families.hpp"
#include "outland/game/interiors/Furnishing.hpp"
#include "outland/world/fora_haveno/ForaHaveno.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cassert>
#include <cmath>

using namespace outland;
namespace town = world::fora_haveno;
using world::physics::WorldCollision;

static Vector3 at(float x, float z) {
    return town::at(town::lodging_house.x+x,town::lodging_house.y+z,town::high);
}

static Vector3 walk(const world::VerdaRegion& region, Vector3 p, Vector3 end) {
    const int n=static_cast<int>(std::ceil(std::hypot(end.x-p.x,end.z-p.z)/.06F));
    const float dx=(end.x-p.x)/n, dz=(end.z-p.z)/n;
    for (int i=0;i<n;++i) {
        const auto next=WorldCollision::resolve_body_movement(p,{p.x+dx,p.y,p.z+dz},p.y,region,.45F);
        const float floor=WorldCollision::ground_height(next,p.y,region);
        assert(std::abs(floor-p.y)<.25F);
        p={next.x,floor,next.z};
    }
    assert(std::hypot(p.x-end.x,p.z-end.z)<.06F);
    return p;
}

int main() {
    world::physics::MeshCollisionLibrary::add_root(".");
    world::VerdaRegion region(true);
    assert(town::install(region).missing==0);
    const auto home=game::fora_haveno::lodging();
    int cottages=0, unchanged=0;
    for (const auto& t:region.settlements()) if (t.id==town::id) for (const auto& a:t.assets) {
        if (a.model_path=="assets/verda/city/country/farmhouse_cream.glb") ++unchanged;
        if (!a.model_path.ends_with("/fora-cottage/farmhouse_cream.glb")) continue;
        ++cottages;
        assert(a.id=="fora_farmhouse_cream_1" && a.rotation_y==home.yaw);
        const auto* mesh=world::physics::MeshCollisionLibrary::get(a.model_path);
        assert(mesh && !mesh->triangles.empty() && mesh->triangles.size()<=4200);
        const auto lo=mesh->source_min, hi=mesh->source_max;
        const auto anchor=at((lo.x+hi.x)*.5F,(lo.z+hi.z)*.5F);
        assert(std::hypot(a.position.x-anchor.x,a.position.z-anchor.z)<.01F);
        assert(std::abs(a.position.y-town::high)<.01F && hi.x<5.2F && lo.z>=-7.01F);
        // No porch roof inside the room, between door head and ceiling joists.
        for (float z:{-3.5F,-3.1F,-2.7F}) {
            const float centre=(lo.z+hi.z)*.5F;
            float fraction=1;
            Vector3 normal{};
            assert(!mesh->segment({-2,3.05F,z-centre},{2,3.05F,z-centre},fraction,normal));
        }
    }
    assert(cottages==1 && unchanged==2);
    const auto pieces=game::interiors::furnish_home(game::economy::place_of(home),home.centre.y);
    assert(pieces.size()==5);
    for (const auto& item:pieces) {
        const float floor=WorldCollision::ground_height(item.at,item.at.y+.1F,region);
        assert(std::abs(floor-item.at.y)<.02F);
        if (!item.solid) continue;
        world::WorldAsset a;
        a.id="cottage_test_"+item.model;
        a.position=item.at;
        a.rotation_y=item.yaw;
        a.model_path=item.model;
        a.size=game::interiors::footprint(item.model);
        a.collision=true;
        region.runtime_settlements().back().assets.push_back(a);
    }
    WorldCollision::invalidate_index();
    auto p=walk(region,at(0,-7.35F),at(0,-2));
    assert(game::economy::inside(home,p));
    for (auto q:{at(0,1.1F),at(-1.3F,1.8F),at(0,1.1F),at(3.19F,1.1F),at(3.19F,5.5F),
                 at(3.19F,1.1F),at(0,1.1F),at(0,-2),at(0,-7.35F)})
        p=walk(region,p,q);
    assert(std::abs(p.y-town::high)<.05F);
}
