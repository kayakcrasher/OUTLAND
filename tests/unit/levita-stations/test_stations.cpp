// Both directions using shipped placements, collision meshes and the boarding query.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/transit/Levita.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace outland;
namespace north = world::north;
namespace lv = game::transit::levita;
using world::physics::WorldCollision;
using world::physics::MeshCollisionLibrary;

namespace {
void check(bool ok, const std::string& message) {
    if (!ok) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

void walk_station(const world::VerdaRegion& region, float street, int i, int track) {
    Vector2 h{};
    const Vector2 c = north::at(north::station_s(i), &h);
    const std::string where = std::string(north::stations[i].name) + " platform " + std::to_string(track+1);
    const auto point = [&](float x, float z) {
        if (track == 1) x = -x;
        return Vector3{c.x+x*h.y+z*h.x, street, c.y-x*h.x+z*h.y};
    };
    Vector3 p = point(7.6F,20.5F);
    p.y = WorldCollision::ground_height(p,street,region);
    const float pavement = p.y-street;  // Norda's alleys have a raised sidewalk.
    check(std::abs(pavement)<.21F,where+" inaccessible approach");
    const auto walk = [&](float x, float z, float height) {
        const Vector3 goal = point(x,z);
        const int steps = static_cast<int>(std::ceil(std::hypot(goal.x-p.x,goal.z-p.z)/.09F));
        const Vector3 start = p;
        for (int j=1; j<=steps; ++j) {
            const float t = static_cast<float>(j)/steps;
            const Vector3 to{start.x+t*(goal.x-start.x),p.y,start.z+t*(goal.z-start.z)};
            Vector3 next = WorldCollision::resolve_body_movement(p,to,p.y,region,.45F);
            next.y = WorldCollision::ground_height(next,p.y,region);
            if (std::hypot(to.x-next.x,to.z-next.z) > .01F || std::abs(next.y-p.y) > .21F)
                check(false,where+" obstruction or drop at "+std::to_string(p.x)+","+std::to_string(p.y)+","+std::to_string(p.z));
            p = next;
        }
        check(std::abs(p.y-street-height)<.03F,where+" incorrect level "+std::to_string(p.y-street));
    };
    walk(7.6F,17.5F,.2F);
    walk(6.275F,17.5F,.2F); // The central mosaic must be clear of existing rail supports.
    walk(7.6F,17.5F,.2F);
    walk(7.6F,17,.2F);
    check(lv::platform_at(p,street).station<0,where+" boarding from the street");
    walk(7.6F,8.25F,4.05F);
    walk(7.6F,1.2F,north::l_platform);
    walk(5.6F,1.2F,north::l_platform);
    walk(5.6F,-18,north::l_platform);
    for (float z : {-11.4F,-3.9F,3.9F,11.4F}) {
        walk(5.6F,z,north::l_platform);
        walk(4.4F,z,north::l_platform);
        const auto platform = lv::platform_at(p,street);
        check(platform.station==i && platform.track==track,where+" door on wrong platform");
        walk(5.6F,z,north::l_platform);
    }
    walk(5.6F,18,north::l_platform);
    walk(5.6F,1.2F,north::l_platform);
    walk(7.6F,1.2F,north::l_platform);
    walk(7.6F,8.25F,4.05F);
    walk(7.6F,17,.2F);
    walk(7.6F,20.5F,pavement);
}
}

int main() {
    world::terrain::TerrainHeight::set_coastal_layout(true);
    const auto* mesh = MeshCollisionLibrary::get("assets/verda/city/north/l_station.glb");
    check(mesh && mesh==MeshCollisionLibrary::get("assets/levita-stations/stacio.glb"),"station alias");
    check(mesh->triangles.size()<=1728 && mesh->knocked_out==0,"station collision budget");
    check(std::abs(mesh->source_max.y-11.1F)<.001F && mesh->source_min.y==0,"vertical bounds");
    for (float s : {-1.F,1.F}) {
        check(!mesh->sphere_blocked({s*7.6F,5,8.94F},.1F),"landing obstructed");
        check(mesh->sphere_blocked({s*6.86F,8.75F,8},.15F),"missing back guard");
        check(mesh->sphere_blocked({s*5.3F,8.75F,19.95F},.15F),"missing end guard");
        for (float x : {7.36F,7.6F,7.84F}) {
            float y = .2F;
            int rises = 0;
            for (int step=0; step<=660; ++step) {
                float next = 0;
                check(mesh->floor_below(s*x,14.5F-step*.02F,y+.25F,next),"hole in stair");
                check(next>=y-.001F && next<=y+.19F,"irregular stair");
                rises += next-y>.1F;
                y = next;
            }
            check(rises==42 && std::abs(y-north::l_platform)<.001F,"incomplete climb");
        }
    }
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region,"maps/verda_world.map"),"load map");
    const float street = world::terrain::TerrainHeight::sample(0,0);
    for (std::size_t i=0; i<north::stations.size(); ++i)
        for (int track : {0,1}) walk_station(region,street,static_cast<int>(i),track);
    std::cout << "La Levita: 18 round trips on foot, 72 doorway approaches\n";
}
