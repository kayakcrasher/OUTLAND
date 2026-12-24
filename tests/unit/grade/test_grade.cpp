#include "outland/world/grade/Street.hpp"
#include "outland/world/grade/Grade.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/services/HighwayPatrol.hpp"
#include <cassert>
#include <set>
#include <cstdio>

using namespace outland;
using namespace world;
using namespace grade;
using terrain::TerrainHeight;

int main() {
    VerdaRegion region(true);
    physics::MeshCollisionLibrary::add_root(".");
    assert(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    install(region);
    install(region);
    int drives=0,walks=0,crossings=0;
    std::set<std::string> ids;
    Vector3 capital{};
    for (auto& town:region.settlements()) {
        if (town.id=="capital_verda") capital=town.center;
        for (auto& a:town.assets) {
            if (!a.id.starts_with("grade_")) continue;
            assert(ids.insert(a.id).second && !a.collision);
            drives+=a.id.starts_with("grade_drive_");
            walks+=a.id.starts_with("grade_rise_");
            crossings+=a.id.starts_with("grade_cross_");
        }
    }
    assert(drives==72 && walks==8 && crossings==16);
    assert(!clear_ballpark({530.867F,0,2.674F}));
    const auto posts=game::services::plan_outposts(capital,clear_ballpark);
    assert(!posts.empty());
    const auto& post=posts.front();
    assert(std::hypot(post.at.x-x0,post.at.z-z0)<.01F);
    assert(TerrainHeight::sample(post.parking.x,post.parking.z)==level);
    for (int u=-6;u<=12;++u) for (int v=-5;v<=12;++v) {
        const float x=x0+c*u-s*v,z=z0-s*u-c*v;
        if (v<=5) assert(TerrainHeight::sample(x,z)==level);
        if (v>=10) assert(finish(x,z,3.5F)==3.5F);
    }
    auto& town=region.runtime_settlements().front();
    auto count=town.assets.size();
    forecourt(town,post.at);
    assert(town.assets.size()==count+1);
    physics::WorldCollision::invalidate_index();
    auto check=[&](float x,float z,float y) {
        float floor=physics::WorldCollision::ground_height({x,y,z},y,region);
        if (std::abs(floor-y)>.014F) std::fprintf(stderr,"%f %f floor %f expected %f\n",x,z,floor,y);
        assert(std::abs(floor-y)<.014F);
    };
    for (float z=8.25F;z<144;z+=.5F) if (z<80 || z>88)
        check(470.75F,z,TerrainHeight::sample(470.75F,z)+.15F);
    for (float z:{78.75F,89.25F}) for (float x=455.25F;x<472;x+=.5F)
        check(x,z,TerrainHeight::sample(x,z)+.15F);
    check(226.15F,73.075F,.105F);
    check(330.5F,78.75F,.08F);
    check(post.parking.x,post.parking.z,level+.055F);
}
