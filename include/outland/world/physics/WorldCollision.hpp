#pragma once

#include <raylib.h>
#include <string_view>

#include "outland/world/VerdaRegion.hpp"

namespace outland::world::physics {

class WorldCollision {
public:
    static Vector3 resolve_player_movement(
        Vector3 current_position,
        Vector3 desired_position,
        const VerdaRegion& region,
        float player_radius = 0.45F
    );

    // The static-asset spatial index rebuilds itself when assets are added or removed; call this
    // after moving or reshaping assets in place (Creator move/rotate, undo, load).
    static void invalidate_index();

    // Shared occupancy query for collision and vegetation exclusion.
    static bool blocked(
        Vector3 position,
        const VerdaRegion& region,
        float player_radius,
        std::string_view ignore_asset = {}
    );

    // For vehicles: like blocked(), but light street furniture (fences, bins, cones, benches,
    // pallets) does not stop a car - it is brushed aside. Walls, trees, posts, bollards, barriers
    // and other vehicles still do. A model this big or bigger (a ballpark, a square) meets a car
    // with its real shape, not its box.
    static constexpr float large_model = 24;
    static bool vehicle_blocked(
        Vector3 position,
        const VerdaRegion& region,
        float radius,
        std::string_view ignore_asset = {},
        bool flying = false   // over the sea in mid-air: only the water itself stops it
    );
    // The sea, as cars meet it: off the shore, past the waterline.
    static bool at_sea(Vector3 position, const VerdaRegion& region);
    // How far above the water a flying car's wheels are when it goes in.
    static constexpr float splash = .3F;
    // What a car up in the air could come down on: the roof of a house, a shop, a warehouse, a
    // stack of containers at most half a metre above `from`. NaN down on the land or on a bridge.
    static float rooftop(Vector3 position, float from, const VerdaRegion& region);
    // For a boat on the water (game::boats): vehicle_blocked, but the sea itself is open to it
    // (out to the edge of the island's waters).
    static bool boat_blocked(
        Vector3 position,
        const VerdaRegion& region,
        float radius,
        std::string_view ignore_asset = {}
    );
    // How far past the shoreline the island's waters run: a swimmer or a boat goes no further.
    static constexpr float sea_reach = 1500;   // the deep sea (docs/fishing.md) is from 400 m out
    static bool light_prop(const WorldAsset& asset);
    // Things that span a way (the elevated railway's pieces, the harbour cranes, the port gate's
    // gantry): met by their real shape, the way open under or between them.
    static bool elevated(const WorldAsset& asset);
    // For vehicles, alongside vehicle_blocked's points: a post, a tree or a bollard (anything
    // slimmer than a car) inside the footprint - the rectangle `half_width` by `half_length` round
    // `centre`, turned `yaw` degrees. The footprint's points are a metre or two apart, and a lamp
    // post could slip between them into the body; the car was then stuck on it.
    static bool vehicle_footprint_blocked(
        Vector3 centre,
        float yaw,
        float half_width,
        float half_length,
        const VerdaRegion& region,
        std::string_view ignore_asset = {}
    );

    // Height-aware queries for walking bodies (player, NPCs). Model assets use their real
    // triangles (doorways, window openings, interiors); everything else matches blocked().
    static bool body_blocked(
        Vector3 position,
        float feet_y,
        const VerdaRegion& region,
        float player_radius,
        std::string_view ignore_asset = {}
    );
    // The player: a body that shut front doors stop (Building::door). Doors open by themselves
    // as people walk up; everyone else walks through them.
    static Vector3 resolve_player_body(
        Vector3 current_position,
        Vector3 desired_position,
        float feet_y,
        const VerdaRegion& region,
        float player_radius = 0.45F
    );
    // A building's front doorway: the middle of its front wall, at the building's base (x, z
    // are what count; y is the building's stored height, 0 for most).
    static Vector3 door_point(const Building& building);
    static Vector3 resolve_body_movement(
        Vector3 current_position,
        Vector3 desired_position,
        float feet_y,
        const VerdaRegion& region,
        float player_radius = 0.45F
    );
    // For wheels: the top of the paving laid over the land at (x, z) - the floor of a model at least 2.4 m across, not a
    // building or a tree, lying within 1.2 m above the land (aprons, squares, quays, paved pads, kerbs), the highest at
    // most `step` above `from`.
    // NaN where there is none. Not props, walls or monuments: a car rides on paving, it doesn't climb things (BUG-047).
    static float paving(Vector3 position, float from, const VerdaRegion& region, float step = .6F);
    // Terrain or the highest model floor/stair at most `step` above the feet.
    static float ground_height(
        Vector3 position,
        float feet_y,
        const VerdaRegion& region,
        float step = 0.5F
    );
    // What holds someone in the air who was at `feet_before` and is now at `feet_now`: looked for from the
    // higher of the two, so a fast fall on a slow frame can't pass a thin floor (a boat's deck) between them.
    static float landing_height(Vector3 position, float feet_before, float feet_now, const VerdaRegion& region);
    // Climb over something waist-high, or in at a model building's window (the sill blocks, the opening
    // above is clear). Whatever stands in the way at chest height stops it: wall, fence or shut door.
    static bool mesh_vault_target(
        Vector3 position,
        float feet_y,
        Vector3 forward,
        const VerdaRegion& region,
        Vector3& landing_position
    );

    // Find a nearby window that the player can intentionally vault.
    // Returns true and writes the landing position when a valid
    // front-window opening is within reach.
    static bool window_vault_target(
        Vector3 position,
        Vector3 forward,
        const VerdaRegion& region,
        Vector3& landing_position
    );

private:
    static bool blocked_impl(
        Vector3 position,
        const VerdaRegion& region,
        float player_radius,
        std::string_view ignore_asset,
        const float* feet_y,
        bool vehicle = false,
        bool boat = false,
        bool flying = false,
        bool assets = true   // (false: only the houses and the highways' walls)
    );
    static bool circle_hits_box(
        float player_x,
        float player_z,
        float player_radius,
        float box_x,
        float box_z,
        float half_width,
        float half_depth
    );
};

} // namespace outland::world::physics
