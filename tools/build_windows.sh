#!/usr/bin/env bash
# Build OUTLAND for 64-bit Windows from Linux (MinGW-w64) and package it as a zip:
#   OUTLAND/OUTLAND.exe, OUTLAND/assets, OUTLAND/maps, OUTLAND/README.txt
# Needs: cmake >= 3.25, python3 (Pillow), zip, and the MinGW-w64 posix compilers
# (Ubuntu: apt install g++-mingw-w64-x86-64-posix gcc-mingw-w64-x86-64-posix).
# OUTLAND_RAYLIB_SOURCE may point at a raylib 6 checkout for offline builds.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
build=${OUTLAND_WINDOWS_BUILD:-$root/build/windows-x64}
for command in cmake python3 zip x86_64-w64-mingw32-g++-posix x86_64-w64-mingw32-strip; do
    command -v "$command" >/dev/null || { echo "Missing host tool: $command" >&2; exit 1; }
done
extra=()
if [[ -n ${OUTLAND_RAYLIB_SOURCE:-} ]]; then extra+=("-DFETCHCONTENT_SOURCE_DIR_RAYLIB=$OUTLAND_RAYLIB_SOURCE"); fi
cmake -S "$root" -B "$build/native" -DCMAKE_TOOLCHAIN_FILE="$root/cmake/mingw-w64-x86_64.cmake" \
    -DCMAKE_BUILD_TYPE=Release -DOUTLAND_DEV_TOOLS=OFF -DOUTLAND_BUILD_TESTS=OFF "${extra[@]}"
cmake --build "$build/native" --target outland -j"${OUTLAND_JOBS:-4}"
package="$build/package/OUTLAND"
rm -rf "$build/package"
python3 "$root/tools/stage_runtime_assets.py" "$package"
cp "$build/native/OUTLAND.exe" "$package/OUTLAND.exe"
x86_64-w64-mingw32-strip "$package/OUTLAND.exe"
version=$(sed -n 's/^ *VERSION \([0-9.]*\)/\1/p' "$root/CMakeLists.txt" | head -1)
cat > "$package/README.txt" <<TEXT
OUTLAND $version for Windows (64-bit)

Unzip this folder anywhere (keep OUTLAND.exe next to its assets and maps folders) and run
OUTLAND.exe. Windows SmartScreen may warn that the app is unrecognised: choose
"More info" then "Run anyway".

Saves, settings and the log (outland.log) are in %APPDATA%\\OUTLAND.
Needs a graphics card with OpenGL 3.3 (any from the last ten years).
TEXT
rm -f "$build/OUTLAND-windows-x64.zip"
(cd "$build/package" && zip -qr -9 "$build/OUTLAND-windows-x64.zip" OUTLAND)
echo "$build/OUTLAND-windows-x64.zip"
