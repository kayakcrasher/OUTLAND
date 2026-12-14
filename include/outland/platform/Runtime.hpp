#pragma once
namespace outland::platform {
// "v0.2.0 (1a2b3c4)": the version from CMake's project() and the commit it was built from.
const char* version_label();
// Before the window opens: start outland.log in the save folder (the previous run's kept as
// outland.prev.log). Every raylib/TraceLog line goes there as well as to the console, flushed
// line by line, with the version, the OS and the graphics driver at the top; a crash on Windows
// writes its exception code last. Sets OUTLAND_SAVE_DIR on Windows (%APPDATA%\OUTLAND).
void start_log();
// Called after raylib creates its native window, before any shared asset loaders.
bool initialize();
void begin_frame();
bool save_requested();
void flush_saves();
}
