// Prompts name the button the player presses, not "USE".
#include "outland/input/Prompts.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>

using outland::input::prompts::with_keys;

int main() {
    assert(with_keys("USE to talk", "[E]") == "[E] to talk");
    assert(with_keys("Home: Uncle Ron's house - USE by the bed: SLEEP", "[E]") == "Home: Uncle Ron's house - [E] by the bed: SLEEP");
    assert(with_keys("E / USE: SLEEP UNTIL MORNING", "[E]") == "[E]: SLEEP UNTIL MORNING");
    assert(with_keys("E - Buy a car", "[Y]") == "[Y] - Buy a car");
    assert(with_keys("USE - continue  (2/5)", "[Y]") == "[Y] - continue  (2/5)");
    assert(with_keys("Lie down on the bunk (USE) and sleep", "[F]") == "Lie down on the bunk ([F]) and sleep");
    assert(with_keys("6000 kr  ·  USE to buy", "[E]") == "6000 kr  ·  [E] to buy");
    // Words that merely contain the letters, and text with no prompt, are left alone.
    assert(with_keys("USED CARS, BUSES and a MUSEUM", "[E]") == "USED CARS, BUSES and a MUSEUM");
    assert(with_keys("Every gun", "[E]") == "Every gun");
    assert(with_keys("ELEVATOR - E - up", "[E]") == "ELEVATOR - E - up");
    // On a touch screen the on-screen button reads USE: nothing changes.
    assert(with_keys("USE to talk", "USE") == "USE to talk");
    // The frame's label, and the pointer passed through untouched when there is nothing to change.
    outland::input::prompts::set_use_label("[E]");
    const char* plain = "Picked up 3 water";
    assert(outland::input::prompts::with_keys(plain) == plain);
    assert(std::strcmp(outland::input::prompts::with_keys("USE to answer"), "[E] to answer") == 0);
    outland::input::prompts::set_use_label("USE");
    const char* touch = "USE to answer";
    assert(outland::input::prompts::with_keys(touch) == touch);
    std::cout << "[PASS] prompts name the interact button\n";
    return 0;
}
