#include "outland/game/inventory/ItemRegistry.hpp"
#include "outland/game/inventory/Inventory.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cmath>
#include <string_view>
namespace outland::game::inventory {
namespace {
std::vector<std::string> columns(std::string line) {
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    std::vector<std::string> out;
    std::stringstream stream(line);
    std::string value;
    while (std::getline(stream, value, '\t'))
        out.push_back(value);
    if (!line.empty() && line.back() == '\t')
        out.emplace_back();
    return out;
}
bool integer(const std::string &s, int &value) {
    try {
        std::size_t used = 0;
        value = std::stoi(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}
bool number(const std::string &s, float &value) {
    try {
        std::size_t used = 0;
        value = std::stof(s, &used);
        return used == s.size() && std::isfinite(value);
    } catch (...) {
        return false;
    }
}
bool identifier(const std::string &s) {
    return !s.empty() && s.size() < 100 &&
           std::all_of(
               s.begin(), s.end(),
               [](unsigned char c) {
                   return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
               });
}
} // namespace
bool valid_text(const std::string &value) {
    return value.size() <= 1024 && std::none_of(value.begin(), value.end(),
                                                [](unsigned char c) { return c < 32 || c == 127; });
}
float pickup_unit_scale(BoundingBox bounds) {
    const float x=bounds.max.x-bounds.min.x,y=bounds.max.y-bounds.min.y,z=bounds.max.z-bounds.min.z;
    if(!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) || x<0 || y<0 || z<0) return 0;
    const float extent=std::max({x,y,z});
    return extent>.000001F ? 1/extent : 0;
}
const char *category_name(ItemCategory c) {
    switch (c) {
    case ItemCategory::Food:
        return "Food";
    case ItemCategory::Water:
        return "Water";
    case ItemCategory::Medical:
        return "Medical";
    case ItemCategory::Ammo:
        return "Ammo";
    case ItemCategory::Weapon:
        return "Weapon";
    case ItemCategory::Container:
        return "Container";
    case ItemCategory::Furniture:
        return "Furniture";
    default:
        return "Utility";
    }
}
const ItemDefinition *ItemRegistry::find(const std::string &id) const {
    const auto it =
        std::find_if(items_.begin(), items_.end(), [&](const auto &item) { return item.id == id; });
    return it == items_.end() ? nullptr : &*it;
}
const LootTable *ItemRegistry::table(const std::string &id, bool zombie) const {
    const auto it = std::find_if(tables_.begin(), tables_.end(), [&](const auto &t) {
        return t.id == id && t.zombie == zombie && !t.royale;
    });
    return it == tables_.end() ? nullptr : &*it;
}
const LootTable *ItemRegistry::table(const std::string &id, LootMode mode) const {
    if (mode == LootMode::Royale) {
        const auto it = std::find_if(tables_.begin(), tables_.end(),
                                     [&](const auto &t) { return t.id == id && t.royale; });
        if (it != tables_.end())
            return &*it;
    }
    return table(id, mode == LootMode::Zombie);
}
const ItemDefinition *ItemRegistry::ammo_for(const ItemDefinition &firearm) const {
    if (firearm.category != ItemCategory::Weapon || !firearm.weapon)
        return nullptr;
    for (const auto &item : items_)
        if (item.category == ItemCategory::Ammo && item.weapon == combat::ammo_of(*firearm.weapon))
            return &item;
    return nullptr;
}
const char *loot_mode_name(LootMode mode) {
    return mode == LootMode::Zombie ? "zombie" : mode == LootMode::Royale ? "royale" : "normal";
}
std::string ItemRegistry::table_for_marker(const std::string &id) const {
    std::string result = "general";
    std::size_t length = 0;
    for (const auto &table : tables_)
        for (const std::string prefix : {"creator_marker_loot_spawn_", "loot_spawn_"}) {
            const auto token = prefix + table.id;
            if (token.size() > length && (id == token || id.starts_with(token + "_"))) {
                result = table.id;
                length = token.size();
            }
        }
    return result;
}
bool ItemRegistry::load(const std::string &item_path, const std::string &table_path,
                        std::string &error) {
    error.clear();
    ItemRegistry parsed;
    std::ifstream input(item_path);
    std::string line;
    auto fail = [&](const std::string &reason) {
        error = reason;
        return false;
    };
    if (!input || !std::getline(input, line) ||
        columns(line) != std::vector<std::string>{"id", "name", "category", "model", "stack",
                                                  "size", "action", "value", "weapon", "capacity",
                                                  "requires", "starting_quantity",
                                                  "starting_loaded"})
        return fail("Invalid item manifest header");
    const std::vector<std::string> categories{"food",   "water",   "medical",  "ammo",
                                              "weapon", "utility", "container", "furniture"},
        actions{"none", "eat", "drink", "heal", "ammo", "equip", "container", "light"};
    while (std::getline(input, line)) {
        if (line.empty() || line.starts_with('#'))
            continue;
        const auto c = columns(line);
        if (c.size() != 13)
            return fail("Invalid item columns");
        ItemDefinition item;
        item.id = c[0];
        item.name = c[1];
        item.model = c[3];
        item.requires_item = c[10];
        const auto category = std::find(categories.begin(), categories.end(), c[2]),
                   action = std::find(actions.begin(), actions.end(), c[6]);
        if (!identifier(item.id) || parsed.find(item.id) || item.name.empty() ||
            !valid_text(item.name) || category == categories.end() || action == actions.end() ||
            !integer(c[4], item.stack_size) || item.stack_size < 1 || item.stack_size > 999 ||
            !number(c[5], item.size) || item.size < .03F || item.size > 3 ||
            !number(c[7], item.value) || item.value < 0 || item.value > 1000 ||
            !integer(c[9], item.capacity_bonus) || item.capacity_bonus < 0 ||
            item.capacity_bonus > 52)
            return fail("Invalid item definition: " + item.id);
        item.category = static_cast<ItemCategory>(category - categories.begin());
        item.action = static_cast<ItemAction>(action - actions.begin());
        if (!valid_text(item.model) ||
            (!item.model.empty() && (!item.model.starts_with("assets/verda/") ||
                                     std::filesystem::path(item.model).extension() != ".glb" ||
                                     item.model.find('\\') != std::string::npos)))
            return fail("Unsafe item model path");
        for (const auto &part : std::filesystem::path(item.model))
            if (part == ".." || part == ".")
                return fail("Unsafe item model path");
        if (combat::WeaponId id{}; combat::weapon_from_item(c[8], id))
            item.weapon = id;
        else if (!c[8].empty())
            return fail("Unknown weapon compatibility");
        const bool firearm = item.category == ItemCategory::Weapon,
                   ammo = item.category == ItemCategory::Ammo;
        if ((item.model.empty() && !firearm) || !integer(c[11], item.starting_quantity) ||
            !integer(c[12], item.starting_loaded) || item.starting_quantity < 0 ||
            item.starting_quantity > 999 || item.starting_loaded < 0 ||
            (!firearm && item.starting_loaded != 0) ||
            (firearm && (!item.weapon || item.starting_quantity > 1 ||
                         item.starting_loaded > combat::definition(*item.weapon).magazine)))
            return fail("Invalid starter items");
        if ((firearm || ammo) != item.weapon.has_value() ||
            (firearm && (item.stack_size != 1 || item.action != ItemAction::Equip)) ||
            (ammo && item.action != ItemAction::Ammo) ||
            (item.action == ItemAction::Container && item.category != ItemCategory::Container) ||
            (item.action == ItemAction::Heal && item.category != ItemCategory::Medical) ||
            (item.action == ItemAction::Equip && !firearm) ||
            (item.action == ItemAction::Ammo && !ammo))
            return fail("Incompatible item action: " + item.id);
        if ((item.action == ItemAction::Eat && item.category != ItemCategory::Food) ||
            (item.action == ItemAction::Drink && item.category != ItemCategory::Water) ||
            (item.action == ItemAction::Light && item.category != ItemCategory::Utility) ||
            ((item.action == ItemAction::Eat || item.action == ItemAction::Drink ||
              item.action == ItemAction::Heal) &&
             item.value <= 0))
            return fail("Invalid item effect");
        parsed.items_.push_back(std::move(item));
        if (parsed.items_.size() > 1024)
            return fail("Too many items");
    }
    if (input.bad() || parsed.items_.empty())
        return fail("Cannot read items");
    for (const auto &item : parsed.items_)
        if (!item.requires_item.empty() &&
            (!parsed.find(item.requires_item) || item.requires_item == item.id ||
             item.action != ItemAction::Light ||
             parsed.find(item.requires_item)->category != ItemCategory::Utility))
            return fail("Missing use requirement");
    Inventory starter;
    for (const auto &item : parsed.items_)
        if (starter.add(parsed, item.id, item.starting_quantity) != item.starting_quantity)
            return fail("Starter inventory exceeds capacity or duplicates a weapon");
    input.close();
    input.open(table_path);
    if (!input || !std::getline(input, line) ||
        columns(line) !=
            std::vector<std::string>{"table", "mode", "item", "min", "max", "weight", "rolls"})
        return fail("Invalid loot table header");
    while (std::getline(input, line)) {
        if (line.empty() || line.starts_with('#'))
            continue;
        const auto c = columns(line);
        if (c.size() != 7 || !identifier(c[0]) || (c[1] != "normal" && c[1] != "zombie" && c[1] != "royale") ||
            !parsed.find(c[2]))
            return fail("Invalid loot table entry");
        LootEntry entry;
        entry.item = c[2];
        int rolls = 0;
        if (!integer(c[3], entry.minimum) || !integer(c[4], entry.maximum) ||
            !integer(c[5], entry.weight) || !integer(c[6], rolls) || entry.minimum < 1 ||
            entry.maximum < entry.minimum || entry.maximum > 999 || entry.weight < 1 ||
            entry.weight > 10000 || rolls < 1 || rolls > 8)
            return fail("Invalid loot quantities");
        if (parsed.find(entry.item)->category == ItemCategory::Weapon && entry.maximum != 1)
            return fail("Firearm pickups must be individual");
        const bool zombie = c[1] == "zombie", royale = c[1] == "royale";
        auto found = std::find_if(parsed.tables_.begin(), parsed.tables_.end(), [&](const auto &t) {
            return t.id == c[0] && t.zombie == zombie && t.royale == royale;
        });
        if (found == parsed.tables_.end()) {
            parsed.tables_.push_back({c[0], zombie, royale, rolls, {}});
            found = std::prev(parsed.tables_.end());
        }
        if (found->rolls != rolls || found->entries.size() >= 128)
            return fail("Inconsistent loot table");
        found->entries.push_back(std::move(entry));
    }
    if (input.bad() || !parsed.table("general", false) || !parsed.table("general", true))
        return fail("Missing general loot tables");
    for (const auto &t : parsed.tables_)
        if (!parsed.table(t.id, !t.zombie) || !parsed.table(t.id, false))
            return fail("Missing mode variant: " + t.id);
    *this = std::move(parsed);
    return true;
}

Rarity rarity_of(const std::string& item) {
    static const std::vector<std::pair<std::string_view, Rarity>> tiers{
        {"sniper", Rarity::Epic}, {"scope_4x", Rarity::Epic}, {"vest_heavy", Rarity::Epic}, {"vest_tactical", Rarity::Epic},
        {"smg", Rarity::Rare}, {"shotgun", Rarity::Rare}, {"scope_2x", Rarity::Rare}, {"vest_light", Rarity::Rare},
        {"antibiotics", Rarity::Rare}, {"backpack", Rarity::Rare},
        {"pistol", Rarity::Uncommon}, {"hunting_rifle", Rarity::Uncommon}, {"red_dot_sight", Rarity::Uncommon},
        {"frag_grenade", Rarity::Uncommon}, {"bandage", Rarity::Uncommon}, {"antiseptic", Rarity::Uncommon},
        {"trunk", Rarity::Uncommon}, {"sniper_ammo", Rarity::Uncommon},
    };
    for (const auto& [id, tier] : tiers) if (item == id) return tier;
    return Rarity::Common;
}
const char* rarity_name(Rarity rarity) {
    switch (rarity) {
        case Rarity::Epic: return "EPIC";
        case Rarity::Rare: return "RARE";
        case Rarity::Uncommon: return "UNCOMMON";
        default: return "COMMON";
    }
}
}
