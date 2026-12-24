#ifdef OUTLAND_QUAY
#include "outland/world/quay/Profile.hpp"
#endif
#ifdef OUTLAND_GRADE
#include "outland/world/grade/Grade.hpp"
#endif
#ifdef OUTLAND_DRIVEWAYS
#include "outland/world/driveways/Driveways.hpp"
#endif
#include "outland/world/terrain/TerrainHeight.hpp"
#ifdef OUTLAND_COAST
#include "outland/world/coast/Coast.hpp"
#include "outland/world/kabo/Kabo.hpp"
#include "outland/world/insulo/Insulo.hpp"
#endif
#include "outland/world/terrain/TerrainEdits.hpp"
#include "outland/world/Highways.hpp"

#include <cmath>
#include <vector>
#include <algorithm>
#include <string_view>
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/Ranches.hpp"
#include "outland/world/Ballparks.hpp"
#include "outland/world/MountainRoad.hpp"
#include "outland/world/SovagejoCounty.hpp"
#ifdef OUTLAND_HIGHLANDS
#include "outland/world/highlands/Tracks.hpp"
#endif
#ifdef OUTLAND_FORA_HAVENO
#include "outland/world/fora_haveno/Town.hpp"
#endif
#include "outland/world/Backroads.hpp"
#include "outland/world/NorthQuarter.hpp"

namespace outland::world::terrain {

namespace {
bool coastal_enabled = false;
float smooth(float value) { value=std::clamp(value,0.0F,1.0F); return value*value*(3-2*value); }

/*
 * Deterministic pseudo-noise.
 *
 * No random state.
 * No external noise library.
 * Same coordinates always produce
 * the same Verdan landscape.
 */
float pseudo_noise(
    const float x,
    const float z
) {
    const float a =
        std::sin(
            x * 0.0173F +
            z * 0.0117F
        );

    const float b =
        std::sin(
            x * 0.0091F -
            z * 0.0153F +
            1.73F
        );

    const float c =
        std::cos(
            x * 0.0237F +
            z * 0.0191F +
            0.81F
        );

    return (
        a +
        b * 0.65F +
        c * 0.35F
    ) / 2.0F;
}

/*
 * Creates broad ridge-like terrain rather
 * than perfectly rounded sine-wave hills.
 */
float ridge_noise(
    const float x,
    const float z
) {
    const float n =
        pseudo_noise(
            x,
            z
        );

    return
        1.0F -
        std::fabs(n);
}

} // namespace


void TerrainHeight::set_coastal_layout(bool enabled) { coastal_enabled=enabled; }
bool TerrainHeight::coastal_layout() { return coastal_enabled; }

float TerrainHeight::large_hills(
    const float x,
    const float z
) {
    /*
     * Broad geography.
     *
     * These features should be visible
     * hundreds of meters away.
     */

    const float ridge_a =
        ridge_noise(
            x * 0.55F,
            z * 0.55F
        );

    const float ridge_b =
        ridge_noise(
            x * 0.31F + 240.0F,
            z * 0.31F - 170.0F
        );

    const float valley =
        std::sin(
            x * 0.0032F +
            z * 0.0021F
        );

    return
        ridge_a * 15.0F +
        ridge_b * 8.0F +
        valley * 5.0F -
        13.0F;
}


float TerrainHeight::rolling_ground(
    const float x,
    const float z
) {
    /*
     * Medium-scale countryside.
     */

    const float rolling_a =
        pseudo_noise(
            x * 1.4F,
            z * 1.4F
        );

    const float rolling_b =
        pseudo_noise(
            x * 2.3F + 91.0F,
            z * 2.3F - 47.0F
        );

    return
        rolling_a * 4.5F +
        rolling_b * 2.0F;
}


float TerrainHeight::small_variation(
    const float x,
    const float z
) {
    /*
     * Small terrain imperfections.
     *
     * Kept deliberately subtle because
     * excessive amplitude here would make
     * roads/buildings painful later.
     */

    const float detail =
        pseudo_noise(
            x * 5.5F,
            z * 5.5F
        );

    return
        detail * 0.75F;
}


float TerrainHeight::unbedded(
    const float world_x,
    const float world_z
) {
    // The land, then cut and filled to the highways' roadbeds (world/Highways.hpp).
    const float land = unpaved(world_x, world_z);
    return coastal_enabled ? highways::graded(world_x, world_z, land, &TerrainHeight::unpaved, &TerrainHeight::pad_weight) : land;
}

float TerrainHeight::sample(
    const float world_x,
    const float world_z
) {
    // The builder's edits ride on top of everything the island generates.
    return generated(world_x, world_z) + TerrainEdits::raise_at(world_x, world_z);
}

float TerrainHeight::generated(
    const float world_x,
    const float world_z
) {
#ifdef OUTLAND_DRIVEWAYS
    // The freight yards' lots and driveways, between the highways' roadbeds and the yards' pads.
    if (coastal_enabled) return driveways::graded(world_x, world_z, &TerrainHeight::bedded);
#endif
    return bedded(world_x, world_z);
}

float TerrainHeight::bedded(
    const float world_x,
    const float world_z
) {
    float land = unpaved(world_x, world_z);
    if (!coastal_enabled) return land;
    // Each ballpark's bed (world/Ballparks.hpp): just under the park's ground beneath it, up to the
    // ground at its edge, and back to the lie of the land round it. Shaped before the highways'
    // roadbeds are graded, so a highway passing close keeps its own profile and meets the bed.
    for (const auto& park:ballpark::parks) {
        const float d=ballpark::footprint_distance(park,world_x,world_z);
        if (d>=ballpark::bed_rise+ballpark::bed_band) continue;
        const float ground=unpaved(park.centre.x,park.centre.z);
        if (d<=0) land=ground-ballpark::bed_sink;
        else if (d<ballpark::bed_rise) land=ground-ballpark::bed_sink*(1-d/ballpark::bed_rise);
        else {
            const float blend=smooth((d-ballpark::bed_rise)/ballpark::bed_band);
            land=ground*(1-blend)+land*blend;
        }
        break;
    }
    const float bed=highways::graded(world_x, world_z, land, &TerrainHeight::unpaved, &TerrainHeight::pad_weight);
#ifdef OUTLAND_GRADE
    return grade::finish(world_x,world_z,bed);
#else
    return bed;
#endif
}

// Mirrors the pads in unpaved() below: 1 on a pad's level ground, easing to 0 across its edge.
float TerrainHeight::pad_weight(
    const float world_x,
    const float world_z
) {
    const float distance = std::hypot(world_x, world_z);
    const float suburb=std::hypot(std::max({layout::suburb_near-std::abs(world_x),std::abs(world_x)-layout::suburb_far,0.0F}),
                                  std::max(std::abs(world_z)-layout::suburb_half,0.0F));
    float weight = 1 - smooth(std::min({distance-layout::capital_flat_radius,suburb,layout::downtown_outside(world_x,world_z),
                                        layout::freight_outside(world_x,world_z),north::corridor_outside(world_x,world_z),
                                        layout::garden_outside(world_x,world_z),layout::east_blocks_outside(world_x,world_z),
                                        layout::verdan_outside(world_x,world_z)})/80.0F);
    const auto pad=[&](float cx,float cz,float flat,float band) {
        const float d=std::hypot(world_x-cx,world_z-cz);
        if(d<flat+band) weight=std::max(weight,1-smooth((d-flat)/band));
    };
    for (std::size_t i=1;i<layout::sites.size();++i) {
        const auto c=layout::sites[i].center;
        pad(c.x,c.z,layout::sites[i].id=="port_luma"?layout::port_flat_radius:layout::sites[i].id=="west_roka"?layout::roka_flat_radius:layout::town_flat_radius,65);
    }
    pad(layout::sovagejo_center.x,layout::sovagejo_center.z,layout::sovagejo_flat_radius,60);
    for (const auto& hamlet:layout::hamlets) pad(hamlet.center.x,hamlet.center.z,layout::hamlet_flat_radius,60);
    for (const auto& ranch:ranches::ranches) {
        const auto c=ranches::Frame(ranch.gate,ranch.up_track).at(ranches::pad_centre);
        pad(c.x,c.z,ranches::pad_radius,ranches::pad_blend);
    }
    const auto c=ranches::Frame(ranches::stockyard_gate,ranches::stockyard_up).at(ranches::stockyard_pad_centre);
    pad(c.x,c.z,ranches::stockyard_pad_radius,40);
    pad(layout::prison_center.x,layout::prison_center.z,layout::prison_flat_radius,45);
    for (const auto& yard:layout::freight_yards) pad(yard.centre.x,yard.centre.z,layout::freight_yard_flat_radius,layout::freight_yard_blend);
    for (const auto& rest:highways::rest_areas()) pad(rest.centre.x,rest.centre.z,highways::rest_area_flat,highways::rest_area_blend);
    for (const auto& park:ballpark::parks) {
        pad(park.centre.x,park.centre.z,ballpark::flat_radius,ballpark::flat_blend);
        // (And its whole bed, corners and all: a highway passing keeps off it.)
        const float d=ballpark::footprint_distance(park,world_x,world_z);
        if (d<ballpark::bed_rise+ballpark::bed_band) weight=std::max(weight,1-smooth((d-ballpark::bed_rise)/ballpark::bed_band));
    }
    return std::clamp(weight,0.0F,1.0F);
}

float TerrainHeight::unpaved(const float world_x, const float world_z) {
    // Then Sovaĝa Monto's road cut and filled into it (world/MountainRoad.hpp).
    // (Sovaĝejo's country tracks and homes on top of the mountain road's shaping: world/SovagejoCounty.hpp.)
#ifdef OUTLAND_HIGHLANDS
    // (And the highlands' roads beyond it all: world/highlands/Tracks.hpp.)
    if (coastal_enabled && highlands::in_box(world_x, world_z)) return highlands::graded(world_x, world_z, highlands::before(world_x, world_z));
#endif
    return coastal_enabled ? backroads::graded(world_x, world_z, county::graded(world_x, world_z, mountain::graded(world_x, world_z, land(world_x, world_z, true)))) : land(world_x, world_z, false);
}

float TerrainHeight::ungraded(const float world_x, const float world_z) { return land(world_x, world_z, true); }

float TerrainHeight::land(
    const float world_x,
    const float world_z,
    const bool coastal
) {
    float height =
        large_hills(
            world_x,
            world_z
        );

    height +=
        rolling_ground(
            world_x,
            world_z
        );

    height +=
        small_variation(
            world_x,
            world_z
        );

    /*
     * TRAINING BASIN
     *
     * OUTLAND's starting training area gets
     * gentler terrain without becoming an
     * artificial perfectly-flat rectangle.
     *
     * 0m   -> strongest flattening
     * 45m  -> transition begins
     * 95m  -> untouched natural terrain
     */

    const float distance =
        std::sqrt(
            world_x * world_x +
            world_z * world_z
        );

    if (distance < 95.0F) {

        float natural_weight =
            (
                distance -
                45.0F
            ) / 50.0F;

        if (natural_weight < 0.0F) {
            natural_weight = 0.0F;
        }

        if (natural_weight > 1.0F) {
            natural_weight = 1.0F;
        }

        /*
         * Smoothstep.
         *
         * Prevents an obvious circular ridge
         * around the training area.
         */
        natural_weight =
            natural_weight *
            natural_weight *
            (
                3.0F -
                2.0F *
                natural_weight
            );

        const float training_ground =
            pseudo_noise(
                world_x * 2.0F,
                world_z * 2.0F
            ) * 0.55F;

        height =
            training_ground *
            (
                1.0F -
                natural_weight
            ) +
            height *
            natural_weight;
    }

    if (coastal) {
        // The north coast (before the coast range rises on it): the land comes down to the beach over a long, gentle slope (never higher
        // than layout::coastal_plain behind the back of the beach), so the coast road and Espera
        // Strando's terrace sit on it and the beach below is wide and easy to walk down to.
        const float north=layout::north_weight(world_x,world_z);
        const float shore_line=layout::shore_radius(world_x,world_z);
        if (north>0) {
            const float plain=layout::coastal_plain(shore_line-layout::beach_width-distance,world_x,world_z);
            height+= (std::min(height,plain)-height)*north;
        }
        // The coast range north of Sovaĝejo, Sovaĝa Monto its summit (world/MountainRoad.hpp).
        height += mountain::massif(world_x, world_z);
        // Flat central building pad (downtown and the suburbs either side), then the original countryside.
        const float suburb=std::hypot(std::max({layout::suburb_near-std::abs(world_x),std::abs(world_x)-layout::suburb_far,0.0F}),
                                      std::max(std::abs(world_z)-layout::suburb_half,0.0F));
        // (and the strip La Levita crosses open country on: world/NorthQuarter.hpp)
        height *= smooth(std::min({distance-layout::capital_flat_radius,suburb,layout::downtown_outside(world_x,world_z),
                                   layout::freight_outside(world_x,world_z),north::corridor_outside(world_x,world_z),
                                        layout::garden_outside(world_x,world_z),layout::east_blocks_outside(world_x,world_z),
                                        layout::verdan_outside(world_x,world_z)})/80.0F);
        // Small building pads retain hills and wilderness between towns.
        for (std::size_t i=1;i<layout::sites.size();++i) {
            const auto c=layout::sites[i].center;
            const float d=std::hypot(world_x-c.x,world_z-c.z);
            const float flat=layout::sites[i].id=="port_luma"?layout::port_flat_radius:layout::sites[i].id=="west_roka"?layout::roka_flat_radius:layout::town_flat_radius;
            if(d<flat+65) {
                const float pad=std::max(6.0F,large_hills(c.x,c.z)+rolling_ground(c.x,c.z)+small_variation(c.x,c.z));
                const float blend=smooth((d-flat)/65);
                height=pad*(1-blend)+height*blend;
            }
        }
        {
            const auto c=layout::sovagejo_center;
            const float d=std::hypot(world_x-c.x,world_z-c.z);
            if(d<layout::sovagejo_flat_radius+60) {
                const float pad=std::max(6.0F,large_hills(c.x,c.z)+rolling_ground(c.x,c.z)+small_variation(c.x,c.z));
                const float blend=smooth((d-layout::sovagejo_flat_radius)/60);
                height=pad*(1-blend)+height*blend;
            }
        }
        for (const auto& hamlet:layout::hamlets) {
            const auto c=hamlet.center;
            const float d=std::hypot(world_x-c.x,world_z-c.z);
            if(d<layout::hamlet_flat_radius+60) {
                const float pad=std::max(6.0F,large_hills(c.x,c.z)+rolling_ground(c.x,c.z)+small_variation(c.x,c.z));
                const float blend=smooth((d-layout::hamlet_flat_radius)/60);
                height=pad*(1-blend)+height*blend;
            }
        }
        // The Vakeroj's ranches and the stockyard: a level pad round each farm (world/Ranches.hpp).
        // `level` (when given): level with that point's pad instead of its own.
        // `height` (when above -50): that height.
        const auto level_pad=[&](Vector3 c,float flat,float band,const Vector3* level=nullptr,float height_at=-100) {
            const float d=std::hypot(world_x-c.x,world_z-c.z);
            if(d>=flat+band) return;
            const Vector3 at=level ? *level : c;
            const float pad=height_at>-50 ? height_at : std::max(6.0F,large_hills(at.x,at.z)+rolling_ground(at.x,at.z)+small_variation(at.x,at.z));
            const float blend=smooth((d-flat)/band);
            height=pad*(1-blend)+height*blend;
        };
        for (const auto& ranch:ranches::ranches)
            level_pad(ranches::Frame(ranch.gate,ranch.up_track).at(ranches::pad_centre),ranches::pad_radius,ranches::pad_blend);
        level_pad(ranches::Frame(ranches::stockyard_gate,ranches::stockyard_up).at(ranches::stockyard_pad_centre),ranches::stockyard_pad_radius,40);
        level_pad(layout::prison_center,layout::prison_flat_radius,45);   // the state prison
        for (const auto& yard:layout::freight_yards)                      // the freight yards
            level_pad(yard.centre,layout::freight_yard_flat_radius,layout::freight_yard_blend,nullptr,yard.level);
        for (const auto& rest:highways::rest_areas())                     // the ring's bar and grills
            level_pad(rest.centre,highways::rest_area_flat,highways::rest_area_blend);
        // The ballparks: level with their towns' pads where they meet (Verda City's stands on its own).
        for (const auto& park:ballpark::parks) {
            const Vector3* town=nullptr;
            for (std::size_t i=1;i<layout::sites.size();++i) if (std::string_view(layout::sites[i].id)==park.site) town=&layout::sites[i].center;
            level_pad(park.centre,ballpark::flat_radius,ballpark::flat_blend,town);
        }
        const float shore=shore_line;
        const float blend=smooth((distance-(shore-layout::shoreline_band))/(2*layout::shoreline_band));
        if (distance>shore-layout::shoreline_band) height=height*(1-blend)+(layout::sea_level-8.0F)*blend;
        // The north beach: dry sand from the back of the beach down to the waterline, wet sand a
        // little way out, then the sea floor shelving away.
        if (north>0) {
            const float u=distance-shore;
            if (u>-layout::beach_width-40) {
                float profile;
                if (u<-15) profile=layout::beach_top+(layout::sea_level+.6F-layout::beach_top)*smooth((u+layout::beach_width)/(layout::beach_width-15));
                else if (u<40) profile=layout::sea_level+.6F-2.4F*(u+15)/55;
                else profile=layout::sea_level-1.8F-7.2F*smooth((u-40)/200);
                const float w=smooth((u+layout::beach_width+40)/40)*north;
                height+= (profile-height)*w;
            }
        }
        // Espera Strando's terrace above the north beach (over the beach's back edge where they meet).
        if (const float out=layout::strando_outside(world_x,world_z); out<layout::strando_blend) {
            const float w=1-smooth(out/layout::strando_blend);
            height+= (layout::strando_level-height)*w;
        }
#ifdef OUTLAND_HIGHLANDS
        // The mountainous cape beyond Sovaĝa Monto, past the old shore (world/highlands/Land.hpp).
        height=highlands::raised(world_x,world_z,height);
#endif
#ifdef OUTLAND_COAST
        // The new coast to the south-east and south-west: capes, headlands, coves, islets (world/coast/Coast.hpp).
        height=coast::raised(world_x,world_z,height);
        // Lumkabo, the village in the cape's cove, its road from Suda Haveno and its track to the light.
        height=kabo::shaped(world_x,world_z,height);
        // Marŝtono, the town islet: its road off La Ringo, the bridge's landings, its streets and harbour.
        height=insulo::shaped(world_x,world_z,height);
#endif
#ifdef OUTLAND_FORA_HAVENO
        // The far harbour town's ground, and its dredged berth (world/fora_haveno/Town.hpp).
        height=fora_haveno::shaped(world_x,world_z,height);
#endif
        // Porto Luma's quay: the cargo terminal's apron and the fishers' quay south of it, one level
        // quay at the shore; the ramps down from the town to each end; the dredged berth along the
        // cargo end's face (layout::cargo_*, fish_z, quay_*).
        if (world_x>layout::cargo_ramp_x0 && world_x<layout::cargo_quay_x1+90 && world_z>layout::quay_z0-40 && world_z<layout::quay_z1+40) {
            const auto port=layout::sites[2].center;
            const float top=std::max(6.0F,large_hills(port.x,port.z)+rolling_ground(port.x,port.z)+small_variation(port.x,port.z));
            const float dz=std::abs(world_z-layout::cargo_z);
            if (world_x<=layout::cargo_quay_x1) {
                // (The fishers' end reaches 12 m further inland: its lot, and the pavement past it, on the level.)
                const float inland=12.0F*std::clamp((world_z-(layout::cargo_z+layout::cargo_quay_half-12))/10.0F,0.0F,1.0F);
                const float d=std::hypot(std::max(layout::cargo_ramp_x1-inland-world_x,0.0F),std::max({layout::quay_z0-world_z,world_z-layout::quay_z1,0.0F}));
                const float w=1-smooth(d/25.0F);
                height=height+(layout::cargo_quay_height-height)*w;
            } else if (dz<layout::cargo_quay_half+40) {
                const float w=(1-smooth((world_x-layout::cargo_quay_x1-45)/40.0F))*(1-smooth((dz-layout::cargo_quay_half-10)/25.0F));
                height=std::min(height,height+(layout::cargo_berth_depth-height)*w);
            }
            // (The ramps last: their grade stays even right down to the quay.)
            if (world_x<layout::cargo_ramp_x1)
                for (const float ramp_z : {layout::cargo_z, layout::fish_z}) {
                    // (The fishers' ramp is down 12 m sooner, where that end's level reaches inland.)
                    const float x1=layout::cargo_ramp_x1-(ramp_z==layout::fish_z?12.0F:0.0F);
                    const float t=std::min(1.0F,(world_x-layout::cargo_ramp_x0)/(x1-layout::cargo_ramp_x0));
                    const float ramp=top+(layout::cargo_quay_height-top)*t;
                    const float w=1-smooth((std::abs(world_z-ramp_z)-layout::cargo_ramp_half)/22.0F);
                    height=height+(ramp-height)*w;
                }
        }
        // Suda Haveno's harbour (layout::suda_*): the level quay at the shore, the boats' berth dredged
        // along its face, and the ramp down to it from the town's south street (the ramp last: its
        // grade stays even right down onto the quay).
        if (world_x>layout::suda_quay_x0-60 && world_x<layout::suda_quay_x1+60 && world_z>layout::suda_ramp_top.z-40 && world_z<layout::suda_quay_z1+80) {
            namespace L=layout;
            const float qd=std::hypot(std::max({L::suda_quay_x0-world_x,world_x-L::suda_quay_x1,0.0F}),
                                      std::max({L::suda_quay_z0-world_z,world_z-L::suda_quay_z1,0.0F}));
            if (qd<20) height+= (L::suda_quay_height-height)*(1-smooth(qd/20));
            if (world_z>L::suda_quay_z1) {
                const float w=(1-smooth((world_z-L::suda_quay_z1-30)/25))*(1-smooth(std::max({L::suda_quay_x0-world_x,world_x-L::suda_quay_x1,0.0F})/12));
                height=std::min(height,height+(L::suda_berth_depth-height)*w);
            }
            Vector3 haven{};
            for (const auto& site:L::sites) if (site.id=="south_haven") haven=site.center;
            const float top=std::max(6.0F,large_hills(haven.x,haven.z)+rolling_ground(haven.x,haven.z)+small_variation(haven.x,haven.z));
#ifdef OUTLAND_QUAY
            if (quay::aligned) return quay::bed(world_x,world_z,height,top,L::suda_quay_height);
#endif
            const float ax=L::suda_ramp_top.x, az=L::suda_ramp_top.z, dx=L::suda_ramp_foot.x-ax, dz=L::suda_ramp_foot.z-az;
            const float t=std::clamp(((world_x-ax)*dx+(world_z-az)*dz)/(dx*dx+dz*dz),0.0F,1.0F);
            const float d=std::hypot(world_x-ax-dx*t,world_z-az-dz*t);
            // (Its banks run down to the land beside it, but not out over the quay: there the
            // ramp's own edge is a low kerb onto the quay's level paving, and the ground never
            // rises through the stones beside it.)
            const float bank=L::on_suda_quay(world_x,world_z) ? 1.5F : 22.0F;
            if (d<L::suda_ramp_half+bank) {
                // (Down to the quay's level by the quay's back edge: on the quay it is the quay.)
                const float edge=std::clamp((L::suda_quay_z0-az)/dz,.5F,1.0F);
                const float ramp=top+(L::suda_quay_height-top)*std::min(1.0F,t/edge);
                const float w=1-smooth((d-L::suda_ramp_half)/bank);
                height+= (ramp-height)*w;
            }
        }
    }
    return height;
}

} // namespace outland::world::terrain

// ============================================================
// THE BUILDER'S EDITS
// ============================================================

namespace outland::world::terrain {

namespace {
float ease(float v) {v=std::clamp(v,0.0F,1.0F);return v*v*(3-2*v);}
TerrainEdits::Cells edit_cells;
std::uint64_t edit_revision = 0;
bool dirty = false;
float dirty_min_x = 0, dirty_min_z = 0, dirty_max_x = 0, dirty_max_z = 0;
void mark(float x, float z, float radius) {
    if (!dirty) {dirty = true; dirty_min_x = x - radius; dirty_max_x = x + radius; dirty_min_z = z - radius; dirty_max_z = z + radius;}
    else {
        dirty_min_x = std::min(dirty_min_x, x - radius); dirty_max_x = std::max(dirty_max_x, x + radius);
        dirty_min_z = std::min(dirty_min_z, z - radius); dirty_max_z = std::max(dirty_max_z, z + radius);
    }
    ++edit_revision;
}
const TerrainCell* find(int i, int j) {
    const auto found = edit_cells.find(TerrainEdits::key(i, j));
    return found == edit_cells.end() ? nullptr : &found->second;
}
// Every grid point within `radius` of (x, z), with its brush weight (1 in the middle, 0 at the rim).
template <class F> bool each_point(float x, float z, float radius, F&& visit) {
    radius = std::clamp(radius, TerrainEdits::cell * .5F, 60.0F);
    bool changed = false;
    const int i0 = static_cast<int>(std::floor((x - radius) / TerrainEdits::cell)), i1 = static_cast<int>(std::ceil((x + radius) / TerrainEdits::cell));
    const int j0 = static_cast<int>(std::floor((z - radius) / TerrainEdits::cell)), j1 = static_cast<int>(std::ceil((z + radius) / TerrainEdits::cell));
    for (int i = i0; i <= i1; ++i) for (int j = j0; j <= j1; ++j) {
        const float px = static_cast<float>(i) * TerrainEdits::cell, pz = static_cast<float>(j) * TerrainEdits::cell;
        const float d = std::hypot(px - x, pz - z);
        if (d > radius) continue;
        const float w = ease(1 - d / radius);
        if (w <= 0) continue;
        changed |= visit(i, j, px, pz, w);
    }
    if (changed) mark(x, z, radius + TerrainEdits::cell);
    return changed;
}
void tidy(int i, int j) {
    const auto found = edit_cells.find(TerrainEdits::key(i, j));
    if (found != edit_cells.end() && std::abs(found->second.raise) < .001F && found->second.ground == Ground::Natural) edit_cells.erase(found);
}
}

const TerrainEdits::Cells& TerrainEdits::cells() { return edit_cells; }
bool TerrainEdits::empty() { return edit_cells.empty(); }

void TerrainEdits::replace(Cells cells) {
    // Whatever differs between the old layer and the new one is rebuilt.
    const auto touch = [](Key k) {mark(static_cast<float>(key_x(k)) * cell, static_cast<float>(key_z(k)) * cell, cell * 2);};
    for (const auto& [k, value] : edit_cells) {const auto other = cells.find(k); if (other == cells.end() || !(other->second == value)) touch(k);}
    for (const auto& [k, value] : cells) if (!edit_cells.contains(k)) touch(k);
    edit_cells = std::move(cells);
    ++edit_revision;
}

float TerrainEdits::raise_at(float x, float z) {
    if (edit_cells.empty()) return 0;
    const float gx = x / cell, gz = z / cell;
    const int i = static_cast<int>(std::floor(gx)), j = static_cast<int>(std::floor(gz));
    const float fx = gx - static_cast<float>(i), fz = gz - static_cast<float>(j);
    const auto r = [](int a, int b) {const auto* c = find(a, b); return c ? c->raise : 0.0F;};
    const float a = r(i, j), b = r(i + 1, j), c = r(i, j + 1), d = r(i + 1, j + 1);
    if (a == 0 && b == 0 && c == 0 && d == 0) return 0;
    return (a * (1 - fx) + b * fx) * (1 - fz) + (c * (1 - fx) + d * fx) * fz;
}

Color TerrainEdits::ground_colour(Ground ground) {
    switch (ground) {
        case Ground::Grass: return {96, 146, 62, 255};
        case Ground::Meadow: return {150, 168, 82, 255};
        case Ground::Dirt: return {132, 102, 70, 255};
        case Ground::Sand: return {214, 196, 146, 255};
        case Ground::Rock: return {124, 122, 116, 255};
        case Ground::Gravel: return {162, 156, 138, 255};
        case Ground::Snow: return {236, 240, 244, 255};
        case Ground::Mud: return {92, 74, 54, 255};
        default: return {112, 151, 77, 255};
    }
}

const char* TerrainEdits::ground_name(Ground ground) {
    switch (ground) {
        case Ground::Grass: return "Grass";
        case Ground::Meadow: return "Meadow";
        case Ground::Dirt: return "Dirt";
        case Ground::Sand: return "Sand";
        case Ground::Rock: return "Rock";
        case Ground::Gravel: return "Gravel";
        case Ground::Snow: return "Snow";
        case Ground::Mud: return "Mud";
        default: return "Natural";
    }
}

bool TerrainEdits::colour_at(float x, float z, Color natural, Color& out) {
    if (edit_cells.empty()) return false;
    const float gx = x / cell, gz = z / cell;
    const int i = static_cast<int>(std::floor(gx)), j = static_cast<int>(std::floor(gz));
    const float fx = gx - static_cast<float>(i), fz = gz - static_cast<float>(j);
    bool painted = false;
    float r = 0, g = 0, b = 0;
    const int di[4]{0, 1, 0, 1}, dj[4]{0, 0, 1, 1};
    for (int k = 0; k < 4; ++k) {
        const auto* c = find(i + di[k], j + dj[k]);
        Color colour = natural;
        if (c && c->ground != Ground::Natural) {colour = ground_colour(c->ground); painted = true;}
        const float w = (di[k] ? fx : 1 - fx) * (dj[k] ? fz : 1 - fz);
        r += colour.r * w; g += colour.g * w; b += colour.b * w;
    }
    if (!painted) return false;
    out = {static_cast<unsigned char>(std::clamp(r, 0.0F, 255.0F)), static_cast<unsigned char>(std::clamp(g, 0.0F, 255.0F)),
           static_cast<unsigned char>(std::clamp(b, 0.0F, 255.0F)), 255};
    return true;
}

bool TerrainEdits::grassy(float x, float z) {
    if (edit_cells.empty()) return true;
    const auto* c = find(static_cast<int>(std::lround(x / cell)), static_cast<int>(std::lround(z / cell)));
    return !c || c->ground == Ground::Natural || c->ground == Ground::Grass || c->ground == Ground::Meadow;
}

bool TerrainEdits::raise(float x, float z, float radius, float amount) {
    if (amount == 0 || !std::isfinite(amount)) return false;
    return each_point(x, z, radius, [&](int i, int j, float, float, float w) {
        auto& c = edit_cells[key(i, j)];
        c.raise = std::clamp(c.raise + amount * w, -200.0F, 200.0F);
        tidy(i, j);
        return true;
    });
}

bool TerrainEdits::flatten(float x, float z, float radius, float target, float rate) {
    if (!std::isfinite(target)) return false;
    rate = std::clamp(rate, 0.0F, 1.0F);
    return each_point(x, z, radius, [&](int i, int j, float px, float pz, float w) {
        const float now = TerrainHeight::sample(px, pz);
        const float step = (target - now) * std::min(1.0F, rate * (.35F + w));
        if (std::abs(step) < .0005F) return false;
        auto& c = edit_cells[key(i, j)];
        c.raise = std::clamp(c.raise + step, -200.0F, 200.0F);
        tidy(i, j);
        return true;
    });
}

bool TerrainEdits::smooth(float x, float z, float radius, float rate) {
    rate = std::clamp(rate, 0.0F, 1.0F);
    // Each point eased toward the mean of its neighbours (read before anything moves).
    std::vector<std::pair<Key, float>> steps;
    each_point(x, z, radius, [&](int i, int j, float px, float pz, float w) {
        const float now = TerrainHeight::sample(px, pz);
        float mean = 0;
        for (int di = -1; di <= 1; ++di) for (int dj = -1; dj <= 1; ++dj) mean += TerrainHeight::sample(px + di * cell * 1.5F, pz + dj * cell * 1.5F);
        mean /= 9;
        steps.emplace_back(key(i, j), (mean - now) * rate * w);
        return false;
    });
    bool changed = false;
    for (const auto& [k, step] : steps) {
        if (std::abs(step) < .0005F) continue;
        auto& c = edit_cells[k];
        c.raise = std::clamp(c.raise + step, -200.0F, 200.0F);
        tidy(key_x(k), key_z(k));
        changed = true;
    }
    if (changed) mark(x, z, radius + cell);
    return changed;
}

bool TerrainEdits::restore(float x, float z, float radius, float rate) {
    rate = std::clamp(rate, 0.0F, 1.0F);
    return each_point(x, z, radius, [&](int i, int j, float, float, float w) {
        const auto found = edit_cells.find(key(i, j));
        if (found == edit_cells.end()) return false;
        auto& c = found->second;
        c.raise -= c.raise * std::min(1.0F, rate * (.35F + w));
        if (std::abs(c.raise) < .01F) c.raise = 0;
        if (w > .3F) c.ground = Ground::Natural;
        tidy(i, j);
        return true;
    });
}

bool TerrainEdits::paint(float x, float z, float radius, Ground ground) {
    return each_point(x, z, radius, [&](int i, int j, float, float, float w) {
        if (w < .15F) return false;
        auto& c = edit_cells[key(i, j)];
        if (c.ground == ground) {tidy(i, j); return false;}
        c.ground = ground;
        tidy(i, j);
        return true;
    });
}

bool TerrainEdits::grade(Vector3 a, Vector3 b, float half, float shoulder) {
    const float dx = b.x - a.x, dz = b.z - a.z, length2 = dx * dx + dz * dz;
    if (length2 < .01F || half <= 0) return false;
    const float reach = half + std::max(0.0F, shoulder);
    const float min_x = std::min(a.x, b.x) - reach, max_x = std::max(a.x, b.x) + reach;
    const float min_z = std::min(a.z, b.z) - reach, max_z = std::max(a.z, b.z) + reach;
    bool changed = false;
    for (int i = static_cast<int>(std::floor(min_x / cell)); i <= static_cast<int>(std::ceil(max_x / cell)); ++i)
        for (int j = static_cast<int>(std::floor(min_z / cell)); j <= static_cast<int>(std::ceil(max_z / cell)); ++j) {
            const float px = static_cast<float>(i) * cell, pz = static_cast<float>(j) * cell;
            const float t = std::clamp(((px - a.x) * dx + (pz - a.z) * dz) / length2, 0.0F, 1.0F);
            const float d = std::hypot(px - (a.x + dx * t), pz - (a.z + dz * t));
            if (d > reach) continue;
            const float target = a.y + (b.y - a.y) * t;
            auto& c = edit_cells[key(i, j)];
            const float base = TerrainHeight::generated(px, pz);
            const float wanted = target - base;
            const float blend = d <= half ? 1.0F : 1 - ease((d - half) / std::max(.01F, shoulder));
            // The shoulders only ever pull toward the bed, never past what was there.
            c.raise = std::clamp(c.raise + (wanted - c.raise) * blend, -200.0F, 200.0F);
            tidy(i, j);
            changed = true;
        }
    if (changed) mark((a.x + b.x) * .5F, (a.z + b.z) * .5F, std::sqrt(length2) * .5F + reach + cell);
    return changed;
}

bool TerrainEdits::take_dirty(float& min_x, float& min_z, float& max_x, float& max_z) {
    if (!dirty) return false;
    min_x = dirty_min_x; min_z = dirty_min_z; max_x = dirty_max_x; max_z = dirty_max_z;
    dirty = false;
    return true;
}

std::uint64_t TerrainEdits::revision() { return edit_revision; }

} // namespace outland::world::terrain
