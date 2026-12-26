#include "outland/platform/Runtime.hpp"
#include "outland/engine/core/Game.hpp"
#include "outland/engine/render/Renderer.hpp"

#include <iostream>

#ifdef _WIN32
// Laptops with two graphics chips: ask NVIDIA's and AMD's drivers for the fast one. (They look for
// these names in the .exe itself; without them a game runs on the slow, built-in chip.)
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

int main() {
    outland::platform::start_log();
    outland::engine::Game game;
    outland::engine::Renderer renderer;

    game.initialize();

    if (!renderer.initialize(
            1280,
            720
        )) {

        std::cerr
            << "OUTLAND renderer failed to initialize.\n";

        game.shutdown();

        return 1;
    }

    if(!outland::platform::initialize()) {
        std::cerr << "OUTLAND runtime assets/storage initialization failed.\n";
        renderer.shutdown();game.shutdown();return 1;
    }
    renderer.run();
    outland::platform::flush_saves();

    renderer.shutdown();

    game.shutdown();

    return 0;
}
