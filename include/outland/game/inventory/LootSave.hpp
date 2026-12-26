#pragma once
#include "outland/game/inventory/Inventory.hpp"
#include "outland/game/inventory/LootWorld.hpp"
#include "outland/game/GameMode.hpp"
#include <array>
#include "outland/game/economy/Economy.hpp"
namespace outland::game::inventory {
struct LootSnapshot {
    GameMode mode{GameMode::Explore};
    InventoryState inventory;
    LootWorldState world;
    combat::WeaponId selected{combat::WeaponId::Rifle};
    std::array<int, combat::weapon_count> loaded{};
    economy::EconomyState economy;
};
class LootSave {
  public:
    // The campaign (Explore) has three save slots: each slot's files start from its own profile
    // ("explore.loot" for slot 1, as before slots; "explore_2.loot", "explore_3.loot"). The slot in
    // play is chosen on the home screen.
    static constexpr int campaign_slots = 3;
#ifdef OUTLAND_LAN_ONLINE
    // The character for LAN play: files of its own ("online.loot" and everything beside it), so
    // nothing done there touches a campaign slot.
    static constexpr int online_slot = 100;
    // The campaign slot played last (0: none), and a new online character's start in life: all that
    // slot has (money, things, cars, career, stats) but its story, copied; the slot is only read.
    // False, and nothing written, if the online character has a life already or the slot has none.
    static int last_played(const std::string &map_path);
    static bool begin_online(const std::string &map_path, int slot);
#endif
    static void set_campaign_slot(int slot);
    [[nodiscard]] static int campaign_slot();
    static std::string profile_path(const std::string &map_path, GameMode mode);
    static std::string slot_path(const std::string &map_path, int slot);
    // Everything the slot holds: a new game (nothing saved in it yet), and erasing it - every file
    // that starts from its profile, and its builds. False if any of them is still there.
    static bool slot_empty(const std::string &map_path, int slot);
    static bool erase_slot(const std::string &map_path, int slot);
    // The slot's own cars: where they were left, their damage and their fuel.
    static std::string vehicles_path(const std::string &map_path, int slot);
    static bool save(const ItemRegistry &, const LootSnapshot &, const std::string &path,
                     std::string &error);
    static bool load(const ItemRegistry &, LootSnapshot &, const std::string &path,
                     std::string &error);
};
} // namespace outland::game::inventory
