#pragma once
#include "outland/net/LanProtocol.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace outland::game::inventory { class ItemRegistry; class LootWorld; }

// What has happened to the island's loot since the LAN game began: what people took, and what they
// put down that still lies there. Somebody who joins later (or comes round after dying) is told all
// of it, so nobody finds a gun that was picked up an hour ago.
namespace outland::game::lan {

class SharedLoot {
public:
    static constexpr std::size_t most_taken = 8192;
    void clear() { taken_.clear(); dropped_.clear(); }
    void took(const net::Taken& taken);
    void put_down(const net::Dropped& dropped);
    [[nodiscard]] std::vector<net::Taken> taken() const;
    [[nodiscard]] const std::vector<net::Dropped>& dropped() const { return dropped_; }
    // Everything of it, onto a world as it was at the start.
    void apply(inventory::LootWorld& world, const inventory::ItemRegistry& items) const;
private:
    std::unordered_map<std::string, std::uint16_t> taken_;   // pickup -> how much is left
    std::vector<net::Dropped> dropped_;
};

}
