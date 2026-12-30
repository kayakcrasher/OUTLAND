// HUD text in the X-system: raylib's default font has no ĉ ĝ ĥ ĵ ŝ ŭ.
#include "outland/ui/HudText.hpp"
#include <iostream>
#include <string>

namespace {
int failures = 0;
void check(const std::string& got, const std::string& want) {
    if (got != want) { ++failures; std::cerr << "FAIL: got \"" << got << "\", want \"" << want << "\"\n"; }
}
} // namespace

int main() {
    using outland::ui::x_system;
    check(x_system("Freŝa"), "Fresxa");
    check(x_system("FIŜMERKATO"), "FISXMERKATO");
    check(x_system("Ĉe la Maro"), "Cxe la Maro");
    check(x_system("ĈE LA MARO"), "CXE LA MARO");
    check(x_system("Garaĝo ĉe la Maro"), "Garagxo cxe la Maro");
    check(x_system("ĥoro ĵus aŭto"), "hxoro jxus auxto");
    check(x_system("Lanĉejo Roka, 300 kr"), "Lancxejo Roka, 300 kr");
    check(x_system("Café"), "Café");   // other accents stay
    check(x_system("plain"), "plain");
    if (outland::ui::needs_x_system("plain") || !outland::ui::needs_x_system("ŝ")) { ++failures; std::cerr << "FAIL: needs_x_system\n"; }
    // A long message in rows that fit (BUG-079): nothing lost, nothing too wide, a long word on its own.
    const auto letters = [](const std::string& s) { return static_cast<float>(s.size()); };
    const std::string call = "Speeder through Verda: a midnight black Sedano, plate VRD-228A. Pull him over";
    std::string joined;
    for (const auto& row : outland::ui::wrap_text(call, 24, letters)) {
        if (row.size() > 24) { ++failures; std::cerr << "FAIL: too wide: " << row << "\n"; }
        joined += (joined.empty() ? "" : " ") + row;
    }
    check(joined, call);
    const auto long_word = outland::ui::wrap_text("a transportkompanio b", 6, letters);
    if (long_word.size() != 3) { ++failures; std::cerr << "FAIL: a long word on its own\n"; }
    check(long_word[1], "transportkompanio");
    if (!outland::ui::wrap_text("", 6, letters).empty() || outland::ui::wrap_text("short", 6, letters).size() != 1) { ++failures; std::cerr << "FAIL: short\n"; }
    // The shop lists' small print (BUG-085): as big as fits, then two rows of the smallest.
    const auto wide = [](const std::string& s, float size) { return static_cast<float>(s.size()) * size * .5F; };
    const auto one = outland::ui::fit_text("tank full", 100, 14, 10, wide);
    const auto shrunk = outland::ui::fit_text("a rowing boat, a dinghy", 130, 14, 10, wide);
    const std::string garage = "the door opens for you alone; what you park inside is kept, repaired and filled up";
    const auto rows = outland::ui::fit_text(garage, 330, 14, 10.5F, wide);
    if (one.size != 14 || one.rows.size() != 1 || shrunk.rows.size() != 1 || shrunk.size >= 14 || shrunk.size < 10 || rows.size != 10.5F ||
        rows.rows.size() != 2) { ++failures; std::cerr << "FAIL: fit_text\n"; }
    for (const auto& row : rows.rows) if (wide(row, rows.size) > 330) { ++failures; std::cerr << "FAIL: past the panel: " << row << "\n"; }
    if (failures) return 1;
    std::cout << "hud text ok\n";
    return 0;
}
