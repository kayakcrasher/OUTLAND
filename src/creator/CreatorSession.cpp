#include "outland/creator/CreatorSession.hpp"
#ifdef OUTLAND_DEV_TOOLS
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/creator/MapEdits.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
namespace outland::creator {
void CreatorSession::changed(){dirty_=true;quiet_=0;status_="Unsaved changes - autosaving";}
void CreatorSession::put(world::VerdaRegion& region,Snapshot snapshot) {
    region.editable_settlements()=std::move(snapshot.settlements);
    world::terrain::TerrainEdits::replace(std::move(snapshot.land));
}
void CreatorSession::begin_stroke(const world::VerdaRegion& region) {
    if(undo_.size()==16)undo_.erase(undo_.begin());
    undo_.push_back(take(region));redo_.clear();
}
bool CreatorSession::edit(world::VerdaRegion& region,const std::function<bool()>& operation) {
    auto before=take(region);
    if(!operation()){status_="No change - select an object or asset first";return false;}
    if(undo_.size()==16)undo_.erase(undo_.begin());
    undo_.push_back(std::move(before));redo_.clear();changed();return true;
}
bool CreatorSession::undo(world::VerdaRegion& region) {
    if(undo_.empty()){status_="Nothing to undo";return false;}
    redo_.push_back(take(region));put(region,std::move(undo_.back()));undo_.pop_back();changed();return true;
}
bool CreatorSession::redo(world::VerdaRegion& region) {
    if(redo_.empty()){status_="Nothing to redo";return false;}
    undo_.push_back(take(region));put(region,std::move(redo_.back()));redo_.pop_back();changed();return true;
}
bool CreatorSession::save(const world::VerdaRegion& region) {
    const bool result=CreatorMapIO::save(region,path_);
    if(result){dirty_=false;status_="SAVED - map restored next launch";}
    else status_="SAVE FAILED - edits kept in memory; try SAVE again";
    quiet_=0;return result;
}
std::string CreatorSession::export_path() const {
    return (std::filesystem::path(path_).parent_path().parent_path()/"exports/verda_world.map").string();
}
bool CreatorSession::write_edits(const world::VerdaRegion& region,int& count) {
    count=0;
    if(edits_base_.empty() || edits_path_.empty())return true;
    world::VerdaRegion base(true);
    world::terrain::TerrainEdits::Cells base_land;
    if(!map_edits::load_base(base,base_land,edits_base_))return false;
    const auto edits=map_edits::diff(base,base_land,region,world::terrain::TerrainEdits::cells());
    count=static_cast<int>(edits.size());
    if(edits_append_ && edits.empty())return true;
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::path(edits_path_).parent_path(),error);
    std::ofstream out(edits_path_,edits_append_ ? std::ios::app:std::ios::trunc);
    if(!out)return false;
    if(!edits_append_)
        out<<"# OUTLAND map edits from the builder: what changed from the world this game shipped with.\n"
           <<"# Send this file to be committed (it goes in the project's maps/verda_edits.txt).\n"
           <<"# One line each: add, remove, road, unroad, land. See docs/map-edits.md.\n";
    map_edits::write(out,edits);
    return static_cast<bool>(out);
}
bool CreatorSession::export_world(const world::VerdaRegion& region) {
    if(!save(region))return false;
    int count=0;
    if(!write_edits(region,count)) {status_="EDITS FAILED - could not write "+edits_path_;return false;}
    const std::string edits_note=edits_path_.empty() ? std::string{} : edits_append_
        ? " - "+std::to_string(count)+" new edits added to "+edits_path_
        : " - "+std::to_string(count)+" edits in "+std::filesystem::path(edits_path_).filename().string()+" (next to the game)";
    if(!CreatorMapIO::save(region,export_path(),false)) {
        status_="EXPORT FAILED - personal map is saved";return false;
    }
    if(!publish_path_.empty()) {
        if(!CreatorMapIO::save(region,publish_path_,false)) {status_="PUBLISH FAILED - exported to exports/ only";return false;}
        status_="PUBLISHED to the project's maps/verda_world.map"+edits_note;
        return true;
    }
    status_=edits_path_.empty() ? "EXPORTED - copy exports/verda_world.map into project maps/":"SAVED FOR THE PROJECT"+edits_note+" - send that file";
    return true;
}
bool CreatorSession::load(world::VerdaRegion& region) {
    if(dirty_ && !save(region))return false;
    if(!CreatorMapIO::load(region,path_)){status_="LOAD FAILED - current map kept";return false;}
    undo_.clear();redo_.clear();dirty_=false;status_="Saved map loaded";return true;
}
void CreatorSession::update(float dt,const world::VerdaRegion& region) {
    if(!dirty_ || !std::isfinite(dt) || dt<=0)return;
    quiet_+=dt;
    const float delay=status_.starts_with("SAVE FAILED") ? 5.0F:1.0F;
    if(quiet_>=delay)save(region);
}
}
#endif
