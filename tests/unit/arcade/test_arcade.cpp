#include "outland/game/arcade/Kit.hpp"
#include "outland/game/life/Verdans.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <cstdio>
using namespace outland;
int main(){
    creator::CreatorAssetRegistry registry;
    const auto start=registry.size();
    game::arcade::add(registry);
    assert(registry.size()==start+11);
    std::string error;
    for(auto& a:registry.assets()){
        if(!a.id.starts_with("arcade_")) continue;
        world::physics::CollisionMesh m;
        assert(world::physics::load_collision_mesh(a.model_path,m,error));
        assert(std::abs(m.max.y-a.footprint.height)<.01F);
        assert(m.max.x<=4.01F && m.min.x>=-4.01F && m.max.z<=4.01F && m.min.z>=-4.01F);
        if(a.id.starts_with("arcade_flat") || a.id.starts_with("arcade_roof")) continue;
        for(int k=0;k<14;++k) assert(!m.sphere_blocked({2.7F,1,-4.5F+.44F*k},.4F));
        assert(m.sphere_blocked({-.95F,1,-3.23F},.35F));
    }
    game::life::Island island;
    island.settlement_ids={"capital_verda","port_luma"};
    std::vector<game::life::Verdan> cast;
    assert(game::life::load_verdans("assets/arcade/residents.tsv",cast,error));
    assert(cast.size()==3);
    for(auto& v:cast){
        assert(std::filesystem::exists("assets/arcade/"+v.outfit+".png"));
        game::life::Resident r;
        r.settlement=v.town=="capital_verda"?0:1;
        r.home=0;r.id=1+island.residents.size();r.occupation=v.occupation;
        island.residents.push_back(r);
    }
    assert(game::life::seat_verdans(island,cast)==3);
    puts("11 registered assets, 6 entrances and 3 resident assignments passed");
}
