#pragma once
#include <array>
#include <string>
#include <string_view>

// Cheat codes (Explore, the Windows PC game only; developers' builds have them too, for testing):
// typed on the keyboard while playing, no box to open - the letters are read
// as they go by, whatever else they do, and a code counts the moment its last letter is typed.
// Case doesn't matter.
//
//   SUPERPOLICO   the Super Cop suit, unlocked and put on at once (game::wardrobe::super_cop_look)
//   MILIONULO     a million kronoj ("milionulo": a millionaire)
namespace outland::game::cheats {

enum class Cheat : unsigned char { None, SuperCop, Million };
struct CheatCode {
    std::string_view code;
    Cheat cheat;
};
inline constexpr std::array<CheatCode, 2> codes{{{"SUPERPOLICO", Cheat::SuperCop}, {"MILIONULO", Cheat::Million}}};
inline constexpr long long million = 1'000'000;

class CheatCodes {
public:
    // One typed character (a codepoint, as raylib's GetCharPressed gives it).
    Cheat type(int codepoint) {
        if (codepoint >= 'a' && codepoint <= 'z') codepoint -= 'a' - 'A';
        if (codepoint < 'A' || codepoint > 'Z') {recent_.clear(); return Cheat::None;}
        recent_ += static_cast<char>(codepoint);
        if (recent_.size() > 16) recent_.erase(0, recent_.size() - 16);
        for (const auto& c : codes)
            if (recent_.size() >= c.code.size() && std::string_view(recent_).substr(recent_.size() - c.code.size()) == c.code) {
                recent_.clear();
                return c.cheat;
            }
        return Cheat::None;
    }
    void clear() { recent_.clear(); }

private:
    std::string recent_;
};

} // namespace outland::game::cheats
