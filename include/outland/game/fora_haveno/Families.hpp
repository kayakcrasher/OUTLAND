#pragma once
#include "outland/game/economy/Homes.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include <string>
#include <vector>

// Fora Haveno's two families (docs/fora-haveno.md, wiki/Fora-Haveno.md): the one that runs the tackle
// shop, the boat repair shed and the towboat between them, and the one that keeps the lighthouse and
// lives beside it. Their names are drawn like everyone's; none are fixed.
namespace outland::game::fora_haveno {
int household(const std::string& building);     // how many live in one of their homes; 0: not theirs
bool trade(const std::string& building);        // a home of the family with the shop, shed and towboat
bool keepers(const std::string& building);      // the lighthouse keepers' house
bool post(const std::string& building);         // a place only they work at
// Gives each of them their work; returns who has it.
std::vector<int> settle(life::Island& island);
// A keeper's day: the evening watch, the night watch, or the day's upkeep (Resident::shift 0, 1, 2).
std::vector<life::Block> watch(const life::Resident& keeper, life::Weekday day);
// Who runs the family trade: their surname (empty where the town is not built).
std::string trade_name(const life::Island& island);
// The empty house the towboat's skipper lends: not for sale.
economy::Listing lodging();
}
