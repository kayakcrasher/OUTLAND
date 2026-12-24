#include "outland/game/repairs/Jukebox.hpp"
#include "outland/world/Highways.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/game/economy/Economy.hpp"
#include "outland/world/repairs/Pier.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland;
using world::physics::WorldCollision;
int main() {
    world::physics::MeshCollisionLibrary::add_root(".");
    world::VerdaRegion region(true);
    assert(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    game::repairs::Jukeboxes pubs;
    pubs.collect(region);
    for (const auto& rest:world::highways::rest_areas()) {
        auto p=rest.front_door(-1.3F,4.5F);
        p.y=world::terrain::TerrainHeight::sample(rest.building.x,rest.building.z)+.3F;
        assert(pubs.listen(p)>.7F);
    }
    world::WorldAsset box;
    box.model_path="assets/verda/furniture/jukebox.glb";
    box.position={100,0,100};
    region.runtime_settlements().front().assets.push_back(box);
    WorldCollision::invalidate_index();
    pubs.collect(region);
    assert(pubs.listen({100,0,113})==0 && pubs.listen({100,3,100})==0);
    const float distant=pubs.listen({100,0,108});
    assert(distant>0 && pubs.listen({100,0,101})>distant);
    const auto initial=pubs.receiver.station();
    for (int i=1;i<=game::radio::station_count;++i) {
        assert(pubs.listen({100,0,101},true)>0);
        pubs.collect(region);
        assert(pubs.listen({100,0,101})>0);
        pubs.receiver.update(true,1234,.016F);
        assert(pubs.receiver.station()==(initial+i)%game::radio::station_count);
        assert(pubs.receiver.playing() && pubs.receiver.now().file);
    }
    auto blocked=[&](float x,float z,float y) {
        return WorldCollision::body_blocked({x,y,z},y,region,.32F);
    };
    assert(blocked(2.9F,-2690,-28.4F));
    const auto pier=world::repairs::install(region);
    assert(pier.present && world::repairs::install(region).present);
    int decks=0,boats=0;
    for (auto& town:region.settlements()) for (auto& a:town.assets) {
        if (a.model_path=="assets/repairs/fishers_jetty.glb") {
            ++decks;
            float y=a.position.y+10;
            for (float z:{-18.F,-5.F,8.F,21.F}) {
                const auto p=a.position;
                float floor=WorldCollision::ground_height(
                    {p.x+z*std::sin(a.rotation_y*DEG2RAD),y,p.z+z*std::cos(a.rotation_y*DEG2RAD)},y,region,.1F);
                assert(std::abs(floor-y)<.01F);
            }
        }
        if (a.id.find("_mooring_")!=std::string::npos) {
            ++boats;
            assert(a.collision && world::physics::MeshCollisionLibrary::get(a.model_path));
            assert(std::abs(a.position.y+(a.model_path.ends_with("skiff.glb") ? 32.3F : 33.5F))<.01F);
        }
    }
    assert(decks==2 && boats==8);
    assert(blocked(-2.9F,-2690,-28.4F));
    assert(blocked(2.9F,-2687,-28.4F));
    for (float z:{-2690.F,-2690.5F,-2689.5F}) {
        float feet=-28.4F;
        for (int i=0;i<=260;++i) {
            float x=(130-std::abs(i-130))*.1F;
            float y=WorldCollision::ground_height({x,feet,z},feet,region,.3F);
            if (std::abs(y-feet)>.2F || blocked(x,z,y))
                std::fprintf(stderr,"gangway x=%f z=%f y=%f from %f\n",x,z,y,feet);
            assert(std::abs(y-feet)<.2F && !blocked(x,z,y));
            feet=y;
        }
    }
    assert(std::isnan(pier.surface({0,0,-2690},-32)));
    assert(std::isnan(pier.surface({4,0,-2690},-28.4F)));
    for (float z=-2527;z>-2715;z-=.5F) {
        float y=pier.surface({0,0,z},-28.4F);
        assert(std::abs(y-WorldCollision::ground_height({0,y,z},y,region,.1F))<.01F);
    }
    game::vehicles::VehicleRegistry types;
    std::string error;
    assert(WorldCollision::vehicle_blocked({-8,-28.4F,-2675},region,.2F));
    std::vector<game::life::Place> places;
    pier.add_shop(places);
    game::economy::Economy economy;
    game::inventory::ItemRegistry items;
    assert(items.load("assets/verda/survival/gameplay/items.tsv",
                      "assets/verda/survival/gameplay/loot_tables.tsv",error));
    assert(economy.load(items,"assets/verda/economy/offers.tsv",error));
    economy.build(places);
    auto booth=economy.nearest({6.6F,-28.4F,-2716.5F});
    assert(booth && booth->kind=="fishing");
    assert(!blocked(booth->door.x,booth->door.z,booth->door.y));
    assert(blocked(6.6F,-2718,-28.4F));
    game::inventory::Inventory bag;
    game::economy::EconomyState wallet;
    for (const auto& offer:economy.offers()) if (offer.kind=="fishing")
        assert(economy.trade(wallet,bag,items,*booth,offer,1,false).starts_with("Bought"));
    assert(bag.count("bait")==1 && bag.count("fishing_rod")==1 && bag.count("cool_box")==1);
    assert(types.load("assets/verda/vehicles/vehicle_manifest.tsv",error));
    game::vehicles::VehicleSystem cars(types);
    cars.bind_surface([pier](Vector3 p,float from){return pier.surface(p,from);});
    Vector3 start{0,-28.4F,-2529};
    assert(cars.spawn(region,start,180,"hatchback"));
    const auto id=cars.last_spawned();
    cars.place(region,id,start,180);
    int index=cars.find(id);
    assert(index>=0 && cars.enter(region,index,start));
    for (int i=0;i<1800;++i) {
        auto& car=cars.vehicles()[index];
        cars.update(1/60.F,{.45F,0,false,false,false,false},region,car.position);
        assert(std::abs(car.position.y+28.4F)<.02F);
        if (car.position.z < -2713) break;
    }
    std::fprintf(stderr,"pier drive z=%f\n",cars.vehicles()[index].position.z);
    assert(cars.vehicles()[index].position.z < -2713);

    // Short props used to block the full footprint at every height.
    {
        world::VerdaRegion course(true);
        course.runtime_settlements().resize(1);
        auto& town=course.runtime_settlements().front();
        town={};
        world::WorldAsset post;
        post.id="test_post";
        post.position={200,8,100};
        post.size={.4F,1,.4F};
        post.collision=true;
        town.assets.push_back(post);
        WorldCollision::invalidate_index();
        for (float y:{8.F,12.F}) {
            const Vector3 point{200,y,100};
            assert(WorldCollision::vehicle_footprint_blocked(point,0,1,2,course)==(y==8));
            assert(WorldCollision::vehicle_blocked(point,course,.2F)==(y==8));
        }
    }
    // A controlled jump with a low barrier below the flight path. A second
    // barrier at the wheels' actual height must still stop the car.
    for (bool tall:{false,true}) {
        world::VerdaRegion course(true);
        course.runtime_settlements().resize(1);
        course.runtime_settlements().front()={};
        WorldCollision::invalidate_index();
        game::vehicles::VehicleSystem jump(types);
        jump.set_training_structure(false);
        jump.bind_surface([](Vector3 p,float){return p.z<100 ? 12.F : 8.F;});
        Vector3 line{100,12,10};
        assert(jump.spawn(course,line,0,"hatchback"));
        auto key=jump.last_spawned();
        jump.place(course,key,line,0);
        assert(jump.enter(course,jump.find(key),line));
        bool crossed=false;
        jump.bind_barrier([&](std::string_view,Vector3,Vector3 to,float) {
            if (to.z<104 || to.z>106) return false;
            crossed=true;
            return to.y<(tall ? 15.F : 9.F);
        });
        for (int i=0;i<600;++i) {
            jump.update(1/60.F,{1,0,false,false,false,true},course,jump.driver()->position);
            if (crossed && tall) break;
            if (jump.driver()->position.z>110) break;
        }
        assert(crossed);
        if (tall) assert(jump.driver()->position.z<104);
        else assert(jump.driver()->position.z>110 && jump.driver()->airborne);
    }
    WorldCollision::invalidate_index();
}
