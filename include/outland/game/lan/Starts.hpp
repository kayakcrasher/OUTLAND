#pragma once
// Where each player starts a LAN match on the shared island (LAN stage 1, docs/lan-play.md; 12 players for now): every slot in a
// different town while towns last - the six main towns first (shuffled by the match's seed), then the villages
// and hamlets - on open public ground: not in a building or shop, not on a road, not in the water, not on a
// ranch, and never within 8 m of another player's start.
//
// Pure: the same region, seed and slot give the same answer in every game, so nobody has to send it.
#include "outland/world/VerdaRegion.hpp"
#include <raylib.h>
#include <cstdint>
#include <string>

namespace outland::game::lan {

struct Start {
    std::string town;    // the settlement's id (e.g. "port_luma")
    std::string name;    // its name, as the game shows it (e.g. "Porto Luma")
    Vector3 feet{};      // where the player's feet go
    float yaw{};         // facing the middle of the town (degrees, the game's yaw)
};

Start start_for(const world::VerdaRegion& region, std::uint64_t seed, std::uint8_t slot);

// The places, in the order slots fill them before the seed shuffles each group: the six main towns, then the rest.
inline constexpr const char* main_towns[]{"capital_verda", "village_espera", "port_luma", "south_haven", "west_roka", "fora_haveno"};
inline constexpr const char* other_places[]{"village_lumkabo", "island_marstono", "ferarbaro_sovagejo", "beach_espera_strando",
                                            "hamlet_ruldomaro", "hamlet_vojrando", "hamlet_pinejo", "hamlet_sablovalo"};

}  // namespace outland::game::lan
