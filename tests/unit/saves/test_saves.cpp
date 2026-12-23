// The campaign's save slots: erasing one clears everything it held and nothing of the others, and
// the next game's cars are the island's own, not the last game's.
#include "outland/game/inventory/LootSave.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;
using outland::game::inventory::LootSave;
namespace {
void write(const fs::path &path, const std::string &text = "x") {
    std::ofstream out(path);
    out << text;
    assert(out.good());
}
void erasing(const fs::path &root) {
    const auto map = (root / "maps/verda_creator.map").string();
    const auto profiles = root / "profiles";
    assert(LootSave::slot_empty(map, 1));   // no folder yet: still a new game, and nothing to erase
    assert(LootSave::erase_slot(map, 1));
    fs::create_directories(profiles);
    // Every file a slot is known to keep, for all three, and what belongs to no slot.
    const char *kept[]{"", ".tmp", ".campaign", ".career", ".career.trucking", ".career.pizza", ".career.stats",
                       ".career.verdans", ".career.league", ".territory", ".endgame", ".vehicles", ".vehicles.tmp"};
    const char *stems[]{"explore", "explore_2", "explore_3"};
    for (const auto *stem : stems) {
        for (const auto *end : kept) write(profiles / (std::string(stem) + ".loot" + end));
        write(profiles / (std::string(stem) + ".builds"));
        write(profiles / (std::string(stem) + ".builds.tmp"));
    }
    for (const auto *other : {"settings.cfg", "battle_royale.loot", "battle_royale.loot.record", "battle_royale.loot.progress"})
        write(profiles / other);
    const auto count = [&](const std::string &start) {
        return std::count_if(fs::directory_iterator(profiles), fs::directory_iterator{}, [&](const auto &e) {
            return e.path().filename().string().starts_with(start);
        });
    };
    const auto each = static_cast<long>(std::size(kept)) + 2;
    assert(count("explore.") == each && count("explore_2.") == each);
    assert(!LootSave::slot_empty(map, 1));
    assert(LootSave::erase_slot(map, 1) && LootSave::slot_empty(map, 1));
    assert(count("explore.") == 0 && count("explore_2.") == each && count("explore_3.") == each);
    assert(LootSave::erase_slot(map, 3));
    assert(count("explore_3.") == 0 && count("explore_2.") == each);
    assert(count("battle_royale.") == 3 && count("settings.") == 1);
    // Cars alone are enough for a slot not to be a new game; and each slot has its own.
    write(LootSave::vehicles_path(map, 1));
    assert(!LootSave::slot_empty(map, 1) && LootSave::erase_slot(map, 1) && !fs::exists(LootSave::vehicles_path(map, 1)));
    assert(LootSave::vehicles_path(map, 1) != LootSave::vehicles_path(map, 2));
}
void cars(const fs::path &root) {
    outland::world::VerdaRegion region;
    outland::game::vehicles::VehicleRegistry registry;
    std::string error;
    assert(registry.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error));
    outland::game::vehicles::VehicleSystem cars(registry);
    cars.reconcile(region);
    const auto original = cars.checkpoint(region);
    assert(!original.empty() && cars.vehicles().size() == original.size());
    // A game: a car driven off and smashed, and one bought.
    const auto id = original.front().id;
    auto *car = cars.asset(region, id);
    assert(car);
    car->position.x += 30;
    car->vehicle.health = 12;
    car->vehicle.fuel = .1F;
    car->vehicle.mods[1] = 1;
    assert(cars.spawn(region, {60, 0, 60}, 0, "hatchback"));
    const auto bought = cars.last_spawned();
    cars.asset(region, bought)->vehicle.marker = "owned_" + bought;
    const auto slot = (root / "slot.vehicles").string();
    assert(cars.save_state(region, slot, error));
    // Another game: the island's own cars, as they were.
    cars.restore_fleet(region, original);
    assert(cars.find(bought) < 0 && !cars.asset(region, bought) && cars.vehicles().size() == original.size());
    car = cars.asset(region, id);
    assert(car && car->position.x == original.front().position.x && car->vehicle.health == original.front().vehicle.health);
    assert(car->vehicle.fuel == original.front().vehicle.fuel && car->vehicle.mods == original.front().vehicle.mods);
    // Back to the first one: its car is where it was left.
    assert(cars.load_state(region, slot, error));
    car = cars.asset(region, id);
    assert(car && car->position.x == original.front().position.x + 30 && car->vehicle.health == 12);
}
} // namespace
int main() {
    const auto root = fs::temp_directory_path() /
                      ("outland-saves-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root / "maps");
    erasing(root);
    cars(root);
    fs::remove_all(root);
    std::cout << "save slots: erased clean, each with its own cars\n";
}
