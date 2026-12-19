#pragma once
#include "outland/game/fishing/Fishing.hpp"
#include <iosfwd>
#include <map>
#include <string>
#include <vector>

namespace outland::game::waterfront {
struct Fishery {
    fishing::Journal journal;
    std::map<std::string,std::vector<fishing::Catch>> holds;
};

// Owned vehicles are saved in purchase order. Runtime IDs change at launch.
// Unowned boats retain cargo only for the current session.
template<class Fleet>
std::string key(const Fleet& fleet, const std::string& id) {
    for (std::size_t i=0; i<fleet.size(); ++i)
        if (!id.empty() && fleet[i].vehicle==id) return "#"+std::to_string(i);
    return id;
}
template<class Fleet>
std::string current(const Fleet& fleet, const std::string& key) {
    if (!key.starts_with('#')) return key;
    for (std::size_t i=0; i<fleet.size(); ++i)
        if (key=="#"+std::to_string(i)) return fleet[i].vehicle;
    return {};
}
int price(const fishing::Catch&, int base);
bool write(std::ostream&, const Fishery&, const std::vector<std::string>& cars);
bool read(std::istream&, Fishery&, const std::vector<std::string>& cars);
}
