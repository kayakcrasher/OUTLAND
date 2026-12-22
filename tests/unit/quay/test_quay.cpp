#include "outland/game/life/LifePopulation.hpp"
#include "outland/world/quay/Approach.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/roads/RoadGraph.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>

using namespace outland;
using namespace world;
using physics::WorldCollision;
int main() {
    physics::MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    assert(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    assert(quay::install(region));
    assert(!quay::install(region));
    std::set<std::string> ids;
    int shops=0,lights=0,rows=0;
    for (const auto& town:region.settlements()) {
        for (const auto& a:town.assets) {
            if (a.id.starts_with("creator_city_suda_harbour_row_")) ++rows;   // (five: the third plot is Market Street, BUG-018)
            if (!a.id.starts_with("quay_avenue_")) continue;
            assert(ids.insert(a.id).second);
            if (a.collision) ++lights;
            assert(physics::MeshCollisionLibrary::get(a.model_path));
        }
        for (auto& m:town.gameplay_markers) if (m.position.x>269 && m.position.x<295 &&
            std::abs(m.position.z-2102.8F)<.01F) ++shops;
    }
    assert(shops==4 && lights==12 && rows==5);
    // The quay wall is scenery, so vehicle collision alone cannot find an obstructed entry.
    auto wall=physics::MeshCollisionLibrary::get("assets/quay/fishing_quay.glb");
    assert(wall);
    for (float x=251.5F;x<=268.5F;x+=.25F)
        assert(!wall->sphere_blocked({x-180,12.6F,-22.61F},.1F));
    for (float x:{75.F,248.F,272.F}) assert(wall->sphere_blocked({x-180,12.6F,-22.61F},.1F));
    auto h=terrain::TerrainHeight::sample;
    for (float z:{1927.25F,2104.875F}) {
        const float y=h(260,z);
        const auto stripe=WorldCollision::ground_height({260.5F,y,z},y,region,.15F);
        assert(stripe>y+.06F && stripe<y+.15F);
    }
    roads::RoadGraph graph(region);
    for (float x:{100.F,289.F}) {
        auto route=graph.route({260,6,1910},{x,-29,2110});
        std::fprintf(stderr,"to %.0f: route %.1f, complete %d\n",x,route.length,route.complete);
        assert(route.complete && route.length<380);
    }
    assert(graph.nearest({145,0,2015}).distance>50);
    auto walk=[&](float x,float z) {
        const float expected=h(x,z)+.15F;
        const float y=WorldCollision::ground_height({x,expected,z},expected,region,.2F);
        if (std::abs(expected-y)>.02F) std::fprintf(stderr,"walk %.2f %.2f at %.3f expected %.3f\n",x,z,y,expected);
        assert(std::abs(expected-y)<.02F);
        assert(!WorldCollision::body_blocked({x,y,z},y,region,.32F));
    };
    for (float z=1927;z<2106;z+=.5F) {
        assert(h(260,z)>=h(260,z+.5F)-.001F && h(260,z)-h(260,z+.5F)<.14F);
        for (float side:{-1.F,1.F}) {
            walk(260+7.75F*side,z);
            assert(!WorldCollision::vehicle_blocked({260+side*3,h(260,z),z},region,.3F));
        }
    }
    for (float x=186.25F;x<254;x+=.5F) walk(x,1927);
    for (float x=104;x<296;x+=.5F) if (x<254 || x>266) walk(x,2105);
    for (float x:{269.F,281.F,292.F}) assert(std::abs(h(x,1948)-6)<.01F);
    game::vehicles::VehicleRegistry registry;
    std::string error;
    assert(registry.load("assets/verda/vehicles/vehicle_manifest.tsv",error));
    int moved=0;
    for (const auto& place:game::life::build_island(region,nullptr).places) {
        if (place.model_id.find("harbour_row")==std::string::npos) continue;
        if (place.door.x>269 && place.door.x<295) ++moved;
        assert(place.door.x<251 || place.door.x>269);
    }
    std::fprintf(stderr,"relocated entrances %d\n",moved);
    assert(moved>0);
    game::vehicles::VehicleSystem probe(registry);
    for (const char* id:{"truck","semi"}) {
        const auto* truck=registry.find(id);
        assert(truck);
        for (float z=1930;z<2106;z+=2) for (float x:{257.F,263.F})
            assert(!probe.blocked(region,{x,h(x,z),z},x<260 ? 0.F : 180.F,*truck,1));
    }
    for (bool uphill:{false,true}) {
        game::vehicles::VehicleSystem cars(registry);
        Vector3 start=uphill ? Vector3{263,-29,2105} : Vector3{257,6,1928};
        const float yaw=uphill ? 180 : 0;
        assert(cars.spawn(region,start,yaw,"hatchback"));
        auto id=cars.last_spawned();
        cars.place(region,id,start,yaw);
        assert(cars.enter(region,cars.find(id),start));
        for (int i=0;i<1800;++i) {
            cars.update(1/60.F,{.65F,0,false,false,false,false},region,cars.driver()->position);
            if (uphill ? cars.driver()->position.z<1930 : cars.driver()->position.z>2105) break;
        }
        std::fprintf(stderr,"car at z %.2f\n",cars.driver()->position.z);
        assert(uphill ? cars.driver()->position.z<1930 : cars.driver()->position.z>2105);
    }
}
