#include "outland/engine/render/ViewFrustum.hpp"
#include "outland/world/foliage/FoliageSystem.hpp"

#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/VerdaLayout.hpp"

#include <raylib.h>
#include <raymath.h>

#include <cmath>
#include <algorithm>
#include "outland/world/assets/VerdaGeometry.hpp"
#include "outland/world/assets/GroundSurface.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/Highways.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/terrain/TerrainEdits.hpp"
#include "outland/world/Ballparks.hpp"
#include "outland/world/Picolando.hpp"
#include <vector>

namespace outland::world::foliage {
namespace {
// Picolando's paved fronts (civic/pizzeria_forecourt.glb, placed at the bounds' centre): found once.
bool on_picolando_front(const VerdaRegion& region,float x,float z) {
    struct Front { Vector3 at; float c, s; };
    static const VerdaRegion* seen=nullptr;static std::vector<Front> fronts;
    if(seen!=&region) {
        seen=&region;fronts.clear();
        for(const auto& town:region.settlements())
            for(const auto& asset:town.assets)
                if(asset.model_path==picolando::forecourt)
                    fronts.push_back({asset.position,std::cos(asset.rotation_y*DEG2RAD),std::sin(asset.rotation_y*DEG2RAD)});
    }
    const float half_x=picolando::forecourt_half_x+.3F,half_z=(picolando::forecourt_z1-picolando::forecourt_z0)*.5F+.3F;
    for(const auto& f:fronts) {
        const float dx=x-f.at.x,dz=z-f.at.z;
        const float lx=dx*f.c-dz*f.s,lz=dx*f.s+dz*f.c;
        if(std::abs(lx)<half_x && std::abs(lz)<half_z) return true;
    }
    return false;
}
}


namespace {

constexpr float grass_spacing = 2.8F;

constexpr int grass_radius_cells = 25;

constexpr float maximum_draw_distance =
    grass_spacing *
    static_cast<float>(
        grass_radius_cells
    );

Color grass_color(
    const float variation
) {
    return {
        static_cast<unsigned char>(
            80.0F +
            variation * 30.0F
        ),
        static_cast<unsigned char>(
            130.0F +
            variation * 48.0F
        ),
        static_cast<unsigned char>(
            49.0F +
            variation * 24.0F
        ),
        255
    };
}

Color weed_color(
    const float variation
) {
    return {
        static_cast<unsigned char>(
            45.0F +
            variation * 22.0F
        ),
        static_cast<unsigned char>(
            117.0F +
            variation * 35.0F
        ),
        static_cast<unsigned char>(
            34.0F +
            variation * 18.0F
        ),
        255
    };
}

Color shrub_color(
    const float variation
) {
    return {
        static_cast<unsigned char>(
            49.0F +
            variation * 22.0F
        ),
        static_cast<unsigned char>(
            112.0F +
            variation * 32.0F
        ),
        static_cast<unsigned char>(
            31.0F +
            variation * 17.0F
        ),
        255
    };
}

} // namespace


FoliageSystem::FoliageSystem() = default;


float FoliageSystem::hash(
    const int x,
    const int z,
    const int salt
) {
    return assets::variation(x, z, salt);
}


void FoliageSystem::draw_grass_clump(
    const Vector3 position,
    const float height,
    const float width,
    const Color color
) {
    // Three bent, two-sided blades instead of a single green cross.
    for (int blade = 0; blade < 3; ++blade) {
        const float offset = (blade - 1) * width * 1.6F;
        const float h = height * (blade == 1 ? 1.0F : 0.73F);
        const Vector3 tip{position.x + offset + width * 1.5F,
                          position.y + h, position.z + offset};
        assets::draw_blade({position.x + offset - width, position.y, position.z + offset},
                          {position.x + offset + width, position.y, position.z + offset}, tip, color);
    }
}


void FoliageSystem::draw_weed(
    const Vector3 position,
    const float height,
    const Color color
) {
    /*
     * Three narrow blades make taller weeds
     * visibly different from ordinary grass.
     */

    draw_grass_clump(
        position,
        height,
        0.075F,
        color
    );

    draw_grass_clump(
        {
            position.x + 0.10F,
            position.y,
            position.z + 0.05F
        },
        height * 0.72F,
        0.06F,
        color
    );

    draw_grass_clump(
        {
            position.x - 0.08F,
            position.y,
            position.z - 0.07F
        },
        height * 0.85F,
        0.055F,
        color
    );
}


void FoliageSystem::draw_shrub(
    const Vector3 position,
    const float scale,
    const Color color
) {
    /*
     * Cheap stylized bush.
     *
     * Three overlapping spheres give us a
     * readable silhouette without a model.
     */

    DrawSphereEx(
        {
            position.x,
            position.y + 0.42F * scale,
            position.z
        },
        0.48F * scale,
        4, 6,
        color
    );

    DrawSphereEx(
        {
            position.x - 0.32F * scale,
            position.y + 0.31F * scale,
            position.z + 0.06F * scale
        },
        0.35F * scale,
        4, 6,
        color
    );

    DrawSphereEx(
        {
            position.x + 0.31F * scale,
            position.y + 0.34F * scale,
            position.z - 0.08F * scale
        },
        0.38F * scale,
        4, 6,
        color
    );
}


void FoliageSystem::draw_flower(
    const Vector3 position,
    const float height,
    const Color flower_color
) {
    const Vector3 flower_top{
        position.x,
        position.y + height,
        position.z
    };

    DrawLine3D(
        position,
        flower_top,
        Color{
            55,
            100,
            45,
            255
        }
    );

    DrawSphereEx(
        flower_top,
        0.055F,
        3, 5,
        flower_color
    );
}


void FoliageSystem::draw(
    const Vector3& camera_position,
    const VerdaRegion& region,
    const engine::ViewFrustum* view
) const {
    evaluations_=0;
    if(!std::isfinite(camera_position.x) || !std::isfinite(camera_position.z) ||
       std::abs(camera_position.x)>1e7F || std::abs(camera_position.z)>1e7F) return;
    std::size_t count=0;
    for(const auto& town:region.settlements()) count+=town.assets.size()+town.buildings.size()+town.roads.size();
    if(region_!=&region || coastal_!=region.coastal_layout() || object_count_!=count) invalidate();
    region_=&region;coastal_=region.coastal_layout();object_count_=count;
    const int camera_cell_x =
        static_cast<int>(
            std::floor(
                camera_position.x /
                grass_spacing
            )
        );

    const int camera_cell_z =
        static_cast<int>(
            std::floor(
                camera_position.z /
                grass_spacing
            )
        );

    // Nearest cells first; keep only the local footprint, including after teleporting.
    std::erase_if(cells_,[&](const auto& entry) {
        const int x=static_cast<std::int32_t>(entry.first>>32), z=static_cast<std::int32_t>(entry.first);
        return std::abs(x-camera_cell_x)>grass_radius_cells+1 || std::abs(z-camera_cell_z)>grass_radius_cells+1;
    });
    for(int ring=0;ring<=grass_radius_cells;++ring) {
        for(int dz=-ring;dz<=ring;++dz) for(int dx=-ring;dx<=ring;++dx) {
            if(std::max(std::abs(dx),std::abs(dz))!=ring) continue;
            const int cell_x =
                camera_cell_x + dx;

            const int cell_z =
                camera_cell_z + dz;

            const float density =
                hash(
                    cell_x,
                    cell_z,
                    1
                );

            if (density < 0.28F) {
                continue;
            }

            const float jitter_x =
                (
                    hash(
                        cell_x,
                        cell_z,
                        2
                    ) -
                    0.5F
                ) *
                grass_spacing *
                0.78F;

            const float jitter_z =
                (
                    hash(
                        cell_x,
                        cell_z,
                        3
                    ) -
                    0.5F
                ) *
                grass_spacing *
                0.78F;

            const float world_x =
                static_cast<float>(
                    cell_x
                ) *
                grass_spacing +
                jitter_x;

            const float world_z =
                static_cast<float>(
                    cell_z
                ) *
                grass_spacing +
                jitter_z;

            const float camera_dx =
                world_x -
                camera_position.x;

            const float camera_dz =
                world_z -
                camera_position.z;

            const float distance_squared =
                camera_dx * camera_dx +
                camera_dz * camera_dz;

            if (
                distance_squared >
                maximum_draw_distance *
                maximum_draw_distance
            ) {
                continue;
            }

            // Thin the outer rings deterministically, before expensive height sampling.
            if ((distance_squared > 40.0F * 40.0F && density < 0.55F) ||
                (distance_squared > 58.0F * 58.0F && density < 0.78F)) continue;
            const auto key=(static_cast<std::uint64_t>(static_cast<std::uint32_t>(cell_x))<<32)|static_cast<std::uint32_t>(cell_z);
            auto found=cells_.find(key);
            if(found==cells_.end()) {
                if(evaluations_>=evaluation_budget) continue;
                ++evaluations_;
                bool allowed=!physics::WorldCollision::blocked({world_x,0,world_z},region,.35F);
                if(allowed && (highways::paved_ground(world_x,world_z) || highways::network(region).on_apron(world_x,world_z))) allowed=false;   // a gore, a roundabout, a drive-in's apron
                if(allowed && region.coastal_layout() && (layout::on_quay(world_x,world_z) || layout::on_suda_quay(world_x,world_z))) allowed=false;   // the quays' stone and concrete
                if(allowed && !terrain::TerrainEdits::grassy(world_x,world_z)) allowed=false;   // painted bare in the builder
                if(allowed && on_picolando_front(region,world_x,world_z)) allowed=false;   // a pizzeria's paved front
                if(allowed && terrain::TerrainHeight::coastal_layout())   // a ballpark's mown field and its car park
                    for(const auto& park:ballpark::parks) if(ballpark::footprint_distance(park,world_x,world_z)<1) {allowed=false;break;}
                if(allowed) for(const auto& town:region.settlements()) {
                    // (Clear of a highway's gravel verge and a slip road's shoulders too.)
                    for(const auto& road:town.roads) {
                        const float margin=road.type==RoadType::Highway ? highways::verge+.5F : road.type==RoadType::Ramp ? 2.0F : road.type==RoadType::Roundabout ? 1.5F : .25F;
                        if(assets::on_road({world_x,0,world_z},road,margin)) {allowed=false;break;}
                    }
                    if(!allowed) break;
                }
                const float y=allowed ? terrain::TerrainHeight::sample(world_x,world_z)+.025F : 0;
                if(region.coastal_layout() && y<=layout::sea_level+4.5F && std::hypot(world_x,world_z)>1700) allowed=false;   // (the sea and the sand)
                found=cells_.emplace(key,Cell{y,allowed}).first;
            }
            if(!found->second.allowed) continue;
            const float world_y=found->second.y;
            if(view && !view->sphere({world_x,world_y+1,world_z},2.0F)) continue;

            const Vector3 position{
                world_x,
                world_y,
                world_z
            };

            // ---------------------------------------------
            // BASE GRASS
            // ---------------------------------------------

            const float grass_height =
                (0.24F +
                hash(
                    cell_x,
                    cell_z,
                    4
                ) *
                0.44F) * std::clamp((maximum_draw_distance - std::sqrt(distance_squared)) / 10.0F, 0.0F, 1.0F);

            const float grass_width =
                0.05F +
                hash(
                    cell_x,
                    cell_z,
                    5
                ) *
                0.065F;

            draw_grass_clump(
                position,
                grass_height,
                grass_width,
                grass_color(
                    hash(
                        cell_x,
                        cell_z,
                        6
                    )
                )
            );

            // ---------------------------------------------
            // TALL WEEDS
            //
            // Roughly one in seven populated cells.
            // ---------------------------------------------

            const float weed_chance =
                hash(
                    cell_x,
                    cell_z,
                    20
                );

            if (weed_chance > 0.86F && distance_squared < 38.0F * 38.0F) {
                draw_weed(
                    {
                        world_x + 0.20F,
                        world_y,
                        world_z - 0.12F
                    },
                    0.70F +
                    hash(
                        cell_x,
                        cell_z,
                        21
                    ) *
                    0.65F,
                    weed_color(
                        hash(
                            cell_x,
                            cell_z,
                            22
                        )
                    )
                );
            }

            // ---------------------------------------------
            // SHRUBS
            //
            // Much rarer and only rendered fairly close.
            // ---------------------------------------------

            const float shrub_chance =
                hash(
                    cell_x,
                    cell_z,
                    30
                );

            if (
                shrub_chance > 0.965F &&
                distance_squared <
                    48.0F * 48.0F
            ) {
                draw_shrub(
                    position,
                    0.70F +
                    hash(
                        cell_x,
                        cell_z,
                        31
                    ) *
                    0.65F,
                    shrub_color(
                        hash(
                            cell_x,
                            cell_z,
                            32
                        )
                    )
                );
            }

            // ---------------------------------------------
            // WILDFLOWERS
            // ---------------------------------------------

            const float flower_chance =
                hash(
                    cell_x,
                    cell_z,
                    40
                );

            if (
                flower_chance > 0.955F &&
                distance_squared <
                    38.0F * 38.0F
            ) {
                const float flower_type =
                    hash(
                        cell_x,
                        cell_z,
                        41
                    );

                Color flower_color{
                    235,
                    220,
                    95,
                    255
                };

                if (flower_type > 0.66F) {
                    flower_color = {
                        225,
                        225,
                        215,
                        255
                    };
                }
                else if (
                    flower_type > 0.33F
                ) {
                    flower_color = {
                        175,
                        120,
                        185,
                        255
                    };
                }

                draw_flower(
                    {
                        world_x - 0.15F,
                        world_y,
                        world_z + 0.12F
                    },
                    0.34F +
                    hash(
                        cell_x,
                        cell_z,
                        42
                    ) *
                    0.28F,
                    flower_color
                );
            }
        }
    }
}

} // namespace outland::world::foliage
