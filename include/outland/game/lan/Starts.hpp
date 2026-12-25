#pragma once
// Where each player starts a LAN match on the shared island (LAN stage 1, docs/lan-play.md; 12 players for now): every slot in a
// different town while towns last - the six main towns first (shuffled by the match's seed), then the villages
// and hamlets - on open public ground: not in a building or shop, not on a road, not in the water, not on a
// ranch, and never within 8 m of another player's start.
//
// Pure: the same region, seed and slot give the same answer in every game. The choices are integers (the seed's
// shuffles, a table of directions); the checks are against the world's own floats, so a start that sits right on a
// check's edge could, in principle, round the other way on another machine's maths. Each player only needs their
// own start; if every player's start must match exactly everywhere, the host sends them (LAN's Start message).
#include "outland/world/VerdaRegion.hpp"
#include <raylib.h>
#include <cstdint>
#include <string>
#include <vector>

namespace outland::game::lan {

struct Start {
    std::string town;    // the settlement's id (e.g. "port_luma")
    std::string name;    // its name, as the game shows it (e.g. "Porto Luma")
    Vector3 feet{};      // where the player's feet go
    float yaw{};         // toward the middle of the town, or the nearest way with 4.5 m clear behind for the camera
};

Start start_for(const world::VerdaRegion& region, std::uint64_t seed, std::uint8_t slot);
// Every slot's start, 0 to count - 1, in one go (start_for works out every slot before its own: call this to
// place several).
std::vector<Start> starts_for(const world::VerdaRegion& region, std::uint64_t seed, std::size_t count);

// The places, in the order slots fill them before the seed shuffles each group: the six main towns, then the rest.
inline constexpr const char* main_towns[]{"capital_verda", "village_espera", "port_luma", "south_haven", "west_roka", "fora_haveno"};
inline constexpr const char* other_places[]{"village_lumkabo", "island_marstono", "ferarbaro_sovagejo", "beach_espera_strando",
                                            "hamlet_ruldomaro", "hamlet_vojrando", "hamlet_pinejo", "hamlet_sablovalo"};

}  // namespace outland::game::lan
