// The game's log (src/platform/Log.cpp) writes with no window open, before it opens and after it closes.
// It used to stamp each line with raylib's GetTime(): once the window had closed, GetTime() reported a GLFW
// error through this same log, which asked for the time again - a crash on the way out (BUG-020). raylib
// keeps GLFW's functions to itself, so that loop can't be set up here without a display; this checks the
// log writes, stamped, with no window. The crash itself: OUTLAND_COLLISION_AUDIT=1 under a display (docs/BUGS.md).
#include "outland/platform/Runtime.hpp"
#include <raylib.h>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

int main() {
    const auto folder = std::filesystem::temp_directory_path() / "outland_log_test";
    std::filesystem::remove_all(folder);
    setenv("OUTLAND_SAVE_DIR", folder.string().c_str(), 1);
    outland::platform::start_log();
    // No window is open here: each line still gets its time, from the log's own clock.
    TraceLog(LOG_INFO, "a line with no window: %d", 42);
    TraceLog(LOG_WARNING, "and another");
    std::ifstream in(folder / "outland.log");
    std::stringstream text;
    text << in.rdbuf();
    const std::string log = text.str();
    if (log.find("a line with no window: 42") == std::string::npos || log.find("and another") == std::string::npos) {
        std::puts("FAILED: the lines are not in the log");
        return 1;
    }
    if (log.find("GLFW") != std::string::npos) {
        std::puts("FAILED: logging asked GLFW for the time");
        return 1;
    }
    std::filesystem::remove_all(folder);
    std::puts("log: ok");
    return 0;
}
