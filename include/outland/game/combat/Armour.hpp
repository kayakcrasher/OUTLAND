#pragma once
#include <array>

// What the player's armour soaks of every bullet, blast and bite (Explore and the survival modes).
//
//   I    Light vest (vest_light)                     30%
//   II   Plate carrier (vest_heavy); an officer on duty wears one   45%
//   III  Tactical armour (vest_tactical): the Policio's, from Serĝento, or Armilejo's   60%
//   IV   The Super Cop suit (game::wardrobe::super_cop_look), whenever it is worn          90%
namespace outland::game::combat {

struct ArmourTier {
    const char* label;   // on the HUD
    float soak;          // the part of the damage it takes
};
inline constexpr std::array<ArmourTier, 5> armour_tiers{{
    {"", 0.0F}, {"ARMOUR I", .30F}, {"ARMOUR II", .45F}, {"ARMOUR III", .60F}, {"SUPER COP", .90F},
}};
inline constexpr int super_cop_armour = 4;

// The best of what the player has: the vests in the bag, the officer's issue on duty, the suit.
[[nodiscard]] constexpr int armour_level(bool light, bool heavy, bool tactical, bool on_duty, bool super_cop) {
    if (super_cop) return super_cop_armour;
    if (tactical) return 3;
    if (heavy || on_duty) return 2;
    return light ? 1 : 0;
}
[[nodiscard]] constexpr float armour_soak(int level) {
    return level <= 0 ? 0.0F : armour_tiers[static_cast<unsigned>(level < 4 ? level : 4)].soak;
}

} // namespace outland::game::combat
