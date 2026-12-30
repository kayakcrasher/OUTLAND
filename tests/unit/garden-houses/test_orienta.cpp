#undef OUTLAND_HOUSEWRIGHT   // (what the garden houses alone change: Housewright has its own test)
#include "../../support/InstalledWorld.hpp"
#include "outland/world/garden-houses/Houses.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>

using namespace outland;
using namespace world;
using namespace world::garden_houses;
using namespace world::physics;

namespace {
bool close(float a, float b) { return std::abs(a-b) < .002F; }

// Check in world space. The original approach includes paving that reaches
// across the veranda. Test from the pavement, not just inside an isolated GLB.
void check_lot(const WorldAsset& a, const VerdaRegion& region) {
    const float sign = a.rotation_y == 180 ? -1.F : 1.F;
    const auto point = [&](float x, float z) {
        return Vector3{a.position.x + sign*x, a.position.y, a.position.z + sign*z};
    };
    const auto visit = [&](float x, float z, float feet) {
        const auto p = point(x,z);
        const float floor = WorldCollision::ground_height(p,feet,region);
        if (WorldCollision::body_blocked(p,floor,region,.32F)) {
            std::fprintf(stderr,"Obstruction at %s (%.2f, %.2f) height %.2f\n",a.id.c_str(),x,z,floor);
            std::abort();
        }
        return floor;
    };
    float h = .15F;
    for (int i=0; i<=60; ++i) {
        const float next = visit(-2.41F,-14.35F+.18F*i,h);
        assert(std::abs(next-h) < .2F);
        h = next;
    }
    assert(close(h,.06F));
    for (int i=0; i<17; ++i) {
        h = visit(-2.85F,-2.F+(i+.5F)*.28F,h);
        assert(close(h,.06F+(i+1)*3.24F/17));
    }
    assert(close(visit(-2.85F,3.5F,h),3.3F));
    for (int i=16; i>=0; --i) {
        h = visit(-2.85F,-2.F+(i+.5F)*.28F,h);
        assert(close(h,.06F+(i+1)*3.24F/17));
    }
    assert(close(visit(-2.85F,-2.4F,h),.06F));
    assert(WorldCollision::body_blocked(point(-5.15F,-5.75F),.06F,region,.32F));
}

void check_models() {
    assert(!use_exterior(false,200*200));
    assert(!use_exterior(true,109*109));
    assert(use_exterior(true,110*110));
    for (const auto& style : styles) {
        const auto* near = MeshCollisionLibrary::get(style.furnished);
        const auto* far = MeshCollisionLibrary::get(style.exterior);
        assert(near && far && near != far);
        assert(far->triangles.size() <= 700 && far->mesh_knocked_out.size()==1);
        assert(close(near->source_min.x,far->source_min.x) && close(near->source_max.x,far->source_max.x));
        assert(close(near->source_min.y,far->source_min.y) && close(near->source_max.y,far->source_max.y));
        assert(close(near->source_min.z,far->source_min.z) && close(near->source_max.z,far->source_max.z));
        assert(installed(style.original)==nullptr && installed(style.exterior)==nullptr);
    }
}
}

int main() {
    SetTraceLogLevel(LOG_WARNING);
    MeshCollisionLibrary::add_root(".");
    check_models();
    VerdaRegion original(true), live(true);
    assert(creator::CreatorMapIO::load(original,"maps/verda_world.map"));
    std::map<std::string,WorldAsset> before;
    for (const auto& town : original.settlements())
        for (const auto& a : town.assets)
            if (a.model_path.starts_with("assets/verda/residential/houses/")) before.emplace(a.id,a);
    assert(test::load_installed_world(live,"."));
    assert(install(live)==0);
    int houses=0, outside=0, walks=0, drives=0;
    size_t old=0, full=0, distant=0;
    for (const auto& town : live.settlements()) for (const auto& a : town.assets) {
        if (a.model_path=="assets/sidewalks/porch.glb") ++walks;
        if (a.model_path=="assets/grade/drive.glb") ++drives;
        const auto* style = installed(a.model_path);
        if (!style) {
            if (before.contains(a.id)) {
                assert(before.at(a.id).model_path==a.model_path);
                ++outside;
            }
            continue;
        }
        const auto& prior = before.at(a.id);
        assert(prior.position.x>180 && prior.position.x<450 && std::abs(prior.position.z)<195);
        assert(saved_path(a.model_path)==prior.model_path && a.collision && a.purpose==prior.purpose);
        assert(close(a.position.x,prior.position.x) && close(a.position.z,prior.position.z));
        assert(close(a.position.y,prior.position.y) && close(a.rotation_y,prior.rotation_y));
        assert(close(a.size.x,prior.size.x) && close(a.size.y,prior.size.y) && close(a.size.z,prior.size.z));
        const auto* original_mesh = MeshCollisionLibrary::get(prior.model_path);
        assert(original_mesh);
        old += original_mesh->triangles.size();
        full += MeshCollisionLibrary::get(a.model_path)->triangles.size();
        distant += MeshCollisionLibrary::get(style->exterior)->triangles.size();
        check_lot(a,live);
        ++houses;
    }
    std::printf("%d houses, %d untouched, %d walks, %d drives. Nondegenerate mesh triangles %zu -> %zu / %zu distant\n",
                houses,outside,walks,drives,old,full,distant);
    assert(houses==72 && outside==5);
#ifdef OUTLAND_SIDEWALKS
    assert(walks==72);
#endif
#ifdef OUTLAND_GRADE
    assert(drives==72);
#endif
    assert(full*2<old && distant*7<old);
#ifdef OUTLAND_DEV_TOOLS
    // The user can save a playable map with the feature on and load it without the option.
    const auto file = std::filesystem::temp_directory_path() / ("orienta-" + std::to_string(
        std::filesystem::file_time_type::clock::now().time_since_epoch().count()) + ".map");
    assert(creator::CreatorMapIO::save(live,file.string()));
    VerdaRegion reloaded(true);
    const bool loaded = creator::CreatorMapIO::load(reloaded,file.string());
    std::filesystem::remove(file);
    assert(loaded);
    int restored=0;
    for (const auto& town : reloaded.settlements()) for (const auto& a : town.assets) {
        if (!before.contains(a.id)) continue;
        assert(before.at(a.id).model_path == a.model_path);
        ++restored;
    }
    assert(restored==77 && install(reloaded)==72);
#endif
}
