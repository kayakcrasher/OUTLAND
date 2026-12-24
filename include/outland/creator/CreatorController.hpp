#pragma once
#include <string>
#include <vector>

#ifdef OUTLAND_DEV_TOOLS

#include "outland/creator/CreatorAssetRegistry.hpp"
#include "outland/creator/CreatorState.hpp"
#include "outland/world/VerdaRegion.hpp"

#include <raylib.h>

#include <array>
#include <cstddef>
#include <string>

namespace outland::creator {

// ============================================================
// CREATOR SELECTION
// ============================================================

enum class CreatorSelectionType {
    None,
    Building,
    Road,
    WorldAsset,
    GameplayMarker
};

struct CreatorSelection {
    CreatorSelectionType type{
        CreatorSelectionType::None
    };

    std::string building_id{};
    std::string world_asset_id{};
    std::string gameplay_marker_id{};

    std::size_t settlement_index{0};
    std::size_t road_index{0};

    Vector3 position{
        0.0F,
        0.0F,
        0.0F
    };

    [[nodiscard]]
    bool valid() const {
        return type != CreatorSelectionType::None;
    }

    void clear() {
        type = CreatorSelectionType::None;

        building_id.clear();
        world_asset_id.clear();
        gameplay_marker_id.clear();

        settlement_index = 0;
        road_index = 0;

        position = {
            0.0F,
            0.0F,
            0.0F
        };
    }
};

// ============================================================
// PLACEMENT PREVIEW
// ============================================================

struct CreatorPreview {
    bool valid{false};
    bool blocked{false};

    Vector3 position{
        0.0F,
        0.0F,
        0.0F
    };

    float rotation_y{0.0F};
};

// ============================================================
// CREATOR CONTROLLER
// ============================================================

class CreatorController {
public:
    static constexpr std::size_t hotbar_size = 8;

    CreatorController();

    // --------------------------------------------------------
    // MODE
    // --------------------------------------------------------

    void set_enabled(bool enabled);

    [[nodiscard]]
    bool enabled() const;

    // --------------------------------------------------------
    // FRAME
    // --------------------------------------------------------

    void update(
        world::VerdaRegion& region,
        Vector3 camera_position,
        Vector3 camera_forward,
        bool allow_shortcuts = true
    );

    bool point_preview(const world::VerdaRegion& region,Ray ray);

    // PC builder (crosshair): the ghost goes where the ray lands, on the ground, on top of a
    // building or model it hits, or beside it when the ray meets a wall - like stacking blocks.
    bool aim_preview(const world::VerdaRegion& region,Ray ray);
    // ROAD tool. A point snapped onto a road within `reach` metres (a road's end first, else its
    // nearest point) so new roads join the network; elsewhere onto the grid when it's on. Its
    // height is the land's.
    [[nodiscard]] Vector3 snap_road_point(const world::VerdaRegion& region,Vector3 point,float reach=6.0F) const;
    // A road from a to b (kind: 0 dirt, 1 gravel, 2 asphalt) in the nearest town, the land under
    // it graded straight between its ends first when `grade`. False when a and b are under 2 m apart.
    bool lay_road(world::VerdaRegion& region,Vector3 a,Vector3 b,int kind,float width,bool grade) const;

    // The terrain and road tools: no model ghost.
    void hide_preview() {preview_.valid=false;}

    // Middle click: the registry entry of whatever the ray hits (a model or a procedural
    // building), put in the current hotbar slot. False when nothing placeable is there.
    bool pick_asset(const world::VerdaRegion& region,Ray ray);

    void draw_world_overlay(
        const world::VerdaRegion& region
    ) const;

    void draw_hud() const;

    // --------------------------------------------------------
    // WORLD SELECTION
    // --------------------------------------------------------

    [[nodiscard]]
    const CreatorSelection&
    selection() const;

    [[nodiscard]]
    const CreatorPreview&
    preview() const;

    void clear_selection();

    bool select_target(
        const world::VerdaRegion& region,
        Vector3 origin,
        Vector3 direction
    );

    bool place_selected(
        world::VerdaRegion& region
    );

    bool delete_selected(
        world::VerdaRegion& region
    );

    bool rotate_selected(
        world::VerdaRegion& region,
        float degrees
    );

    bool duplicate_selected(
        world::VerdaRegion& region
    );

    bool move_selected(
        world::VerdaRegion& region
    );

    // The inspector (I on a PC): move what is selected by `by` metres, and describe it in a few
    // lines (what it is, its model, town, place, turn, size, and whether the generator, the
    // builder or the game made it).
    bool nudge_selected(world::VerdaRegion& region, Vector3 by);
    [[nodiscard]] std::vector<std::string> describe_selected(const world::VerdaRegion& region) const;

    // Authored building purposes: the selected procedural building, building-sized model, or
    // purpose marker. `applicable` is false for anything else (walls, props, roads, spawns).
    [[nodiscard]] world::BuildingPurpose selected_purpose(const world::VerdaRegion& region,bool& applicable) const;
    bool cycle_selected_purpose(world::VerdaRegion& region,int direction=1);

    // --------------------------------------------------------
    // ASSET REGISTRY
    // --------------------------------------------------------

    [[nodiscard]]
    const CreatorAssetRegistry&
    registry() const;

    [[nodiscard]]
    CreatorAssetRegistry&
    registry();

    [[nodiscard]]
    const CreatorAssetDefinition*
    selected_asset() const;

    [[nodiscard]]
    std::size_t
    selected_asset_index() const;

    bool select_asset(
        std::size_t registry_index
    );

    void select_next_asset();

    void select_previous_asset();

    // --------------------------------------------------------
    // CATEGORY BROWSING
    // --------------------------------------------------------

    [[nodiscard]]
    CreatorAssetCategory
    selected_category() const;

    void set_category(
        CreatorAssetCategory category
    );

    void next_category();

    void previous_category();

    // --------------------------------------------------------
    // HOTBAR
    // --------------------------------------------------------

    [[nodiscard]]
    std::size_t
    selected_hotbar_slot() const;

    [[nodiscard]]
    const std::array<std::size_t, hotbar_size>&
    hotbar() const;

    bool select_hotbar_slot(
        std::size_t slot
    );

    bool assign_hotbar_slot(
        std::size_t slot,
        std::size_t registry_index
    );

    // --------------------------------------------------------
    // PREVIEW
    // --------------------------------------------------------

    void rotate_preview(float degrees);

    void increase_placement_distance();

    void decrease_placement_distance();

    // --------------------------------------------------------
    // STATE
    // --------------------------------------------------------

    [[nodiscard]]
    CreatorState&
    state();

    [[nodiscard]]
    const CreatorState&
    state() const;

private:
    CreatorState state_{};

    CreatorSelection selection_{};
    CreatorPreview preview_{};

    CreatorAssetRegistry registry_{};

    CreatorAssetCategory selected_category_{
        CreatorAssetCategory::Building
    };

    std::size_t selected_asset_index_{0};
    std::size_t selected_hotbar_slot_{0};

    std::array<
        std::size_t,
        hotbar_size
    > hotbar_{
        0, 1, 2, 3,
        4, 5, 6, 7
    };

    // --------------------------------------------------------
    // INTERNAL UPDATE
    // --------------------------------------------------------

    void check_preview_collision(const world::VerdaRegion& region);

    void update_preview(
        Vector3 camera_position,
        Vector3 camera_forward
    );

    // --------------------------------------------------------
    // INTERNAL WORLD PICKING
    // --------------------------------------------------------

    bool select_building(
        const world::VerdaRegion& region,
        Vector3 origin,
        Vector3 direction,
        float& nearest_distance
    );

    bool select_road(
        const world::VerdaRegion& region,
        Vector3 origin,
        Vector3 direction,
        float& nearest_distance
    );

    bool select_world_asset(
        const world::VerdaRegion& region,
        Vector3 origin,
        Vector3 direction,
        float& nearest_distance
    );


    bool select_gameplay_marker(
        const world::VerdaRegion& region,
        Vector3 origin,
        Vector3 direction,
        float& nearest_distance
    );

    // --------------------------------------------------------
    // INTERNAL INVENTORY HELPERS
    // --------------------------------------------------------

    [[nodiscard]]
    std::size_t find_next_asset_in_category(
        std::size_t start,
        int direction
    ) const;

    void sync_selected_asset_to_hotbar();
};

} // namespace outland::creator

#endif // OUTLAND_DEV_TOOLS
