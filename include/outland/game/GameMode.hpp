#pragma once

namespace outland::game {

// (Numbered: saves and LAN lobbies carry the number. 2 was Zombie Survival, retired to
// archive/zombie-survival: its saves read as no mode at all.)
enum class GameMode {
    Home = 0,
    BattleRoyale = 1,
    Explore = 3,
    DevLab = 4
};

const char* game_mode_name(
    GameMode mode
);

} // namespace outland::game
