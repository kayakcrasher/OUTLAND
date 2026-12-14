#pragma once
#ifdef OUTLAND_DEV_TOOLS
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/terrain/TerrainEdits.hpp"
#include <functional>
#include <string>
#include <vector>
namespace outland::creator {
// World-edit history and durable saves are separate from UI/input/rendering.
class CreatorSession {
public:
    explicit CreatorSession(std::string path):path_(std::move(path)){}
    bool edit(world::VerdaRegion& region,const std::function<bool()>& operation);
    // A brush stroke on the land: one undo step for the whole stroke, taken as it begins;
    // stroke_changed() after each dab marks the map unsaved.
    void begin_stroke(const world::VerdaRegion& region);
    void stroke_changed(){changed();}
    bool undo(world::VerdaRegion& region);
    bool redo(world::VerdaRegion& region);
    bool save(const world::VerdaRegion& region);
    bool load(world::VerdaRegion& region);
    bool export_world(const world::VerdaRegion& region);
    std::string export_path() const;
    // Running from a source checkout: EXPORT also writes the project's maps/verda_world.map,
    // the world everybody's game starts from, ready to commit. Empty: no checkout found.
    void set_publish_path(std::string path) {publish_path_=std::move(path);}
    const std::string& publish_path() const {return publish_path_;}
    void update(float dt,const world::VerdaRegion& region);
    void runtime_changed(){changed();}
    bool dirty() const {return dirty_;}
    const std::string& status() const {return status_;}
    const std::string& path() const {return path_;}
private:
    struct Snapshot {std::vector<world::Settlement> settlements;world::terrain::TerrainEdits::Cells land;};
    static Snapshot take(const world::VerdaRegion& region){return {region.settlements(),world::terrain::TerrainEdits::cells()};}
    static void put(world::VerdaRegion& region,Snapshot snapshot);
    std::vector<Snapshot> undo_,redo_;
    std::string path_,publish_path_,status_{"Ready - changes autosave"};
    bool dirty_{false};float quiet_{0};
    void changed();
};
}
#endif
