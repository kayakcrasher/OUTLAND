#pragma once
#include "outland/game/inventory/Inventory.hpp"

namespace outland::game::shopping {
constexpr int reserve_limit=64;
// The item registry permits up to 52 bonus slots on a container.
constexpr int stack_limit=inventory::Inventory::base_capacity+52+reserve_limit;
inline int used(const inventory::Inventory& bag,const inventory::ItemRegistry& items) {
    int slots=0;
    for(const auto& stack:bag.state().stacks) {
        const auto* item=items.find(stack.item);
        if(!item || item->category!=inventory::ItemCategory::Ammo) ++slots;
    }
    return slots;
}
}
