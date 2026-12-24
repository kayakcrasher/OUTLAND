#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/homestead/Homes.hpp"
#include "outland/world/homestead/Board.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cmath>
#include <iostream>
#include <set>

using namespace outland;
using namespace world;
using namespace physics;

int main() {
    VerdaRegion region(true);
    MeshCollisionLibrary::add_root(".");
    if (!creator::CreatorMapIO::load(region,"maps/verda_world.map")) return 2;
    if (!homestead::clear_kitchen(region) || homestead::clear_kitchen(region)) return 5;
    int homes=0, entered=0, exited=0, furnished=0;
    std::set<std::string> models;
    for (const auto& town:region.settlements()) for (const auto& asset:town.assets) {
        if (!asset.model_path.starts_with("assets/verda/residential/trailers/")) continue;
        const auto* model=homestead::model(asset.model_path);
        if (!model || homestead::model(*model)) return 3;
        const auto* mesh=MeshCollisionLibrary::get(asset.model_path);
        if (!mesh || mesh!=MeshCollisionLibrary::get(*model) || mesh->knocked_out ||
            std::abs(mesh->max.x*2-asset.size.x)>.01F ||
            std::abs(mesh->max.z*2-asset.size.z)>.01F) return 4;
        models.insert(*model);
        ++homes;
        const bool side=(*model)[model->size()-5]<='4';
        const float a=asset.rotation_y*DEG2RAD;
        const auto local=[&](float x,float z) {
            return Vector3{asset.position.x+x*std::cos(a)+z*std::sin(a),asset.position.y,
                           asset.position.z-x*std::sin(a)+z*std::cos(a)};
        };
        // Use the ordinary collision and floor queries, including other objects on this lot.
        for (float offset:{-.2F,0.F,.2F}) {
            Vector3 p=local(side?-1.5F:-4.F,8);
            p.y=WorldCollision::ground_height(p,p.y+.5F,region);
            const auto walk=[&](float x,float z) {
                const Vector3 dest=local(x,z);
                for (int step=0;step<300;++step) {
                    const float dx=dest.x-p.x,dz=dest.z-p.z,len=std::hypot(dx,dz);
                    if (len<.05F) return true;
                    const Vector3 to{p.x+.05F*dx/len,p.y,p.z+.05F*dz/len};
                    p=WorldCollision::resolve_body_movement(p,to,p.y,region,.35F);
                    p.y=WorldCollision::ground_height(p,p.y,region);
                }
                return false;
            };
            const float line=.56F+offset;
            if (side && !walk(-1.5F,1.6F)) continue;
            if (!walk(side?-1.5F:-4.F,line) || !walk(.6F,line) ||
                std::abs(p.y-asset.position.y-.85F)>.05F) continue;
            ++entered;
            if (offset==0) {
                if (!walk(.25F,.56F) || !walk(.25F,-2.2F) || !walk(.25F,-4.45F) ||
                    !walk(.6F,.56F) || !walk(.88F,5.16F) || !walk(.6F,.56F)) {
                    std::cerr<<"Interior obstructed in "<<asset.id<<'\n';
                    continue;
                }
                ++furnished;
            }
            if (side ? walk(-1.5F,line) && walk(-1.5F,5) : walk(-4.F,line))
                if (p.y<asset.position.y+.3F) ++exited;
        }
    }
    std::cout<<homes<<" homes, "<<entered<<" entries, "<<furnished<<" interior walks, "<<exited<<" exits\n";
    return models.size()==6 && homes==60 && entered==homes*3 && furnished==homes && exited==entered ? 0 : 1;
}
