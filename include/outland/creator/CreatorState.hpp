#pragma once

#include <cstddef>

namespace outland::creator {

enum class CreatorTool {
    Place,
    Delete,
    Move,
    Rotate
};

// The PC builder's three tools (T cycles them): models, the land, roads.
enum class BuildTool { Place, Terrain, Road };

// Terrain brushes: five that shape the land, then one paint per ground (TerrainEdits::Ground 1..8).
inline constexpr int shape_brushes = 5, brush_count = shape_brushes + 8;
inline const char* brush_name(int brush) {
    static const char* names[brush_count]{"Raise","Lower","Flatten","Smooth","Restore",
        "Paint grass","Paint meadow","Paint dirt","Paint sand","Paint rock","Paint gravel","Paint snow","Paint mud"};
    return brush >= 0 && brush < brush_count ? names[brush] : "?";
}
// Road kinds the builder lays (world::RoadType's first three).
inline const char* road_kind_name(int kind) { return kind == 0 ? "Dirt" : kind == 1 ? "Gravel" : "Asphalt"; }

struct CreatorState {
    BuildTool build_tool{BuildTool::Place};
    int brush{0};
    float brush_radius{6.0F};
    int road_kind{2};
    float road_width{7.0F};
    bool road_grade{true};    // level the land under a new road
    bool road_open{false};    // a road being drawn: its last point is set

    // Creator Mode is an internal development tool.
    bool enabled{false};

    // Minecraft-style free-flight while building Verda.
    bool flying{true};
    bool noclip{true};

    // Current editing tool.
    CreatorTool tool{CreatorTool::Place};

    // Selected entry in the Creator asset catalog.
    std::size_t selected_asset{0};

    // Rotation applied to the placement ghost / next asset.
    float placement_yaw{0.0F};

    // Distance from the camera used when positioning the ghost.
    float placement_distance{8.0F};

    // Placement helpers.
    bool snap_to_ground{true};
    float placement_height{0.0F};
    float grid_step{0.0F};
    // GRID cycles off -> 1 m -> 1.5 m. At 1.5 m (half a 3 m wall module) walls snap edge to edge,
    // ROTATE turns a quarter and RAISE/LOWER move a whole storey.
    [[nodiscard]] float rotation_step() const { return grid_step >= 1.5F ? 90.0F : 15.0F; }
    [[nodiscard]] float height_step() const { return grid_step >= 1.5F ? 3.0F : 0.25F; }
    bool show_collision{false};
    bool show_grid{false};

    // Editor history requests.
    bool request_undo{false};
    bool request_redo{false};

    void rotate(float degrees) {
        placement_yaw += degrees;

        while (placement_yaw >= 360.0F) {
            placement_yaw -= 360.0F;
        }

        while (placement_yaw < 0.0F) {
            placement_yaw += 360.0F;
        }
    }

    void reset_tool_requests() {
        request_undo = false;
        request_redo = false;
    }
};

} // namespace outland::creator
