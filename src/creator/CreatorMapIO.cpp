#ifdef OUTLAND_HOUSEWRIGHT
#include "outland/world/housewright/Buildings.hpp"
#endif
#ifdef OUTLAND_ESPERA_TOWER
#include "outland/world/espera-tower/Tower.hpp"
#endif
#include "outland/creator/CreatorMapIO.hpp"
#ifdef OUTLAND_GARDEN_HOUSES
#include "outland/world/garden-houses/Houses.hpp"
#endif

#include "outland/world/Building.hpp"
#include "outland/world/GameplayMarker.hpp"
#include "outland/world/Settlement.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/WorldAsset.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <unordered_set>
#include <limits>
#include <cmath>
#include <algorithm>
#include "outland/world/terrain/TerrainEdits.hpp"

namespace outland::creator {

namespace {

constexpr std::string_view magic =
    "OUTLAND_CREATOR_MAP";

constexpr int version = 8; // 7: PURPOSE records (authored building purposes); 8: TERRAIN (the builder's land edits)

constexpr std::string_view creator_prefix =
    "creator_";

constexpr std::string_view creator_building_prefix =
    "creator_building_";

constexpr std::string_view creator_marker_prefix =
    "creator_marker_";

bool is_creator_asset(
    const world::WorldAsset& asset
) {
    return asset.id.starts_with(
        creator_prefix
    );
}

bool is_creator_building(
    const world::Building& building
) {
    return building.id.starts_with(
        creator_building_prefix
    );
}

bool is_creator_marker(
    const world::GameplayMarker& marker
) {
    return marker.id.starts_with(
        creator_marker_prefix
    );
}

} // namespace

std::string CreatorMapIO::writable_path(const std::string& application_directory,const std::string& home,const std::string& override_directory) {
    namespace fs=std::filesystem;
    const fs::path root=!override_directory.empty() ? fs::path(override_directory) :
        !home.empty() ? fs::path(home)/".local/share/outland" : fs::path(application_directory);
    return (root/"maps/verda_creator.map").string();
}
std::string CreatorMapIO::startup_map(const std::string& application_directory,const std::string& home,const std::string& override_directory,const std::string& working_directory) {
    namespace fs=std::filesystem;
    std::error_code error;
    const fs::path personal=writable_path(application_directory,home,override_directory);
    fs::path shipped;
    for(const auto& path:{fs::path(working_directory)/"maps/verda_world.map",fs::path(application_directory)/"maps/verda_world.map"})
        if(fs::is_regular_file(path,error)) {shipped=path;break;}
    // The player's own map (saved from the builder) wins - unless the game's world is newer: a map
    // saved from an older build is an old Verda (its roads over today's land, none of the new
    // buildings), so after an update the new world loads. (The old map stays where it was.)
    if(fs::is_regular_file(personal,error)) {
        if(shipped.empty())return personal.string();
        const auto mine=fs::last_write_time(personal,error);
        const bool readable=!error;
        const auto theirs=fs::last_write_time(shipped,error);
        if(!readable || error || mine>=theirs)return personal.string();
    }
    if(!shipped.empty())return shipped.string();
    for(const auto& path:{fs::path(working_directory)/"maps/verda_creator.map",fs::path(application_directory)/"maps/verda_creator.map"})
        if(fs::is_regular_file(path,error))return path.string();
    return {};
}
#ifdef OUTLAND_DEV_TOOLS
bool CreatorMapIO::save(
    const world::VerdaRegion& region,
    const std::string& path,
    const bool runtime_vehicles
) {
    // The cars the game parks at its spawn markers (and where they were left) are a
    // player's, not the world's: a published map leaves them for each game to spawn.
    const auto marker_vehicle=[](const world::WorldAsset& asset){return !asset.vehicle.definition.empty() && asset.id.starts_with("vehicle_marker_");};
    namespace fs = std::filesystem;

    if (path.empty()) {
        return false;
    }

    const fs::path final_path(path);
    const fs::path temp_path =
        final_path.string() + ".tmp";

    if (
        final_path.has_parent_path() &&
        !final_path.parent_path().empty()
    ) {
        std::error_code directory_error;

        fs::create_directories(
            final_path.parent_path(),
            directory_error
        );

        if (directory_error) {
            return false;
        }
    }

    std::ofstream output(
        temp_path,
        std::ios::trunc
    );

    if (!output) {
        return false;
    }

    output << std::setprecision(std::numeric_limits<float>::max_digits10);
    output
        << magic
        << ' '
        << version
        << '\n';
    output << "GEOGRAPHY " << (region.coastal_layout()?1:0) << '\n';

    for (
        const world::Settlement& settlement :
        region.settlements()
    ) {
        output << "SETTLEMENT " << std::quoted(settlement.id) << ' ' << std::quoted(settlement.name)
            << ' ' << settlement.center.x << ' ' << settlement.center.y << ' ' << settlement.center.z
            << ' ' << static_cast<int>(settlement.state) << ' ' << settlement.survivors
            << ' ' << settlement.hostiles << ' ' << settlement.infected << '\n';
        for(const auto& road:settlement.roads)
            output << "ROAD " << road.start.x << ' ' << road.start.y << ' ' << road.start.z << ' '
                << road.end.x << ' ' << road.end.y << ' ' << road.end.z << ' '
                << road.width << ' ' << static_cast<int>(road.type) << '\n';
        // ----------------------------------------------------
        // CREATOR BUILDINGS
        // ----------------------------------------------------

        for (
            const world::Building& building :
            settlement.buildings
        ) {

            output
                << "BUILDING "
                << std::quoted(building.id) << ' '
                << static_cast<int>(
                    building.style
                ) << ' '

                << building.position.x << ' '
                << building.position.y << ' '
                << building.position.z << ' '

                << building.size.x << ' '
                << building.size.y << ' '
                << building.size.z << ' '

                << building.rotation_y << ' '

                << static_cast<int>(
                    building.wall_color.r
                ) << ' '
                << static_cast<int>(
                    building.wall_color.g
                ) << ' '
                << static_cast<int>(
                    building.wall_color.b
                ) << ' '
                << static_cast<int>(
                    building.wall_color.a
                ) << ' '

                << static_cast<int>(
                    building.roof_color.r
                ) << ' '
                << static_cast<int>(
                    building.roof_color.g
                ) << ' '
                << static_cast<int>(
                    building.roof_color.b
                ) << ' '
                << static_cast<int>(
                    building.roof_color.a
                ) << ' '

                << static_cast<int>(
                    building.enterable
                )

                << '\n';
        }

        // ----------------------------------------------------
        // CREATOR WORLD ASSETS
        // ----------------------------------------------------

        for (
            const world::WorldAsset& asset :
            settlement.assets
        ) {
#ifdef OUTLAND_ESPERA_TOWER
            if (asset.id==world::espera_tower::id && asset.model_path==world::espera_tower::model) continue;
#endif
            if(!runtime_vehicles && marker_vehicle(asset)) continue;

            output
                << "ASSET "
                << std::quoted(asset.id) << ' '
                << static_cast<int>(
                    asset.type
                ) << ' '
                << std::quoted(
#ifdef OUTLAND_HOUSEWRIGHT
                    world::housewright::saved_path(
#endif
#ifdef OUTLAND_GARDEN_HOUSES
                    world::garden_houses::saved_path(asset.model_path)
#else
                    asset.model_path
#endif
#ifdef OUTLAND_HOUSEWRIGHT
                    )
#endif
                ) << ' '

                << asset.position.x << ' '
                << asset.position.y << ' '
                << asset.position.z << ' '

                << asset.size.x << ' '
                << asset.size.y << ' '
                << asset.size.z << ' '

                << asset.rotation_y << ' '

                << static_cast<int>(
                    asset.primary_color.r
                ) << ' '
                << static_cast<int>(
                    asset.primary_color.g
                ) << ' '
                << static_cast<int>(
                    asset.primary_color.b
                ) << ' '
                << static_cast<int>(
                    asset.primary_color.a
                ) << ' '

                << static_cast<int>(
                    asset.secondary_color.r
                ) << ' '
                << static_cast<int>(
                    asset.secondary_color.g
                ) << ' '
                << static_cast<int>(
                    asset.secondary_color.b
                ) << ' '
                << static_cast<int>(
                    asset.secondary_color.a
                ) << ' '

                << static_cast<int>(
                    asset.collision
                )

                << '\n';
        }

        for(const auto& asset:settlement.assets) if(!asset.vehicle.definition.empty() && (runtime_vehicles || !marker_vehicle(asset))) {
            const auto& v=asset.vehicle;
            output<<"VEHICLE_STATE "<<std::quoted(asset.id)<<' '<<std::quoted(v.definition)<<' '<<std::quoted(v.marker)<<' '
                <<v.home.x<<' '<<v.home.y<<' '<<v.home.z<<' '<<v.home_yaw<<' '<<v.health<<' '<<v.engine<<' '<<v.fuel<<' '<<v.enabled<<' '<<v.destroyed;
            for(float tire:v.tires)output<<' '<<tire;
            output<<'\n';
        }

        // ----------------------------------------------------
        // CREATOR GAMEPLAY MARKERS
        // ----------------------------------------------------

        for (
            const world::GameplayMarker& marker :
            settlement.gameplay_markers
        ) {

            output
                << "MARKER "
                << std::quoted(marker.id) << ' '
                << static_cast<int>(
                    marker.type
                ) << ' '

                << marker.position.x << ' '
                << marker.position.y << ' '
                << marker.position.z << ' '

                << marker.size.x << ' '
                << marker.size.y << ' '
                << marker.size.z << ' '

                << marker.rotation_y << ' '

                << static_cast<int>(
                    marker.enabled
                )

                << '\n';
        }

        // Authored purposes, after everything they name in this settlement.
        const auto purpose=[&](const std::string& id,world::BuildingPurpose value) {
            if(value!=world::BuildingPurpose::Auto) output<<"PURPOSE "<<std::quoted(id)<<' '<<static_cast<int>(value)<<'\n';
        };
        for(const auto& building:settlement.buildings) purpose(building.id,building.purpose);
        for(const auto& asset:settlement.assets) purpose(asset.id,asset.purpose);
        for(const auto& marker:settlement.gameplay_markers) purpose(marker.id,marker.purpose);
    }

    // The land: each touched 2 m grid point, its rise and its paint (sorted, so files diff well).
    {
        std::vector<std::pair<world::terrain::TerrainEdits::Key,world::terrain::TerrainCell>> land(
            world::terrain::TerrainEdits::cells().begin(),world::terrain::TerrainEdits::cells().end());
        std::sort(land.begin(),land.end(),[](const auto& a,const auto& b){return a.first<b.first;});
        for(const auto& [k,cell]:land)
            output<<"TERRAIN "<<world::terrain::TerrainEdits::key_x(k)<<' '<<world::terrain::TerrainEdits::key_z(k)<<' '
                  <<cell.raise<<' '<<static_cast<int>(cell.ground)<<'\n';
    }

    output.flush();

    if (!output) {
        output.close();

        std::error_code remove_error;

        fs::remove(
            temp_path,
            remove_error
        );

        return false;
    }

    output.close();
    if(!output) {std::error_code cleanup;fs::remove(temp_path,cleanup);return false;}

    std::error_code rename_error;

    fs::rename(
        temp_path,
        final_path,
        rename_error
    );

    if (!rename_error) {
        return true;
    }

    std::error_code cleanup_error;
    fs::remove(temp_path,cleanup_error);
    return false; // Keep the previous good destination intact.
}

#endif

bool CreatorMapIO::load(
    world::VerdaRegion& region,
    const std::string& path
) {
    if (path.empty()) {
        return false;
    }

    std::ifstream input(path);

    if (!input) {
        return false;
    }

    std::string file_magic;
    int file_version = 0;

    input
        >> file_magic
        >> file_version;

    if (
        file_magic != magic ||
        (file_version < 3 || file_version > version)
    ) {
        return false;
    }

    std::vector<world::Building>
        loaded_buildings;

    std::vector<world::WorldAsset>
        loaded_assets;

    std::vector<world::GameplayMarker>
        loaded_markers;

    std::vector<world::Settlement> snapshot;
    std::unordered_set<std::string> settlement_ids;
    const bool full_snapshot=file_version>=4;
    bool coastal_layout=false;
    if(file_version>=5) {
        std::string geography;int flag=-1;
        if(!(input>>geography>>flag) || geography!="GEOGRAPHY" || (flag!=0 && flag!=1)) return false;
        coastal_layout=flag==1;
    }
    std::string record;
    world::terrain::TerrainEdits::Cells land;

    while (input >> record) {
        if(file_version>=8 && full_snapshot && record=="TERRAIN") {
            int x=0,z=0,ground=0;float raise=0;
            input>>x>>z>>raise>>ground;
            if(!input || !std::isfinite(raise) || std::abs(raise)>500 || ground<0 || ground>=world::terrain::ground_count) return false;
            land[world::terrain::TerrainEdits::key(x,z)]={raise,static_cast<world::terrain::Ground>(ground)};
            continue;
        }
        if(full_snapshot && record=="SETTLEMENT") {
            world::Settlement settlement;int state=0;
            input >> std::quoted(settlement.id) >> std::quoted(settlement.name)
                >> settlement.center.x >> settlement.center.y >> settlement.center.z >> state
                >> settlement.survivors >> settlement.hostiles >> settlement.infected;
            if(!input || settlement.id.empty() || !settlement_ids.insert(settlement.id).second || state<0 || state>5) return false;
            settlement.state=static_cast<world::SettlementState>(state);
            snapshot.push_back(std::move(settlement));continue;
        }
        if(full_snapshot && snapshot.empty()) return false;
        if(file_version>=6 && record=="VEHICLE_STATE") {
            std::string id;world::VehiclePlacementState state;int enabled=0,destroyed=0;
            input>>std::quoted(id)>>std::quoted(state.definition)>>std::quoted(state.marker)>>state.home.x>>state.home.y>>state.home.z>>state.home_yaw>>state.health>>state.engine>>state.fuel>>enabled>>destroyed;
            for(auto& tire:state.tires)input>>tire;
            const float values[]{state.home.x,state.home.y,state.home.z,state.home_yaw,state.health,state.engine,state.fuel,state.tires[0],state.tires[1],state.tires[2],state.tires[3]};
            for(float value:values)if(!std::isfinite(value))return false;
            if(!input||state.definition.empty()||state.definition.size()>80||state.health<0||state.health>100||state.engine<0||state.engine>100||state.fuel<0||state.fuel>1||(enabled!=0&&enabled!=1)||(destroyed!=0&&destroyed!=1))return false;
            for(float tire:state.tires)if(tire<0||tire>100)return false;
            auto& assets=snapshot.back().assets;auto found=std::find_if(assets.begin(),assets.end(),[&](const auto& asset){return asset.id==id;});
            if(found==assets.end()||!found->vehicle.definition.empty())return false;
            state.enabled=enabled;state.destroyed=destroyed;found->vehicle=std::move(state);continue;
        }
        if(file_version>=7 && full_snapshot && record=="PURPOSE") {
            std::string id;int value=-1;
            input>>std::quoted(id)>>value;
            if(!input || !world::valid_building_purpose(value)) return false;
            const auto purpose=static_cast<world::BuildingPurpose>(value);
            auto& settlement=snapshot.back();
            bool found=false;
            for(auto& building:settlement.buildings) if(building.id==id) {building.purpose=purpose;found=true;break;}
            if(!found) for(auto& asset:settlement.assets) if(asset.id==id) {asset.purpose=purpose;found=true;break;}
            if(!found) for(auto& marker:settlement.gameplay_markers) if(marker.id==id) {marker.purpose=purpose;found=true;break;}
            if(!found) return false;
            continue;
        }
        if(full_snapshot && record=="ROAD") {
            world::Road road;int type=0;
            input >> road.start.x >> road.start.y >> road.start.z >> road.end.x >> road.end.y >> road.end.z >> road.width >> type;
            if(!input || road.width<=0 || type<0 || type>static_cast<int>(world::RoadType::Roundabout)) return false;
            road.type=static_cast<world::RoadType>(type);snapshot.back().roads.push_back(road);continue;
        }
        // ----------------------------------------------------
        // BUILDING
        // ----------------------------------------------------

        if (record == "BUILDING") {
            world::Building building;

            int style_value = 0;
            int enterable_value = 0;

            int wall_r = 0;
            int wall_g = 0;
            int wall_b = 0;
            int wall_a = 0;

            int roof_r = 0;
            int roof_g = 0;
            int roof_b = 0;
            int roof_a = 0;

            input
                >> std::quoted(building.id)
                >> style_value

                >> building.position.x
                >> building.position.y
                >> building.position.z

                >> building.size.x
                >> building.size.y
                >> building.size.z

                >> building.rotation_y

                >> wall_r
                >> wall_g
                >> wall_b
                >> wall_a

                >> roof_r
                >> roof_g
                >> roof_b
                >> roof_a

                >> enterable_value;

            if (!input) {
                return false;
            }

            if (
                !full_snapshot && !building.id.starts_with(
                    creator_building_prefix
                )
            ) {
                return false;
            }

            building.style =
                static_cast<world::BuildingStyle>(
                    style_value
                );

            building.wall_color = Color{
                static_cast<unsigned char>(wall_r),
                static_cast<unsigned char>(wall_g),
                static_cast<unsigned char>(wall_b),
                static_cast<unsigned char>(wall_a)
            };

            building.roof_color = Color{
                static_cast<unsigned char>(roof_r),
                static_cast<unsigned char>(roof_g),
                static_cast<unsigned char>(roof_b),
                static_cast<unsigned char>(roof_a)
            };

            building.enterable =
                enterable_value != 0;

            if(full_snapshot) snapshot.back().buildings.push_back(std::move(building));
            else loaded_buildings.push_back(std::move(building));

            continue;
        }

        // ----------------------------------------------------
        // WORLD ASSET
        // ----------------------------------------------------

        if (record == "ASSET") {
            world::WorldAsset asset;

            int type_value = 0;
            int collision_value = 0;

            int primary_r = 0;
            int primary_g = 0;
            int primary_b = 0;
            int primary_a = 0;

            int secondary_r = 0;
            int secondary_g = 0;
            int secondary_b = 0;
            int secondary_a = 0;

            input
                >> std::quoted(asset.id)
                >> type_value
                >> std::quoted(
                    asset.model_path
                )

                >> asset.position.x
                >> asset.position.y
                >> asset.position.z

                >> asset.size.x
                >> asset.size.y
                >> asset.size.z

                >> asset.rotation_y

                >> primary_r
                >> primary_g
                >> primary_b
                >> primary_a

                >> secondary_r
                >> secondary_g
                >> secondary_b
                >> secondary_a

                >> collision_value;

            if (!input) {
                return false;
            }

            if (
                !full_snapshot && !asset.id.starts_with(
                    creator_prefix
                )
            ) {
                return false;
            }

            asset.type =
                static_cast<world::AssetType>(
                    type_value
                );

            asset.primary_color = Color{
                static_cast<unsigned char>(
                    primary_r
                ),
                static_cast<unsigned char>(
                    primary_g
                ),
                static_cast<unsigned char>(
                    primary_b
                ),
                static_cast<unsigned char>(
                    primary_a
                )
            };

            asset.secondary_color = Color{
                static_cast<unsigned char>(
                    secondary_r
                ),
                static_cast<unsigned char>(
                    secondary_g
                ),
                static_cast<unsigned char>(
                    secondary_b
                ),
                static_cast<unsigned char>(
                    secondary_a
                )
            };

            asset.collision =
                collision_value != 0;

            if(full_snapshot) snapshot.back().assets.push_back(std::move(asset));
            else loaded_assets.push_back(std::move(asset));

            continue;
        }

        // ----------------------------------------------------
        // GAMEPLAY MARKER
        // ----------------------------------------------------

        if (record == "MARKER") {
            world::GameplayMarker marker;

            int type_value = 0;
            int enabled_value = 0;

            input
                >> std::quoted(marker.id)
                >> type_value

                >> marker.position.x
                >> marker.position.y
                >> marker.position.z

                >> marker.size.x
                >> marker.size.y
                >> marker.size.z

                >> marker.rotation_y

                >> enabled_value;

            if (!input) {
                return false;
            }

            if (
                !full_snapshot && !marker.id.starts_with(
                    creator_marker_prefix
                )
            ) {
                return false;
            }

            if(type_value<0 || type_value>static_cast<int>(world::GameplayMarkerType::BuildingPurpose)) return false;
            marker.type =
                static_cast<world::GameplayMarkerType>(
                    type_value
                );

            marker.enabled =
                enabled_value != 0;

            if(full_snapshot) snapshot.back().gameplay_markers.push_back(std::move(marker));
            else loaded_markers.push_back(std::move(marker));

            continue;
        }

        // Unknown record: keep the current world unchanged.
        return false;
    }

    /*
     * Parsing succeeded completely.
     * Only now mutate the live world.
     */
    if(full_snapshot) {
        if(snapshot.empty()) return false;
        region.settlements_.resize(snapshot.size());
        for(std::size_t i=0;i<snapshot.size();++i)region.settlements_[i]=std::move(snapshot[i]);
        region.coastal_layout_=coastal_layout;
        world::terrain::TerrainHeight::set_coastal_layout(coastal_layout);
        world::terrain::TerrainEdits::replace(std::move(land));   // a map without TERRAIN has the island as generated
        return true;
    }
    auto& settlements =
        region.settlements_;

    if (
        settlements.empty() &&
        (
            !loaded_buildings.empty() ||
            !loaded_assets.empty() ||
            !loaded_markers.empty()
        )
    ) {
        return false;
    }

    for (
        world::Settlement& settlement :
        settlements
    ) {
        std::erase_if(
            settlement.buildings,
            [](const world::Building& building) {
                return is_creator_building(
                    building
                );
            }
        );

        std::erase_if(
            settlement.assets,
            [](const world::WorldAsset& asset) {
                return is_creator_asset(
                    asset
                );
            }
        );

        std::erase_if(
            settlement.gameplay_markers,
            [](const world::GameplayMarker& marker) {
                return is_creator_marker(
                    marker
                );
            }
        );
    }

    if (settlements.empty()) {
        return true;
    }

    world::Settlement& destination =
        settlements.front();

    for (
        world::Building& building :
        loaded_buildings
    ) {
        destination.buildings.push_back(
            std::move(building)
        );
    }

    for (
        world::WorldAsset& asset :
        loaded_assets
    ) {
        destination.assets.push_back(
            std::move(asset)
        );
    }

    for (
        world::GameplayMarker& marker :
        loaded_markers
    ) {
        destination.gameplay_markers.push_back(
            std::move(marker)
        );
    }

    return true;
}

} // namespace outland::creator
