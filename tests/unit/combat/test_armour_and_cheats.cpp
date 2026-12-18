#include "outland/game/cheats/CheatCodes.hpp"
#include "outland/game/combat/Armour.hpp"
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {std::cerr << "FAIL: " << what << '\n'; ++failures;}
}
outland::game::cheats::Cheat type(outland::game::cheats::CheatCodes& codes, std::string_view text) {
    auto last = outland::game::cheats::Cheat::None;
    for (const char c : text) last = codes.type(c);
    return last;
}
}

int main() {
    using namespace outland::game;
    // Armour: each tier better than the one below, the suit the best of all.
    check(combat::armour_level(false, false, false, false, false) == 0, "nothing on: no armour");
    check(combat::armour_level(true, false, false, false, false) == 1, "a light vest: armour I");
    check(combat::armour_level(true, true, false, false, false) == 2, "a plate carrier beats a light vest");
    check(combat::armour_level(false, false, false, true, false) == 2, "an officer on duty wears armour II");
    check(combat::armour_level(true, true, true, true, false) == 3, "tactical armour: armour III");
    check(combat::armour_level(false, false, false, false, true) == combat::super_cop_armour, "the Super Cop suit, on its own: armour IV");
    for (int k = 1; k < static_cast<int>(combat::armour_tiers.size()); ++k)
        check(combat::armour_soak(k) > combat::armour_soak(k - 1) && combat::armour_soak(k) < 1, "each tier soaks more, none all");
    check(combat::armour_soak(4) == .90F && combat::armour_soak(9) == .90F && combat::armour_soak(-1) == 0, "the suit soaks 90%; out of range is safe");

    // Cheats: typed as they go, any case, inside other typing.
    cheats::CheatCodes codes;
    check(type(codes, "SUPERPOLICO") == cheats::Cheat::SuperCop, "SUPERPOLICO: the Super Cop suit");
    for (const auto& c : cheats::codes) check(c.code.find('M') == std::string_view::npos, "no code has an M (M closes the map they are typed on)");
    check(type(codes, "trezoro") == cheats::Cheat::Million, "trezoro, lower case: a million");
    check(type(codes, "wasdwwTREZORO") == cheats::Cheat::Million, "a code typed in the middle of walking about");
    check(type(codes, "TREZOR") == cheats::Cheat::None && codes.type('X') == cheats::Cheat::None, "one letter wrong: nothing");
    check(type(codes, "SUPER POLICO") == cheats::Cheat::None, "a space breaks it");
    check(type(codes, "TREZORO") == cheats::Cheat::Million && codes.type('O') == cheats::Cheat::None, "a code counts once");
    check(cheats::million == 1000000, "a million kronoj");
    if (failures) return EXIT_FAILURE;
    std::cout << "armour and cheats: ok\n";
    return EXIT_SUCCESS;
}
