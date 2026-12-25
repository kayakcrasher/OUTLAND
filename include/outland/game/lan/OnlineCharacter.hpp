#pragma once
#include <cstdint>
#include <string>

// Who the player is in LAN play: a name, how they look, and a number their friends' games know them
// by (so they get their old place back). Kept beside the online character's own save, away from the
// campaign's slots. docs/lan-play.md
namespace outland::game::lan {

struct OnlineCharacter {
    std::string name, look;     // look: a game::wardrobe id
    std::uint64_t key{0};
    [[nodiscard]] bool made() const { return !name.empty() && key != 0; }
};

std::string serialise(const OnlineCharacter& who);
bool parse(const std::string& text, OnlineCharacter& who);   // false (and `who` untouched) for anything else
std::string character_path(const std::string& online_loot);  // "online.loot" -> its character file
std::uint64_t new_key();

}
