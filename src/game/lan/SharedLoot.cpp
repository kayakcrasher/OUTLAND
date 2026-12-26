#include "outland/game/lan/SharedLoot.hpp"
#include "outland/game/inventory/ItemRegistry.hpp"
#include "outland/game/inventory/LootWorld.hpp"
#include <algorithm>

namespace outland::game::lan {

void SharedLoot::took(const net::Taken& taken) {
    const auto lying = std::find_if(dropped_.begin(), dropped_.end(), [&](const net::Dropped& d) { return d.pickup == taken.pickup; });
    if (lying != dropped_.end()) {
        if (taken.remaining == 0) dropped_.erase(lying);
        else lying->quantity = std::min(lying->quantity, taken.remaining);
        return;
    }
    if (const auto known = taken_.find(taken.pickup); known != taken_.end()) known->second = std::min(known->second, taken.remaining);
    else if (taken_.size() < most_taken) taken_.emplace(taken.pickup, taken.remaining);
}

void SharedLoot::put_down(const net::Dropped& dropped) {
    if (dropped_.size() >= inventory::LootWorld::max_pickups) return;
    if (std::none_of(dropped_.begin(), dropped_.end(), [&](const net::Dropped& d) { return d.pickup == dropped.pickup; })) dropped_.push_back(dropped);
}

std::vector<net::Taken> SharedLoot::taken() const {
    std::vector<net::Taken> out;
    out.reserve(taken_.size());
    for (const auto& [pickup, remaining] : taken_) out.push_back({pickup, remaining});
    return out;
}

void SharedLoot::apply(inventory::LootWorld& world, const inventory::ItemRegistry& items) const {
    for (const auto& d : dropped_) world.drop(items, d.item, d.quantity, d.position, d.loaded, d.pickup);
    for (const auto& [pickup, remaining] : taken_) world.taken_elsewhere(pickup, remaining);
}

}
