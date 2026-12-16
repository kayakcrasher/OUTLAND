#include "outland/creator/CreatorSession.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include <cassert>
#include <chrono>
#include <cmath>
#include "outland/world/terrain/TerrainEdits.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace outland;
int main() {
    const auto dir=std::filesystem::temp_directory_path()/"outland_builder_session_test";std::filesystem::remove_all(dir);
    const auto path=dir/"maps/verda_creator.map";world::VerdaRegion region;
    auto& settlements=region.editable_settlements();assert(!settlements.empty());
    settlements.front().id="builder_test";settlements.front().name="Authored world";
    world::Road road;road.start={10,0,20};road.end={30,1,40};road.width=7;settlements.front().roads.push_back(road);
    assert(!settlements.front().buildings.empty());const auto original=settlements.front().buildings.front().position;
    creator::CreatorSession session(path.string());
    assert(session.edit(region,[&]{region.editable_settlements().front().buildings.front().position={100.25F,2.5F,-300.75F};return true;}));
    assert(session.dirty());assert(session.undo(region));assert(region.settlements().front().buildings.front().position.x==original.x);
    assert(session.redo(region));assert(region.settlements().front().buildings.front().position.x==100.25F);
    assert(session.edit(region,[&]{region.editable_settlements().front().assets.clear();return true;}));
    session.update(.5F,region);assert(!std::filesystem::exists(path));session.update(.6F,region);assert(!session.dirty() && std::filesystem::exists(path));
    world::VerdaRegion restored;assert(creator::CreatorMapIO::load(restored,path.string()));
    assert(restored.settlements().size()==region.settlements().size());assert(restored.settlements().front().name=="Authored world");
    assert(restored.settlements().front().buildings.front().position.x==100.25F);assert(restored.settlements().front().assets.empty());
    assert(restored.settlements().front().roads.back().width==7 && restored.settlements().front().roads.back().end.y==1);
    assert(session.undo(region));assert(session.dirty());assert(session.save(region));assert(session.load(restored));
    assert(!session.undo(restored)); // Reload begins a fresh history, current map is preserved.
    assert(creator::CreatorMapIO::writable_path("/app","/phone")=="/phone/.local/share/outland/maps/verda_creator.map");
    assert(creator::CreatorMapIO::writable_path("/app")=="/app/maps/verda_creator.map");
    assert(creator::CreatorMapIO::writable_path("/app","/phone","/custom")=="/custom/maps/verda_creator.map");
    const auto invalid=dir/"invalid.map";{std::ofstream out(invalid);out<<"OUTLAND_CREATOR_MAP 4\nSETTLEMENT \"test\" \"Test\" 0 0 0 1 0 0 0\nROAD broken\n";}
    const auto before=restored.settlements().front().buildings.size();assert(!creator::CreatorMapIO::load(restored,invalid.string()));assert(restored.settlements().front().buildings.size()==before);
    std::filesystem::create_directory(dir/"destination_directory");creator::CreatorSession failure((dir/"destination_directory").string());
    assert(failure.edit(restored,[]{return true;}));assert(!failure.save(restored) && failure.dirty());assert(std::filesystem::is_directory(dir/"destination_directory"));
    // Export uses the same V6 serializer; the published map loads without DEV tools.
    assert(session.edit(region,[&]{region.editable_settlements().front().name="Published Verda";return true;}));
    assert(session.export_world(region) && !session.dirty());
    assert(session.export_path()==(dir/"exports/verda_world.map").string());
    world::VerdaRegion published;assert(creator::CreatorMapIO::load(published,session.export_path()));
    assert(published.settlements().front().name=="Published Verda");
    const auto application=dir/"app",working=dir/"repo",user=dir/"user";
    assert(creator::CreatorMapIO::startup_map(application.string(),"",user.string(),working.string()).empty());
    std::filesystem::create_directories(application/"maps");
    std::filesystem::copy_file(session.export_path(),application/"maps/verda_world.map");
    assert(creator::CreatorMapIO::startup_map(application.string(),"",user.string(),working.string())==(application/"maps/verda_world.map").string());
    std::filesystem::create_directories(working/"maps");
    std::filesystem::copy_file(session.export_path(),working/"maps/verda_world.map");
    assert(creator::CreatorMapIO::startup_map(application.string(),"",user.string(),working.string())==(working/"maps/verda_world.map").string());
    std::filesystem::create_directories(user/"maps");
    std::filesystem::copy_file(path,user/"maps/verda_creator.map");
    const auto shipped_time=std::filesystem::last_write_time(working/"maps/verda_world.map");
    std::filesystem::last_write_time(user/"maps/verda_creator.map",shipped_time+std::chrono::hours(1));
    assert(creator::CreatorMapIO::startup_map(application.string(),"",user.string(),working.string())==(user/"maps/verda_creator.map").string());
    // A personal map saved before the game's world was updated: the new world loads instead.
    std::filesystem::last_write_time(user/"maps/verda_creator.map",shipped_time-std::chrono::hours(24));
    assert(creator::CreatorMapIO::startup_map(application.string(),"",user.string(),working.string())==(working/"maps/verda_world.map").string());
    // An export failure does not destroy the personal save or an existing destination.
    std::filesystem::remove(session.export_path());std::filesystem::create_directory(session.export_path());
    assert(!session.export_world(region) && !session.dirty() && std::filesystem::exists(path));
    assert(std::filesystem::is_directory(session.export_path()));
    {
        // Publishing into a checkout: the world, without the cars the game parks at its markers.
        world::VerdaRegion world;
        world::WorldAsset parked;parked.id="vehicle_marker_test_sedan_1";parked.model_path="assets/verda/vehicles/runtime/sedan_body.glb";parked.vehicle.definition="sedan";
        world::WorldAsset placed=parked;placed.id="creator_vehicle_test_1";
        world.editable_settlements().front().assets.push_back(parked);world.editable_settlements().front().assets.push_back(placed);
        creator::CreatorSession publisher((dir/"publish_user/maps/verda_creator.map").string());
        const auto target=dir/"checkout/maps/verda_world.map";std::filesystem::create_directories(target.parent_path());
        publisher.set_publish_path(target.string());
        assert(publisher.export_world(world) && std::filesystem::exists(target));
        assert(publisher.status().starts_with("PUBLISHED"));
        world::VerdaRegion shared;assert(creator::CreatorMapIO::load(shared,target.string()));
        bool has_parked=false,has_placed=false;
        for(const auto& settlement:shared.settlements()) for(const auto& asset:settlement.assets) {has_parked|=asset.id==parked.id;has_placed|=asset.id==placed.id;}
        assert(!has_parked && has_placed);
        // The player's own save keeps every car where it was left.
        world::VerdaRegion own;assert(creator::CreatorMapIO::load(own,publisher.path()));
        has_parked=false;for(const auto& settlement:own.settlements()) for(const auto& asset:settlement.assets) has_parked|=asset.id==parked.id;
        assert(has_parked);
    }
    {
        // The land: brushes, paint, a road's bed, saved with the map and undone by the session.
        using world::terrain::TerrainEdits;using world::terrain::TerrainHeight;using world::terrain::Ground;
        TerrainEdits::replace({});
        const float before=TerrainHeight::sample(40,40);
        assert(TerrainEdits::raise(40,40,6,2));
        assert(std::fabs(TerrainHeight::sample(40,40)-(before+2))<.05F);          // full strength in the middle
        assert(std::fabs(TerrainHeight::sample(60,60)-TerrainHeight::generated(60,60))<1e-4F);   // untouched further off
        assert(TerrainEdits::paint(40,40,4,Ground::Sand) && !TerrainEdits::grassy(40,40) && TerrainEdits::grassy(80,80));
        Color c{};assert(TerrainEdits::colour_at(40,40,{0,0,0,255},c) && c.r==TerrainEdits::ground_colour(Ground::Sand).r);
        assert(TerrainEdits::flatten(40,40,6,before,1));
        assert(std::fabs(TerrainHeight::sample(40,40)-before)<.05F);
        // A road's bed runs straight between its ends.
        const Vector3 a{100,TerrainHeight::sample(100,100)+3,100},b{140,TerrainHeight::sample(140,100)-1,100};
        assert(TerrainEdits::grade(a,b,4,5));
        assert(std::fabs(TerrainHeight::sample(120,100)-(a.y+b.y)*.5F)<.05F);
        float x0,z0,x1,z1;assert(TerrainEdits::take_dirty(x0,z0,x1,z1) && x0<=100 && x1>=140);assert(!TerrainEdits::take_dirty(x0,z0,x1,z1));
        // Saved and loaded with the map; a map without TERRAIN brings the island back.
        world::VerdaRegion land;
        const auto map=dir/"terrain.map";
        assert(creator::CreatorMapIO::save(land,map.string()));
        const auto saved=TerrainEdits::cells();
        TerrainEdits::replace({});assert(TerrainEdits::empty());
        assert(creator::CreatorMapIO::load(land,map.string()));
        assert(TerrainEdits::cells().size()==saved.size() && std::fabs(TerrainHeight::sample(120,100)-(a.y+b.y)*.5F)<.05F);
        // Undo takes a whole stroke back, the land with it.
        creator::CreatorSession shaper((dir/"shaper/maps/verda_creator.map").string());
        shaper.begin_stroke(land);
        assert(TerrainEdits::raise(200,200,5,1) && TerrainEdits::raise(200,200,5,1));shaper.stroke_changed();
        assert(TerrainHeight::sample(200,200)>TerrainHeight::generated(200,200)+1.9F);
        assert(shaper.undo(land) && std::fabs(TerrainHeight::sample(200,200)-TerrainHeight::generated(200,200))<1e-4F);
        assert(shaper.redo(land) && TerrainHeight::sample(200,200)>TerrainHeight::generated(200,200)+1.9F);
        TerrainEdits::replace({});
    }
    std::filesystem::remove_all(dir);
    std::cout<<"[PASS] Full-world persistence, generated edits/deletions/roads, undo/redo, autosave, stable path and transactional failures\n";
}
