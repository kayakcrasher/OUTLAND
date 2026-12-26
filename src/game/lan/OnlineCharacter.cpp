#include "outland/game/lan/OnlineCharacter.hpp"
#include <iomanip>
#include <random>
#include <sstream>

namespace outland::game::lan {

std::string serialise(const OnlineCharacter& who) {
    std::ostringstream out;
    out << "OUTLAND_ONLINE 1\nNAME " << std::quoted(who.name) << "\nLOOK " << std::quoted(who.look) << "\nKEY " << who.key << "\nEND\n";
    return out.str();
}

bool parse(const std::string& text, OnlineCharacter& who) {
    std::istringstream in(text);
    std::string token;
    int version = 0;
    if (!(in >> token >> version) || token != "OUTLAND_ONLINE" || version != 1) return false;
    OnlineCharacter read;
    bool end = false;
    while (!end && in >> token) {
        if (token == "NAME") in >> std::quoted(read.name);
        else if (token == "LOOK") in >> std::quoted(read.look);
        else if (token == "KEY") in >> read.key;
        else if (token == "END") end = true;
        else return false;
    }
    if (!end || !in || !read.made() || read.name.size() > 64 || read.look.size() > 64) return false;
    who = std::move(read);
    return true;
}

std::string character_path(const std::string& online_loot) { return online_loot + ".character"; }

std::uint64_t new_key() {
    std::random_device device;
    return ((static_cast<std::uint64_t>(device()) << 32) | device()) | 1U;
}

}
