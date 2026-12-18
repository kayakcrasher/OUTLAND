#pragma once
#include "outland/game/economy/Economy.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace outland::characters { class CharacterRegistry; }

// What Vestaĵejo Verda sells: every set of clothes on the island. A look is a whole outfit - one
// of the civilian bodies (each is dressed differently), or La Verda Mano's own clothes on their
// body (the white shirt with the green hand, the officers' charcoal suit; members only). A hat
// goes with any look: the Vakeroj's cattleman hat, the patrol's tan campaign hat.
//
// What you own and what you have on are kept in the save (economy::EconomyState: wardrobe,
// wearing, hat). The clothes you started in are always yours, free.
namespace outland::game::wardrobe {

struct Look {
    std::string id;          // "look_character_07", "look_verda_mano_kapo"
    std::string name;        // shown in the shop
    std::string character;   // the body (characters::CharacterRegistry id)
    std::string outfit;      // a texture swapped onto that body ("" for its own), see outfit_path
    int price{0};            // kronoj
    bool green_hand{false};  // sold only to La Verda Mano
    bool armilejo{false};    // merchandise sold at Armilejo, the gun shops (the Armo shirt), not here
    bool police{false};      // issued by the Policio (the Super Cop suit), never sold
};
struct Hat {
    std::string id, name, model;
    int price{0};
};

inline constexpr std::string_view green_hand_body = "character_05";
// The Armo shirt: bought at Armilejo as the shop item `armo_shirt_item`, it goes straight into
// the wardrobe as this look (on the dress-shirt body, the shirt Verdan green with Armo's face).
inline constexpr std::string_view armo_shirt_look = "look_armo_shirt";
inline constexpr std::string_view armo_shirt_item = "armo_shirt";
// The Super Cop suit: the Policio's armoured body suit, on the uniformed officer's body, VERDA
// POLICO and a Verdan flag across the back. Issued to an officer who makes Serĝento (police rank
// super_cop_rank, halfway up the five), never sold; it is the best armour on the island
// (game::combat::super_cop_armour) whenever it is worn.
inline constexpr std::string_view super_cop_look = "look_super_cop";
inline constexpr std::string_view super_cop_body = "character_17_police";
inline constexpr int super_cop_rank = 2;
std::string outfit_path(std::string_view outfit);   // "verda_mano_kapo" -> its PNG

class Catalogue {
public:
    // Every civilian body in the registry (in the manifest's order, the player's own first),
    // then the Green Hand's two, then the Armo shirt (Armilejo's, sold there).
    void build(const characters::CharacterRegistry& registry);
    const std::vector<Look>& looks() const { return looks_; }
    const std::vector<Hat>& hats() const { return hats_; }
    const Look* look(std::string_view id) const;
    const Hat* hat(std::string_view id) const;
    const std::string& own_clothes() const { return own_; }   // the player's starting look
private:
    std::vector<Look> looks_;
    std::vector<Hat> hats_;
    std::string own_;
};

bool owns(const economy::EconomyState& state, const Catalogue& catalogue, std::string_view id);
// The look the player has on (their own clothes when nothing else is).
const Look* wearing(const economy::EconomyState& state, const Catalogue& catalogue);
const Hat* wearing_hat(const economy::EconomyState& state, const Catalogue& catalogue);

// Buy a look or hat (all or nothing) and put it on; already yours: just put it on. Returns what
// to tell the player.
std::string buy(economy::EconomyState& state, const Catalogue& catalogue, std::string_view id, bool green_hand_member);
// Put on something you own (a look, a hat, or "" for no hat). False if it is not yours.
bool wear(economy::EconomyState& state, const Catalogue& catalogue, std::string_view id);
void take_off_hat(economy::EconomyState& state);
// Hand over a look bought elsewhere (the Armo shirt from Armilejo): it is yours, and you put it on.
// Returns what to tell the player ("" if there is no such look).
std::string give(economy::EconomyState& state, const Catalogue& catalogue, std::string_view id);

} // namespace outland::game::wardrobe
