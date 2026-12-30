#undef OUTLAND_HOUSEWRIGHT   // (the world as it was: this test puts the buildings in itself)
#include "InstalledWorld.hpp"
#include "outland/game/economy/Homes.hpp"
#include "outland/world/housewright/Buildings.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>

using namespace outland;
using namespace world;
using namespace world::physics;
using namespace world::housewright;

// Square metres where two faces of a model lie in one upright or level plane and look the same way: they'd flicker.
template <class Mesh> float doubled_faces(const Mesh& mesh) {
    struct Face { int axis; float at; bool front; std::vector<Vector2> p; };
    const auto turn=[](const std::vector<Vector2>& p) {
        float s=0;
        for (std::size_t i=0;i<p.size();++i) {const auto& q=p[(i+1)%p.size()];s+=p[i].x*q.y-q.x*p[i].y;}
        return s*.5F;
    };
    std::vector<Face> faces;
    for (const auto& t:mesh.triangles) for (int axis=0;axis<3;++axis) {
        const auto value=[&](const Vector3& v,int k) {return k==0?v.x:k==1?v.y:v.z;};
        const Vector3 v[3]{t.a,t.b,t.c};
        if (std::abs(value(v[0],axis)-value(v[1],axis))>1e-4F || std::abs(value(v[0],axis)-value(v[2],axis))>1e-4F) continue;
        Face f{axis,value(v[0],axis),true,{}};
        for (const auto& q:v) f.p.push_back({value(q,axis==0?1:0),value(q,axis==2?1:2)});
        const float area=turn(f.p);
        if (std::abs(area)<1e-5F) continue;
        f.front=area>0;
        if (!f.front) std::swap(f.p[1],f.p[2]);
        faces.push_back(std::move(f));
    }
    float total=0;
    for (std::size_t i=0;i<faces.size();++i) for (std::size_t j=i+1;j<faces.size();++j) {
        const auto &a=faces[i],&b=faces[j];
        if (a.axis!=b.axis || a.front!=b.front || std::abs(a.at-b.at)>.002F) continue;
        auto left=a.p;
        for (int k=0;k<3 && left.size()>2;++k) {   // a, cut down to what lies inside b
            const auto from=b.p[k],to=b.p[(k+1)%3];
            const auto side=[&](Vector2 q) {return (to.x-from.x)*(q.y-from.y)-(to.y-from.y)*(q.x-from.x);};
            std::vector<Vector2> kept;
            for (std::size_t n=0;n<left.size();++n) {
                const auto p=left[n],q=left[(n+1)%left.size()];
                const float sp=side(p),sq=side(q);
                if (sp>=0) kept.push_back(p);
                if ((sp>0 && sq<0) || (sp<0 && sq>0)) kept.push_back({p.x+(q.x-p.x)*sp/(sp-sq),p.y+(q.y-p.y)*sp/(sp-sq)});
            }
            left=std::move(kept);
        }
        if (left.size()>2) total+=std::abs(turn(left));
    }
    return total;
}

int main() {
    SetTraceLogLevel(LOG_WARNING);
    MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    assert(test::load_installed_world(region,"."));
    std::map<std::string,std::string> prior;
    for (const auto& town:region.settlements()) for (const auto& a:town.assets)
        prior[a.id]=a.model_path;
    const auto changed=install(region);
    assert(install(region)==0);
    std::map<std::string,int> counts;
    for (const auto& town:region.settlements()) for (const auto& a:town.assets) {
        assert(saved_path(a.model_path)==prior.at(a.id));
#ifdef OUTLAND_GARDEN_HOUSES
        for (const auto& source:buildings) assert(a.model_path!=source.original);
#endif
        if (const auto* b=installed(a.model_path)) {
            assert(saved_path(a.model_path)==b->original);
            ++counts[a.model_path];
        }
    }
    std::printf("replacements %d\n",changed);
    for (auto& [path,count]:counts) std::printf("%s %d\n",path.c_str(),count);
    assert(counts.size()==buildings.size());
#ifdef OUTLAND_HIGHLANDS
    assert(changed==792);
#endif
    const auto homes=game::economy::plan_homes(region);
    assert(homes.size()==game::economy::home_listings && homes.back().id==game::economy::sea_house_id);
    // Domo ĉe la Maro: upstairs is home too, and you can stand by both beds and sleep.
    {
        const auto& sea=homes.back();
        const float a=sea.yaw*DEG2RAD;
        const auto there=[&](float x,float z) {
            Vector3 p{sea.centre.x+x*std::cos(a)+z*std::sin(a),sea.centre.y+3.4F,sea.centre.z-x*std::sin(a)+z*std::cos(a)};
            p.y=WorldCollision::ground_height(p,p.y,region);
            return p;
        };
        for (const auto& by:{there(1.7F,-1.9F),there(-3.95F,-2.7F)}) {
            assert(!WorldCollision::body_blocked(by,by.y,region,.25F));
            assert(game::economy::inside(sea,by) && game::economy::near_built_in_bed(sea,by));
            assert(!game::economy::near_built_in_bed(sea,{by.x,sea.centre.y,by.z}));   // (not from the room below)
        }
        for (const auto& bed:{there(3.42F,-1.95F),there(-5.15F,-2.73F)}) {   // the model's beds are where the game thinks
            const float top=WorldCollision::ground_height({bed.x,sea.centre.y+4.4F,bed.z},sea.centre.y+4.4F,region);
            assert(std::abs(top-sea.centre.y-3.82F)<.05F);
        }
        assert(!game::economy::near_built_in_bed(homes.front(),homes.front().centre));
    }
    int stairs=0,doorways=0,residences=0;
    for (const auto& town:region.settlements()) for (const auto& a:town.assets) {
        const auto* b=installed(a.model_path);
        if (!b) continue;
        const float angle=a.rotation_y*DEG2RAD, c=std::cos(angle), s=std::sin(angle);
        const auto at=[&](float x,float z) {
            return Vector3{a.position.x+c*x+s*z,a.position.y,a.position.z-s*x+c*z};
        };
        const auto visit=[&](float x,float z,float height) {
            auto p=at(x,z);
            const float h=a.position.y+height;
            const float floor=WorldCollision::ground_height(p,h,region);
            if (std::abs(floor-h)>(a.model_path.ends_with("_door.glb") ? .25F : .025F) || WorldCollision::body_blocked(p,floor,region,.32F)) {
                std::fprintf(stderr,"%s at %.2f %.2f, floor %.2f expected %.2f\n",a.id.c_str(),x,z,floor,h);
                assert(false);
            }
        };
        if (a.model_path.ends_with("_door.glb")) {
            // Two outdoor approaches in Porto Luma are 20 cm below the sill.
            // Walk the threshold both ways, including the actual terrain step.
            for (const float direction:{-1.F,1.F}) {
                auto p=at(-.6F*direction,0);
                p.y=WorldCollision::ground_height(p,a.position.y,region);
                for (int k=-5;k<=6;++k) {
                    const auto q=at(.1F*k*direction,0);
                    auto next=WorldCollision::resolve_body_movement(p,{q.x,p.y,q.z},p.y,region,.42F);
                    next.y=WorldCollision::ground_height(next,p.y,region);
                    assert(std::hypot(next.x-q.x,next.z-q.z)<.01F && std::abs(p.y-next.y)<.25F);
                    visit(.1F*k*direction,0,0);
                    p=next;
                }
            }
            ++doorways;
        }
        if (a.model_path.ends_with("/stairs.glb")) {
            for (int i=0;i<5;++i) visit(-.3F+i*.2F,0,.2F*(i+1));
            ++stairs;
        }
        if (!b->far.empty()) {
            for(int i=0;i<=55;++i) visit(-2.41F,-8.4F+i*.1F,.06F);
            for(int i=0;i<17;++i) visit(-2.85F,-2.F+.28F*(i+.5F),.06F+(i+1)*3.24F/17);
            visit(-2.85F,3.5F,3.3F);
            ++residences;
        }
    }
    assert(doorways==29 && stairs==30 && residences==5);
    WorldAsset custom;
    custom.id="placed_by_player";
    custom.model_path=buildings.front().original;
    VerdaRegion scratch(true);
    scratch.runtime_settlements().emplace_back().assets.push_back(custom);
    assert(install(scratch)==0);
    for (const auto& b:buildings) {
        const auto* mesh=MeshCollisionLibrary::get(b.model);
        const auto* old=MeshCollisionLibrary::get(b.original);
        assert(mesh && old && mesh->mesh_knocked_out.size()==1 && !mesh->knocked_out);
        if (!b.model.ends_with("_corner.glb")) {
            assert(std::abs(mesh->max.x-old->max.x)<.01F);
            assert(std::abs(mesh->max.y-old->max.y)<.01F);
            assert(std::abs(mesh->max.z-old->max.z)<.01F);
        }
        const float doubled=doubled_faces(*mesh);
        if (doubled>.05F) {
            std::fprintf(stderr,"%s: %.2f square metres of faces in one plane\n",b.model.c_str(),doubled);
            assert(false);
        }
        auto hit=[&](Vector3 from,Vector3 to) {
            float t=1;
            Vector3 normal{};
            return mesh->segment(from,to,t,normal);
        };
        if (b.model.find("/Building Parts/")!=std::string::npos) {
            const bool door=b.model.ends_with("_door.glb");
            const bool window=b.model.find("_window")!=std::string::npos;
            if (!b.model.ends_with("_corner.glb")) {
                assert(hit({-1,1,1},{1,1,1}));
                assert(hit({-1,1,0},{1,1,0})==!(door||window));
                assert(hit({-1,.18F,0},{1,.18F,0})==!door);
            }
        }
        if (b.model.ends_with("/hangar.glb")) {
            for (float z:{-1.F,0.F,1.F})
                assert(!hit({7,2,z},{-4,2,z}));
        }
        if (b.model.ends_with("/shack.glb") || b.model.ends_with("/short.glb") || b.model.ends_with("/long.glb")) {
            const float x=b.model.ends_with("/long.glb")?-.643F:-.5F;
            assert(!hit({x,1,-4},{x,1,0}));
        }
        if (!b.far.empty()) {
            const auto* far=MeshCollisionLibrary::get(b.far);
            assert(mesh->triangles.size()<2600 && far && far->triangles.size()<=700);
            assert(exterior(b.model)==&b.far);
        }
    }
#ifdef OUTLAND_DEV_TOOLS
    const auto file=std::filesystem::temp_directory_path()/("housewright-"+std::to_string(
        std::filesystem::file_time_type::clock::now().time_since_epoch().count())+".map");
    assert(creator::CreatorMapIO::save(region,file.string()));
    VerdaRegion reloaded(true);
    assert(creator::CreatorMapIO::load(reloaded,file.string()));
    std::filesystem::remove(file);
    int restored=0;
    for (const auto& town:reloaded.settlements()) for (const auto& a:town.assets) {
        assert(!installed(a.model_path));
        for (const auto& b:buildings) if (a.model_path==b.original && prior.contains(a.id) && prior.at(a.id)==b.original)
            ++restored;
    }
#ifdef OUTLAND_GARDEN_HOUSES
    assert(restored>=789);  // Highland camps are added at run time.
#endif
#endif
}
