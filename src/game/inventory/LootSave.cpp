#ifdef OUTLAND_SHOPPING
#include "outland/game/shopping/Reserve.hpp"
#endif
#include "outland/game/inventory/LootSave.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <vector>
namespace outland::game::inventory {
namespace {
bool valid(const ItemRegistry &registry, const LootSnapshot &state) {
    if (state.mode != GameMode::Explore && state.mode != GameMode::BattleRoyale)
        return false;
    if(!economy::valid_state(state.economy)) return false;
    Inventory bag;
    LootWorld world;
    if (!bag.restore(registry, state.inventory) || !world.restore(registry, state.world) ||
        static_cast<std::size_t>(state.selected) >= combat::weapon_count)
        return false;
    for (std::size_t i = 0; i < state.loaded.size(); ++i) {
        const auto id = static_cast<combat::WeaponId>(i);
        if (state.loaded[i] < 0 || state.loaded[i] > combat::definition(id).magazine ||
            (!bag.owns_weapon(registry, id) && state.loaded[i] != 0))
            return false;
    }
    return true;
}
} // namespace
namespace {
int active_slot = 1;
}
namespace {
// The campaign's slots, or the online character's (LAN play), which no campaign slot number reaches.
int real_slot(int slot) {
#ifdef OUTLAND_LAN_ONLINE
    if (slot == LootSave::online_slot) return slot;
#endif
    return std::clamp(slot, 1, LootSave::campaign_slots);
}
}
void LootSave::set_campaign_slot(int slot) { active_slot = real_slot(slot); }
int LootSave::campaign_slot() { return active_slot; }
std::string LootSave::slot_path(const std::string &map_path, int slot) {
    slot = real_slot(slot);
#ifdef OUTLAND_LAN_ONLINE
    if (slot == online_slot) return (std::filesystem::path(map_path).parent_path().parent_path() / "profiles" / "online.loot").string();
#endif
    return (std::filesystem::path(map_path).parent_path().parent_path() / "profiles" /
            (slot == 1 ? std::string("explore.loot") : "explore_" + std::to_string(slot) + ".loot"))
        .string();
}
namespace {
// (Listed before anything is removed: a directory changed while it is read can skip entries.)
std::vector<std::filesystem::path> slot_files(const std::filesystem::path &loot) {
    std::vector<std::filesystem::path> files;
    const auto name = loot.filename().string();
    const auto builds = std::filesystem::path(loot).replace_extension(".builds").filename().string();
    std::error_code ec;
    for (std::filesystem::directory_iterator at(loot.parent_path(), ec), end; !ec && at != end; at.increment(ec)) {
        const auto file = at->path().filename().string();
        if (file == name || file.starts_with(name + ".") || file == builds || file.starts_with(builds + "."))
            files.push_back(at->path());
    }
    return files;
}
} // namespace
bool LootSave::slot_empty(const std::string &map_path, int slot) {
    return slot_files(slot_path(map_path, slot)).empty();
}
bool LootSave::erase_slot(const std::string &map_path, int slot) {
    for (const auto &file : slot_files(slot_path(map_path, slot))) {
        std::error_code ec;
        std::filesystem::remove(file, ec);
    }
    return slot_empty(map_path, slot);
}
#ifdef OUTLAND_LAN_ONLINE
int LootSave::last_played(const std::string &map_path) {
    int best = 0;
    std::filesystem::file_time_type latest{};
    for (int slot = 1; slot <= campaign_slots; ++slot)
        for (const auto &file : slot_files(slot_path(map_path, slot))) {
            std::error_code ec;
            const auto at = std::filesystem::last_write_time(file, ec);
            if (!ec && (best == 0 || at > latest)) {latest = at; best = slot;}
        }
    return best;
}
bool LootSave::begin_online(const std::string &map_path, int slot) {
    if (slot < 1 || slot > campaign_slots || !slot_empty(map_path, online_slot)) return false;
    const auto from = std::filesystem::path(slot_path(map_path, slot)).stem().string();   // "explore_2"
    const auto to = std::filesystem::path(slot_path(map_path, online_slot)).stem().string();
    const auto files = slot_files(slot_path(map_path, slot));
    bool any = false;
    for (const auto &file : files) {
        const auto rest = file.filename().string().substr(from.size());   // ".loot.career"
        if (rest == ".loot.campaign" || rest.ends_with(".tmp")) continue;
        std::error_code ec;
        std::filesystem::copy_file(file, file.parent_path() / (to + rest), ec);
        if (ec) {erase_slot(map_path, online_slot); return false;}   // all of it or none
        any = true;
    }
    return any;
}
#endif
std::string LootSave::vehicles_path(const std::string &map_path, int slot) {
    return slot_path(map_path, slot) + ".vehicles";
}
std::string LootSave::profile_path(const std::string &map_path, GameMode mode) {
    if (mode != GameMode::BattleRoyale) return slot_path(map_path, active_slot);
    return (std::filesystem::path(map_path).parent_path().parent_path() / "profiles" / "battle_royale.loot").string();
}
bool LootSave::save(const ItemRegistry &registry, const LootSnapshot &state,
                    const std::string &path, std::string &error) {
    error.clear();
    if (path.empty() || !valid(registry, state)) {
        error = "Invalid inventory snapshot";
        return false;
    }
    const std::filesystem::path destination(path), temporary = path + ".tmp";
    std::error_code ec;
    if (destination.has_parent_path())
        std::filesystem::create_directories(destination.parent_path(), ec);
    if (ec) {
        error = "Cannot create inventory save directory";
        return false;
    }
    std::ofstream out(temporary);
    if (!out) {
        error = "Cannot write inventory save";
        return false;
    }
    out << std::setprecision(std::numeric_limits<float>::max_digits10) << "OUTLAND_LOOT 2 "
        << static_cast<int>(state.mode) << '\n';
    out << "BAG " << std::quoted(state.inventory.container) << ' ' << state.inventory.light << ' '
        << state.inventory.food_consumed << ' ' << state.inventory.water_consumed << '\n';
    out << "WEAPONS " << static_cast<int>(state.selected);
    for (const int rounds : state.loaded) out << ' ' << rounds;
    out << '\n';
    out << "NEXT " << state.world.next_drop << '\n';
    for (const auto &stack : state.inventory.stacks)
        out << "ITEM " << std::quoted(stack.item) << ' ' << stack.quantity << '\n';
    for (const auto &source : state.world.sources)
        out << "SOURCE " << std::quoted(source.key) << ' ' << std::quoted(source.table) << ' '
            << source.position.x << ' ' << source.position.y << ' ' << source.position.z << '\n';
    for (const auto &pickup : state.world.pickups)
        out << "PICKUP " << std::quoted(pickup.id) << ' ' << std::quoted(pickup.source) << ' '
            << std::quoted(pickup.item) << ' ' << pickup.position.x << ' ' << pickup.position.y
            << ' ' << pickup.position.z << ' ' << pickup.quantity << ' ' << pickup.loaded_rounds
            << '\n';
    out << "ECONOMY " << state.economy.money << ' ' << state.economy.restock_remaining << '\n';
    for(const auto& stock : state.economy.stock)
        out << "STOCK " << std::quoted(stock.shop) << ' ' << std::quoted(stock.offer) << ' ' << stock.quantity << '\n';
    for(const auto& property : state.economy.properties)
        out << "PROPERTY " << std::quoted(property) << '\n';
    for(const auto& clothes : state.economy.wardrobe)
        out << "WARDROBE " << std::quoted(clothes) << '\n';
    for(const auto& car : state.economy.cars)
        out << "CAR " << std::quoted(car) << '\n';
    if(!state.economy.aquarium.empty())
        out << "AQUARIUM " << std::quoted(state.economy.aquarium) << '\n';
    if(!state.economy.wearing.empty() || !state.economy.hat.empty())
        out << "WEARING " << std::quoted(state.economy.wearing) << ' ' << std::quoted(state.economy.hat) << '\n';
#ifdef OUTLAND_WATERFRONT
    if (!waterfront::write(out,state.economy.fishery,state.economy.cars)) out.setstate(std::ios::failbit);
#endif
    out << "END\n";
    out.flush();
    bool good = out.good();
    out.close();
    good = good && !out.fail();
    if (good) {
        std::filesystem::rename(temporary, destination, ec);
        good = !ec;
    }
    if (!good) {
        std::filesystem::remove(temporary, ec);
        error = "Inventory save failed; previous save kept";
    }
    return good;
}
bool LootSave::load(const ItemRegistry &registry, LootSnapshot &destination,
                    const std::string &path, std::string &error) {
    error.clear();
    std::ifstream input(path);
    LootSnapshot parsed;
    std::string token;
    int version = 0, mode = 0;
    auto fail = [&]() {
        error = "Invalid or incompatible inventory save";
        return false;
    };
    if (!(input >> token >> version >> mode) || token != "OUTLAND_LOOT" || (version != 1 && version != 2) ||
        mode != static_cast<int>(destination.mode))
        return fail();
    parsed.mode = static_cast<GameMode>(mode);
    if(parsed.mode != GameMode::Explore) parsed.economy.money=0;
#ifdef OUTLAND_WATERFRONT
    bool fishery=false;
#endif
    bool cash = false;
    bool bag = false, weapons = false, next = false, end = false;
    int count = 0;
    while (input >> token) {
        if (++count > 12000)
            return fail();
        if (token == "BAG") {
            int light = 0;
            if (bag ||
                !(input >> std::quoted(parsed.inventory.container) >> light >>
                  parsed.inventory.food_consumed >> parsed.inventory.water_consumed) ||
                light < 0 || light > 1)
                return fail();
            parsed.inventory.light = light != 0;
            bag = true;
        } else if (token == "WEAPONS") {
            int selected = 0;
            // Older saves list fewer weapons; the rest start empty.
            std::string line;
            std::getline(input, line);
            std::istringstream fields(line);
            if (weapons || !(fields >> selected) || selected < 0 ||
                selected >= static_cast<int>(combat::weapon_count))
                return fail();
            std::size_t listed = 0;
            for (int rounds = 0; fields >> rounds; ++listed)
                if (listed >= parsed.loaded.size()) return fail();
                else parsed.loaded[listed] = rounds;
            if (listed < 2 || !fields.eof())
                return fail();
            parsed.selected = static_cast<combat::WeaponId>(selected);
            weapons = true;
        } else if (token == "NEXT") {
            if (next || !(input >> parsed.world.next_drop))
                return fail();
            next = true;
        } else if (token == "ITEM") {
            ItemStack stack;
#ifdef OUTLAND_SHOPPING
            if (parsed.inventory.stacks.size() >= shopping::stack_limit ||
#else
            if (parsed.inventory.stacks.size() >= 64 ||
#endif
                !(input >> std::quoted(stack.item) >> stack.quantity))
                return fail();
            parsed.inventory.stacks.push_back(std::move(stack));
        } else if (token == "SOURCE") {
            LootSource source;
            if (parsed.world.sources.size() >= 10000 ||
                !(input >> std::quoted(source.key) >> std::quoted(source.table) >>
                  source.position.x >> source.position.y >> source.position.z))
                return fail();
            parsed.world.sources.push_back(std::move(source));
        } else if (token == "PICKUP") {
            WorldPickup pickup;
            if (parsed.world.pickups.size() >= LootWorld::max_pickups ||
                !(input >> std::quoted(pickup.id) >> std::quoted(pickup.source) >>
                  std::quoted(pickup.item) >> pickup.position.x >> pickup.position.y >>
                  pickup.position.z >> pickup.quantity >> pickup.loaded_rounds))
                return fail();
            parsed.world.pickups.push_back(std::move(pickup));
        } else if (token == "ECONOMY") {
            if(version!=2 || cash || !(input >> parsed.economy.money >> parsed.economy.restock_remaining)) return fail();
            cash=true;
        } else if (token == "STOCK") {
            economy::Stock stock;
            if(version!=2 || parsed.economy.stock.size()>=4096 || !(input >> std::quoted(stock.shop) >> std::quoted(stock.offer) >> stock.quantity)) return fail();
            parsed.economy.stock.push_back(std::move(stock));
        } else if (token == "PROPERTY") {
            std::string property;
            if(version!=2 || parsed.economy.properties.size()>=64 || !(input >> std::quoted(property))) return fail();
            parsed.economy.properties.push_back(std::move(property));
        } else if (token == "WARDROBE") {
            std::string clothes;
            if(version!=2 || parsed.economy.wardrobe.size()>=256 || !(input >> std::quoted(clothes))) return fail();
            parsed.economy.wardrobe.push_back(std::move(clothes));
        } else if (token == "CAR") {
            std::string car;
            if(version!=2 || parsed.economy.cars.size()>=40 || !(input >> std::quoted(car))) return fail();
            parsed.economy.cars.push_back(std::move(car));
        } else if (token == "AQUARIUM") {
            if(version!=2 || !parsed.economy.aquarium.empty() || !(input >> std::quoted(parsed.economy.aquarium))) return fail();
        } else if (token == "WEARING") {
            if(version!=2 || !(input >> std::quoted(parsed.economy.wearing) >> std::quoted(parsed.economy.hat))) return fail();
#ifdef OUTLAND_WATERFRONT
        } else if (token == "FISHERY") {
            if (version!=2 || fishery || !waterfront::read(input,parsed.economy.fishery,parsed.economy.cars)) return fail();
            fishery=true;
#endif
        } else if (token == "END") {
            end = true;
            break;
        } else
            return fail();
    }
    if ((version==2 && !cash) || !bag || !weapons || !next || !end || (input >> token) || input.bad() ||
        !valid(registry, parsed))
        return fail();
    destination = std::move(parsed);
    return true;
}
} // namespace outland::game::inventory
